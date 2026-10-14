# VC5 (and ICL) codegen map: evidence-backed source/context levers

Compact, cumulative. One line per observation: symptom -> lever -> scope -> status (PROVEN = oracle-confirmed
strict gain; INDICATED = consistent evidence, no gain yet; DIAG = diagnostic only). Prefer these levers before
per-function operand sweeps. Engine = MSVC 5.0 SP3 (Server /O1, Client /O2); renderer = Intel C/C++ 3.0 / 2.4.

## Source-form levers (engine, VC5)

| symptom in diff | lever | scope | status / evidence |
|---|---|---|---|
| native re-loads `[p+off]` at each use; ours keeps it in a register / spills a local (and Server gains an ebp frame) | write direct member access (`p->m_x->y` each time), drop decompiler-style cached locals | function | PROVEN: model_FindAnimationRecord, model_CountFlaggedNodes, model_FillAllNodes, model_FillAnimNodeTable, lasm_AddOp, lasm_AddFunctionVar, model_LoadAnimNode (C+S) |
| a value really is held once (`imul` result reused for alloc + counter) | keep exactly that one local (e.g. `size`) | function | PROVEN: model_LoadAnimNode; INDICATED model_LoadAnimation |
| our out-of-line helper has no native copy anywhere (unanchored row) | it is an artifact: inline its expression at the call sites | TU | PROVEN: lasm_CurrentFunction removed (+lasm_AddOp/AddFunctionVar) |
| Client stores in order A,B; Server in B,A | /O1 reorders independent stores, /O2 keeps source order: write the Client order | function | PROVEN (LOG + model_LoadAnimNode Client) |
| `load X; store const; store f(X)` | source order is `store f(X); store const` (VC5 slots the following constant store between load and use) | function | PROVEN: trk_Reset (C+S); not sufficient alone for trk_SetCurTime / internal_PushFunctionVar |
| identical store order in both images differs from ours | plain statement order (e.g. `tv_usec` before `tv_sec`, field init before allocation call) | function | PROVEN: tcp_RecvFromSocket, lasm_Create (C+S) |
| vector components zeroed z,y,x | `VEC_INIT(v)` (chained `x = y = z = 0.0f`) | function | PROVEN: CAmbientSoundInstance/C3DSoundInstance ctors, C3DSoundInstance::SetPosition (with VEC_COPY) |
| x,y,z loaded first then squared off the FPU stack | `VEC_MAGSQR(v)`; `DVector::MagSqr()` is NOT inlined at Server /O1 | expression | PROVEN part (LOG); model_LoadAnimation magnitude block now matches |
| identity matrix built by call (Server) / inline stores (Client) | `Mat_Identity(&m)` header inline | expression | PROVEN: model_MakeTransforms |
| other `VEC_*` macros (SUB/ADD/LERP/COPY/CROSS/NEGATE) | expand in x,y,z order = hand-written triples | expression | DIAG: converting them changes nothing |
| two decls/locals swapped, slots unchanged | VC5 slot assignment does not follow local declaration order | function | DIAG: ReceiveHost (3 orders identical) |

## Context levers (VC5)

| symptom | lever | scope | status |
|---|---|---|---|
| commutative x87 / `lea` base-index / register choice differs only | TU symbol count (declarations, files opened) at the TU level (docs/object_residue.md) | TU | PROVEN for game modules; engine: ~21 fns (~10 KB) count-reachable, valid-N windows never intersect per TU -> not one lever |
| /YX automatic PCH | engine: Server unchanged, Client -352 B | project | DIAG: falsified for engine |
| a function moves when another function or a later declaration changes | one TU counter: front-end numbers first, back-end numbers (inline-expansion copies, labels, constants) after the whole TU's front end; probe with `scripts/vc5phase.py scan --at end/before:F/top` | TU | PROVEN 2026-10-14 (docs/vc5_phase_model.md) |
| native calls an inline helper (WriteType<T>, CMoArray::Insert) at early sites and inlines it at late ones; ours inlines early ones | /O2 per-caller inline budget: direct sites in source order, sites nested in inlined wrappers latest first -> the original used the typed wrappers (WriteByte/ReadDWord...); check the Shogo debug body; `vc5phase.py callcmp` lists candidates | function | PROVEN: NetMgr BuildAckPacket, HandleReceivedPacket (Client), CreateGroupPacket kept |
| native keeps a dead-looking `xor reg,reg` (SmartPointer ctor) and one early-out jumps to the destructor test, not the epilogue | that early-out is an if-block falling through to scope end, not `return` (VC5 folds the dtor test on return paths) | function | PROVEN: ftc_ProcessPacket (Client) |
| native calls a nested inline (Append->Insert) out of line, ours inlines it | the original spent more per-caller budget: look for the genuine inline accessor it called (`vc5phase.py maccalls` on the Shogo Mac body) | function | PROVEN diagnosis: TransferNetDriver (SetMainDriver); header placement open (docs/vc5_phase_model.md section 9) |
| a duplicate header COMDAT (e.g. quat_Slerp) becomes strict in a second object | file-local `$T` temps bind twice -> protected peers drop to CODEGEN_EQUIVALENT | TU | PROVEN: add the non-kept copy to the TU's manifest `ignore` (model_construct quat_Slerp) |
| two coupled functions conflict (Huffman Decode/Save) | first probe with forced-include padding whether both can be strict; then look for historical context (Shogo Linux unit inventory / definition order) | TU | DIAG: joint state exists; PopSmallest definition order is an independent lever |

## Renderer (ICL 3.0 / 2.4)

| symptom | lever | status |
|---|---|---|
| push vs `mov [esp+N]` call setup, mov-saved callee regs | per-TU `-O1 -Qip` vs `-O2 -Qip` | PROVEN: d3d_world_dispatch/gouraud are -O1 |
| huge native body = inlined helper chain | helper bodies must be visible (header inline) | PROVEN diagnosis: d3d_clipper.h (16 world bodies) |
| stack-entry stub `mov eax,[esp+4]` before frame | function is `static` (register entry, all callers in TU) | PROVEN on candidate |
| inline budget decisions | ICL considers call sites in reverse textual order under a size budget | INDICATED |

## Parked engine tails (discriminator for the next attempt)
- CDPlayDriver2::ReceiveHost/ReceiveClient: branch order fixed in candidate; native reloads `m_Data.GetArray()` after `DebugOut`, ours keeps it in `edi`.
- model_LoadAnimation: only `esi`/`edi` swap (pStream vs animation) and the `sqrt(max)` branch layout remain (candidates/opus-eng/mla_la2_t_ab.cpp).
- trk_SetCurTime: second block, call-argument pushes interleave with the `m_pCurFrame` load.
- ModelInit, DoSolidWMCollision: single argument-push / load slot scheduling.
- internal_PushFunctionVar/PushConsoleVar: native loads the base before the index; value-local form not sufficient.
- IntersectLine (state record layout/frame), InsideConvex (end-pointer form, cross-product operand order), lasm_Process (switch form), StartRendering (diffuse register allocation), model_Destroy, model_AddToStringList.
