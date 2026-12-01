# LMessageImpl reader family

## Coordinator follow-up on VC5 SP3 key costs

| Rule field | Finding |
|---|---|
| ID | `LMSG-K1` · VC5 SP3 integer expression ordering at `0x4058e1` |
| Statement | The high half is `(expression_rank << 8) | reference_leaf_count`. It describes the expression c2 is comparing. The leaves here are one named packet pointer or one materialized address, with rank 0 and count 1. The immediate displacement contributes 0. For the ordinary operator path, c2 starts at the first child rank `r` and sets `r = child_rank + 1` when a following child has `child_rank >= r`. It also sums the child count bytes. The two rank-0 operands of the explicit address ADD give `(rank,count) = (1,1)`. A one-child word conversion inherits the pair. A word load with an expandable base inherits the address definition's key; the same load through a definition-free address has `(0,1)`. |
| Evidence | Read-only micro replay found the key stores at `0x405201` and `0x407284`, and the inherited address-key stores at `0x405278` and `0x4072e1`. The leaf and operator branches in `0x405301` pack the two bytes. `0x4053bf` supplies the low hash. At `0x408d58` the comparator reads the packed values and compares them unsigned. At the integer caller, a positive result takes the swap branch. Both member loads are present. The disappearing expression is the address ADD under the position load. |
| Controls | Client `ReadRawFL`, `ReadFloatFL`, `ReadDWordFL`, `ReadCompRotationFL`, and Server `CheckAutoReset` are already exact and show the same late high pair. In isolated `/O2` controls, `Available` keeps two expanded addresses. `ResetPosition` changes the late pair to `0101/0001`; storing through the length address instead in `SetLength` changes it to `0001/0101` and reverses the order. The three controls are detached from candidate source. |
| Holdouts | Strict Server `OnSoundUpdatePacket` and `CNetMgr::CheckUnguaranteedInternal` independently exhibit both symmetric cases, `0101/0101` when the two field addresses are expanded and `0001/0001` when both are materialized. Both holdouts reproduce the captured COFF apart from its timestamp. The additional Client `CheckUnguaranteedInternal` key trace agrees in both cases. Its native RVA is unavailable to the allocator observer. The model reproduced 106 packed keys from 53 recorded word-load comparisons, including both optimization profiles and these holdouts. |
| Scope | The recurrence and load special cases above cover the measured ordinary integer operand trees. Other node classes, rank modifiers and weighted register-allocation costs are outside this rule. |

[Pre-registered hypotheses](COST-HYPOTHESES.md) · [Key-builder disassembly](c2-key-builder.txt) · [Observed key stores](cost-key-builder.json) · [Comparison and allocator census](cost-key-summary.json)

At canonical Client `ReadByteFL` event 158, length has high `0x0101`, with low `0x7d48 ^ 0x34 ^ 0x141 ^ 0x135 = 0x7d08`. Position has high `0x0001`, with low `0xc2 ^ 0x122 ^ 0x135 = 0x00d5`, where `0xc2` is the definition-free address live-range key. The earlier event 99 still has both address definitions. c2's first allocator cost pass starts after event 168. It independently counts four reads of pooled literal `1` and computes its priority as `-5`. That is a different web and a later pass. Object, CompVector and CompPos have two reads of that literal. Byte and Word have four, Vector has eight in its first pass, and the Message loop reaches block weight 4. All seven have the same late expression-key high pair regardless. [Byte allocator trace](cost-client-ReadByteFL.json) · [Byte register trace](registers-client-ReadByteFL.json) · [Pass timing](cost-key-writes.json)

| Client reader | Earlier equal-high event | Late event and packed keys, length / position | Unmasked bytes |
|---|---:|---|---:|
| `ReadByteFL` | 99 | 158 · `01017d08 / 000100d5` | 4 |
| `ReadWordFL` | 245 | 304 · `01017d26 / 000100a9` | 4 |
| `ReadObjectFL` | 962 | 993 · `01017d98 / 00010098` | 4 |
| `ReadVectorFL` | 1210 | 1339 · `01017e63 / 00010143` | 4 |
| `ReadCompVectorFL` | 1367 | 1394 · `01017e6e / 00010090` | 4 |
| `ReadCompPosFL` | 1431 | 1464 · `01017e74 / 0001009c` | 4 |
| `ReadMessageFL` | 2043 | 2115 · `01017efe / 000100fd` | 4 |

Each of the seven strict Server readers has zero word-load comparisons at this site because it calls the shared helper out of line. Server `CheckAutoReset` has event 46 with `01017b0d / 01017b01` and event 73 with `01017b0d / 00010090`. Both select length first, which is native there. The read-only `costs` and `registers` checks reproduced the captured COFF apart from its timestamp on the seven readers in both images, the Server helper, and the strict Client controls. [Server helper key trace](cost-server-keys-CheckAutoReset.json)

The source property is reuse of the address between the count load and the reset store when both use the same cached packet receiver. Scoping that receiver inside the exhaustion branch or fetching the packet separately for the guards and reset keeps two expanded addresses. This removes the `0x100` rank gap. The comparison then uses the real inline-site symbol hash, so equal costs by themselves still permit either order. The S1 branch scope and S2 early guards flip Client `ReadByteFL` at their ordinary source phases without an injected `+8` shift. A uniform cost-dominant reversal would also flip strict length-first readers. The isolated `SetLength` control demonstrates such a reversal and would change the message operation if substituted for the actual reset.

| Source family | Late Client Byte keys, length / position | Late Server helper keys, length / position |
|---|---|---|
| S1 | Event 160 · `01017d07 / 01017d0b` · position first | Event 75 · `01017d75 / 01017d79` · position first |
| S2 | Event 163 · `01017d06 / 01017d0a` · position first | Event 78 · `01017d74 / 01017d78` · position first |
| S3 | Event 162 · `01017dc9 / 01017dc5` · length first | Event 79 · `01017d3a / 01017d36` · length first |
| S4 | Event 162 · `01017d0f / 01017d03` · length first | Event 79 · `01017d00 / 01017d0c` · position first |

All four variants remove the high-half difference at the sampled Client and Server sites. S4's keys were captured with both overlays at their canonical scratch paths. The final signs explain why changing those costs does not by itself satisfy both images. [S4 Client trace](cost-branch-accessors-narrow-client-keys-ReadByteFL.json) · [S4 Server trace](cost-branch-accessors-narrow-server-keys-CheckAutoReset.json)

| Source family | Client `--peers` | Client `ReadRawFL` | Server `--peers` |
|---|---|---|---|
| S1 · packet local scoped to exhausted branch | 32 → 32, gains 6 and loses 6. Byte 4 → 0 B. | Strict | 44 → 43, loses helper |
| S2 · separate early-exit guards | 32 → 29, gains 3 and loses 6. Byte 4 → 0 B. | Lost | 44 → 43, loses helper |
| S3 · S1 with sibling accessors and complete member guard | 32 → 24, gains 0 and loses 8. Byte stays 4 B. | Strict | 44 → 44 |
| S4 · S1 with the two used sibling accessors under the existing LMessage guard | 32 → 33, gains 6 and loses 5. Byte stays 4 B. | Lost | 44 → 43, loses helper |

S1 gains Byte, Word, Object, Vector, CompPos, and Message. Its losses are DWord, Float, HString, String, WriteDWord, and the byte `WriteType` copy. Its CompVector still differs by 4 bytes from `+0x1e`. S4 gains Word, Object, Vector, CompVector, CompPos, and Message. It loses HString, Raw, WriteByte, WriteDWord, and the byte `WriteType` copy. The lost Server helper in S1, S2, and S4 differs by 4 bytes from `+0x0a`, the inverse field-load ordering. The other failures are in the linked peer records. [S1](cost-peer-branch-local.json) · [S2](cost-peer-early-guards.json) · [S3](cost-peer-branch-accessors.json) · [S4](cost-peer-branch-accessors-narrow.json)

Every source variant failed at least one protection. Zero `search.py` runs and no winner. The accepted totals are 32 Client and 44 Server rows. The other six images have no rows for this TU. Re-entry requires evidence for a genuine source form that produces the required per-reader expression order and preserves the strict writer operands and Server helper at the same time.

## H-PERREADER

**Falsified for the tested shared source.** Copying S1's exhausted-branch reset into the selected readers preserved every existing Client match, but replaced the native out-of-line reset call in every edited Server reader. The shared `CheckAutoReset` stayed exact. The generator checked the source bytes of the helper and all non-target functions, and the repository's line-ending check passed. The copied branch is active code. `ReadObjectFL` retains the success guard. `ReadMessageFL` retains the null early return and uses `pSourcePacket` inside the branch to distinguish the source from the destination smart pointer. [Precompile hypotheses](PERREADER-HYPOTHESES.md) · [Candidate generator](make_perreader.py)

| Trial | Client strict | Client gains | Server strict | Server losses |
|---|---:|---|---:|---|
| Six bodies | 32 → 34 | `ReadWordFL`, `ReadObjectFL` | 44 → 38 | Exactly the six edited readers |
| CompVector alone | 32 → 32 | None | 44 → 43 | `ReadCompVectorFL` |
| Seven bodies | 32 → 35 | `ReadWordFL`, `ReadObjectFL`, `ReadCompVectorFL` | 44 → 37 | Exactly the seven edited readers |

Client `ReadRawFL` stays exact in every trial. All three are local peer-check rejections, so no `search.py` run was made and there is no winner. [Six-body peers](perreader-six-peers.json) · [CompVector peers](perreader-compvector-peers.json) · [Seven-body peers](perreader-seven-peers.json)

| Edited reader | Client in independent trial, difference count / first offset | Server in independent trial, difference count / first offset | Native Server call to `0x12a8e` |
|---|---|---|---:|
| Byte | 4 / `+0x89` | 36 / `+0x11` | `+0x14` |
| Word | 0, strict | 38 / `+0x11` | `+0x15` |
| Object | 0, strict | 47 / `+0x03` | `+0x17` |
| Vector | 4 / `+0x174` | 36 / `+0x3a` | `+0x3b` |
| CompPos | 4 / `+0x31` | 39 / `+0x21` | `+0x25` |
| Message | 4 / `+0xac` | 55 / `+0x50` | `+0x91` |
| CompVector alone | 4 / `+0x1e` | 37 / `+0x0f` | `+0x12` |

Read-only inspection verified the direct call target in all seven native Server bodies. Shogo Mac also calls `MaybeResetRead` in all seven. The Shogo 2.2 beta `/Od` tool has no mapping for the target virtual reader. The older `0x2602a` cdecl packet reader does contain an active local length and flag check followed by a reset call, so local guards have a precedent in that earlier interface. The direct calls in the two relevant sibling and retail bodies give positive evidence for the shared boundary in this family. [Native call and byte measurements](perreader-capture-summary.json) · [Shogo Mac call lists](perreader-mac-calls.txt) · [Shogo Windows debug evidence](perreader-windows-debug.txt)

Directly writing S1's branch removes the cost asymmetry in the tested Client bodies, but changes the low hashes. In S1's shared inline expansion, the late Byte comparison used `01017d07 / 01017d0b` and selected position first. The body-only version used `01017d18 / 01017d14` and selected length first. All six body-only comparisons had high halves `0101/0101`. Word and Object were the only two whose final low hashes selected position first. The original shared inline context was therefore part of S1's six-gain result. [Client key traces and comparisons](perreader-capture-summary.json)

CompVector's own source is byte-identical across its two edited trials. Its late pair changes from `01017e6f / 01017e63` alone to `01017e75 / 01017e79` with the six other edited readers. The cost stays equal and the changed low hashes move CompVector from 4 differing bytes to strict. In the combined trial the other six readers' Client and Server difference counts and first offsets are the same as in the table. [Combined trace](perreader-capture-summary.json)

## Initial lane report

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
