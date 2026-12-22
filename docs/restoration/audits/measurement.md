# Game measurement audit

1. Confirmed. The old `measure.py --only` loaded the previous report, replaced its global source hash and date, and kept rows for skipped targets. Each new row now records its source and library hashes, toolchain inputs, and UTC time. A filtered run keeps the other rows as they were. The report marks missing, failed, legacy, mixed, and stale rows as incomplete. The README checks each edition against the live source. The debt report requires all eight targets, and the atlas checks its six code targets. The inventory diagnostic checks the hashes of the image, map, and oracle before using them.
2. Confirmed. The old entry point returned success after writing `BUILD_FAILED`. A run with `--only cres_nm --tc measurement_missing_toolchain --lane-dir build/measurement-failure-control` wrote `BUILD_FAILED` and exited 1.
3. Confirmed. The old calculation rounded 999,999 of 1,000,000 strict bytes to 100.00%, which passed the closure threshold. `python -B scripts/test_measure.py` checks that losing one byte or one function keeps the module open. Closure now requires exact equality of both counts. Incomplete percentages are capped at the largest display value below 100%.
4. Confirmed. The old README summed `cshell_2.1`, `object_2.1`, and `blood2sv_2.1`. Its game denominator is first-party function bytes in the linked maps. It includes game objects, BareList, LTGUIMgr, and GameSpyMgr where linked. CRT, MFC, system libraries, and resource-only CRes are outside that count. The expansion uses the corresponding add-on maps. Engine rows still use their native inventory.

Legacy JSON rows remain readable. Their global metadata cannot establish per-target provenance. Remeasure the targets to use them in a total. A `--no-build` check needs the same report, build inputs, image, map where applicable, and oracle. It keeps the original build time.

## Real measurements

`python -B scripts/measure.py --only NAME` with the read-only oracle root and 12 compiler slots. The two CRes targets and the two server targets ran in one filtered invocation. The other targets ran individually. All eight results shared the same input hashes. The linked-map totals below include third-party functions. The final column is the README scope.

| Target | Result | Strict functions | Strict bytes | First-party bytes |
|---|---|---:|---:|---:|
| cres_2.1 | EXACT_EXCEPT_TIMESTAMP | — | — | — |
| cres_nm | EXACT_EXCEPT_TIMESTAMP | — | — | — |
| cshell_2.1 | CODE_CLOSED | 1,887 / 1,887 | 685,231 / 685,231 | 610,499 / 610,499 |
| cshell_nm | CODE_CLOSED | 1,886 / 1,886 | 701,258 / 701,258 | 626,526 / 626,526 |
| object_2.1 | CODE_CLOSED | 3,472 / 3,472 | 729,853 / 729,853 | 678,560 / 678,560 |
| object_nm | CODE_CLOSED | 3,589 / 3,589 | 753,142 / 753,142 | 701,856 / 701,856 |
| blood2sv_2.1 | CODE_CLOSED | 1,821 / 1,821 | 200,645 / 200,645 | 38,784 / 38,784 |
| b2nmsrv_nm | CODE_CLOSED | 1,821 / 1,821 | 200,853 / 200,853 | 38,976 / 38,976 |

The six code targets had no non-strict mapped functions. Both CRes files matched after timestamp and checksum normalization. The prior report had the same image states and first-party byte counts.

`python -B scripts/measure.py --only cres_2.1 --no-build` exited 0 with `EXACT_EXCEPT_TIMESTAMP`. `python -B scripts/readme_progress.py --print` showed 1,327,843 strict bytes for Blood II 2.1 and 1,367,358 for Nightmare Levels. It marked the expansion unavailable before its final target was measured. Pointing it at the legacy report marked both editions unavailable. The checked-in README was generated from the fresh report.

The atlas read 1,560 object rows from the six code targets. The inventory diagnostic used the recorded 2.1 CShell and Object image/map pairs. `git diff --check` passed. The accepted state and manifests were left alone.

## Tests

| Script | Passed |
|---|---:|
| `scripts/test_measure.py` | 4 |
| `scripts/test_game_gate.py` | 24 |
| `scripts/test_game_link_host.py` | 3 |
| `scripts/test_baseline.py` | 7 |
| `scripts/agent/test_syntax_gate.py` | 25 |
| `scripts/agent/test_workflow_audit.py` | 11 |
| `scripts/agent/test_message_resource_gate.py` | 13 |
| `scripts/agent/test_resource_gate.py` | 11 |
| `scripts/agent/test_agent_tools.py -k library_` | 2 |

The full `scripts/agent/test_agent_tools.py` run had 61 tests, with 1 failure, 13 errors, and 2 skips. The failures were in the broader agent workflows. Several fixtures could not resolve the old `bm_BindModule` symbol. Other workers and a state round-trip subprocess exited with Windows code `0xc0000142`. Both library tests in that suite passed on their own.
