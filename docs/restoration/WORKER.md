# Source restoration: guide for a worker

Every function of the engine, renderers and drivers already compiles to the original bytes. Your job is to make the source of one
region say what the original authors would have written: right names, right types, understood fields, natural expressions. A function
that matches can still be badly named, badly understood or written in an odd form.

## Your workspace

You work in a private copy; your brief names it. Write only there. `MAIN` below is the main checkout, also named in the brief. It and every
donor project are read-only. Do not commit, push or promote anything outside the workspace. Run commands from the workspace root:

```
python -B tools/restore/restore.py check               every unit that reaches a changed file, a few seconds; --functions lists what differs
python -B tools/restore/restore.py rename TABLE [PATH...]   whole-word renames, lines old|new|evidence; refuses a name that is taken
python -B tools/restore/restore.py isolate             keeps the largest part of your edits that loses nothing, takes the rest out
python -B tools/restore/combine.py add|single|solve    several justified edits that each lose something alone: which of them fit together
python -B tools/restore/headerfit.py UNIT counts|search   which numbers of declarations, which real headers keep a file of the engine exact
python -B tools/restore/restore.py save TEXT           check, then record the step; do this after every verified piece
```

If your sandbox blocks `save` (it writes to `.git`), leave the verified state in the files and keep a patch copy instead.

`check` must end with `RESULT OK`: no accepted function lost. Work in small saved steps. When a larger rewrite fails, do not drop it
whole. Try the parts: the full form, then the algorithm shape with the old declarations, then types and fields, then names, then
single renames, then a comment. `isolate` does the splitting for independent pieces.
A struct costs VC5 the same number of declarations whatever its members: complete a shortened view in place first (docs/vc5_phase_model.md, section 1).

The old Visual C++ 5 numbers every declaration of a unit and orders operands by hashes of names, so a rename or an added declaration can
change unrelated functions. That is expected: record it and go on. Never add a declaration, variable, cast or wrapper only to steer the
compiler. Never change behaviour, not even an obvious bug. No inline assembly, `volatile` or pragma may be added or moved.

## Start here

```
python -B MAIN/scripts/correspondence.py show NAME      the same function in Shogo, Jupiter and AVP2-Reconstructed, with the evidence for the pair
python -B MAIN/scripts/correspondence.py source NAME    prints the related source functions
python -B MAIN/tools/restore/asserts.py REGEX           assertions of debug builds: original member, local and constant names, file and line
python -B MAIN/scripts/type_layouts.py show TYPE        every view of a native type in our source, member by member, with exact offsets
python -B MAIN/scripts/type_layouts.py gaps [TYPE]      fields that one view names and another leaves unknown or names otherwise
python -B MAIN/tools/restore/words.py .                 at the end: where each new and removed name comes from, original comments lost
```

Fix what `words.py` shows before you finish: a removed name that Jupiter, Shogo or Blood II has is original and goes back unless the
replacement has better evidence, and a removed original comment always goes back (put your explanation on a new line after it).

## Evidence, best first

1. **Blood II itself**: strings in the programs, the released SDK headers (`src/engine/public`), the released game source (`src/game`).
2. **Original symbols of Shogo**, the same engine a few months later: `asserts.py` first (it has members and locals, the symbols do not), then
   `python -B MAIN/tools/restore/shogo.py server|glx|soft --find REGEX` and `... server NAME` (Linux: names, parameter
   types, calls, constants); `python -B MAIN/scripts/vc5phase.py maccalls NAME` (Mac);
   `python -B MAIN/scripts/debug_sibling.py NAME` (unoptimised debug server: statement order, locals, macros);
   `python -B tools/restore/odcompare.py try FILE.cpp` compiles our file without optimization too and shows which statements differ from the
   debug server, or with `--program softsnd.dll|ima.dll` from the debug drivers. Adopt the complete original form of a unit at once: single
   changes can lose a match that all of them together keep.
3. **Released later engine source**: Jupiter in `MAIN/assets/external/gh_jupiter` and `jupiter_jsj2008`.
4. **AVP2-Reconstructed** (`MAIN/assets/external/gh_avp2_recon_2026-12-22`, `src` and `include`): a reconstruction of
   the 2001 engine, not original source. Its names may be its authors' inventions unless Jupiter or Shogo has them too. Say which.
5. **Use inside our own tree**: who writes, reads, initialises, saves and frees the field. Other files often know a field that yours
   does not, and the renderers know what the engine sends them.

Later engines changed things. Confirm the meaning in our own code before taking a name, and do not import later features, arguments or
fields. Never invent a name and present it as original: an invented macro, constant, type or function gets `OURS` in its comment. An inferred name should be plain and descriptive; keep the prefix `ours_` only
where the meaning itself is unknown. A misleading name is worse than an honest unknown one, so also question names that look fine.

Do not use the leaked Johnson / Sudden Attack text as a source of code.

## What to look for

Function, parameter, local, member, global and type names; duplicate or partial views of one native structure; opaque byte arrays whose
content is known elsewhere; casts and offset arithmetic that a real member replaces; magic numbers that are an enum, flag or named
constant; expressions that are a known engine macro or inline; loops, conditions and temporaries bent into odd forms during matching;
comments that are outdated, wrong or only about the reconstruction. Short names, plain zeros and real padding are not defects.

Comments: say what the code does or why, in a line or two, only where it helps. Remove remarks about matching, registers and
experiments when they no longer serve a reader; keep licence headers, addresses of functions (`Server.dll 0x17bf9`) and warnings that a
strange form is needed for the match. Keep line endings as they are (many files are CRLF): edit with tools that preserve bytes.

## What to hand back

`findings.tsv` in the workspace root, tab-separated, one row per finding, also for what you could not apply:

`kind  where  old  new  class  confidence  status  evidence`

- kind: function, method, type, member, parameter, local, global, constant, macro, shape, view, comment, behaviour
- where: `file` or `file::function`; for members `Type+0xNN`
- class: `B2` original Blood II evidence, `SHOGO` original symbol, `JUPITER` released later source, `AVP2R` reconstructed later source,
  `USE` inferred from use
- confidence: high, medium, low
- status: APPLIED_STRICT, APPLIED_PARTIAL, BLOCKED_CODEGEN, BLOCKED_LAYOUT, BLOCKED_CONTEXT, VERSION_DIVERGENCE, METADATA_ONLY, UNRESOLVED
- evidence: one sentence with file and line, symbol or address, that another person can check

Your final answer, at most 25 lines: what improved, counts per status, the three most valuable findings, anything you doubt, what is left
in the region and why, and the last `check` line. Finish the region: go through every file and function of it, not only easy names.
