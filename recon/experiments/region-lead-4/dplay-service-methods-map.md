# DPlay service/session source map (private)

Every internal class, field, and method spelling below is OURS. This is a
source-closure and static-evidence map; it does not claim original C++ names,
translation-unit identity, or compiler equivalence. The candidate is
`dplay-service-methods.cpp`; it was not compiled or searched.

## Native RVA coverage

| Source body/helper | Client RVA | Evidence and boundary |
|---|---:|---|
| `OursDPlayService` destructor | `0x1f700`, `0x1f730` | The derived phase clears the inline name and enters the empty OURS 8-byte base-service phase; ordinary C++ virtual destruction represents both phases. No byte match claimed. |
| `OursDPlayService::Set` | `0x1f190` | Copies GUID and name after null checks; writes owner last. |
| `OursDPlayService::GetPublic` | `0x1f210` | Projects the `0x98` internal view to released `NetService` size `0x9c`. |
| `OursDPlayService::IsTCP` | `0x1f280` | Compares 16 bytes with `DPSPGUID_TCPIP`. |
| `CDPlayDriver2::AddService` | `0x1f580` | Allocates, calls `Set`, grows/appends to services array, returns object pointer even if array growth cannot append. |
| `CDPlayDriver2::SaveProviderGuid` | `0x1f550` | Native helper is `__thiscall ret 4`; copies four GUID DWORDs only for a non-null input. |
| `ours_DPlay_EnumerateProvider_1f4c0` | `0x1f4c0` | DirectPlayEnumerateA callback. A name containing `"TCP"` takes the early successful return; DirectPlayCreate failures also return TRUE; an AddService null result returns FALSE; a TCP/IP GUID is copied to `+0x119c`. |
| `CDPlayDriver2::EnumerateProviders` | `0x1f490` | Calls lifecycle-owned `ClearServices` (`0x1f420`), enumerates, returns zero on failed HRESULT or the array count. |
| `CDPlayDriver2::GetServiceList` | `0x1f750` | Re-enumerates, allocates/project records, prepends to output list, returns success. |
| `CDPlayDriver2::HasProvider` | `0x1f7c0` | Native helper is `__thiscall ret 4`; exact pointer-identity test over service array. |
| `ours_DPlay_ClearServicesExcept_OURS` | in `0x1f810` | SelectService cleanup loop; deletes all other providers, releases array storage, preserves selected record. Helper spelling is OURS; no separate native RVA is asserted. |
| `CDPlayDriver2::SelectService` | `0x1f810` | Validates non-null registration and owner, DirectPlayCreate + IID_IDirectPlay3A QueryInterface, deletes other provider objects and frees the array while retaining the selected provider, then returns 0/1. |
| `CDPlayDriver2::EnumerateSessions` | `0x1f900` | Requires DirectPlay3A and NetMgr before clearing old records; enumerates with zeroed `0x50` descriptor and app GUID. |
| `CDPlayDriver2::AddSession` | `0x1fa10` | Allocates the `0x10fc` view through the owner-taking OURS constructor (Server constructor support at `0x987c`), calls lifecycle-owned `SetDesc`, appends, returns record pointer. |
| `ours_DPlay_EnumerateSession_1f9e0` | `0x1f9e0` | Four-argument session callback; rejects null context/descriptor and timeout bit 0, otherwise adds and returns TRUE. |
| `CDPlayDriver2::GetSessionList` | `0x1fbe0` | Enumerates, projects records into public base, prepends linked list, frees only pointer-array storage. |
| `CDPlayDriver2::HostSession` | Client `0x1fc40`; Server `0x990d` | Shared DirectPlay host/open/GetSessionDesc/CreatePlayer flow with native RETURN_ERROR_PARAM diagnostics. A non-lobby Open succeeds and then falls through to the same two GetSessionDesc calls and SetDesc/state update as the lobby path. |
| `CDPlayDriver2::JoinSession` | `0x1ffc0` | Opens the selected record, calls lifecycle-owned `RefreshNames` (native helper `0x1ef30`), sets join state, calls packet-owned `AddServerPlayerConnection` (`0x209b0`), creates local player. |
| `CDPlayDriver2::SetSessionName` | `0x200c0` | State/DirectPlay/host checks; calls lifecycle-owned `RefreshName` (`0x1f110`) and DirectPlay SetSessionDesc. |
| `CDPlayDriver2::GetSessionName` | `0x20150` | Checks state, interface, name, and requires `strlen(name) < maxLen` before copying the terminator. |

`ClearSessions` is an OURS member body for the cleanup block in native
`EnumerateSessions` (`0x1f900`), not a separately identified native function.
`ClearServices`, session construction/description/name/public-projection
helpers, `AddServerPlayerConnection`, and `ClearConnections` are owned by the
adjacent lifecycle/packet candidate fragments and intentionally are not
duplicated here.

## Lobby descriptor helper `Server.dll:0x9081`

Static disassembly (175 bytes) shows an ordinary method on the embedded session
view: null descriptor returns FALSE; otherwise it copies `0x50` bytes to the
owned descriptor, nulls the copied name/password pointers, restores `dwSize`
to `0x50`, copies non-empty ANSI name/password strings with `strlen + 8`
allocation, and returns TRUE. The arguments are ECX = current session and the
single stack descriptor pointer. This is the same operation as the lifecycle
fragment's `OursDPlaySession::SetDesc`; HostSession therefore calls that source
method, without an invented external ABI declaration. The internal session
layout names remain OURS.

## Evidence and limits

Client static disassembly is in `client-service-range.asm` and
`client-small-helpers.asm`; the Server HostSession caller and `0x9081` are in
`server-host-session.asm` plus the static Server disassembly. The 26-slot driver
ordering is from the recovered/released `CBaseDriver` interface and vtable
evidence. `NetSession`, `NetHost`, and `NetService` public shapes are from
`basedefs_de.h`; DirectPlay signatures are from the DirectX 8.1 SDK headers.
The `OursDPlayService`, `OursDPlaySession`, `OursBufferedDPlaySession`, and
`CDPlayDriver2` names and extension labels are OURS, with sizes/offsets checked
in the private `dplay-layout.h`.

HostSession diagnostics are recovered from native string literals: function
`DPlayDriver2::HostSession`; parameters `" "`, `"IDirectPlay::Open() failed"`,
`"IDirectPlay::GetSessionDesc() failed"`, `"Out of memory"`,
`"IDirectPlay::GetSessionDesc() (second call) failed"`, `"AddSession() failed"`,
and `"IDirectPlay::CreatePlayer() failed"`; error names are
`DE_INVALIDPARAMS`, `LT_NOTINITIALIZED`, and `LT_ERROR`. The code uses the
released DirectPlay SDK interfaces and ordinary array operations. Allocation
and compiler details still require the lead's clean build and oracle gate.
No shipping binary was executed or modified.
