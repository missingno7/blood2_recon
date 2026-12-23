"""The unoptimised comparison masks what differs between two builds of one source and nothing else."""
import sys, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import odcompare as O

PRO, END = b'\x55\x8b\xec\x83\xec\x08', b'\x8b\xe5\x5d\xc3'                    # push ebp; mov ebp,esp; sub esp,8 ... ret


def n(code, **k):
    return O.normal(PRO + code + END, **k)


class Normal(unittest.TestCase):
    def test_frame_places_count_by_first_use(self):
        a = n(b'\x89\x45\xfc\x89\x4d\xf8')                                       # mov [ebp-4],eax; mov [ebp-8],ecx
        b = n(b'\x89\x45\xf8\x89\x4d\xfc')
        self.assertEqual(a, b)
        self.assertNotEqual(a, n(b'\x89\x45\xfc\x89\x4d\xfc'))                   # one place used twice is another source

    def test_saved_registers_and_frame_size(self):
        self.assertEqual(O.normal(PRO + b'\x53\x56\x57' + b'\x5f\x5e\x5b' + END), O.normal(b'\x55\x8b\xec\x83\xec\x40' + END))

    def test_addresses_are_masked_but_constants_are_not(self):
        ours = n(b'\xa1\x00\x00\x00\x00', masked=[7])                             # mov eax,[relocated]
        theirs = n(b'\xa1\x10\x20\x00\x10', image=(0x10000000, 0x10100000))
        self.assertEqual(ours, theirs)
        self.assertNotEqual(n(b'\xb8\x01\x00\x00\x00'), n(b'\xb8\x02\x00\x00\x00'))

    def test_ratio_ignores_member_offsets_only(self):
        a, b = n(b'\x8b\x41\x10'), n(b'\x8b\x41\x14')                           # mov eax,[ecx+16] / [ecx+20]
        self.assertNotEqual(a, b)
        self.assertEqual(O.ratio(a, b), 1)
        self.assertLess(O.ratio(a, n(b'\x8b\x51\x10')), 1)                       # another register
        self.assertLess(O.ratio(n(b'\x8b\x45\x08'), n(b'\x8b\x45\x0c')), 1)      # another parameter


if __name__ == '__main__':
    unittest.main()
