"""Exercise the compiled adapter against the real, unchanged upstream engine."""
import base64
import json
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'build/randomizer/runtime/bin' / ('java.exe' if __import__('os').name == 'nt' else 'java')
PAYLOAD = ROOT / 'build/randomizer'

@unittest.skipUnless(JAVA.exists() and (PAYLOAD / 'bridge/RandomizerBridge.class').exists(), 'Prepare the real randomizer payload first')
class NativeBridgeTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def call(self, operation, values=None):
        request = self.root / 'request.properties'
        request.write_text(''.join(k + '=' + base64.b64encode(str(v).encode()).decode() + '\n' for k,v in (values or {}).items()))
        response = self.root / 'response.json'
        response.unlink(missing_ok=True)
        import os
        result = subprocess.run([str(JAVA), '-Djava.awt.headless=true', '-cp',
            str(PAYLOAD / 'PokeRandoZX.jar') + os.pathsep + str(PAYLOAD / 'bridge'),
            'RandomizerBridge', operation, str(request), str(response)], capture_output=True, timeout=30)
        self.assertEqual(result.returncode, 0, result.stderr.decode(errors='replace'))
        return json.loads(response.read_text(encoding='utf-8'))

    def test_complete_native_schema(self):
        reply = self.call('schema')
        self.assertTrue(reply['ok'])
        self.assertEqual(len(reply['schema']), 142)
        self.assertEqual(len({f['tab'] for f in reply['schema']}), 9)
        self.assertTrue(all(f['label'] and f['help'] for f in reply['schema']))
        self.assertEqual({f['key'] for f in reply['schema']}, set(reply['values']))

    def test_all_options_original_file_and_string_roundtrip(self):
        reply = self.call('schema', {'setting.trainersLevelModified':'true', 'setting.trainersLevelModifier':'20',
                                    'setting.startersMod':'RANDOM_WITH_TWO_EVOLUTIONS'})
        values = {'setting.'+k:v for k,v in reply['values'].items()}
        file = self.root / 'Einstellungen mit Umlaut ä.rnqs'
        values['settingsFile'] = str(file)
        self.assertTrue(self.call('export', values)['ok'])
        imported = self.call('import', {'settingsFile':str(file)})
        self.assertTrue(imported['ok'])
        self.assertEqual(imported['values'], reply['values'])
        self.assertEqual(self.call('import', {'settingsString':reply['settingsString']})['values'], reply['values'])

    def test_invalid_options_rejected(self):
        for key,value in [('trainersLevelModifier','99'),('startersMod','BROKEN'),
                          ('wildLevelsModified','yes'),('unknown','true'),('customStarters','1,2'),
                          ('currentRestrictions','999')]:
            with self.subTest(key=key): self.assertFalse(self.call('schema', {'setting.'+key:value})['ok'])

    def test_empty_generation_pool_rejected(self):
        self.assertFalse(self.call('schema', {'setting.limitPokemon':'true', 'setting.currentRestrictions':'0'})['ok'])

    def test_existing_output_and_source_preserved(self):
        source=self.root / 'source.cxi'; source.write_bytes(b'original ROM fixture')
        output=self.root / 'existing.cxi'; output.write_bytes(b'existing output fixture')
        for path in (source,output):
            with self.subTest(path=path):
                reply=self.call('run', {'source':str(source), 'output':str(path)})
                self.assertFalse(reply['ok'])
        self.assertEqual(source.read_bytes(),b'original ROM fixture')
        self.assertEqual(output.read_bytes(),b'existing output fixture')

    def test_invalid_rom_never_produces_output(self):
        source=self.root/'invalid.cxi'; source.write_bytes(b'not a ROM')
        output=self.root/'new.cxi'
        self.assertFalse(self.call('run', {'source':str(source),'output':str(output)})['ok'])
        self.assertFalse(output.exists())
        self.assertFalse(list(self.root.glob('.denimulator-*')))

    def test_game_update_requires_layeredfs(self):
        source=self.root/'invalid.cxi'; source.write_bytes(b'not a ROM')
        output=self.root/'new.cxi'
        reply=self.call('run', {'source':str(source),'output':str(output),'update':'update.cia'})
        self.assertFalse(reply['ok']); self.assertIn('LayeredFS',reply['error'])
        self.assertFalse(output.exists())

if __name__ == '__main__': unittest.main()
