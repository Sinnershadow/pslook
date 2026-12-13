import tempfile
import unittest
from pathlib import Path

from check_onionhen_independence import scan


class IndependenceAuditTests(unittest.TestCase):
    def test_clean_source_passes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "engine/pslook/ps5/src"
            source.mkdir(parents=True)
            (source / "main.cpp").write_text("int main() { return 0; }\n")
            self.assertEqual(scan(root), [])

    def test_direct_runtime_reference_is_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "engine/pslook/ps5/src"
            source.mkdir(parents=True)
            (source / "runtime.c").write_text('#include "onionhen/runtime.h"\n')
            failures = scan(root)
            self.assertEqual(len(failures), 1)
            self.assertIn("runtime.c:1", failures[0])

    def test_documentation_outside_source_tree_is_not_scanned(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            docs = root / "docs"
            docs.mkdir()
            (docs / "history.md").write_text("Removed OnionHEN runtime calls.\n")
            self.assertEqual(scan(root), [])


if __name__ == "__main__":
    unittest.main()
