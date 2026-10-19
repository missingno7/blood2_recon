# Shared base chain plus manager completion — hc-mgr

STATUS: experimental handoff32; no strict-safe winner. Canonical losses: Client51 rows, Server26 rows;14 prior full vtables lose verification. Do not integrate as accepted state.

Experimental lane, 2026-10-18. Starting branch `hc-mgr`: canonical
`f08ac162` plus C04 (`38d16773`). All analysis/names in this document are OURS.
No promotion, accepted-state publication, commits, compiler changes or oracle
changes. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count.

## Measurement and starting point

`python scripts/build_engine.py --root D:/Prog/blood2_recon_wt_mgr` completed
successfully. Its **entire status JSON equals** the supplied
`D:/Prog/blood2_recon_wt_chain/candidates/hc-base/04-dsys/status.json`.
No starting mismatch. Client: 2070 distinct strict RVAs / 2213 strict rows /
316938 bytes; Server: 1470 / 1634 / 172578 bytes. Both conflict sets empty.

Canonical comparison input is the hc-base `00-baseline/status.json` snapshot
of `f08ac162`, copied read-only to `candidates/hc-mgr/canonical-status.json`.
Every completed step retains status, objects, source, source hashes,
unmasked first differences, `$S` readout, hdrimpact vs C04 and canonical,
and strict/protected-row/vtable/conflict diagnostics in `candidates/hc-mgr/`.
These are exploratory observations, never accepted proof. Builds always use
explicit `--root`, preventing accepted-state writes. One full build at a time.

`candidates/CODEX_COMMON.md` and `candidates/PREDICT_METHOD.md` were missing
at start. Requested a readable copy; tracked WORKFLOW, header ledgers and
c2trace documentation govern work while waiting. `context.py next` failed
expanding the same missing receipt fact as hc-base:
`recon/knowledge/receipt-facts/83/83158c283ef2300552b15a597bd38038a6d4cb46fad374a12fe549dafd553e60.json`.
No receipt repaired or rule bypassed; use the assigned region and fresh builds.

## Layer hypotheses and transport

Evidence tags B/D/L/M/J/A and confidence definitions are those of
`header_reconstruction_branch.md`; imported comments retain their evidence.
Source/header changes are compared with their exact header-completion parent
and with this lane. Nonoverlapping canonical gains are retained; conflicts
require semantic re-derivation, with proposals kept in private scratch.
No manifests, state or provenance files are imported from the old branch.

N1 (`0e088b0c`): complete CNetMgr/RateTracker/LatentPacket from L/M/D/J,
remove its TU guards and opaque alternative layouts. Current header equals
the old parent, so its reviewed declaration delta is applicable unchanged.
Prediction: all includers see one genuine class; no ABI change. Falsifier:
compile/ABI/binding failure; any accepted strict loss refuses a final winner.

P1 (`3d3f6508`): complete CPacket in L emission order, unguard its genuine
accessors, wrappers and ReadStringPointer. Prediction: common member context
and genuine inline budget; same layout. Falsifiers as N1. Member order remains
a hypothesis; no numerical shift is a source-selection criterion.

N2 (`78fbb53c`): M-evidenced CNetMgr accessor calls, B-confirmed BOOL
IsConnected; preserve canonical method bodies. S1a (`1fa02d67`): expose the
complete server/sound/motion APIs, eliminate CTUContextPad and duplicate
MotionInfo constructor. Prediction: genuine common declarations and call
forms; strict losses measure missing surrounding context, not permission to
compensate with artificial declarations.

P2 (`9d4068cd`): port the M/D-evidenced typed packet/accessor calls, retaining
main's existing lmessage CheckAutoReset/accessor work, ftserv wrappers,
tcpdriver SetPacketID forms and clmessagehelper stringmgr include. Prediction:
each call site expresses the evidenced wrapper with the same behavior; B's
CLocalDriver::GetPacket retains its direct out-of-line GetArray call.
Falsifiers: changed call binding/layout, compile errors, strict safety failures.

L4b adaptation: main's ReceiveHost/ReceiveClient already use GetData at every
use, system-message branch first, and logging before the buffer re-fetch.
Main also has later D-evidenced local lifetimes and strict constructor/inline
gains. The old L4b whole-function text must not replace these newer bodies.

L4i's manifest/include-path consolidation is outside this source/header-only
lane authorization and is not imported. Where later header unification needs
a header absent from an existing search path, use a relative include of its
actual shared file, preserving the same opened-file identity. This is an OURS
repository-path adaptation; original LT1 directory spelling remains uncertain.

L4a/c/d/e/f/g: use D/M call forms in s_client, remove OURS IC_CHECKOFFSET
typedefs, expose the complete MoveState, replace Huffman's TU-only decoder
guard with DE_CLIENT_COMPILE (the decoder is Client-only in B), unify the
three clientmgr headers and expose their complete member sets. These are
one-way removals of artificial context or evidence-backed form corrections.
Prediction: intact ABI, all genuine members shared by their includers, no
new TU-selection macros. Falsifiers: compile/layout/binding errors; any
remaining canonical loss prevents a strict-safe winner. Each source change
is built separately; L4b's already-present semantics require no source change.

L5a/b/c/d/e: unify FileRef/FileIdentifier and cf_ declarations; replace sound
class copies and shellnet's Slot0..11 view with their measured shared headers;
embed CSoundMgr by value in CClientMgr; remove inert defines. Prediction:
equal measured offsets and one shared type in every includer. Preserve the
canonical `cf_OpenFileIdent` source identity pending a coordinator-approved
manifest/provenance migration; Mac evidence calls it cf_OpenFileIdentifier.
Falsifiers: layout or call-binding mismatch, compile failure, canonical strict
loss. Exact header declaration order is still a hypothesis.

S2/S3/S4: split the existing definitions into SoundTrack.h/de_objects.h,
objectmgr.h and motion.h, respectively. Names have D/J/M ancestry; imported
definitions are unchanged. Prediction: one additional distinct opened file
per genuine split, unchanged ABI. A numeric window is never grounds for
selecting a split. Any canonical loss still refuses a final strict-safe patch.

## Checkpoints

The live generated table is `candidates/hc-mgr/table.md`; it will be copied
here with the final exact gains/losses and protected facts.

<!-- hc-mgr-table-start -->
| checkpoint | Client RVAs (rows) | Server RVAs (rows) | gains/losses vs canonical C; S | gains/losses vs C04 C; S |
|---|---:|---:|---|---|
| 00-c04 | 2070 (2213) | 1470 (1634) | +11/-30; +2/-17 | +0/-0; +0/-0 |
| 01-n1 | 2060 (2202) | 1466 (1628) | +12/-41; +3/-22 | +4/-14; +2/-6 |
| 02-p1 | 2060 (2202) | 1461 (1624) | +12/-41; +4/-28 | +9/-19; +2/-11 |
| 03-n2 | 2061 (2204) | 1461 (1624) | +13/-41; +4/-28 | +10/-19; +2/-11 |
| 04-s1a | 2057 (2200) | 1462 (1624) | +10/-42; +4/-27 | +10/-23; +3/-11 |
| 05-p2 | 2063 (2210) | 1461 (1623) | +16/-42; +3/-27 | +16/-23; +2/-11 |
| 06-l4a | 2063 (2209) | 1461 (1623) | +16/-42; +3/-27 | +16/-23; +2/-11 |
| 07-l4c | 2066 (2212) | 1462 (1624) | +18/-41; +3/-26 | +16/-20; +2/-10 |
| 08-l4d | 2066 (2212) | 1465 (1627) | +18/-41; +5/-25 | +16/-20; +5/-10 |
| 09-l4e | 2066 (2210) | 1465 (1627) | +17/-40; +5/-25 | +15/-19; +5/-10 |
| 10-l4f | 2065 (2209) | 1465 (1627) | +17/-41; +5/-25 | +15/-20; +5/-10 |
| 11-l4g | 2065 (2209) | 1465 (1627) | +17/-41; +5/-25 | +15/-20; +5/-10 |
| 12-l5a | 2065 (2209) | 1465 (1627) | +17/-41; +5/-25 | +15/-20; +5/-10 |
| 13-l5b | 2065 (2209) | 1465 (1627) | +17/-41; +5/-25 | +15/-20; +5/-10 |
| 14-l5c | 2065 (2210) | 1465 (1627) | +17/-41; +5/-25 | +15/-20; +5/-10 |
| 15-l5d | 2067 (2214) | 1465 (1627) | +18/-40; +5/-25 | +15/-18; +5/-10 |
| 16-l5e | 2067 (2214) | 1465 (1627) | +18/-40; +5/-25 | +15/-18; +5/-10 |
| 17-s2 | 2067 (2213) | 1466 (1628) | +18/-40; +5/-24 | +14/-17; +5/-9 |
| 18-s3 | 2065 (2211) | 1465 (1627) | +17/-41; +4/-24 | +14/-19; +4/-9 |
| 19-s4 | 2061 (2207) | 1467 (1629) | +16/-44; +5/-23 | +11/-20; +6/-9 |
| 20-huff-order | 2061 (2207) | 1466 (1628) | +16/-44; +5/-24 | +11/-20; +6/-10 |
| 21-lmessage-order | 2063 (2209) | 1467 (1629) | +16/-42; +5/-23 | +11/-18; +6/-9 |
| 22-message-fields | 2064 (2210) | 1464 (1626) | +17/-42; +4/-25 | +12/-18; +3/-9 |
| 23-dsys-api | 2064 (2210) | 1462 (1627) | +14/-39; +7/-30 | +13/-19; +10/-18 |
| 24-huffman-members | 2068 (2214) | 1462 (1625) | +19/-40; +4/-27 | +15/-17; +4/-12 |
| 25b-world | 2070 (2216) | 1459 (1622) | +19/-38; +4/-30 | +19/-19; +6/-17 |
| 26-huffman-decode | 2063 (2209) | 1462 (1625) | +17/-43; +5/-28 | +12/-19; +4/-12 |
| 26a-huffman-width | 2064 (2210) | 1462 (1625) | +18/-43; +5/-28 | +13/-19; +4/-12 |
| 27-shared-decode | 2064 (2210) | 1463 (1626) | +18/-43; +4/-26 | +13/-19; +4/-11 |
| 28-hnode-methods | 2068 (2214) | 1462 (1625) | +19/-40; +4/-27 | +15/-17; +3/-11 |
| 29-ratetracker | 2063 (2209) | 1465 (1627) | +16/-42; +4/-24 | +11/-18; +4/-9 |
| 30a-external-layout-checks | 2068 (2214) | 1464 (1625) | +19/-40; +4/-25 | +17/-19; +4/-10 |
| 31-private-stdlith | 2075 (2220) | 1464 (1625) | +22/-36; +1/-22 | +29/-24; +9/-15 |
| 32-final | 2063 (2209) | 1467 (1629) | +16/-42; +5/-23 | +11/-18; +6/-9 |
<!-- hc-mgr-table-end -->

## Predictor discriminator after S4

19-s4 captures: `mgr19-huff-c`, `mgr19-huff-s`, `mgr19-sclient-c`,
`mgr19-netmgr-s` under `candidates/hc-mgr/trace/cap/`. All unperturbed
debugger replays reproduce their captured function bytes.

Client Huffman::Save is 320 bytes, with only offsets +0xc9/+0xcb different:
the loads of pSmallest1/pSmallest2 are reversed. Event1133 is causal: a
diagnostic comparator reversal changes just those two bytes, in Save alone.
Events1071 and1131 did not change output; their earlier predictions are not
treated as causal profiles. No forced object enters a reconstructed build.

Pop's recognized native profile and Save's causal pair have **no common
uniform front-end+back-end shift in 0..1024** in the Client capture. Pop wants
K={3,19,27,...}; Save wants K={1,5,9,13,15,...} in the initial sample.
This falsifies a uniform missing-header-count explanation for both current
function forms. It does not license padding or extrapolation outside the
sample. Client FE next-ID=31467, Server=31416. Client Pop's parameters moved
by +5 when L4e exposed Decode; manager layers do not reach this TU.

### 20 hypothesis: genuine Huffman source order

Independent L and M function orders place PopSmallest after HBNode::Count,
before HuffmanBuilder::Begin/FeedData/Save. Our current body is after Save
with an explicitly OURS forward prototype. Windows emits static functions
after their first user, which does not establish their source definition
order. Move the unchanged definition before Begin and remove the unnecessary
forward declaration; add no declarations or code. Prediction: different
relative FE IDs for Save and Pop, resolving the incompatible uniform-shift
assumption. Falsifier: unchanged relative IDs/recipes, compilation failure,
or continued strict loss; all engine peers remain checked by the full build.

20 result: no Client gain and Server Pop loses strictness. Source order alone
is not sufficient; retain it as a negative experiment, restore 19's Huffman
source for the next independent family. L/M expose additional HNode/Huffman
members absent from our header, but their B2 placement/conditions remain open.

### 21 hypothesis: LMessageImpl definition order

B's native function order agrees with L/M: WriteByte/Word/DWord/Float/String,
WriteRaw, WriteObject, vector/rotation writers, WriteMessage, ResetPos.
Our TU places WriteMessage and WriteRaw before WriteByte. Restore the B/L/M
order with unchanged bodies. Prediction: changed relative FE IDs and earlier
inline-expansion numbering, same signatures, sizes and call targets. Falsifier:
compile/binding failure, or continued losses; no arbitrary reordering family
will be searched. This tests an independently evidenced order only.

21 result: Client +2 distinct strict RVAs, Server unchanged. Retained as the
new source-context baseline; all requested manager layers through S4 remain.

### 22 hypothesis: complete LMessageImpl metadata, not opaque views

The shared class still has `DDWORD m_Unknown0C[8]`, while serverde_impl has
six measured metadata fields and clientde_impl has a partial view. B proves
the offsets (type +0xc, client +0x10, sender +0x14, object +0x18, ID +0x1c,
position +0x20). A's packet.h has these fields directly in LMessageImpl,
and an empty inline constructor; L/M both emit that constructor. A is only
reference evidence, not genuine Monolith text. Restore that complete measured
field group and the constructor, remove both private views, and address the
shared fields directly. Keep the opaque +4 helper representation: its exact
source type has not been established. Field spelling remains OURS/A; layout
is B-confirmed. Prediction: unchanged 0x2c/0x5c message/packet layout and
behavior, genuine shared declaration/constructor context for all consumers.
Falsifiers: compile/layout/binding failure or any remaining canonical loss.
No field or constructor variant will be selected for a numeric window.

22 result: Client +1 RVA, Server -3 vs21, empty conflict sets. Not strict-safe;
restore the entire field/constructor family before the next independent test.
The fetched A blob at commit589e337b has SHA256
`2f69684f6c53b993c5b0869d142d9f28ba4c6087602601022e65bc924e2622a7`,
which differs from the existing provenance entry's base_sha256. No provenance
entry was edited; A remains reference evidence, and the raw fetched text is
saved privately. B layout observations do not depend on that hash.

### 23 hypothesis: dsys API visibility/order with completed managers

Retest hc-base05's authentic older-J Tools API structure in the new manager
context: ClientGlob remains DE_CLIENT_COMPILE-only; all period dsi prototypes
are shared and ordered as in J. Add GetResourceModule (J and L), omitting
later-version DefaultWorld/VersionInfo. All existing B signatures stay.
Prediction: a real per-image declaration differential, unchanged ABI, effect
across all base consumers with ordinary include overlap. Prior base05 was
regressive with partial managers; the now-complete member sets are the new
discriminator. Falsifiers: compile/ABI/binding errors, and every canonical loss
still refuses a winner. No declaration subset is selected for a numeric cost.

23 result: Client +1 RVA but Server -5 vs21, including new gains and new
losses; no strict-safe result. Restore C04's platform interface before the
next independent family. Full API visibility remains an original-header
hypothesis rather than an accepted condition/order claim.

### 24 hypothesis: the complete evidenced Huffman class interface and source order

L names HNode::GetIndex(Huffman*), TracePath(HRep&), IsLeaf(), and
Huffman::GetRoot(), all absent from our header. M independently has TracePath,
IsLeaf and GetRoot. M bodies establish TracePath returns HNode*, IsLeaf tests
only child0, and GetRoot returns &m_Nodes[0]. Restore the whole missing member
set, with the L/M source order from20. GetIndex's 32-bit DWORD spelling and
IsLeaf's Windows BOOL spelling are HYPOTHESIS; existence/signature identities
are L/M, B-used layout remains unchanged. No unused method implementation is
invented. Preserve the existing Decode condition as an explicit uncertainty.
Prediction: genuine class context plus corrected relative function numbering;
the old uniform-shift contradiction does not apply across a source-order
change. Falsifiers: compile/ABI error, unchanged relative IDs, or continued
strict losses. This is a complete evidence group, not a selected count.

24 result: Client +5 RVAs / Server -5 vs21; both Save and Pop are non-strict
in both images. Not a winner, and not retained merely for unrelated count
gains. The B2 existence/order of the unused interfaces is still uncertain.

### 25 hypothesis: genuine world-type dependencies, private root

Start from21 in `candidates/hc-mgr/world-root`, keeping the worktree experiments
separate. Unify the already B-measured world structures in de_world_lt1.h;
keep object instances in de_objects.h, move server-only SObjData back to the
server header, and include the world header from the object header (J chain).
Move the existing B-proven inline Node constructor to its shared declaration.
Complete the MainWorld fields from the measured ClientShell/ServerMgr views;
remove duplicate views and the last two TU-selection guards. Source member
names are adapted to preserve the same measured offsets: WorldData +0 is
m_pWorldBsp, +4 m_pOriginalBsp; world objects +0xd8/+0xdc are array elements;
MainWorld's world-model head is +0xac within its DList at +0xa8.

B establishes Node +0x10 as Leaf*, +0x28 as FastNode*. The existing wrong
FindPointInTree return spelling is kept temporarily at the canonical symbol
boundary with an explicitly labelled pointer cast; no RVA/identity migration
is waived. This is an unresolved source-identity correction for coordinator
review, not permission to edit manifests. Prediction: unchanged measured data
offsets and ordinary common types across every includer. Falsifiers: compile,
layout, signature or binding failure; strict safety still requires every
canonical row and vtable. No declaration padding or numeric source selection.

25/25a were incomplete builds: private source-view collisions and member-name
adaptations, no strict counts claimed. 25b builds successfully: Client2070
RVAs/2216 rows, Server1459/1622, no binding conflicts, zero TU-context guards.
It remains regressive vs21 and is retained privately, not substituted for a
safe winner. Compiler diagnostics also proved impl_common's "WorldPoly" view
is actually Node (+8 plane/+0x14 BSP), and its "polies" at BSP+0x10 are nodes.
Private CI/SI view types still need their own coherent unification; array+0xa0
must not be confused with the real MainWorld list head+0xac.

### 26 hypothesis: the missing native Client Huffman decoder body

The unchanged manifest already anchors Huffman::Decode to Client0x27920,
immediately after Encode and before HBNode. Canonical source has no body;
pc_UncompressPacket only calls that known external anchor. B's 123-byte body
(128-byte aligned extent) agrees with M: total bits=inputLen*8 minus low3
padding bits, start at bit3, walk child bits until a leaf, write output bytes,
return the pointer-distance through outputLen and TRUE. M calls the inline
ReadNextToken helper, which calls GetRoot/IsLeaf. Recover only these active
accessors and this genuine missing function/helper; do not add unrelated
unlinked GetIndex/TracePath declarations. Use the L/M source order for Pop.
Client-only definition is consistent with the existing API condition and
absence in Server, but its original compilation guard remains HYPOTHESIS.
Prediction: a new strict native decoder and genuine missing TU parse/inline
context, not dummy declarations. Falsifiers: B extent/code/relocation failure,
wrong bitstream behavior, or any parent claim loss. Full engine verification
still protects every existing row; local byte observations are diagnostic only.

26 result: decoder emits144 bytes and is not strict. Its byte-sized iSide
creates byte shifts, a stack byte spill/reload and an 0xff mask absent from B.
B instead uses a full-width masked index directly in the child address.
26a changes that genuine local to DWORD; M's later byte spelling is not
assumed for B2. Prediction: eliminate the spill/mask and reproduce the native
123-byte body/128-byte aligned extent. Falsifier: any surviving width/spill
sequence or code/binding mismatch. This is instruction evidence, not a count
window or an invented local.

26a result: **Client Huffman::Decode EXACT_MATCH, RVA0x27920, extent128**.
The DWORD index eliminates the spill/mask and reproduces every native byte.
No parent-safe combined winner yet; Server Huffman Save/Pop remain losses.

### 27 hypothesis: shared decoder compilation, Server linker discard

L's server has both Decode and ReadNextToken. Native B Server has no linked
decoder, which alone cannot distinguish a compilation guard from link-time
discard. Remove the inferred Client-only API/body condition as one complete
family, keeping identical function/helper bodies. Prediction: Client unchanged
(including its exact decoder), Server acquires real parser/inline context;
its decoder remains unproven/unlinked unless the normal verifier establishes
otherwise. Falsifiers: any Client change, signature/binding error, or parent
strict loss. No NOT_LINKED classification is invented for a new body.

27 result: Client unchanged, including exact Decode. Server Pop returns to
EXACT_MATCH, Save still has two operand-order bytes different. The newly
emitted Server decoder is UNPROVEN, not classified as an accepted NOT_LINKED
claim. This supports investigating shared compilation but does not prove the
original B2 guard or a safe combined patch.

### 28 hypothesis: real HNode methods omitted as "unlinked"

The old Huffman source explicitly omitted GetIndex/TracePath because Server
has no linked copies. That is insufficient evidence that their definitions
were absent from the compiled TU. L gives GetIndex(Huffman*) and M/L give
TracePath(HRep&); M's complete TracePath body is saved in the evidence folder.
Restore these actual methods in L/M source order (GetIndex after constructor,
TracePath after Load), with declarations in the shared class. GetIndex returns
the array-relative node index (L layout/signature inference); TracePath returns
the selected leaf and advances the HRep bit cursor (M). Names and DWORD local/
return spelling remain labelled reconstruction hypotheses. Do not invent the
unrelated ShowBytes diagnostic, whose B2 compilation mode/body is unknown.
Prediction: real missing TU declaration/body context, no layout changes or
new TU guards. Falsifiers: compile/ABI/call-target errors or continued parent
loss. Unlinked sibling-guided bodies create no accepted B2 code claim.

28 result: Client2068/2214 and Server1462/1625, zero conflicts. The native
Client decoder is no longer strict in this broader sibling-context hypothesis.
Linux GetIndex (0x655cc..0x65602) independently confirms subtraction of the
CMoArray base then arithmetic shift by4; the inferred algorithm was correct.
The ELF has symbols but no STABS/DWARF type sections. This does not establish
B2 compilation of the unlinked methods. Retain28 privately, restore21 before
an independent manager dependency experiment.

### 29 hypothesis: RateTracker's genuine home header

Both J kernel/net/netmgr.h and A include/netmgr.h include ratetracker.h before
the counter/packet dependencies; the class is currently pasted into our
netmgr_lt1.h after CBaseDriver. Split the existing B-measured class unchanged
into DE/NewNet/ratetracker.h, include bdefs for its genuine numeric types, and
include the actual new file from netmgr_lt1.h before counter. No source body,
layout, manifest or accepted claim is changed. Original B2 boundary/order
remains SIBLING_SOURCE_GUIDED. Prediction: authentic shared dependency context
and no new TU guards. Falsifiers: compile/ABI/binding failure, or continued
canonical strict loss. A numeric window does not select or size the header.

29 result: Client unchanged from21; Server1465/1627, two strict RVAs lost.
The genuine boundary is recorded but does not solve the protected-loss goal.
Restore21 before the next independent evidence group.

### 30 hypothesis: remove reconstruction-only layout typedefs from product context

The manager/client-file headers contain 22 OURS layout-check typedefs. These
are validation scaffolding, absent from period sibling headers; they are not
original source declarations. Remove the entire named check family (not a
selected count) and retain every size/offset assertion in a separately compiled
diagnostic TU. No measured layout or check value is relaxed. Prediction:
genuine parser context, unchanged layout checks, no artificial symbols in
reconstructed TUs. Falsifiers: any sidecar layout failure, ABI/binding change,
or continued canonical strict loss. A strict-safe winner still requires every
canonical row/vtable, including duplicate COMDAT rows.

30 is incomplete, no strict counts claimed: removing macro definitions also
made unrelated TU-local checks undefined. 30a keeps those inert macro
expansions so their existing TU-local checks still compile; all22 header
assertions move to the diagnostic sidecar. No change to those TU-local check
sites or their values. This corrects the experiment's dependency boundary.

30a result: Client2068/2214, Server1464/1625, no conflicts; sidecar layout
checks all pass for both Client/Server flags. It still loses canonical rows.
No header-check subset is selected. Saved separately pending final selection.

### 31 hypothesis: complete released StdLith dependency under completed managers

Both J bdefs variants include StdLith before de_memory. hc-base07a tested this
on partial/guarded managers; this lane has now changed that source context and
inline topology substantially. Retest the complete genuine dependency from21
in a private root. Do not choose library declaration subsets or alter any of
the three historical DynArray revisions. Main/worktree manifests stay intact.
The private diagnostic root appends the existing game/common search paths to
TU overrides that lack them (the same already-diagnosed build-path deficiency
as hc-base07a); exact paths are stdlith-private-config.json. This is build
configuration evidence only, never an acceptable source-only winner.
Prediction: compatible complete common library context, with source-layout
and all-includer constraints now distinguishable from partial manager guards.
Falsifiers: compile/type/binding conflicts or persistent protected losses.

Packet-group diagnostic (capture mgr28-snet-c): all13 shift-sensitive key
comparisons were individually reversed in the compiler child; every one had
zero function-byte effect. Unperturbed replay equals the captured object.
The graph-colour/SIB model reproduces15 colour and10 SIB decisions with zero
model mismatches; the function remains329 unmasked bytes different at extent464,
first +0x15 (the branch displacement propagates instruction-size differences).
These observations do not prove a header count or source spelling. Forced
objects remain diagnostic only and never enter reconstructed builds.

<!-- hc-mgr-final-start -->
## Final handoff and refusal

Selected source: checkpoint 21 (the complete requested N1..S4 stack on C04 plus the B/L/M lmessage definition-order correction). Checkpoint 32 is its fresh final measurement after line-ending reconciliation. The **entire engine status JSON equals checkpoint 21**, including all bindings, relocation checks and vtables. Source-selection receipts are `candidates/hc-mgr/final-source-selection.json`.

There is **no strict-safe winner**. The normal protection comparison finds 77 canonical strict-row regressions (Client 51, Server 26) and 14 formerly fully verified vtables losing verification. Every duplicate COMDAT row remains protected even where its RVA is still proven in another object. No identity migration, NOT_LINKED/IGNORED waiver, counter padding, new TU guard, flag/compiler change or oracle transplant was used. Promotion was not run, as instructed. This experimental patch must not be integrated as accepted state.

The final source retains every requested layer and main's later source work. Optional Huffman, field, platform, world, file-boundary and assertion-removal families remain in private checkpoints; they are excluded from the selected source because they did not yield a parent-safe combined result. Selection is a conservative completed-scope handoff, not a claim of a numerically optimal or authentic original header.

Vs canonical, distinct strict RVAs are Client +16/-42 and Server +5/-23; strict rows +21/-51 and +5/-26. Vs C04, distinct RVAs are Client +11/-18 and Server +6/-9. The final state also fails 33 C04 strict-row protections and 3 prior full vtables. C04's Client PopSmallest gain is lost:272-byte extent,1 differing byte at+0x21. Server PopSmallest 78 and Save 228 remain exact. Server FitIntoPushawayPlanes 440 remains exact at0x3503. These losses are not hidden by net counts.

### Eight fresh image checks

| image | strict rows old -> final | distinct RVAs old -> final | final strict bytes | complete normalized status unchanged |
|---|---:|---:|---:|---|
| Server.dll | 1650 -> 1629 | 1485 -> 1467 | 170799 | False |
| Client.exe | 2239 -> 2209 | 2089 -> 2063 | 312714 | False |
| d3d.ren | 350 -> 350 | 281 -> 281 | 169712 | True |
| soft.ren | 154 -> 154 | 148 -> 148 | 29504 | True |
| d3d.ren@sdk24.2a | 247 -> 247 | 229 -> 229 | 74192 | True |
| soft.ren@sdk24.2a | 139 -> 139 | 135 -> 135 | 25952 | True |
| softsnd.dll | 182 -> 182 | 176 -> 176 | 21254 | True |
| ima.dll | 90 -> 90 | 80 -> 80 | 6895 | True |

All three suite builds used explicit `--root D:/Prog/blood2_recon_wt_mgr` and ran sequentially. The other six images reproduce their complete baseline status under the existing ledgercheck generated-name normalization; this preserves addresses, sizes, relocation/IAT check results, bindings and conflicts. Existing software-renderer conflict sets are unchanged (no conflict changes anywhere). Engine conflict sets are empty. No NOT_LINKED, IGNORED or NOT_LINKED_UNCONFIRMED classification changes occur.

The first driver attempt failed for missing basetypes_de.h in the build's pre-existing library include paths. Forty-seven released SDK/dependency files were materialized byte-identically into this worktree's ignored build/ paths, with SHA256 checks recorded in driver-header-materialization.json. Retry passes; no source, build script, manifest or external checkout was changed for that repair. Incomplete status/log are retained separately. These are fresh measurements, not the prohibited promotion gate, and no linked runnable reconstructed images are claimed.

### Protected vtables that lose full verification

| image | exact vtable | native RVA |
|---|---|---:|
| Server.dll | `??_7DosFileStream@@6B@` | 0x42248 |
| Server.dll | `??_7DStream@@6B@` | 0x42298 |
| Server.dll | `??_7RezFileStream@@6B@` | 0x422c0 |
| Server.dll | `??_7SSFile@@6B@` | 0x42c10 |
| Server.dll | `??_7SSMemStream@@6B@` | 0x42c38 |
| Server.dll | `??_7Eng_SPhysicsLT@@6B@` | 0x42888 |
| Client.exe | `??_7RezFileStream@@6B@` | 0x7f760 |
| Client.exe | `??_7DosFileStream@@6B@` | 0x7f788 |
| Client.exe | `??_7DStream@@6B@` | 0x7f7d8 |
| Client.exe | `??_7Eng_CPhysicsLT@@6B@` | 0x7f3c0 |
| Client.exe | `??_7CLMessageHelper@@6B@` | 0x7f6f8 |
| Client.exe | `??_7SSFile@@6B@` | 0x80258 |
| Client.exe | `??_7Eng_SPhysicsLT@@6B@` | 0x7fd90 |
| Client.exe | `??_7SLMessageHelper@@6B@` | 0x80098 |

### TU diagnoses and strict-row changes

| object | Client strict rows old/final; gains/losses | Server strict rows old/final; gains/losses |
|---|---:|---:|
| C_Util.obj | 33/33; +1/-1 | 0/0; +0/-0 |
| Huffman.obj | 16/15; +0/-1 | 22/22; +0/-0 |
| MoveObject.obj | 30/26; +0/-4 | 32/30; +0/-2 |
| NetMgr.obj | 65/62; +0/-3 | 82/81; +0/-1 |
| Packet.obj | 20/19; +0/-1 | 24/24; +0/-0 |
| S_Net.obj | 21/19; +0/-2 | 33/32; +0/-1 |
| ServerMgr.obj | 63/65; +3/-1 | 85/84; +0/-1 |
| clientde_impl.obj | 210/211; +2/-1 | 0/0; +0/-0 |
| clientde_impl_sys.obj | 35/34; +0/-1 | 0/0; +0/-0 |
| clmessagehelper.obj | 7/5; +0/-2 | 0/0; +0/-0 |
| collision.obj | 28/24; +0/-4 | 29/28; +1/-2 |
| de_mainworld.obj | 28/24; +0/-4 | 26/22; +0/-4 |
| de_objects.obj | 14/12; +0/-2 | 18/16; +0/-2 |
| dstream.obj | 2/1; +0/-1 | 2/1; +0/-1 |
| effects.obj | 9/9; +1/-1 | 0/0; +0/-0 |
| ftclient.obj | 8/7; +0/-1 | 0/0; +0/-0 |
| ftserv.obj | 17/17; +1/-1 | 27/25; +0/-2 |
| game_serialize.obj | 12/12; +0/-0 | 16/15; +0/-1 |
| geomroutines_includes.obj | 0/1; +1/-0 | 2/1; +0/-1 |
| impl_common.obj | 52/55; +6/-3 | 72/70; +0/-2 |
| intersect_line.obj | 1/1; +0/-0 | 2/0; +0/-2 |
| lmessage.obj | 32/29; +0/-3 | 44/44; +0/-0 |
| model_construct.obj | 30/28; +0/-2 | 30/30; +1/-1 |
| motion.obj | 0/0; +0/-0 | 0/1; +1/-0 |
| render.obj | 23/22; +0/-1 | 0/0; +0/-0 |
| s_client.obj | 38/35; +3/-6 | 57/56; +0/-1 |
| serverde_impl.obj | 202/203; +2/-1 | 219/221; +2/-0 |
| shellnet.obj | 43/42; +0/-1 | 0/0; +0/-0 |
| slmessagehelper.obj | 7/5; +0/-2 | 7/7; +0/-0 |
| streamsim.obj | 21/22; +1/-0 | 25/25; +0/-0 |
| tcpdriver.obj | 42/41; +0/-1 | 49/47; +0/-2 |

Huffman: the Client Save difference is the two count-load operands (+0xc9/+0xcb), with comparator1133 causal in the saved19 capture. Pop differs in one SIB byte. The fixed-topology predictor finds no common uniform FE+BE shift in0..1024 for Client Save and Pop; this does not prove anything across changed source/header topology. Completing the missing decoder produced a separate exact128-byte Client Decode at0x27920 (26a/27), but regressed other protected rows. `decoder26a-vs-mgr21.patch` is a separate diagnostic candidate and is **not** in mgr.patch.

Packet/manager TUs (NetMgr, S_Net, s_client, lmessage, C_Util, shellnet, helpers): genuine accessor/wrapper forms change inline topology and emitted copies. Existing19 NetMgr/WriteEndUpdateInfo traces remain relevant because21 changes only the lmessage TU body order. The fresh final S_Net capture reproduces its object and its 15 colour/10 SIB decisions with zero model mismatches. All13 counter-sensitive comparisons were individually reversed and none changed bytes. The earlier28 per-assignment rotor test also found no exact repair. A counter-only explanation for the whole packet-group function is unsupported; inspect source/inline forms and allocation dependencies. No diagnostic perturbation was retained.

The `$S` readout is retained for every checkpoint. Final vs C04: Huffman Client +5, Server0; NetMgr local-static suffixes0 in both images; s_client contains0 and+189 Client /0 and+184 Server. A zero suffix movement alone does not prove unchanged parser/inline context. Exact symbol-wise data are in32-final/suffix-delta-00-c04.json.

World/collision/movement/interface TUs retain incomplete or duplicated world views;25b removes the last two existing world TU guards in a private source root and compiles, but remains regressive. B confirms Node+0x10 is Leaf*, +0x28 FastNode*. The canonical FindPointInTree return identity and CI/SI view unification still need coordinator review; no manifest migration was invented. Quaternion/vector/order changes and typed inline calls need independent discriminators. The exact unmasked first differences and extent changes below are evidence; they are not dismissed as equivalent code.

31 private StdLith: complete J-evidenced dependency improves Client to 2075/2220, Server1464/1625, with distinct canonical +22/-36; +1/-22. Its diagnosed missing search paths require private configuration changes outside this source-only handoff. Neither it nor any declaration subset is selected. 30a moved all 22 manager/client-file header assertions to sidecar TUs and proved the same offsets in both configurations; it still regressed and is not retained in product context.

### Changed pre-existing non-strict rows

Full before/after rows and available byte metrics are in final-nonstrict-delta.json. Unknown/unanchored metrics stay unknown. No non-strict class counts as proof.

| image | object / exact symbol | status old/final | extent old/final | first unmasked diff, differing bytes old -> final |
|---|---|---|---:|---|
| Server.dll | collision.obj / `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | UNPROVEN/UNPROVEN | 433/433 | 0x49,93 -> 0x49,79 |
| Server.dll | collision.obj / `?ClipBoxIntoTree2@@YAHGPAUCollideInfo@@H@Z` | UNPROVEN/UNPROVEN | 1159/1159 | 0x132,611 -> 0x132,608 |
| Server.dll | collision.obj / `?AddAndMoveBack@@YAXPAUDPlane_t@@0M@Z` | UNPROVEN/UNPROVEN | 245/245 | 0x3f,10 -> 0x4c,2 |
| Server.dll | collision.obj / `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | UNPROVEN/UNPROVEN | 716/716 | 0x70,36 -> 0x78,35 |
| Server.dll | collision.obj / `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | UNPROVEN/UNPROVEN | 463/463 | 0xae,2 -> 0x24,11 |
| Server.dll | impl_common.obj / `?ic_UncompressSuperRotation@@YAXPADPAV?$_CVector@M@@1@Z` | UNPROVEN/UNPROVEN | 194/194 | 0x7c,4 -> 0x76,11 |
| Server.dll | impl_common.obj / `?Apply@?$_CMatrix@M@@QAEXAAV1@0@Z` | UNPROVEN/UNPROVEN | 530/530 | 0x9,94 -> 0xf,19 |
| Server.dll | motion.obj / `?CalcMotion@@YAHPAUMotionInfo_t@@@Z` | UNPROVEN/UNPROVEN | 1847/1847 | 0x3a0,84 -> 0x34f,76 |
| Server.dll | intersect_line.obj / `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN/UNPROVEN | 577/577 | 0xa1,39 -> 0xa1,34 |
| Client.exe | de_mainworld.obj / `?w_LightLightTable@@YAXPAV?$_CVector@M@@0MPAULightTable_t@@@Z` | UNPROVEN/UNPROVEN | 800/800 | 0x2,366 -> 0x2,377 |
| Client.exe | de_mainworld.obj / `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | UNPROVEN/UNPROVEN | 784/800 | 0x1a,370 -> 0x1a,708 |
| Client.exe | collision.obj / `?DoPointCollision@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | UNPROVEN/UNPROVEN | 512/512 | 0x4d,191 -> 0x4d,212 |
| Client.exe | collision.obj / `?ClipBoxIntoTree2@@YAHGPAUCollideInfo@@H@Z` | UNPROVEN/UNPROVEN | 2304/2304 | 0x1f7,2 -> 0x487,4 |
| Client.exe | collision.obj / `?StairStepCollide2@@YAXGPAUCollideInfo@@@Z` | UNPROVEN/UNPROVEN | 880/880 | 0x83,9 -> 0x90,13 |
| Client.exe | impl_common.obj / `?ic_SetupRotationFromMatrix@@YAXPAUDRotation_t@@PAUDMatrix@@@Z` | UNPROVEN/UNPROVEN | 368/368 | 0x6,241 -> 0x6,281 |
| Client.exe | impl_common.obj / `?ic_SetupEuler@@YAKPAUDRotation_t@@MMM@Z` | UNPROVEN/UNPROVEN | 736/704 | 0x175,219 -> 0x166,258 |
| Client.exe | impl_common.obj / `?Apply@?$_CMatrix@M@@QAEXAAV1@0@Z` | UNPROVEN/UNPROVEN | 720/720 | 0x1,715 -> 0x0,717 |
| Client.exe | C_Util.obj / `?SendUpdateUnGuaranteed@CClientMgr@@QAEXPAVCNetMgr@@PAVCBaseConn@@PAHH@Z` | UNPROVEN/UNPROVEN | 992/608 | 0x2,839 -> 0x2,533 |
| Client.exe | clientde_impl.obj / `?w_DoLightLookup@@YAXPAULightTable_t@@PAV?$_CVector@M@@PAUDRGBColor@@@Z` | UNPROVEN/UNPROVEN | 1120/1120 | 0x0,1018 -> 0x0,1011 |
| Client.exe | clientde_impl.obj / `?ci_Get3DCameraPt@@YAKPAVDObject@@HHPAV?$_CVector@M@@@Z` | UNPROVEN/UNPROVEN | 1008/1008 | 0xf,345 -> 0x6,373 |
| Client.exe | predict.obj / `?pd_Update@@YAXPAVCClientShell@@@Z` | UNPROVEN/UNPROVEN | 912/912 | 0x7b,86 -> 0x7b,73 |
| Client.exe | clientde_impl_sys.obj / `?cis_GetPixel@@YAKPAUHSURFACE_t@@KKPAK@Z` | UNPROVEN/UNPROVEN | 336/368 | 0x2,134 -> 0x2,166 |
| Client.exe | clientde_impl_sys.obj / `?cis_SetPixel@@YAKPAUHSURFACE_t@@KKK@Z` | UNPROVEN/UNPROVEN | 320/320 | 0xc,115 -> 0x97,43 |
| Client.exe | clientde_impl_sys.obj / `?cis_GetBorderSize@@YAKPAUHSURFACE_t@@KPAUDRect_t@@@Z` | UNPROVEN/UNPROVEN | 608/608 | 0xe9,19 -> 0xe9,26 |
| Client.exe | clientde_impl_sys.obj / `?cis_DrawSurfaceSolidColor@@YAKPAUHSURFACE_t@@0PAUDRect_t@@HHKK@Z` | UNPROVEN/UNPROVEN | 272/272 | 0x4f,86 -> 0x4f,158 |
| Client.exe | clientde_impl_sys.obj / `?cis_DrawSurfaceMasked@@YAKPAUHSURFACE_t@@00PAUDRect_t@@HHK@Z` | UNPROVEN/UNPROVEN | 208/208 | 0x59,43 -> 0x59,84 |
| Client.exe | clientde_impl_sys.obj / `?cis_DrawSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDRect_t@@HHK@Z` | UNPROVEN/UNPROVEN | 192/192 | 0x4f,43 -> 0x4f,84 |
| Client.exe | clientde_impl_sys.obj / `?cis_ScaleSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDRect_t@@1K@Z` | UNPROVEN/UNPROVEN | 192/192 | 0x4f,45 -> 0x4f,87 |
| Client.exe | clientde_impl_sys.obj / `?cis_WarpSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDWarpPt_t@@HK@Z` | UNPROVEN/UNPROVEN | 192/192 | 0x4f,43 -> 0x4f,79 |
| Client.exe | clientde_impl_sys.obj / `?cis_WarpSurfaceToSurfaceSolidColor@@YAKPAUHSURFACE_t@@0PAUDWarpPt_t@@HKK@Z` | UNPROVEN/UNPROVEN | 272/272 | 0x4f,86 -> 0x4f,153 |
| Client.exe | clientde_impl_sys.obj / `?cis_InternalTransformSurfaceToSurface@@YAKPAUHSURFACE_t@@0PAUDFloatPt_t@@HHMMMHK@Z` | UNPROVEN/UNPROVEN | 736/736 | 0x2,608 -> 0x2,609 |
| Client.exe | clientde_impl_sys.obj / `?cis_TransformSurfaceToSurfaceTransparent@@YAKPAUHSURFACE_t@@0PAUDFloatPt_t@@HHMMMK@Z` | UNPROVEN/UNPROVEN | 208/208 | 0x4f,45 -> 0x4f,104 |
| Client.exe | clientde_impl_sys.obj / `?cis_RestoreSurface@@YAHPAVCisSurface@@@Z` | UNPROVEN/UNPROVEN | 512/512 | 0x16d,64 -> 0x16d,112 |
| Client.exe | MoveObject.obj / `?RotateWorldModel@@YAXPAUMoveState@@PAUDRotation_t@@@Z` | UNPROVEN/UNPROVEN | 2304/2288 | 0x1ac,583 -> 0x758,18 |
| Client.exe | s_client.obj / `?sm_UpdatePuttingInWorld@@YAKPAVCServerMgr@@PAUClient_t@@@Z` | UNPROVEN/UNPROVEN | 1200/880 | 0x2,974 -> 0x333,9 |
| Client.exe | s_client.obj / `?sm_TellClientToPreloadStuff@@YAKPAVCServerMgr@@PAUClient_t@@@Z` | UNPROVEN/UNPROVEN | 2224/1056 | 0x0,1763 -> 0x287,6 |
| Client.exe | s_client.obj / `?sm_OnNewConnection@@YAPAUClient_t@@PAVCServerMgr@@PAVCBaseConn@@H@Z` | UNPROVEN/UNPROVEN | 1504/1376 | 0x242,616 -> 0x242,20 |
| Client.exe | s_client.obj / `?sm_FlushUpdate@@YAHPAUUpdateInfo@@PAVCPacket@@EH@Z` | UNPROVEN/UNPROVEN | 592/592 | 0x168,3 -> 0x168,4 |
| Client.exe | s_client.obj / `?WriteUnguaranteedInfo@@YAXPAUUpdateInfo@@PAVDObject@@PAUObjInfo@@@Z` | UNPROVEN/UNPROVEN | 768/592 | 0x0,664 -> 0x167,3 |
| Client.exe | text_mgr.obj / `?tmgr_DrawTextToSurface@@YAXPAVCisSurface@@PAUDRect_t@@1KK@Z` | UNPROVEN/UNPROVEN | 992/992 | 0x10,632 -> 0x10,648 |
| Client.exe | S_Net.obj / `?FillPacketFromInfo@@YAHPAVCServerMgr@@PAUClient_t@@PAVDObject@@PAUObjInfo@@PAVCPacket@@@Z` | UNPROVEN/UNPROVEN | 3888/3888 | 0x2,3033 -> 0x2,3034 |
| Client.exe | serverde_impl.obj / `?si_RecurseAndFindObjectsInCone@@YAXPAUFastNode_t@@@Z` | UNPROVEN/UNPROVEN | 752/752 | 0x13,269 -> 0x13,268 |
| Client.exe | serverde_impl.obj / `?si_GetAttachedModelNodeTransform@@YAKPAUHATTACHMENT_t@@PADPAV?$_CVector@M@@PAUDRotation_t@@@Z` | UNPROVEN/UNPROVEN | 2656/2656 | 0x5c3,900 -> 0x253,976 |
| Client.exe | serverde_impl.obj / `?si_TiltToPlane@@YAXPAVDObject@@PAV?$_CVector@M@@@Z` | UNPROVEN/UNPROVEN | 480/480 | 0x2,296 -> 0x2,295 |
| Client.exe | serverde_impl.obj / `?si_SetObjectFilenames@@YAKPAVDObject@@PAD1@Z` | UNPROVEN/UNPROVEN | 1104/960 | 0x2,657 -> 0x2,516 |
| Client.exe | console.obj / `?con_DrawTextLine@@YAXPAURenderStruct_t@@PADPAUDRect_t@@KPAGH33G@Z` | UNPROVEN/UNPROVEN | 480/480 | 0x11,441 -> 0x11,445 |
| Client.exe | visit_pvs.obj / `?VisitPVS@@YAXPAUVisitPVSRequest@@@Z` | UNPROVEN/UNPROVEN | 1072/1072 | 0x2d,831 -> 0x318,4 |
| Client.exe | model_construct.obj / `?ours_InterpolateAnimNodesRecursive@@YAPAUDMatrix@@PAUours_AnimNode34@@0PAU1@1@Z` | UNPROVEN/UNPROVEN | 2496/2480 | 0x50,1888 -> 0x50,1868 |
| Client.exe | effects.obj / `?Pan_Update@@YAHPAUSurfaceData_t@@PAX@Z` | UNPROVEN/UNPROVEN | 160/160 | 0x0,139 -> 0x0,147 |
| Client.exe | effects.obj / `?Rotate_Update@@YAHPAUSurfaceData_t@@PAX@Z` | UNPROVEN/UNPROVEN | 560/560 | 0x3,37 -> 0x2,441 |
| Client.exe | render.obj / `?r_ProcessAttachment@@YAPAVDObject@@PAV1@PAUAttachment_t@@@Z` | UNPROVEN/UNPROVEN | 2128/2096 | 0x16,1073 -> 0x16,1136 |
| Client.exe | motion.obj / `?CalcMotion@@YAHPAUMotionInfo_t@@@Z` | UNPROVEN/UNPROVEN | 2912/2912 | 0x2,2064 -> 0x2,2016 |
| Client.exe | de_objects.obj / `?obj_AddPolyGridToLeaves@@YAXPAUWorldBsp_t@@PAUPolyGrid_t@@@Z` | UNPROVEN/UNPROVEN | 672/672 | 0x172,49 -> 0x172,227 |
| Client.exe | intersect_line.obj / `?IntersectLine@@YAPAUNode_t@@PAU1@PAV?$_CVector@M@@11PAUDPlane_t@@P6AX0@Z@Z` | UNPROVEN/UNPROVEN | 800/800 | 0x68,515 -> 0x68,298 |
| Client.exe | intersect_line.obj / `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | UNPROVEN/UNPROVEN | 800/800 | 0x35,159 -> 0x35,253 |

### Exact final gains, losses, and recovered C04 losses

The lists below are exhaustive per decorated object/symbol row. Distances for rows that the new verifier cannot locate use the old canonical RVA only as a diagnostic anchor; they do not fill a new RVA/proof. None/0 means no unmasked differing byte, whereas None/None means no emitted function or no valid comparison. The missing C_Util Insert row has no emitted function; its RVA still being strict elsewhere does not excuse it.

### Client.exe

#### Strict row gains vs canonical (21)

| object | exact symbol | native RVA | old/new size | new status | first unmasked diff / count | RVA still strict |
|---|---|---:|---:|---|---|---|
| `C_Util.obj` | `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | -/336 | EXACT_MATCH | None / 0 | False |
| `ServerMgr.obj` | `?Insert@?$CMoArray@PAVCBaseDriver@@VDefaultCache@@@@QAEHKABQAVCBaseDriver@@@Z` | 0x21280 | -/208 | EXACT_MATCH | None / 0 | False |
| `ServerMgr.obj` | `?TransferNetDriver@CServerMgr@@QAEHPAVCBaseDriver@@@Z` | 0x55ba0 | 560/336 | EXACT_MATCH | None / 0 | False |
| `ServerMgr.obj` | `?sm_SetPortalFlags@@YAKPAVCServerMgr@@PADK@Z` | 0x582a0 | 608/432 | EXACT_MATCH | None / 0 | False |
| `clientde_impl.obj` | `?StartHMessageWrite@LTClientDE@@UAEPAVLMessage@@XZ` | 0x6570 | 208/144 | EXACT_MATCH | None / 0 | False |
| `clientde_impl.obj` | `?_DeleteAndDestroyArray@?$CMoArray@EVDefaultCache@@@@AAEXXZ` | 0xb000 | -/32 | EXACT_MATCH | None / 0 | False |
| `effects.obj` | `?Warble_Update@@YAHPAUSurfaceData_t@@PAX@Z` | 0x23060 | 176/176 | EXACT_MATCH | None / 0 | False |
| `ftserv.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192/192 | EXACT_MATCH | None / 0 | False |
| `geomroutines_includes.obj` | `?gr_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z` | 0x272a0 | 576/576 | EXACT_MATCH | None / 0 | False |
| `impl_common.obj` | `?ic_EncodeCompressRotation@@YAXPAUDRotation_t@@PAUCompRot@@@Z` | 0x2a8c0 | 848/848 | EXACT_MATCH | None / 0 | False |
| `impl_common.obj` | `?ic_EulerRotateX@@YAXPAUDRotation_t@@M@Z` | 0x29ad0 | 208/208 | EXACT_MATCH | None / 0 | False |
| `impl_common.obj` | `?ic_EulerRotateY@@YAXPAUDRotation_t@@M@Z` | 0x29ba0 | 240/224 | EXACT_MATCH | None / 0 | False |
| `impl_common.obj` | `?ic_EulerRotateZ@@YAXPAUDRotation_t@@M@Z` | 0x29c80 | 224/224 | EXACT_MATCH | None / 0 | False |
| `impl_common.obj` | `?ic_GetPerpendicularVector@@YAXPAV?$_CVector@M@@00@Z` | 0x28540 | 608/624 | EXACT_MATCH | None / 0 | False |
| `impl_common.obj` | `?ic_SetupModelNodeTransform@@YAXPAUModelInstance_t@@KPAV?$_CVector@M@@PAUDRotation_t@@@Z` | 0x28a40 | 1024/1024 | EXACT_MATCH | None / 0 | False |
| `s_client.obj` | `?WriteObjectRemoves@@YAXPAUUpdateInfo@@PAUSentList_t@@@Z` | 0x48160 | 816/672 | EXACT_MATCH | None / 0 | False |
| `s_client.obj` | `?sm_SendCompressionTables@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x46800 | 1376/720 | EXACT_MATCH | None / 0 | False |
| `s_client.obj` | `?sm_TellClientAboutFogLights@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x45bd0 | 816/544 | EXACT_MATCH | None / 0 | False |
| `serverde_impl.obj` | `?StartHMessageWrite@LTServerDE@@UAEPAVLMessage@@XZ` | 0x4f2e0 | 208/144 | EXACT_MATCH | None / 0 | False |
| `serverde_impl.obj` | `?_DeleteAndDestroyArray@?$CMoArray@EVDefaultCache@@@@AAEXXZ` | 0xb000 | -/32 | EXACT_MATCH | None / 0 | False |
| `streamsim.obj` | `?Write@SSMemStream@@UAEKPAXK@Z` | 0x64040 | 288/288 | EXACT_MATCH | None / 0 | False |

#### Remaining protected row losses vs canonical (51)

| object | exact symbol | native RVA | old/new size | new status | first unmasked diff / count | RVA still strict |
|---|---|---:|---:|---|---|---|
| `C_Util.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192/- | MISSING | None / None | True |
| `Huffman.obj` | `?Save@HuffmanBuilder@@QAEHPAVDStream@@@Z` | 0x27ab0 | 320/320 | UNPROVEN | 0xc9 / 2 | False |
| `MoveObject.obj` | `?DoSolidBBoxCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2@Z` | 0x3b970 | 1232/1232 | UNPROVEN | 0x37d / 15 | False |
| `MoveObject.obj` | `?FindObjectsInMovement@@YAXPAUMoveState@@PAUFastNode_t@@PAPAVDObject@@AAH@Z` | 0x3ce80 | 368/368 | UNPROVEN | 0xf5 / 4 | False |
| `MoveObject.obj` | `?MaybeCollideWorldModel@@YAXPAUMoveState@@PAVDObject@@@Z` | 0x3de60 | 1696/1696 | UNPROVEN | 0xa6 / 216 | False |
| `MoveObject.obj` | `?Norm@?$_CVector@M@@QAEXM@Z` | 0x3e730 | 112/112 | UNPROVEN | 0x3f / 38 | False |
| `NetMgr.obj` | `?CreateGroupPacket@CNetMgr@@QAEXAAV?$SmartPointer@VCPacket@@@@@Z` | 0x41320 | 384/384 | UNPROVEN | 0xa6 / 4 | False |
| `NetMgr.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192/192 | UNPROVEN | 0x40 / 3 | True |
| `NetMgr.obj` | `?WriteType@CPacket@@QAEXG@Z` | 0x235e0 | 336/336 | UNPROVEN | 0x69 / 4 | False |
| `Packet.obj` | `?WriteRaw@CPacket@@QAEXPAXG@Z` | 0x42ab0 | 352/352 | UNPROVEN | 0x93 / 4 | False |
| `S_Net.obj` | `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 | 32/32 | UNPROVEN | 0x2 / 22 | False |
| `S_Net.obj` | `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x4aa10 | 464/464 | UNPROVEN | 0x15 / 329 | False |
| `ServerMgr.obj` | `?PreUpdateObjects@CServerMgr@@QAEXXZ` | 0x55e40 | 560/560 | UNPROVEN | 0xf6 / 12 | False |
| `clientde_impl.obj` | `?SendToServer@LTClientDE@@UAEKAAVLMessage@@EK@Z` | 0x60e0 | 464/464 | UNPROVEN | 0x79 / 3 | False |
| `clientde_impl_sys.obj` | `?cis_BackupSurface@@YAHPAVCisSurface@@@Z` | 0xde60 | 192/192 | UNPROVEN | 0x23 / 2 | False |
| `clmessagehelper.obj` | `?WriteHStringArgList@CLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | 0x11f70 | 592/592 | UNPROVEN | 0x175 / 1 | False |
| `clmessagehelper.obj` | `?WriteObject@CLMessageHelper@@UAEKPAVLMessageImpl@@PAVDObject@@@Z` | 0x11d60 | 528/528 | UNPROVEN | 0x136 / 1 | False |
| `collision.obj` | `?DoInterObjectCollisionResponse@@YAXPAVSMoveAbstract@@PAVDObject@@1PAV?$_CVector@M@@M@Z` | 0x14cb0 | 640/640 | UNPROVEN | 0x23 / 503 | False |
| `collision.obj` | `?DoObjectCollisionResponse@@YAXPAVCollisionInfo@@PAUCollideInfo@@PAVDObject@@2PAUNode_t@@@Z` | 0x14af0 | 448/448 | UNPROVEN | 0x6f / 6 | False |
| `collision.obj` | `?FitIntoPushawayPlanes@@YAXXZ` | 0x14500 | 640/640 | UNPROVEN | 0x19c / 5 | False |
| `collision.obj` | `?SimpleBoxBSPIntersect@@YAHPAUNode_t@@PAUPhysicsSphere@@@Z` | 0x13000 | 192/192 | UNPROVEN | 0x35 / 4 | False |
| `de_mainworld.obj` | `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x1c410 | 144/144 | UNPROVEN | 0x20 / 68 | False |
| `de_mainworld.obj` | `?w_InitLightTableFromLightObjects@@YAXPAVDStream@@PAUWorldBsp_t@@PAULightTable_t@@@Z` | 0x1b380 | 1024/1024 | UNPROVEN | 0x152 / 15 | False |
| `de_mainworld.obj` | `?w_LoadWorldBsp@@YAKPAULoadWorldRequest_t@@PAUMainWorld_t@@HPAPAUWorldBsp_t@@PAK3H@Z` | 0x19a20 | 4400/4400 | UNPROVEN | 0x345 / 2 | False |
| `de_mainworld.obj` | `?w_ReadClientData@@YAXPAVDStream@@PAUWorldBsp_t@@@Z` | 0x1be90 | 320/320 | UNPROVEN | 0xaa / 4 | False |
| `de_objects.obj` | `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 | 720/720 | UNPROVEN | 0x3 / 148 | False |
| `de_objects.obj` | `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x1ce10 | 1216/1232 | UNPROVEN | 0x3a / 933 | False |
| `dstream.obj` | `?ReadString@DStream@@UAEKPADK@Z` | 0x21350 | 256/256 | UNPROVEN | 0xe9 / 1 | False |
| `effects.obj` | `?Rotate_Init@@YAPAXPAUSurfaceData_t@@HPAPAD@Z` | 0x22d40 | 128/128 | UNPROVEN | 0x39 / 4 | False |
| `ftclient.obj` | `?ftc_ProcessPacket@@YAXPAUFTClient_t@@PAVCPacket@@@Z` | 0x23360 | 320/320 | UNPROVEN | 0x64 / 3 | False |
| `ftserv.obj` | `?WriteType@CPacket@@QAEXG@Z` | 0x235e0 | 336/336 | UNPROVEN | 0x69 / 3 | False |
| `impl_common.obj` | `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z` | 0x28390 | 320/320 | UNPROVEN | 0xd3 / 8 | False |
| `impl_common.obj` | `?ic_InterpolateRotation@@YAKPAUDRotation_t@@00M@Z` | 0x29150 | 320/320 | UNPROVEN | 0xd / 16 | False |
| `impl_common.obj` | `?ic_UncompressRotation@@YAXPADPAUDRotation_t@@@Z` | 0x2b1e0 | 1648/1648 | UNPROVEN | 0x36 / 332 | False |
| `lmessage.obj` | `?WriteByte@LMessageImpl@@UAEKE@Z` | 0x34380 | 336/336 | UNPROVEN | 0x6a / 1 | False |
| `lmessage.obj` | `?WriteHString@LMessageImpl@@UAEKPAUHSTRING_t@@@Z` | 0x35140 | 576/576 | UNPROVEN | 0x157 / 1 | False |
| `lmessage.obj` | `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | 336/336 | UNPROVEN | 0x65 / 4 | True |
| `model_construct.obj` | `?MatMul@@YAXPAUDMatrix@@00@Z` | 0x1d2d0 | 720/720 | UNPROVEN | 0x3 / 148 | False |
| `model_construct.obj` | `?model_GenerateGeometry@@YAXPAUModel_t@@KK@Z` | 0x36730 | 560/560 | UNPROVEN | 0xb7 / 82 | False |
| `render.obj` | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | 0x44ca0 | 400/400 | UNPROVEN | 0x2 / 291 | False |
| `s_client.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192/192 | UNPROVEN | 0x40 / 3 | True |
| `s_client.obj` | `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 | 32/32 | UNPROVEN | 0x2 / 22 | False |
| `s_client.obj` | `?WriteEndUpdateInfo@@YAXPAVCServerMgr@@PAUClient_t@@PAVCPacket@@@Z` | 0x47d60 | 512/512 | UNPROVEN | 0x124 / 3 | False |
| `s_client.obj` | `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | 336/336 | UNPROVEN | 0x69 / 1 | True |
| `s_client.obj` | `?sm_ProcessNagledPackets@@YAXPAVCServerMgr@@PAUUpdateInfo@@PAUClient_t@@@Z` | 0x47f60 | 512/512 | UNPROVEN | 0x3c / 9 | False |
| `s_client.obj` | `?sm_UpdateClientInWorld@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x48400 | 1840/1840 | UNPROVEN | 0x4da / 9 | False |
| `serverde_impl.obj` | `?SendToClient@LTServerDE@@UAEKAAVLMessage@@EPAUHCLIENT_t@@K@Z` | 0x4f4f0 | 464/464 | UNPROVEN | 0x72 / 3 | False |
| `shellnet.obj` | `?OnUpdatePacket@@YAKPAVCClientShell@@PAVCPacket@@@Z` | 0x59620 | 1056/1056 | UNPROVEN | 0x5a / 8 | False |
| `slmessagehelper.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192/192 | UNPROVEN | 0x40 / 3 | True |
| `slmessagehelper.obj` | `?WriteHStringArgList@SLMessageHelper@@UAEKPAVLMessageImpl@@HPAPAD@Z` | 0x5d220 | 592/592 | UNPROVEN | 0x175 / 1 | False |
| `tcpdriver.obj` | `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x646e0 | 288/288 | UNPROVEN | 0x7 / 227 | False |

#### Canonical losses recovered relative to C04 (4)

| object | exact symbol | native RVA | old/new size | new status | first unmasked diff / count | RVA still strict |
|---|---|---:|---:|---|---|---|
| `Packet.obj` | `?Append@CPacket@@QAEHAAV1@@Z` | 0x42950 | 80/80 | EXACT_MATCH | None / 0 | True |
| `S_Net.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | 192/192 | EXACT_MATCH | None / 0 | True |
| `SoundBuffer.obj` | `?Reload@CSoundBuffer@@UAEKXZ` | 0x5dcb0 | 624/624 | EXACT_MATCH | None / 0 | True |
| `tcpdriver.obj` | `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | 336/336 | EXACT_MATCH | None / 0 | True |

### Server.dll

#### Strict row gains vs canonical (5)

| object | exact symbol | native RVA | old/new size | new status | first unmasked diff / count | RVA still strict |
|---|---|---:|---:|---|---|---|
| `collision.obj` | `?FitIntoPushawayPlanes@@YAXXZ` | 0x3503 | 440/440 | EXACT_MATCH | None / 0 | False |
| `model_construct.obj` | `?model_GenerateGeometry@@YAXPAUModel_t@@KK@Z` | 0x13d5e | 374/372 | EXACT_MATCH | None / 0 | False |
| `motion.obj` | `?Cross@?$_CVector@M@@QBE?AV1@V1@@Z` | 0x15ac9 | 58/58 | EXACT_MATCH | None / 0 | False |
| `serverde_impl.obj` | `?si_GetAttachedModelNodeTransform@@YAKPAUHATTACHMENT_t@@PADPAV?$_CVector@M@@PAUDRotation_t@@@Z` | 0x249e6 | 645/645 | EXACT_MATCH | None / 0 | False |
| `serverde_impl.obj` | `?si_TiltToPlane@@YAXPAVDObject@@PAV?$_CVector@M@@@Z` | 0x25322 | 387/387 | EXACT_MATCH | None / 0 | False |

#### Remaining protected row losses vs canonical (26)

| object | exact symbol | native RVA | old/new size | new status | first unmasked diff / count | RVA still strict |
|---|---|---:|---:|---|---|---|
| `MoveObject.obj` | `?DoSolidBBoxCollision@@YAHPAUMoveState@@PAVDObject@@AAV?$_CVector@M@@2@Z` | 0x16f1a | 926/923 | UNPROVEN | 0x211 / 176 | False |
| `MoveObject.obj` | `?Norm@?$_CVector@M@@QAEXM@Z` | 0x184d3 | 51/51 | UNPROVEN | 0x18 / 2 | False |
| `NetMgr.obj` | `?CheckUnguaranteedInternal@CNetMgr@@QAEHPAVCBaseConn@@PAVCPacket@@@Z` | 0x1995a | 1050/1050 | UNPROVEN | 0xd0 / 20 | False |
| `S_Net.obj` | `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x1e15d | 223/223 | UNPROVEN | 0x35 / 5 | False |
| `ServerMgr.obj` | `?PreUpdateObjects@CServerMgr@@QAEXXZ` | 0x26845 | 511/511 | UNPROVEN | 0xf7 / 4 | False |
| `collision.obj` | `?CollideWithWorld@@YAXPAUCollideRequest@@PAUCollideInfo@@@Z` | 0x294f | 966/966 | UNPROVEN | 0x1c3 / 4 | False |
| `collision.obj` | `?ReallyClassifyPointsGeneric@@YAHPAUClassifyPoints@@@Z` | 0x1d5c | 129/129 | UNPROVEN | 0x1d / 17 | False |
| `de_mainworld.obj` | `?MatVMul_3x3@@YAXPAV?$_CVector@M@@PAUDMatrix@@0@Z` | 0x7d0b | 83/83 | UNPROVEN | 0xe / 12 | False |
| `de_mainworld.obj` | `?w_GenerateTextureCoordinates@@YAXPAUWorldPoly_t@@@Z` | 0x7d5e | 111/111 | UNPROVEN | 0x50 / 6 | False |
| `de_mainworld.obj` | `?w_NodeForIndex@@YAPAUNode_t@@PAUWorldBsp_t@@H@Z` | 0x6d0e | 45/47 | UNPROVEN | 0x1 / 11 | False |
| `de_mainworld.obj` | `?w_TransformWorldModel@@YAXPAUWorldModelInstance_t@@PAUDMatrix@@@Z` | 0x7b5d | 338/338 | UNPROVEN | 0x107 / 4 | False |
| `de_objects.obj` | `?obj_SetupWorldModelTransform@@YAXPAUWorldModelInstance_t@@@Z` | 0x838a | 424/428 | UNPROVEN | 0x9f / 237 | False |
| `de_objects.obj` | `?quat_ConvertToMatrix@@YAXPAMQAY03M@Z` | 0x8532 | 277/277 | UNPROVEN | 0x39 / 11 | False |
| `dstream.obj` | `?ReadString@DStream@@UAEKPADK@Z` | 0xa7bc | 180/180 | UNPROVEN | 0xa8 / 1 | False |
| `ftserv.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0xb6dd | 162/162 | UNPROVEN | 0x33 / 3 | True |
| `ftserv.obj` | `?NumBytesToWrite@CPacket@@QAEHXZ` | 0xb204 | 18/18 | UNPROVEN | 0x2 / 5 | False |
| `game_serialize.obj` | `?sm_RestoreNextObject@@YAKPAVCServerMgr@@PAVDStream@@PAVDObject@@K@Z` | 0xdedc | 387/387 | UNPROVEN | 0x117 / 3 | False |
| `geomroutines_includes.obj` | `?gr_SetupTransformation@@YAXPAV?$_CVector@M@@PAM0PAUDMatrix@@@Z` | 0xe2c6 | 141/141 | UNPROVEN | 0x27 / 6 | False |
| `impl_common.obj` | `?GetStandingOn@PhysicsLT@@UAEKPAVDObject@@PAVCollisionInfo@@@Z` | 0xee88 | 271/271 | UNPROVEN | 0xbd / 8 | False |
| `impl_common.obj` | `?quat_ConvertFromMatrix@@YAXPAMQAY03M@Z` | 0xf670 | 312/318 | UNPROVEN | 0x3 / 259 | False |
| `intersect_line.obj` | `?InsideConvex@@YAHPAUWorldPoly_t@@PAV?$_CVector@M@@@Z` | 0x11721 | 270/270 | UNPROVEN | 0xbe / 14 | False |
| `intersect_line.obj` | `?IntersectLineNode@@YAHPAUNode_t@@PAUIntersectRequest@@@Z` | 0x1158e | 403/403 | UNPROVEN | 0x3c / 14 | False |
| `model_construct.obj` | `?quat_ConvertToMatrixTransposed@@YAXPAMQAY03M@Z` | 0x14e40 | 277/277 | UNPROVEN | 0x39 / 11 | False |
| `s_client.obj` | `?NumBytesToWrite@CPacket@@QAEHXZ` | 0xb204 | 18/18 | UNPROVEN | 0x2 / 5 | False |
| `tcpdriver.obj` | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0xb6dd | 162/162 | UNPROVEN | 0x33 / 3 | True |
| `tcpdriver.obj` | `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x29943 | 264/266 | UNPROVEN | 0xa / 186 | False |

#### Canonical losses recovered relative to C04 (3)

| object | exact symbol | native RVA | old/new size | new status | first unmasked diff / count | RVA still strict |
|---|---|---:|---:|---|---|---|
| `MoveObject.obj` | `?ChangeObjectDimensions@@YAKPAUMoveState@@AAV?$_CVector@M@@HH@Z` | 0x17a10 | 489/489 | EXACT_MATCH | None / 0 | True |
| `serverde_impl.obj` | `?si_AnyPointsOnBackside@@YAHPAV?$_CVector@M@@HPAUDPlane_t@@@Z` | 0x2379f | 73/73 | EXACT_MATCH | None / 0 | True |
| `serverde_impl.obj` | `?si_AnyPointsOnFrontside@@YAHPAV?$_CVector@M@@HPAUDPlane_t@@@Z` | 0x23756 | 73/73 | EXACT_MATCH | None / 0 | True |


### Resumable handoff

Deliverable: `candidates/hc-mgr/mgr.patch`, against canonical f08ac162, includes the starting C04 layer plus selected manager source/header changes, diagnostics and this ledger. Added files must be included explicitly because ordinary git diff omits untracked headers. Patch applicability is checked in a private canonical source tree. No commit, push, checkout, reset, promotion or accepted-state publication was performed.

Continue from 32-final for source-only manager work,26a/27 for exact decoder recovery,25b-world for coherent world-type work, or31-private-stdlith for dependency/build-path diagnosis. Each full checkpoint carries source, objects, statuses, source hashes, hdrimpact vs canonical/C04, protection reports, byte distances and `$S` data. A falsified family needs new ancestry or a codegen discriminator before another variant. Do not seek count residues with filler or resurrect TU-selection guards.

### Delivered patch reproduction

The patch was both checked and actually applied to a private canonical tree. Git's existing attributes normalize line endings in objectmgr.cpp and this ledger; every applied source text is identical after CRLF/LF normalization. A fresh sequential build of **all eight images from the applied source tree** reproduces the measured final statuses: engine full JSON data exactly, other images under the unchanged generated-symbol normalization. All code, relocation/linker checks, vtables, bindings and conflict sets are preserved. This resolves the delivery/line-ending concern without weakening any oracle check. Applied-tree logs and applied-verification.json are retained.

Among the tested completed-manager source-only candidates, 21 has the fewest canonical strict-row regressions (77); private 31 has 75 but requires out-of-scope build-configuration changes and remains regressive. Neither result is accepted. The final package is validated again after this documentation-only update.
