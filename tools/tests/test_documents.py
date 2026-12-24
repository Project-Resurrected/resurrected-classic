"""Every relative link in the documents leads somewhere, in the repository and in the release archive."""
import re
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from release_candidate import PLAYER_DOCS


def links(document: Path) -> list[str]:
    text = re.sub(r"```.*?```", "", document.read_text("utf-8"), flags=re.S)
    found = re.findall(r"\]\(<?([^)>\s]+)>?\)|(?:href|src)=\"([^\"]+)\"", text)
    return [a or b for a, b in found if not re.match(r"[a-z]+:", a or b)]


def anchors(document: Path) -> set[str]:
    headings = re.findall(r"^#+ (.+)$", document.read_text("utf-8"), re.M)
    return {re.sub(r"[^\w\- ]", "", heading.lower()).replace(" ", "-") for heading in headings}


class DocumentTests(unittest.TestCase):
    def test_links_lead_somewhere(self):
        listed = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "*.md"], cwd=ROOT, check=True, capture_output=True,
                                text=True).stdout.split()
        documents = [ROOT / name for name in listed if not name.startswith("third_party/") and (ROOT / name).is_file()]
        self.assertGreater(len(documents), 10)
        for document in documents:
            for link in links(document):
                path, _, anchor = link.partition("#")
                target = (document.parent / path).resolve() if path else document
                with self.subTest(document=document.name, link=link):
                    self.assertTrue(target.exists())
                    if anchor:
                        self.assertIn(anchor, anchors(target))

    def test_links_work_in_the_archive_too(self):
        shipped = {ROOT / name for name in (*PLAYER_DOCS, "LICENSE", "NOTICE.md")}
        for document in sorted(path for path in shipped if path.suffix == ".md"):
            for link in links(document):
                path = link.partition("#")[0]
                with self.subTest(document=document.name, link=link):
                    self.assertIn((document.parent / path).resolve() if path else document, shipped)


if __name__ == "__main__":
    unittest.main()
