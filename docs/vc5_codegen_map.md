# VC5 (and ICL) codegen map — index

The evidence-backed source/context levers that used to be tabulated here now live as reviewed rules in
`recon/knowledge/compiler/vc5.json` (VC5) and `recon/knowledge/compiler/icl.json` (renderer ICL), with symptom
tags, evidence references, corpus measurements and retrieval (`docs/compiler_knowledge.md`). The original
tables are pinned at `git show 77f088e6:docs/vc5_codegen_map.md`. Look a lever up with
`python scripts/compiler_kb.py rule ID`, or let `python scripts/agent/context.py hints FUNC` rank them.

| former row (2026-10-14) | rule |
|---|---|
| native re-loads `[p+off]` at each use | VC5-LOC-01 |
| a value really is held once | VC5-LOC-02 |
| out-of-line helper without native copy | VC5-INL-04 |
| Client stores A,B / Server B,A | VC5-ORD-02 |
| `load X; store const; store f(X)` | VC5-ORD-03 |
| identical store order in both images | VC5-ORD-01 |
| vector components zeroed z,y,x | VC5-ORD-04 |
| x,y,z loaded first, squared off the FPU stack (MagSqr not inlined at /O1) | VC5-INL-05, VC5-MAC-03 |
| identity matrix by call (Server) / inline (Client) | VC5-MAC-04 |
| other `VEC_*` macros = hand-written triples | VC5-MAC-03 (not_when) |
| locals swapped, slots unchanged | VC5-LOC-04 |
| commutative x87 / `lea` / register choice only | VC5-CTX-01, VC5-X87-01 |
| /YX automatic PCH | VC5-CTX-06, VC5-NEG-03 |
| a function moves when another changes | VC5-CTX-01, VC5-CTX-03, VC5-CTX-04 |
| early sites call an inline, late ones inline it | VC5-INL-01 |
| dead-looking `xor`, early-out to the destructor test | VC5-CTL-02 |
| nested inline called out of line | VC5-INL-02 |
| duplicate header COMDAT becomes strict twice | VC5-CPP-02 |
| coupled functions conflict (Huffman Decode/Save) | VC5-CTX-07 |
| renderer: push vs `mov [esp+N]`, mov-saved registers | ICL-FLG-01 |
| renderer: huge body = inlined helper chain | ICL-INL-01 |
| renderer: stack-entry stub before the frame | ICL-CTX-01 |
| renderer: inline budget in reverse textual order | ICL-INL-02 |

## Parked engine tails (still open on 2026-10-16; discriminator for the next attempt)
- CDPlayDriver2::ReceiveHost/ReceiveClient: native reloads `m_Data.GetArray()` after `DebugOut`, ours keeps it in `edi`. ReceiveClient debug-form candidate 177 -> 117 / 416 -> 46 B (insight receipt 20261016T200208721000Z).
- CDPlayDriver2::ConnectTCP: result locals 58 -> 28 / 132 -> 72 B; return-DE_OK block placement open (receipt 20261016T200209009623Z).
- CDPlayDriver2::InitializeAddress: Server 5 B register choice (edi vs eax for `ours_sessions50[0]`); local / split-guard variants inert.
- LMessageImpl::Read*FL (Client, 4 B each): inlined CheckAutoReset load order; count-unreachable at every probe position, so source form (receipt 20261016T193458520512Z).
- DoSolidWMCollision (Client), InsideConvex (Client): argument-push / load-slot scheduling, end-pointer form and cross-product operand order.
- IntersectLine (state record layout/frame), StartRendering (diffuse register allocation; `condition_mirrored` tags suggest VC5-EXP-06).
- Closed since the 2026-10-14 list: model_LoadAnimation, trk_SetCurTime, ModelInit, internal_PushFunctionVar/PushConsoleVar, lasm_Process, model_Destroy, model_AddToStringList.
