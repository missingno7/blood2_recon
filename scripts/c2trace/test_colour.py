"""Replay the compact measured colouring fixtures; these tests do not launch c2."""
import gzip
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import colour
import c2trace

FIXTURE = Path(__file__).resolve().parent / "fixtures" / "colour-replay.json.gz"


class MeasuredDecisions(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with gzip.open(FIXTURE, "rt", encoding="utf-8") as stream:
            cls.data = json.load(stream)

    def test_captured_decisions(self):
        self.assertTrue(self.data["unperturbed_functions_equal"])
        counts = {"colour": 0, "sib": 0, "queue_insert": 0, "expression_compare": 0}
        for event in self.data["events"]:
            kind = event["kind"]
            counts[kind] += 1
            with self.subTest(capture=event["capture"], kind=kind):
                if kind == "colour":
                    scores = colour.predict_scores(event["node"], event["neighbour_inputs"])
                    self.assertEqual(scores, event["scores"])
                    self.assertEqual(scores, event["predicted_scores"])
                    self.assertEqual(colour.choose(event["order"], event["available"], scores),
                                     event["chosen"])
                    self.assertEqual(event["predicted"], event["chosen"])
                elif kind == "sib":
                    self.assertEqual(colour.predict_sib(event["base_encoding"],
                                                        event["index_encoding"],
                                                        event["scale_log2"]), event["observed"])
                elif kind == "queue_insert":
                    self.assertEqual(colour.insert_priority(event["node"], event["before"]),
                                     event["observed"])
                else:
                    left, right = event["left"]["sort_key"], event["right"]["sort_key"]
                    self.assertEqual((1 if left < right else -1 if left > right else 0) & 0xFFFFFFFF,
                                     event["observed"])
        self.assertEqual(counts, {"colour": 118, "sib": 76,
                                  "queue_insert": 221, "expression_compare": 4974})

    def test_causal_native_predictions(self):
        causal = {row["name"]: row for row in self.data["causal"]}
        for name in ("huff-k0-swap", "huff-k0-sort-probe", "wrap-r2-sclient-ctor-swap",
                     "soundmgr-ctor-swap"):
            self.assertEqual(causal[name]["differing_bytes"], 0)
            self.assertEqual(len(causal[name]["changed_functions"]), 1)
        for name in ("huff-k5-swap", "huff-k5-sort-probe"):
            self.assertEqual(causal[name]["differing_bytes"], 1)
            self.assertEqual(causal[name]["first_difference"], 33)
            self.assertEqual(len(causal[name]["changed_functions"]), 1)

    def test_unsigned_sort_and_signed_scores(self):
        self.assertEqual(colour.choose([7, 8, 4, 6], [4, 6, 7, 8], [0] * 9), 7)
        scores = [0] * 9
        scores[4] = 0xFFFFFFFF
        self.assertEqual(colour.choose([7, 8, 4, 6], [4, 6, 7, 8], scores), 4)
        a = {"lr": 1, "priority": -1, "tie_40": 999}
        b = {"lr": 2, "priority": 0, "tie_40": 1}
        c = {"lr": 3, "priority": 0, "tie_40": 1}
        self.assertEqual(colour.insert_priority(c, [b, a]), [c, b, a])

    def test_existing_cli_shapes(self):
        parser = c2trace.build_parser()
        commands = (
            ["build-stub"], ["capture", "x", "Huffman.cpp", "--module", "Client.exe"],
            ["capture-micro", "x", "x.cpp"], ["assigns", "x", "PopSmallest"],
            ["shift", "x", "PopSmallest"], ["map", "x", "PopSmallest", "0"],
            ["colour", "x", "PopSmallest", "--json", "x.json"],
            ["keys", "x", "PopSmallest"], ["predict", "x", "PopSmallest", "--native-profile"],
            ["force", "x", "PopSmallest", "1183", "1"],
            ["probe", "Huffman.cpp", "Client.exe", "5", "--at", "top"],
        )
        for argv in commands:
            with self.subTest(argv=argv):
                self.assertEqual(parser.parse_args(argv).command, argv[0])


if __name__ == "__main__":
    unittest.main()
