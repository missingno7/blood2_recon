# Header-chain packet/message recovery round 2

STATUS: partial. Base: `d8fc989f` (`hc-pk2`); canonical comparison: `0b16fcff`. Three of the 17 owned canonical strict losses were recovered, and one additional strict COMDAT copy was gained. Fourteen canonical losses remain. Every strict gain already present in the merged baseline was retained.

These are normal verifier observations from an exploratory all-eight scratch build. Accepted state, manifests, provenance, verification scripts and shipping binaries were not changed. No commit, push, promotion, linker placement change or compiler perturbation entered the returned sources.

## Retained source changes

* `recon/engine/DE/NewNet/tcpdriver.cpp`: move the independent address parser before the private driver declaration block, moving its existing `DebugOut` declaration with it. Its statements and local declarations are unchanged. Shogo Linux orders `tcp_BuildSockaddrFromString` before the driver method family; Shogo `/Od` body `0x62e10` corroborates its statement forms. Exact original placement relative to class/header declarations remains uncertain and is labelled in the source. Both images become `EXACT_MATCH`.
* `recon/engine/DE/MiniServ/S_Net.cpp`: remove the unused reconstructed `PackedColor` declaration. The actual builder uses `DBYTE color[2]` and explicit channel packing. The deleted type had no use in this TU; it supplied surplus declarations rather than runtime behavior. This recovers Server `OnSoundUpdatePacket` and gains a strict Client `WriteType(D_WORD)` copy.

Winner files: [winners.json](../candidates/hc-pk2/winners.json). Patch: [rec.patch](../candidates/hc-pk2/rec.patch). No shared header change was retained; no `header.patch` is needed. The separate private-header experiment below was measured on all eight images and rejected.

## Verification and gate result

`search.py --tu tcpdriver.obj ...` was attempted once after the dual-image fast check. It refused the **pre-existing merged baseline**, before candidate evaluation, because accepted canonical claims do not reproduce. The refusal includes owned losses and unowned `MoveObject`, `clientde_impl`, `collision`, `de_mainworld`, `de_objects`, `effects`, `impl_common` and `model_construct` rows. No acceptance check was weakened or replaced. See [tcp.search.log](../candidates/hc-pk2/tcp.search.log).

The standard build/verifier implementation was then run in an isolated scratch tree for all eight images, using the frozen measured merged baseline for the exploratory comparison. [recovery.comparison.json](../candidates/hc-pk2/recovery.comparison.json) records the baseline SHA-256, candidate source hashes, every changed row and all protection checks; [recovery.status.json](../candidates/hc-pk2/recovery.status.json) is the complete normal verifier output. `measure.py` publishes no claims and does not make the failed acceptance gate pass.

| image | strict rows before → after | gains / losses | strict bytes gained | protected rows / verified vtables / conflicts |
|---|---:|---:|---:|---|
| Server.dll | 1645 → 1647 | +2/−0 | 380 | unchanged |
| Client.exe | 2242 → 2244 | +2/−0 | 624 | unchanged |
| d3d.ren | 352 → 352 | +0/−0 | 0 | unchanged |
| soft.ren | 154 → 154 | +0/−0 | 0 | unchanged |
| d3d.ren@sdk24.2a | 247 → 247 | +0/−0 | 0 | unchanged |
| soft.ren@sdk24.2a | 139 → 139 | +0/−0 | 0 | unchanged |
| softsnd.dll | 182 → 182 | +0/−0 | 0 | unchanged |
| ima.dll | 90 → 90 | +0/−0 | 0 | unchanged |

All added rows are `EXACT_MATCH`; total strict extent gained is 1,004 bytes across image/object copies. RVA and size facts of every previously strict row, `NOT_LINKED`/`IGNORED` rows, previously verified vtable slots and conflict sets are preserved. Six non-engine images have identical result rows. No shipping-image link or gameplay claim is made by these object builds.

## Owned TU counts

| image | object | canonical strict | merged strict | final strict |
|---|---|---:|---:|---:|
| Client.exe | C_Util.obj | 33 | 34 | 34 |
| Client.exe | Packet.obj | 20 | 19 | 19 |
| Client.exe | S_Net.obj | 21 | 20 | 21 |
| Client.exe | clmessagehelper.obj | 7 | 6 | 6 |
| Client.exe | ftserv.obj | 17 | 18 | 18 |
| Client.exe | game_serialize.obj | 12 | 12 | 12 |
| Client.exe | lmessage.obj | 32 | 29 | 29 |
| Client.exe | s_client.obj | 38 | 38 | 38 |
| Client.exe | tcpdriver.obj | 42 | 41 | 42 |
| Server.dll | Packet.obj | 24 | 24 | 24 |
| Server.dll | S_Net.obj | 33 | 32 | 33 |
| Server.dll | ftserv.obj | 27 | 26 | 26 |
| Server.dll | game_serialize.obj | 16 | 15 | 15 |
| Server.dll | lmessage.obj | 44 | 44 | 44 |
| Server.dll | s_client.obj | 57 | 57 | 57 |
| Server.dll | tcpdriver.obj | 49 | 48 | 49 |

## Every initial canonical loss

First difference is the unmasked diagnostic byte offset/count in the initial merged object. The normal verifier status, RVA and extent are separate facts. Full decorated symbol identities and all owned emitted rows are in [rows.csv](../candidates/hc-pk2/rows.csv).

| image / object | row | canonical RVA / extent | merged status / extent | final status / extent | first diff / bytes |
|---|---|---|---|---|---|
| Client.exe / C_Util.obj | `CMoArray<DBYTE>::Insert` | 0x102c0 / 192 | MISSING / absent | MISSING / absent | - |
| Client.exe / Packet.obj | `WriteRaw` | 0x42ab0 / 352 | UNPROVEN / 352 | UNPROVEN / 352 | 0x93 / 3 |
| Client.exe / S_Net.obj | `sm_AddOrQueueClientMessage` | 0x4aa10 / 464 | UNPROVEN / 464 | UNPROVEN / 448 | 0x15 / 325 |
| Client.exe / clmessagehelper.obj | `WriteHStringArgList` | 0x11f70 / 592 | UNPROVEN / 592 | UNPROVEN / 592 | 0x175 / 1 |
| Client.exe / lmessage.obj | `WriteByte` | 0x34380 / 336 | UNPROVEN / 336 | UNPROVEN / 336 | 0x6a / 1 |
| Client.exe / lmessage.obj | `WriteHString` | 0x35140 / 576 | UNPROVEN / 576 | UNPROVEN / 576 | 0x157 / 1 |
| Client.exe / lmessage.obj | `CPacket::WriteType(DBYTE)` | 0x1820 / 336 | UNPROVEN / 336 | UNPROVEN / 336 | 0x65 / 4 |
| Client.exe / s_client.obj | `CMoArray<DBYTE>::Insert` | 0x102c0 / 192 | UNPROVEN / 192 | UNPROVEN / 192 | 0x40 / 3 |
| Client.exe / s_client.obj | `NumBytesToWrite` | 0x46210 / 32 | UNPROVEN / 32 | UNPROVEN / 32 | 0x2 / 22 |
| Client.exe / s_client.obj | `WriteEndUpdateInfo` | 0x47d60 / 512 | UNPROVEN / 512 | UNPROVEN / 512 | 0x124 / 3 |
| Client.exe / s_client.obj | `CPacket::WriteType(DBYTE)` | 0x1820 / 336 | UNPROVEN / 336 | UNPROVEN / 336 | 0x69 / 1 |
| Client.exe / s_client.obj | `sm_ProcessNagledPackets` | 0x47f60 / 512 | UNPROVEN / 512 | UNPROVEN / 512 | 0xf9 / 3 |
| Client.exe / tcpdriver.obj | `udp_BuildSockaddrFromString` | 0x646e0 / 288 | UNPROVEN / 288 | EXACT_MATCH / 288 | - |
| Server.dll / S_Net.obj | `OnSoundUpdatePacket` | 0x1e98d / 116 | UNPROVEN / 116 | EXACT_MATCH / 116 | 0x15 / 6 |
| Server.dll / ftserv.obj | `CMoArray<DBYTE>::Insert` | 0xb6dd / 162 | UNPROVEN / 162 | UNPROVEN / 162 | 0x33 / 3 |
| Server.dll / game_serialize.obj | `sm_RestoreNextObject` | 0xdedc / 387 | UNPROVEN / 387 | UNPROVEN / 387 | 0x117 / 3 |
| Server.dll / tcpdriver.obj | `udp_BuildSockaddrFromString` | 0x29943 / 264 | UNPROVEN / 266 | EXACT_MATCH / 264 | - |

## Gains preserved or added

| image / object | row | merged → final | final RVA / extent |
|---|---|---|---|
| Client.exe / C_Util.obj | `SendUpdateUnGuaranteed` | EXACT_MATCH → EXACT_MATCH | 0x1600 / 544 |
| Client.exe / C_Util.obj | `CPacket::WriteType(DBYTE)` | EXACT_MATCH → EXACT_MATCH | 0x1820 / 336 |
| Client.exe / S_Net.obj | `CPacket::WriteType(D_WORD)` | UNPROVEN → EXACT_MATCH | 0x235e0 / 336 |
| Client.exe / ftserv.obj | `CMoArray<DBYTE>::Insert` | EXACT_MATCH → EXACT_MATCH | 0x102c0 / 192 |
| Client.exe / s_client.obj | `WriteObjectRemoves` | EXACT_MATCH → EXACT_MATCH | 0x48160 / 672 |
| Client.exe / s_client.obj | `WriteUnguaranteedInfo` | EXACT_MATCH → EXACT_MATCH | 0x47b10 / 592 |
| Client.exe / s_client.obj | `sm_SendCompressionTables` | EXACT_MATCH → EXACT_MATCH | 0x46800 / 720 |
| Client.exe / s_client.obj | `sm_TellClientAboutFogLights` | EXACT_MATCH → EXACT_MATCH | 0x45bd0 / 544 |
| Client.exe / s_client.obj | `sm_TellClientToPreloadStuff` | EXACT_MATCH → EXACT_MATCH | 0x45df0 / 1056 |

## Non-strict movement from retained changes

These movements are not strict gains. In particular, Server OnClientUpdatePacket has more differing bytes after the cleanup, while its emitted extent changes from 308 to 309. This does not lose an accepted or merged strict row. The raw diagnostics are in [non-strict-drift.json](../candidates/hc-pk2/non-strict-drift.json).

| image / row | emitted extent before → after | first diff before → after | unmasked differing bytes before → after |
|---|---:|---:|---:|
| Server.dll / `OnClientUpdatePacket` | 308 → 309 | 0x15 → 0xaa | 78 → 88 |
| Client.exe / `FillPacketFromInfo` | 3888 → 3888 | 0x2 → 0x2 | 3034 → 3033 |
| Client.exe / `sm_AddOrQueueClientMessage` | 464 → 448 | 0x15 → 0x15 | 325 → 235 |

## Deciding relations and causal controls

All listed IDs are capture-local. `predict --choice` was run for each selected relation in front-end, back-end and both domains, for K=0..512. These fixed-topology predictions are conditional on the captured inline/LR structure. Complete exact finite sets and recipes are in [remaining-relations.json](../candidates/hc-pk2/remaining-relations.json); the individual CLI predictions and `keys`/`colour` logs are beside it. No count/filler probe was used. Forced objects are compiler-child diagnostics only.

| image / object | row | causal event(s): native diagnostic distance before → after one force |
|---|---|---|
| Client.exe / lmessage.obj | `WriteByte` | 2440: 1→0 |
| Client.exe / lmessage.obj | `WriteHString` | 6033: 1→0 |
| Client.exe / lmessage.obj | `CPacket::WriteType(DBYTE)` | 6613: 4→3 |
| Client.exe / clmessagehelper.obj | `WriteHStringArgList` | 1149: 1→0 |
| Client.exe / Packet.obj | `WriteRaw` | 1281: 3→2, 1296: 3→2, 1324: 3→2 |
| Client.exe / s_client.obj | `WriteEndUpdateInfo` | 7677: 3→2, 7692: 3→2, 7720: 3→2 |
| Client.exe / s_client.obj | `sm_ProcessNagledPackets` | 8377: 3→2, 8392: 3→2, 8420: 3→2 |
| Client.exe / s_client.obj | `CPacket::WriteType(DBYTE)` | 12464: 1→0 |
| Client.exe / s_client.obj | `NumBytesToWrite` | 1951: 22→0 |
| Client.exe / s_client.obj | `CMoArray<DBYTE>::Insert` | 13822: 3→2, 13837: 3→2, 13865: 3→2 |
| Server.dll / ftserv.obj | `CMoArray<DBYTE>::Insert` | 2131: 3→2, 2146: 3→2, 2174: 3→2 |
| Server.dll / game_serialize.obj | `sm_RestoreNextObject` | 3392: 3→0 |
| Server.dll / S_Net.obj | `OnSoundUpdatePacket` | 2992: 6→0 |
| Client.exe / S_Net.obj | `sm_AddOrQueueClientMessage` | 4500: 325→0, 4533: 325→93 |

The active comparisons, their callers, and every negative control are in [forced-relations.json](../candidates/hc-pk2/forced-relations.json). A single comparison may fix only one of several SIB bytes; this does not assert the conjunction has been repaired in source.

The retained TCP parser has Client `(pCmdData,ip)=(35949,35959)` versus initial `(36341,36350)`, and Server `(35935,35945)` versus initial `(36327,36336)`. The native three-term sort is `pCmdData XOR 0x137 > pTest > ip`; the initial objects sort `pTest > ip > pCmdData XOR 0x137`. The single event-64 reversal is insufficient (Client 227→233; Server 186→187). A joint key-order diagnostic over both pCmdData comparisons changes only the parser and gives zero remaining native bytes in both images: [tcp-C-joint-force.json](../candidates/hc-pk2/tcp-C-joint-force.json), [tcp-S-joint-force.json](../candidates/hc-pk2/tcp-S-joint-force.json). The real source candidate is independently strict under the normal verifier; none of these forced objects enters it.

* `lmessage` byte/HSTRING writers, `clmessagehelper` formatted HSTRING writer, and the byte-writer COMDAT in `s_client` need a **relative** `_i`/`_tPtr` clone-order change (VC5-RA-08). Uniform final-ID shifts 0..512 do not repair the captured equal-constant relation. For `WriteByte`, `_tPtr=33197`, `_i=33208`; the last clone reads old IDs 33157 (bucket 389) and 33168 (bucket 400). The observed chain is `32535→33077→33092→33122→33157→33197` for `_tPtr`, versus `32512→33103→33133→33168→33208` for `_i`. [lmsg-renumber.txt](../candidates/hc-pk2/lmsg-renumber.txt) records the unperturbed trace and hash/body checks. Reordering allocator declarations alone is not the required source property.
* `Packet::WriteRaw`, `WriteEndUpdateInfo` and the final byte append in `sm_ProcessNagledPackets` retain CMoArray SIB relations with key constant 0x122 versus 0. Their exact FE/BE admissible sets are capture-specific; source must satisfy all active comparisons while keeping their strict peers. The Shogo debug `WriteRaw` at 0x41f45 explicitly copies `len` to a word local at −4, clamps that local, appends a zero byte and uses it for the memcpy and cursor increments. The existing `nBytes` local is therefore evidenced; removing it is not a justified repair.
* `s_client::NumBytesToWrite`: FE `this=33297`, constants 0x42/0x4c; native needs the captured `a-first` order. First positive FE costs are 7..14 (then the measured repeating windows). The Client CMoArray Insert copy has FE `this=36856`, anonymous 36860 and index 36854; the native SIB conjunction starts at FE costs 8.. (see the full finite sets). BE-only cost cannot repair these FE operands.
* Server `ftserv::Insert`: FE `this=36003`, anonymous 36007 and index 36001, constant 0x122 versus 0. Both native comparisons require `b-first`; first positive FE costs are 93..104. BE-only changes are inert.
* Server `sm_RestoreNextObject`: FE `pPacket=35932`, constants 0x40/0x4c. Native requires `b-first`, equivalently `(fold16(pPacket) & 8)==0` for this recipe; first positive FE costs are 4..11. CRC-first and packet-first used-local controls did not repair it.
* Server `OnSoundUpdatePacket` was the opposite 0x40/0x4c relation at FE `pPacket=36148`; removing the seven surplus `PackedColor` symbols satisfies its native order without changing its body.
* Client `sm_AddOrQueueClientMessage` remains a wrapper-budget/operand-context issue. Whole-TU typed writes improve native caller shape and close two other packet builders, but lose strict Insert, NumBytesToWrite and byte-writer copies and a Server peer. Those candidates are rejected. The captured NumBytesToWrite relations and the packetFlags shift/index relation must be satisfied together; uniform ID shifts alone are not an inline-budget predictor. **Final retained source:** capture `pk2-snet-final-C`, back-end IDs 37085 and 37099. Retain event 4500 as `a-first`, and make event 4533 `b-first`. Forcing only 4533 to +1 removes the complete 235-byte residue; forcing only 4500 to +1 leaves 93 bytes. The fixed-topology BE-only conjunction is K=11,12; 27,28; ...; 507,508 in the measured 0..512 window. FE-only shifts cannot change these BE operands. Exact set: [snet-final-conjunction.json](../candidates/hc-pk2/snet-final-conjunction.json). A genuine earlier inline history must realize this relation and retain every strict copy; it is not permission for filler.
* Client `C_Util::Insert` is **not emitted**. There is no current Insert comparison for `keys` or `predict` to constrain. A genuine caller/inline context must emit its 192-byte copy while retaining the merged 544-byte `SendUpdateUnGuaranteed` and 336-byte byte-writer gains. Mac evidence includes `GetSoundMgr→GetSoundUpdatePacket→NumBytesWritten`; the reconstructed member accessors are not currently available as that member chain. The genuine-name private-header trial below preserved both C_Util gains but still did not emit Insert, so that observed accessor site alone is not the repair. No filler declaration was used to force its emission.

## Tested families and falsifiers

| family | observed result | disposition |
|---|---|---|
| Packet generic Insert instead of private specialization; Mac Append instead of Push; literal 0 without cast | Server remains strict; Client WriteRaw changes 3→4 bytes, no strict gain | rejected |
| Packet string.h before packet.h / string.h first | unchanged strict sets; WriteRaw remains 3 bytes | falsified as a repair |
| lmessage GetFlags/ResetRead family | no gained rows; loses Client WriteDWord | rejected |
| lmessage GetReadPos/IncReadPos HSTRING family | no gained rows; loses Client ReadHStringFL | rejected |
| lmessage GetData call in WriteMessage | no gained or lost rows; target remains 1 byte | no repair |
| combined lmessage accessor families | loses ReadHStringFL and WriteDWord; no gains | rejected |
| S_Net all 61 typed write wrappers, with and without redundant casts | gains two packet builders and DDWORD writer; loses three Client strict copies and Server sm_AddOrQueueClientMessage | rejected |
| S_Net original include sequence, with and without whole-TU wrappers | no monotonic repair; see per-candidate .try.json | rejected |
| S_Net unused PackedColor removal | +Server OnSoundUpdatePacket, +Client WriteType(D_WORD), no loss | retained, all eight measured |
| S_Net wrappers plus PackedColor removal | Client sm_AddOrQueueClientMessage also becomes strict, but three Client copies and Server peer are lost | rejected trade-off |
| S_Net object-builder wrapper family on the cleaned source | loses two Server strict rows and four Client copies; gains DDWORD writer only | rejected |
| S_Net sound-builder wrapper family, then individual soundtrack / playsound discriminators | builders gain strict rows, but word/byte writer copies or Server OnSoundUpdatePacket are lost | rejected |
| S_Net Mac GetPacketID in ProcessIncomingPackets | no strict gain/loss; sm_AddOrQueueClientMessage remains 235 bytes | no repair |
| S_Net Mac ToModel/ToWorldModel calls, with active ordinary helper bodies matching the game TU | no gains; loses Server OnSoundUpdatePacket and Client word writer | rejected |
| s_client NumBytesWritten in final Nagled WriteRaw length (Mac call list) | no strict gain/loss; target remains 3 bytes | no repair |
| ftserv helper bodies after Update, per Linux order, with necessary inline prototypes | no gains; loses Server fts_ProcessPacket | rejected |
| game restore CRC-first / packet-first used-local declaration orders | Client preserved; Server still differs by 3 bytes | no repair |
| TCP parser /Od local ordering | unchanged 186-byte Server and 227-byte Client residues | falsified as a repair |
| TCP independent parser before private driver declarations | both parser copies strict; all strict peers retained | retained, all eight measured |

Every experiment used ordinary active source. Negative candidates stay under `candidates/hc-pk2/`; only the two files in `winners.json` were retained under recon/. All fast checks were dual-image checks with `--peers`; the all-eight comparison includes vtables, protected statuses and conflict sets.

## Shared-header experiment, reported separately

Rejected coupled experiment: private copies of `clientmgr_lt1.h` and `soundmgr.h` add `CClientMgr::GetSoundMgr()` and `CSoundMgr::GetSoundUpdatePacket()`, and C_Util uses the observed chain at its sound-update length condition. The names and call order are from Mac `SendUpdateUnGuaranteed` (calls at 0x8aeac/0x8aeb0) and the eight-byte getters at 0x8b184/0x8b144. Returning pointers to the embedded members and the original header placement remain source hypotheses, labelled in the private candidates. Both header changes were measured together as the required coupled member chain; no individual-header attribution is claimed.

The table compares this trial against the retained four-gain source state, not against canonical accepted claims. [header-trial.delta.json](../candidates/hc-pk2/header-trial.delta.json) contains every changed strict identity, and [header-trial.status.json](../candidates/hc-pk2/header-trial.status.json) contains the normal all-eight verifier results. Header hashes and overrides are in [header-trial.comparison.json](../candidates/hc-pk2/header-trial.comparison.json).

| image | strict gains / losses vs retained source |
|---|---:|
| Server.dll | +0/−0 |
| Client.exe | +0/−1 |
| d3d.ren | +0/−0 |
| soft.ren | +0/−0 |
| d3d.ren@sdk24.2a | +0/−0 |
| soft.ren@sdk24.2a | +0/−0 |
| softsnd.dll | +0/−0 |
| ima.dll | +0/−0 |

Client `shellnet.obj!?OnUpdatePacket@@YAKPAVCClientShell@@PAVCPacket@@@Z` at 0x59620 loses `EXACT_MATCH` and becomes `UNPROVEN`: unchanged 1,056-byte extent, 8 of 844 unmasked bytes differ. C_Util still has no emitted byte Insert copy, while SendUpdateUnGuaranteed remains strict at 544 bytes and its byte writer remains strict at 336 bytes. There is no candidate gain to justify the peer loss. The private-header/caller bundle is rejected, and canonical headers remain byte-for-byte unchanged.

## Evidence availability and re-entry

`docs/header_chain_merge.md` was absent in this worktree and in commit `1100165b`; the missing ledger was requested during the run. The available `docs/header_chain_comb.md` per-TU sections and supplement were used as prior guidance, then all rows were remeasured. `context.py next` could not finish its ranking because `analysis/leverage.json` is absent; targeted Packet context, claim and resume succeeded. The sibling evidence adapter only reads the existing oracle paths through `suites.input_path`; no asset or other worktree was modified.

Next work should recover genuine missing header/member or caller inline structure for the CMoArray clone groups and the C_Util accessor chain, then recapture the last renumber group. Do not repeat final-ID count shifts as a source search, or treat child-forced objects as proof. The accepted-state gate still requires the coordinator to reconcile the merged header-chain baseline and the unowned losses before publication.
