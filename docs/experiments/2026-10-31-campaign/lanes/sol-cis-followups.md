# sol-cis follow-up 3: a used, TU-owned StdLith closure

STATUS: done. `safe: true`, whole-module/regression-checked. Client cis 35 -> 45 strict (+10/-0); whole Client strict losses zero, reference failures zero. No canonical changes or publication.

Winner: [followup3/winner.cpp](followup3/winner.cpp). Immutable search receipt: `recon/results/20261031T174137269322Z-sol-cis-522f82d27a2f.json`. Claimed/affected region: the single Client-only clientde_impl_sys.cpp TU. No shared header is edited.

Returned immutable handoff: `recon/results/20261031T175506334076Z-sol-cis-2960bdbd92fb.json`.

## Chosen path and why it is a real dependency

The candidate imports the genuine StdLith umbrella directly in the Win32 TU, replacing the existing separate struct_bank.h and GoodLinkList.h imports. Its preamble is `<windows.h>`, `StdLith.h`, `bdefs.h`, followed by the other existing client headers. These names are existing headers resolved by the unchanged manifest include directories.

The TU needs CGLLNode as the base of CisSurface, CGLinkedList<CisSurface*> for g_Surfaces, GPOS during traversal, and StructBank for g_SurfaceBank plus sb_Init/sb_Allocate/sb_Free/sb_Term. These are used in live allocation, deletion, backup/restore, and traversal code. StdLith.h exports GoodLinkList.h and struct_bank.h; removing their old direct imports makes the umbrella the actual supplier, rather than adding an unrelated header alongside already complete dependencies. [direct-uses.json](followup3/direct-uses.json) inventories the sites.

Native Shogo Mac provides independent type/call evidence: __sinit_clientde_impl_sys_cpp at 0x8ac08 calls the CGLinkedList<CisSurface*>::CGLinkedList constructor at 0x8ac18; cis_InternalCreateSurface calls sb_Allocate at 0x881c8 and CGLinkedList<CisSurface*>::AddHead at 0x88210; cis_Term calls sb_Term at 0x8a870. The captured maccalls outputs are in followup3/mac-*.out.

Genuine Jupiter runtime winclientde_impl.cpp declares the same surface bank and linked list (lines 53/57), while its interface_helpers.h defines CisSurface : CGLLNode. Jupiter runtime bdefs.h lines 40-42 imports StdLith, showing the library/type relationship in the descendant, not LT1 global header ownership. The AVP2 reconstruction preserves the same bank/list but is weaker source evidence. The genuine Blood II SharedResourceMgr.h imports stdlith.h to obtain its CMoArray member, demonstrating the released umbrella convention for a real container consumer. [ancestry-evidence.json](followup3/ancestry-evidence.json) records exact source lines and archive coverage.

No direct CStringHolder or CMoArray use was found in the LT1 cis bodies. In particular, its LoadedBitmap is the single-block LT1 layout; the later AVP2 bitmap CMoArray is not a justification for importing Dynarray.h directly. No standalone unused string-holder, array, later-gen hash/list, or prototype block is added.

The inspected NOLF tree supplies two StdLith umbrella paths but no private clientde_impl_sys/cisurface source; it corroborates the library family, not the original include owner. The inspected Shogo/AVP2 SDK archives likewise yield no private cis implementation. No later NOLF GenHash/GenList closure is imported. A client-side interface header was also considered: the current interface_helpers view carries explicitly documented unused LT2 pixel/PFormat context and an LT2 surface-alpha field. Importing that wholesale would not be justified by the LT1 types. Since the used TU-owned umbrella passes, no client header is invented or widened.

Historical limit: the exact original LT1 include spelling and order have not survived in the inspected sources. This is a source-backed, strictly measured narrow reconstruction of a library the TU actually consumes. Mac calls prove the types/calls, not an original textual StdLith include. The one-TU success and the earlier global-header failure constrain ownership; they do not uniquely recover the original preamble.

## Why the order matters

Putting StdLith immediately after bdefs closes all ten color rows but loses two bytes in BackupSurface (44 strict, +10/-1). Canonical bdefs currently installs an empty release ASSERT fallback before the umbrella can define its normal ASSERT policy. Genuine StdLithDefs.h instead maps ASSERT to CRT assert; the module is built with NDEBUG. Loading the used library before the engine fallback preserves its genuine release policy without a custom macro override. Win32 types precede it because the StdLith definitions establish macros with Win32 type names. The AVP2 Win32 descendant also has a Windows-first preamble, although its exact LT1 textual order is not proven.

This is a real header-order/policy distinction, not a padding declaration or numeric id adjustment. There is no #undef/redefinition added to the candidate. ASSERT and other normal header policies can affect front-end identity creation even when release assertions emit no runtime instructions. The measured whole-preamble ID change includes header ordering/instantiation effects; it should not be attributed exclusively to ASSERT without an isolated diagnostic.

A private absolute-path StdLith/dependency copy appeared to give +10/-0, but its actual canonical-relative compile still lost BackupSurface; that apparent winner was rejected. The accepted candidate uses canonical headers directly and changes only this .cpp. [package-actual.json](followup3/package-actual.json) preserves the path-context negative.

## Local experiments

| Ancestor-order candidate | Strict before -> after | New strict | Strict losses |
|---|---:|---:|---|
| Existing minimal bank/list imports | 35 -> 34 | 0 | CreateColor |
| Minimal bank/list moved together immediately after bdefs | 35 -> 34 | 0 | CreateColor |
| Used StdLith after bdefs, replacing bank/list imports | 35 -> 44 | 10 | BackupSurface |
| Same, retaining the redundant guarded bank/list imports | 35 -> 44 | 10 | BackupSurface |
| After-bdefs umbrella with released Dynarray dependency at canonical paths | 35 -> 44 | 10 | BackupSurface |
| Windows -> used StdLith -> bdefs (winner) | 35 -> 45 | 10 | none |

The minimal genuine set closes none of the ten. The full used umbrella closes all ten; preserving its normal header policy also retains both strict controls. All 57 original function bodies are unchanged byte-for-byte. [final-audit.json](followup3/final-audit.json) records body hashes, scope, controls and the exact search result.

## Actual front-end ids and deciding events

The canonical baseline FE next-ID is 33318; the winner is 34753, an actual whole-TU increase of 1435. The earlier +1417 StdLith measurement was a raw header-context measurement in another preamble. It is not a universal scalar adjustment: real declaration order, inline/template context, and macro policies determine each parameter ID. The resulting deciding-parameter shifts below are +1476..+1899, covering the native band without filler or a late-region include.

The ten color profiles use equal high cost 0x0101 and front-end parameter ids. For F(id)=(id xor (id>>16))&0xffff, their inherited native constraint is F(id)&0xc600==0x8600 (first valid band 34304..34815). The winner satisfies it for every color parameter. All 744 matched explicit native color comparisons agree with native; one zero-shift predictor check, keys, and equal-cost keywindow output is saved per function. The stock automatic native-profile selector has no cis profile, so no automatic-profile support is claimed.

| Row | Baseline -> winner FE parameter id(s) | Shift(s) | Example critical event: global/local | Bytes differing before -> after |
|---|---|---|---|---:|
| cis_SetPixel | _color: 32566->34465 | 1899 | 1185/28 | 43->0 |
| cis_GetBorderSize | _hColor: 32612->34339 | 1727 | 2584/44 | 26->0 |
| cis_OptimizeSurface | _hTransparentColor: 32667->34378 | 1711 | 3292/31 | 43->0 |
| cis_DrawSurfaceSolidColor | _hTransColor: 32741->34502, _hFillColor: 32742->34503 | 1761, 1761 | 3598/13 | 86->0 |
| cis_DrawSurfaceMasked | _hColor: 32860->34514 | 1654 | 4209/12 | 84->0 |
| cis_DrawSurfaceToSurfaceTransparent | _hColor: 32917->34533 | 1616 | 4817/12 | 84->0 |
| cis_ScaleSurfaceToSurfaceTransparent | _hColor: 32986->34550 | 1564 | 5064/12 | 87->0 |
| cis_WarpSurfaceToSurfaceTransparent | _hColor: 33049->34577 | 1528 | 5459/12 | 79->0 |
| cis_WarpSurfaceToSurfaceSolidColor | _hTransColor: 33057->34585, _hFillColor: 33058->34586 | 1528, 1528 | 5622/12 | 153->0 |
| cis_TransformSurfaceToSurfaceTransparent | _hColor: 33135->34611 | 1476 | 6297/12 | 105->0 |

[deciding-events.json](followup3/deciding-events.json) lists all critical events with recipes, actual/native signs, local/global indices, and FE terms. [native-decisions.json](followup3/native-decisions.json) contains all matched comparisons; [trace-summary.json](followup3/trace-summary.json) retains baseline, minimal, after-bdefs, rejected private-path, and winner captures. No back-end-only shift is needed for the ten closed rows.

BackupSurface is the separate constraint: baseline _pSurface FE33237 has its native bit-2 choice; the after-bdefs umbrella gives FE34210, bit 2 clear, and two differing bytes. The winner gives FE34213, bit 2 set, and zero differences. CreateColor also remains zero bytes different. This simultaneously satisfies both control constraints with a genuine header closure.

## Search verdict and residuals

Command: [search-command.json](followup3/search-command.json). Receipt: `recon/results/20261031T174137269322Z-sol-cis-522f82d27a2f.json`. Stage `whole-module/regression-checked`, `safe=true`; Client whole-module gains 10 and strict losses 0. Protected failures and binding conflicts are empty; reference-failure count is zero. Canonical input drift is empty.

Affected_tus for the sole changed source returns only clientde_impl_sys.cpp; there are no changed headers. A scratch candidate dependency graph independently confirms that common/StdLith.h has zero canonical consumers and exactly this one consumer with the patch: [closure-ownership.json](followup3/closure-ownership.json). Its manifest module set is Client.exe only. The seven other images have unchanged source/include inputs and are outside this search; this is an exploratory Client whole-module certificate, not an all-eight publication gate. No source or header from the unsafe 94-consumer patch is applied.

| Remaining requested row | Bytes differing before -> winner | Cause status |
|---|---:|---|
| cis_GetSurfaceMemory | 4->6 | remains non-strict; no new allocator/source cause claimed |
| cis_MaskedDraw | 537->537 | remains non-strict; no new allocator/source cause claimed |
| cis_InternalTransformSurfaceToSurface | 646->646 | remains non-strict; no new allocator/source cause claimed |
| cis_FillRect | 464->404 | remains non-strict; no new allocator/source cause claimed |

The search reports three non-strict regressions (not strict losses); their exact before/after differences and residuals are retained in [non-strict-regressions.json](followup3/non-strict-regressions.json):

- `?cis_GetPixel@@YAKPAUHSURFACE_t@@KKPAK@Z`: 139->171 differing bytes, UNPROVEN->UNPROVEN.
- `?cis_RestoreSurface@@YAHPAVCisSurface@@@Z`: 50->64 differing bytes, UNPROVEN->UNPROVEN.
- `?cis_GetSurfaceMemory@@YAKXZ`: 4->6 differing bytes, UNPROVEN->UNPROVEN.

The previous four natural emission-order inversions are not repaired or hidden by this include change. Natural linking, vtable/data placement and full all-eight publication remain with the coordinator; no placement trick, manifest change, count probe, pragma, asm, volatile, declspec, guard workaround, or verification weakening is introduced. Earlier hypotheses, per-row phase analysis and rejected global-header losses remain in [REPORT-followup0.md](REPORT-followup0.md), [REPORT-followup1.md](REPORT-followup1.md), and [REPORT-followup2.md](REPORT-followup2.md).
