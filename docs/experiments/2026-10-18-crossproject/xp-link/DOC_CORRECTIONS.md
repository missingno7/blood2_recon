# Proposed exact corrections (not applied)

### Linker
- **[EVIDENCE]** All 2.x game modules and all 1.0/2.x engine modules have PE linker version 5.10
  and a Rich header. Exporting modules record `Linker510` build **7287** in the linker-generated
  export object. Non-exporting EXEs, including Client.exe 2.x and Blood2sv.exe, have no such
  entry; their Rich header alone cannot distinguish 7287 from 7303 (see Rich-header semantics).
- **[EVIDENCE, host control 2026-10-18]** With the unmodified VS97 SP3 `link.exe` 5.10.**7303**,
  frozen cached inputs/libraries/order and CVTRES, binding all 111 imported MSVCRT entries to
  the authentic VC5 SP3 redistributable reproduces the oracle's complete INT/IAT order for
  CShell 2.1 (**128/128**, modern host 52/128) and Blood2sv 2.1 (**375/375**, modern host 24/375).
  Both hosts already reproduce the raw import descriptor directories and the target order
  of the 3/33 measured `FF 25 [IAT]` sites (including embedded tail jumps); historical binding
  also reproduces all raw INT/IAT bytes. Thus 7287 is **not required for these import-order
  properties**. LINK calls its host CRT's unstable `qsort`: comparator `0x40f8d0` compares
  case-sensitive archive member names, and `0x432130` sorts ICF candidates by effective raw
  size and relocation count without a tie-break. Identical before-sort vectors acquire
  different tied permutations and map survivor owners under the two hosts. Full traces,
  hashes, strict diagnostic results and limits: `candidates/xp-link/REPORT.md` and its
  `measurements.json`, `icf-oracle.json`, `summary.json`.
- **[EVIDENCE]** Rich counts/order are unchanged by this CRT switch: CShell has 456 unmarked
  modules, one Cvtres500 1668 module and one Linker510 7303 export object; Blood2sv has 889
  unmarked modules plus one Cvtres500 1668 module and no export stamp. Moving `.res` from
  first to last changes both images from Cvtres-first to unmarked-first under **both**
  hosts. Resource-last reproduces the oracle's entry order; CShell retains the genuine
  7303-versus-7287 export stamp difference. Therefore “7303 emits Cvtres first regardless
  of input order” is false for both these Blood II image kinds, not just Blupi.
- **[EVIDENCE]** The exporting-module stamp still identifies the original linker as
  **5.10.7287**; recovering that binary remains necessary to reproduce its authentic stamp.
  The import-order and Rich-order controls do not establish full 7287/7303 equivalence.
  CShell retains source/layout differences, while Blood2sv's historical `.text` differs by
  two bytes; conservative ambiguity/data-target checks remain in force. The scoped parent
  clock does not freeze CShell's generated export-directory timestamp; an unchanged frozen
  generated EXP control repeats byte-for-byte and preserves every measured sort property.
  Known builds: 5.00.7022 (RTM), 5.02.7132 (SP1/SP2, no Rich), 5.10.7168 (PSDK 11/97,
  no Rich), 5.010.7255 (CE beta1, no Rich), **5.10.7287 (target)**, 5.10.7303 (SP3),
  5.011.7351 (CE 2.0). The 7287 binary was not found on the media searched
  (`docs/toolchain_acquisition_log.md`). **[HYPOTHESIS]** It was an SP3 pre-release;
  remaining source/input/layout differences require their own controls before attribution
  to that unavailable patch build.
- **[EVIDENCE]** 1.0 game modules (CSHELL/OBJECT/CRES/SRES, Nov 1998) were linked by a **5.00**
  linker (no Rich header, separate `.idata` section) — the game team updated its linker between
  1.0 and 2.0; the engine team already used 5.10.7287 in Nov 1998.
- **[EVIDENCE]** `cvtres` 5.00.1668 (Rich prodid 6) in every module with resources; SP3's cvtres
  emits the same build (CRes.dll rebuild has an identical Rich header).

## Build-procedure replacement

- Objects are passed to the linker in `.dsp` order (= msdev order). Full original input
  parity is a separate question from this convention. The fixed-input CShell/Blood2sv
  host-runtime control reproduces all oracle INT/IAT slots with unchanged LINK 7303 and
  the historical CRT; a different linker build is not needed to explain those permutations.
  Resource position also controls Rich entry order. Remaining LTGUI/source/layout and
  export-stamp differences are not resolved by either result (see Linker).

