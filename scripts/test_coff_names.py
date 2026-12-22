"""Exit callbacks of the Intel compiler carry a name that differs in every build; coff.py numbers them."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
import coff


def obj(*symbols):
    """An object with two code sections and the given (name, value, section, type, class) symbols."""
    head = 20 + 2 * 40
    out = struct.pack('<HHIIIHH', 0x14C, 2, 0, head, len(symbols), 0, 0)
    for _ in range(2):
        out += b'.text\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, 0, 0, 0, 0, 0, 0, 0x20)
    strings = b''
    for name, value, section, typ, cls in symbols:
        raw = name.encode()
        if len(raw) > 8:
            raw, strings = struct.pack('<II', 0, 4 + len(strings)), strings + raw + b'\0'
        out += raw.ljust(8, b'\0') + struct.pack('<IhHBB', value, section, typ, cls, 0)
    return out + struct.pack('<I', 4 + len(strings)) + strings


def names(*symbols):
    return [s['name'] for s in coff.CoffObj(obj(*symbols)).symbols]


class ExitCallbackNames(unittest.TestCase):
    def test_numbered_by_place_whatever_the_build_called_them(self):
        want = ['__exit_callback_2', '_f', '__exit_callback_1', '__exit_callback_3']
        for a, b, c in (('__16a12bd4', '__16a12f8c', '__16a13000'), ('__21a00f4', '__20bfff8', '__219fff8')):
            self.assertEqual(names((a, 16, 1, 0x20, 3), ('_f', 0, 1, 0x20, 2), (b, 0, 1, 0x20, 3), (c, 0, 2, 0x20, 3)), want)

    def test_a_single_callback_keeps_its_name(self):
        self.assertEqual(names(('__16a14558', 0, 1, 0x20, 3), ('_f', 0, 2, 0x20, 2)), ['__16a14558', '_f'])

    def test_other_symbols_are_left_alone(self):
        other = [('__16a14558', 0, 1, 0x20, 2), ('__16a14559', 0, 1, 0, 3), ('__16a1455a', 0, 0, 0x20, 3),
                 ('__fade', 0, 1, 0x20, 3), ('___sti__a_cpp_a50f668c', 0, 1, 0x20, 3), ('__16a1455b', 0, 2, 0x20, 3)]
        self.assertEqual(names(*other), [s[0] for s in other])


if __name__ == '__main__':
    unittest.main()
