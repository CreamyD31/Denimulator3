"""Package Windows binaries with their corresponding patched source."""
import json
import argparse
import shutil
import subprocess
import tarfile

from prepare import COMMIT, ROOT, apply_branding, apply_dynarmic_fix, validate_integration
from prepare_randomizer import validate_payload


def package(toolchain="msys2"):
    if toolchain not in ("msys2", "msvc"):
        raise ValueError(f"Unsupported toolchain: {toolchain}")
    source = ROOT / ".cache" / "azahar"
    build_dir = "windows" if toolchain == "msys2" else "windows-msvc"
    bundle = ROOT / "build" / build_dir / "bundle"
    apply_branding(source)
    apply_dynarmic_fix(source)
    validate_integration(source)
    for name in ("Denimulator3.exe",):
        if not (bundle / name).is_file():
            raise RuntimeError(f"Missing {name}; build and bundle first")
    # MSYS2 windeployqt deploys to plugins/platforms; other Qt packages may
    # deploy directly to platforms. Preserve whichever layout Qt generated.
    if not any((bundle / path).is_file() for path in
               ("plugins/platforms/qwindows.dll", "platforms/qwindows.dll")):
        raise RuntimeError("Missing qwindows.dll; build and bundle first")
    randomizer = ROOT / "build/randomizer"
    randomizer_info = validate_payload(randomizer)
    package_name = ("Denimulator3-windows-x64" if toolchain == "msys2"
                    else "Denimulator3-windows-msvc-x64")
    stage = ROOT / "dist" / package_name
    if stage.exists():
        raise RuntimeError(f"{stage} exists; move it aside before packaging again")
    stage.parent.mkdir(exist_ok=True)
    shutil.copytree(bundle, stage)
    shutil.copytree(randomizer, stage / "randomizer")
    for name in ("LICENSE", "README.md", "THIRD_PARTY.md"):
        shutil.copy2(ROOT / name, stage / name)
    shutil.copytree(ROOT / "docs", stage / "docs")
    (stage / "BUILD-INFO.json").write_text(json.dumps({
        "name": "Denimulator3", "upstream": "Azahar 2123.3",
        "upstream_commit": COMMIT,
        "toolchain": toolchain,
        "randomizer": randomizer_info,
    }, indent=2) + "\n", encoding="utf-8")
    files = subprocess.check_output(
        ["git", "ls-files", "--recurse-submodules", "-z"], cwd=source
    ).decode().split("\0")
    with tarfile.open(stage / "corresponding-source.tar.gz", "w:gz") as archive:
        for name in filter(None, files):
            archive.add(source / name, arcname="azahar/" + name, recursive=False)
        for name in ("scripts", "patches", "tests", "assets", "integration", "docs", ".github", "README.md", "THIRD_PARTY.md", "LICENSE"):
            archive.add(ROOT / name, arcname="denimulator3/" + name,
                        filter=lambda info: None if "__pycache__" in info.name else info)
    shutil.make_archive(str(stage), "zip", stage.parent, stage.name)
    print(f"Package: {stage}.zip")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain", choices=("msys2", "msvc"), default="msys2")
    package(parser.parse_args().toolchain)
