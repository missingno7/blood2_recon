# Blood II: The Chosen, reconstructed source

The source code of Blood II (Monolith Productions, 1998) and its LithTech 1 engine, in a form that compiles back into the original
machine code.

Monolith released the source of the game modules in 1999. The engine, the renderers and the sound drivers were never released. This
project reconstructs them function by function. A function counts as done only when the original compiler produces the same bytes as the
original program, and every address in it points to the right place.

The result covers Blood II and The Nightmare Levels: a readable source that shows how the game and its engine really worked, and that
builds the original programs again with the original compilers.

## What makes this reconstruction different

A decompiler turns a program into code that does the same thing. It does not give back the code somebody wrote: names, types and the shape
of the source are gone. A rewrite can be clean, but nothing shows that it still behaves like the original.

This project aims for both at once: **source that compiles to the original bytes and looks as much like Monolith's own source as the
evidence allows.** Two kinds of evidence make that possible.

**The original program is the judge.** We use the same compilers as Monolith did. Every function is compiled and compared with the shipped
program, instruction by instruction, including what each address points to. The compilers of 1998 are sensitive to how code is written: a
different type, a different order of statements or a missing inline function often changes the result. So an exact match does more than
prove the behaviour. It also rules out many wrong guesses about the source.

**The relatives fill in what the bytes cannot say.** Many different sources compile to the same bytes, and names leave no trace at all. But
Blood II did not come from nowhere. Its engine shares its ancestry with other LithTech games, and different relatives kept different pieces:

| Relative | What it kept |
|---|---|
| Blood II itself | The released game source and SDK headers, text inside the programs, other versions of the game |
| Shogo: Mobile Armor Division, same engine generation | Linux and Mac programs with function names and parameter types; a debug build whose assertions quote original expressions, with file names and line numbers |
| LithTech Jupiter and other later engines | Real source of the same functions, some years later |
| AVP2-Reconstructed | Another team's reconstruction of a later engine version |

We line these up function by function. Of 4,265 engine, renderer and driver functions compared so far, about 2,800 have a counterpart in a
relative with good evidence. A small example, the function that unloads a DLL:

```cpp
void bm_UnbindModule(__HBINDMODULE *hModule)
{
	WinBind *pBind = (WinBind*)hModule;

	if(pBind->m_Type == BINDTYPE_DLL)
		FreeLibrary(pBind->m_hInstance);

    free(pBind);
}
```

The name and the parameter type come from the symbols of the Mac and Linux versions of Shogo. The file name `bindmgr.cpp` and the variable
`pBind` come from an assertion in a Shogo debug build. Jupiter has a later version of the same function. The Blood II program decides
whether all of it fits: this source compiles to exactly its bytes.

A relative is only ever a clue. Blood II often differs from its relatives, and then Blood II is right. A few rules keep the result honest:

- A function counts only when the match is exact. "Nearly the same" is not done.
- No tricks: no original machine code pasted into the source, and new code that only serves to steer the compiler is not accepted. Nineteen older
  switches that choose a file's declarations are still there and are [listed](recon/knowledge/headers/context_switches.tsv). Assembly
  appears only where the original was most likely assembly too.
- A name we had to invent is marked as ours. We do not present a guess as original.
- Evidence and failed ideas are recorded, so that anyone can check or challenge a decision.

Some traces of the work are still visible. For example, a few structures are declared again in single files, because including the shared
header there changes the compiled code. Such places are marked.

This cannot recover Monolith's exact text. Lost comments stay lost, and where no relative kept a name, the original one is unknown. The aim is
the closest version that the surviving evidence supports. The method and its databases are described in
[docs/restoration/CAMPAIGN.md](docs/restoration/CAMPAIGN.md), and the sources we compare with in
[docs/restoration/source_inventory.md](docs/restoration/source_inventory.md).

## Status

- The game code matches the original 2.1 programs and the expansion completely.
- The engine, both renderers and the sound drivers are complete as source, and all of their own functions are proven identical.
- Work on names, types and readability continues. Every such change has to keep all matches.
- All programs link from this source. The linked `Client.exe`, `Server.dll` and both renderers run in the original game.

**What "identical" covers.** The comparison is made function by function: every instruction, and what every address in it points to. The game
modules are linked first, so there the finished program is what gets compared.

**The complete files.** The engine, renderer and driver files are not identical as a whole yet: the exact list and order of files that
Monolith gave to the linker is lost, and we recover it from the evidence step by step. A second comparison therefore looks at every byte of
the original file, including data, tables, padding and headers, and asks whether our linked program explains it:

| Original file | Bytes | Proven, derived or placed by one reference | Same content, other address | Explained |
|---|---:|---:|---:|---:|
| Client.exe | 622,740 | 427,214 | 126,449 | 88.9% |
| Server.dll | 340,216 | 261,633 | 77,789 | 99.8% |
| d3d.ren | 378,656 | 149,274 | 228,365 | 99.7% |
| soft.ren | 418,496 | 157,158 | 260,200 | 99.7% |
| softsnd.dll | 108,856 | 100,317 | 8,293 | 99.8% |
| ima.dll | 69,624 | 69,462 | 4 | 99.8% |

Most of the open bytes of `Client.exe` depend on one function: the linker keeps a copy of it that differs from the original in four bytes.
Details: [whole_image.md](docs/restoration/audits/whole_image.md) and [linked_programs.md](docs/restoration/audits/linked_programs.md).

<!-- progress:begin -->

| Part | Byte-identical (STRICT) | Functions | Bytes |
|---|---|---:|---:|
| LithTech engine client (Client.exe) | `██████████████████████████████` 100.0% | 2,291 / 2,291 | 422,165 / 422,165 |
| LithTech engine server (Server.dll) | `██████████████████████████████` 100.0% | 1,550 / 1,550 | 189,406 / 189,406 |
| Direct3D renderer (d3d.ren) | `██████████████████████████████` 100.0% | 562 / 562 | 262,387 / 262,387 |
| Software renderer (soft.ren) | `██████████████████████████████` 100.0% | 513 / 513 | 161,048 / 161,048 |
| Sound driver (softsnd.dll) | `██████████████████████████████` 100.0% | 187 / 187 | 19,952 / 19,952 |
| Interactive music driver (ima.dll) | `██████████████████████████████` 100.0% | 85 / 85 | 6,847 / 6,847 |
| Blood II 2.1 game code (CShell.dll, Object.lto, Blood2sv.exe) | `██████████████████████████████` 100.0% | — | 1,327,843 / 1,327,843 |
| Nightmare Levels game code (CShell.dll, Object.lto, B2NmSrv.exe) | `██████████████████████████████` 100.0% | — | 1,367,358 / 1,367,358 |
| **LithTech engine, renderers and drivers** | `██████████████████████████████` 100.0% | 5,188 / 5,188 | 1,061,805 / 1,061,805 |
| **Blood II 2.1 (engine + game code)** | `██████████████████████████████` 100.0% | — | 2,389,648 / 2,389,648 |

- Engine rows: strict extents from `recon/state/*.tsv` against the first-party native functions of the shipping 2.1 images (`scripts/engine_inventory.py`); identified CRT/MFC/DirectX/Intel math runtime code is excluded. A function counts when every byte of it is covered by strict rows.
- The compiler puts some small functions into several objects, and the linker keeps one copy. Any exact copy of ours counts. `python scripts/agent/discarded.py` shows where the kept copy is not the exact one. `recon/discarded_copies.tsv` lists our discarded copies that differ; they never count.
- Game code: strict bytes out of the first-party function bytes in the linked maps for each edition (`scripts/measure.py`). CRes is resource-only. CRT/MFC and other third-party objects are excluded.
- SDK 24.2a renderer oracles (comparison images, no native inventory): d3d.ren@sdk24.2a 348 strict functions, 230,400 bytes; soft.ren@sdk24.2a 255 strict functions, 122,480 bytes.
- Launcher and setup programs (Blood2.exe, Launch.dll, DE_Msg.dll, AutoRun.exe; 60,566 first-party bytes) are classified but not counted; GOALS.md reconstructs them only when their value justifies it.
- Linking runnable executables, first-party resources and gameplay validation are separate closure steps; `recon/state` lists the strict functions per image.

<!-- progress:end -->

To update the table, run `scripts/measure.py`, then `scripts/readme_progress.py`.

## What you need

This repository holds source code, tools and documentation. It does not contain game data, original programs or
compilers. The standalone servers build `GameSpyMgr.lib` from source. The released `GameSpyMgr.lib`
and `StdLith.lib` are kept as evidence.

| To do this | You need |
|---|---|
| Read or study the source | Nothing else |
| Build it | Windows, Python 3.11 or later with the packages in `requirements.txt`, and the compilers and SDKs in [docs/toolchain.md](docs/toolchain.md) |
| Run it | Also the data files of a legally obtained copy of Blood II |
| Compare it with the original programs | Also files from a legally obtained copy of Blood II 2.1 and its expansion in `assets/` ([list with hashes](docs/provenance.md#files-the-comparison-needs)) |

The compilers are Visual C++ 5.0 with Service Pack 3, and Intel C++ 3.0 for the renderers. The scripts look for them in `C:\tools`; set
`B2_TOOLS` to use another directory.

## Source tree

| Directory | Contents |
|---|---|
| [`src/engine`](src/engine) | The LithTech 1 engine: client, server, world, physics, models, networking, resources |
| [`src/renderer`](src/renderer) | The Direct3D renderer, the software renderer, and what they share |
| [`src/drivers`](src/drivers) | Sound and interactive music drivers |
| [`src/libraries`](src/libraries) | Monolith's shared libraries: containers, resource archives, menus |
| [`src/game`](src/game) | The released game code, with a few corrections that the original programs prove |
| [`recon`](recon) | What is compiled into which program, the list of proven functions, and the origin of every file |
| [`scripts`](scripts), [`tools`](tools) | Builds, comparison with the original programs, and research tools |

[docs/architecture.md](docs/architecture.md) describes the programs and how they talk to each other.

## Build

```
pip install -r requirements.txt
python scripts/build_all.py
```

This compiles and links the game into `build/game`. It reads no original game file. `python scripts/build_all.py Client.exe` builds one
program. The icon, cursor and bitmaps of `Client.exe` are artwork of the original game and not part of this repository.
`python scripts/link/pictures.py` takes them from your own copy; without them the program is linked without resources.

## Compare with the original

```
python scripts/inventory.py         # once: unpack the original game modules
python scripts/build_engine.py      # Client.exe and Server.dll functions
python scripts/build_renderer.py    # renderers
python scripts/build_drivers.py     # sound and music drivers
python scripts/measure.py           # game modules, linked and compared as whole files
```

Each build command compiles the source with the original compiler and compares every function with the original program.

To change the source, work on a copy and pass the result through the gate. `scripts/agent/promote.py` handles the engine, the renderers and
the drivers, and `scripts/gate.py` handles the game code. The gate makes three clean builds and refuses a change that loses a proven
function. [docs/WORKFLOW.md](docs/WORKFLOW.md) explains it.

## Documentation

[docs/README.md](docs/README.md) lists every page and says which ones are old records. The most useful ones:

| Topic | Page |
|---|---|
| Goals and rules of the project | [GOALS.md](docs/GOALS.md) |
| Structure of the source | [architecture.md](docs/architecture.md), [header_consolidation.md](docs/header_consolidation.md), [source_tree_migration.md](docs/source_tree_migration.md) |
| Game code and its corrections | [game_source.md](docs/game_source.md) |
| How the original game behaves, in detail | [docs/behaviour](docs/behaviour) |
| How the Direct3D renderer works | [renderer_closure.md](docs/renderer_closure.md) |
| Code generation of Visual C++ 5 and Intel C++ | [compiler_knowledge.md](docs/compiler_knowledge.md), [vc5_compiler_reference.md](docs/vc5_compiler_reference.md) |
| Faults of the original programs that the source keeps | [original_defects.md](recon/knowledge/original_defects.md) |
| Compilers and libraries of the original build | [toolchain.md](docs/toolchain.md) |

## How names and comments are marked

The original programs contain no source names for most of the code. Names come from released headers, related LithTech games with
debug symbols, and text inside the programs. Where no such evidence exists, the name is ours. Many such names have `Ours` or `ours_` in
them, or a comment says so. `recon/provenance.json` records where each file came from.

## Legal

Blood II: The Chosen and LithTech were created by Monolith Productions, and all rights belong to their respective owners. This is an
independent, free and non-commercial community project. It is not affiliated with or endorsed by the owners. It complements the original
game and needs a legally obtained copy.

Monolith published the game source in 1999 so that players could make modifications. Its licence contemplates free community
modifications, but it does not automatically allow redistribution. The source stays under Monolith's copyright and original terms, with
all notices intact.

The parts of this repository have different origins and terms:

- Reconstructed engine, renderers, libraries and drivers: GPL-2.0-or-later, because some files are adapted from LithTech Jupiter
- Tools, documentation and research data: MIT
- Released game code and headers: Monolith's terms in [EULA.txt](src/game/EULA.txt)

See [LICENSE](LICENSE), [NOTICE](NOTICE) and [docs/licensing.md](docs/licensing.md).

## Thanks

To Monolith Productions for the game and for releasing its source, and to the people behind
[AVP2-Reconstructed](https://github.com/lemiur/AVP2-Reconstructed), [OpenBlood2](https://github.com/demonixis/OpenBlood2),
[LithTech-1-Renderer](https://github.com/Five-Damned-Dollarz/LithTech-1-Renderer) and the archives that keep LithTech games and
sources available.
