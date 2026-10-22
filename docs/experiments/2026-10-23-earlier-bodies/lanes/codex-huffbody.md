# Huffman.cpp — Client Decode and PopSmallest source order

Status: partial. The binary-guided Client decoder body is in the lane candidate, but the current source form does not match the 123-byte oracle body. No candidate became a new strict match.

## Inventory and identification

- Client.exe has `?Decode@Huffman@@QAEHPAXK0AAK@Z` at `0x27920`, between `Huffman::Encode` (`0x27800`) and `HBNode::HBNode` (`0x279a0`). It is the only unwritten source body in this Huffman range. The 123-byte disassembly reads the pad count from `pInput[0] & 7`, starts at bit 3, walks `m_Nodes[0]` until a leaf, emits each leaf value, stores the number of output bytes, and returns TRUE. It does not check input/output capacity or update the statistics fields. The Client `pc_UncompressPacket` source calls `Huffman::Decode`.
- Server.dll has no native Decode counterpart. The lane candidate gates both the API macro and body to `DE_CLIENT_COMPILE`; Server still emits no Decode body.
- Native link order is confirmed by extents: Client Save `0x27ab0` + 320 bytes ends at PopSmallest `0x27bf0`; Server Save `0xe715` + 228 bytes ends at PopSmallest `0xe7f9`. The source currently places PopSmallest before Begin. The native-order test moves its real definition after Save; it adds no filler or declarations.

## Candidate body

`Huffman.cpp` defines the existing `__HUFFMAN_DECODE_API__` only for `DE_CLIENT_COMPILE`, then defines Decode after Encode and before HBNode at the native position. The body is labelled OURS/BINARY_GUIDED because its statement spelling and local names are reconstructed from the Client disassembly, not recovered source. `orderlate.cpp` contains the same body with PopSmallest moved after Save for the order comparison.

## ctxwindows predictions, before compiler_kb try

| Source arrangement | Client FE next ID | PopSmallest start/window | Save start/window | b-first confined shifts |
|---|---:|---|---|---|
| Existing Pop-before-Begin, no Decode | 30906 | 30642 / [-1,+2] | 30762 / [0,+2] | +3 is clean when compensated before Save |
| Pop-after-Save, no Decode | 30906 | 30769 / [0,+3] | 30752 / [0,0] | +4 is clean; +3 is not |
| Existing Pop order plus candidate Decode | 30931 (+25) | 30667 / [-2,+1] | 30787 / [-1,+1] | nearest clean shifts -6 and +10; +3 is not |
| Pop-after-Save plus candidate Decode | 30931 (+25) | 30794 / [-1,+2] | 30777 / [0,0] | nearest clean shifts -5 and +11; +3 is not |

In the first arrangement, the captured baseline event is 1183; insertion +3 before Pop and compensation -3 before Save flips no Client strict comparison. Adding Decode shifts the target event index to 1358 because it adds earlier compiler events. These windows predict key decisions only; the compiler tries below supply the byte/peer checks.

## Compiler tries (`--peers`, local Huffman object scope)

- **Existing Pop order + Decode (`Huffman.cpp`):** Client Decode differs in 99 bytes and is not strict (prologue/stack slots/saved registers and register allocation differ). Client strict peers stay 17 → 17; Save remains exact. PopSmallest remains a one-byte mismatch at first differing byte `+0x21` (`[ecx+ebx]` native, `[ebx+ecx]` candidate). Server has no Decode body; PopSmallest is exact and Server peers remain 23 → 23.
- **Pop-after-Save alone (`orderlate-base.cpp`):** Client Save remains exact, strict peers 17 → 17, and PopSmallest remains one byte off at `+0x21`. Server PopSmallest remains exact and peers remain 23 → 23. The definition reorder alone is strict-safe in both images.
- **Pop-after-Save + Decode (`orderlate.cpp`):** Client Decode still differs in 99 bytes; Save is lost (strict peers 17 → 16), with two differing bytes beginning at Save offset `+0xc8` (`mov ecx,[esi]; add ecx,[edi]` native versus the operands reversed in the candidate). PopSmallest remains one byte off at `+0x21`. Server remains 23 → 23 strict with no Decode body.

Existing first non-strict facts remain: Client PopSmallest is one byte off at `+0x21`; Server HNode::Load remains 30 bytes off beginning at `+0x25`. No other strict loss occurred for the safe-layout candidate. These are compiler_kb object-local results, not whole-image search receipts.

## Handoff

- Best no-regression candidate: `candidates/codex-huffbody/Huffman.cpp`. It contains the binary-guided Client body and preserves existing strict peers, but it is not a strict winner: Decode remains non-strict and PopSmallest remains one byte off.
- `candidates/codex-huffbody/orderlate.cpp` and `orderlate-base.cpp` are bounded source-order experiments. The native order alone is safe; combining it with this Decode source form loses Client Save.
- No `search.py` run: the safe-layout candidate has no strict gain, while the native-order-plus-body candidate loses a strict peer. No promotion gate ran and nothing was published.
- Context claim receipt: `recon/results/20261022T220547126060Z-codex-huffbody-94a944a0d64b.json`.


## Round 2 - exact Client Decode and residual PopSmallest

### Evidence and candidate

- `python scripts/debug_sibling.py Decode` returned `0 Server.dll matches`; there is no mapped Windows debug body to copy. `analysis/sibling_symbols.json` maps the 123-byte Client locator at `0x27920` to a low-confidence Shogo Mac sibling at `0x609e0` (callee-position evidence). `python scripts/vc5phase.py maccalls Decode` reports the 148-byte Shogo Mac Decode calling `ReadNextToken` at `0x60a38`. This corroborates the bit-reader shape, but provides no source body. `analysis/sibling_names.json` has no Huffman/Decode match.
- A targeted scan of 2,634 source/text members in `gh_avp2_recon`, `gh_lt1_renderer`, `elite_forces_wwii`, the AVP2 source zip, and `ShogoSource.zip` found no `Huffman::Decode`, `Huffman::ReadNextToken`, or matching method body.
- `compiler_kb.py hints` reports `function not in object` for Decode in the canonical source. The initial binary-guided candidate had 99 differing bytes, with `stack_slot_differs` and `saved_regs_differ`; `--frame all` showed 6 native slots vs 7 candidate slots. The applicable rules were VC5-LOC-01..03 and VC5-RA-07/11/15: member reload vs cached state, live-value locals, scope slot reuse, callee-saved coloring, stack-home reference order, and per-block range priority.
- Winner: `round2-a.cpp`. It defines Decode under `DE_CLIENT_COMPILE` after Encode and before the HBNode family, with PopSmallest after Save in native order. The split `maxInBits` assignment/subtraction and a named extracted-bit local produce the observed register/slot flow. Client `try --frame all` now has 0 byte difference, 0 stack allocation on both sides, and all 6 native stack slots match.

### Strict and residual results

| Image/function | Before | After candidate/search | First remaining difference |
|---|---|---|---|
| Client Decode, 123 B | Not emitted | EXACT_MATCH; object peers 17 -> 18 | None |
| Client Save, 320 B | EXACT_MATCH | EXACT_MATCH; no strict peer lost | None |
| Client PopSmallest | 1 B non-strict | 1 B non-strict; no strict peer lost | mismatch byte `+0x21` (instruction starts `+0x1f`): native `mov ebp,[ecx+ebx]`, candidate `mov ebp,[ebx+ecx]` |
| Server Decode | Not emitted | Not emitted | No Server counterpart |
| Server PopSmallest, 78 B | EXACT_MATCH | EXACT_MATCH; peers 23 -> 23 | None |
| Server HNode::Load, 135 B | EXACT_MATCH | EXACT_MATCH; peers 23 -> 23 | None |
| Server generated helper `??_H@YGXPAXIHP6EX0@Z@Z` | NOT_LINKED | Unchanged; not a strict row | No emitted Server body |

The whole-module search result is `recon/results/20261022T222458158007Z-codex-huffbody-d12b876c34cc.json`: safe=true; Client gained one strict row, kept 17, lost 0; Server kept 23, lost 0; reference failures and structural mismatches are 0 in both images. Client has one unchanged non-strict residual, PopSmallest. Server has one unchanged `NOT_LINKED` helper row (`??_H@YGXPAXIHP6EX0@Z@Z`); `HNode::Load` is strict, confirmed by a direct Server `try` (0 differing bytes, 23 -> 23 peers). This corrects the Round 1 report's stale HNode::Load residual note.

### Candidate-specific ctxwindows

Capture `codex-huffbody-r2-exact` (Client FE next id 30932) reports PopSmallest start id 30795, window `[-2,+1]` (11/36 sensitive decisions), and Save start id 30778, window `[0,+2]` (8/8, EXACT_MATCH). The shifted target comparison is event 1349, structurally the same `nodes[i]->m_Count` vs `nodes[iSmallest]->m_Count` comparison as baseline event 1183. The b-first plan, inserted before PopSmallest and confined before the next strict function (`CMoArray::Insert`, id 30850), has nearest clean shifts `-6` and `+10`; `+3` is not a clean target shift. Save precedes PopSmallest in this source order and remains untouched by that plan.

No source-backed Decode difference remains to add at this point: the candidate matches all Decode bytes and the slot table, and the searched sibling/source seeds yielded no original local declarations. A hypothetical `+10` immediately before PopSmallest would flip the modeled target while leaving Save earlier and unchanged, but no genuine missing declaration there is evidenced. Adding IDs inside Decode would also shift Save, whose measured window is only `[0,+2]`; Decode spelling was not changed to tune PopSmallest.

### Round 2 disposition

- `round2-a.cpp` is the strict-gain winner for this round. Whole-module search is safe and regression-free; no promotion gate ran and nothing was published.
- Falsified: a local Shogo/AVP2/LT1 Decode body was not found, and the Round 1 expression form remained 99 bytes off. No source-backed `ReadNextToken` helper body was available, so no helper call was introduced. The +3 target shift is not supported by the current candidate capture. The exact candidate is the only Round 2 source variant compiled; it passed the target oracle and all-image search.
- Search receipt: `recon/results/20261022T222458158007Z-codex-huffbody-d12b876c34cc.json`.
- Round 2 context handoff receipt: `recon/results/20261022T222849898294Z-codex-huffbody-c53ec31ab3da.json`.
