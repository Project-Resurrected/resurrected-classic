"""Build a release candidate from the committed tree into dist/<version>/. It never uploads, tags or publishes.

    python tools/release_candidate.py [--version 0.1.0-alpha]

Refuses uncommitted changes, a toolkit or PluginSDK off its pin, and any failing build, gate or test. Writes the archive,
manifest.json (commit, pins, size and SHA-256 of every file) and SHA256SUMS. See docs/release-candidate.md.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from toolkit_path import PinMismatch, ToolkitNotFound, find_toolkit

ROOT = Path(__file__).resolve().parents[1]
PYTHON = sys.executable
STEPS = [  # each list runs side by side once the one before has passed
    [[PYTHON, "merge/merge_106b.py"]],
    [[PYTHON, "tools/project.py", "build"]],
    [[PYTHON, "merge/table_gate.py"], [PYTHON, "-m", "unittest", "discover", "-s", "merge/tests"],
     [PYTHON, "-m", "unittest", "discover", "-s", "tools/tests"],
     ["powershell", "-ExecutionPolicy", "Bypass", "-File", "plugin/build.ps1"]],
]
# What a player reads, at the paths the README links to. stage.py adds LICENSE and NOTICE.md itself.
PLAYER_DOCS = ("README.md", "CHANGELOG.md", "docs/player-notes.md", "docs/deviations.md", "docs/loot-filter.md",
               "docs/images/readme-banner.svg")


class Refused(Exception):
    pass


def git(*args: str, root: Path = ROOT) -> str:
    return subprocess.run(["git", *args], cwd=root, check=True, capture_output=True, text=True).stdout.strip()


def committed(root: Path = ROOT) -> str:
    """The commit of a tree without changes. A submodule at another commit counts as one."""
    changes = git("status", "--porcelain", root=root)
    if changes:
        raise Refused(f"the tree has uncommitted changes:\n{changes}")
    return git("rev-parse", "HEAD", root=root)


def run_steps(steps, root: Path = ROOT) -> None:
    for group in steps:
        running = [(command, subprocess.Popen(command, cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                              errors="replace")) for command in group]
        failed = []
        for command, process in running:
            output = process.communicate()[0]
            print("ok    " if process.returncode == 0 else "FAILED", " ".join(command[1:]), flush=True)
            if process.returncode:
                failed.append(f"{' '.join(command)}\n{output[-3000:]}")
        if failed:
            raise Refused("\n".join(failed))


def check_loot_filter(dll: Path) -> None:
    pin = json.loads((ROOT / "plugin/loot-filter/pin.json").read_text("utf-8"))
    if hashlib.sha256(dll.read_bytes()).hexdigest() != pin["sha256"]:
        raise Refused(f"{dll.name} is not the build plugin/loot-filter/pin.json names")


def check_loot_filter_files(mod: Path) -> None:
    """The filter without its page, settings or effects still loads, so nothing else would notice."""
    data = mod / "ResurrectedClassic.mpq/data"
    needed = [mod / "d2rloader/plugins/aa-settings-host.dll", mod / "d2rloader/config/loot-filter.toml",
              *(mod / "d2rloader/config/filter" / f.name for f in (ROOT / "companions/config/filter").glob("*.json")),
              data / "global/ui/layouts/pauselayouthd.json", data / "global/ui/layouts/controller/pauselayouthd.json",
              data / "global/ui/layouts/aa-settings-host/lootfilterhd.json",
              *(data / "hd/vfx/particles/pd2r_private" / f for f in ("beam.particles", "aura_fanatic_fade.particles"))]
    missing = [f.relative_to(mod).as_posix() for f in needed if not f.is_file()]
    if missing:
        raise Refused("the loot filter's files are not in the package: " + ", ".join(missing))


def package(version: str, commit: str, toolkit: Path) -> Path:
    sys.path.insert(0, str(toolkit / "release"))
    import package_release
    import release_config
    import stage

    config = ROOT / "release.toml"
    stage.check_item_types(ROOT / "out/data")
    dist = ROOT / "dist" / version
    work = dist / ".candidate"
    shutil.rmtree(dist, ignore_errors=True)  # an earlier build of the same version
    work.mkdir(parents=True)
    mod = stage.stage(ROOT, work, release_config.load(config, required=True))
    check_loot_filter(mod / "d2rloader/plugins/loot-filter.dll")
    shutil.copytree(ROOT / "companions/config", mod / "d2rloader/config", dirs_exist_ok=True)  # as tools/install.ps1 does
    check_loot_filter_files(mod)
    for doc in PLAYER_DOCS:
        (mod / doc).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / doc, mod / doc)
    for license_file in ("third_party/loot-filter/LICENSE", "third_party/PluginSDK/LICENSE"):  # the ones NOTICE.md names
        (mod / license_file).parent.mkdir(parents=True)
        shutil.copy2(ROOT / license_file, mod / license_file)
    metadata = mod / "d2rloader/metadata.json"
    values = json.loads(metadata.read_text("utf-8"))
    values["metadata"]["modVersion"] = version
    metadata.write_text(json.dumps(values, indent=2), encoding="utf-8")
    subprocess.run([PYTHON, str(toolkit / "release/package_release.py"), "--mod-dir", str(mod), "--version", version,
                    "--config", str(config), "--out", str(dist)], cwd=ROOT, check=True,
                   env=os.environ | {"SOURCE_DATE_EPOCH": git("show", "-s", "--format=%ct", commit)})  # the "released" date
    shutil.rmtree(work)

    manifest = json.loads((dist / "downloader-manifest.json").read_text("utf-8"))
    manifest["source"] = {"commit": commit, "toolkit": git("rev-parse", "HEAD", root=toolkit),
                          "pluginSdk": git("rev-parse", "HEAD:third_party/PluginSDK")}
    (dist / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
    for name in ("downloader-manifest.json", f"RELEASE_NOTES-{version}.md"):  # for a download site; ours is manifest.json
        (dist / name).unlink()
    archive = dist / manifest["archive"]["name"]
    (dist / "SHA256SUMS").write_text("".join(f"{package_release.sha256(file)}  {file.name}\n"
                                             for file in (archive, dist / "manifest.json")), encoding="utf-8", newline="\n")
    return archive


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", default=json.loads((ROOT / "mod.json").read_text("utf-8"))["version"])
    version = parser.parse_args(argv).version
    if not re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?", version):
        parser.error(f"version {version!r} is not like 0.1.0 or 0.1.0-alpha")
    try:
        toolkit = find_toolkit(ROOT, strict=True)
        committed(toolkit)  # its pin is checked above
        commit = committed()
        run_steps(STEPS)
        if committed() != commit:
            raise Refused("the tree moved to another commit during the build")
        archive = package(version, commit, toolkit)
    except (Refused, PinMismatch, ToolkitNotFound) as problem:
        print(f"refused: {problem}", file=sys.stderr)
        return 1
    print(f"{archive} ({archive.stat().st_size / 1e6:.1f} MB), from {commit[:10]}. Not uploaded, not tagged.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
