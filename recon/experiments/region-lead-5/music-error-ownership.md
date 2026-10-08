# Current Client region audit

Read-only audit of `regions/Client_exe_musicdriver__0b2df0dfdd` and
`regions/Client_exe_errorlog__0aa0526c98`, using the HOT cluster packets,
`analysis/leverage.json`, `analysis/atlas.json`, static Client.exe disassembly,
the current reconstructed source tree, and the AVP2 source seed. No canonical
source, manifest, accepted state, or build output was changed.

## Music driver island

The cluster contains exactly 301 native code bytes in three consecutive
functions: RVA `0x3e7a0` size 59 (`music_ConsolePrint(char*, ...)`), RVA
`0x3e7e0` size 184 (the `music_InitDriver` body), and RVA `0x3e8a0` size 58
(likely `music_TermDriver`). The static disassembly confirms the helper formats
into a 500-byte stack buffer and calls `con_PrintString(0x64ff64, 0, text)`;
the setup path validates both arguments, terminates previous state, loads the
DLL, resolves `MusicDLLSetup`, calls it, installs the print callback, invokes
the manager's `Init`, and returns native status values 0 through 3. The term
path calls manager `Term`, clears `m_bValid` and manager state, then frees and
clears the DLL handle.

AVP2 `src/kernel/sys/win/musicdriver.cpp` is the named source seed for all
three functions. The native callback differs from its seed: native passes
three cdecl arguments to the formatting routine, matching `vsprintf`; the
AVP2 body uses four-argument bounded `_vsnprintf`. The helper name is strongly
paired by sibling evidence. `music_InitDriver` has a source declaration and
call site in `recon/engine/units/managers/ClientMgr.cpp`, but no body in the
current tree. The atlas assigns it to `MusicDriver.cpp` with high TU confidence
from a sibling and source descendant evidence. The `music_ConsolePrint` and
`music_TermDriver` TU/name records have lower-confidence or conflicting hints;
their contiguous placement and the init/term references support the same
island, but the cluster HOT packet still reports no owning TU. No canonical
`MusicDriver.cpp` is registered or present in the tracked ordinary source
inventory. See `musicdriver-hypothesis.inc` for the private candidate bodies.

## Error-log island

The cluster contains 136 native code bytes: RVA `0x23200` size 62
(`PrintToErrorLog(char*)`) and RVA `0x23240` size 74 (`InitErrorLog()`). The
first body checks logging enabled and the file pointer, writes `"- %s\n"`,
and conditionally flushes. The second looks up console variable
`errorlogfile`, defaults to `error.log`, opens with `"wtc"` only when logging
is enabled, stores the result, and always registers `PrintToErrorLog` through
`con_SetErrorLog`.

AVP2 `src/client/errorlog.cpp` is the paired seed. `InitErrorLog` also has
medium-confidence source-descendant evidence for Jupiter
`runtime/client/src/errorlog.cpp`, and the native `errorlogfile`, `error.log`,
and `wtc` strings corroborate the seed. `PrintToErrorLog` has a structurally
related seed match and separate Shogo/KISS sibling evidence for its name.
`recon/engine/units/managers/ClientMgr.cpp` contains only external declarations
for `InitErrorLog` and `TermErrorLog` plus the call to `InitErrorLog`; neither
target body is present in the current reconstructed source. The atlas leaves
both target TUs unset, and the cluster HOT packet reports no owner. The
logical source owner is likely an `errorlog.cpp` unit, but parent registration
and ABI/global decisions are needed before integrating it. See
`errorlog-hypothesis.inc` for private candidate bodies.

## Limits and next step

`context.py --cluster` confirms both clusters are unwritten and blocks search
until source/TU ownership is confirmed. Function-level HOT queries cannot
resolve these targets because they are not in the current manifest. Static
extents come from the generated leverage/atlas evidence; the byte-level
inspection was read-only. The candidate fragments were not compiled or
searched, and make no strict, non-strict, or promotion claims. Parent owns
TU registration, shared headers, and the ABI names for the DLL globals, error
log globals, and console callback.
