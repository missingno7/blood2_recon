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


    def test_probe_uses_declaration_spelling_after_a_late_macro(self):
        with tempfile.TemporaryDirectory() as d:
            tree = Path(d)
            (tree / 'a.cpp').write_bytes(b'struct S { int PlaySound; };\n#define PlaySound PlaySoundA\n')
            job = ('engine', {}, {'source': 'a.cpp'}, 'Client.exe')
            defs = {'S': dict(reason='', members=[('PlaySound', 'int PlaySound')], c_tag=False)}

            def compile_probe(manifest, unit, module, root, obj, **kwargs):
                raw = (Path(root) / unit['source']).read_bytes()
                self.assertLess(raw.index(b'#define PlaySound'), raw.index(b'#undef PlaySound'))
                self.assertLess(raw.index(b'#undef PlaySound'), raw.index(b'->PlaySound'))
                return obj, None

            with patch.object(T.restore.vc5phase, '_compile_tu', side_effect=compile_probe), \
                 patch.object(T, 'probe_values', return_value=[(0, 4, 0), (1, 0x1000, 4)]):
                self.assertEqual(T.probe(job, defs, tree, tree), ({'S': [4, {'PlaySound': [0, 4]}]}, {}))


class Compare(unittest.TestCase):
    def test_equal_compatible_spellings(self):
        for a, b in [('BYTE a[3]', 'unsigned char a[3]'), ('struct Node_t *a', 'Node_t* a'),
                     ('DWORD a', 'unsigned long int a'), ('BOOL a', 'int a')]:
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

    def opaque(self, member='x', offset='0', size='4', stands_for='void* => Node*', file='q.h'):
        return dict(zip(T.OPAQUE_FIELDS, ('S', file, member, offset, size, stands_for,
                                          'q.cpp does not declare Node')))

    def compare(self, db, rows, opaque):
        return '\n'.join(T.canonical_errors(db, rows, db['units'], opaque))

    def test_literal_array_extent_spellings(self):
        row = dict(self.row(ty='char[0xa-2]'), total_size='8', size='8')
        db = database(**{P1: view(8, (0, 8, 'x', 'char x[010]'))})
        self.assertEqual(self.compare(db, [row], []), '')
        self.assertTrue(self.compare(db, [dict(row, type_declaration='char[10]')], []))

    def test_opaque_member_is_an_exact_storage_substitution(self):
        rows = [self.row(ty='Node*', files='s.h, q.h')]
        native = view(4, (0, 4, 'x', 'Node *x'))
        opaque = [self.opaque()]
        valid = view(4, (0, 4, 'x', 'void *x'), file='q.h')
        self.assertEqual(self.compare(database(**{P1: native, Q1: valid}), rows, opaque), '')
        for variant in (view(4, (0, 2, 'x', 'void *x'), file='q.h'),
                        view(4, (1, 4, 'x', 'void *x'), file='q.h'),
                        view(4, (0, 4, 'renamed', 'void *renamed'), file='q.h'),
                        view(4, (0, 4, 'x', 'Other *x'), file='q.h'),
                        view(5, (0, 4, 'x', 'void *x'), file='q.h')):
            with self.subTest(variant=variant):
                self.assertTrue(self.compare(database(**{P1: native, Q1: variant}), rows, opaque))
        db = database(**{P1: native, Q1: valid})
        for altered in (self.opaque(offset='1'), self.opaque(size='3'),
                        self.opaque(member='renamed'), self.opaque(stands_for='void* => Other*')):
            with self.subTest(altered=altered):
                self.assertIn('unused opaque entry', self.compare(db, rows, [altered]))
        self.assertIn('duplicate opaque member', self.compare(db, rows, [*opaque, *opaque]))
        self.assertIn('unused opaque entry', self.compare(db, rows, [self.opaque(file='absent.h')]))

    def test_opaque_entry_can_be_used_in_only_one_configuration(self):
        rows = [self.row(ty='Node*', files='q.h')]
        typed = view(4, (0, 4, 'x', 'Node *x'), file='q.h')
        opaque = view(4, (0, 4, 'x', 'void *x'), file='q.h')
        self.assertEqual(self.compare(database(**{P1: typed, Q1: opaque}), rows, [self.opaque()]), '')
        self.assertIn('unused opaque entry', self.compare(database(**{P1: typed}), rows, [self.opaque()]))

    def test_reviewed_prefix_validates_extent_and_does_not_skip_fields(self):
        x = dict(self.row(files='s.h, q.h'), total_size='8')
        y = dict(self.row(member='y'), offset='4', total_size='8')
        rows = [x, y]
        native = view(8, (0, 4, 'x', 'int x'), (4, 4, 'y', 'int y'))
        prefix = view(4, (0, 4, 'x', 'int x'), file='q.h')
        tail = self.opaque(member='@tail', offset='4', size='4', stands_for='Native')
        db = database(**{P1: native, Q1: prefix})
        self.assertEqual(self.compare(db, rows, [tail]), '')
        self.assertIn('size 0x4, expected 0x8', self.compare(db, rows, []))
        self.assertIn('unused opaque entry', self.compare(db, rows, [dict(tail, size='3')]))
        self.assertIn('expected member x has no measurement',
                      self.compare(database(**{P1: native, Q1: view(4, file='q.h')}), rows, [tail]))
        self.assertTrue(self.compare(database(**{P1: native, Q1: view(8, (0, 4, 'x', 'int x'),
                                                                      file='q.h')}), rows, [tail]))

    def test_reviewed_trailing_array_prefix_keeps_exact_width(self):
        full = dict(self.row(ty='int[2]'), total_size='8', size='8')
        short = dict(self.row(ty='int[1]', files='q.h'), total_size='8')
        tail = self.opaque(member='@tail', offset='4', size='4', stands_for='Native')
        native = view(8, (0, 8, 'x', 'int x[2]'))
        prefix = view(4, (0, 4, 'x', 'int x[1]'), file='q.h')
        self.assertEqual(self.compare(database(**{P1: native, Q1: prefix}), [full, short], [tail]), '')
        incorrect = view(4, (0, 2, 'x', 'int x[1]'), file='q.h')
        self.assertIn('expected int[1] (4)',
                      self.compare(database(**{P1: native, Q1: incorrect}), [full, short], [tail]))
        self.assertIn('conflicting canonical identities',
                      self.compare(database(**{P1: native, Q1: prefix}), [full, short], []))

    def test_reviewed_span_cannot_rename_or_split_a_known_field(self):
        x = dict(self.row(), total_size='12')
        y = dict(self.row(member='y'), offset='4', total_size='12')
        z = dict(self.row(member='z', files='s.h, q.h'), offset='8', total_size='12')
        native = view(12, (0, 4, 'x', 'int x'), (4, 4, 'y', 'int y'), (8, 4, 'z', 'int z'))
        rows = [x, y, z]
        for width, allowed in ((8, True), (4, False), (6, False)):
            with self.subTest(width=width):
                placeholder = view(12, (0, width, 'padding', f'char padding[{width}]'),
                                   (8, 4, 'z', 'int z'), file='q.h')
                review = self.opaque(member='padding', size=str(width), stands_for=f'char[{width}] => @span Native')
                errors = self.compare(database(**{P1: native, Q1: placeholder}), rows, [review])
                self.assertEqual(not errors, allowed)

    def test_implicit_vptr_and_declaration_only_view(self):
        x = dict(self.row(ty='void*'), total_size='8')
        y = dict(self.row(member='y'), offset='4', total_size='8')
        rows = [x, y]
        db = database(**{P1: view(8, (4, 4, 'y', 'int y'), lifetime=['virtual']),
                         Q1: view(1, file='q.h')})
        # S is the C++ name of the record and Native its canonical owner.
        with patch.object(T, 'reviewed_views', return_value={'S': 'Native'}):
            vptr = self.opaque(stands_for='@vptr => void*', file='s.h')
            empty = self.opaque(member='@record', size='1', stands_for='Native')
            self.assertEqual(self.compare(db, rows, [vptr, empty]), '')
            self.assertIn('unused opaque entry', self.compare(db, rows, [vptr, dict(empty, size='4')]))
            db['units'][P1]['types']['S'][3] = []
            self.assertIn('expected member x has no measurement', self.compare(db, rows, [vptr, empty]))

    def test_image_and_translation_unit_selectors(self):
        standard = self.row()
        renderer = dict(self.row(member='renderer', ty='float', files='s.h@soft.ren|c.cpp'),
                        native_owner='NativeRenderer')
        db = database(**{P1: view(4, (0, 4, 'x', 'int x')), Q1: view(4, (0, 4, 'renderer', 'float renderer'))})
        self.assertEqual(self.compare(db, [standard, renderer], []), '')
        self.assertIn('canonical view has no measurement',
                      self.compare(db, [standard, dict(renderer, view_files='s.h@soft.ren|d.cpp')], []))


if __name__ == '__main__':
    unittest.main()
