"""Small, c2-free tests for the lane CLI and COFF symbol selection."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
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
        self.assertEqual(args.suite, "engine")

    def test_drivers_suite_arguments(self):
        parser = c2trace.build_parser()
        commands = {
            "capture": ["capture", "ima", "ima.cpp"],
            "assigns": ["assigns", "ima", "AddPlayList"],
            "shift": ["shift", "ima", "AddPlayList"],
            "colour": ["colour", "ima", "AddPlayList"],
            "keys": ["keys", "ima", "AddPlayList"],
            "predict": ["predict", "ima", "AddPlayList"],
            "sweep": ["sweep", "ima", "AddPlayList"],
        }
        for name, argv in commands.items():
            with self.subTest(command=name):
                args = parser.parse_args(argv + ["--suite", "drivers", "--module", "ima.dll"])
                self.assertEqual(args.suite, "drivers")
                self.assertEqual(args.module, "ima.dll")

    def test_drivers_manifest_tu_and_vc5_settings(self):
        manifest, tu = c2trace._find_tu("ima.cpp", "ima.dll", "drivers")
        self.assertEqual(tu["source"], c2trace.vc5phase.suites.migrated_path("recon/drivers/DE/Build/ima/ima.cpp"))
        self.assertEqual(tu["modules"], ["ima.dll"])
        self.assertEqual(manifest["modules"]["ima.dll"]["toolchain"], "msvc5_sp3")
        self.assertIn("/GX /O2", manifest["modules"]["ima.dll"]["cflags"])
        env, command = c2trace.vc5phase._cmdline(manifest, tu, "ima.dll", exact=True)
        self.assertIn("/GX", command)
        self.assertIn("/O2", command)
        registry = c2trace.vc5phase.suites
        cfg = manifest["modules"]["ima.dll"]
        dirs = cfg["include_dirs"] + tu.get("include_dirs", manifest["include_dirs"])
        self.assertEqual([command[i+1] for i, flag in enumerate(command) if flag == "/I"],
                         [registry.include_path(registry.ROOT, d) for d in dirs])
        self.assertNotIn("C:\\Users\\", env.get("INCLUDE", ""))

    def test_engine_manifest_and_command_are_unchanged(self):
        old_manifest, old_tu = c2trace.vc5phase._tu("Client.exe", "Huffman.cpp")
        new_manifest, new_tu = c2trace._find_tu("Huffman.cpp", "Client.exe", "engine")
        self.assertEqual(new_manifest, old_manifest)
        self.assertEqual(new_tu, old_tu)
        old_env, old_command = c2trace.vc5phase._cmdline(old_manifest, old_tu, "Client.exe")
        new_env, new_command = c2trace.vc5phase._cmdline(new_manifest, new_tu, "Client.exe")
        self.assertEqual(new_env, old_env)
        self.assertEqual(new_command, old_command)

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
