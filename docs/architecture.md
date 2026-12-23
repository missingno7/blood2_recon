# Architecture of the reconstructed source

Blood II 2.1 runs on Monolith's LithTech 1 engine. This page says what each part of `src/` is, which original file it
builds into, and how the parts talk to each other. Progress numbers are generated in the [README](../README.md).

## Programs and the source they come from

| Original file | Role | Source | Compiler |
|---|---|---|---|
| `Client.exe` | Game client: window, input, console, sound, prediction, and a built-in server for single player | `src/engine`, `src/libraries` | Visual C++ 5 SP3, `/O2`, `DE_CLIENT_COMPILE` |
| `Server.dll` | Dedicated server, loaded by `Blood2sv.exe` | `src/engine`, `src/libraries` | Visual C++ 5 SP3, `/O1` |
| `d3d.ren` | Direct3D 6 renderer | `src/renderer/{common,d3d}` | Intel C++ 3.0 |
| `soft.ren` | Software renderer | `src/renderer/{common,software}` | Intel C++ 3.0 |
| `softsnd.dll` | Software sound mixer over DirectSound | `src/drivers/audio` | Visual C++ 5 SP3 |
| `ima.dll` | Interactive music; plays sections through the external IMRT25 runtime | `src/drivers/music` | Visual C++ 5 SP3 |
| `CShell.dll`, `Object.lto`, `Blood2sv.exe`, `ClientRes` | Game code and server launcher | `src/game`: Monolith's released source with five documented corrections ([game_source.md](game_source.md)) | Visual C++ 5 |

The client and the server compile many of the same files with different options. A change to a shared file must be right for
both. The two `@sdk24.2a` renderer configurations are comparison builds against the LithTech SDK's renderers; `D3D_SDK242` and
`SOFT_SDK242` select their older code.

## `src/engine`

| Directory | Contents |
|---|---|
| `core` | Memory, strings, hash tables, error log, engine variables, math, code shared by both interface implementations |
| `platform/win32` | Process, module and timer services, video playback |
| `client`, `client/demo` | Client main loop, `CClientMgr`, client shell, client interface (`ClientDE`), prediction, demo recording |
| `server` | `CServerMgr`, client updates, object creation and removal, server interface (`ServerDE`), saved games |
| `objects` | Object types, object manager, links between objects, serialization helpers |
| `world` | World loading, BSP visibility and line queries |
| `physics` | Movement, collision, gravity |
| `models`, `effects` | Animated models; particles, line systems, poly grids, sprites, surface effects |
| `networking` | `CNetMgr`, packets, compression, file transfer, and the local, TCP/IP and DirectPlay drivers |
| `filesystem`, `resources` | Files and resource archives; string and message resources |
| `rendering` | Renderer loading and host side, textures, palettes, text |
| `audio`, `input`, `console` | Sound and music host, DirectInput, console and its commands |
| `modules` | Loading of the game's DLLs and their class lists |
| `public` | The interface headers released with the game source. The game code compiles against these |

## Other directories

- `src/renderer/common` holds visibility, transforms, lighting lookups and model setup used by both renderers;
  `d3d` and `software` hold what is specific to each. As in the original, both renderers also compile two engine files:
  `world/intersect_line.cpp`, `world/visit_pvs.cpp` and `platform/win32/counter.cpp`.
- `src/libraries`: `stdlith` (Monolith's containers, in the versions different programs used), `rezmgr` (resource archives),
  `barelist`, `ltguimgr` (game menus), `gamespy` (server announcement).

## Boundaries

- **Engine and game:** the game DLLs receive `ClientDE` / `ServerDE` and export a shell object and a class list.
  Declared in `src/engine/public`.
- **Engine and renderer:** the engine loads a `.ren` file, calls its setup export and exchanges fixed-layout function tables and
  scene records (`src/engine/rendering/render_host_lt1.h` and `src/renderer/common/r_scene.h`).
- **Client and server:** always packets, also in single player, through the local driver.
- **Data files:** worlds, models, textures, sprites and archives have fixed 32-bit layouts.

These layouts are what a 64-bit port has to separate from the in-memory types: see [portability.md](portability.md).

## Around the source

| Path | Contents |
|---|---|
| `recon/manifests` | Which file is compiled into which program, how, and where each function sits in the original |
| `recon/state` | Accepted byte-identical functions per program; written only by the gate |
| `recon/provenance.json` | Where each file came from: released source, sibling engine versions, or binary evidence |
| `recon/knowledge` | Compiler rules, header owners, portability table, research records |
| `recon/corrections`, `recon/path_migrations.tsv` | Corrections of earlier claims; old-to-new paths |
| `scripts` | Builds, verifier, gate and tools; `scripts/baseline.py` compares every accepted function between two revisions |

Evidence fields and some documents name files under `recon/results`, `recon/experiments`, `recon/engine`, `docs/experiments` and
`candidates`. Those are raw records of the reconstruction work and are not part of the published repository.

The working rules are in [QUICKSTART.md](QUICKSTART.md) and [WORKFLOW.md](WORKFLOW.md); declarations in
[header_consolidation.md](header_consolidation.md); old paths in [source_tree_migration.md](source_tree_migration.md).
