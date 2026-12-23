# Ideas for later runtime tests

Runtime tests stay small while the source is being restored: the proofs compare the programs themselves. These ideas wait for the time when the
source is changed on purpose. The original game is always the control: run it twice first, because two runs of the original already differ in timing.

| Idea | What it would show | What exists already |
|---|---|---|
| Record the player's input and the frame times, and play them back | The same input gives the same game | `scripts/renderer_trace_run.py` starts the game, sends keys and reads the scene |
| Compare the state of all objects after each server tick | The first tick at which two builds differ | The scene comparison of `scripts/renderer_trace.py diff`: objects by type, camera, calls of the renderer |
| Compare saved games byte by byte, with the unused bytes masked | Object state, links, strings and sound tracks survive | Saves of the original load in ours and the reverse |
| Run the vector, matrix, rotation and compression functions of the original and of ours on the same numbers | Rounding and x87 precision | [portability.md](../portability.md) lists the places that depend on them |
| Record the packets between client and server, and play them to the other build | The network format | `CPacket` and the packet identifiers in `packet.h` are fully named |
| Compare finished pictures from fixed camera places | Lighting, textures, sorting | The picture code of the renderer trace |
| Load every level of both editions once | World loading, object classes, missing files | The dedicated server loads a level without a player |

Two things to know when comparing by hand: keep the frame rate at 60, since the game runs too fast above 100 frames per second, and start the software
renderer with `-config defaults.cfg`. With settings saved by Direct3D the original program also crashes in software mode.
