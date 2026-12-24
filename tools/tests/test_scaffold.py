"""Portable scaffold checks using the real toolkit Build with synthetic input, never a game install."""
import json
import shutil
import sys
import tempfile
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

class ScaffoldTests(unittest.TestCase):
    def project(self, parent):
        project = Path(parent) / "project"
        project.mkdir()
        shutil.copy2(ROOT / "mod.json", project / "mod.json")
        (project / "patches").mkdir()  # the layout patches need the game's own files
        shutil.copy2(ROOT / "patches/000-scaffold.json", project / "patches")
        return project

    def test_scaffold_build_changes_no_gameplay_files(self):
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
        for part, scope in (("rules", "Shared"), ("maps", "Shared"), ("ui", "Client")):
            source = (ROOT / f"plugin/classic-{part}/plugin.cpp").read_text()
            self.assertIn(f"PluginFlags::{scope}", source)
            self.assertIn("PluginFlags::ModScopedOnly", source)
            self.assertIn("D2RL_PLUGIN_MANIFEST_RESOURCE_ID", (ROOT / f"plugin/classic-{part}/plugin.rc").read_text())
        mod = json.loads((ROOT / "mod.json").read_text())
        self.assertEqual(mod["savepath"], "ResurrectedClassic/")
        self.assertTrue(mod["extendedSaves"])
        self.assertEqual(mod["plugins"], [f"plugin/build/Release/{p}.dll" for p in
                                          ("classic-rules", "classic-maps", "classic-ui", "loot-filter")])
        self.assertIn("PluginFlags::ModScopedOnly",
                      (ROOT / "third_party/loot-filter/plugins/pyre-lootfilter/src/plugin.cpp").read_text("utf-8"))

if __name__ == "__main__":
    unittest.main()

