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
- GrowDim (Server 13 B): exact with the debug body's separate half-range local (VC5-LOC-03); the extra symbol costs Client MaybeCollideWorldModel. K = 5..7 at any anchor from the top to line 1346 keeps both images strict: find 5..7 genuine missing declarations (VC5-CTX-03). Receipt 20261016T212906848569Z.
- CollideAgainstObjects (Server 5 B): `-0.5`/fsubr sign fold on `a + b*0.5f`; spellings and the TU constant table ruled out, count-invariant 0..48 (VC5-X87-03).
- Packet byte-copy SIB family (Client 3-4 B each): sm_FlushUpdate, CSoundMgr::Update (WriteWord / WriteFloat closed 2026-10-17 by typed wrappers across the whole lmessage.cpp); all through `CPacket::WriteType` -> `CMoArray<DBYTE>::Insert` (`m_pArray[i] = m_pArray[i-1]`); WriteWord and WriteFloat need opposite orders in one TU. Caller forms and typed wrappers inert; WriteWord has a count window (K=86+), WriteFloat none (receipt recon/results/20261017T170056888232Z-codex-sib-bf9f5c5b9907.json, candidates/codex-sib/REPORT.md). PopSmallest (1 B): top-count period-8 window only.
- Packet-wrapper family, remaining (Client, about 15 KB): S_Net FillPacketFromInfo / FillSoundTrackPacketFromInfo and s_client sm_* writers become locally strict with all-typed packet calls, but the whole TU then loses peers (Server OnSoundUpdatePacket, Client WriteEndUpdateInfo / _$E2 / _$E3); StartQuery needs the inline TCPQuery ctor plus duplicated success branches yet loses Insert. Per-site wrapper maps and probes: candidates/codex-wrap/REPORT.md.
- MoveObject.cpp Client (MoveObject 1,341 B, RotateWorldModel 583 B, CollideAgainstObjects 522 B): inline-visibility/order and include-removal variants lose peers; candidates/codex-moveobj/REPORT.md.
- d3d.ren r_DrawSprite 839 B / r_DrawPolyGrid: array slots follow IR operation IDs (icl.json ICL-LOC-04); best sprite candidate candidates/codex-iclframe/drawsprite.cpp.
- Round 2 (2026-10-18, Codex workers), all non-strict, candidates kept in their lanes:
  s_client all-typed frontier loses `_$E2/_$E3` only through folded PacketMeasure binding conflicts (bytes match; a verifier-identity question, VC5-CPP-05 class) and WriteEndUpdateInfo by one SIB byte (c2trace: all 36 assignments agree, no shift fixes it; candidates/codex-wrap/REPORT.md round 2).
  d3d.ren r_DrawPolyGrid 8,156 -> 2,277 B and r_DrawSprite 839 -> 834 B with ICL-LOC-04 packet maps (safe searches; candidates/codex-iclframe/*-r2.cpp).
  clientde_impl_sys cis_GetSurfaceMemory 4 B / cis_GetBorderSize 19 B (11 forms, c2trace shifts negative); SoundMgr::Update 4 B and SoundInstance rows; impl_common ic_EncodeCompressRotation 19 B, _CMatrix::Apply (Server 94 B), quaternion-helper residues: all probes negative (lane REPORT.md files).
- Predictor round (2026-10-18): exact requirements recorded per row in candidates/codex-p-collision, codex-p-x87, codex-p-regs, codex-p-fe REPORT.md files. Recurrent finding: Client and Server need conflicting id orders for the same source (PopSmallest, collision.cpp, lmessage Read*FL direct-member form), i.e. per-image header context (DE_CLIENT_COMPILE conditionals in the genuine bdefs/dsys header chain; VC5-CTX-09). That is a header-completion task, not a per-function one.
- FitIntoPushawayPlanes (Server 5 B) and the other collision.cpp dot products: front-end count windows conflict, no K keeps all.
- CDPlayDriver2 `??_GOursDPlayService`: stays out of line (inlining the virtual dtor breaks sibling vtable binding, VC5-CPP-05).
- LMessageImpl::Read*FL (Client, 4 B each): inlined CheckAutoReset load order; count-unreachable at every probe position, so source form (receipt 20261016T193458520512Z).
- DoSolidWMCollision (Client), InsideConvex (Client): argument-push / load-slot scheduling, end-pointer form and cross-product operand order.
- IntersectLine (state record layout/frame). StartRendering (Client 44 B, 2026-10-19 codex-alloc): early zero/pointer roles are a cost-quantity/recost-timing decision (VC5-RA-15; one AIL_lock-related range -2 or zero -8 gives the early roles, 17 genuine forms negative); late +0x1d3 load/conversion island separate. Server /O1 register residues: the temp rotor is off (VC5-RA-01), earlier Server `shift` probes were uninformative.
- Key-context screen (2026-10-20, VC5-DIA-03, docs/experiments/2026-10-20-key-context): single key reversals close FitIntoPushawayPlanes (S, FE+2), DoInterObjectCollisionResponse (S, FE+1), ClipBoxIntoTree2 (FE+2), PopSmallest (FE+3), gr_SetupTransformation (FE+1), ic_EncodeCompressRotation (FE+312), MoveAttachments (BE+166): genuine-header work, predicted per VC5-CTX-12 (template-body id timing, inline walks). CLOSED for context: the seven Read*FL, StartRendering, SSMemStream::Write, CSoundTrack::Init (source form only). Complete CPacket interface: SoundMgr Update 4 -> 1 B without loss (frontier, not strict).
- Closed since the 2026-10-14 list: pal2_ArePalettesEqual (2026-10-19, VC5-RA-15), CDPlayDriver2 ReceiveHost/ReceiveClient/ConnectTCP/InitializeAddress, internal_Printf, WriteHStringArgList, model_LoadAnimation, trk_SetCurTime, ModelInit, internal_PushFunctionVar/PushConsoleVar, lasm_Process, model_Destroy, model_AddToStringList.
