# codex-rtmids: RTM front-end ID oracle

STATUS: done (bounded investigation; no strict-safe source winner).

RTM changes **when class-template member bodies receive front-end IDs**, which unused bodies consume IDs, and which function symbols reach c2. It does not change the SP3 c2 hash. The result is neither a uniform FE offset nor just a different BE continuation seed. The practical predictor is a sequence: original declaration/body IDs -> extra function-symbol materialization -> intermediate inline bucket walks -> expression keys. A uniform shift of the final inline IDs omits the decisive step in SoundMgr.

The genuine complete CPacket interface reproduces three of SoundMgr's four differing bytes with no strict-peer loss and closes Client MoveAttachments, but loses the Server MoveAttachments claim. No tested genuine context reproduces all the required choices while retaining both images' strict peers. No toolchain switch, source winner, search result or publication is proposed.

## Method and boundaries

Read CODEX_COMMON, GOALS, README, WORKFLOW, the c2hybrid/eqcost/steer reports, and VC5-CTX-01/03/08/09/10/11, VC5-RA-06/08 and VC5-X87-04. The relevant pinned Dynarray and collision reports were consulted for their existing causal controls and falsified source families. No sub-agents were used.

All writes are under this lane. `c2trace/lane.py` redirects compiler/debugger temporaries, context caches and new receipts; it uses existing compile-slot files read-only and the shared capture stub read-only. Sources are private byte copies. The RTM hybrid is selected through B2_TOOLS and read-only. Builds, micros and replays run serially. The canonical compiler tools, source, manifests, knowledge, accepted state, assets and verification remain unchanged.

Both front ends use the **same SP3 cl.exe, c2.exe, flags and include closure**. Client uses its manifest /MT /W3 /O2 and DE_CLIENT_COMPILE; Server uses /MT /W3 /O1 without that define. Exact commands and source identities are in each capture's `capture.json`; separate `frontend-identity.json` files identify the component swap.

| Component | SHA-256 |
|---|---|
| SP3 cl.exe, both front ends | bf9f9c74f756fed96e13f7f9a4273495c7dde0a1fb968e3ef6d760ad6d73dfeb |
| SP3 c1xx.dll | e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9 |
| RTM c1xx.dll | fea1e9fbbc2d204202f1a5ea61e5a938b17a92acda57e16dd53d4ec01c9d186b |
| SP3 c2.exe, all captures | e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae |

There are fresh paired captures for all five target TUs, extending the two required captures. Every one of these ten captures and the five genuine-header captures reproduces its entire COFF except TimeDateStamp on an unperturbed key replay. Allocation-history replays also pass that complete-object check. Original-ID/inline-origin replays reproduce all function payloads. These replay checks establish diagnostic integrity, not accepted source matching.

`F(n) = (n ^ (n >> 16)) & 0xffff`. Keys sort unsigned descending, high half first. Compiler routine names and role letters below are OURS. Original IDs mean IDs read from candidate compiler IL, not IDs recovered from the shipping image. Event numbers belong to a particular capture: an RTM event with the same number need not compare the same operands.

## Fresh object facts

The unchanged single-object verifier closes each target with RTM c1xx. The byte distances below are unmasked diagnostic distances; strict status additionally comes from engverify.

| Image / TU / target | Native RVA / emitted extent | SP3 bytes / first difference | RTM bytes / status | SP3 strict parents kept / lost |
|---|---|---|---|---|
| Client SoundMgr / Update | 0x621a0 / 2144 | 4 / +0x6bf | 0 / EXACT_MATCH | 48 / 0 |
| Client SMoveAbstract / MoveAttachments | 0x5d660 / 224 | 23 / +0x49 | 0 / EXACT_MATCH | 12 / 0 |
| Client impl_common / EncodeCompressRotation | 0x2a8c0 / 848 | 19 / +0xaf | 0 / EXACT_MATCH | 48 / 4 |
| Server collision / AddAndMoveBack | 0x36bb / 245 | 10 / +0x3f | 0 / EXACT_MATCH | 27 / 2 |
| Server serverde_impl / GetAttachedModelNodeTransform | 0x249e6 / 645 | 12 / +0xe3 | 0 / EXACT_MATCH | 218 / 1 |

Raw strict-set totals are Sound 48->50, SMove 12->14, impl_common 52->49, collision 29->29 and serverde_impl 219->219. Sound/SMove also emit a newly recognized compiler helper `??_H@YGXPAXIHP6EX0@Z@Z`; collision also gains Server ClipBoxIntoTree2. These extra object results are not accepted claims. The strict sets and every gained/lost name are retained in [pair-verification.json](pair-verification.json); full rows/vtables/conflicts are in each capture's `local-verification.json`. This is a local experiment, not an all-image or all-eight gate.

## ID comparison: seed versus original and generated IDs

The continuation seed is read directly from gl bytes [7:11].

| TU / image | SP3 seed | RTM seed | Delta |
|---|---:|---:|---:|
| SoundMgr / Client | 37195 | 38470 | +1275 |
| SMoveAbstract / Client | 35028 | 36315 | +1287 |
| impl_common / Client | 32885 | 33307 | +422 |
| collision / Server | 31050 | 31335 | +285 |
| serverde_impl / Server | 37859 | 39111 | +1252 |

Representative FE IDs show why no one offset describes RTM:

| Source symbol / context | SP3 FE | RTM FE | Delta |
|---|---:|---:|---:|
| Sound g_DebugLevel, after bdefs | 30157 | 30443 | +286 |
| Sound Update::this | 36644 | 37348 | +704 |
| Sound Update::dwFrameTime | 36653 | 37357 | +704 |
| Sound byte-array Insert::i, original IL | 37170 | 37809 | +639 |
| Sound byte-array _AllocateTArray::tPtr, original IL | 37193 | 38380 | +1187 |
| MoveAttachments::pState | 34928 | 35632 | +704 |
| MoveAttachments::pAttachment | 34931 | 35635 | +704 |
| EncodeCompressRotation::pRot | 32456 | 32839 | +383 |
| AddAndMoveBack::pPlane | 30777 | 31063 | +286 |
| AddAndMoveBack anonymous vector leaf | 30782 | 31068 | +286 |
| GetAttachedModelNodeTransform::pAttach | 37285 | 37989 | +704 |
| GetAttachedModelNodeTransform::right | 37293 | 37997 | +704 |

### SoundMgr: actual key inequalities and the first divergent inline walk

All four relevant operands are BE symbols at the deciding comparisons. `I` is Insert::i, `T` is the allocator result, and `X`/`B` are the anonymous index/receiver roles documented by the prior Dynarray causal control. I's descriptor has lost its source name at some comparison sites; its origin is independently established by the renumber trace.

| Role | SP3 ID | RTM ID | Delta | SP3 key low | RTM key low |
|---|---:|---:|---:|---|---|
| I | 38480 | 39870 | +1390 | 0x9650 | 0x9bbe |
| T | 38497 | 39859 | +1362 | 0x9661 | 0x9bb3 |
| X | 38433 | 39812 | +1379 | 0x9621 | 0x9b84 |
| B, used as `F(B)^0x122` | 38464 | 39843 | +1379 | 0x9762 | 0x9a81 |

Every listed key has high half **0x0001**. Native requires `F(I)>F(T)`, `F(I)>(F(B)^0x122)` and `F(X)>(F(B)^0x122)`. SP3 fails all three; RTM satisfies all three. The 0x122 recipe constant is unchanged. Examples of the SP3 comparisons are events 5201 and 6150; the latter compares I/T. The prior causal control reverses the family and removes exactly the four bytes; this lane observes the natural RTM result without forcing it.

| Integrated body -> caller | SP3 counter interval; I/T assignment | RTM interval; I/T assignment |
|---|---|---|
| allocator -> Insert | 38392..38394; T 37193->38393 | 39771..39773; T 38380->39772 |
| Insert -> Append | 38405..38433; I 37170->38408, T 38393->38425 | 39784..39812; I 37809->39798, T 39772->39787 |
| Append -> WriteType<word> | 38435..38464; I 38408->38439, T 38425->38456 | 39814..39843; I 39798->39829, T 39787->39818 |
| WriteType -> Update | 38468..38507; I 38439->38480, T 38456->38497 | 39847..39886; I 39829->39870, T 39818->39859 |

The **first mixed walk, Insert -> Append**, already reverses I/T. Its input buckets are SP3 I=306 / T=505, versus RTM I=945 / T=860. Ascending `id & 1023` traversal gives I first in SP3 and T first in RTM; later walks preserve that relation. Final I/T cannot be modeled by one small uniform offset: one grows by 1390, the other by 1362.

### SMoveAbstract: stable recipe, changed seed plus 103 allocations

Let A/B be the two anonymous BE operands. Both are allocated from caller **0x44bc36**, while processing MoveAttachments; they are not original FE locals or assignments in an inline bucket walk.

| | SP3 | RTM |
|---|---:|---:|
| A | 35162 | 36552 |
| B | 35163 | 36553 |
| A minus gl seed | 134 | 237 |
| `F(A)^0x122`, full key | 0x00018878 | 0x00018fea |
| `F(B)`, full key | 0x0001895b | 0x00018ec9 |

The required normalized relation `(F(A)^0x122)>F(B)` changes false->true. High halves stay **0x0001**, and the 0x122 constant is unchanged. SP3 event 406 compares B against A's expression. RTM sorts them in the other order, so comparing raw return signs at event 406 would be misleading.

The extra **+103** beyond the seed shift is now fully accounted for by allocator call site **0x4284db**: 81 calls become 184 before A. Every other allocation-call-site count is unchanged. Their ESI labels identify real extra function symbols, including unused CMoArray specialization accessors and `_CVector<double>` methods. There are no missing allocation IDs in the measured seed-to-A interval.

The analogous Sound interval, seed to the first allocator->Insert walk, is 1197 versus 1301 allocations: **+101 at 0x4284db, +2 at inline-renumber return 0x44ac25, +1 at 0x434327**. This accounts for the entire +104 before the chain; adding the +1275 seed delta gives its +1379 interval shift. Details and unchanged-object integrity checks: [allocation-summary.json](allocation-summary.json), capture `allocation-history.json` files.

### Other three RTM closures

| Target / normalized expression | SP3 inputs | RTM inputs | High / low comparison |
|---|---|---|---|
| Encode: A=`F(pRot)^F(zs)^0x159`, B=`F(ys)^0xd2` | pRot FE32456; zs BE33808; ys BE33807 | pRot FE32839; zs BE34247; ys BE34246 | High 0x0102 both; lows **fb81 > 84dd** become **04d9 < 8514** |
| Add: A=`F(pPlane)^0x122`, B=`F(V)` | FE30777 / FE30782 | FE31063 / FE31068 | High 0x0001 both; lows **791b > 783e** become **7875 < 795c** |
| Attached: A=`F(right)`, B=`F(pAttach)^0x122` | FE37293 / FE37285 | FE37997 / FE37989 | High 0x0001 both; lows **91ad > 9087** become **946d < 9547** |
| Attached: A=`F(right)`, B=`F(hAttachment)^0x122` | FE37293 / FE37280 | FE37997 / FE37984 | High 0x0001 both; lows **91ad > 9082** become **946d < 9542** |

Encode's BE inputs move by +439, decomposing as seed +422 plus +17 generation history. Its FE input moves by +383. The reported FE +312 is especially concrete: **32456+312=32768**. RTM puts pRot at 32839, crossing that same bit-15 boundary; this clears the top low-key bit in A by XOR cancellation. No changed high cost or changed 0x159/0xd2 constant is needed to explain this comparison.

Do not extrapolate every downstream Add comparison using a frozen internal-LR constant. SP3 final events 6226/6227 need two reversals in the prior causal control. The corresponding RTM sequence has reordered operands; its late recipes with constants 0xa7/0xaa still compare in their old numeric direction although the function is exact. Internal operand roles/sort history have changed. This agrees with the prior held-out failure of frozen Add predictions at shifts 202..206. The first relation above is directly comparable; the whole function needs recapture.

## Construct-cost calibration

[calibrate.py](calibrate.py) retains 75 standalone diagnostic source cases, their objects, captured gl inputs and compiler logs under `calibration/O1` and `calibration/O2`. Both profiles use /MT /W3. There are 300 final profile/front-end/case compiles. The complete FE-marker and seed results are **identical between /O1 and /O2**. All invented names and bodies in these micros are diagnostic only, never candidates.

The trailing local static's `marker$S<number>` suffix reads the FE counter. Baseline marker ID=167 and gl seed=168. These are FE costs, distinct from vc5phase's approximate $T measurements that can include BE work.

| Construct | SP3 FE cost | RTM FE cost |
|---|---:|---:|
| extern, global, typedef | 1 | 1 |
| prototype with no parameters / two parameters | 1 / 3 | 1 / 3 |
| empty class/struct; struct with 2 or 3 fields; union | 7 | 7 |
| enum with three enumerators | 4 | 4 |
| ordinary function with no parameters / one parameter | 2 / 3 | 2 / 3 |
| added local / if / if-else / while | +1 / +1 / +2 / +3 | same |
| for, including its one local | +4 | +4 |
| cast / goto+label / ternary | +1 / +2 / +0 | same |
| unused ordinary inline returning a constant / its one-parameter form | 2 / 3 | 2 / 3 |
| template declaration only / template with unused body, no specialization | 1 / 2 | 1 / 2 |
| empty or field-only template specialization | 10 | 10 |
| specialization with member prototype, no body | 12 | 12 |
| specialization with unused in-class nonstatic member body | 12 | **14** |
| same, one / two body locals | 12 / 12 | **15 / 16** |
| same, an if / a for with its local | 12 / 12 | **15 / 18** |
| unused in-class static member body / plus a local | 12 / 12 | **13 / 14** |
| two specializations, each with one unused nonstatic body | 22 | **26** |
| unused out-of-class member definition / plus a local | 13 / 13 | 13 / 13 |
| pointer to specialization, without completing it | 4 | 4 |

The used-body controls distinguish **schedule** from a permanently different cost:

| Case | SP3 marker / final seed | RTM marker / final seed |
|---|---|---|
| unused in-class f() | 179 / 180 | 181 / 182 |
| used in-class f() | 181 / 184 | 183 / 184 |
| used in-class f() with local | 181 / 185 | 184 / 185 |
| used constructor | 188 / 191 | 190 / 191 |
| used destructor | 196 / 199 | 198 / 199 |
| two bodies, only one used | 183 / 186 | 187 / 188 |

Thus RTM charges an unused nonstatic in-class body 2 IDs at specialization completion, plus its local/control costs; static bodies start at 1. Explicit parameters already contribute to the specialization's declaration cost and do not increase that differential. SP3 defers body costs until use; used bodies can end with equal total seeds but different earlier marker IDs. An unused out-of-class definition does not show this RTM differential. This is a measured allocation/instantiation policy; no claim is made about an unobserved internal c1xx AST implementation.

[header_calibrate.py](header_calibrate.py) independently measures unmodified real headers, with diagnostic markers and no reconstruction candidate:

| Actual header context | SP3 marker / seed | RTM marker / seed | Marker / seed delta |
|---|---|---|---|
| DVector header, pointer only | 592 / 593 | 592 / 593 | 0 / 0 |
| DVector float object | 685 / 688 | 971 / 994 | **286 / 306** |
| DVector double object | 685 / 688 | 971 / 994 | **286 / 306** |
| sizeof(DVector), no object constructor | 676 / 677 | 962 / 985 | **286 / 308** |
| bdefs | 30155 / 30158 | 30441 / 30464 | **286 / 306** |
| servermgr | 34698 / 34749 | 35402 / 36046 | **704 / 1297** |
| servermgr + moveobject + s_Object + impl_common | 34905 / 34958 | 35609 / 36253 | **704 / 1295** |
| clientmgr | 35595 / 35646 | 36299 / 36943 | **704 / 1297** |
| SoundMgr's complete include prefix | 36346 / 36397 | 37050 / 37694 | **704 / 1297** |

This reproduces the real +286 and +704 FE shifts without changing any header. In SP3 terms, a missing used member-body local costs one ID, an actual missing no-argument prototype costs one, and a real two-parameter prototype costs three. But **+704 is not evidence that 704 genuine declarations are absent**. RTM front-loads bodies that SP3 may never parse, reorders the IDs of bodies both eventually use, and adds BE function symbols. There is no unique integer N of one missing source construct that explains all five rows.

## Predictions for genuine-header work

[predictions.json](predictions.json) retains exact recipes and sampled costs. Existing eqcost force results remain causal diagnostics; no forced object enters a build. A number below is a fixed-recipe requirement, not permission to supply declarations of that count.

| Row | Conditional numeric requirement | Genuine context to inspect / placement |
|---|---|---|
| Sound Update | Satisfy all three I/T/X/B inequalities above; input I/T and the intermediate bucket walk matter | Complete the authentic packet/container interface and body definitions; propagate original IDs and the continuation seed through every inline level. A final uniform BE shift is insufficient. Full CPacket leaves only I/T wrong. |
| Client MoveAttachments | First positive final BE shift +166; FE-only inert | Genuine total-TU declaration/body completion, or earlier real inline/function-symbol materialization, must move the generated A/B IDs. Content after its own FE locals can affect the BE seed. Full CPacket naturally shifts A/B by +259 and closes Client, but breaks Server. |
| Client Encode | First FE or combined shift +312, putting pRot at 32768; RTM actually gives FE+383 / BE+439 | Restore source-attested context before the function's parameter creation, and recapture the quaternion inline leaves. Full CPacket gives FE+78 / BE+104 and stays below the boundary. No specific authentic missing header of cost 312 has been identified. |
| Server AddAndMoveBack | Frozen two-decision profile first admits +199 (then 200/201); RTM own FE shift +286 is exact after changed earlier sorts | Context before pPlane/vector leaf creation, including the actual base/type/header definitions. Existing direct +199..206 probes lose peers; no filler or relocated unused prototype block is a candidate. Final LR constants must be re-read. |
| Server AttachedModelNodeTransform | The two displayed load-order inequalities first admit FE+96; RTM FE+704 satisfies them | Genuine manager/model/attachment interface declarations before these locals. Preserve the nodePos/right/up/forward product profile too. Full CPacket's FE+119 satisfies the two load inequalities but changes another ordering and worsens 12->16. +96 is not a proved whole-function source window. |
| Server FitIntoPushawayPlanes | FE+2 at event 5769; `(F(30738)^F(30742)^F(30747)) & 8 == 0` | Genuine declarations before pts/index/plane creation, or authentic used-body/local context before that point. Two real declaration costs can supply +2; a wholesale interface has additional effects. |
| Server DoInterObjectCollisionResponse | FE+1 at event 8234; `(F(31004)^0x1d1) < (F(31005)^0x1d1)` | A genuine header/global/prototype cost before these parameter IDs, or genuine earlier body parsing. A no-parameter prototype/typedef costs 1; no missing named declaration has been authenticated here. |
| Client ClipBoxIntoTree2 | FE+2 at event 5155; `F(g_WholeSphere=30510)&8 == 0` | Genuine context must precede the **global sphere definition**, not merely Clip's body. A local declaration near Clip is too late. |
| Client PopSmallest | FE+3 at event 1183; nodes30642/index30644/iSmallest30645 recipes | Genuine context before these parameter/local IDs; a real two-parameter API prototype costs 3. The full dsys interface is already falsified, and the Server copy requires the opposite order for identical IDs. |
| Client gr_SetupTransformation | FE+1 at event 583; pScale30525/pMat30526, both XOR 0x122 | Genuine geometry API/header context before these parameters. The prior genuine geometry declarations close Client but lose the Server copy. |

Costs 1/2/3 above describe legitimate construct kinds, **not identified missing declarations**. We cannot infer a named original header from a key inequality. The missing provenance remains explicit.

There are nonempty intersections among the selected failing comparisons: the three collision KEY-ORDER events first overlap at **+3**; adding Add's two frozen requirements first overlaps at **+199**. Across the six FE KEY-ORDER events, the sampled 0..512 intersection is **{323,387,451}**. Therefore differing minimum costs alone do not prove incompatibility. These intersections are saved in [prediction-intersections.json](prediction-intersections.json).

They do not solve the paired images. The pinned collision evidence gives identical FE recipes but opposite preservation requirements for Client/Server Fit and response; Pop likewise has opposite native orders with identical IDs. The previous direct collision scans have no common protected-parent shift. Sound also requires a changed intermediate clone order, outside a uniform-final-ID model. A common **uniform declaration block** is consequently insufficient for the complete protected family. One genuine shared header can still produce different image effects through actual build conditionals, use/instantiation and inline history; the dsys +77 Client / +31 Server observation is an existing example. No image-specific source fork or artificial compensating declarations are proposed.

## Genuine candidates and falsifiers

Only two source-context candidates were tested, plus a private-header location control. Hypotheses, predictions and falsifiers were written before their compiles in `header-hypothesis.json` and `typed-hypothesis.json`.

1. **Complete CPacket interface**, [headers/packet-full/packet.h](headers/packet-full/packet.h): expose the existing source-attested `__LT1_PACKET_MEMBERS__` member set in the header and remove its duplicate TU-specific member blocks. Bodies/names already have canonical Shogo Linux/debug provenance. Exact original Windows declaration order is uncertain. No local prototype donation, new filler, altered layout, dummy call or explicit unused instantiation is added. New discriminator over the prior broad header work: measure original FE, continuation, function-symbol and intermediate-clone effects under the now-observed RTM policy.
2. **Same header plus genuine Sound WriteWord boundary**, [SoundMgr-fullpacket-typed.cpp](SoundMgr-fullpacket-typed.cpp): replace the TU's one WriteType<word> call with its real typed helper. The older reduced-header negative did not have the now-measured three-byte improvement, so this is a bounded re-entry against the remaining destination SIB, not an unmotivated repeated sweep.

The control uses a byte-identical packet.h at an equal-length private header path. It retains all 48 Sound parents and all four baseline bytes. Candidate and peer baseline compiles use the unchanged `compiler_kb.py try --peers`; the baseline never receives the private include path.

| Candidate / TU / image | Target bytes before -> after | First difference before -> after | Strict before -> after; gains / losses |
|---|---|---|---|
| Header location control / Sound / Client | 4->4 | 0x6bf->0x6bf | 48->48; 0 / 0 |
| Full CPacket / Sound / Client | **4->1** | 0x6bf->0x6c3 | 48->48; 0 / 0 |
| Full CPacket + typed call / Sound / Client | **4->1** | 0x6bf->0x6c3 | 48->48; 0 / 0 |
| Full CPacket / SMove / Client | **23->0** | 0x49->none | **12->13; 1 / 0** |
| Full CPacket / SMove / Server | **0->19** | none->0x3e | **16->15; 0 / 1** |
| Full CPacket / impl_common / Client | 19->19 | 0xaf->0xaf | 52->51; 2 / 3 |
| Full CPacket / impl_common / Server | 0->0 | none->none | 72->68; 0 / 4 |
| Full CPacket / serverde_impl / Server | 12->16 | 0xe3->0xd0 | 219->217; 0 / 2 |
| Full CPacket / serverde_impl / Client partner | 903->1411 | 0x5c3->0x1e6 | 202->201; 0 / 1 |

SoundMgr is Client-only in the manifest. Every other tested source was checked in both images. All lost/gained names and full target measurements are in [trial-measurements.json](trial-measurements.json) and `trials/*/try.json`. The packet family is rejected: even the sole strict target gain loses its partner image. Sound's no-loss byte improvement is useful frontier evidence, but **does not gain a strict row** and is not a whole-header winner.

The candidate's actual ID changes explain its partial success:

| Candidate context | Seed delta | Relevant ID changes |
|---|---:|---|
| Sound full CPacket | +203 | own locals +120; original I/T +203; final I/T/X/B all +212 |
| SMove full CPacket / Client | +243 | pState +120; A/B +259 (35421/35422), native relation now true |
| Encode full CPacket / Client | +102 | pRot +78 (32534), ys/zs +104 (33911/33912), boundary not crossed |
| Attached full CPacket / Server | +188 | relevant own locals +119, including right37412/pAttach37404/hAttachment37399 |

Sound's final I=38692 < T=38709 remains wrong, while X=38645 and B=38676 now satisfy the two receiver-key inequalities. The first mixed bucket walk still assigns I before T. Full CPacket therefore fixes precisely the three source-load/final-store bytes and leaves the destination store's SIB at +0x6c3. The typed call changes the clone chain but not this residual outcome. Candidate captures and the Sound origin trace retain the exact recipes instead of inferring a uniform offset from the byte count.

## Winner, gate and handoff

**Winner: none.** `search.py` was not run: Sound gains no strict row, and the Client Move strict gain loses the Server claim. The worker cannot publish; promotion and its three clean all-eight builds were not invoked. There is no gate pass or refusal and no new accepted strict fact. No verify-only run, commit, push, reset, stash, journal deletion, binary patch, transplant or verifier relaxation occurred.

Images actually compiled are Client.exe and Server.dll. The four renderer images and ima.dll/softsnd.dll were not rebuilt. Their accepted state, and all accepted Client/Server state, remain unchanged. RVAs/sizes, NOT_LINKED/IGNORED, verified vtables, relocation/reference/linker checks and conflicts remain protected by the unchanged integrator gate.

The useful handoff is the measured eager/deferred template-body cost model, the exact +103/+104 BE decomposition, the Sound first divergent bucket walk, the Encode 32768 boundary, and the rejected but informative complete CPacket interface. Header work should predict original IDs and all intermediate walks for both images before compiling another candidate. It should not mimic RTM with unused instantiations, moved unused prototypes or a declaration-count block.

Reproduction entry points: `capture_pairs.py`, `origin.py`, `allocation_history.py`, `calibrate.py O1|O2`, `header_calibrate.py`, `predict_regions.py`, `try_header.py`, `capture_header.py`, `verify_pairs.py`, `trial_measurements.py`. Sources/objects/IL inputs and compiler logs remain private and resumable. [EVIDENCE.json](EVIDENCE.json) pins the principal inputs and outputs; the claim and returned handoff receipts are also private to this lane.
