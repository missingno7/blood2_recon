"""Replay locked PopSmallest count predictions without launching c2."""
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import counter

FIXTURE = Path(__file__).resolve().parent / "fixtures" / "pop-smallest-validation.json"


class PopSmallestPredictionReplay(unittest.TestCase):
    def test_all_locked_predictions_match_validation(self):
        data = json.loads(FIXTURE.read_text(encoding="utf-8"))
        self.assertEqual(data["source_sha256"]["predictions-pop-locked.json"],
                         "907f9a9469da8efbee445cdd2bb28a5894e6cc8010280a075a861b0878edb884")
        ids = data["deciding_ids"]
        self.assertEqual(ids, {"nodes": 30767, "loop_index": 30769, "iSmallest": 30770})
        self.assertEqual(len(data["rows"]), 40)
        native_windows = []
        for row in data["rows"]:
            k, delta = row["k"], row["id_shift"]
            self.assertEqual(delta, 0 if k == 0 else k + 1)
            nodes = counter.fold(ids["nodes"] + delta)
            a = nodes ^ counter.fold(ids["loop_index"] + delta) ^ 0x15
            b = nodes ^ counter.fold(ids["iSmallest"] + delta) ^ 0x15
            comparison = counter.sign(a, b)
            predicted_sib = 0x19 if comparison > 0 else 0x0B
            with self.subTest(k=k):
                self.assertEqual((a, b), (row["a"], row["b"]))
                self.assertEqual(predicted_sib, row["predicted_sib"])
                self.assertEqual(predicted_sib, row["actual_sib"])
                self.assertTrue(row["passed"])
            if predicted_sib == 0x19:
                native_windows.append(k)
        self.assertEqual(native_windows, [5, 13, 21, 37])
        self.assertNotIn(29, native_windows)


if __name__ == "__main__":
    unittest.main()
