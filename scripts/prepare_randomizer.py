"""Package the unmodified official UPR ZX 4.6.1 release and its source."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = "4.6.1"
SOURCE_COMMIT = "7f00eb866ed35c8fe3963f078b6a2e0979dc2b8c"
SOURCE_URL = "https://github.com/Ajarmar/universal-pokemon-randomizer-zx.git"
RELEASE_URL = "https://github.com/Ajarmar/universal-pokemon-randomizer-zx/releases/download/v4.6.1/PokeRandoZX-v4_6_1.zip"
RELEASE_SHA256 = "26051fe8a6665ea0582dfcd4d1c3e4889da42a2f731f5fc530fff0cb691a43fd"
JAR_SHA256 = "380dc1e6c704a9a4ed8433e8b7892a149390f8912b9107a2a0e7263cfd71c7d8"
MODULES = "java.desktop,java.logging,java.naming,java.xml,java.management,java.security.sasl,jdk.charsets,jdk.crypto.ec"


def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def download(url, destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    partial = destination.with_suffix(destination.suffix + ".download")
    with urllib.request.urlopen(url, timeout=120) as response, partial.open("wb") as target:
        shutil.copyfileobj(response, target)
    partial.replace(destination)


def verify(path, expected):
    if sha256(path) != expected:
        raise RuntimeError(f"SHA-256 mismatch: {path.name}")


def prepare_engine():
    cache = ROOT / ".cache"
    archive = cache / "PokeRandoZX-v4_6_1.zip"
    if not archive.exists():
        download(RELEASE_URL, archive)
    verify(archive, RELEASE_SHA256)
    source = cache / "randomizer-zx"
    if not source.exists():
        source.mkdir(parents=True)
        subprocess.run(["git", "init", str(source)], check=True)
        subprocess.run(["git", "-C", str(source), "fetch", "--depth", "1", SOURCE_URL, SOURCE_COMMIT], check=True)
        subprocess.run(["git", "-C", str(source), "checkout", "--detach", "FETCH_HEAD"], check=True)
    head = subprocess.check_output(["git", "-C", str(source), "rev-parse", "HEAD"]).decode().strip()
    if head != SOURCE_COMMIT:
        raise RuntimeError("Unexpected randomizer source revision")
    subprocess.run(["git", "-C", str(source), "diff", "--exit-code", "HEAD"], check=True)
    output = ROOT / "build/randomizer"
    output.mkdir(parents=True, exist_ok=True)
    # Read only the two expected members, never extract arbitrary ZIP paths.
    with zipfile.ZipFile(archive) as release:
        (output / "PokeRandoZX.jar").write_bytes(release.read("PokeRandoZX.jar"))
        (output / "UPSTREAM-README.txt").write_bytes(release.read("README.txt"))
    verify(output / "PokeRandoZX.jar", JAR_SHA256)
    shutil.copyfile(source / "LICENSE.txt", output / "LICENSE-Randomizer-GPL3.txt")
    names = subprocess.check_output(["git", "-C", str(source), "ls-files", "-z"]).decode().split("\0")
    with tarfile.open(output / "randomizer-corresponding-source.tar.gz", "w:gz") as tar:
        for name in filter(None, names):
            tar.add(source / name, arcname="randomizer-zx/" + name, recursive=False)
    metadata = {"name": "Universal Pokemon Randomizer ZX", "version": VERSION,
                "source_commit": SOURCE_COMMIT, "source_url": SOURCE_URL,
                "release_url": RELEASE_URL, "release_sha256": RELEASE_SHA256,
                "jar_sha256": JAR_SHA256}
    (output / "BUILD-INFO.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    return output, metadata


def temurin_source_url(version, vendor):
    # Hotfix releases include extra version components, e.g. 17.0.21.1+2.
    match = re.fullmatch(r"(17\.0\.\d+(?:\.\d+)*)\+(\d+)", version)
    if not match or vendor != "Eclipse Adoptium":
        raise RuntimeError("Windows packaging requires a Temurin 17 JDK "
                           f"(found version {version!r}, vendor {vendor!r})")
    number, build = match.groups()
    return ("https://github.com/adoptium/temurin17-binaries/releases/download/"
            f"jdk-{number}%2B{build}/OpenJDK17U-jdk-sources_{number}_{build}.tar.gz")


def prepare_runtime(output, java_home, metadata):
    if not java_home.is_dir():
        raise RuntimeError("JDK directory missing; set JAVA_HOME to a Temurin 17 JDK")
    release = (java_home / "release").read_text(encoding="utf-8")
    version = re.search(r'^JAVA_RUNTIME_VERSION="([^"]+)"', release, re.M)
    if not version:
        raise RuntimeError("Java runtime version metadata missing")
    source_url = None
    if os.name == "nt":
        vendor = re.search(r'^IMPLEMENTOR="([^"]+)"', release, re.M)
        source_url = temurin_source_url(version[1], vendor[1] if vendor else "unknown")
    # Validate before replacing any existing generated runtime or running jlink.
    runtime = output / "runtime"
    if runtime.exists():
        shutil.rmtree(runtime)
    java = java_home / "bin" / ("java.exe" if os.name == "nt" else "java")
    jlink = java_home / "bin" / ("jlink.exe" if os.name == "nt" else "jlink")
    command = [str(jlink)] if jlink.is_file() else [str(java), "--module", "jdk.jlink/jdk.tools.jlink.internal.Main"]
    print(f"Preparing Java runtime {version[1]}", flush=True)
    subprocess.run(command + ["--add-modules", MODULES, "--strip-debug", "--no-header-files",
                             "--no-man-pages", "--compress=2", "--output", str(runtime)], check=True)
    metadata["java_runtime_version"] = version[1]
    if source_url:
        # Ship matching source alongside the Temurin runtime, with the
        # authoritative release checksum and jlink's retained legal notices.
        source = ROOT / ".cache" / source_url.rsplit("/", 1)[-1]
        checksum = source.with_suffix(source.suffix + ".sha256.txt")
        if not checksum.exists():
            download(source_url + ".sha256.txt", checksum)
        expected = checksum.read_text().split()[0]
        if not re.fullmatch(r"[0-9a-fA-F]{64}", expected):
            raise RuntimeError("Invalid Java source checksum response")
        if not source.exists():
            download(source_url, source)
        verify(source, expected.lower())
        shutil.copyfile(source, output / "java-corresponding-source.tar.gz")
        metadata["java_source_url"] = source_url
        metadata["java_source_sha256"] = expected.lower()
    (output / "BUILD-INFO.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")


def prepare_bridge(output, java_home):
    bridge = output / "bridge"
    bridge.mkdir(exist_ok=True)
    javac = java_home / "bin" / ("javac.exe" if os.name == "nt" else "javac")
    subprocess.run([str(javac), "-encoding", "UTF-8", "--release", "17", "-cp",
                    str(output / "PokeRandoZX.jar"), "-d", str(bridge),
                    str(ROOT / "integration/RandomizerBridge.java")], check=True)
    shutil.copyfile(ROOT / "integration/randomizer_de.properties", bridge / "randomizer_de.properties")


def validate_payload(path, windows=True):
    for name in ("PokeRandoZX.jar", "LICENSE-Randomizer-GPL3.txt", "randomizer-corresponding-source.tar.gz",
                 "bridge/RandomizerBridge.class", "bridge/randomizer_de.properties"):
        if not (path / name).is_file():
            raise RuntimeError(f"Randomizer payload missing: {name}")
    verify(path / "PokeRandoZX.jar", JAR_SHA256)
    metadata = json.loads((path / "BUILD-INFO.json").read_text(encoding="utf-8"))
    if metadata.get("source_commit") != SOURCE_COMMIT or metadata.get("version") != VERSION:
        raise RuntimeError("Incorrect randomizer payload version")
    java = path / "runtime/bin" / ("javaw.exe" if windows else "java")
    if not java.is_file() or not (path / "runtime/legal").is_dir():
        raise RuntimeError("Randomizer Java runtime is incomplete")
    if windows:
        sources = path / "java-corresponding-source.tar.gz"
        expected = metadata.get("java_source_sha256", "")
        if not sources.is_file() or not re.fullmatch(r"[a-f0-9]{64}", expected):
            raise RuntimeError("Matching Java source is missing")
        verify(sources, expected)
    return metadata


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--java-home", type=Path, default=Path(os.environ.get("JAVA_HOME", "/usr/lib/jvm/default-java")))
    parser.add_argument("--skip-runtime", action="store_true", help="Prepare engine only; not a complete Windows package")
    args = parser.parse_args()
    output, metadata = prepare_engine()
    if not args.skip_runtime:
        prepare_runtime(output, args.java_home.resolve(), metadata)
        prepare_bridge(output, args.java_home.resolve())
    print(f"Randomizer {VERSION} prepared at {output}")
