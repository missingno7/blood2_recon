# Renderer source 5: recovery evidence and handoff

Baseline: renderer-phase9 `ac8fc20a3fc8db944f438dee73caab0df422097f`; started 2026-10-08 00:59:46 UTC.
Shipping images were read only. Names marked OURS and logical adapters are reconstruction labels;
canonical written-unproven source is neither verified behavior nor a native register-entry ABI claim.
Only EXACT_MATCH / FUNCTION_MATCH_STRICT count. No verifier/toolchain changes or byte-permutation sweeps.

## Shared contracts

`lt1_light_grid.h` preserves the existing SpriteRGB / SpriteLightTable nominal types and measured
0x48 layout embedded at MainWorld +0x2c. RGB storage is B,G,R,A; output alpha is caller-owned.
AVP2 constrains the ancestry/formula, but its endpoint backup is a later delta, excluded here.
`lt1_segment_query.h` preserves Node34, plane+8/children+2c, OursModelPlaneHit16 and the visitor/query
formals already shared by the BSP query and model-cloud caller. Its logical API does not claim the
native internal calling convention. `lt1_particle.h` records particle30 (velocity0/colorc/next18/
position1c/lifetime28/previous2c), object color30 and the existing six-input logical batch adapter.
The zero-code ABI TU and atomic adoption gates protect all existing strict users in all four renderers.
Headers earn zero native source-byte credit.

## Particle producer: aef0 / 3,598 B

B2.0 is raw-identical (SHA256 `7caabc529028a21866fc6011f140e4a5c7ac1f5d0845a0cbab3934c3c71128c5`).
SDK queue28040 ->c6f0 ->d720 independently corroborates driver/batch roles; SDK driver is 4,143 B.
The d3d_DrawParticleSystem spelling is the existing canonical queue's external symbol, not a recovered
Monolith symbol or PE export; the final source comment makes that distinction explicit.
Measured system fields: color30, position38, quaternion44, scale54, first140, texture15c,
count19c, radius1c0, flags1c4. The binder's current stage is reread after the call for the cache;
**B2 UV scales are fixed table[0][0/1], not indexed by that stage**. SDK uses separate normal
U/V scales and data-node dimensions+c/e; B2 dimensions are +28/2a. Failure zeros all four UV bounds
then invokes the existing disable routine. Position is captured after object/view matrix composition
and before drawing; the optional downward-200 query uses that captured value, not a later object read.
Count is read late and reread for the second pass. Signed division/remainder by128 is preserved.
Mode2 builds the plane projection and performs the calls even though the existing native batch emits
only for mode1. No replacement shadow implementation, new count clamp or modern UV policy is invented.
Residuals: large native inline/x87 organization and the logical float-radius adapter.

## Model shadow caller, helpers and preframe: 4,319 B

The 3,395-B caller retains state save/restore, distance/fade/alpha handling, trace probes, compacted
point indexing, model-frame advance and the two geometry routes (6d10/8990). Candidate and accepted
indices differ: native x/y/z stores use that measured sequence, including uninitialized reads after
skipped candidates. Independent shadow matrix/direction globals are explicit; no adjacency-derived
NodeVisibility+4 seam. ModelDistance compares signed float encodings; alpha uses signed qword
truncation followed by the low DWORD shift. LOD offset100 and MaxModelShadows1 come from the CV rows.
The ray helper126d0 projects downward3000 with its hit plane escaping; finalizer11210 adapts the
begin/transform/UV dispatcher. The plane formula12740 naturally yielded **EXACT_MATCH in B2**:
247 native mapped B, 256 accepted COFF B. Its SDK counterpart differs at +10 by 9 bytes (first XY
load/multiply order); no last-byte sweep was attempted. The five preframe normalizations have lengths
5/4/2/12/9 and reset the canonical solid/translucent lists. Seed grouping/sqrt precision differs from
native interleaved x87 and remains written-unproven; the comments explicitly describe that limit.

## Optimized surfaces: 2,960 B

B2.0 raw identity and SDK OptimizeSurface ->tile-builder links constrain all three recovered bodies.
The descendant source is useful for conversion/color-key shape only: its64-pixel tiles/DX7 APIs
cannot replace B2's128-pixel tiles/DX6 interfaces. OptTile is32 B: RECT0, allocation width10/height14,
IDirect3DTexture2 at18 and DirectDraw surface at1c. The old canonical release order18 then1c is
preserved, retaining its strict methods. Header-relative +18/+1c dimension writes must not be mistaken
for the record's COM fields. Whole-TU source adds tile allocation/creation, 16-bit lock/copy and blit.
Tile dimensions are powers of two2..128; native source/destination lock flags11/21, RGB565/555 shifts,
alpha mask, disabled color-key sentinelffffffff, per-tile clipping and texture restore are retained.
The native draw descriptor is **FVF1c4**, not D3DVT_TLVERTEX enum3 (a falsified draft assumption).
Native GetTexture reference is restored without Release; TL z/specular remain untouched as measured.
OptimizeSurfaces CVar B2row4e2c0 ->int52c2c / SDK442ac ->48c1c, default0, resolves the earlier anonymous
gate. Zero rejects optimization. Device caps reuse g_DeviceCaps.m_TriCaps.dwTextureCaps, no duplicate.
Residuals: original conversion/COM/inline organization and exceptional integer/float behavior.

## Model vertex callbacks, fog and blend: 2,236 B

Dispatcher10e7c/915, environment UV10de0/139, fog12e60/818 and Q14 blend3f200/364 are B2.0-identical.
SDK's sampler is **14330/925**, identified by SDK11250 ->1198d ->14330 and CoolFog/data accesses.
The same-RVA12e60 hypothesis was falsified: that SDK body belongs to another packed-blend path.
Fog tests CoolFog before dereferencing MainWorld+8, uses table dims8/c/10, XYstride14, min18,
truncating indices but floor fractions, and interpolates eight bytes in Z/Y/X order into alpha only.
No table-null/edge clamp is added. The environment callback takes typed source/output fastcall
arguments, signed normals14..16, type17 and64-B pose rows; core declaration now carries those inputs.
The blend traverses all model8c animation nodes, each A/B frame's own packed stride, A's word map/count;
SDK map/count offsets28/2c differ from B2's20/24. Q14 qword truncation and integer blend are retained.
Palette rounding uses the existing current-mode RoundFloatToInt, native x/y/z map to R/G/B. Packed
blend precedes palette/begin callback. Tail remapping skips transformation on inequality but always
rewrites both remap words. Existing core/backend declarations and CoolFog/EnvMapEnable/EnvMapAll
references are adopted atomically. EnvMap links/defaults measured both images (both initial/default0).
Residuals: native callback/register-entry APIs, FP palette/interpolation order and historical TU.

## BSP dynamic light assignment: 1,218 B

B2.0 raw identity SHA256 `62a9ae208533d4e9185841d0c484e990541156b03c7260beb6b67f78925fd151`;
ObjectHandler4 ProcessObject points to B2241d0 / SDK21f90. Engine Node34/WorldBsp root44 and polygon
44/24-stride constrain sphere/plane traversal, vertex AABB tests, light-link banking and deferred1020
stack behavior. Scene counter18 is used; disabled/flag80 lights reject early, flag20 affects only the
object-light list, and flag40/front-plane0.01 affects polygon assignment. Base polygon vertex count
is retained, with native unchecked stack and allocation behavior. DynamicLight CVrow4e164(default1)
differs from row4e168 LightModels: existing common/3d_ops.cpp's strict g_CV_DynamicLight owner actually
corresponds to LightModels, so the new explicit OURS g_CV_DynamicLightWorld does not conflate them.
Residuals: unrolled traversal/FP/TU organization and final data-table/provider closure.

## Model module lifecycle/warble: 708 B

Measured ObjectHandler1 rows pair B2 init12c10/290, term12b10/214, preframe12840 and process29b80;
SDK pairs140d0/292,13fd0/214,13d00 and27b60. Public r_SetupWarbleTable12a60/161 (SDK13f20) already
has a canonical draw.cpp caller but lacked a definition. First three vector pointers are zeroed
before table construction; remaining reset/free/list order is preserved. Table2 starts524ac,
not524a8 (native uses preincremented index); table1 starts5242c. Raw WarbleScale bits clamp negative
nonzero/negative NaN to0, positive above1/+NaN to1, preserve negative zero. The32-value sinusoid
and wrapped adjacent differences are shared ordinary source; standard double sin leaves native
range-reduction/FP exceptional behavior unproven. Measured WarbleScale CVarrow20(default0.92)
links52c50 / SDK48c40; native BSS initialization is0. Canonical scratch/index/list owners are reused.
Cleanup8e90/43 checks unknown pointer522d4, calls vtable+8 Release, clears it and state522d0.
Decoded-memory references in775 discovered bodies identify only this cleanup; no resource producer
or exact interface identity is evidenced. These slots deliberately remain explicit unresolved externs.

## DirectDraw device enumeration: 544 B

This is a genuinely missing canonical definition, called by common_init.cpp Init/GetSupportedModes.
New whole TU reuses nominal D3DDeviceNode0xec, g_DeviceList and d3d_FreeDeviceList: legacy callback
35fc0/356 (12-B public adapter plus344-B core), Ex adapter36130/46, enumerator36160/142.
B2.0 raw identities were measured independently: SHA256 callback
`86b143300d7d9437b036c756f6c4c7c9d6d350c7ee671b69538380c331f1a72a`, Ex adapter
`cd323dfc2f42f2e5abc0f0e16b796c461931131c471c6338ceaa9b81a21f638b`, enumerator
`2febafcfa224e3ed1f66ebd7f052a7808182286d579a7441f204b6be1f935a89`.
SDK GetSupportedModes172f0 calls enumerator30380/145 with legacy301d0/360 and Ex30340/50 callbacks.
An initial negative SDK claim was corrected by that call chain; absence from an inspected region was
not absence from the image. The 532-B initial estimate also omitted the public callback adapter.
The callback creates DirectDraw, gets two zeroed DDCAPS17c, continues on every failure, allocates0xec,
sets HAL caps bit0, embeds non-null GUID (otherwise leaves it untouched with null pointer), copies100
bytes for each string without added terminator, inserts at the **head**, and releases the interface.
The first draft's tail insertion was falsified by native DLink prev0/next4 writes. Enumeration clears
the list, gets loaded DDRAW.DLL, resolves Ex, uses flags7, then clears partial results and falls back
to legacy enumeration on failure. Monitor is discarded by the Ex adapter. Both ICL contexts compile;
assertions check the caps size and GUID/name/description offsets. The soft7660 path is analogous but
not established as the same source body; no software byte credit is claimed. Original TU/register
entry organization, exact call/helper source form and full standalone behavior remain unproven.
The first whole-TU search naturally found the Ex adapter strict in both D3D images (46/50 native B,
48/64 accepted COFF B). Legacy callback and enumerator remain written-unproven: first differences
+12 and+8 respectively, reflecting native body/inline/helper context rather than a new source gap.

## Falsifiers, failures and resumable work

Shared particle-header search initially refused a patch outside claimed private headers. Adding the
real include to the registered ABI context corrected ownership; no tool bypass or verifier change.
Final review's raw `git diff --check` failed on accidental CRLF conversion of existing CPPs. A final
neutral maintenance gate publishes16 owned CPPs with LF and a clarified external-symbol comment;
shared headers already used LF. This fixes the review diff without changing semantic tokens, tool
rules or native-byte credit. The post-maintenance check and refreshed hashes are the handoff facts.
Other source corrections came from native reads (fixed UV pair, late/captured reads, tail remap,
SDK fog/animation layout, FVF and table start). Syntax compiles are evidence of syntax only. Full
publication gates protect all eight images; no whole-body behavioral proof is inferred from neutrality.
Detailed first differences, classifications, source hashes, first-pass and gate receipts, timings and
all-eight before/after facts are in `renderer_source5_measurements.json`.

The final ownership audit found device enumeration above; it confirms no further large absent renderer
algorithm in the reviewed catalog, not complete executable-source coverage. Several
apparent gaps (8610 classifiers, sprite2e4c0,17dc4/1ff48 continuations and source4 world/line/debug
bodies) are already represented. CRT/runtime tail41510+ is excluded. Continue with measured small-body,
ObjectHandler/RConVar/data and logical-callback ownership audits, then behavioral validation for SDL3.
Cached world wrapperfb40 remains private/ineligible: zero byte differences still conflict with LM
head/count references and protected RenderScene in both D3D contexts; new data evidence is needed.
