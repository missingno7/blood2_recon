# Project goals (constitution)

Set by the project owner. These take priority when deciding what must be reconstructed, what may
remain an external dependency, what counts as sufficient evidence, and how the portable version is
designed. Condensed from the owner's statement; where in doubt the original wording governs.

## 1. Ultimate goal
A modern, stable, native **SDL3** version of **Blood II: The Chosen 2.1 + The Nightmare Levels**,
preserving original behaviour as faithfully as practical, running from the original game data and
without any original Blood II executable code.

```
original shipping binaries → evidence-driven matching reconstruction → source-complete first-party
runtime → clean platform/backend boundaries → modern SDL3 native port
```

## 2. What must ultimately exist as source
All Monolith / LithTech / Blood II first-party code needed to play: game logic, client shell, object
/ server logic, the LithTech runtime used by Blood II (world loading, object system, animation,
models, resources, input/audio semantics, network protocol semantics, renderer-side semantics,
filesystem/REZ, save/load) and Nightmare Levels functionality. The portable build must not require
opaque first-party binaries (Client.exe, Server.dll, CShell.dll, Object.lto, renderers, other
Monolith runtime DLLs). Original binaries remain oracles.

## 3. Original first-party libraries
Authentic first-party `.lib`/`.dll` files are valid historical build dependencies and oracles (build
reproduction, symbol boundaries, calling conventions, behaviour, isolating real debt) — preferable to
inventing code prematurely — but **not** sufficient for portable closure: functionality the SDL3
runtime needs (e.g. LTGUIMgr) must eventually exist as source.

## 4. Sibling material is evidence, not replacement
Shogo, LithTech SDKs, demos, debug builds, NOLF, AVP2, Jupiter etc. may be used aggressively as
evidence (names, classes, files, algorithms, layouts, ancestry). Never silently substitute: treat as
hypothesis → compare against the Blood II oracle → adjust until Blood II evidence supports it →
record provenance. **The Blood II shipping binary is the authority.**

## 5. Matching is verification, not an end
Strongly prioritise exact matching for game logic, engine core, object/world/model/animation/
resource systems, gameplay-affecting code, and shared runtime libraries. Installers, autorun and
obsolete launchers are documented and classified; reconstructed only when their value justifies it.

## 6. Strict matching stays strict
Strict match only when code bytes correspond and relocations, calls, data references and IAT
references point to corresponding targets, with ambiguous duplicated targets **not** accepted as
proven. Weaker evidence stays in separate classes, e.g. `EXACT_MATCH`, `FUNCTION_MATCH_STRICT`,
`CODEGEN_EQUIVALENT`, `CONTENT_EQUIVALENT_AMBIGUOUS`, `SIBLING_SOURCE_GUIDED`, `BEHAVIOR_MATCH`,
`UNPROVEN`. Optimise the evidence, not the metric.

## 7. No hallucinated reconstruction
Every reconstructed function/subsystem carries a provenance class, e.g. `ORIGINAL_RELEASED_SOURCE`,
`ORIGINAL_BINARY_LIBRARY`, `EXACT_BINARY_RECONSTRUCTION`, `SIBLING_SOURCE_GUIDED`,
`DEBUG_BUILD_GUIDED`, `BINARY_DECOMPILED`, `BEHAVIOR_RECONSTRUCTED`, `PORTABLE_NEW_IMPLEMENTATION`.
Reconstructed names/comments/layouts are labelled as ours; behaviourally-correct-but-unproven and
other-generation code are labelled as such. Prefer uncertainty labels to invented certainty.

Reconstructed source is stored as ordinary source in `src/`, including text adapted from related engine versions. Its ancestry is
recorded in `recon/provenance.json`, and the terms in [licensing.md](licensing.md).

## 8. Third-party middleware is out of scope
Microsoft runtimes, DirectX, Miles, codecs, GameSpy internals, system DLLs: use authentic binaries
historically; replace through clean interfaces in the port. Reconstruct the Monolith-side glue and
semantics (e.g. sound triggering/priority/3D/falloff/loops — not the Miles mixer; input action
semantics — not DirectInput plumbing; game protocol/messages/state — not the DirectPlay transport).

## 9–10. Original data and mods are first-class
Run directly from original assets (REZ, worlds, textures, models, animations, sounds, fonts, configs);
no mandatory conversion pipeline. Preserve mod-relevant behaviour where practical (REZ precedence,
object properties, world loading, resource lookup, console variables, configs, custom maps,
game-side extension behaviour).

## 11–13. Renderer, audio, input, windowing, multiplayer
Reconstruct semantics faithfully (world traversal, visibility, submission, lighting, transforms,
animation, sprites, particles, camera, ordering, transparency, texture/resource semantics); replace
obsolete platform plumbing (D3D6 devices, surfaces, display modes, drivers). Architecture:
`game/engine logic → small abstract subsystem boundaries → historical backend | SDL3 backend`;
no `#ifdef SDL3` scattered through reconstructed gameplay code. Keep game protocol / replication
semantics (first-party) separate from the legacy transport (replaceable); defer if needed, never
architect away.

## 14. Nightmare Levels is part of the final target
Supported by the runtime and port; used heavily as evidence; addon behaviour kept clean (compile-
time/runtime configuration), not an architectural fork.

## 15–16. Original behaviour first; stages stay distinct
Matching reconstruction preserves original behaviour including bugs. Fixes come later, explicitly,
isolated, never contaminating comparison with the original. Sequence: recover → verify → understand
boundary → isolate → modernize (never guess → rewrite → hope).

## 17. Source completeness over obsolete binary dependencies
Historical build: authentic old libraries/middleware/Windows dependencies are fine. Portable build:
first-party source complete + modern replaceable third-party/platform dependencies.

## 18. Priority order (do not invert)
1. preserve original evidence 2. recover surviving original source 3. identify exact original
libraries/toolchain 4. establish strict matching 5. reconstruct first-party gameplay/runtime source
6. eliminate first-party black-box dependencies 7. validate behaviour against the original
8. expose clean subsystem boundaries 9. implement SDL3/platform replacements 10. optional modernization

## 19. Historical closure
Source-available modules understood and matched as far as practical; all first-party runtime
modules needed for gameplay have source; remaining non-source dependencies identified as
third-party/platform; reconstructed runtime reproduces original gameplay; no important first-party
subsystem only an opaque binary; provenance explicit; remaining byte differences measured and
understood.

## 20. Portable closure
Runs 2.1 and Nightmare Levels from original assets without original first-party executables/DLLs;
gameplay derived from the reconstruction; modern platform backends; structurally traceable to the
reconstruction; fixes don't destroy reasoning about original behaviour; stable on modern systems.

**Chain of trust:** shipping binary → (evidence) → reconstructed source → (behavioural verification)
→ portable source → (thin platform boundaries) → SDL3 implementation. The port is a modern
continuation of a verified reconstruction, not a reimplementation inspired by Blood II.

## Addendum: complete linked programs (owner, 2026-12-22)
Every first-party function matches, so the historical reconstruction now extends the strict method to
the complete linked programs and uses each remaining difference to improve the source.
- Every byte range of both programs, the original and ours, has an owner and a class. Exceptions stay visible.
- Repairs rest on existing evidence, first original symbols and related source, and leave the code
  better and cleaner. No artificial constructs, no patched output, no altered metadata.
- Function matching, linked code, data and references, whole-image coverage, source quality and the
  remaining uncertainty are reported separately.
- The SDL3 port waits until this phase is complete. The state is in
  [CAMPAIGN.md](restoration/CAMPAIGN.md) and [CHECKLIST.md](restoration/CHECKLIST.md).

## Addendum: engine reconstruction model (owner, 2026-10)
The no-source runtime is **not** a flat amount of blind decompilation. Assemble the closest surviving
LithTech 1.0 implementation for each subsystem / translation unit / function and back-evolve it to
the Blood II 2.1 form: closest surviving implementation → identify shared ancestry → adapt to 2.1 →
compile with the historical toolchain → compare against Blood II → iterate to strict match.
Seed preference: Blood II 2.0/demo code ≈ LithTech SDK 24.2a binaries → Shogo retail/demo/debug →
surviving LT1-era source/libraries → LT1.5/LT2 intermediates → NOLF/AVP2 source/symbols/libs →
Jupiter descendants → only then pure binary-guided reconstruction. A related implementation is a
seed/hypothesis, never proof; no Frankenstein assembly from unrelated code.
- Keep an authoritative **reconstruction atlas** (function / TU / subsystem) with: module, RVA,
  subsystem, likely original TU, primary seed, supporting evidence, binary similarity, name / type
  layout / source-ancestry confidence, match status, remaining uncertainty.
- Measure coverage kinds separately (near-binary ancestry, source descendants, names, recovered
  TUs, recovered layouts, strict reconstruction, unresolved) — never one percentage.
- `CURRENTLY_UNRESOLVED` is a temporary state; `HARD_BLIND` only for code still without ancestry or
  context after its surrounding subsystem has been reconstructed.
- Prefer subsystem / TU closure over isolated functions; recovered structure is multiplicative.
- Historical build closure may use authentic first-party binary libraries; portable source closure
  needs source for all first-party runtime functionality.
- Order: exact/near-exact ancestors → debug-guided → strong source descendants → context-guided →
  truly blind remainder. Don't spend expensive reasoning where another snapshot reduces a region to
  a small version delta.
