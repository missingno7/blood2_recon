# Blood II engine behaviour reference

Behaviour specifications derived from the verified reconstruction, written to make the OpenBlood2 fork
(`D:/Prog/OpenBlood2`, base v0.7.0) behave like the retail engine. Static analysis, 2026-12-13.

Every rule cites the reconstructed function that defines it (image, translation unit, RVA). Rules resting
on code that is not yet strict are labelled as such. Each `divergences.tsv` compares the rule with the
OpenBlood2 implementation (divergent / missing / equivalent) and names the function to port and where it
lands in the fork. Ported code keeps a provenance comment with the recon path and function.

| Area | Spec | Rules | Notes |
|---|---|---:|---|
| Object lifecycle | [lifecycle](lifecycle/SPEC.md) | 47 | creation, messages, SetNextUpdate countdowns, deferred newest-first removal |
| Movement and collision | [movement](movement/SPEC.md) | 48 | CalcMotion (v·dt + ¼·a·dt²), stair stepping, standing links |
| Server loop and network | [servernet](servernet/SPEC.md) | 47 | 10–200 ms step, packet formats, prediction off by default |
| Server engine API | [api_server](api_server/SPEC.md) | 189 | every ServerDE call used by the game DLL |
| Client engine API | [api_client](api_client/SPEC.md) | 248 | every ClientDE call used by CShell, callback order |
| Console variables | [cvars](cvars/SPEC.md) | 320 | 237 settings with defaults ([cvars.tsv](cvars/cvars.tsv)), commands, autoexec |
| Visual objects | [visualfx](visualfx/SPEC.md) | 45 | sprites, particles, poly grids, lines, lights, camera |
| Animation | [animation](animation/SPEC.md) | 46 | key timing, completion, 200 ms transitions, attachments |
| World and visibility | [world](world/SPEC.md) | 46 | level load, world models, BSP/PVS, portals, containers |
| Lighting | [lighting](lighting/SPEC.md) | 41 | lightmaps, 16-entry model palette, fog, brightness |
| Sound | [sound](sound/SPEC.md) | 43 | attenuation, voice stealing, 0.5 s duration padding |
| Non-strict functions | [semantic](semantic/AUDIT.md) | 44 functions | 8 can differ, all by float summation order |

[OpenBlood2 survey](openblood2-survey/SURVEY.md) maps the fork's subsystems to the reconstruction.

The specs agree that the fork's frame loop (timestep clamp, per-object update order, packet and callback
sequencing) is the single change with the most leverage.
