"""Offline tests for the SP3 allocation and scheduler observers."""

import unittest
from unittest.mock import patch

import c2trace
import cut_trace
import observe
import pool_trace
import register_trace
import sched_model
import split_trace


class PoolTests(unittest.TestCase):
    def test_opcode_veto_and_virtual_zero_forms(self):
        zero = dict(tag=7, value=0)
        virtual = dict(tag=1, kind=3)
        live_range = dict(tag=1, kind=2)
        self.assertEqual(pool_trace.predict(dict(op=4, reads=[], writes=[])), (0, "opcode"))
        self.assertEqual(pool_trace.predict(dict(op=1, reads=[zero], writes=[virtual])),
                         (0, "zero-copy-virtual"))
        self.assertEqual(pool_trace.predict(dict(op=0x2f, reads=[virtual, zero], writes=[])),
                         (0, "zero-rhs-virtual"))
        self.assertEqual(pool_trace.predict(dict(op=0x2f, reads=[live_range, zero], writes=[])),
                         (1, "default"))
        self.assertEqual(pool_trace.predict(dict(op=0x2f, reads=[zero, virtual], writes=[])),
                         (1, "default"))

    def test_fixed_result_is_descriptor_specific(self):
        row = dict(op=0x32, reads=[], writes=[dict(tag=1, kind=1, value=0x494938)])
        self.assertEqual(pool_trace.predict(row), (0, "fixed-result"))
        row["writes"][0]["value"] = 0x49493c
        self.assertEqual(pool_trace.predict(row), (1, "default"))


class SplitTests(unittest.TestCase):
    def test_cut_separates_endpoints_across_cfg(self):
        rows = [dict(block=0, incoming=False, outgoing=True, cut=False, pred=[], succ=[1]),
                dict(block=1, incoming=True, outgoing=True, cut=True, pred=[0], succ=[2]),
                dict(block=2, incoming=True, outgoing=False, cut=False, pred=[1], succ=[])]
        self.assertEqual(split_trace.partition(rows), [[(0, "o"), (1, "i")], [(1, "o"), (2, "i")]])
        rows[1]["cut"] = False
        self.assertEqual(split_trace.partition(rows), [[(0, "o"), (1, "i"), (1, "o"), (2, "i")]])

    def test_backward_masks_and_optional_pass(self):
        fields = dict.fromkeys(split_trace.FLOW_FIELDS, 0)
        data = {0: dict(fields), 1: dict(fields)}
        data[0][0x2c] = 4
        data[1][0x30] = data[1][0x38] = 4
        data[1][0x50] = 8
        pred, succ = {0: [], 1: [0]}, {0: [1], 1: []}
        masks, rounds = split_trace.flow([0, 1], data, pred, succ, True)
        self.assertEqual(masks, {0: {0x24: 0, 0x28: 4, 0x50: 8},
                                 1: {0x24: 4, 0x28: 0, 0x50: 0}})
        self.assertEqual(len(rounds), 3)
        self.assertEqual(data[1][0x50], 8)


class CutAndRegisterTests(unittest.TestCase):
    def test_forced_range_is_added_after_exclusion(self):
        self.assertEqual(cut_trace.cut_members({2, 4, 8}, {2}, {4}, {4, 9}), [4, 8, 9])

    def test_saved_threshold_and_order(self):
        self.assertEqual(register_trace.saved_demotions([8, 7, 4, 6], {4: -1, 6: 3, 7: 4, 8: 2}),
                         [8, 4])

    def test_eviction_skips_a_temp_read_by_the_current_tuple(self):
        memory = {
            0x100 + 0xc: 0x200, 0x100 + 0x18: 0x400,
            0x200 + 0xc: 0x300, 0x200 + 8: 0x10b, 0x200 + 0x1c: 0x420,
            0x300 + 8: 0x18,
            0x400 + 8: 1, 0x400 + 0x18: 0x500,
            0x420: 0x440, 0x420 + 8: 1, 0x420 + 0x18: 0x520,
            0x440 + 8: 1, 0x440 + 0x18: 0x540,
            0x500 + 4: 3, 0x500 + 0x1c: 7,
            0x520 + 4: 3, 0x520 + 0x1c: 9,
            0x540 + 4: 3, 0x540 + 0x1c: 7,
            0x494350: 2,
        }

        class FakeProcess:
            def u32(self, addr):
                return memory.get(addr, 0)

            def u8(self, addr):
                aligned = addr & ~3
                return self.u32(aligned) >> (8 * (addr - aligned)) & 255

        candidate, path = register_trace.predict_eviction(FakeProcess(), 0x100, 2)
        self.assertEqual(candidate, dict(operand="0x520", identity=9, cls=2))
        self.assertEqual(len(path), 1)


def graph_node(ptr, ordinal, edges=(), incoming=0, height=0, flags=0,
               pair_class=0, tuple_flags=0, synthetic=False):
    return dict(ptr=ptr, ordinal=ordinal,
                edges=[dict(dest=dest, latency=latency, kind=0) for dest, latency in edges],
                outgoing=len(edges), incoming=incoming, soft_incoming=0,
                height=height, flags=flags, earliest=0, issue_cost=1, pair_class=pair_class,
                tuple=None if synthetic else dict(op=1, flags=tuple_flags))


class SchedulerTests(unittest.TestCase):
    weights = [-1, 13, -5, -1, -2, 16, 16, 0]

    def test_priority_and_pairing_use_exact_type_nibble(self):
        numeric = graph_node("a", 1, height=1, flags=0x40, tuple_flags=0x5004010b)
        floating = graph_node("b", 2, height=1, flags=0x40, tuple_flags=0x4004010b)
        self.assertEqual(sched_model.priority(numeric, self.weights), 1 << 13)
        self.assertEqual(sched_model.priority(floating, self.weights), (1 << 13) + (1 << 16))
        self.assertTrue(sched_model.can_pair(numeric, floating))

    def test_insert_preserves_existing_exact_tie(self):
        before = [dict(ptr="a", priority=3, ordinal=3), dict(ptr="b", priority=2, ordinal=4)]
        self.assertEqual(sched_model.insertion(before, dict(ptr="c", priority=3, ordinal=3)),
                         ["a", "c", "b"])
        self.assertEqual(sched_model.insertion(before, dict(ptr="c", priority=3, ordinal=2)),
                         ["c", "a", "b"])

    def test_schedule_respects_latency_and_reports_soft_edge_boundary(self):
        nodes = [graph_node("start", 0, [("a", 0)], height=6, flags=8, synthetic=True),
                 graph_node("a", 1, [("b", 3)], incoming=1, height=5, flags=8),
                 graph_node("b", 2, [("end", 0)], incoming=1, height=1, flags=8),
                 graph_node("end", 3, incoming=1, flags=8, synthetic=True)]
        for node in nodes:
            node["base_priority"] = node["priority"] = sched_model.priority(node, self.weights)
        window = dict(stage="window", window=1, nodes=nodes, weights=self.weights,
                      issue_width=2, model=2, preallocation=0)
        prediction = sched_model.schedule(window)
        self.assertEqual(prediction, {"choices": [(0, 1), (3, 2)]})
        nodes[2]["soft_incoming"] = 1
        self.assertIn("excluded", sched_model.schedule(window))

    def test_height_one_at_nonsynthetic_sink(self):
        nodes = [graph_node("start", 0, [("work", 0)], height=2, flags=8, synthetic=True),
                 graph_node("work", 1, incoming=1, height=1, flags=8),
                 graph_node("end", 2, synthetic=True)]
        for node in nodes:
            node["base_priority"] = sched_model.priority(node, self.weights)
        window = dict(stage="window", window=1, nodes=nodes, weights=self.weights,
                      prediction_before_schedule=dict(excluded="test local model"))
        counts, _, errors = sched_model.validate([window, dict(stage="window-end", window=1)])
        self.assertEqual(counts["height"], 3)
        self.assertFalse(errors)


class ObserverCliTests(unittest.TestCase):
    def test_observer_arguments(self):
        parser = c2trace.build_parser()
        for command in ("pool", "split", "cut", "sched", "costs", "registers"):
            with self.subTest(command=command):
                args = parser.parse_args([command, "control", "Name", "--module", "Server.dll",
                                          "--json", "out.json"])
                self.assertEqual((args.name, args.symbol, args.module, args.suite, args.json_out),
                                 ("control", "Name", "Server.dll", "engine", "out.json"))

    def test_replay_rejects_an_unstamped_capture_before_cloning(self):
        with patch.object(c2trace, "_load_capture", return_value=(None, {}, None)), \
                patch.object(observe.alloc, "clone") as clone:
            with self.assertRaisesRegex(ValueError, "matching SP3 hash"):
                observe.Replay("old", "Function", "split")
            clone.assert_not_called()


if __name__ == "__main__":
    unittest.main()
