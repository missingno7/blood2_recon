"""Small, c2-free tests for the lane CLI and COFF symbol selection."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "c2trace"))
import c2trace


class C2TraceCliTests(unittest.TestCase):
    def test_capture_arguments(self):
        args = c2trace.build_parser().parse_args(
            ["capture", "huffman", "Huffman.cpp", "--module", "Client.exe", "--src", "candidate.cpp"])
        self.assertEqual(args.command, "capture")
        self.assertEqual(args.name, "huffman")
        self.assertEqual(args.tu, "Huffman.cpp")
        self.assertEqual(args.module, "Client.exe")
        self.assertEqual(args.src, "candidate.cpp")

    def test_shift_arguments_default_module(self):
        args = c2trace.build_parser().parse_args(["shift", "huffman", "PopSmallest"])
        self.assertEqual(args.command, "shift")
        self.assertEqual(args.module, None)

    def test_symbol_resolution(self):
        names = [
            "?PopSmallest@@YAPAVHBNode@@AAV?$CMoArray@PAVHBNode@@VDefaultCache@@@@@Z",
            "?PushSmallest@@YAXXZ",
        ]
        self.assertEqual(c2trace.resolve_symbol(names[0], names), names[0])
        self.assertEqual(c2trace.resolve_symbol("PopSmallest", names), names[0])
        with self.assertRaises(ValueError):
            c2trace.resolve_symbol("Smallest", names)


if __name__ == "__main__":
    unittest.main()
