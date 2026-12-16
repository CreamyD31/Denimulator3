"""Fetch pinned emulator sources and apply Denimulator3 branding."""
import argparse
from pathlib import Path
import subprocess
import os
import tempfile

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = "https://github.com/azahar-emu/azahar.git"
COMMIT = "01dc2bb7769befd791006ee83d3cc014cb1db3bd"  # Azahar 2123.3
PATCH = ROOT / "patches" / "denimulator3.patch"
DYNARMIC_COMMIT = "278405bd71999ed3f3c77c5f78344a06fef798b9"
DYNARMIC_PATCH = ROOT / "patches" / "dynarmic-vector.patch"


def git(source, *args, capture=False, input_data=None, env=None):
    return subprocess.run(["git", "-C", str(source), *args], check=True,
                          stdout=subprocess.PIPE if capture else None,
                          input=input_data, env=env).stdout


def apply_branding(source):
    apply_checked_patch(source, COMMIT, PATCH)


def apply_checked_patch(source, expected_commit, patch_file):
    head = git(source, "rev-parse", "HEAD", capture=True).decode().strip()
    if head != expected_commit:
        raise RuntimeError(f"Unexpected upstream HEAD: {head}; expected {expected_commit}")
    # A Windows checkout may convert the patch itself to CRLF. Feed canonical
    # bytes to Git instead of relying on the host's checkout configuration.
    patch_bytes = patch_file.read_bytes().replace(b"\r\n", b"\n")
    # Submodule patches are checked separately in their own repository. Keep
    # detecting changed submodule commits, while allowing their expected edits.
    diff = git(source, "diff", "HEAD", "--binary", "--ignore-submodules=dirty", capture=True)
    if diff:
        # Compare actual file contents against HEAD + our patch, not the text
        # of `git diff` (which depends on hash length, context and Git config).
        # A separate index leaves the user's real index and files untouched.
        with tempfile.TemporaryDirectory() as temp:
            patch_env = dict(os.environ, GIT_INDEX_FILE=str(Path(temp) / "index"))
            git(source, "read-tree", "HEAD", env=patch_env)
            git(source, "apply", "--cached", "-", input_data=patch_bytes, env=patch_env)
            expected_tree = git(source, "write-tree", capture=True, env=patch_env).decode().strip()
            changed = git(source, "diff", "--name-only", "--ignore-submodules=dirty",
                          expected_tree, capture=True)
        if changed:
            raise RuntimeError("Upstream has other local changes; refusing to overwrite them: "
                               + changed.decode().strip())
        print(f"{patch_file.name} already applied", flush=True)
        return
    git(source, "apply", "--check", "-", input_data=patch_bytes)
    git(source, "apply", "-", input_data=patch_bytes)


def apply_dynarmic_fix(source):
    apply_checked_patch(source / "externals" / "dynarmic", DYNARMIC_COMMIT, DYNARMIC_PATCH)


def validate_integration(source):
    template = (ROOT / "integration/randomizer_dialog.h").read_text(encoding="utf-8").replace("#pragma once\n", "")
    actual = (source / "src/citra_qt/citra_qt.cpp").read_text(encoding="utf-8")
    if template not in actual:
        raise RuntimeError("Randomizer integration and source patch differ; regenerate denimulator3.patch")


def prepare(source, submodules=True):
    if not source.exists():
        source.mkdir(parents=True)
        git(source, "init")
        git(source, "config", "core.autocrlf", "false")
        git(source, "remote", "add", "origin", UPSTREAM)
        git(source, "fetch", "--depth", "1", "origin", COMMIT)
        git(source, "checkout", "--detach", "FETCH_HEAD")
    elif not (source / ".git").exists():
        raise RuntimeError(f"{source} exists but is not a Git checkout")
    apply_branding(source)
    validate_integration(source)
    if submodules:
        git(source, "submodule", "update", "--init", "--recursive", "--jobs", "4")
        status = git(source, "submodule", "status", "--recursive", capture=True).decode()
        if any(line and line[0] != " " for line in status.splitlines()):
            raise RuntimeError("Submodules are not at the pinned revisions")
        apply_dynarmic_fix(source)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=ROOT / ".cache" / "azahar")
    parser.add_argument("--no-submodules", action="store_true",
                        help="Only validate/apply branding; insufficient for a build")
    args = parser.parse_args()
    prepare(args.source.resolve(), not args.no_submodules)
