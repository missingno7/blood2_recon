STATUS: partial — mechanism refined, no strict gain and no winning source structure.

Returned handoff receipt: recon/results/20261101T021203682903Z-sol-slots-055f3a34f15d.json
(ownership/evidence only; not a search result and has no safe gate claim).

Scope: the two model-draw templates in canonical d3d_model_draw.cpp, supplied base commit 7c5a0c06.
All ordinary writes stayed in candidates/sol-slots/. The agent tools created the ownership/handoff receipts;
no canonical source, manifest, provenance, accepted state, compiler file or oracle was edited.
No promotion, commit, full build, verification relaxation or code transplant was performed.

Base source SHA-256: da1058d3c57ffd748117e76ba40ece66a6466517629552c678c70ff3650badd8.
Canonical source at report time has the same hash: True.
Compiler: Intel C++ 3.0 P98309, manifest -nologo -Qvc5 -O2 -Qip /MT and retail defines/includes.
mcpcom.exe SHA-256: e91f52e238f84185a40384531440e204bd274008be503174045ec813221890c9.
Print-only graphs used -Qoption,2,-mP2OPT_show_graph_pre_phase2=TRUE and
-Qoption,2,-mP2OPT_show_graph_pre_phase3=TRUE. Ordinary scratch compiles used build.run_compiler,
sequentially, honoring the machine-wide compile cap. Scratch byte comparisons are masked diagnostics,
not new strict proof. Every one of the 70 complete TU candidates retained the four
already-strict retail TU functions as byte-equal in the scratch compare.

Measured base / best admissible result (no source winner)

| Image / row | Native anchored extent | Base emitted / differing / first differing byte | Best admissible |
|---|---:|---|---|
| d3d.ren 0x26d0 clipped | 6608 | 6608 / 5 / +0x5c | unchanged |
| d3d.ren 0x1000 biased | 5840 | 5840 / 43 / +0xdd | unchanged |
| d3d.ren 0x5250 submit | 6848 | 7168 / 5804 / +0x5 | unchanged |
| SDK d3d 0x5df0 clipped | locator retained | 6288 / 5184 / +0x13 | unchanged |
| SDK d3d 0x2bb0 biased | locator retained | 5584 / 4921 / +0x6 | unchanged |
| SDK d3d 0x1040 submit | locator retained | 6784 / 5570 / +0x0 | unchanged |

Retail 0x26d0 frame remains native 0xbc5c. Its only differences are the five LEA displacement bytes
at instruction starts +0x59, +0x55a, +0xaca, +0x10a4, +0x1405; native pVerts=0x18, rhw=0x24,
ours pVerts=0x24, rhw=0x18. At +0xaca the live ESP adjustment makes the displayed displacement
0x24 native / 0x30 ours. Biased retains that swap, vTemp after the clip sequence locals (0xbbe4
versus native 0xbbdc), and the differing three-UV-update tail schedule. Its first mismatch is the
corner-array LEA displacement. The 0x50f0 projection source/identity was not changed.

The retained retail TU rows are Normal_GetTCoords 0x51d0/32, Env_GetTCoords 0x51f0/16,
d3d_CopyNoExtra 0x5200/16 and ours_ColorChannelShift 0x5210/64. SDK d3d retains
ours_ColorChannelShift 0x1000/64. SDK soft compiles only the 64-byte colour helper here, with
its NOT_LINKED status protected; the scratch compare has no located manifest row to compare.

All eight images, accepted strict rows before -> after this lane (unchanged state, not fresh gate proof):

| Image | Accepted strict rows | Strict rows owned by this TU | Lane validation |
|---|---:|---:|---|
| Client.exe | 2267 -> 2267 | 0 | TU not a consumer; no full build run |
| d3d.ren | 369 -> 369 | 4 | baseline scratch compiled; no candidate selected |
| d3d.ren@sdk24.2a | 255 -> 255 | 1 | baseline scratch compiled; no candidate selected |
| ima.dll | 90 -> 90 | 0 | TU not a consumer; no full build run |
| Server.dll | 1661 -> 1661 | 0 | TU not a consumer; no full build run |
| soft.ren | 154 -> 154 | 0 | TU not a consumer; no full build run |
| soft.ren@sdk24.2a | 139 -> 139 | 0 | baseline scratch compiled; no candidate selected |
| softsnd.dll | 182 -> 182 | 0 | TU not a consumer; no full build run |

The two-array reproducer and the rule

micro/two_only.cpp has exactly two automatic arrays: Vertex *a[3] and float b[3]. The run buffer
is supplied by the caller. Both old and post routines emit 384 bytes. With while(n--), a has
lowest surviving op 4 / offset 0x8, b op 8 / offset 0x14; the original pre-phase-2 occupant of
id 4 was the index-pointer setup store. With while(n) and a tail decrement, b is op 6 / offset
0x8, a op 7 / offset 0x14. This reproduces a single recycled low id changing the relative order
of two equally sized packets. It does not reproduce the renderer entry block or prove a source fix.
micro/two_arrays.cpp adds the live batch array as a closer renderer-shaped control. micro/families.cpp
contains getter, setup-helper, aggregate-initializer, view and loop discriminators; their generators
and full pre-phase-2/3 graphs are retained. The parser records both address-constant id and lowest
surviving reference id: a later address constant need not be the lowest reference (count_getter).

Draft compiler rule (id-less, ICL 3.0 -O2 -Qip, MICRO plus observed renderer trace):

Numeric operation ids are reusable table slots, not immutable creation timestamps. The operation
vector maintains a LIFO free list. More than one optimizer pass deletes a basic block's old
statement nodes and re-emits its DAG in a new order; re-emission consumes the ids in the reverse
of the deletion order. Thus the final low array id can descend from an earlier scalar store only
through several intervening occupants. Take the minimum of all surviving references to the exact
packet, not just address constants. An address-taken scalar follows that same rule. Source-first-use
is a heuristic for the final address order, not a sufficient account of how the numerical ids arose.

Direct diagnostic observation, installed mcpcom.exe (invented descriptions; addresses below are
compiler VAs, not game RVAs): the generic table allocator 0x40c1d0 pops head at vector+0x14;
0x40c2a0 pushes a released index there. The operation vector is at 0x7f7b00. STAT construction
at 0x526580 installs the new operator through that allocator. The emission sites at 0x5b15c0 /
0x5b15f0 recreate statements. These descriptions do not claim recovered compiler symbol names.

The retail clipped trace is decisive about id lineage. First entry re-emission assigns rhw=37,
pVerts=44, and id 19 to the UV-address addition (source line 453). The next entry deletion order
ends (...,32,31,29,19,27,26,25,24). The next emission consumes 24 for LENTRY, then 25/26/27/19
for formal loads, 29 for rhw's address and 31 for pVerts' address. The source line on all four
formal loads is 433; the surviving bDecal load is id 19. This is not simply the original
pPseudoIndices store being freed once immediately before the array constants. That id was already
an intervening UV addition. The raw setup store is its pre-phase-2 occupant, not its immediate parent.

micro/trace_ops.py runs the installed compiler under GDB breakpoints to observe allocation/free
events. No compiler file was patched; these outputs are diagnostic and never gate inputs.
micro/trace_two_only.trace and micro/trace_model.trace retain the events; their command JSONs and
GDB scripts retain reproduction inputs. The debug two-array object has identical function code,
masks and relocation descriptions to its ordinary compile for both 384-byte routines. The traced
renderer object independently reproduces 43/5/5804 differing bytes and all four byte-equal peers.
This checks observation did not alter the measured compiler product.

Tested source families (each candidate's exact hypothesis, prediction, falsifier, bytes and IR are
in var/NAME/measurement.json; the complete table is measurements.tsv):

* bDecal normalization before buffer, index or count setup: did not preserve native entry/slots.
* Live model/index/triangle/count inline getters: several preserve precisely 43/5 bytes; none
  reverses the arrays. UV getter also changes inlining/body code.
* Typed TLVertex batch and its order relative to facing constructors/model setup: native 43/5
  unchanged, including a typed batch constructed after index setup. Not a missing constructor alone.
* Genuine vector Init, constructors, operators, vector macros and a live array of facing vectors:
  either same wrong order or extra stores/operations/frame changes.
* Gather/reciprocal/status/facing inline helpers with live arguments: no native slot-and-code result.
* Unsigned prefix-sentinel, relational post-decrement and guarded do loops: fail native code or slots.
* Per-triangle UV-struct cursor, consumed UV cursor and three explicit live corner cursors:
  fail native schedule; no array fix. No useful biased UV-tail gain.
* Aggregate initialization of pVerts in its visible-triangle scope: exactly the baseline result;
  const-pointer aggregate initialization changes body code and still has the wrong slots.
* Live reciprocal/corner pointer views (including const pointers and array references): reciprocal
  view reverses packets, but breaks x87 forwarding and changes code. It is not an admissible fix.
* Fixed-trip gather/corner/reciprocal loops: do not produce the native unrolled bodies and slots.
* Signed count/LOD source types and shift/add/byte-walk offset algebra: no improvement. A repeated
  UV sum gets clipped to seven differing bytes, still the swap plus two other bytes, not a gain.
* Coherent inline buffer/triangle setup helpers with live outputs: some reverse the packets, but
  introduce fixed homes/inlining/code changes. No native entry plus strict gain.
* Named live LOD/skip locals under the post-decrement loop: baseline or worse, no slot fix.
* In-place biased projection helper owning vTemp (assignment and initialized forms): precisely
  baseline 43/5; vTemp stays 0xbbe4 despite moving its address id to 1104/1102.
* Scalar corner bindings followed by deferred array materialization, including a split facing phase:
  correct array slots, but compiler does not restore native stores/code/frame. No strict gain.

Falsifier throughout: a lower pVerts packet is insufficient; the original native entry and full
function extent must match, and all strict peers must remain strict. No tested family satisfies this.
Some exploration prediction strings say "sub/jb entry"; that wording describes the glx idiom in
the brief, not the measured ICL entry. The authoritative clipped native guard is +0x7b sub ecx,eax;
+0x7f je. The affected private metadata retains its wording with an explicit correction. All
observed outcomes above use actual scratch code bytes.

Candidates that obtain the native clipped pair but fail full code:

| Candidate | Emitted / differing bytes | pVerts id / rhw id |
|---|---|---|
| defer_before_facing_branch | 6720 / 5670 | 29 / 31 |
| defer_inside_facing_branch | 6704 / 5563 | 29 / 31 |
| defer_split_phase | 6720 / 5749 | 29 / 31 |
| setup_tri_ptrs | 6288 / 5585 | 11 / 14 |
| setup_tri_refs | 6288 / 5585 | 11 / 14 |
| setup_tri_refs_lod | 6304 / 5554 | 11 / 14 |
| views_both_ab | 6704 / 5306 | 35 / 37 |
| views_recip_const | 6656 / 4419 | 32 / 34 |
| views_recip_ref | 6656 / 4417 | 32 / 34 |
| views_reciprocal | 6656 / 4419 | 32 / 34 |

Winner / search / promotion

No winner. base/d3d_model_draw.cpp is a reference snapshot, not a promotion candidate.
No renderer search was run: the requested zero-loss strict-gain precondition was never met.
Result path and safe: not applicable. Gate: not run, not refused. There is no justified promote
command to give the integrator. No new strict claim, RVA/size change, NOT_LINKED/IGNORED move,
vtables, binding or relocation claim is made.

Resumable discriminator: capture each entry DAG immediately before the two 0x5b15c0/0x5b15f0
re-emission rounds, with exact incoming free-list sequence and source operator identity. Require
a genuine source change that changes the relevant deletion/emission ordinal while preserving the
25-operation entry DAG at re-emission (including four formal loads) and
native callback/array alias information. Do not repeat late
facing/helper spelling variants merely because they change high ids: the tested ones leave the
entry allocation sequence unchanged. The original source structure remains unresolved.
