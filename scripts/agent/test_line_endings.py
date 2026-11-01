"""Candidate gate line-ending preservation checks."""
import shutil, tempfile, unittest
from pathlib import Path

import agentlib as A
import search as SE


class LineEndingTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix='line-endings-'))
        self.rel = 'recon/engine/line_endings.cpp'
        self.source = self.root / self.rel
        self.source.parent.mkdir(parents=True)

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def apply_patch(self, original, candidate):
        self.source.write_bytes(original)
        edit = {'file': self.rel, 'base_sha256': A.sha(original),
                'old': original.decode('latin-1'), 'new': candidate.decode('latin-1')}
        files, _ = A.apply_edits(self.root, [edit], {self.rel})
        return files[self.rel]

    def test_whole_tu_lf_to_crlf_is_refused(self):
        original = b'first\nsecond\n'
        self.source.write_bytes(original)
        candidate = self.root / 'candidate.cpp'
        candidate.write_bytes(b'first\r\nsecond\r\n')
        with self.assertRaisesRegex(ValueError, r'line_endings\.cpp: 2 unchanged lines.*edit bytes-wise'):
            SE.candidate_tree(self.root, {}, {'source': self.rel}, None, candidate, False)
        self.assertEqual(self.source.read_bytes(), original)

    def test_normalizing_mixed_endings_is_refused(self):
        original = b'first\r\nsecond\nthird\r\n'
        candidate = b'first\r\nsecond\r\nthird\r\n'
        with self.assertRaisesRegex(ValueError, r'line_endings\.cpp: 1 unchanged line.*edit bytes-wise'):
            self.apply_patch(original, candidate)

    def test_genuine_edit_preserving_existing_endings_is_accepted(self):
        original = b'first\r\nsecond\nthird\r\n'
        candidate = b'first\r\nchanged\nthird\r\n'
        self.assertEqual(self.apply_patch(original, candidate), candidate)

    def test_new_header_is_free_to_choose_endings(self):
        rel = 'recon/engine/include/new_line_endings.h'
        candidate = b'first\r\nsecond\n'
        files, created = A.apply_edits(
            self.root,
            [{'file': rel, 'create': True, 'old': '', 'new': candidate.decode('latin-1')}],
            set())
        self.assertEqual(files[rel], candidate)
        self.assertEqual(created, [rel])


if __name__ == '__main__':
    unittest.main()
