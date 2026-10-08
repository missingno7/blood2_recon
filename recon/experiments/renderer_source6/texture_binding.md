# World texture binding contract: private source proposal

This is a read-only-oracle investigation and private whole-TU proposal. It did not edit canonical sources, manifests, tools, or accepted state, and it did not run a compiler or verifier.

## Measured B2.1 contract

The standalone `d3d.ren` helper is RVA `0xae40`, extent 165 bytes (`0xae40..0xaee4`, end exclusive `0xaee5`). B2.0 is byte-identical. It takes a `SharedTexture *` and stage, walks/creates the stage-specific texture variant, uses the existing render-data/cache links, checks `g_pBoundTextures[stage]`, invokes the existing bind/state helper at `0x8f60` when needed, and returns an integer success value. The success epilogue is `mov eax,1; ret` at `0xaed3..0xaedb`; null/loading-failure paths return zero at `0xaedf..0xaee4`. The helper dereferences `SharedTexture + 8` at `0xae4e` without a null guard.

Four direct callers confirm that EAX is a success flag, not an `RTexture *`:

- `0xaf42` tests EAX; the caller only enters its bound-texture draw path on nonzero. It first tests the source texture pointer at `[ebp+0x15c]`.
- `0x2a48f` tests EAX and calls `d3d_DisableTexture` at `0x16700` on failure. It guards the polygrid texture pointer before the call.
- `0x2e870` tests EAX and branches to failure on zero. On success it reloads the current-stage entry from `g_pBoundTextures` at `0x10053560 + stage*4`, then dereferences its data at `+0x18` to read texture dimensions. This is direct evidence that consumers reload the bound cache after success.
- `0x35020` tests EAX and skips the textured path on zero; on success it reads the current UV scales from globals `0x10053550/0x10053554`.

The current canonical helper returns `RTexture *`, which conflates the native success contract with convenience access to the stage cache. The private proposal changes the helper declaration/definition to `int`, returns `0/1`, removes the non-native null guard, and changes pointer consumers to reload `g_pBoundTextures[g_NormalTextureStage]` only after success. Existing LRU, frame, stage, and scale updates stay in the shared helper. Its `0x8f60` algorithm is already folded into this source function; this proposal introduces no additional source for it.

SDK 24.2a has no proven standalone counterpart at `0xae40`: its older world dispatcher at `0x32e00` inlines the texture loading/binding work. The `0x20df0` helper is only a load thunk, not a call-linked bind-contract match. The SDK conditional in the private shared helper remains a source factoring, not an SDK ABI claim.

## Caller audit in the private copies

The following copies now declare or define `int d3d_BindWorldTexture(SharedTexture *, int)`:

- `d3d_panning_sky.cpp`: result remains ignored; a non-null cloud guard now lives at the caller because the native helper has no null guard.
- `d3d_particle_driver.cpp`, `d3d_polygrid_queues.cpp`: existing conditions already consume success/failure as booleans.
- `d3d_sky_world.cpp`: uses a boolean to decide whether to clear a previously bound stage; it never needs the returned record.
- `d3d_translucent_world_tree.cpp`: uses a boolean for failure handling; the SDK scale reads reload the current bound-stage pointer after success.
- `d3d_worldpoly_singlepass.cpp`: uses a boolean for its existing flat-poly fallback; scale reads already use stage cache/global state.
- `d3d_world_cached.cpp`: uses a boolean for queue failure handling and reloads the current bound record for the B2 fullbrite test.
- `d3d_world_gouraud.cpp`: uses a boolean for fallback, then reloads the current bound record for SDK UV scales and the texture data/fullbrite test.
- `d3d_world_material.cpp`: the result was not consumed as a pointer; the source continues using its existing UV/cache state and does not introduce a new pointer read.
- `d3d_world_dispatch.cpp`: the helper itself returns `0/1`. Its panning and fullbrite flush call sites ignore the value and do not consume a returned pointer; that behavior remains flagged for lead review because those calls are not the four measured direct caller sites above.

The B2 helper has no null guard, so every call path must provide a non-null `SharedTexture *`. The private panning queue copy guards the optional cloud pointer. Polygrid, particle, sky, and fullbrite paths already have source-level guards. Calls in world material/gouraud/single-pass and cached paths rely on their queued/surface data being populated; if the lead finds a null-capable route there, add the guard at that caller rather than restoring the helper guard.

## Partial small-region inventory from the preceding pass

The raw unresolved fragments `0x15c38/207`, `0x1cd18/67`, and `0x1efe4/255` begin eight bytes into existing functions. Their mapped starts are `d3d_GetSurfaceFormat` at `0x15c30` (full end `0x15d07`), `d3d_IsConsoleVarString` at `0x1cd10` (end `0x1cd5b`), and `d3d_ReallyBlitToScreen` at `0x1efe0` (end `0x1f0e3`). `0xc380/3` is already `EXACT_MATCH` for the `ViewBoxDef` constructor.

`0x411b0/162` is the double `sqrt` runtime helper, with a fast `fld qword; fsqrt; ret` path and exceptional-value handling; the SDK call-linked copy is at `0x36e60`. The canonical model preframe already uses ordinary `sqrt`, so this is not missing first-party renderer source.

`0x40760/73` and `0x407b0/45` initialize and destroy the CMoArray fields at `0x54fd4`, setting the requested cache to 500 and registering the dtor through CRT `atexit` at `0x42340`. The released renderer Dynarray layout matches these fields, but `world_visibility.cpp` currently has only an `extern CMoArray<WorldPoly *>` declaration; no renderer-source definition was found. Treat the initializer/destructor as a small genuine lifecycle gap unless another provider outside the searched renderer tree is identified.

Still unclassified from this pass: `0x166d4/36` calls the indirect function pointer at `0x1004b014` and returns `[out+8]-[this]` through wrapper `0x16690`; `0x22980/145` initializes the global block `0x53650..0x536b4`, with SDK ancestry identical. No source owner or high-confidence role has been established for either.

Publication update: gate033721006568Z publishes the complete10TU contract, preserving PolyGrid full draw/lifecycle bodies. Root static inspection of B2 wrapper9430 shows unconditional panning-info/cloud dereferences after the nonempty-queue check; the private optional guard was removed. No extra guard belongs in the final source. No strict gains/losses; boolean API/cached-pointer contract corrected.
