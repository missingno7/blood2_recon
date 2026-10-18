"""Log c2.exe function-entry/return events for comparing diagnostic runs.

Ported from blupi_recon/tools/c2trace/retlog.py at origin/main
(bcbe197cb6fa182e51bd6a98258aa6817ab0cd3f). Function entries are supplied by
the caller, typically from a Ghidra-generated TSV. Events and any breakpoints
are process-memory-only diagnostics; this module does not modify c2.exe.
"""
from pathlib import Path

import c2dbg


def entries(tsv):
    """Read hexadecimal function RVAs/addresses from the first TSV column."""
    out = []
    with open(tsv, encoding="utf-8") as f:
        for line in f:
            address = line.split("\t")[0]
            if ":" not in address:
                out.append(int(address, 16))
    return out


def trace(capdir, funcs, perturb=None, extra=()):
    """Return ('R', function, eax), ('F',), and ('A', assignment-index) events.

    ``perturb`` has the same meaning as ``c2dbg.assigns``. Function entry
    addresses and optional extra breakpoints are absolute c2.exe addresses.
    """
    funcset = set(funcs)
    persistent = funcset | {c2dbg.FUNC_MARK, c2dbg.ASSIGN} | set(extra)
    events, pending = [], {}
    state = {"f": -1, "k": 0}

    def hit(proc, ctx, addr):
        if addr == c2dbg.FUNC_MARK:
            state["f"] += 1
            state["k"] = 0
            events.append(("F",))
        if addr == c2dbg.ASSIGN:
            if perturb and (state["f"], state["k"]) == tuple(perturb[:2]):
                slot = ((proc.u32(c2dbg.ROTOR) - c2dbg.ROTOR_LIST) // 4 + perturb[2]) % 3
                proc.wr(c2dbg.ROTOR, (c2dbg.ROTOR_LIST + 4 * slot).to_bytes(4, "little"))
            events.append(("A", state["k"]))
            state["k"] += 1
        if addr in pending:
            stack = pending[addr]
            function = stack.pop()
            events.append(("R", function, ctx.Eax))
            if not stack:
                del pending[addr]
                if addr not in persistent:
                    proc.oneshot.add(addr)
            else:
                proc.oneshot.discard(addr)
        if addr in funcset:
            return_address = proc.u32(ctx.Esp)
            call = proc.rd(return_address - 5, 5)
            if call[0] == 0xE8 and (return_address + int.from_bytes(call[1:], "little", signed=True)) & 0xFFFFFFFF == addr:
                pending.setdefault(return_address, []).append(addr)
                if not proc.arm(return_address, oneshot=return_address not in persistent):
                    proc.oneshot.discard(return_address)

    c2dbg.run(Path(capdir), sorted(persistent), hit)
    return events
