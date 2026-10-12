# Modern renderer interface (specification)

Status: specification of 2026-10-12, deliverable E of the renderer closure (`docs/renderer_closure.md`). Every name
below is **ours** (an interface proposal), not an original LithTech name. Original semantics come from the closure
sections A–E. Nothing here is implemented yet.

## 1. Shape

```
             ┌──────────────── legacy frontend (32-bit .ren, x86) ────────────────┐
Client.exe ──┤ exports, RenderDLLSetup, 34 slots, 13 callbacks, engine-thread rules├──┐
 (unmodified)│ snapshots engine memory inside each slot call (never after return)   │  │
             └─────────────────────────────────────────────────────────────────────┘  │  normalised API
                                                                                      ├─────────────────► core (C++20, Vulkan)
             ┌──────────────── native frontend (x64 / SDL3 port) ──────────────────┐  │  (engine-pointer free)
engine port ─┤ the reconstructed engine produces the same records directly, with    ├──┘
             │ real IDs and events (create/destroy/teleport/cut)                    │
             └─────────────────────────────────────────────────────────────────────┘
```

**The core:**
- never dereferences engine pointers;
- never calls engine callbacks;
- owns all GPU resources;
- keys everything by frontend-issued handles that carry generations.

For the legacy plugin, B.7 recommends a pinned module or process-lifetime singleton for the core, because the engine
unloads the `.ren` on every focus loss and mode switch (B.3.4–B.3.6).

## 2. Handles and invalidation

| handle | issued by legacy frontend from | generation bumps on | native frontend source |
|---|---|---|---|
| `ContextId` | CreateContext (one per world) | each CreateContext | world load |
| `TextureId` | BindTexture(SharedTexture*), released at UnbindTexture | each Bind | texture manager |
| `PaletteId` | DEPalette* (+0x0c renderer data) | SetMasterPalette / QueryDeletePalette | palette manager |
| `SurfaceId` (2D) | CreateSurface | Create; content epoch on Unlock/Optimize | 2D surface manager |
| `ObjectKey` | **inferred**: (DObject*, type, ObjectID, Model*, skin*) plus "seen last frame" (D.13) | any mismatch or gap | **real** object handle + generation |
| `ModelId` | Model_t* validated by filename and counts (+0x0c, +0x94, +0xa0) | Create/DeleteContext flush | model manager |
| `ViewKey` | (drawMode, rect, FOV) | n/a | explicit view id |

The only ABI invalidation signals are:
- Init/Term;
- Create/DeleteContext;
- Bind/UnbindTexture;
- QueryDeletePalette and SetMasterPalette;
- Create/Delete/Optimize/UnoptimizeSurface;
- SetSoftSky;
- ReadConsoleVariables.

Everything else is **polled per frame** (B.6.8): surface texture pointers and UVs, object state, console variables,
global pans, the env map and the light scale.

The native frontend replaces polling with explicit dirty flags, but the core must accept both.

## 3. Records (POD, copied by the frontend inside the slot call)

```cpp
struct FrameDesc {                       // from SceneDesc (A.2) — one per RenderScene
    uint32_t  contextId, viewKey;
    uint16_t  frameCode;                 // equality only (X4); wraps 0xffff -> 1
    float     frameTime;                 // seconds (SceneDesc +0x68)
    Rect      viewport;  float xFov, yFov, farZ;
    Vec3      camPos;    Quat camRot;    // world space
    Vec3      modelAdd, modelDirAdd, lightScale, lightAdd;   // 0..255 / scale (E.2.7)
    SkyDef    sky;  span<ObjectKey> skyObjects;               // drawn first, no depth (C.7.1 step 2)
    bool      objectListMode; span<ObjectKey> objectList;      // DRAWMODE_OBJECTLIST
    bool      cameraCut;                 // native: explicit; legacy: heuristic (D.13)
};

struct WorldSnapshot {                   // immutable per ContextId (B.6.1)
    span<Poly> polys; span<Surface> surfaces; span<Node> nodes; span<Leaf> leaves; span<uint8_t> pvsData;
    span<LightmapPage> lightmaps;        // 565 source blobs, 20 units/texel (E.2.1)
    LightGrid  modelLightGrid;           // MainWorld +0x2c (E.2.4)
    span<WorldModelInfo> worldModels;    // original-space BSP per model (WorldData +0x04)
};
struct WorldOverlay {                    // per frame: polled dynamic parts of the world
    span<SurfaceTexUpdate> surfaceTex;   // Surface +0x48, UV regeneration from surface effects
    span<LightmapUpdate> dynamicLightmaps;   // signed dynamic-light rebuilds (E.2.2)
};

struct ObjectRecord {                    // one per collected client object (C.3)
    ObjectKey key; uint8_t type;         // OT_*
    uint32_t  flags, userFlags; uint8_t rgba[4];
    Mat4      world;                     // models: quat * diag(scale), column 2 negated (D.1)
    // per type:
    ModelPose      model;                // ModelId, bracket A/B (anim, key, time) + t, hidden nodes, skin
    WorldModelInst worldModel;           // m_Transform (+0x12c)
    SpriteInst     sprite;               // frame TextureId, clipper hPoly (0xffffffff none)
    ParticleBatch  particles;            // copied particle array, radius +0x1c0, flags
    PolyGridInst   polyGrid;             // heights, u16 indices, colour table, env map
    LineBatch      lines;                // RGBA 0..1
    LightInst      light;                // radius +0x128, signed colour (E.2)
    ModelHookOut   hook;                 // flags/objectFlags/lightAdd as returned THIS frame (called once)
};
```

Material inputs follow E.1.14, the normalised material description. Optional PBR data is supplied externally and is
never derived from LT1 data.

## 4. Core entry points

```cpp
void Init(const DeviceDesc&);                 void Term();
void BeginContext(ContextId, const WorldSnapshot&);  void EndContext(ContextId);
void UploadTexture(TextureId, gen, const TexelData&); void ReleaseTexture(TextureId);
void UploadSurface(SurfaceId, gen, const Pixels&);    void ReleaseSurface(SurfaceId);
void SubmitFrame(const FrameDesc&, const WorldOverlay&, span<const ObjectRecord>);
void Submit2D(span<const Blit>);              void Present();
```

Each frame is a sequence of `SubmitFrame` calls (normally exactly one per presented frame during gameplay; BEHAVIORAL
T.frame_grammar), then `Submit2D`, then `Present`.

## 5. Modes

### 5.1 Classic mode (the faithful reference)

The core must reproduce:
- **Frame order and states** of C.7.1, including the fixed translucent group order, reverse insertion order within a
  group, and no depth sort.
- **The ordering hazards** of C.10.
- **Shading arithmetic** as in E: 8-bit display-referred values, signed light colours, two-pass lightmap combine at 1x
  (`Saturate` 2x), the 16-step half-Lambert model ramp with the world-fixed light (X1), and table fog.
- **The model features** of D: LOD selection, the near/far paths, warble, shadows, and REALLYCLOSE with near plane
  0.01 and depth bias +7.

Deviations are allowed only as named compatibility choices, for example "upload 2D surfaces on Unlock" (B.6.4).

### 5.2 Modern options (extensions; off by default in classic)

| feature | input it needs | legacy frontend supplies it how | fidelity note |
|---|---|---|---|
| HDR / linear lighting | lightmaps, light grid, signed lights | as classic | changes the look by definition |
| TAA / DLSS / FSR | per-pixel motion, stable object keys, previous pose, camera cut | history keyed by `ObjectKey`; previous bracket tuple re-evaluated through the pose builder; cut heuristics (D.13) | legacy keys can mis-associate after slot reuse; validate and drop history on mismatch |
| RT shadows / reflections | static BLAS, world-model instances, refit models and polygrids (C.11) | WorldSnapshot + ObjectRecord; enumerate every client object through the fast-node walk (the DrawAll path), not just the PVS set | off-PVS server objects may be stale on the client |
| Path tracing | physical lights and materials | not available from LT1 data | non-faithful until E-open-7/E-open-10 are calibrated |

## 6. What the `.ren` ABI cannot provide (the native frontend must)

1. **Stable object identity.** Client objects all have ID 0xffff, and StructBank slots are LIFO-reused.
2. **Create, destroy and teleport events**, plus the server tick, interpolation targets and true velocities.
3. **Model unload notification.** Model_t* reuse is only validated heuristically.
4. **Camera-cut flags and a view ID** (multiple views per frame). The frame code is shared with the server visit and
   is not a frame counter (X4).
5. **The original light objects** behind lightmaps and the light grid. The renderer sees only baked results.
6. **Off-PVS objects** that the server never replicated to the client.
7. **Asynchronous access to engine data.** All engine memory must be copied before the slot returns (B.6.6), and the
   engine may move attachment children *during* RenderScene through callback +0x00 (B.1).

## 7. Validation hooks

The core should accept the same command scripts as trace.ren. Its output must be diffable against original captures:
- the lifecycle sequence;
- per-scene camera and scene fields, within tolerances;
- per-snapshot object sets;
- the drawn set: a classic-mode core reports which `ObjectKey`s it drew, to compare with the +0x6c stamps of
  d3d.ren.

Captures must be frame-capped at 60 fps (T.frame_rate).
