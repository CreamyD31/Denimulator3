"""Check packaging with dummy files; these tests do not execute an emulator."""
import importlib.util
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch
import zipfile

SCRIPTS = Path(__file__).resolve().parents[1] / "scripts"
sys.path.insert(0, str(SCRIPTS))
SPEC = importlib.util.spec_from_file_location("package", SCRIPTS / "package.py")
package = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(package)


class PackageTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.source = self.root / ".cache/azahar"
        self.source.mkdir(parents=True)
        self.git("init", "-q")
        (self.source / "source.txt").write_bytes(b"Original\n")
        self.git("add", ".")
        self.git("-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                 "commit", "-qm", "Fixture")
        (self.source / "source.txt").write_bytes(b"Patched\n")
        self.bundle = self.root / "build/windows/bundle"
        self.bundle.mkdir(parents=True)
        (self.bundle / "Denimulator3.exe").write_bytes(b"Dummy test fixture, not executable")
        for name in ("LICENSE", "README.md", "THIRD_PARTY.md"):
            (self.root / name).write_bytes(b"Fixture\n")
        for name in ("scripts", "patches", "tests", ".github"):
            (self.root / name).mkdir()
        for name, value in (("ROOT", self.root), ("apply_branding", lambda _: None),
                            ("apply_dynarmic_fix", lambda _: None)):
            mock = patch.object(package, name, value)
            mock.start()
            self.addCleanup(mock.stop)

    def git(self, *args):
        subprocess.run(["git", "-C", str(self.source), *args], check=True,
                       stdout=subprocess.DEVNULL)

    def check_layout(self, plugin_path):
        plugin = self.bundle / plugin_path
        plugin.parent.mkdir(parents=True)
        plugin.write_bytes(b"Dummy Qt plugin fixture")
        package.package()
        stage = self.root / "dist/Denimulator3-windows-x64"
        with zipfile.ZipFile(str(stage) + ".zip") as archive:
            self.assertEqual(archive.read("Denimulator3-windows-x64/" + plugin_path),
                             plugin.read_bytes())
            self.assertIn("Denimulator3-windows-x64/corresponding-source.tar.gz",
                          archive.namelist())
        with tarfile.open(stage / "corresponding-source.tar.gz") as archive:
            self.assertEqual(archive.extractfile("azahar/source.txt").read(), b"Patched\n")

    def test_msys2_plugin_layout_and_source_archive(self):
        self.check_layout("plugins/platforms/qwindows.dll")

    def test_flat_plugin_layout(self):
        self.check_layout("platforms/qwindows.dll")

    def test_missing_plugin_blocks_packaging(self):
        with self.assertRaisesRegex(RuntimeError, "Missing qwindows.dll"):
            package.package()
        self.assertFalse((self.root / "dist").exists())
