"""Tests of scripts/function_order.py."""

import unittest

import function_order as fo


def rows(*items):
    return [{'section': '.text', 'kind': 'function', 'owner': owner, 'symbols': list(symbols), 'rva': rva}
            for rva, owner, symbols in items]


class FunctionOrderTest(unittest.TestCase):
    def test_smallest_set_to_move(self):
        self.assertEqual(fo.out_of_order([1, 2, 3]), [])
        self.assertEqual(fo.out_of_order([1, 9, 2, 3]), [1])
        self.assertEqual(fo.out_of_order([]), [])

    def test_difference_names_the_original_neighbours(self):
        report = {'ranges': {'original': rows((1, 'a.obj', ['x']), (2, 'a.obj', ['y']), (3, 'a.obj', ['z'])),
                             'linked': rows((1, 'a.obj', ['x']), (2, 'a.obj', ['z']), (3, 'a.obj', ['y']))}}
        (name, count, found), = fo.order_differences(report)
        self.assertEqual((name, count, len(found)), ('a.obj', 3, 1))
        self.assertIn(found[0], [('y', 2, 'x', 'z'), ('z', 3, 'y', None)])

    def test_order_equal(self):
        same = rows((1, 'a.obj', ['x']), (2, 'a.obj', ['y']))
        self.assertEqual(fo.order_differences({'ranges': {'original': same, 'linked': same}}), [])

    def test_copy_kept_from_another_object_is_not_part_of_the_order(self):
        report = {'ranges': {'original': rows((1, 'b.obj, a.obj', ['f']), (2, 'b.obj', ['g']), (3, 'b.obj', ['h']),
                                              (4, 'a.obj', ['x']), (5, 'a.obj', ['y'])), 'linked': []}}
        self.assertEqual([r[0] for r in fo.original_orders(report)['a.obj']], [4, 5])
        self.assertEqual([r[0] for r in fo.original_orders(report)['b.obj']], [1, 2, 3])

    def test_cold_words_ignore_case_and_match_inside_a_word(self):
        self.assertEqual(fo.cold_word('?r_SetDefaultStates@@YAXXZ'), 'fault')
        self.assertEqual(fo.cold_word('?Init@CTable@@QAEXXZ'), 'init')
        self.assertIsNone(fo.cold_word('?r_DrawSprite@@YAXPAX@Z'))
        self.assertIsNone(fo.cold_word('__exit_callback_1'))

    def test_name_conflict_needs_an_ordinary_function_behind_it(self):
        middle = {'ranges': {'original': rows((1, 'a.obj', ['?SetDefault@@YAXXZ']), (2, 'a.obj', ['?Draw@@YAXXZ']))}}
        end = {'ranges': {'original': rows((1, 'a.obj', ['?Draw@@YAXXZ']), (2, 'a.obj', ['?SetDefault@@YAXXZ']))}}
        self.assertEqual(fo.name_conflicts(middle), [('a.obj', 1, '?SetDefault@@YAXXZ', 'fault')])
        self.assertEqual(fo.name_conflicts(end), [])


if __name__ == '__main__':
    unittest.main()
