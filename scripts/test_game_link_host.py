"""Regression controls for the provisional game linker host."""
import hashlib
import os
import re
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import build
from measure import TARGETS


class GameLinkHostTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.vc = self.root / 'tools' / 'msvc5_sp3' / 'VC'
        self.linker = self.vc / 'BIN' / 'link.exe'
        self.crt = self.vc / 'REDIST' / 'msvcrt.dll'
        self.binaries = {self.linker: b'pinned linker', self.crt: b'pinned runtime'}
        for path, data in self.binaries.items():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        self.env = {'PATH': str(self.linker.parent), 'MSVC_ROOT': str(self.vc.parent)}
        self.stage_root = self.root / 'build' / 'link-host'
        pins = patch.multiple(build, ROOT=str(self.root),
                              VC5_SP3_LINK_SHA256=hashlib.sha256(self.binaries[self.linker]).hexdigest(),
                              VC5_SP3_HOST_CRT_SHA256=hashlib.sha256(self.binaries[self.crt]).hexdigest())
        pins.start()
        self.addCleanup(pins.stop)

    def test_target_defaults_and_linker_overrides(self):
        historical = {'object_2.1', 'object_nm', 'blood2sv_2.1', 'b2nmsrv_nm'}
        for name, project, *_ in TARGETS:
            with self.subTest(target=name):
                expected = 'vc5-sp3' if name in historical else 'stock'
                self.assertEqual(build.game_link_host(project, 'msvc5_sp3', self.env), expected)
                self.assertEqual(build.game_link_host(project, 'msvc5_sp3', self.env, stock=True), 'stock')
                self.assertEqual(build.game_link_host(project, 'msvc5_sp2', self.env), 'stock')
                self.assertEqual(build.game_link_host(project, 'msvc5_sp3', dict(self.env, B2_LINK_DIR='overlay')), 'stock')
        with build.game_link_executable(self.env, 'stock') as executable:
            self.assertEqual(Path(executable), self.linker)
        self.assertFalse(self.stage_root.exists())

    def test_stages_byte_identical_copies_in_private_directories(self):
        with build.game_link_executable(self.env, 'vc5-sp3') as first:
            stage = Path(first).parent
            self.assertEqual(stage.parent, self.stage_root)
            self.assertEqual({p.name for p in stage.iterdir()}, {'link.exe', 'msvcrt.dll', 'link.exe.local'})
            self.assertEqual((stage / 'link.exe.local').read_bytes(), b'')
            for source, data in self.binaries.items():
                self.assertEqual((stage / source.name).read_bytes(), data)
                self.assertFalse(os.path.samefile(stage / source.name, source))
            with build.game_link_executable(self.env, 'vc5-sp3') as second:
                self.assertNotEqual(first, second)
            self.assertTrue(Path(first).exists())
        self.assertEqual(list(self.stage_root.iterdir()), [])
        self.assertFalse(self.linker.with_name('link.exe.local').exists())

    def test_refuses_either_hash_mismatch_before_launch(self):
        for path, data in self.binaries.items():
            with self.subTest(path=path.name):
                path.write_bytes(data + b' changed')
                try:
                    with self.assertRaisesRegex(ValueError, rf'(?i)SHA-256 mismatch.*{re.escape(path.name)}'):
                        with build.game_link_executable(self.env, 'vc5-sp3'):
                            self.fail('unexpected linker launch')
                finally:
                    path.write_bytes(data)
                self.assertEqual(list(self.stage_root.iterdir()), [])


if __name__ == '__main__':
    unittest.main()
