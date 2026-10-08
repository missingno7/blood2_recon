# Client-source frontier audit

Scope: read-only frontier comparison after the model and DPlay work. `python scripts/agent/context.py next --module Client.exe --capability synthesis` ranked Client clusters `Client_exe_client` (1260 B), `Client_exe_de_objects` (1206 B), `Client_exe_setupobject` (650 B), and `Client_exe_cloaderthread` (511 B), among others. This note compares the named apparent opportunities against current canonical bodies; it does not establish acceptance or strict proof.

## Recommended next unit: client startup pair

The largest unimplemented coherent Client source candidate is the startup pair attributed by atlas to the kernel Windows client unit:

| Function | Client RVA | Native size |
|---|---:|---:|
| `RunClientApp(void*, CmdLineArgs*)` | `0x3200` | 900 (`0x384`) |
| `StartClient(ClientGlob*, CmdLineArgs*)` | `0x3590` | 360 (`0x168`) |
| Total | | 1260 (`0x4ec`) |

Neither body is present in canonical `recon/engine/units/engine_jupiter/client.cpp`; that file currently defines only `cl_FindArg` and `cl_FindCommandLineArg`, accepted at Client `0x3130`/176 B and `0x31e0`/32 B, respectively. The startup pair follows those exact emitted helpers in the same address range. The existing TU's context identifies object `client.obj`, pinned ancestry commit `589e337b99e89de37529e1d7cc41999ea90f3528`, and base path `src/kernel/sys/win/client.cpp`; both atlas entries cite binary ancestor `b2.0` (identical) and source descendant `runtime/kernel/src/sys/win/client.cpp` (medium confidence). This is the strongest coherent owner/ancestry trail found for a new Client body unit.

Ownership caveat: the derived `regions/Client_exe_client__df8c2f9491` context packet itself has `owning_tus: []` and warns to confirm source/TU ownership. The canonical partial `client.cpp` provenance and adjacent accepted helpers support attribution, but this pair still needs the follow-up lead to confirm that these two target functions are emitted by the existing `client.obj` before coding. No placement/new source TU assumption is claimed.

## Apparent alternatives excluded

- `CClientMgr` remainder: current `ClientMgr.cpp` owns its source and contains the body of `cm_Init` (Client `0x0f300`, 800 B). Context still classifies it as unproven (797 bytes unresolved in the TU summary); prior function history isolates a 45-byte scheduling residue. It is not an unwritten body. The other listed ClientMgr functions are accepted strict bodies.
- World/polygrid around Client `0x1c000`: canonical `engine_avp2/de_objects.cpp` already contains `obj_RemovePolyGridFromLeaves` (`0x1cc70`, 96 B), `obj_AddNodeObjToBsp` (`0x1ccd0`, 128 B), and `obj_FindMinimumNode` (`0x1cd50`, expected 128 B). These are unproven/client-mismatching bodies and prior coherent source experiments, not missing bodies. `clientde_impl/polygrid.cpp` has an owned TU and no unresolved bytes.
- `MoveObject.cpp`: the existing shared TU contains the named movement and collision bodies. Its Client unresolved extents (`MoveObject` 2400 B, `RotateWorldModel` 2304 B, `MaybeCollideWorldModel` 1696 B, `DoSolidWMCollision` 2144 B, plus smaller helpers) are present source bodies with nonmatching/unemitted peer statuses, not absent definitions.
- Region `0x5c000`: `shellnet.cpp` already defines `RelightWorldPoints` at source lines 1335–1350; target `0x5c0d0` is 648 B. `w_DoFogLookup` and `OnFogLightPacket` are adjacent source bodies as well. The atlas `NOT_RECONSTRUCTED` label is stale with respect to current ordinary source.
- `setupobject` atlas candidate (`LoadSprite` `0x58970`/416 B and `WorldModelExtraInit` `0x58d70`/234 B) has source-descendant hints but no current owning TU/body match was established in this audit, so it is weaker than the startup pair.

No source body was added, no native bytes were disassembled for this audit, and no build or gate was run.
