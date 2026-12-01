"""Bounded model of the SP3 Pentium scheduler (OURS).

Ported from blupi_recon tools/c2trace/sched/model.py at
b536b151f97e5614168bfb1b04afde8e517c2a63.
"""

from copy import deepcopy


def shift(value, count):
    return (value << count) & 0xffffffff if count >= 0 else value >> -count


def floating(node):
    return bool(node["tuple"] and (node["tuple"]["flags"] >> 28) == 4)


def priority(node, weights):
    flags = node["flags"]
    terms = [shift(node["height"], weights[1]), shift(node["outgoing"], weights[2])]
    terms.extend(shift((flags >> bit) & 1, weights[index])
                 for bit, index in ((5, 5), (3, 3), (4, 0)))
    if floating(node):
        terms.append(shift((flags >> 6) & 1, weights[6]))
    return sum(terms) & 0xffffffff


def ready_key(node):
    return -node["priority"], node["ordinal"]


def insertion(before, node):
    # Python's stable sort preserves existing positions on exact ties.
    return [n["ptr"] for n in sorted([*before, node], key=ready_key)]


def can_pair(first, second):
    if floating(first):
        return first["pair_class"] == 0x102 and second["tuple"]["op"] == 0x5f
    return first["pair_class"] in (0, 0x100) and second["pair_class"] in (0, 0x200)


def pipe(event):
    node, resources = event["node"], event["resources"]
    kind = node["flags"] & 7
    if node["tuple"]["op"] == 0x46 and event["rep_block"] > 0:
        return -1

    def free(index):
        return index < len(resources) and resources[index]["busy"] < resources[index]["capacity"]

    if kind >= len(resources):
        return 0 if all(free(i) for i in range(len(resources))) else -1
    if not event["slot"]:
        return kind if free(kind) and free(kind + 1) else -1
    return kind + 1 if can_pair(event["first"], node) else -1


def schedule(window):
    """Predict all choices in an all-hard-edge, postallocation Pentium window."""
    if window["model"] != 2 or window["preallocation"] or window["weights"][4] >= 0:
        return dict(excluded="requires P5 postallocation with zero priority boost")
    nodes = deepcopy(window["nodes"])
    if len(nodes) < 2:
        return dict(excluded="missing synthetic start or end node")
    if any(n["soft_incoming"] or any(e["kind"] for e in n["edges"]) for n in nodes):
        return dict(excluded="soft or address-rewrite dependencies")
    if any(floating(n) for n in nodes):
        return dict(excluded="complete x87 schedule is uncalibrated")
    by_address = {n["ptr"]: n for n in nodes}
    ready, choices = [], []
    busy, capacities = [0] * 4, [1, 1, 3, 1]
    rep_block = 0

    def release(node, time=None):
        for edge in node["edges"]:
            dest = by_address[edge["dest"]]
            if time is not None:
                dest["earliest"] = max(dest["earliest"], time + edge["latency"])
            dest["incoming"] -= 1
            if dest["incoming"] == 0:
                ready.append(dest)
                ready.sort(key=ready_key)

    release(nodes[0])
    cycle = 0
    while ready and ready[0] is not nodes[-1]:
        if cycle > 100000:
            return dict(excluded="cycle limit")
        issued = []
        for slot in range(window["issue_width"]):
            winner = None
            for node in ready:
                if node is nodes[-1]:
                    break
                resources = [dict(busy=b, capacity=c) for b, c in zip(busy, capacities)]
                issue_pipe = pipe(dict(node=node, slot=slot, rep_block=rep_block,
                                       first=issued[0][0] if issued else None, resources=resources))
                if issue_pipe >= 0 and cycle + max(0, busy[issue_pipe]) >= node["earliest"]:
                    winner = node
                    break
            if winner is None:
                break
            ready.remove(winner)
            issued.append((winner, issue_pipe))
            choices.append((cycle, winner["ordinal"]))
            release(winner, cycle + max(0, busy[issue_pipe]))
        for node, issue_pipe in issued:
            busy[issue_pipe] = max(0, busy[issue_pipe]) + node["issue_cost"]
            if node["tuple"]["op"] == 0x46:
                rep_block = 2
        busy = [b - 1 for b in busy]
        rep_block -= 1
        cycle += 1
    return dict(choices=choices)


def validate(events):
    """Check local models and predictions registered before each native window."""
    counts = dict(height=0, critical_path=0, priority=0, insertion=0, pipe=0,
                  winner_last_pipe_trial=0, full_windows=0, full_choices=0)
    failures, windows = [], []
    current = None
    last_trial = None

    def check(kind, predicted, actual, **context):
        counts[kind] += 1
        if predicted != actual:
            failures.append(dict(check=kind, predicted=predicted, actual=actual, **context))

    for event in events:
        stage = event["stage"]
        if stage == "window":
            current = event
            nodes = event["nodes"]
            heights = {}
            critical = {nodes[0]["ptr"]}
            for node in reversed(nodes):
                # 0x430b7a seeds only the synthetic end with zero. The
                # reverse walk increments the maximum even for other sinks.
                heights[node["ptr"]] = 0 if node is nodes[-1] else 1 + max(
                    (edge["latency"] + heights[edge["dest"]] for edge in node["edges"]), default=0)
                check("height", heights[node["ptr"]], node["height"], window=event["window"],
                      ordinal=node["ordinal"])
            for node in nodes:
                context = dict(window=event["window"], ordinal=node["ordinal"])
                on_path = node["ptr"] in critical
                check("critical_path", on_path, bool(node["flags"] & 8), **context)
                if on_path:
                    critical.update(edge["dest"] for edge in node["edges"]
                                    if heights[node["ptr"]] == edge["latency"] + heights[edge["dest"]] + 1)
                check("priority", priority(node, event["weights"]), node["base_priority"], **context)
            prediction = event["prediction_before_schedule"]
            summary = dict(window=event["window"])
            if "excluded" in prediction:
                summary.update(prediction)
            windows.append(summary)
            actual_choices = []
            last_trial = None
        elif stage == "insert-result":
            check("insertion", insertion(event["before"], event["node"]),
                  [node["ptr"] for node in event["after"]], window=event["window"])
        elif stage == "pipe-try" and current["model"] == 2:
            predicted = pipe(event)
            check("pipe", predicted, event["actual"], window=event["window"],
                  ordinal=event["node"]["ordinal"])
            last_trial = event if predicted >= 0 else None
        elif stage == "select":
            actual_choices.append((event["cycle"], event["node"]["ordinal"]))
            if current["model"] == 2:
                check("winner_last_pipe_trial", event["node"]["ptr"],
                      last_trial["node"]["ptr"] if last_trial else None, window=event["window"])
                last_trial = None
        elif stage == "window-end":
            prediction = current["prediction_before_schedule"]
            if "choices" in prediction:
                expected = [tuple(choice) for choice in prediction["choices"]]
                check("full_windows", expected, actual_choices, window=event["window"])
                counts["full_choices"] += len(actual_choices)
                windows[-1].update(ok=expected == actual_choices, choices=len(actual_choices))
            current = None
    return counts, windows, failures
