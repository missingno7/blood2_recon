"""Small negative controls for measurement and comparisons without a historical compiler."""
import contextlib
import io
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import type_layouts as T


def view(size, *members, file='s.h', lifetime=()):
    return {'S': [size, file, [[o, n, m, d, T.member_type(d, m, {})] for o, n, m, d in members], lifetime]}


def database(**units):
    return {'units': {key: {'types': types, 'omitted': []} for key, types in units.items()}}


P1, P2, Q1 = ('engine|a.cpp|Client.exe|a.obj', 'engine|b.cpp|Client.exe|b.obj',
              'renderer|c.cpp|soft.ren|c.obj')


def report(db, expected=None):
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        status = T.odr(True, db, db['units'] if expected is None else expected)
    return status, out.getvalue()


class Parser(unittest.TestCase):
    def test_function_pointer_members_and_parameters(self):
        src = '''struct S {
            int (__cdecl *call)(int n, unsigned char *p);
            int (S::*method)(char);
            void (*slots[3])(int);
            void ignored(int (*fn)(int));
            int a, b;
        };'''
        _, members, omitted, _, _, _ = list(T.structures(src))[0]
        self.assertEqual([m for m, _ in members], ['call', 'method', 'slots', 'a', 'b'])
        self.assertFalse(omitted)
        self.assertEqual(T.member_type(members[0][1], 'call', {}),
                         'int(__cdecl*)(int,unsigned_char*)')
        self.assertNotEqual(T.member_type(members[0][1], 'call', {}),
                            T.member_type('int (__stdcall *fn)(int, unsigned char*)', 'fn', {}))

    def test_records_without_scalar_members(self):
        src = '''struct Empty {};
            struct Outer {
                struct Inner { int a; } nested;
                union { int left; char right; struct { char r, g, b, a; } color; };
                int b:2;
            };
            template <class T> struct Generic { T m; };
            void f() { struct Local {}; }
        '''
        records = {record[0]: record for record in T.structures(src)}
        self.assertEqual(records['Empty'][1], [])
        self.assertIn('Outer::Inner', records)
        self.assertEqual([m for m, _ in records['Outer'][1]], ['nested', 'left', 'right', 'color'])
        self.assertEqual(records['Outer'][2], [('b', 'bit-field has no address or sizeof')])
        self.assertIn('template', records['Generic'][4])
        self.assertIn('block-local', records['Local'][4])

    def test_preprocessor_failure_rejects_even_partial_output(self):
        job = ('engine', {}, {'source': 'broken.cpp'}, 'Client.exe')
        with patch.object(T.restore.vc5phase, '_cmdline', return_value=({}, ['cl'])), \
             patch.object(T.restore.vc5phase, 'compile_slot', return_value=contextlib.nullcontext()), \
             patch.object(T.subprocess, 'run', return_value=subprocess.CompletedProcess(
                 ['cl'], 1, b'#line 1 "broken.cpp"\nstruct S{};', b'fatal error')):
            with self.assertRaisesRegex(ValueError, 'preprocessor failed'):
                T.definitions(job, Path('.'))

    def test_failed_probe_and_missing_coff_symbol(self):
        with tempfile.TemporaryDirectory() as d:
            tree = Path(d)
            (tree / 'a.cpp').write_bytes(b'struct S { int a; };')
            job = ('engine', {}, {'source': 'a.cpp'}, 'Client.exe')
            defs = {'S': dict(reason='', members=[('a', 'int a')], c_tag=False)}
            with patch.object(T.restore.vc5phase, '_compile_tu', return_value=(None, 'fatal compiler error')):
                with self.assertRaisesRegex(ValueError, 'probe compiler failed'):
                    T.probe(job, defs, tree, tree)
            self.assertEqual(list(tree.iterdir()), [tree / 'a.cpp'])
            obj = tree / 'mock.obj'
            obj.touch()
            with patch.object(T.coff, 'CoffObj', return_value=type('Obj', (), {'symbols': []})):
                with self.assertRaisesRegex(ValueError, 'missing probe COFF symbol'):
                    T.probe_values(obj, [0, 1])


class Compare(unittest.TestCase):
    def test_equal_compatible_spellings(self):
        for a, b in [('BYTE a[3]', 'unsigned char a[3]'), ('struct Node_t *a', 'Node_t* a'),
                     ('DWORD a', 'unsigned long a'), ('BOOL a', 'int a')]:
            db = database(**{P1: view(4, (0, 4, 'a', a)), P2: view(4, (0, 4, 'a', b))})
            self.assertEqual(report(db)[0], 0)

    def test_same_text_can_hide_size_or_width(self):
        one = view(8, (0, 4, 'x', 'Alias x'))
        for other, kind in [(view(4, (0, 4, 'x', 'Alias x')), 'size'),
                            (view(8, (0, 8, 'x', 'Alias x')), 'layout')]:
            status, out = report(database(**{P1: one, P2: other}))
            self.assertEqual(status, 1)
            self.assertIn(f'S\t{kind}\twithin', out)

    def test_incompatible_member_types_fail(self):
        for a, b in [('void *x', 'Node_t *x'), ('float x', 'int x'), ('long x', 'int x'),
                     ('unsigned char x[4]', 'Packet x')]:
            status, out = report(database(**{P1: view(4, (0, 4, 'x', a)), P2: view(4, (0, 4, 'x', b))}))
            self.assertEqual(status, 1)
            self.assertIn('S\ttypes\twithin', out)
        self.assertNotEqual(T.member_type('Alias x', 'x', {'Alias': 'float'}),
                            T.member_type('Alias x', 'x', {'Alias': 'int'}))

    def test_cross_program_same_size_and_different_types(self):
        status, out = report(database(**{P1: view(4, (0, 4, 'x', 'int x')), Q1: view(4, (0, 4, 'x', 'float x'))}))
        self.assertEqual(status, 1)
        self.assertIn('S\ttypes\tcross\tClient.exe, soft.ren', out)

    def test_conditional_virtual_and_conditional_member(self):
        plain = view(4, (0, 4, 'x', 'int x'))
        for variant, kind in [(view(4, (0, 4, 'x', 'int x'), lifetime=['~S', 'virtual']), 'lifetime'),
                              (view(8, (4, 4, 'x', 'int x'), lifetime=['~S', 'virtual']), 'size')]:
            status, out = report(database(**{P1: plain, P2: variant}))
            self.assertEqual(status, 1)
            self.assertIn(f'S\t{kind}\twithin', out)

    def test_missing_unit_and_unmeasured_member_are_errors(self):
        db = database(**{P1: view(4, (0, 4, 'x', 'int x'))})
        self.assertIn('missing unit', report(db, [P1, P2])[1])
        self.assertEqual(report(db, [P1, P2])[0], 1)
        db['units'][P1]['omitted'] = [['Other', 'unit.cpp', 'member', 'no member measurement']]
        self.assertEqual(report(db)[0], 1)
        db['units'][P1]['omitted'] = [['Other', 'unit.cpp', '', 'class template requires an instantiation']]
        self.assertEqual(report(db)[0], 0)

    def test_opaque_lifetime_debt(self):
        typed = view(4, (0, 4, 'm', 'Packet m'))
        typed['Packet'] = [4, 'packet.h', [], ['~Packet']]
        db = database(**{P1: typed, P2: view(4, (0, 4, 'm', 'BYTE m[4]')),
                         Q1: view(4, (0, 4, 'm', 'void *m')),
                         'renderer|d.cpp|soft.ren|d.obj': view(4, (0, 4, 'm', 'Packet *m'))})
        with patch.object(T, 'groups', return_value={'S': {'S'}, 'Packet': {'Packet'}}), \
             patch.object(T, 'write_table') as table, contextlib.redirect_stdout(io.StringIO()):
            T.lifetime_debt(db)
        self.assertEqual({row[4] for row in table.call_args.args[2]}, {'BYTE m[4]', 'void *m'})


class Canonical(unittest.TestCase):
    def row(self, member='x', ty='int', files='s.h'):
        return dict(zip(T.CANONICAL_FIELDS, ('S', 'Native', '4', member, '0', '4', ty, 'native declaration', files)))

    def test_canonical_rejects_unexplained_mismatch(self):
        db = database(**{P1: view(4, (0, 4, 'x', 'int x')), Q1: view(4, (0, 4, 'x', 'float x'), file='q.h')})
        self.assertTrue(list(T.canonical_errors(db, [self.row()], [P1, Q1])))
        self.assertTrue(list(T.canonical_errors(db, [self.row(files='s.h, q.h')], [P1, Q1])))
        self.assertEqual(list(T.canonical_errors(db, [self.row(), self.row(ty='?', files='q.h')], [P1, Q1])), [])
        db['units'][Q1]['types']['S'][2][0][2] = 'renamed'
        self.assertIn('unexplained member', '\\n'.join(T.canonical_errors(db, [self.row(), self.row(ty='?', files='q.h')], [P1, Q1])))


if __name__ == '__main__':
    unittest.main()
