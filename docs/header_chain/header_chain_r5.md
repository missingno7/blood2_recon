# hc-r5 network/transfer recovery

OURS: partial recovery against `3518dacd` in the assigned hc-r5 worktree. 8 of 13 canonical strict losses recovered; both listed gains retained; Client NetMgr `ReallySendPacket` is an additional strict gain. 5 canonical lane losses remain. No starting strict row, RVA/extent claim, protected status, verified vtable or conflict set is weakened.

Selected evidence: `candidates/hc-r5/selected-include-order/`. Apply `rec.patch` and `header.patch` together. The latter adds only the two transfer interface headers consumed by their own TUs. Existing shared headers are unchanged in the winner. Rejected shared proposals are separate files and must not be applied as part of the winner.

No commit, push, reset, checkout or promotion was run. Full suites used explicit `--root` and therefore did not publish accepted state. The ordinary all-eight preservation comparison passes against the start; the normal promotion gate was prohibited and was not run. The complete tree remains non-promotable against canonical: 65 strict-row and 14 fully verified-vtable failures, including other lanes' inherited losses.

## Selected source changes

- NetMgr uses its actual network dependencies directly, rather than the server-manager umbrella. The copied CNetHandler interface is identical to the existing four-slot manager view. The existing `sizeof(CNetMgr)==0xd4` compilation check remains. This restores three Client rows and gains strict `ReallySendPacket` (1152 bytes at RVA 0x40290). The focused-header experiment was not applied to TCPDriver or FTServ, where it regressed peers.
- FTClient/FTServ recover complete public API headers from pinned AVP2 ancestry, with the older server-flag pair independently present in Jupiter and already defined by LT1. Existing initialization structure layouts and callback types were moved verbatim; uncertain callback names remain labelled. FTClient also uses the Mac capacity wrapper; FTServ uses both Mac GetPacketID calls.
- S_Net changes both packet-buffer indices from char to int. Shogo debug 0x4920d stores them as dwords at 0x49276/0x49285. This restores the Server message queue caller. Its existing common utility header is parsed before the concrete manager header, using its real bdefs/de_file prerequisites; this restores the Client packet capacity getter. Original include placement remains a hypothesis. Other rejected S_Net source families remain private experiments.

## All eight images

Counts are strict rows / distinct strict RVAs / distinct-RVA bytes. Generated Intel names use only the verifier's existing unique declared identity; raw hdrimpact is retained.

| Image | Canonical | Start | Selected | Starting strict losses | Other-six full-detail equality |
|---|---:|---:|---:|---:|---|
| Server.dll | 1650 / 1485 / 176554 | 1632 / 1467 / 171735 | 1634 / 1469 / 172075 | 0 | engine changed |
| Client.exe | 2239 / 2089 / 333034 | 2215 / 2069 / 317898 | 2222 / 2074 / 320122 | 0 | engine changed |
| d3d.ren | 350 / 281 / 169712 | 352 / 282 / 179168 | 352 / 282 / 179168 | 0 | True |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 | 0 | True |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 | 0 | True |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 | 0 | True |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 | 0 | True |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 | 0 | True |

The selected full build preserves all starting strict rows, NOT_LINKED/IGNORED classifications, verified vtables, and conflict sets. All other six images are identical in full detail under the existing generated-name identity. Native relocation, call/data/IAT, linker and ambiguity checks were unchanged.

## TU diagnoses and counts

| Image | Object | Canonical | Start | Selected |
|---|---|---:|---:|---:|
| Client.exe | NetMgr.obj | 65 | 62 | 66 |
| Client.exe | S_Net.obj | 21 | 19 | 20 |
| Client.exe | ftclient.obj | 8 | 7 | 8 |
| Client.exe | ftserv.obj | 17 | 17 | 18 |
| Client.exe | tcpdriver.obj | 42 | 41 | 41 |
| Server.dll | NetMgr.obj | 82 | 83 | 83 |
| Server.dll | S_Net.obj | 33 | 31 | 32 |
| Server.dll | ftserv.obj | 27 | 25 | 26 |
| Server.dll | tcpdriver.obj | 49 | 48 | 48 |

## Every triaged lane row, plus the new gain

Each distance is emitted extent / differing unmasked bytes @ first difference, independently anchored at the canonical/native RVA. Distance zero alone is diagnostic; the status column is the ordinary full-suite strict result.

| Image / object | Exact symbol | RVA | Canonical status | Start distance | Selected distance | Selected status |
|---|---|---:|---|---|---|---|
| Client.exe / NetMgr.obj | `?CreateGroupPacket@CNetMgr@@QAEXAAV?$SmartPointer@VCPacket@@@@@Z` | 0x41320 | EXACT_MATCH | 384 / 4 @ 0xa6 | 384 / 0 @ none | EXACT_MATCH |
| Client.exe / NetMgr.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | EXACT_MATCH | 192 / 3 @ 0x40 | 192 / 0 @ none | EXACT_MATCH |
| Client.exe / NetMgr.obj | `?ReallySendPacket@CNetMgr@@QAEHPAVCPacket@@PAVCBaseConn@@@Z` | 0x40290 | UNPROVEN | 1152 / 244 @ 0x2af | 1152 / 0 @ none | EXACT_MATCH |
| Client.exe / NetMgr.obj | `?WriteType@CPacket@@QAEXG@Z` | 0x235e0 | EXACT_MATCH | 336 / 4 @ 0x69 | 336 / 0 @ none | EXACT_MATCH |
| Client.exe / S_Net.obj | `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 | EXACT_MATCH | 32 / 22 @ 0x2 | 32 / 0 @ none | EXACT_MATCH |
| Client.exe / S_Net.obj | `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x4aa10 | EXACT_MATCH | 464 / 329 @ 0x15 | 464 / 325 @ 0x15 | UNPROVEN |
| Client.exe / ftclient.obj | `?ftc_ProcessPacket@@YAXPAUFTClient_t@@PAVCPacket@@@Z` | 0x23360 | EXACT_MATCH | 320 / 3 @ 0x64 | 320 / 0 @ none | EXACT_MATCH |
| Client.exe / ftserv.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | UNPROVEN | 192 / 0 @ none | 192 / 0 @ none | EXACT_MATCH |
| Client.exe / ftserv.obj | `?WriteType@CPacket@@QAEXG@Z` | 0x235e0 | EXACT_MATCH | 336 / 3 @ 0x69 | 336 / 0 @ none | EXACT_MATCH |
| Client.exe / tcpdriver.obj | `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x646e0 | EXACT_MATCH | 288 / 227 @ 0x7 | 288 / 227 @ 0x7 | UNPROVEN |
| Server.dll / NetMgr.obj | `?NumBytesToWrite@CPacket@@QAEHXZ` | 0xb204 | UNPROVEN | 18 / 0 @ none | 18 / 0 @ none | EXACT_MATCH |
| Server.dll / S_Net.obj | `?OnSoundUpdatePacket@@YAKPAVCServerMgr@@PAVCPacket@@PAUClient_t@@@Z` | 0x1e98d | EXACT_MATCH | 116 / 6 @ 0x15 | 116 / 6 @ 0x15 | UNPROVEN |
| Server.dll / S_Net.obj | `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 0x1e15d | EXACT_MATCH | 223 / 5 @ 0x35 | 223 / 0 @ none | EXACT_MATCH |
| Server.dll / ftserv.obj | `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0xb6dd | EXACT_MATCH | 162 / 3 @ 0x33 | 162 / 3 @ 0x33 | UNPROVEN |
| Server.dll / ftserv.obj | `?fts_ProcessPacket@@YAHPAUFTServ_t@@PAVCPacket@@@Z` | 0xb2f2 | EXACT_MATCH | 117 / 4 @ 0x14 | 117 / 0 @ none | EXACT_MATCH |
| Server.dll / tcpdriver.obj | `?udp_BuildSockaddrFromString@@YAHPBDPAUsockaddr_in@@@Z` | 0x29943 | EXACT_MATCH | 266 / 186 @ 0xa | 266 / 186 @ 0xa | UNPROVEN |

## Exact remaining relations

`F(i)=(i XOR (i>>16)) & 0xffff`; comparisons retain the high cost bits and sort unsigned descending. Compiler-child interventions are diagnostics only and never enter a source build.

- FTServ Server Insert: fresh final-context capture `r5-final-ftserv-Server`, seed 36043. Require `0x122 XOR F(36003:FE:_this) < F(36007:FE:anonymous)` and `0x122 XOR F(36003:FE:_this) < F(36001:FE:_index)`, with shared high bits 0x10000. Events 1994 and 2079 jointly remove the complete 3-byte residue at unchanged extent 162; alone they leave 1 and 2 bytes. Both capture code and unperturbed replay equal the final build. See `remaining-proofs.json`. No declaration filler was retained.
- S_Net Server OnSoundUpdatePacket: require `(F(36148:FE:_pPacket) & 0x8)==0x8`; equivalently the packet +0x34 load must precede the +0x38 load in the native subtraction. Fresh final capture `r5-selected-snet-Server`, event 2992 at comparator consumer 0x4058e1, requires A=0x40 XOR F(_pPacket) > B=0x4c XOR F(_pPacket), high bits 0x1010000. The coherent relation removes all six differing bytes at native extent 116. The selected source edits do not shift this parameter.
- S_Net Client NumBytesToWrite is recovered by the common-first include closure. The original requirement was `(F(33297:FE:_this) & 0x8)==0x8`, or A=0x42 XOR F(_this) > B=0x4c XOR F(_this), high bits 0x1010000. This is a recovered relation, not a remaining loss.
- S_Net Client sm_AddOrQueueClientMessage: the final integer-index caller has the same seven direct call targets in the same order as native, but each call is two bytes late. The first inlined capacity calculation must zero edi early, load packet +0x36 into eax, then +0x38 into di. The selected code instead loads +0x38 into eax, copies it to edi, then loads +0x36 into eax. Flipping the integer-index sort leaves the 325-byte residue unchanged; this is a falsified index-sort discriminator. The coherent first-inline-getter order alone removes the entire 325-byte residue at extent 464: `0x42 XOR F(37092:BE:anonymous) > 0x4c XOR F(37092:BE:anonymous)` with high bits 0x1010000, equivalently the folded clone ID must have bit 0x8 set. The other getter occurrence is an incompatible extra constraint and is rejected. The old char-index conjunction (events 4472/4492) must not be misreported as the minimal proof for the new integer-index topology. Fresh final capture `r5-selected-snet-Client`, event 4243 at comparator consumer 0x4058e1, proves the complete-residue relation. The incompatible second occurrence is event 4274; alone it leaves 93 bytes. `remaining-proofs.json` retains all independent and joint trials; `final-snet-call-topology.json` records native instruction/call offsets.
- TCP sockaddr helper is unchanged: Server requires F(36336:FE:_ip) < 0x137 XOR F(36327:FE:_pCmdData); Client requires F(36350:FE:_ip) < 0x137 XOR F(36341:FE:_pCmdData), high bits 0x10000. Both fresh final discriminators are event 7 at merge-sort consumer 0x409324 in `r5-selected-tcp-{Server,Client}`; they remove every differing byte and reproduce native extents 264/288. Current source extents remain 266 versus native 264 on Server, 288 on Client. Genuine C-runtime includes, prototype cleanup, focused networking headers and public driver-header extraction did not restore the helper.

All five remaining rows have fresh, complete native-residue discriminators. The captures and unperturbed replays equal the selected build; `selected-captures.json`, `remaining-proofs.json` and `remaining-native-relations.json` retain the exact inputs and outputs. The remaining problem is an evidence-backed source/header form satisfying these relations and all strict peer constraints, not a relaxed matching rule.

## Other non-strict changes

| Image / object | Symbol | Start distance | Selected distance |
|---|---|---|---|
| Client.exe / S_Net.obj | `?sm_AddOrQueueClientMessage@@YAKPAVCServerMgr@@PAUClient_t@@EPAVCPacket@@K@Z` | 464 / 329 @ 0x15 | 464 / 325 @ 0x15 |
| Server.dll / S_Net.obj | `?NumBytesToWrite@CPacket@@QAEHXZ` | 18 / 0 @ none | 18 / 5 @ 0x2 |

## Tested families and falsifiers

All candidates are ordinary source. Each trial retains its hypothesis, prediction, falsifier, source bytes/hash, both-image compiler output, row statuses, first differences and peer deltas under `trials/<label>/result.json`. These are exploratory object-local checks, not accepted publication. Compile errors during dependency/candidate assembly were corrected before judging the family.

| Trial | Server start→trial (+gain/-loss) | Client start→trial (+gain/-loss) |
|---|---|---|
| ftclient-ancestor-includes | not built | 7→8 (+1/-0) |
| ftclient-api | not built | 7→8 (+1/-0) |
| ftclient-avail | not built | 7→7 (+0/-0) |
| ftclient-header | not built | 7→8 (+1/-0) |
| ftclient-memory-first | not built | 7→7 (+0/-0) |
| ftclient-packet-first | not built | 7→7 (+0/-0) |
| ftserv-ancestor-includes | 25→25 (+0/-0) | 17→17 (+0/-0) |
| ftserv-api | 25→25 (+0/-0) | 17→17 (+0/-0) |
| ftserv-full-api | 25→26 (+1/-0) | 17→18 (+1/-0) |
| ftserv-full-mac | 25→26 (+1/-0) | 17→18 (+1/-0) |
| ftserv-header | 25→25 (+0/-0) | 17→17 (+0/-0) |
| ftserv-narrow-header | 25→26 (+1/-0) | 17→17 (+0/-0) |
| ftserv-packetid | 25→25 (+0/-0) | 17→17 (+0/-0) |
| ftserv-packetid-twice | 25→25 (+0/-0) | 17→17 (+0/-0) |
| netmgr-ancestor-includes | 83→83 (+0/-0) | 62→62 (+0/-0) |
| netmgr-direct-network | 83→83 (+0/-0) | 62→66 (+4/-0) |
| netmgr-mac-accessors | 83→83 (+0/-0) | 62→62 (+0/-0) |
| netmgr-narrow-complete | compile failure | compile failure |
| netmgr-narrow-header | compile failure | compile failure |
| netmgr-narrow-order | 83→83 (+0/-0) | 62→66 (+4/-0) |
| netmgr-restore-init | 83→83 (+0/-0) | 62→62 (+0/-0) |
| snet-all-writers | 31→32 (+1/-0) | 19→20 (+3/-2) |
| snet-all-writers-capacity | 31→32 (+1/-0) | 19→20 (+3/-2) |
| snet-common-first | 31→32 (+1/-0) | 19→20 (+1/-0) |
| snet-common-object | 31→31 (+1/-1) | 19→20 (+1/-0) |
| snet-debug-forms | 31→32 (+1/-0) | 19→19 (+0/-0) |
| snet-ftserv-api | 31→30 (+0/-1) | 19→19 (+0/-0) |
| snet-int-double-not | 31→32 (+1/-0) | 19→19 (+0/-0) |
| snet-int-indices | 31→32 (+1/-0) | 19→19 (+0/-0) |
| snet-int-prologue | 31→32 (+1/-0) | 19→19 (+0/-0) |
| snet-packet-first | 31→31 (+0/-0) | 19→19 (+0/-0) |
| snet-public-api | 31→32 (+2/-1) | 19→19 (+0/-0) |
| snet-sound-writers | 31→32 (+1/-0) | 19→22 (+4/-1) |
| snet-writers-casts | compile failure | compile failure |
| snet-writers-casts-complete | 31→31 (+1/-1) | 19→21 (+4/-2) |
| tcp-forward-api | compile failure | compile failure |
| tcp-forward-api-complete | 48→48 (+0/-0) | 41→41 (+0/-0) |
| tcp-narrow-header | 48→47 (+0/-1) | 41→41 (+1/-1) |
| tcp-public-header | 48→48 (+0/-0) | 41→41 (+0/-0) |
| tcp-selectservice | 48→48 (+0/-0) | 41→41 (+0/-0) |
| tcp-std-includes | 48→48 (+0/-0) | 41→41 (+0/-0) |

Family conclusions: the complete transfer APIs, focused NetMgr dependencies and debug dword indices have full-build winners. The common-first S_Net include closure is also a full-build winner; adding the genuine s_Object.h afterward loses protected FillPacketFromInfo and is rejected. Accessor-only and statement-form variants were neutral or regressive. A focused header is not a universal fix: TCPDriver loses protected template rows and FTServ loses a recovered word-writer row. The S_Net public API header restores OnSoundUpdatePacket but loses FillPacketFromInfo, so it is rejected. Complete Mac writer/cast families gain both Client sound writers but regress protected template copies and/or the recovered Server caller. No such trade was accepted.

The complete fixed-width Mac branch decoder is `scripts/header_chain_r5_mac.py`. The older Capstone stream stops at unsupported PPC instructions; exact relative-BL targets beyond that boundary expose 61 typed-writer sites in FillPacketFromInfo, FillSoundTrackPacketFromInfo and FillInPlaysoundMessage. Exact target matches, not nearest-name guesses, drive `snet-wrapper-evidence.json`. The same native evidence establishes a missing TCPDriver SelectService override returning zero, but its object-local trial is strict-neutral and it is not included in the winner.

## Shared-header proposals

- `header-proposal-impl-common.patch` completes nine actual native-anchored helper declarations and corrects the stale “not located” comment. Full all-eight evidence: `shared-impl-complete/`, compared against `checkpoint2/`. It loses eight starting strict rows, including Server FillPacketFromInfo, and is rejected for this lane. It also gains Client InterpolateRotation, UncompressRotation, sm_FlushUpdate, sm_UpdateClientInWorld, two s_client template copies and gr_SetupTransformation, plus both Server AnyPoints plane tests. The coordinator may reconcile this genuine API proposal with the owning lanes; applying it alone is unsafe.
- `header-proposal-packet-ctor.patch` restores the explicit empty LMessageImpl constructor present in the pinned AVP2 packet.h. Full all-eight evidence: `shared-packet-explicit-ctor/`, compared against `final/`. It gains no lane row and loses the strict Server FTServ capacity getter. That measurement also records a d3d.ren r_ReallyDrawSinglePassLMPoly loss; direct header causality for that renderer row is not established. The proposal is rejected and the shared header is restored. `shared-packet-ctor/` is an unchanged control after an edit failed before writing, not a measurement of the constructor proposal.

## Reproduction and provenance

Both selected patches were applied with git apply to a fresh private `git archive 3518dacd` under `candidates/hc-r5/applied-root/`. Every one of 390 ordinary source/manifest files is byte-identical to the selected worktree after application, including both new headers. All eight images were rebuilt from that applied tree, one full suite at a time. Full detailed statuses equal the selected build under only the existing unique generated-name identity; engine statuses also agree literally. Evidence: `patch-application.json`, `applied/`, `applied-equality.json`.

All source edits stay inside this worktree. Canonical comparison data and sibling/oracle material were read only. No binary code was copied, patched, transplanted or linked into the reconstruction. No verifier, manifest, provenance index, accepted TSV, constitution, runtime asset or other worktree was edited. There is no asm, volatile, pragma, declspec, padding declaration, dummy local or source-window count sweep in the selected changes.

Transfer ancestry: `assets/external/gh_avp2_recon`, commit `589e337b99e89de37529e1d7cc41999ea90f3528`, `include/{ftclient,ftserv}.h` and matching sources. The server flag pair also exists in Jupiter `Engine/runtime/shared/src/ftserv.h`. NetMgr dependency shape and CNetHandler ownership follow the same pinned `include/netmgr.h`; the preserved LT1 interface layout is already used by the manager reconstruction. Exact original header placement remains uncertain and is not claimed as recovered solely from a match.

Initial all-eight build hit an unmodified Intel drawmodel.cpp compiler crash; the unchanged renderer retry succeeded. The final successful all-eight build reproduces the selected engine statuses. `context.py --tu NetMgr.cpp` did not yield a packet; assigned scope and fresh build/oracle evidence were used without altering receipt or knowledge rules.

Immutable returned-scope handoff receipt: `recon/results/20261018T182521594336Z-hc-r5-d413ebde7180.json` (recorded through `context.py record --meta candidates/hc-r5/receipt-meta.json`). This receipt records exploratory evidence and does not publish accepted state.
