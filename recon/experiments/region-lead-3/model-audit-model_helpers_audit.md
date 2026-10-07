# Private model helper audit — Client.exe

This is a source-completeness candidate, not a byte-matching result. Static PE disassembly only; no binary execution, compile, or verifier run. Candidate bodies are in `model_helpers_fragment.cpp`.

## Ownership and ancestry

The four Client functions form one contiguous model cluster at RVA `0x38950..0x38c1b`: string interning, animation-record lookup, animation-record cleanup, and command-string parsing. `model_construct.cpp` already owns related model routines and identifies its original TU as `model*.cpp` with the exact name uncertain. AVP2-Reconstructed `src/model/model.cpp` is a plausible first-party lineage for `ModelStringList::AddString`, `ModelAnim::Term`, and `Model::ParseCommandString`; those are semantic ancestors, not layout donors. AVP2 parser commands differ from the LT1 target, so the candidate uses the five literal target keys observed in Client.exe.

The target's +0xf4/+0xf8 array/count pair is `ModelAnim_t` (same offsets already represented by `Model_t::m_Anims/m_nAnims` in `impl_common.cpp`), not ChildInfo. Its records are contiguous at stride `0x74`, and their first pointer is compared as a name. The source file's existing `ModelInit` labels +0x14 as a zero-initialized unknown and +0xd4 as padding; target code later uses those offsets as string-allocation accounting and list head. Both are zeroed by the constructor before use, but the local view does not describe that lifecycle. Keep the helper offsets in function-local views until the model owner reconciles/renames these fields. The target model command string is at +0xd0.

## Client evidence and signatures

| RVA / bytes | Candidate native signature | Direct observations |
|---|---|---|
| `0x38950 / 172` | `char *model_AddToStringList(Model *, char *)` (Shogo name) | `Model+0x14` += `strlen(s)+8`; list head `Model+0xd4`; each node has next at `+0`, string at `+4`; exact case-sensitive string equality; prepends allocation from `dalloc` (VA `0x41c640`); returns stored string. |
| `0x38a00 / 101` | `ModelAnim_t *model_FindAnimationRecord(Model *, char *)` (OURS helper name) | array pointer `Model+0xf4`, count `+0xf8`, ModelAnim records contiguous at stride `0x74`; first pointer is compared to query via case-insensitive call VA `0x476890`; returns matching record address or null. |
| `0x38a70 / 88` | `void model_TermAnimationRecord(ModelAnim_t *)` (OURS helper name) | frees/zeros record fields `+0x34`, `+0x14`, `+0x3c`, in that order, via `dfree` VA `0x41c6f0`; calls strict `model_ReleaseNodeTreeStorage(record+0x40)` at VA `0x437400`. Record extent is `0x74`. |
| `0x38ad0 / 331` | `void model_ParseCommandString(Model *)` (Shogo name) | command string `Model+0xd0`; local parse state is 0x9e0 bytes: command pointer, arg count, 30 arg pointers, 0x960-byte token buffer. Calls `cp_Parse` VA `0x415b40`; only exactly two arguments are handled; case-insensitive keys and `atof` VA `0x46cba0` writes floats at `+0xb4,+0xb8,+0xbc,+0xc0,+0xd8`. A false parser return still processes the current final command, then exits. |

The parser's literal keys, read directly from Client.exe at VAs pushed by the function, are `LODSTARTDIST`, `LODINCREMENT`, `LODMAXDIST`, `MIPMAPDISTADD`, and `DrawIndexedDist` in the field order above. This is corroborated by the existing constructor defaults: `200.0`, `7.0`, bit pattern `0x48435000` (= `200000.0f`), `0.0`, and `500.0f` respectively. In strict `conparse.cpp`, `cp_Parse` is `BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)`; the Client call pushes exactly those arguments in reverse cdecl order, using local offsets command `+0`, count `+4`, pointer array `+8` (30 entries), and buffer `+0x80` (size `0x960`).

Server.dll has parallel bodies at `0x1516e/98`, `0x151d0/74`, `0x1521a/71`, and `0x15261/274`; its parser uses the same five keys and fields, and calls strict `cp_Parse` at VA `0x10004691`. The source candidate is not claimed strict for either image.

## Confidence and integration cautions

Directly observed: offsets, ModelAnim record stride, literal strings, call targets/order, branches, and loop semantics. Inferred: names/types for the two animation-record helpers and semantic labels beyond the referenced fields. Use the existing global `Model` typedef (`struct Model_t`), `ModelAnim_t` tag, and `ModelNodeStorageView` declaration in any integration so C++ decorations remain compatible. This audit did not compile or run the fragment, and it makes no strict-match claim.
