"""Portable checks of the project with the real toolkit Build and synthetic input, never a game install."""
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from toolkit_path import find_toolkit
sys.path.insert(0, str(find_toolkit(ROOT)))
from modkit.project import Build, BuildError

class SyntheticBase:
    def exists(self, path):
        return path == "data/global/dataversionbuild.txt"
    def bytes(self, path):
        if not self.exists(path):
            raise FileNotFoundError(path)
        return b"93847"

class ProjectTests(unittest.TestCase):
    def project(self, parent):
        project = Path(parent) / "project"
        project.mkdir()
        shutil.copy2(ROOT / "mod.json", project / "mod.json")
        (project / "patches").mkdir()  # empty: the project's own patches need the game's files
        return project

    def test_a_build_without_patches_changes_no_game_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            project = self.project(tmp)
            Build(project, SyntheticBase()).run()
            files = sorted(p.relative_to(project / "out/data").as_posix()
                           for p in (project / "out/data").rglob("*") if p.is_file())
            self.assertEqual(files, ["global/dataversionbuild.txt"])
            self.assertEqual((project / "out/data/global/dataversionbuild.txt").read_bytes(), b"93847")

    def test_authored_generated_patch_layer_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            project = self.project(tmp)
            for layer, text in (("files", "authored"), ("generated", "generated")):
                path = project / layer / "data/probe.txt"
                path.parent.mkdir(parents=True)
                path.write_text(text)
            patch = project / "patches/100-test.json"
            (project / "replacement.txt").write_text("patched")
            patch.write_text(json.dumps({"ops": [{"op": "copy", "from": "replacement.txt", "to": "data/probe.txt"}]}))
            Build(project, SyntheticBase()).run()
            self.assertEqual((project / "out/data/probe.txt").read_text(), "patched")
            patch.unlink()
            Build(project, SyntheticBase()).run()
            self.assertEqual((project / "out/data/probe.txt").read_text(), "generated")
            (project / "generated/data/probe.txt").unlink()
            Build(project, SyntheticBase()).run()
            self.assertEqual((project / "out/data/probe.txt").read_text(), "authored")

    def test_unsupported_patch_operation_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            project = self.project(tmp)
            (project / "patches/100-invalid.json").write_text('{"ops":[{"op":"unsupported"}]}')
            with self.assertRaises(BuildError):
                Build(project, SyntheticBase()).run()

    def test_plugin_boundaries_and_abi_resources(self):
        for part, scope in (("classic-rules", "Shared"), ("classic-maps", "Shared"), ("classic-ui", "Client"),
                            ("settings-host", "Client")):
            source = (ROOT / f"plugin/{part}/plugin.cpp").read_text()
            self.assertIn(f"PluginFlags::{scope}", source)
            self.assertIn("PluginFlags::ModScopedOnly", source)
            self.assertIn("D2RL_PLUGIN_MANIFEST_RESOURCE_ID", (ROOT / f"plugin/{part}/plugin.rc").read_text())
        mod = json.loads((ROOT / "mod.json").read_text())
        self.assertEqual(mod["savepath"], "ResurrectedClassic/")
        self.assertTrue(mod["extendedSaves"])
        self.assertEqual(mod["plugins"], [f"plugin/build/Release/{p}.dll" for p in
                                          ("classic-rules", "classic-maps", "classic-ui", "aa-settings-host",
                                           "loot-filter")])

    def test_the_loot_filter_is_the_pinned_build(self):
        dll = "plugin/loot-filter/loot-filter.dll"
        tracked = subprocess.run(["git", "ls-files", "*.dll"], cwd=ROOT, check=True, capture_output=True, text=True).stdout
        self.assertEqual(tracked.split(), [dll])  # the one DLL AGENTS.md allows
        pin = json.loads((ROOT / "plugin/loot-filter/pin.json").read_text("utf-8"))
        data = (ROOT / dll).read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(), pin["sha256"])
        for site in pin["hook_sites"]:
            code = site.split()[-1]
            self.assertTrue(code == "-" or bytes.fromhex(code) in data, site)
        release = tomllib.loads((ROOT / "release.toml").read_text("utf-8"))
        self.assertEqual((pin["loader"], pin["image_timestamp"]),
                         (release["d2rloader"]["version"], release["game"]["image_timestamp"]))

    def test_the_shipped_filters_are_the_ones_tested_with_the_loot_filter(self):
        pin = json.loads((ROOT / "plugin/loot-filter/pin.json").read_text("utf-8"))
        self.assertEqual(sorted(pin["tested_filters"]),
                         sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "companions").rglob("*.json")))
        for name, digest in pin["tested_filters"].items():
            text = (ROOT / name).read_bytes().replace(b"\r\n", b"\n")
            self.assertEqual(hashlib.sha256(text).hexdigest(), digest,
                             f"{name} changed: test it in the loot filter's repository, then update pin.json")

    def test_the_page_the_filter_and_its_files_fit_together(self):
        """The filter starts without any of these and says so only in its log."""
        dll = (ROOT / "plugin/loot-filter/loot-filter.dll").read_bytes()
        settings = tomllib.loads((ROOT / "companions/config/loot-filter.toml").read_text("utf-8"))["loot-filter"]
        page = json.loads((ROOT / "files/data/global/ui/layouts/aa-settings-host/lootfilterhd.json").read_text("utf-8"))

        def widgets(node):
            yield node
            for child in node.get("children", []):
                yield from widgets(child)

        rows = {w["name"].removeprefix("Row loot-filter/loot-filter_"): list(widgets(w)) for w in widgets(page)
                if w["type"] == "TableRowWidget"}
        self.assertEqual(list(rows), ["selected_filter", "minimap_icons", "light_beams", "light_glows", "drop_sounds",
                                      "drop_sound_3d_attenuation", "auto_show_items_on_join", "alt_pickup_override",
                                      "auto_reload"])  # PD2 Resurrected's page
        for key, row in rows.items():
            self.assertIn(key.encode(), dll)
            self.assertIn(key, settings)
            name = f"loot-filter/loot-filter_{key}"
            if key == "selected_filter":
                self.assertIn(name.replace("/", ":"), [w["name"] for w in row])
                continue
            button = next(w for w in row if w["name"] == name + ":off")
            self.assertEqual(button["fields"]["onClickMessage"], "PanelManager:OpenPanel:aa-settings-host/" + name)
            self.assertIn(name + ":on", [w["name"] for w in button["children"]])
        for effect in ("beam.particles", "aura_fanatic_fade.particles"):  # the filter refuses any other version of these
            data = (ROOT / "files/data/hd/vfx/particles/pd2r_private" / effect).read_bytes()
            self.assertIn(hashlib.sha256(data).hexdigest().encode(), dll, effect)
        self.assertTrue((ROOT / "companions/config" / settings["selected_filter"]).is_file())

    def test_an_update_keeps_the_players_filter_settings(self):
        release = tomllib.loads((ROOT / "release.toml").read_text("utf-8"))
        config = ROOT / "companions/config"
        ours = {f"d2rloader/config/{p.relative_to(config).as_posix()}" for p in config.rglob("*") if p.is_file()}
        self.assertEqual(set(release["package"]["preserve"]), ours | {"d2rloader/config/d2rloader.toml"})

    def test_our_plugins_name_their_author(self):
        self.assertEqual(re.findall(r'\.author = (.*),', (ROOT / "plugin/common/entry.h").read_text()), ['"Synpoo"'])
        self.assertIn(b"\0Synpoo\0", (ROOT / "plugin/loot-filter/loot-filter.dll").read_bytes())

if __name__ == "__main__":
    unittest.main()

