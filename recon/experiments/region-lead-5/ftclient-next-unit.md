# FTClient native source-unit ownership handoff

Read-only ownership audit for the unwritten Client.exe FTClient region. No canonical source,
headers, manifest, provenance, or accepted-state files were changed; no build or gate was run.
Static disassembly is in `client-functions.asm`.

## Unit boundary and native functions

`analysis/engine_functions.json` and the native disassembly show a contiguous FTClient source span
from Client.exe RVA 0x232c0 through (but not including) 0x23730. Its nine function bodies total
1,079 bytes; their aligned source span is 1,136 bytes, with 57 bytes between bodies for alignment:

| RVA | Bytes | Function supported by source/disassembly |
| --- | ---: | --- |
| 0x232c0 | 54 | `ftc_Init(FTCInitStruct*)` |
| 0x23300 | 51 | `ftc_Term(FTClient*)` |
| 0x23340 | 13 | `ftc_GetUserData1(FTClient*)` |
| 0x23350 | 16 | `ftc_SetUserData1(FTClient*, void*)` |
| 0x23360 | 314 | `ftc_ProcessPacket(FTClient*, CPacket*)` |
| 0x234a0 | 38 | `clienthack_NewFile(uint16, uint32, char*)` |
| 0x234d0 | 134 | `CPacket::ReadType(uint16*)` template instance |
| 0x23560 | 126 | `CPacket::ReadType(uint32*)` template instance |
| 0x235e0 | 333 | `CPacket::WriteType(uint16)` template instance |

The related AVP2 source is `assets/external/gh_avp2_recon/src/shared/ftclient.cpp` with interface
`assets/external/gh_avp2_recon/include/ftclient.h`. Its `config/units.csv` puts
`shared/ftclient` at [0x00436db0, 0x00437220), a 0x470-byte span, and starts `shared/ftserv` at
0x00437220. The exact relative span boundary agrees with the native Client.exe boundary at
0x23730; this supports the FTClient ownership while distinguishing the immediately adjacent TU.
The seed's named comments also identify `ftc_Init`, `ftc_Term`, both user-data accessors,
`ftc_ProcessPacket`, `clienthack_NewFile`, and the three packet template instances in this order.

The next native function is `fts_Init` at 0x23730/172 bytes. The separate Client.exe FTServ unit
continues with `fts_Term` 0x237e0/59, `fts_GetUserData1` 0x23820/15,
`fts_SetUserData1` 0x23830/16, `fts_GetNumNeededFiles` 0x23840/15,
`fts_GetNumTotalFiles` 0x23850/15, and `fts_AddFile` 0x23860/463. This FTServ code is linked in
Client.exe as well as having a separate Server.dll region; atlas packets identify its existing
owner as `recon/engine/DE/Shared/ftserv.cpp`. FTClient is the missing client-side unit; FTServ remains a separate existing shared TU. No ownership alias is needed.

## Layout and callback ancestry

The seed's `FTClient` record is 0x28 bytes and native `ftc_Init` confirms it: allocate 0x28, zero
ten dwords, copy seven dwords of the 0x1c-byte init payload to object offset +8, then save the
global client pointer. Native fields are:

- +0x00 current file pointer;
- +0x04 current file ID (`uint16`, with alignment before +0x08);
- +0x08 `FTCInitStruct` (0x1c bytes);
- +0x24 user-data pointer.

`FTCInitStruct` has callbacks at +0x00, +0x04, +0x08, +0x0c, +0x10, `CNetMgr*` at +0x14, and
`CBaseConn*` at +0x18. The seed declares new-file as
`int(FTClient*, const char*, uint32, uint32)`, its +0x04 callback as `int(FTClient*)`, and the
other three slots as void callbacks. The native terminator uses the +0x10 callback slot when a
current transfer exists, passing `(FTClient*, currentFile, currentFileID)`; the seed defines that
use through `FTCFileFn = void(FTClient*, void*, uint32)` even though the init header's field is
declared as no-argument `FTCVoidFn`. Preserve this distinction when reconciling callback types.

Native `ftc_Term` null-checks, invokes that optional current-file callback, frees the object, and
clears the global. `ftc_ProcessPacket` null-checks, accepts packet ID low bits 0x32, reads up to
5,000 `(uint16 ID, uint32 size, string)` entries, calls the new-file callback, sets the high ID bit
when it returns 0, and sends accumulated status packets. These operations use the three packet
template bodies above.

The current FileMgr source provides independent caller anchors: `cf_Term` calls `ftc_Term`,
`cf_OnConnect` calls `ftc_Init` and `ftc_SetUserData1`, `cf_ProcessPacket` calls
`ftc_ProcessPacket`, and `cf_OnNewFile` calls `ftc_GetUserData1`. Its callback currently spells
filename as `char*`; the AVP2 seed spells it `const char*`, so C++ pointer-type reconciliation is a
parent integration detail even though the x86 call ABI is the same.

## Current source presence

`python scripts/agent/context.py --tu ftclient.cpp` reports zero manifest entries. A read-only
inventory of `recon` found no canonical `ftclient` source/header or `PeerServer` file; the only
canonical FTClient references are the FileMgr call sites above. The existing canonical FTServ TU is
distinct and does not provide the missing FTClient bodies. The atlas currently exposes only two
named FTClient region members (`ftc_Term`, 51 bytes, and `ftc_GetUserData1`, 13 bytes), which
accounts for its 64-byte `Client_exe_ftclient` candidate packet; the broader unit boundary and
additional body list here come from the native function inventory plus the source/config ancestry.

## New-source accounting

Only the six FTClient semantic bodies (486 native bytes) are genuinely missing source. The three adjacent packet template instances total 593 bytes and already have canonical packet-header algorithms. Recover them through normal TU compilation, but give no new-source credit to those copies. The combined nine native extents total 1,079 bytes.
