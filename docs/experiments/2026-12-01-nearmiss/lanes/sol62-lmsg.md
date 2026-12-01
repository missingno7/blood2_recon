# LMessageImpl reader family

## Baseline and residue

`lmessage.obj` comes from `recon/engine/units/engine_avp2/lmessage.cpp`. Its pinned VC5 SP3 builds use `/O2` for Client.exe and `/O1` for Server.dll. Fresh `compiler_kb.py try --peers --lines 40` checks reproduce all 32 accepted Client rows and all 44 accepted Server rows. Server's seven readers and its 34-byte out-of-line reset helper are all `EXACT_MATCH`.

| Reader | Client RVA | Extent | First differing byte | First load, base and native destination order | Server RVA and exact extent |
|---|---:|---:|---:|---|---|
| `ReadByteFL` | `0x33940` | 176 B | `+0x89` | `+0x86`, `eax`, `dx → cx` | `0x12a6e`, 32 B |
| `ReadWordFL` | `0x339f0` | 176 B | `+0x8f` | `+0x8c`, `eax`, `dx → cx` | `0x12ab0`, 33 B |
| `ReadObjectFL` | `0x33dd0` | 64 B | `+0x1e` | `+0x1b`, `esi`, `cx → dx` | `0x12c07`, 36 B |
| `ReadVectorFL` | `0x33e10` | 416 B | `+0x174` | `+0x171`, `edi`, `ax → cx` | `0x12c2b`, 72 B |
| `ReadCompVectorFL` | `0x33fb0` | 64 B | `+0x1e` | `+0x1b`, `eax`, `dx → cx` | `0x12c73`, 30 B |
| `ReadCompPosFL` | `0x33ff0` | 96 B | `+0x31` | `+0x2e`, `eax`, `cx → dx` | `0x12c91`, 50 B |
| `ReadMessageFL` | `0x342a0` | 224 B | `+0xac` | `+0xa9`, `edi`, `cx → dx` | `0x12d3a`, 172 B |

The seven rows total 1,216 bytes of native extent and 28 differing unmasked bytes. Native loads `m_ReadWritePos` at `+0x38`, then `m_DataLen` at `+0x34`. The current object loads them in reverse order, using the same two destination registers in the same machine order. This changes two displacement bytes and switches the register encodings for `sub` and `test`. Both sides subtract read position from length and guard the reset with the same signed and flag checks. The extra NOPs in the textual diff are padding. `compiler_kb` labels the `ReadCompVectorFL` native call as `CPacket::ReadType` in its call-list summary. The instruction at RVA `0x33fbc` directly targets `0x2a160`, the accepted `ic_ReadCompressVector` RVA. The call-list summary is a naming artifact.

Server's `CheckAutoReset` at `0x12a8e` loads `m_DataLen` into `ecx` and then `m_ReadWritePos` into `edx`, branches past the reset if the signed result is positive or flag bit 0 is set, and stores `1` at `+0x38`. Client inlines the helper into 14 readers. Seven strict Client siblings use the length-first order emitted by the current source, so a uniform position-first rewrite would break those sites.

## Source evidence

Shogo Mac calls the same `MaybeResetRead(LMessageImpl*)` from each target. Its helper at `0x3f894` reloads the packet pointer at `[message+8]` before each of `NumBytesToRead`, `GetFlags`, and `ResetRead`. It checks signed `<= 0` and flag bit 0. Shogo Linux independently confirms all three member calls via relocation records at `0xa707a`, `0xa708f`, and `0xa70ad`, with the same repeated message-pointer loads. Both siblings corroborate `GetReadPos` and `IncReadPos` in `ReadHStringFL`, `GetLMessage` and `ResetRead` in `ReadMessageFL`, `GetData` in `WriteMessage`, and `ResetRead` in `ResetPos`. The Linux `GetReadPos` and `GetWritePos` call the byte-array `operator[]` with the word at `+0x38`.

The Windows Shogo 2.2 beta `/Od` sibling tool has no mapping for the seven Blood II virtual methods. Following the debug `NumBytesToRead` thunk at `0x2996` finds older cdecl packet readers, including the word reader at `0x2606f`. These take a packet handle on the stack, use a different packet layout and call a separate reset wrapper. They corroborate the signed length-minus-position and flag check. The body at `0x1d7e0` uses the promoted words directly, with length at `+0x08` and position at `+0x0c` in that build. The Windows debug evidence covers the older packet wrappers. The Mac/Linux evidence covers `LMessageImpl` itself.

The earlier full c2 sweeps explain why canonical count scans were inert. Caching the packet pointer and writing the reset member directly lets c2 reuse the read-position address between load and store. The two word loads acquire different comparison-key classes, which keep the length load first regardless of the symbol phase. The no-local accessor formulation permits the two loads to have the same class. The deciding key then depends on bit 3 of the inline pointer symbol ID, so the Client copies can differ from one another and from the Server helper. [Prior c2 trace and source analysis](../../docs/experiments/2026-10-31-campaign/lanes/sonnet-lmsg.txt)

A fresh canonical `ReadMessageFL` sweep forced 139 key comparisons in 142 diagnostic builds. Event `2115` at c2 `0x4058e1` compared the canonical mixed-class keys `0x01017efe` and `0x000100fd`. Changing the result from `-1` to `+1` reduced the target from 4 to 0 differing bytes. Across the object it changed only `ReadMessageFL`. The only other event that changed bytes worsened the target to 38. This confirms the same comparison mechanism for the nested-message reader in the untouched source. [Sweep](sweep-ReadMessageFL.txt) · [Key trace](keys-ReadMessageFL.json)

## Source tests

The hypotheses and falsifiers were recorded before compilation in [HYPOTHESES.md](HYPOTHESES.md). Every source trial used canonical scratch placement and object-wide `--peers` for both images.

| Candidate | Client strict and affected rows | Server strict |
|---|---|---|
| Current header, all confirmed accessor sites, retail definition order | 32 → 24. Gains `ReadMessageFL` (4 → 0 B). Loses six reader peers and three writer peers | 44 → 44 |
| Same TU with the Linux packet declaration-order overlay | 32 → 24 with the same gain and losses | 44 → 44 |
| Existing wrapper scope with only the five used accessors added | 32 → 26. Gains `ReadMessageFL` (4 → 0 B). Loses the same six reader peers and the byte `WriteType` copy | 44 → 44 |

All three trials lose `ReadCompRotationFL`, `ReadDWordFL`, `ReadFloatFL`, `ReadHStringFL`, `ReadRotationFL`, `ReadStringFL`, and the protected `CPacket::WriteType(DBYTE)` copy. Both full-interface variants also lose `WriteDWord` and `WriteHString`. `ReadByteFL` stays at 4 bytes, first at `+0x89`. The header order comes from consecutive strong Linux packet symbols. The measured outcome shows that putting those definitions in that order did not restore the affected code in this composition. [Accessor result](try-accessors.txt) · [Ordered-header result](try-ordered.txt) · [Narrow-interface result](try-narrow.txt)

At the narrow interface's unshifted build, the six remaining target readers each retain the same 4 bytes and first offset as the baseline table. `ReadHStringFL` moves from 0 to 4 differing bytes at `+0xcb` in the reset loads. The byte `WriteType` copy moves from 0 to 4 differing bytes at `+0x65`, `+0x69`, `+0x7c`, and `+0xd1`, each a base/index swap in an otherwise equivalent memory operand. [String reader diff](narrow-client-ReadHStringFL.json) · [Packet writer diff](narrow-client-WriteTypeByte.json)

## Why the measured phases cannot satisfy both images

The top-of-TU diagnostic scan of the current accessor TU covers `K=0..15`, one cycle of the observed read-pointer key bit. Client `ReadWordFL` is strict at `K=1..8` and `ReadCompPosFL` at `K=7..14`. Their joint window is `K=7..8`, already disjoint from the accepted Server helper's window of **`K=0..2` or `11..15`**. The seven Client targets are jointly strict only at **`K=8`**. Server's callers remain strict throughout. At `K=8` Client also loses its accepted `ReadRawFL`. `WriteHString` only closes at `K=12..15` in this range. `ReadHStringFL`, `WriteDWord`, and the byte `WriteType` copy fail to close anywhere in the scan. [Client scan](phase-client.txt) · [Server scan](phase-server.txt)

With the narrow interface, the 14 reader-site phase profiles and the Server helper range are the same. Client `WriteWord` is strict only at `K=0..7`, so it also regresses at the unique seven-reader phase. `ReadHStringFL` and the byte `WriteType` copy stay non-strict across that scan. [Narrow Client scan](phase-narrow-client.txt) · [Narrow Server scan](phase-narrow-server.txt)

The tested accessor source therefore needs more than a uniform declaration-count adjustment. The Server call boundary has a single required load order. The Client expansion sites need their own relative shifts, as well as compatible string-reader and packet-writer code generation. That is a constraint on the source forms and compiler context measured here. An evidence-backed change to the actual inline bodies or the module-dependent header context could change the constraint.

## Handoff

All source variants failed the local strict peer condition, so there is no winner or `safe` search receipt. `search.py` and the publication gate were not run. The verified baseline remains 32 strict rows in Client.exe and 44 in Server.dll, with seven 4-byte Client residues. The TU is compiled into these two images. The renderer and driver images had no target rows and no builds in this lane. Full-image vtable, relocation and linker protection would be checked by the existing gate for any future local peer winner.

Re-entry requires a genuine source or header change that alters the relative inline key phases or the protected writer operand order. The evidence rules out the cached helper's uniform phase fix and the measured uniform phase of both accessor interfaces. The retained lane files are reproducible negative examples.
