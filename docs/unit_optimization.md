# Source files compiled without optimization

Most of the engine was compiled with `/O2` (Client.exe) or `/O1` (Server.dll). Two source files switch optimization off themselves. This page is
the evidence for their records in `recon/syntax_evidence.json`.

## What the programs show

Without optimization, or with only `a` and `s`, Visual C++ 5 gives every function a frame pointer (`push ebp; mov ebp, esp`), however small it is.
With `/O2` it does so for almost none.

| Source file | Server.dll | Client.exe | For comparison |
|---|---|---|---|
| `LocalDriver.cpp` | 16 of 16 functions | 16 of 16 | `NetMgr.cpp`, the file next to it: 29 of 82 and 0 of 72 |
| `FullIntersectLine.cpp` | 10 of 10 | 10 of 10 | |

Compiler-made destructor helpers and template copies are not counted. Small functions without their own code are listed in the records.

## LocalDriver.cpp

- `CLocalDriver::Init` only returns a constant, and still has a frame in both programs.
- One function in the object is optimized: the template function `CMoArray::GetArray` (Server.dll 0x1375f, three bytes), which comes from a header.
  A compiler option for the file (`/Od`) would have covered it and would have stopped inline expansion, but the constructor and the destructor of
  `CBaseDriver` are expanded in place. So the setting stood in the file, after the headers: `#pragma optimize("", off)`.
- AVP2-Reconstructed found the same for this file in the engine of 2001: "built without optimization (frame pointers, int3 padding)".
- The pragma line itself has not survived in any source we have. Its text is our reconstruction, its effect is proven.

## FullIntersectLine.cpp

The released later source (Jupiter, `runtime/world/src/fullintersectline.cpp`) has both pragmas and the reason: "For some reason we can't use certain
optimizations in this module or else the raycasting is all screwed up."

## The rule of the gate

A setting that covers every function of a source file is an `optimize-unit`. The gate accepts it only with a reviewed record for exactly this file, its
programs and its compiler flags. It reads the original programs and refuses the record when any covered function lacks the frame pointer, when the
list of functions differs, or when the control functions of other files have one too. So a pragma that only makes one function match is refused.
The comparison of code and relocations is the same as for every other file. `python scripts/agent/optimize_evidence.py SOURCE` measures the evidence.
