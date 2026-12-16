"""Validate the release integrity and completeness checks without network."""
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import prepare_randomizer as randomizer


class TemurinVersionTests(unittest.TestCase):
    def test_regular_and_hotfix_source_urls(self):
        for version, number, build in (("17.0.17+10", "17.0.17", "10"),
                                       ("17.0.21.1+2", "17.0.21.1", "2")):
            with self.subTest(version=version):
                self.assertEqual(randomizer.temurin_source_url(version, "Eclipse Adoptium"),
                    "https://github.com/adoptium/temurin17-binaries/releases/download/"
                    f"jdk-{number}%2B{build}/OpenJDK17U-jdk-sources_{number}_{build}.tar.gz")

    def test_unsupported_jdk_rejected_with_diagnostics(self):
        for version, vendor in (("21.0.9+10", "Eclipse Adoptium"),
                                ("17.0.21-ea+2", "Eclipse Adoptium"),
                                ("17.0.21.1+2", "Other vendor")):
            with self.subTest(version=version, vendor=vendor):
                with self.assertRaises(RuntimeError) as error:
                    randomizer.temurin_source_url(version, vendor)
                self.assertIn(version, str(error.exception))
                self.assertIn(vendor, str(error.exception))


class PayloadTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        for name in ("LICENSE-Randomizer-GPL3.txt", "randomizer-corresponding-source.tar.gz",
                     "PokeRandoZX.jar", "java-corresponding-source.tar.gz"):
            (self.root / name).write_bytes(b"Test fixture " + name.encode())
        (self.root / "runtime/bin").mkdir(parents=True)
        (self.root / "runtime/bin/javaw.exe").write_bytes(b"Dummy executable fixture")
        (self.root / "runtime/legal").mkdir()
        (self.root / "bridge").mkdir()
        (self.root / "bridge/RandomizerBridge.class").write_bytes(b"Compiled bridge fixture")
        (self.root / "bridge/randomizer_de.properties").write_text("Fixture", encoding="utf-8")
        metadata = {"source_commit": randomizer.SOURCE_COMMIT, "version": randomizer.VERSION,
                    "java_source_sha256": randomizer.sha256(self.root / "java-corresponding-source.tar.gz")}
        (self.root / "BUILD-INFO.json").write_text(json.dumps(metadata), encoding="utf-8")
        mock = patch.object(randomizer, "JAR_SHA256", randomizer.sha256(self.root / "PokeRandoZX.jar"))
        mock.start()
        self.addCleanup(mock.stop)

    def test_complete_payload(self):
        self.assertEqual(randomizer.validate_payload(self.root)["version"], "4.6.1")

    def test_modified_engine_rejected(self):
        (self.root / "PokeRandoZX.jar").write_bytes(b"Changed engine")
        with self.assertRaisesRegex(RuntimeError, "SHA-256 mismatch"):
            randomizer.validate_payload(self.root)

    def test_missing_runtime_rejected(self):
        (self.root / "runtime/bin/javaw.exe").unlink()
        with self.assertRaisesRegex(RuntimeError, "runtime is incomplete"):
            randomizer.validate_payload(self.root)

    def test_wrong_version_rejected(self):
        p = self.root / "BUILD-INFO.json"
        metadata = json.loads(p.read_text())
        metadata["version"] = "4.6.0"
        p.write_text(json.dumps(metadata))
        with self.assertRaisesRegex(RuntimeError, "Incorrect randomizer payload version"):
            randomizer.validate_payload(self.root)

    def test_runtime_source_integrity_checked(self):
        (self.root / "java-corresponding-source.tar.gz").write_bytes(b"Damaged archive")
        with self.assertRaisesRegex(RuntimeError, "SHA-256 mismatch"):
            randomizer.validate_payload(self.root)

    def test_missing_engine_source_rejected(self):
        (self.root / "randomizer-corresponding-source.tar.gz").unlink()
        with self.assertRaisesRegex(RuntimeError, "payload missing"):
            randomizer.validate_payload(self.root)


if __name__ == "__main__":
    unittest.main()
