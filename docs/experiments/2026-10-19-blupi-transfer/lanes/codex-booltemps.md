# Boolean SETcc register routes — Blood II Client

## Result

The lane found one strict Client filter hit for a store-only `SETcc` routed through
the rotor-skip path. Its compare input is a register and its rotor pointer advances,
so it demonstrates the route but does not reproduce TreatEventBase's full shape.
No strict row has the requested combination of a frame/member compare, a store plus
copy to a non-byte local, and an unchanged rotor pointer.

## Classifier and capture integrity

`booltemps.py` is a diagnostic port of Blupi's classifier. It imports Blood II's
`scripts/c2trace/c2dbg.py` and `c2trace.py`, records preference events at
`0x42acf4`, `0x42b051`, and `0x42afe5`, captures rotor pointers around each
assignment, and checks the unperturbed replay against the captured object.
Route selection uses whether the rotor was written; `rotor_advanced` separately
means that the pointer value changed. Thus a full-cycle wrap can report
`rotor_advanced=false` and `rotor_write_observed=true`.

The consumer walk reads the IL expression graph (`op=1`, output tag 2 is a memory
store; tag 1 is a range copy). When that graph returns an unresolved tag 6,
`booltemps.py` checks the traced object's instructions for a direct store of the
SETcc result. That fallback classified the `s_client.cpp` and `S_Net.cpp` toggles.
Two rows (`ServerMgr.cpp`, `input.cpp`) needed source-conditioned disassembly
because objdump's local labels or an earlier unrelated SETcc made the automatic
compare association ambiguous; those register and compare fields are marked
`method=manual source-conditioned disassembly` in `census.jsonl`.

The census is 37 Client `/O2` TUs, 1,904 C2 functions, 26 SETcc rows in 23
functions across 13 TUs. Compare inputs classify as 20 register, 4 immediate,
and 2 memory-with-base; none is a frame input. The selected TUs came from the Client status inventory;
each canonical capture was recaptured or source-hash checked. All 37 unperturbed
replays reproduced their captured object. All 26 register decisions agree with
the traced native instructions: 24 automatic and 2 manually source-conditioned.
The 19 EXACT_MATCH rows have no native register mismatch.

| Strict status on SETcc rows | Count |
|---|---:|
| EXACT_MATCH | 19 |
| UNPROVEN | 5 |
| NOT_LINKED | 2 |

| Route | All rows | EXACT_MATCH rows |
|---|---:|---:|
| pref | 4 | 4 |
| rotor | 14 | 10 |
| rotor-skip | 7 | 4 |
| rotor-neutral-unclassified | 1 | 1 |
| first | 0 | 0 |

## Canary checks

The strict canaries cover return comparisons, a store-only select, and a direct
member toggle. `compiler_kb.py try` reported zero differing bytes for the tested
strict functions, and every listed SETcc register agrees with the traced native
instruction (6/6).

| TU / function | Source use and route | Native check |
|---|---|---|
| `DPlayDriver2.cpp` / `IsTCP` | Return of `memcmp(...) == 0`; `0x42b051` prefers EAX at tuple op 1, line 2; route `pref`, rotor pointer unchanged | EAX; memory-with-base compare |
| `DPlayDriver2.cpp` / `SendPacket` | Return comparison; preference asks for EAX at tuple op 1, line 13, but compare uses EAX; rotor starts at EDX and selects EDX | EDX; register compare; rotor advances |
| `DPlayDriver2.cpp` / `JoinLobbyLaunchSession` | Return comparison; preference asks for EAX at tuple op 1, line 26; rotor skips busy EAX and selects ECX | ECX; register compare; rotor advances |
| `clientde_impl_sys.cpp` / `cis_InternalScaleSurfaceToSurface` | Store-only ternary; preference is cleared by `0x42afe5` at tuple op 1, line 55; rotor skips from EAX to ECX | ECX; `test %edx,%edx`; store to `blitRequest.m_BlitOptions` |
| `s_client.cpp` / `sm_UpdateClientInWorld`, source line 1509 | `!m_iPrevSentList` used as an array index; route `rotor` | ECX; `sete %cl` |
| `s_client.cpp` / `sm_UpdateClientInWorld`, source line 1611 | `pClient->m_iPrevSentList = !pClient->m_iPrevSentList;`; preference cleared at tuple op 1, line 155; store-only route `rotor` | EDX; `sete %dl`, then `mov %edx,0x9c(%edi)` |

The two rows that the automatic native parser could not associate reliably were
also checked directly: `DoStartWorld` has `sete %dl` after `cmp %ebx,%edi` at
object offset `0xbf`; `input_SetupDeviceFormats` has `sete %cl` after
`cmp $0x80070005,%eax` at `0x2b0`.

## Target A and REG-11

**Strict filter hit:** `clientde_impl_sys.cpp:1143`,
`cis_InternalScaleSurfaceToSurface`:

```cpp
blitRequest.m_BlitOptions = (tType == 0) ? BLIT_TRANSPARENT : 0;
```

Its only classified consumer is the memory store. C2 clears the preference at
`0x42afe5` on tuple op 1, line 55; no `0x42b051` preference remains. The rotor
starts at EAX, selects ECX after skipping, and moves from pointer `0x491100` to
`0x491108` (EDX). Native code compares registers (`test %edx,%edx`). This is a
strict store-only rotor-skip witness, but not a frame/member-compare toggle and
not a no-advance result.

**Strict toggle negative:** `s_client.cpp:1611` is a direct member toggle with
only a memory-store consumer. It chooses EDX from an EDX rotor position and
advances to EAX (`0x491108` → `0x491100`). Its compare is `test %ebx,%ebx`, so
the native input is a register. There is no preference or stationary pointer.

**Other negatives:** `ServerMgr.cpp:1519` (`bSwitchingWorlds = (m_State ==
SERV_RUNNINGWORLD);`) receives a `0x42b051` preference for EDI at tuple op 1,
line 27, but is copied to a local range and EDI rather than consumed by a
memory store; the byte result selects EDX through the rotor. `rezmgr.cpp`
contains five `!GetParentMgr()->GetLowerCaseUsed()` accessor values passed into
`Find`; their consumers are call/tuple uses, not stores. `GetDir` is the one
no-write rotor-neutral row (EBX), but is not store-only. No SET*/toggle helper
row has store-only consumers.

An unproven companion, `cis_DoDrawSurfaceToSurface` at source line 931, is also
store-only and rotor-skip. It chooses EDX for an immediate comparison; its
pointer reads `0x491100` both before and after because the rotor writes through a
full three-register cycle (`rotor_write_observed=true`). It is excluded from
the strict filter. The `collision.cpp` array-index row remains unresolved and
is not counted as store-only.

For REG-11, four rows have a confirmed store-only result across all statuses:
two EXACT_MATCH and two UNPROVEN. Two route as `rotor`, two as `rotor-skip`;
none route as `pref`. The only same-value pointer wrap is the unproven CIS row
above; no strict store-only row has a net-unchanged pointer. In the strict subset,
there is one rotor row and one rotor-skip row, with zero preference or neutral
contradictions.

The other UNPROVEN store-only row is `S_Net.cpp:850`,
`pClient->m_iCurCommands = !pClient->m_iCurCommands;`. It selects EAX through
the rotor and advances `0x491100` → `0x491104`; traced code stores EAX to
`0x2a0(%ebp)`. It is not included in Target A because its containing function
is UNPROVEN.

## Micro reproduction

The strict CIS row is the positive route witness, so I wrote independent generic
C++ probes. Hypothesis: a store-only comparison result with its inputs resident
in registers can make EAX unavailable at the initial rotor position. Prediction:
the compiler chooses ECX by rotor-skip and advances the pointer from EAX to EDX.
Falsifier: the compiler chooses EAX/EDX or a preference route, or leaves the
pointer unchanged. The primary probe produced the predicted ECX `sete %cl`,
direct memory store, and EAX-to-EDX advance. The native CIS sequence also keeps
EAX as an indirect call target (`call *%eax`) and uses ECX for the byte result.

The member-source variant tests whether a simple field comparison retains a
memory compare operand. It does not: the native instructions load the field into
EDX, then `test %edx,%edx`, and produce the same rotor-skip route. That falsifies
this simple source form as a memory-operand model for TreatEventBase.

```powershell
python scripts/c2trace/c2trace.py capture-micro bt-micro-store-compare candidates/codex-booltemps/micro_store_compare.cpp
python candidates/codex-booltemps/booltemps.py bt-micro-store-compare
python scripts/c2trace/c2trace.py capture-micro bt-micro-store-memory candidates/codex-booltemps/micro_store_memory.cpp
python candidates/codex-booltemps/booltemps.py bt-micro-store-memory
```

The micro route can transfer to TreatEventBase only if its lowered live register
inputs likewise make EAX unavailable, allowing ECX after a rotor skip. It does
not explain an unchanged rotor pointer or a copy into ESI; those parts remain
unwitnessed. The two source files and their classified rows are
`micro_store_compare.cpp`, `micro_store_memory.cpp`, and `micro-results.jsonl`.

## Historical boolean-idiom controls

| Case | Pre-fix / fixed result |
|---|---|
| `model_CountFlaggedNodes`, commit `05aa94148d`, Client `model_construct.cpp` | Both source captures replayed identically; each TU has 34 functions and 0 classified SETcc rows, so the target has no route to compare. |
| `sm_AddOrQueueClientMessage`, commit `9671cdd2b1`, Server `S_Net.cpp` | Target has no `SETCC=271` row in either source version (9 assignments, none matching the classifier). Each whole-TU capture has two unrelated `OnClientUpdatePacket` rows, both `first` because this historical Server `/O1` build has the rotor disabled; they are not route evidence for the fixed boolean predicates. |

The census covers Client.exe `/O2`; Server.dll appears only in the second
historical `/O1` control. The project source and strict status rows were not
changed, so before/after strict facts are unchanged and no candidate-image
non-strict delta was generated. No source winner or promotion gate applies to
this diagnostic lane; no `search.py` or promotion was run.
