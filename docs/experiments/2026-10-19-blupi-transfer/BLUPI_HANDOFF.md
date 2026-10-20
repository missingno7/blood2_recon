# Handoff to the Speedy Blupi 1 supervisor: Blood II positive controls (2026-10-19)

From the blood2_recon coordinator, answering `blupi_recon@7a500f2:docs/BLOOD2_TRANSFER.md`. Nothing was written to
blupi_recon. This file contains only generic compiler findings, independently written micro sources and function
*names* in Blood II; no Blood II source text. Review before copying anything into the public repository.

Compiler: the same VC5 SP3 c2.exe (SHA-256 `e75aecaf...0515fae`) and c1xx as Blupi. Micros below were compiled
with Blood II's `c2trace.py capture-micro`, whose defaults are Blupi's flags `/W3 /GX /O2 /ML /Gd /Gy`. Blood II
engine code is `/G5 /MT /O2` without `/GX` (Client.exe) and `/O1` (Server.dll).

## Target B (ChangePhase): positive control found — a code-neutral source construct that changes pooled-constant priorities

**Mechanism.** In the cost pass (0x40ee1d) every block end charges P = W x n_b, n_b = number of ranges referenced in
the block (0x40eda6). A range that is *live but unreferenced* in a block loses P. If a source construct leaves one more
ordinary range alive at cost time in a block where the competing constants are live, n_b grows, and every constant
that is live there without a reference loses more; constants referenced there with different benefits move by
different amounts, so their **gap** changes. Final code can be byte-identical because the extra range is coalesced or
lowered to the same instructions afterwards.

**Construct.** A real result local assigned by explicit `if/else` keeps an ordinary range through early C2; the same
value initialised by a conditional expression does not.

Minimal witness (independently written, generic; `asym-if.cpp`):

```cpp
struct State { int result, a, b, c, d, e, f, g; };
extern void Observe(State *);
void Test(State *p, int condition)
{
    int result;
    if (condition) result = 17;
    else result = 0;
    p->result = result;
    p->a = 17;
    p->b = 0;
    Observe(p);
    p->c = 17;
    p->d = 0;
    p->e = 17;
    p->f = 0;
    p->g = 17;
}
```

`asym-select.cpp` is identical except `int result = condition ? 17 : 0;`.

| Source | n_b (block W1) | const 17 | const 0 | gap | colours | function payload |
|---|---:|---:|---:|---:|---|---|
| if/else | 4 | 16 | 12 | 4 | 17 EDI, 0 EBX | SHA-256 f039066c1e7be021... |
| conditional | 3 | 12 | 9 | 3 | 17 EDI, 0 EBX | identical |

A balanced variant (`minimal-if/select.cpp`, both constants benefit 3) moves both priorities 12 -> 9 with identical
18-instruction payloads. Real-code control in Blood II: the STRICT Client function `ic_GetFileList`; replacing a
conditional expression by an if/else result moves zero -121 -> -129 and literal 4 -140 -> -148 (the `_pList` gap
-272 -> -312), with all 140 instructions in the same order and only 9 bytes of GPR choice changed.

Reproduce (Blood II root, sequentially; sources in `micros/` next to this file):
`python -B scripts/c2trace/c2trace.py capture-micro NAME micros/asym-if.cpp`, then
`python -B scripts/c2trace/costs.py NAME --function Test --json OUT` (re-run by the coordinator 2026-10-19: both
variants give payload SHA-256 f039066c..., priorities 16/12 and 12/9, zero model mismatches). Equivalent in Blupi: capture the micro, then put a breakpoint on 0x40eda6 /
0x40ee1d as in your ALLOC-17 probe and read the two constant ranges' priorities at pass return.

**Transfer to ChangePhase.** You need +14 on PLAY relative to zero inside blocks 3..99. The lever is *which ordinary
ranges are alive at cost time in the asymmetric blocks* (8, 18, 40..46, 89, 91, 92..98): each extra range raises n_b
there, so the constant live-but-unused in that block loses W x 1 more per range, and the constant referenced there
gains benefit x 1 more. Concrete forms to screen, all source-plausible and code-neutral in the micro: if/else vs `?:`
assignments of a result local (BLUPI-SRC-02 already says your other sites use if/else), a named result of a call or
comparison that is then stored, a flag local assigned in arms instead of a direct member store. Score each with your
per-block reader **before** looking at bytes: block membership (where zero is live-but-unused while PLAY is
referenced, or the reverse) decides the sign. Measured caution: in Blood II the sign followed live-but-unreferenced
membership, not the "memory result" intuition (our prediction of a positive constant contribution was falsified).

A second Blood II observation that may matter for ChangePhase: in `CSoundInstance::StartRendering` (Client, 44 B open)
a genuine joined result lowered a *third* range by 2 (15 -> 13). That changed when the pooled zero was re-queued after a
recost, and so which range was coloured first, without changing the zero/pointer gap itself (diagnostic: absolute
priority 13 at that insertion gives the oracle's early roles). For ChangePhase this means: also check whether a
different range's commit triggers the cost pass that inserts zero/21, since moving that commit can reorder zero and
PLAY without changing either priority.

## Target A (TreatEventBase): no witness of the full shape; one route witness

Scanned: 37 Client `/O2` TUs, 1,904 compiled functions, 26 SETcc temps (19 in STRICT functions); every traced register
agrees with native (26/26). Routes: pref 4 (all the copy-into rule 0x42b051, returns into EAX), rotor 14, rotor-skip 7,
1 rotor-neutral that is not store-only. Store-only results: 4 (2 rotor, 2 rotor-skip, 0 preference), so BLUPI-REG-11 is
confirmed with zero contradictions. Compare inputs: 20 register, 4 immediate, 2 memory-with-base, **0 frame**.

- Route witness (STRICT, Client `cis_InternalScaleSurfaceToSurface`): a store-only conditional result whose compare
  input is a register; preference cleared at 0x42afe5; EAX is busy (it holds an indirect call target), so the rotor
  skips to ECX and still advances (pointer EAX -> EDX).
- Negative: a STRICT direct member toggle (`x = !x` stored to a member) takes the plain rotor (EDX, advances).
- No row has a frame/member compare input, a store-only result and an unchanged rotor pointer. Absence in this corpus
  is not proof; Blood II engine code has little `[ebp+large]` member state.

Generic micro for the route (`micro_store_compare.cpp`), reproduces rotor-skip to ECX with pointer EAX -> EDX:

```cpp
struct Cell { int flag; int value; };
void update_flag(Cell* cell, int limit) { cell->flag = (cell->value == limit); }
```

The literal variant `cell->flag = (cell->value == 0);` loads the field into a register first (no memory compare), so
a simple field compare does not keep a memory operand. For TreatEventBase this says: rotor-skip to ECX needs EAX
occupied at the zeroing by a live compare input or another live temp; the oracle's "rotor unchanged" remains
unwitnessed. Tool: Blood II `scripts/c2trace/booltemps.py` (your classifier plus rotor before/after, consumers and
compare-input kind); census rows in `candidates/codex-booltemps/census.jsonl`.

## Blood II measurements that bound your rules (validation protocol, BLOOD2_TRANSFER.md sections 5-6)

| Control | Blood II result |
|---|---|
| P1 queue reader | PASS: `HNode::Load` Client, equal-priority pair (75), front flip changes code (132 B) |
| P2 cost model | PASS: `CDPlayDriver2::Term` pooled zero, per-block sum = traced priority, Client /O2 +12 and **Server /O1 +20** |
| P3 boolean routes | PASS: 26/26 registers, 6/6 canaries |
| P4 fragment order | PASS: `CSoundStream::Init`, forced drop flips emitted boundary reloads exactly as predicted (final code unchanged) |
| /O1 rotor | **Rotor disabled under /O1**: flag 0x48fb60 = 0, 89/89 temps of a Server TU at eax (route `first`) |
| ALLOC-16 | A negative tie sweep is not proof of quantity: three Blood II residues with negative sweeps are SIB-key, x87 and lowering cases, not queue cases |

Strict gain from ALLOC-17 in Blood II: `pal2_ArePalettesEqual` 13 -> 0 B (promoted): the loop compare and the two cursor
advances written as separate statements move references between the compare and latch blocks, crowding 3/2 -> 2/3,
gap -10 -> +14. Counter-evidence: 43 STRICT functions keep advances folded into conditions, and four split rewrites
where native keeps the advance in the test block got worse (6 -> 52, 4 -> 105, 50 -> 241, and a /O1 strict 0 -> 37).

Not transferred / still open: ALLOC-15 had no Blood II application (inspected home pairs had unequal weights);
COPY-01 / C2-01 unvalidated (one negative); CShell `/Ot` without `/Og` not tested.

## Update 2026-10-20 (after blupi_recon 78617ac..86053d0)

**A genuine construct that survives the first cost pass and is deleted after it.** Your STEERING.md ends: "Steering
could close them only with a construct that survives to the cost pass or temp assignment and is deleted after it; no
such deletion exists in this compiler beyond the preference-coalesced copy." The asym-if / asym-select micros above
are such a construct, measured with a port of your `lifetime.py`:

| Stage | asym-if (`int r; if (c) r = 17; else r = 0;`) | asym-select (`int r = c ? 17 : 0;`) |
|---|---|---|
| C1 read (tuples/blocks/max id) | 39 / 1 / 0 | 29 / 1 / 0 |
| first cost pass | 28 / 3 / 73, web high water 4 | 28 / 3 / 74, web high water 3 |
| preference pass | 28 / 3 / 73 | 28 / 3 / 74 |
| final payload | SHA-256 f039066c... | identical |

The if/else form keeps an ordinary local range (`_result`, LR4, priority 56) at the cost pass; the ternary form uses an
unnamed temporary at the same tuple positions. Crowding in the block is 4 vs 3, so both pooled constants move (16/12 vs
12/9). A hardware write watch on the result-definition operand shows the range pointer replaced by the physical EAX
descriptor at **c2 0x42abbb** (`mov [esi+0x18],eax`), i.e. in the post-allocation operand rewrite, after costing and
before emission. Tuple counts are equal at cost and preference stage, so "equal counts" alone would misclassify this
as identity-only. This is not dead code and not a steering construct: both spellings are ordinary original-style C++.
For ChangePhase it suggests screening named 32-bit result locals assigned in if/else arms that end up coloured to a
scratch register (EAX) inside blocks 3..99; as we read your matrix row "32-bit named select destination ... merges with the
destination local ... changed", it covered a select whose destination is another named local, not a scratch-coloured result (please check against your micros).

**Other Blood II results that bound your rules**
- Equal-cost key screen (your CTX-05 method) over 42 Blood II residues: 17,842 comparisons, 4,982 equal-cost; 7 single
  reversal closures (6 front-end shifts +1..+3 and +312, one back-end +166), 10 rows closed for symbol-ID context.
- Component hybrids (your TOOL-01 method) on 26 Blood II engine TUs: no SP2 / RTM / NT5 c2 closes any of 49 residues;
  RTM c1xx + SP3 c2 closes five front-end key-order residues and loses 37 peers. Blood II's engine back end is SP3 c2;
  the opposite of your Planet 1.8 finding.
- Dead-arm steering (STEER-01) used as a diagnostic on six Blood II identity-suspect rows: no reduction (Blood II
  forbids dead code in source, so it is a classifier only).
