"""Shared, read-only replay support for the SP3 compiler observers."""

import json
from pathlib import Path

import alloc_common as alloc
import c2trace as blood

BEGIN, END, ROOT = 0x414a64, 0x42a8aa, 0x48fb48


class Snapshot:
    """Cache reads for one stopped debugger event."""

    def __init__(self, process):
        self.process = process
        self.pages = {}

    def rd(self, address, length):
        data = bytearray()
        while length:
            page, offset = address & ~4095, address & 4095
            size = min(length, 4096 - offset)
            if page not in self.pages:
                try:
                    self.pages[page] = self.process.rd(page, 4096)
                except OSError:
                    return bytes(data) + self.process.rd(address, length)
            data.extend(self.pages[page][offset:offset + size])
            address += size
            length -= size
        return bytes(data)

    def u32(self, address):
        return int.from_bytes(self.rd(address, 4), "little")

    def u8(self, address):
        return self.rd(address, 1)[0]


def blocks(p, root):
    return list(alloc.chain(p, p.u32(p.u32(root + 8))))


def tuples(p, block, include_end=False):
    end = p.u32(block + 0x20)
    for t in alloc.chain(p, p.u32(block + 0x1c)):
        if t == end:
            if include_end:
                yield t
            break
        yield t


def operands(p, t, offset):
    return list(alloc.chain(p, p.u32(t + offset), limit=256))


def function_name(p, root):
    return read_name(p, p.u32(p.u32(root) + 24))


def read_name(p, address):
    if not address:
        return ""
    data = bytearray()
    while len(data) < 4096:
        byte = p.u8(address + len(data))
        if not byte:
            return data.decode("ascii", "replace")
        data.append(byte)
    raise ValueError("unterminated compiler symbol")


def set_breakpoints(process, sites, enabled):
    for site in sites:
        if enabled:
            process.arm(site)
        elif site in process.orig:
            process.wr(site, process.orig.pop(site))


class Replay:
    def __init__(self, name, selector, label, module=None, suite="engine"):
        self.name = name
        self.cap, self.meta, self.module = blood._load_capture(name, module, suite)
        if module and self.meta.get("module") != module:
            raise ValueError("standalone micro captures have no native module")
        self.compiler_sha256 = alloc.colour.check_compiler()
        stamp = self.meta.get("compiler_sha256")
        legacy_micro = stamp is None and self.meta.get("mode") == "micro"
        if stamp != self.compiler_sha256 and not legacy_micro:
            raise ValueError("capture lacks the matching SP3 hash; recapture with c2trace")
        self.suite = suite
        self.symbol = blood.resolve_symbol(selector, blood._object_functions(self.meta["object"]))
        self.dest = alloc.clone(self.cap, label)
        self.pending = {}
        self.root = None
        self.entries = 0

    def at_return(self, p, c, callback):
        address = p.u32(c.Esp)
        self.pending.setdefault(address, []).append(callback)
        p.arm(address)

    def returned(self, p, c, address, sites):
        if address in self.pending:
            callbacks = self.pending[address]
            callback = callbacks.pop()
            if not callbacks:
                del self.pending[address]
                if address not in sites:
                    p.process.oneshot.add(address)
            callback(p, c)

    def run(self, sites, hit, late_sites=()):
        sites = set(sites)
        late_sites = set(late_sites)
        active = sites

        def dispatch(process, ctx, address):
            nonlocal active
            p = Snapshot(process)
            if address == BEGIN:
                root = p.u32(ROOT)
                if function_name(p, root) == self.symbol:
                    self.entries += 1
                    self.root = root
                    set_breakpoints(process, sites, True)
            elif address == END:
                if self.root is not None:
                    if self.pending:
                        raise ValueError("observer missed a compiler return")
                    set_breakpoints(process, sites, False)
                    if late_sites:
                        active = late_sites
                        set_breakpoints(process, late_sites, True)

                        def finish(q, _):
                            set_breakpoints(q.process, late_sites, False)
                            self.root = None
                        self.at_return(process, ctx, finish)
                    else:
                        self.root = None
            elif self.root is not None:
                self.returned(p, ctx, address, active)
                if self.root is not None and address in active:
                    hit(p, ctx, address)

        obj = alloc.owned_run(self.dest, (BEGIN, END), dispatch)
        if self.entries != 1 or self.root is not None or self.pending:
            raise ValueError("expected one complete compiler-function visit")
        return self.finish(obj)

    def finish(self, obj):
        result = alloc.finish(self.name, self.symbol, obj, True, suite=self.suite)
        result.update(
            compiler_sha256=self.compiler_sha256,
            capture_compiler_sha256=self.meta.get("compiler_sha256"),
            compile_options=[arg for arg in self.meta.get("command", []) if arg.startswith("/O")],
        )
        return result


def report(result, path, detail=("events",)):
    if path:
        alloc.save(Path(path), result)
    print(json.dumps({key: value for key, value in result.items() if key not in detail},
                     indent=2))
    if result.get("errors"):
        raise ValueError("observer model disagreement; inspect the JSON report")
