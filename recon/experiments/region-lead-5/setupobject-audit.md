# Private setupobject source-frontier audit

Date: 2026-10-08. Scope is the Client.exe setupobject-family bodies `WorldModelExtraInit` (0x58d70, 234 bytes) and `LoadModel` (0x58b10, 511 bytes). This is a read-only static analysis and private ordinary-source handoff. No canonical sources, headers, manifests, provenance, accepted rows, or shared logs were changed; no build, search round, oracle check, or gate was run. The candidate bodies are in `setupobject-private.cpp`; they are unbuilt, unclaimed hypotheses, not accepted source or strict proof.

## Ownership and source evidence

`setupobject.cpp` is the best-supported original source-family owner for `WorldModelExtraInit`. The AVP2-Reconstructed source at `assets/external/gh_avp2_recon/src/client/setupobject.cpp` contains the exact function and signature in the same object-extra-init family as `so_ExtraInit`; its object-type dispatch table selects `WorldModelExtraInit` for world models. The target's adjacent `so_ExtraInit` is at 0x58ef0, and canonical `ClientMgr.cpp` and `shellnet.cpp` call it during object creation and object-filename handling. The same target neighborhood places `LoadSprite` (0x58970) immediately before `LoadModel` (0x58b10), then `WorldModelExtraInit` (0x58d70), then the 44-byte `so_ExtraInit` dispatcher. This is coherent setup/loading-unit evidence.

Shogo Mac sibling metadata gives `WorldModelExtraInit(CClientMgr*, DObject*, InternalObjectSetup_t*, int)` an exact-name, high-confidence symbol; its `setupobject.cpp | AnimeLineFX.cpp` TU label is low confidence. The sibling metadata also gives `LoadSprite(CClientMgr*, FileRef_t*, Sprite_t**)` an exact-name, high-confidence signature, with a low-confidence `DemoMgr.cpp | setupobject.cpp` TU label. The AVP2 setupobject source contains the matching `LoadSprite` body and signature. These sibling labels are corroborating family evidence, not independent proof of a TU.

The Client image's nearby error-name strings are `WorldModelExtraInit`, `DE_MISSINGWORLDMODEL`, `LoadModel`, `DE_MISSINGMODELFILE`, and `DE_INVALIDMODELFILE`; its debug text is `(Client) loading model: %s`. They confirm the native function/error identities and are consistent with the candidate paths. The Shogo game source archive contains none of these engine names. Shogo debug-server sourcepath strings such as `MiniServ\\s_client.cpp` are server-side and do not attribute these Client functions. I found no direct Shogo `LoadModel` symbol. Thus the `setupobject.cpp` family attribution is strong for `WorldModelExtraInit` and likely, but less direct, for this synchronous `LoadModel` wrapper. The atlas's short-name pairing to `CLoaderThread::LoadModel(FileIdentifier*)` in AVP2 `cloaderthread.cpp` is a false friend: target `LoadModel(CClientMgr*, FileRef*, Model**)` opens a stream synchronously and calls `model_Load`; it must not be substituted with the thread method.

The live canonical search found no body for either requested function. `shellnet.cpp` only declares `LoadModel` at line 231; `WorldModelExtraInit` is undeclared/undefined in canonical engine sources. Related `LoadSprite` declarations in `shellnet.cpp`, `ClientShell.cpp`, and `clientde_impl.cpp:3268` also have no canonical definition. Atlas rows remain `NOT_RECONSTRUCTED` for the requested targets. This establishes that the work is a source-body gap, not a non-strict tail on a current definition.

## Measured input and record views

The source-compatible `InternalObjectSetup_t` view is 0x1c bytes: `FileRef_t m_Filename` at +0x00, `FileRef_t m_SkinName` at +0x0c, and `ObjectCreateStruct *m_pSetup` at +0x18. The same declaration appears in canonical `ClientMgr.cpp` and `shellnet.cpp`. `FileRef_t` is 0x0c bytes (`m_FileType` +0, filename pointer +4, 16-bit file ID +8). `ObjectCreateStruct::m_Filename` is at +0x38. `WorldModelExtraInit` reads this filename through `pSetup->m_pSetup`.

Measured native offsets used by the bodies:

| Record | Offset | Use/evidence |
|---|---:|---|
| `CClientMgr::m_pCurShell` | +0x1000 | field used by current manager/client-shell views and native load body |
| `CClientMgr::m_hFileMgr` | +0x1044 | both file-manager calls in target disassembly |
| `CClientMgr::m_Models` head | +0xa34 | target links returned model at manager +0xa34; header views show `DList` at +0xa30 |
| `CClientShell::m_pWorld` | +0x94 | native world-model setup lookup |
| `MainWorld::m_WorldModels` | DLink head at +0xac | exact argument passed to `w_FindWorldModel`; the ClientShell-compatible `MainWorld` view exposes this directly |
| `WorldModelInstance::m_pWorldData` | +0x128 | target's successful store |
| `FileIdentifier_t::m_pData` | +0x00 | cache read/write |
| `Model_t::m_Link` | +0x00 | client model-list link; target writes its four neighboring link pointers |
| `Model_t::m_pFilename` | +0x0c | result of `model_AddToStringList` |
| `Model_t::m_Nexus` head | +0x34 | client model leech list |
| `Leech` | def +0, user data +4, link +8, link data +0x10 | native allocation/attach path; layouts also appear in `ClientShell.cpp` |

The full `FileIdentifier_t` view is 0x20 bytes in `client_filemgr_lt1.h`; this wrapper only depends on the pointer at +0. Model header views are compile-context guarded, so +0x34 is treated as a measured native Nexus offset in the candidate rather than changing a shared header. `DList` has a 4-byte element count followed by its `DLink` head. The object and manager sizes/offsets remain protected; no header edits are proposed here.

## Native behavior recovered

`WorldModelExtraInit`:

1. If `bLocalFromServer != 0`, return `DE_OK` without touching the world or object.
2. Read `pClientMgr->m_pCurShell->m_pWorld`. If null, call `cm_SetupError` with error 0x17 (`DE_MISSINGWORLDMODEL`) and the setup filename, then return through `dsi_OnReturnError` and conditional `dsi_PrintToConsole`.
3. Call `w_FindWorldModel(&pWorld->m_WorldModels, pSetup->m_pSetup->m_Filename)`. If not found, use the same setup-error and return-error sequence.
4. Store the returned `WorldData *` to `WorldModelInstance::m_pWorldData` (+0x128) and return `DE_OK`.

This 234-byte B2.1 body has no transform/dimensions work. AVP2's additional BSP-untransformed/dimensions behavior is intentionally excluded.

`LoadModel`:

1. Null `*ppModel`; obtain the filename from `cf_GetFilename(m_hFileMgr, pRef)` and the model `FileIdentifier` with type code 1.
2. If the identifier is missing, call `cm_SetupError`, then return `DE_MISSINGMODELFILE` (0x2f) through `dsi_OnReturnError` and conditional `dsi_PrintToConsole`. If its +0 data is populated, return the cached model immediately.
3. Open the file via `cf_OpenFile`. A null stream takes the same setup-error and return-error sequence. At debug level >=2, print `(Client) loading model: %s` through `dsi_PrintToConsole`.
4. Call parent-owned strict-v6 `model_Load(DStream*)` at 0x36170. A null model calls `cm_SetupError`, then returns `DE_INVALIDMODELFILE` (0x18) through the same return-error path. No `Release` edge is present on this native failure path; the candidate preserves that observed behavior.
5. Insert the model's leading DLink at the `CClientMgr +0xa34` list head, then call `model_AddToStringList(pModel, filename)` and store its result at model +0x0c.
6. Allocate a Leech from `g_LeechBank`. If nonnull, set def to `g_ClientModelLeechDef` (0x486008), user data to the FileIdentifier, insert its link at Model +0x34, and set link data to the Leech. A null allocation skips only this attachment.
7. Cache the model in `FileIdentifier::m_pData`, call `DStream::Release` through vtable slot +4, set `*ppModel`, and return `DE_OK`.

This native routine does not use `CLoaderThread`, does not call `cm_BindModel`, and does not release the stream after `model_Load` failure. The model-list insertion writes the DLink neighbors but does not explicitly set model link data in this wrapper; the private candidate leaves that payload untouched.

## Call map and limitations

`LoadModel` calls `cf_GetFilename` (0x45e0), `cf_GetFileIdentifier` (0x4690), `cf_OpenFile` (0x48b0), `model_Load` (0x36170), `model_AddToStringList` (0x38950), the Leech-bank refill helper (0x68790 only when its free list is empty), and the opened stream's Release vtable slot (+4). `WorldModelExtraInit` calls `w_FindWorldModel` (0x1c090); its missing-world paths use `cm_SetupError` (0x1d90), `dsi_OnReturnError` (0x21490), and the conditional `dsi_PrintToConsole` (0x22460).

Private source handoff: `setupobject-private.cpp` contains complete ordinary-source hypotheses for `LoadSprite`, `LoadModel`, and `WorldModelExtraInit`, including the parent-supplied `model_Load` dependency. `setup-wrappers.inc` adds the model/sprite/container extra-init callbacks and dispatcher/table. The source uses the ClientShell-compatible manager/model/world views and minimal FileRef/FileIdentifier prefixes to avoid colliding full-layout headers. All native error exits in the three loaders call `cm_SetupError` before `RETURN_ERROR_PARAM`; the latter expands through `dsi_OnReturnError` and conditional `dsi_PrintToConsole`. The candidates are intentionally not compiled because ownership interfaces/header context remain the integrator's responsibility. No winner or strict-status change exists. No oracle comparison, first non-strict difference, or gate result exists; none was requested or run.

## LoadSprite recovery and full dispatch census

Static disassembly of Client.exe 0x58970 / 416 bytes confirms the complete `LoadSprite` body written in `setupobject-private.cpp`:

1. Null `*ppSprite`; fetch the filename via `cf_GetFilename` (0x45e0), then get the FileIdentifier with type code 2 via `cf_GetFileIdentifier` (0x4690).
2. If no identifier exists, call `cm_SetupError(pClientMgr, DE_MISSINGSPRITEFILE, filename)` (0x1d90), then report through `dsi_OnReturnError` (0x21490) and, at debug level >=1, `dsi_PrintToConsole` (0x22460) using `g_ReturnErrString`, `LoadSprite`, and `DE_MISSINGSPRITEFILE`; return 0x2d. A failed `cf_OpenFile` takes the same sequence.
3. If the identifier already has data, return that cached Sprite without opening a stream or linking it a second time.
4. Otherwise open the stream, print `Loading sprite: %s\n` through `dsi_PrintToConsole` at debug level >=2 (re-fetching the filename natively), then call `spr_Create(pClientMgr, pStream)` (0x63a10).
5. If sprite creation fails, call `cm_SetupError` and the same native return-error sequence with `DE_INVALIDSPRITEFILE` (0x2e). There is no stream Release edge on this failure path.
6. On success, store the Sprite at FileIdentifier +0, link its leading DLink at `CClientMgr::m_Sprites` (+0xa40 count, +0xa44 head) with `m_pData` set to the Sprite, release the stream through vtable slot +4, assign `*ppSprite`, and return `DE_OK`.

`so_ExtraInit` at 0x58ef0 / 44 bytes indexes the native ten-entry callback table at VA 0x48a1e0 with the signed object-type byte at `DObject +0x6e`. Its nonnull entries are:

| Object type index | Callback label (AVP2 seed for unnamed entries) | Client RVA / bytes | Canonical body |
|---:|---|---:|---|
| 1 (`OT_MODEL`) | `ModelExtraInit` | 0x58d10 / 88 | absent |
| 2 (`OT_WORLDMODEL`) | `WorldModelExtraInit` | 0x58d70 / 234 | absent |
| 3 (`OT_SPRITE`) | `SpriteExtraInit` | 0x58e60 / 67 | absent |
| 9 (`OT_CONTAINER`) | `ContainerExtraInit` | 0x58eb0 / 58 | absent |

The other six table entries are null. The callback signature observed in the dispatcher is `(CClientMgr*, DObject*, InternalObjectSetup*, int)`. AVP2 `setupobject.cpp` has the same four callback family members and dispatcher; the three wrapper labels above are seed-derived, not directly named by B2.1 symbols. Neighbor disassembly is consistent: the model callback calls `LoadModel`, `trk_Init` (0x1000), and `cm_AddSharedTexture` (0x1f90) for the setup skin; `SpriteExtraInit` writes 0xff to object bytes +0x32, +0x31, +0x30 in that order, calls `LoadSprite`, then `spr_InitTracker` (0x63c60) with the tracker at object +0x128; `ContainerExtraInit` skips local-server objects, delegates to `WorldModelExtraInit`, then copies the setup container code to `ContainerInstance +0x1ac`. The four wrapper/dispatcher bodies have no canonical definitions in `recon/engine`; private hypotheses are now in `setup-wrappers.inc`. `so_ExtraInit` declarations/call sites in canonical `shellnet.cpp` and `ClientMgr.cpp` are not bodies. `0x58f20 / 300` is identified by the live atlas as exact `sb_LoadModule`, so exclude it from this setupobject-unit gap count.

The model callback's 0x1000 binding is verified as `trk_Init(AnimTracker*, Model*, DDWORD)`: the Client manifest mangling maps that signature to RVA 0x1000, `recon/engine/DE/Shared/animtracker.cpp` defines the matching body, and the target callback passes `(pObject+0x12c, pModel, 0)`. The target implementation clears the 0x44-byte tracker, binds/clamps the model animation and sets its initial flags, matching the call-site role. `cm_AddSharedTexture(CClientMgr*, FileRef_t*)` at 0x1f90 and `spr_InitTracker(SpriteTracker_t*, Sprite_t*)` at 0x63c60 have matching canonical declarations/source bindings.

Canonical source still has genuine body gaps at all seven target entries in this unit: `LoadSprite` 0x58970/416, `LoadModel` 0x58b10/511, `ModelExtraInit` 0x58d10/88, `WorldModelExtraInit` 0x58d70/234, `SpriteExtraInit` 0x58e60/67, `ContainerExtraInit` 0x58eb0/58, and `so_ExtraInit` 0x58ef0/44. The first three loaders/init functions have private candidates across `setupobject-private.cpp` and `setup-wrappers.inc`; the four remaining wrapper/dispatcher targets now also have private candidate bodies. Existing declarations/calls do not count as implementations. These private hypotheses are not oracle-verified or accepted proof.
