# Region-lead-7 residual Client/Server ownership audit

Read-only inventory handoff; no canonical source, headers, manifests, provenance, status, or build outputs changed. This groups `recon/experiments/region-lead-6/ownership-audit.json` rows with `status=unresolved_identity`, excluding the 11 effects callbacks drafted in this lane.

## Corrected residual

The frozen audit has 252 unresolved rows / 17,032 bytes: Client 143 / 12,119; Server 109 / 4,913. Removing effects (11 rows / 1,234 bytes, all Client) gives **241 rows / 15,798 bytes**: Client **132 / 10,885**; Server **109 / 4,913**. The residual is still an identity inventory, not a missing-source total. Of these rows, Client has 20 named / 3,703 bytes and 112 unnamed / 7,182; Server has 9 named / 1,098 and 100 unnamed / 3,815.

## Highest-value clusters

| Image / cluster | Bytes / rows | Current source/ownership reading |
|---|---:|---|
| Client `0x68000` + `0x66000` | 2,189 / 8 | Atlas points both to `C:\proj\DE\Common\World\visit_pvs.cpp`; ordinary [visit_pvs.cpp](../../engine/DE/Common/World/visit_pvs.cpp) already contains the PVS traversal and helpers. The region-6 audit itself flags 1,477 bytes as mostly source-present. Treat the remaining row/address mapping as weak; do not claim a 2,189-byte no-source gap. |
| Client packet helpers (`0x11000`, `0x23000`, `0x49000`, `packet`) | 2,267 / 6 named rows, plus 18 anonymous bytes in `0x11000` | Five `CPacket::WriteType` and one `ReadType` expansions have bodies in [packet.h](../../libs/packet/packet.h:178) (`WriteType`) and line 199 (`ReadType`). Repeated native copies are template expansions. The extra 18 bytes remain unidentified. |
| Client `servermgr` | 1,252 / 5 | **Current-source correction:** 420-byte `sm_SetPortalFlags` and 319-byte `sm_SendToVisibleClients` bodies are now present in [ServerMgr.cpp](../../engine/DE/MiniServ/ServerMgr.cpp:2214) (second body near line 2267), so 739 bytes are stale audit rows for source presence. `CServerMgr::Listen` (71) and `GetLocalDriver` (121) are declarations/callsites only in current canonical source: 192 bytes remain a named source gap. The 321-byte row at 0x55ba0 has no name or safe identity. Shogo/AVP2 name evidence supports the two member names; the two free-function bodies also have Shogo/Linux or Mac name evidence. |
| Client `0x0d000` | 1,099 / 8 | Anonymous and mixed ancestry: atlas rows range across B2.0, SDK 24.2a, and B1.0, with some cross-snapshot ambiguity. No TU/name assignment is supported. Keep unresolved. |
| Client `0x1d000` | 555 / 1 | Largest isolated anonymous body (0x1d970); atlas route is binary-guided and ancestry includes SDK 24.2a. No name, source TU, or caller/string owner is established. High-value next ownership discriminator, not a justified source draft. |
| Client `0x23000` | 417 / 7 | After effects exclusion, 333 bytes are another `CPacket::WriteType` inline expansion. Two 6-byte named getters (`GetEngineVars`, `GetNumEngineVars`) have declarations/usages but no definitions found in canonical source (12 bytes). Remaining 72 bytes are short anonymous bodies. |
| Client `console` | 337 / 2 | Atlas places neighboring functions in `Console.cpp`; canonical [console.cpp](../../engine/DE/Client/console.cpp) has the corresponding console lifecycle/drawing code. The 337-byte anonymous row is likely an unmapped existing body (possibly `con_Init`), but its exact identity is unproven. |
| Client `0x7e000` | 310 / 28 | Mostly 10–14 byte bodies with no names/owner. Do not treat as a 310-byte coherent source gap. |
| Server `0x2e000` | 878 / 7 | Top row is 821 bytes; atlas ancestry is ambiguous across B1.0, SDK, Shogo demo, and B2.0. No source TU or name is defensible yet. |
| Server `0x2b000` | 706 / 7 | Three anonymous bodies total 560 bytes dominate. The named 53-byte `MDeleteAndRemoveElements<TCPConn*>` row has generic source in [MultiLinkList.h](../../libs/misc/common/MultiLinkList.h:351); its specific instantiation identity is still tentative. |
| Server `transformmaker` + `fullintersectline` | 667 / 2 | `MatMul` (532) and `MatVMul_InPlace_H` (135) have inline ordinary bodies in [matrix_ops.h](../../libs/appheaders/matrix_ops.h:73) and [matrix_ops.h](../../libs/appheaders/matrix_ops.h:134). These are source-present inline bodies with unresolved native ownership/binding. |
| Server `0x41000` | 350 / 32 | 32 short unnamed extents; likely a low-priority helper/thunk cluster, but owner remains unknown. |
| Server `0x0a000`, `0x21000`, `0x33000` | 693 / 15 | Anonymous clusters (236, 229, 228 bytes); insufficient identity/source evidence. |
| Server `0x20000` | 191 / 2 | The 162-byte `MotionInfo::MotionInfo()` identity has a same-type inline body in [ClientShell.cpp](../../engine/units/engine_avp2/ClientShell.cpp:568). Server-image TU/instantiation ownership is unresolved; count as source-present behavior in tree, not proven source absence. Remaining 29 bytes unnamed. |

All other groups below 200 bytes aggregate to Client **2,304 bytes across 31 clusters** and Server **1,754 bytes across 26 clusters**. These include the separately scoped NetMgr/TCP rows; they are retained in the residual total but were not re-audited here.

## Grounded canonical body absences

A conservative named/owner-grounded floor among the 15,798 residual bytes is **788 bytes**: `CServerMgr::Listen` + `GetLocalDriver` 192; `CServerEvent::DecrementRefCount` 105 Client + 94 Server = 199; `pc_UncompressPacket` 146 Client; `ClientDE::DebugOut` 57; `time_GetTime` 43 Client + 35 Server = 78; `GetEngineVars` + `GetNumEngineVars` 12; and console callback `con_Scale` 104. Checks were against canonical `recon/` source: `servermgr_lt1.h` declares the two `CServerMgr` methods but recursive source search found no definitions; `ServerEvent::DecrementRefCount` is explicitly marked unreconstructed in that header and only callsites were found; `PacketCompress.cpp` explicitly notes the Client copy of `pc_UncompressPacket` is not reconstructed; `ClientDE::DebugOut`, the time helper, and the two getters have declarations/calls but no canonical definitions; `consolecommands.cpp` registers/extern-declares `con_Scale` but no body exists in the tree.

There is a likely additional **123-byte** Client `huffman` gap at 0x27920: atlas assigns the row to `Huffman.cpp` at medium TU confidence, while current [Huffman.cpp](../../engine/DE/Shared/Huffman.cpp) has no decode body and its header comment says `Huffman::Decode` is omitted/unknown. The native name is absent in the audit, so keep this outside the 788-byte floor; if the row is confirmed as `Huffman::Decode`, the subtotal becomes **911 bytes**.

## Scope/confidence notes

- A source body in the tree is not a strict native match or a proof of the owning TU. None of these rows were promoted or reclassified in the audit JSON.
- The 739 ServerMgr bytes described above are a current-canonical-source observation; the region-6 audit snapshot still counts them as unresolved. Current-source presence does not settle exact identity, ABI, or strict matching.
- The 788/911-byte totals are grounded canonical-absence estimates, not a lower bound on all remaining gaps: unnamed 555/1,099-byte Client clusters and the 878/706-byte Server clusters may contain more genuine missing bodies, but names/owners remain too weak to count safely.
- No compile, oracle gate, or status update was run for this inventory task.
