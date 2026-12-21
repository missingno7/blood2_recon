"""Regression controls for exploratory object cache keys without historical compilers."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import scratch as S


class ObjectCacheTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        self.a, self.b = self.folder / 'build-a', self.folder / 'build-b'
        self.cache = self.folder / 'cache'
        self.cl = self.folder / 'cl.exe'
        self.cl.write_bytes(b'VC5 fixture')
        self.pins = dict(S._VC5_SP3, **{'cl.exe': S.A.sha(self.cl.read_bytes())})
        patcher = patch.object(S, '_VC5_SP3', self.pins)
        patcher.start()
        self.addCleanup(patcher.stop)
        deps = patch.object(S.A, 'compiler_dependencies', return_value={
            str(self.folder / name): digest for name, digest in self.pins.items()
        })
        deps.start()
        self.addCleanup(deps.stop)
        for root, temp_name in ((self.a, 'tmp-a'), (self.b, 'tmp-b')):
            for directory in ('source', 'inc', 'env-inc', 'obj', temp_name):
                (root / directory).mkdir(parents=True)
        self.write_both('source/test.cpp', '#include <header.h>\nint f() { return VALUE; }\n')
        self.write_both('inc/header.h', '#include <value.h>\n')
        self.write_both('env-inc/value.h', '#define VALUE 5\n')

    def write_both(self, relative, text):
        for root in (self.a, self.b):
            (root / relative).write_text(text, encoding='ascii')

    def command(self, root, flags=()):
        obj = root / 'obj' / 'test.obj'
        cmd = [str(self.cl), '/nologo', '/MT', '/O2', *flags, '/I' + str(root / 'inc'),
               '/c', '/Fo' + str(obj), 'test.cpp']
        tmp = str(root / ('tmp-' + root.name[-1]))
        env = {'TEMP': tmp, 'TMP': tmp, 'INCLUDE': str(root / 'env-inc')}
        return cmd, obj, root / 'source', env

    def key(self, root, flags=()):
        cmd, _, cwd, env = self.command(root, flags)
        return S._Guard(root, self.cache)._key(cmd, cwd, env)

    def test_reuses_object_across_roots_and_rebuilds_after_header_edit(self):
        def compile_fixture(cmd, **kwargs):
            obj = next(arg[3:] for arg in cmd if arg.startswith('/Fo'))
            root = Path(kwargs['cwd']).parent
            Path(obj).write_bytes((root / 'env-inc/value.h').read_bytes())
            return S.subprocess.CompletedProcess(cmd, 0, 'test.cpp\n', '')

        with patch.object(S.subprocess, 'run', side_effect=compile_fixture) as run:
            for index, root in enumerate((self.a, self.b, self.b), 1):
                if index == 3:
                    (root / 'env-inc/value.h').write_bytes(b'#define VALUE 6\n')
                cmd, obj, cwd, env = self.command(root)
                guard = S._Guard(root, self.cache)
                result = guard.run(cmd, cwd=cwd, env=env)
                self.assertEqual(result.returncode, 0)
                self.assertEqual((guard.hits, guard.misses), (1, 0) if index == 2 else (0, 1))
                self.assertEqual(obj.read_bytes(), (root / 'env-inc/value.h').read_bytes())
            self.assertEqual(run.call_count, 2)

    def test_path_embedding_options_keep_absolute_keys(self):
        for flags in (('/Z7',), ('/Zi',), ('/Fddebug.pdb',), ('/FRunit.sbr',),
                      ('/FAs', '/Fafile.asm'), ('/FC',)):
            with self.subTest(flags=flags):
                left, right = self.key(self.a, flags), self.key(self.b, flags)
                self.assertIsNotNone(left)
                self.assertIsNotNone(right)
                self.assertNotEqual(left, right)

    def test_nested_header_path_macro_and_token_paste_keep_absolute_keys(self):
        cases = (b'__FILE__', b'__FI\\\nLE__',
                 b'#define PATH(a, b) a##b\nPATH(__FI, LE__)')
        for text in cases:
            with self.subTest(text=text):
                self.write_both('env-inc/value.h', text.decode('ascii') + '\n')
                left, right = self.key(self.a), self.key(self.b)
                self.assertIsNotNone(left)
                self.assertIsNotNone(right)
                self.assertNotEqual(left, right)

    def test_debug_guards_require_known_release_defines(self):
        self.write_both('env-inc/value.h', '#ifndef ASSERT\n#ifdef _DEBUG\n'
                        '#define ASSERT __FILE__\n#else\n#define ASSERT 0\n#endif\n#endif\n')
        release = ('/D', 'NDEBUG')
        self.assertEqual(self.key(self.a, release), self.key(self.b, release))
        self.assertNotEqual(self.key(self.a), self.key(self.b))
        debug = (*release, '/D_DEBUG')
        self.assertNotEqual(self.key(self.a, debug), self.key(self.b, debug))
        self.write_both('inc/header.h', '#define _DEBUG 1\n#include <value.h>\n')
        self.assertNotEqual(self.key(self.a, release), self.key(self.b, release))

    def test_quoted_include_checks_open_parent_before_include_dirs(self):
        self.write_both('source/test.cpp', '#include <header.h>\n')
        self.write_both('inc/header.h', '#include "value.h"\n')
        self.write_both('source/value.h', '__FILE__\n')
        self.assertNotEqual(self.key(self.a), self.key(self.b))

    def test_vc5_comments_and_splices_do_not_hide_includes(self):
        self.write_both('env-inc/value.h', '__FILE__\n')
        for source in ('#/* multi\nline */include <header.h>\n',
                       '#define EMPTY \\ \n#include <header.h>\n'):
            with self.subTest(source=source):
                self.write_both('source/test.cpp', source)
                left, right = self.key(self.a), self.key(self.b)
                self.assertIsNotNone(left)
                self.assertIsNotNone(right)
                self.assertNotEqual(left, right)

    def test_untracked_dependencies_skip_the_cache(self):
        self.assertIsNone(self.key(self.a, ('/FIforced.h',)))
        self.write_both('source/test.cpp', '#define NAME "header.h"\n#include NAME\n')
        self.assertIsNone(self.key(self.a))

    def test_icl_compiles_bypass_the_cache(self):
        cmd, _, cwd, env = self.command(self.a)
        cmd[0] = str(self.folder / 'icl.exe')
        guard = S._Guard(self.a, self.cache)
        with patch.object(guard, '_key', side_effect=AssertionError('unexpected cache lookup')), \
                patch.object(S.compiler_process, 'compile', return_value=S.subprocess.CompletedProcess(cmd, 0)) as run:
            guard.run(cmd, cwd=cwd, env=env)
            guard.run(cmd, cwd=cwd, env=env)
        self.assertEqual((guard.hits, guard.misses), (0, 2))
        self.assertEqual(run.call_count, 2)


if __name__ == '__main__':
    unittest.main()
