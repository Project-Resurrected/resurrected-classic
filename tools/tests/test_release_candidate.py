"""What the release candidate command refuses. No build and no game needed."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import release_candidate as rc


class ReleaseCandidateTests(unittest.TestCase):
    def test_a_tree_with_changes_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(["git", "init", "-q", tmp], check=True)
            (root / "a").write_text("1")
            with self.assertRaises(rc.Refused):
                rc.committed(root)  # an untracked file
            rc.git("add", "a", root=root)
            rc.git("-c", "user.name=t", "-c", "user.email=t@example.com", "commit", "-qm", "a", root=root)
            self.assertEqual(len(rc.committed(root)), 40)
            (root / "a").write_text("2")
            with self.assertRaises(rc.Refused):
                rc.committed(root)

    def test_a_failing_step_stops_the_later_ones(self):
        with tempfile.TemporaryDirectory() as tmp:
            good = [rc.PYTHON, "-c", "pass"]
            bad = [rc.PYTHON, "-c", "print('gate says no'); raise SystemExit(1)"]
            later = [rc.PYTHON, "-c", "open('ran', 'w')"]
            rc.run_steps([[good]], Path(tmp))
            with self.assertRaisesRegex(rc.Refused, "gate says no"):
                rc.run_steps([[good, bad], [later]], Path(tmp))
            self.assertFalse((Path(tmp) / "ran").exists())

    def test_another_loot_filter_is_refused(self):
        dll = rc.ROOT / "plugin/loot-filter/loot-filter.dll"
        rc.check_loot_filter(dll)
        with tempfile.TemporaryDirectory() as tmp:
            other = Path(tmp) / dll.name
            other.write_bytes(dll.read_bytes() + b"x")
            with self.assertRaisesRegex(rc.Refused, "pin.json"):
                rc.check_loot_filter(other)

    def test_a_package_without_the_filters_page_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            mod = Path(tmp)
            with self.assertRaisesRegex(rc.Refused, "aa-settings-host.dll.*lootfilterhd.json.*beam.particles"):
                rc.check_loot_filter_files(mod)


if __name__ == "__main__":
    unittest.main()
