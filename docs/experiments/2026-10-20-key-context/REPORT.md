# Blupi follow-up transfer: key context, steering, component hybrids (2026-10-20)

Coordinator report. Reference: blupi_recon `main` at `86053d0` (new since `7a500f2`: STEERING.md / BLUPI-STEER-01,
NEG-05, NEG-06, TOOL-01, CTX-05 equal-cost screen, `lifetime.py`). Codex lanes codex-eqcost, codex-steer,
codex-c2hybrid, codex-concmd, codex-rtmids; reports archived in `lanes/`. No STRICT change today; no promotion.

## Transfer classification

| Blupi finding | Blood II outcome | Rule |
|---|---|---|
| CTX-05 equal-cost screen | adopted, ported (`scripts/c2trace/keywindow.py`), applied to 42 rows | new VC5-DIA-03 |
| STEER-01 dead-arm identity steering | diagnostic only (dead code is forbidden in Blood II source); six-row screen negative | new VC5-DIA-04 |
| NEG-05 "code-neutral constructs gone before costing" | holds for dead/unused constructs; **counterexample**: an if/else result local survives costing (range rewritten to physical EAX at c2 0x42abbb) with identical bytes | VC5-NEG-05, VC5-RA-15 extended |
| `lifetime.py` | ported (`scripts/c2trace/lifetime.py`), validated on the palette fix and the asym micros | VC5-DIA-04 |
| TOOL-01 component hybrids | applied to 26 engine TUs: SP3 c2 confirmed; RTM c1xx closes five front-end key-order residues | new VC5-FLG-07 |
| NEG-06 (event.cpp declarations, compiler-host CRT) | Blupi-specific; Blood II measured the link host CRT earlier (VC5-LNK-01) | not imported |

New mechanism from Blood II's own follow-up (lane codex-rtmids): template specialization member-body id timing and
inline bucket walks decide front-end key orders (new VC5-CTX-12).

## Measurements

- Equal-cost screen (codex-eqcost): 42 Client/Server rows, 17,842 comparisons, 4,982 equal-cost, 1,671 forced.
  KEY-ORDER (one reversal closes the row): FitIntoPushawayPlanes S FE+2, DoInterObjectCollisionResponse S FE+1,
  ClipBoxIntoTree2 C FE+2, PopSmallest C FE+3, gr_SetupTransformation C FE+1, ic_EncodeCompressRotation C FE+312,
  MoveAttachments C BE+166. CLOSED for context (bounded): seven LMessageImpl::Read*FL, StartRendering, SSMemStream::Write,
  CSoundTrack::Init. 22 OPEN; 3 rows already exact on remeasurement (Rotate_Init, quat_ConvertToMatrixTransposed, palette).
- Component hybrids (codex-c2hybrid, 196 builds): alternate c2 closes 0/49 residues (SP2 loses 4 peers, NT5 3, RTM 54);
  SP2 c1xx inert; RTM c1xx closes five (SoundMgr Update, MoveAttachments, Encode, AddAndMoveBack,
  si_GetAttachedModelNodeTransform), loses 37 peers elsewhere, none in SoundMgr.cpp / SMoveAbstract.cpp.
- RTM id oracle (codex-rtmids): not a uniform offset; RTM charges unused in-class template member bodies at
  specialization completion. Genuine complete CPacket interface: SoundMgr Update 4 -> 1 B, 48/48 peers kept; Client
  MoveAttachments 23 -> 0 but Server 0 -> 19 (rejected). Predictions per row: `lanes/codex-rtmids.md`.
- Identity screen (codex-steer): GrowDim is already strict in both images (old 13 B row stale); Rotate_Update,
  obj_AddPolyGridToLeaves, IntersectLine, cm_Init: no tie or dead-arm effect; Encode is a key decision (event 10285).
- Server consolecommands region (codex-concmd): the two "unwritten" extents are LIBCMT `operator delete` / `operator new`,
  not first-party code (insight receipt recon/results/20261020T104412334370Z-codex-concmd-c3cbe5ea4670.json).

## Next

The KEY-ORDER rows and the CPacket result belong to the genuine-header (bdefs/dsys) project: predict original ids and
intermediate inline walks for both images (VC5-CTX-12) before compiling header candidates. Rows CLOSED for context need
source-form work, not count probes.
