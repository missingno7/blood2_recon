# Engine structural pass + bounded non-monotonic exploration (opus-structural-1, 2026-10-08)

Published (full engine builds x2, additions only): model_FindAnimationRecord strict in both oracles
(Client 0x38a00 112 B, Server 0x151d0 74 B). Cause: native re-reads pModel->m_Anims (+0xf4) per iteration
and at return (stricmp call blocks hoisting); the reconstruction cached it in a TU-private view local,
changing register allocation (and forcing a Server ebp frame). Same "cached view-pointer local" form is
a candidate cause in other model_construct helpers; the small node helpers differ by control-flow form
(native: count=1; if(flagsOnly && !(flags&4)) count=0;), i.e. per-function work.

## x87 / SIB families = VC5 TU symbol-count context, mostly NOT one lever
Diagnostic forced-include filler scans (build/ctxscan.py, never promoted), N=0..255/511:
- Reachable by some count shift: impl_common C6/S3, collision C2/S3, MoveObject C1, de_mainworld S1
  (MatVMul), C_Util 1, de_objects S1 (MatMul), model_construct S2, geomroutines 1, SMoveAbstract 1:
  ~21 functions (~10 KB) whose source is already right modulo TU context.
- Not reachable: serverde_impl, S_Net, particlesystem, linesystem, de_objects C, SoundTrack,
  clippoly, objectmgr, lasm, MoveObject S, lmessage readers: source-form, not context.
- Per TU there is no common N: valid-N sets are periodic windows (periods 16..256) that do not
  intersect -> no single declaration-count fix; each needs its whole-TU composition.
- /YX (msdev automatic PCH) for the engine: Server identical, Client -352 B -> falsified.
  (Earlier scratch run with MSYS-mangled /YX args was void; use MSYS_NO_PATHCONV=1.)
- Unanchored identity (20.6 KB): NetMgr 7 KB real gap; most of the rest are header-inline COMDAT
  copies kept from other TUs (CPacket::WriteType, MatMul, ??_G) and _$E initialisers -> accounting.
- clientde_impl_sys: 7 cis_* blits share an inlined RGB->565/555 conversion whose term order differs;
  not count-reachable and no permutation of the helper's terms moves it -> open.

## Bounded non-monotonic exploration (owner experiment)
Canonical monotonic gate unchanged; private frontier <=3, dedup by output, <=3 follow-ups.
Region A lmessage (C 29/38, S 44/44): 8 Client near-misses = inlined CheckAutoReset field-load order
  + inlined packet copy [base+index] order; out-of-line copies strict. 7 equivalent helper forms:
  4 output-identical (duplicates), 3 lose WriteDWord -336 B (extra local symbol) with no gain ->
  frontier empty; closed after 1 iteration.
Region B Huffman (C 16/18, S 22/24): H1 = engine-converge-1 native-order candidate with Decode:
  C +1 (Decode) / -1 (Save 320 B). Follow-ups: (1) Decode local sets: D1/D3 same as H1, D2 recovers
  Save but loses Decode; (2) scoped local / Decode after Save: same as H1 (whole-TU deferred codegen);
  (3) count scan: H1 + N in {18,22,26,30} mod 32 => C 17/19, Decode AND Save strict, no loss (proof the
  regression is pure TU context). Attested Shogo-Linux unit members (ShowBytes, ReadNextToken prototypes,
  HNode::GetIndex/TracePath, IsLeaf, Huffman::GetRoot exist in elf server.dll) as file-local
  prototypes: lose Decode too -> dominated. Budget exhausted -> discarded; canonical untouched.
  Next genuine route if reopened: the Linux member inventory/order in Huffman.h (shared with
  servermgr_lt1.h consumers -> wider coupled region).

## Model helper family: direct member access (published)
Native re-reads through the owning pointer (node->m_pModelNode, *index, pModel->m_Anims) where the
reconstruction cached decompiler-style locals; plus MakeTransforms initialises its identity with the
header inline Mat_Identity (Server calls the strict 0xe353 copy, Client inlines it). Strict in both
oracles: model_CountFlaggedNodes, model_FillAllNodes, model_FillAnimNodeTable, model_MakeTransforms
(+8 rows, Client +480 B, Server +307 B). Residual in family: AddToStringList (all size-expression forms
fold identically; native (len+1)+7 split unexplained), Destroy (&m_Anims[i] operand order, no address
form moves it). Caution measured: dropping an OURS cast made model_construct's COMDAT quat_Slerp copy
match, which breaks the $T temp bijection with impl_common's kept copy (-3 strict there) -> duplicate
COMDAT matches are not gains; full builds catch this, single-object checks do not.
Side lead (not pursued): Client inline decisions of CPacket::WriteType/ReadType<BYTE> and
CMoArray<BYTE> members disagree across 4-5 TUs (native calls WriteType<BYTE> 0x1820 where ours inlines
it and calls Insert) -> packet.h per-TU accessor guards are the place to look.

## Huffman: evidence-side reconstruction (parked, well characterised)
Shogo Linux server.dll (GCC, unstripped) gives the unit inventory/order: ShowBytes(char*,uchar*,ulong)
[strcpy/sprintf "%d "/strcat, clamp 20, dsi_PrintToConsole], HNode::HNode, GetIndex(Huffman*)
[this - m_Nodes.GetArray()], Load, TracePath(HRep&) [recursive, IsLeaf], BuildHRep, Huffman::Huffman,
Load, Encode, Decode [while(curBit<totalBits) *pOut++ = ReadNextToken(this,curBit,pIn)], HBNode ctor x2,
Write, Count, static PopSmallest (BEFORE HuffmanBuilder::Begin), Begin, FeedData, Save; header inlines
HNode::IsLeaf (m_Children[0]==NULL), Huffman::GetRoot (&m_Nodes[0]), inline ReadNextToken.
Candidate H2 (candidates/opus-eng/hufabl/*, private): the Linux-structured Decode matches Blood II Client
under the right TU context (probe), so it is the real form; Decode/Save/PopSmallest are all
context-coupled (single-component ablations flip them together; PopSmallest flips oppositely C/S).
Linux definition order of PopSmallest (prototype kept) is an independent lever: Server reaches its max (22)
with no padding; joint C17/S22 zero-loss state exists at a common +4/+8/+12/+16 count shift. Tested
genuine +4 lever (ShowBytes prototype in Huffman.h, named/unnamed): C Decode only, S loses Save -> not it
(coupling is positional, not pure count). Parked: needs more original-context evidence (header contents).
Dead-stripped members would need NOT_LINKED manifest rows when promoted.
Re-probe 2026-10-08 (decompiler-shaped Decode body, Client): Linux member declarations GetIndex/TracePath/IsLeaf/
GetRoot in Huffman.h change nothing; adding the file-local ShowBytes + ReadNextToken prototypes before PopSmallest makes
Decode exact (128 B) but HuffmanBuilder::Save stays 2 bytes off (same coupling) -> still parked.

## External-evidence archaeology pass (2026-10-08): negative
- Strange Company / Ozymandias: GitLab ozymandias-original HEAD unchanged (909cb2ea, already cloned
  and measured: VC6 Film Player binaries, no source/debug, sibling_pass "no reduction"); group lists the
  same projects; strangecompany.org/archive "source code" = the same GitLab/GitHub mirror; IA item
  OzymandiasExe (2018) has the identical file set. Nothing new.
- TNN Outdoors Pro Hunter 2: IA/Hidden Palace show only the retail ISO (engine files already measured);
  no demo/beta/patch/debug build; GameZone 1999-11 / patch archive "T" hits are Pro Hunter 1 (1998, non-LT).
- Monolith PC disc collection (IA digitoxin_20260119_194207): retail/demo discs already covered.
- KISS Nov 3 2000 prototype (Hidden Palace): PAL Dreamcast GD-R dumped after the US final; DC retail already
  analysed (docs/kiss_dreamcast.md: adds almost nothing) -> not downloaded (651 MB).
Conclusion: no closer LT1 implementation/symbol source exists among these leads. The strongest under-used
evidence is local: Shogo Linux server.dll per-unit inventory/definition order (build/linuxunits.py
heuristic: e.g. model_construct lacks attested model_LoadAnim/LoadAnimNode/GetDimsFromBounding/
SetDefaultTCoords/LoadDimensions/Create; tcpdriver, de_mainworld, NetMgr, impl_common, ServerMgr lists).

## Near-miss pass with original-source evidence (2026-10-08, later)
Published: tcpdriver GetLocalIpAddress (both images; Jupiter local names decide the SIB order), ftserv fts_Init
(both; 1998 code still resets m_ServerFlags -- Jupiter comments it out "PLH 10/25/99") and Client fts_ProcessPacket
(BOOL return, if/else chain, CPacket::NumBytesToRead).
Falsified / context-blocked (do not repeat without new evidence):
- collision CollideWithWorld (both images: x/y PBlock indices take dead parameter homes instead of the vSavedPos
  slots): scope variants (function/block scope, vSavedPos placement) inert; an inline lookup helper is not
  inlined by Server /O1 (so native cannot be one); no count shift 0..511 (both images) reaches it.
- SoundMgr Update / CLMessageHelper / lmessage / NetMgr CreateGroupPacket: one family = inlined
  CMoArray<BYTE>::Insert via CPacket::WriteType; names in WriteType/Append do not move it.
- Server fts_ProcessPacket loop-test operand order: count-reachable at +6..11 declarations (no Server loss);
  no genuine declarations identified (canonical ftserv.cpp is compressed OURS text; a Jupiter-layout rewrite
  is the genuine route).
- impl_common ic_GetFileList Server buffer slots: Jupiter fullName[_MAX_PATH+1] loses Client -> [256] is LT1.
- clientde_impl_sys cis_BackupSurface multiply order: expression orders inert (context).
- NetMgr session trio: Jupiter GetDriver form is exact; CreateGroupPacket blocker unchanged.
