# xp-link — host-runtime control for LINK 5.10.7303

STATUS: done. Predictions locked before running any link experiment (2026-10-18).

## Contract and provenance
[EVIDENCE] Read candidates/CODEX_COMMON.md, docs/GOALS.md, README.md, docs/WORKFLOW.md,
docs/toolchain.md Linker/Rich sections, and read-only sibling scratch/sol-xfer/FINDINGS.md,
tools/histlink.py, docs/HISTLINK.md and docs/LINK_ICF.md. This is a linker-host diagnostic,
not a source reconstruction/promotion task. All writes and temporary/output files are confined
to candidates/xp-link; no accepted state, source, oracle or sibling file may change.

## Predictions and falsifiers (pre-run)
[HYPOTHESIS H1] With LINK 7303, objects/libraries, their order, CVTRES and clock fixed,
rebinding all 111 imported MSVCRT entries to VC5 SP3's original CRT will change the
complete import-contribution and ICF qsort permutations, and may change retained owners.
Prediction: before-sort vectors/keys match; some after-sort tied positions differ.
Falsifier: identical after-sort vectors for the chosen images (or changed before vectors,
which invalidates the control rather than proving host causality).

[HYPOTHESIS H2] Historical-host 7303 may reproduce the shipped import/INT/IAT/thunk
order. Test independently for an exporting DLL and a non-exporting EXE using existing
linkable cached game objects. Falsifier of the documented 7287 attribution FOR A PROPERTY:
historical-host order equals that oracle property with fixed inputs. If not equal, the
7287 explanation remains possible for that property, not proven; original input parity
must also be measured, including imported sets and Rich/module counts.

[HYPOTHESIS H3, contested claim] 7303 emits Cvtres first regardless of input order.
Prediction if true: resource-first and resource-last links both put (6,1668) first in
both image kinds and under both hosts. Falsifier: any non-first Cvtres entry; distinct
Rich orders on moving the resource additionally refute input-order independence.
Primary CRT comparisons retain original resource placement; order trials are separate.

[HYPOTHESIS H4] The host changes permutations, not Rich loaded-module census/order/counts.
Prediction: Rich records and ordered loaded-module identities match across CRT hosts;
linker-generated export record remains 7303 for DLL, absent in non-exporting EXE.
Falsifier: any census/order/count change with the same fixed input sequence.

## Planned measurements
Archive/hash fixed response inputs; adapt sibling histlink into this lane, retaining
unmodified tool-file hashes, pre-entry IAT readbacks, bounded synchronous tool-tree cleanup,
1998 oracle-derived clock, complete import/ICF sort vectors and Rich module census.
Decode oracle and outputs: descriptor order/raw fields, INT/IAT slots and hints, x86 FF25
thunks, Rich pairs/order/counts; compare map folded aliases/ICF survivors where identifiable.
Raw code/layout/signature comparisons remain diagnostics, never strict accepted claims.
Record first differences, complete machine-readable vectors, exact doc correction text,
and any gate refusal/limitation. No promotion or shared-state verifier will run.

## Supplementary fixed-export discriminator (locked before running)
[EVIDENCE] Independent primary repeats reproduce Blood2sv whole-file exactly. CShell
repeats differ only at export-directory TimeDateStamp (RVA 0xac324, file 0xab524),
while the PE timestamp, sort vectors, Rich pairs and all other image bytes agree.
The scoped launcher does not yet establish the generated export timestamp's clock
source. Primary comparative ordering remains supported by identical before-sort keys.
[HYPOTHESIS H5] Supplying one frozen naturally-generated reconstructed CShell.exp as
an explicit normal link input eliminates this time variation without changing any
measured import/ICF/Rich property. Prediction: a modern/historical fixed-EXP pair and
historical repeat preserve primary INT/IAT vectors and Rich counts/order, with
byte-identical historical repeats. Falsifier: any import/ICF ordering or Rich-count
change beyond renumbering module indices, or persistent repeat differences. This
supplementary pair adds no oracle bytes and does not claim the original .dsp listed
an EXP file. The frozen EXP is output of our unmodified LINK, never patched.

## Measured result (final)

[EVIDENCE] STATUS: done. 23 successful serial LINK invocations and four unchanged
scripts/pecompare.py strict diagnostic checks. No compile, promotion, commit or canonical
write was performed. All 252 frozen input/library/EXP snapshots, three pinned tool
files and both oracles retain their recorded hashes. Primary fixed-resource controls
and resource-order trials are separate. All 23 jobs exited 0, process wait 0, active
job processes 0; each historical invocation verified 111 IAT readbacks before entry.

[EVIDENCE] **H2 falsifier FIRED for INT/IAT order in BOTH image kinds.** Historical-host
7303 gives all oracle raw INT/IAT bytes without changing source, object/library bytes,
input sequence or converter within each pair. Export metadata is still authentic 7303.
**H3 falsifier FIRED for both image kinds:** putting `.res` last changes Rich order.
H1 and H4 falsifiers did not fire: before-sort vectors and loaded-module identities
are equal across hosts; tied permutations change while Rich pairs do not.
H5 falsifier did not fire: fixed natural EXP preserves every sort vector (ignoring
the harmless module-index renumbering), Rich pairs and import result; repeats are exact.

### Fixed host comparison

| Property | CShell.dll oracle / modern / historical | Blood2sv.exe oracle / modern / historical |
|---|---|---|
| INT/IAT named-slot matches | 128 / 52 / 128 | 375 / 24 / 375 |
| FF25 IAT-target site order | 3 / 3 / 3 | 33 / 33 / 33 |
| Raw descriptor directory | equal under both hosts | equal under both hosts |
| All raw INT + IAT arrays | modern differs; historical exact | modern differs; historical exact |
| Import names/ordinals/hints set | equal under both hosts | equal under both hosts |
| Export count | 3 / 3 / 3 | 0 / 0 / 0 |
| Import qsort contributions (each of two calls) | 139; 84 host-changed positions | 551; 498 host-changed positions |
| ICF qsort candidates | 972; 669 host-changed positions | 3800; 2628 host-changed positions |
| Ordered loaded-module census | 458; identical across hosts | 890; identical across hosts |
| Shared-address ICF groups | 83; 5 owner groups change | 90; 16 owner groups change |
| Unique map names with changed owner | 15 | 75 |
| Groups with raw oracle bytes at same RVA | modern 2; historical 6 | modern 2; historical 90 |

[EVIDENCE] DLL raw descriptor directory is 60 bytes at RVA 0xab800; EXE is 300 bytes at
RVA 0x3c4f0 (see decoded directory fields for exact size). Descriptor order already
matches in both hosts. FF25 scan includes embedded CRT tail jumps; it measures
IAT-target sites, not exclusively standalone import thunks. The complete lists are
thunks.csv; historical IAT operands agree with oracle slots even where code RVAs drift.

### First differences

| Target | First modern slot discrepancy | Historical slot discrepancy |
|---|---|---|
| CShell | slot 0: oracle FileTimeToSystemTime; modern LockResource | none, 128/128 exact |
| Blood2sv | global slot 1 (first KERNEL32): oracle RaiseException; modern HeapAlloc | none, 375/375 exact |

### Rich order/counts

`U` = stamp zero, `C1668` = Cvtres prodid 6/build 1668, `Lnnnn` = export-object
prodid 2/build nnnn. Counts include all loaded modules, including REF/ICF-discarded
ones. Host switch preserves the entire normalized ordered census, not only totals.
MOD+0 is a process pointer for standalone objects; archive offsets are compared only
for archive members (the raw tracer field is retained unchanged).

| Target | Oracle | Original / res-first (both hosts) | Res-last (both hosts) |
|---|---|---|---|
| cshell | U×456 → C1668×1 → L7287×1 | C1668×1 → U×456 → L7303×1 | U×456 → C1668×1 → L7303×1 |
| blood2sv | U×889 → C1668×1 | C1668×1 → U×889 | U×889 → C1668×1 |

[EVIDENCE] Original `.res` ordinal (zero-based): CShell 90 of 94 command inputs;
Blood2sv 1 of 10. The first/last trials reorder only that real resource, preserving
the relative order and bytes of every other input and every flag. No universal
unmarked-first rule is inferred. Resource-last repairs oracle Rich order; EXE then
has identical decoded Rich pairs and its entire raw PE header matches the oracle;
DLL still has the 7303/7287 stamp difference and other raw header differences.

### Strict diagnostics and residual bytes

| Target | Strict modern → historical | Classes, modern → historical |
|---|---|---|
| cshell | 671,233 → 671,272 / 685,311 (97.95% → 97.95%) | EXACT 165,279 → 196,494; FUNCTION_MATCH_STRICT 505,954 → 474,778 |
| blood2sv | 187,230 → 196,997 / 200,645 (93.31% → 98.18%) | EXACT 34,069 → 196,997; FUNCTION_MATCH_STRICT 153,161 → 0 |

[EVIDENCE] Only EXACT_MATCH and FUNCTION_MATCH_STRICT count above. This is the existing
read-only pecompare diagnostic, not a publication gate or an all-eight regression
claim. No gate was weakened/run/published; lane rules forbid promotion. There is
no source winner. The useful configuration is unchanged 7303 plus historical CRT;
resource-last is separately demonstrated metadata behavior, not a canonical edit.

| Target/host | .text different bytes (first RVA) | .rdata different bytes (first RVA) | .data different bytes (first RVA) |
|---|---|---|---|
| cshell/modern | 104974 (0x1443) | 901 (0xa9000) | 148 (0xad028) |
| cshell/historical | 93751 (0x1443) | 344 (0xa9328) | 148 (0xad028) |
| blood2sv/modern | 88222 (0x1030) | 2753 (0x33000) | 246 (0x3f008) |
| blood2sv/historical | 2 (0x88aa) | 161 (0x35908) | 191 (0x402cb) |

[EVIDENCE] CShell .text VirtualSize: oracle 687138, both hosts 687218 (+80); entry
oracle 0x99180, both hosts 0x991d0 (+80). Its 1,904 unlocated bytes remain in nine
LTGUI functions: CoolFont DrawFormatTimed (800), LTGUIFont DrawSolid (304),
LTGUISliderCtrl RenderSliderBar (272), LTGUIFadeColorCtrl GetCurrentColor (240),
LTGUIEditCtrl Render (144), LTGUIListCtrl GetWidth (96), LTGUICtrl destructor (16),
LTGUIFadeColorCtrl ResetAnimation/destructor (16 each). These are unchanged under
the host switch; no new TU/source diagnosis is inferred from linking alone.
Blood2sv has no unlocated body after historical binding, but keeps conservative
3,280 ambiguous bytes plus 368 CODEGEN_EQUIVALENT bytes. Its two raw .text
differences and all first differences are in summary.json. Both are data-address
operands in NetStart.obj NetStart_FillSoccerOptions: at RVA 0x88a8, oracle reads
0x445fc0 versus ours 0x445fb8; at RVA 0x88cb, oracle reads 0x43f494 versus
ours 0x43f490. This remains a target/data-identity issue, not accepted raw closure.
The .rsrc payloads are
exact under both hosts. CShell reloc sets still differ; EXE has no relocation set.

### ICF survivors and oracle limits

[EVIDENCE] icf-survivors.csv contains all 21 changed shared-address owner groups,
modern/historical map owners and RVAs, and diagnostic oracle locations. Complete
groups are in measurements.json / icf-oracle.json. Examples:

| Folded body | Modern owner / RVA | Historical owner / RVA | Oracle observation |
|---|---|---|---|
| CShell CMoArray DeleteAndDestroyArray | MenuBase / 0x52e30 | MainMenus / 0x50700 | located at 0x50700, operand bytes differ |
| CShell LTGUI GetWidth | LTGUISliderCtrl / 0x95b00 | LTGUIFadeItemCtrl / 0x949a0 | byte locator 0x94c70; source/layout drift |
| Blood2sv empty CWnd/CObject methods | GameServDlg / 0x4260 | CoolServ / 0x1030 | historical same-RVA bytes agree |

[EVIDENCE] Map owners name our selected contributions. Oracle symbol/object ownership
of identical tiny bodies remains unproven: no stronger class is assigned from an
ICF permutation, same-RVA byte equality, or masked signature alone. Blood2sv historical
placement agrees at all 90 measured groups; this is a diagnostic result, not proof
that every original archive owner or dead input has been recovered.

### Runtime, clocks and reproducibility

[EVIDENCE] LINK SHA256: `04c892989f4cc8076ef45e033215eb7aefbdf1459cbee9b13a81f8ddb718b579`.
Historical CRT SHA256: `e390b0529fb9ee1214bb68302a4658b578134d92ab76bc5eb48f3badd843d210`.
Modern CRT 7.0.26100.9711 SHA256: `ee42755429a48f9101d014bfb0e6b9a8c639d28eebe954db928476d38271fc63`.
Audit runs identify all 111 effective imports (including data) inside the intended
CRT image before entry. The system KnownDLL remains loaded with historical binding;
other modules are not rebound. All tools on disk remain untouched.

[EVIDENCE] Actual parent clock is oracle-derived, frozen independently of host:
CShell 0x36d855f3 (1999-02-27 20:30:43 UTC), Blood2sv 0x36ce4c60
(1999-02-20 05:47:12 UTC). The pre-run plan’s “1998” referred to the sibling clock;
Blood II uses its own 1999 oracle instants. Native GetTickCount stays unchanged.
No output normalization/patching was performed. The raw CRT time() return is audited.

[EVIDENCE] Blood2sv modern and historical primary repeats are whole-file identical.
CShell primary repeats differ only at file 0xab524..0xab527 (export-directory
TimeDateStamp); all code, import arrays, Rich pairs and PE clock bytes repeat.
[OPEN] The generated export timestamp source is not traced by the parent-only
launcher; no claim is made that all helper processes inherit its emulated clock.
[EVIDENCE] Supplementary normal explicit fixed-CShell.exp input is an unmodified
generated object from our historical primary link, hash-pinned with the other inputs.
Its historical output equals the original historical output and repeats whole-file
identically; its modern/historical pair preserves all primary sort vectors and import
results. It adds no oracle code, changes no output bytes after LINK and is diagnostic.

### Reviewable handoff / reproduction

[EVIDENCE] histlink.py is the lane adaptation; prepare.py records the exact read-only
sibling source hash and freezes inputs. run.py invokes exactly one synchronous tool
at a time, refuses an existing run destination, verifies inputs/tools before and
after, and archives outputs. Use a new suffix to preserve existing experiments:

```powershell
python -B candidates/xp-link/run.py cshell_2.1 modern original -new
python -B candidates/xp-link/run.py cshell_2.1 historical original -new
python -B candidates/xp-link/run.py blood2sv_2.1 modern original -new
python -B candidates/xp-link/run.py blood2sv_2.1 historical original -new
# order: res-first / res-last; supplementary DLL order: fixed-exp
python -B candidates/xp-link/analyze.py
python -B candidates/xp-link/icf_oracle.py
python -B candidates/xp-link/finalize.py
```

[EVIDENCE] images.csv lists every image hash/size/timestamp/entry/Rich record.
import-slots.csv and thunks.csv contain the full vectors; every runs/*/host.json
contains both complete qsort vectors and the loaded-module census. Four primary
strict.json files retain unmodified verifier detail. summary.json records exact
repeat/byte counts and hash checks. doc-corrections.patch and DOC_CORRECTIONS.md
provide exact proposed toolchain corrections; KB_PROPOSAL.json is a scoped new
linker-host rule for coordinator review. `git apply --check` passes; its patch hash
and unchanged canonical document hash are in patch-validation.json. None is applied.
Recommended next work:
integrate historical-host control into canonical tooling without accepting new
matches automatically; preserve 7287 export-stamp evidence; investigate source/data
residues independently. No change to the strict comparator or constitution.
