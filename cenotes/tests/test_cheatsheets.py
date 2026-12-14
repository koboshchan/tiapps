"""The two PDF-derived study notes must remain readable without panning."""
import struct
import unittest
from pathlib import Path
from tools.convert import layout_markdown
from markdown_it import MarkdownIt

ROOT = Path(__file__).resolve().parents[1]

class CheatSheetTests(unittest.TestCase):
    def test_small_screen_bounds_and_no_raw_math(self):
        expected = {
            "ap-csa-cheat-sheet.md": "AP CSA Cheat Sheet",
            "physics-kinematic-graphs.md": "Physics: Kinematic Graphs",
        }
        for filename, title in expected.items():
            with self.subTest(note=filename):
                source = (ROOT / "notes" / filename).read_text()
                actual, layout = layout_markdown(source)
                self.assertEqual(actual, title)
                self.assertLessEqual(layout.width, 312)
                for op in layout.ops:
                    kind, q = op[0], op[3:]
                    x, y = struct.unpack_from("<HH", q)
                    if kind == 1:
                        text = q[6:]
                        self.assertNotIn(b"$", text)
                        self.assertNotIn(b"\\", text)
                        edge = x + len(text) * 6
                    elif kind == 2:
                        edge = max(x, struct.unpack_from("<H", q, 4)[0])
                    else:
                        edge = x + struct.unpack_from("<H", q, 4)[0]
                    self.assertLessEqual(edge, 306, (filename, kind, x, y, edge))

    def test_java_snippets_are_narrow(self):
        source = (ROOT / "notes/ap-csa-cheat-sheet.md").read_text()
        fences = [t for t in MarkdownIt().parse(source) if t.type == "fence"]
        self.assertGreater(len(fences), 20)
        for fence in fences:
            self.assertEqual(fence.info, "java")
            self.assertLessEqual(max(map(len, fence.content.splitlines())), 46)

    def test_physics_keeps_all_six_motion_tables(self):
        source = (ROOT / "notes/physics-kinematic-graphs.md").read_text()
        self.assertEqual(source.count("| Graph | Shape |"), 6)
        self.assertIn("| Shape | Area |", source)
        self.assertEqual(source.count("## Trap "), 6)
