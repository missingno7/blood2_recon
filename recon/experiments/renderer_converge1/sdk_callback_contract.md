# SDK model dispatcher callback contract

Read-only binary audit for the merged candidate `candidates/renderer-converge-1/model-cluster/d3d_model_core.cpp` (SHA-256 `76d90cacac98fac6ed656e17d8209103c1b0f4100064ee14aca64dcaf51d1c56`). The code below was inspected through `scripts/deltaclass.py`'s PE disassembler and `x86disc.PEImg`; no oracle was executed or modified.

The SDK shadow-finalize wrapper at RVA `0x10d30` is 36 bytes (SHA-256 `1cffbe2543521aef28018e6a41739daeddafe89be030f93c5d7751e1bda5da1f`). It reserves `0x1c` bytes, forms addresses at its stack offsets `+0x0c`, `+0x10`, and `+0x14`, pushes those three addresses, and calls `0x10d60`. It does not initialize the addressed slots before the call. Their source-level meanings are unknown.

The SDK dispatcher at RVA `0x10d60` is 1,254 bytes and ends with `ret` at offset `0x4e5` (SHA-256 `948c7f9762f507fa9dc856e20cda22bbde8e268eb2f27090974c1eb7aababb61`). The full body contains no reads of `[ebp+8]`, `[ebp+0x0c]`, or `[ebp+0x10]`, and no ESP-relative argument reads. Its only `EBP +` address expressions are indexed locals of the form `[ebp + index*4 - 0xcc]`, used for the local palette array; the effective offsets are negative. It does not load any of the three pointer arguments or write through them. Its only call instruction is a direct fixed call to RVA `0x34d30`; there are no indirect `call reg` or `call [mem]` instructions. Thus the native SDK dispatcher ignores all three incoming pointer values in the inspected body. That proves their non-use, but not why the wrapper passes them or what the local slots were intended to represent.

The B2 boundary is different. B2 `Finalize` at RVA `0x11210` is 25 bytes (SHA-256 `0f41c735b9b030eb6e5806b99aae7f31c351721a1c182354ea39e44ca804d372`) and sets `EAX=0x10005200`, `EDX=0x10010c50`, and `ECX=0x10005200`, then calls the private dispatcher at `0x10e7c` directly. It bypasses the 12-byte public stack adapter at `0x10e70` (SHA-256 `a0b9ccad610b75101342e5a827247334ead1d6141d6a46f2b69ef39f2f5b0a86`), whose three instructions load `[esp+4]`, `[esp+8]`, and `[esp+0x0c]` into `EAX`, `EDX`, and `ECX` before falling through to `0x10e7c`. The private B2 dispatcher is 915 bytes (SHA-256 `05dbc35ccd5934d35474ffc093662d0869b4cc5b4d4defe63416007c4f82ab9f`); it has a fixed direct helper call at body offset `0x37` and five `call eax` sites at offsets `0x163`, `0x1ba`, `0x218`, `0x2fa`, and `0x358`. Register flow confirms that the saved incoming EAX value is called once at `+0x163`, the saved EDX value at `+0x1ba` and `+0x2fa`, and the saved ECX value at `+0x218` and `+0x358`. The candidate's `begin`, `transform`, and `vertex` callback role labels follow this flow; original source names remain unknown.

B2's first and third callback values, RVA `0x5200`, point to a one-byte `ret` function (SHA-256 `ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`). This supports an empty callback at those two B2 positions for this finalizer. It says nothing about SDK callback policy: the SDK wrapper passes addresses of local slots, not callback function values, and the SDK dispatcher makes no indirect callback calls.

For source reconstruction, the proven contracts are per-image. The B2 callback dispatcher can retain its B2 evidence and the SDK `0x10d60` body should remain a separate, binary-guided SDK path. The SDK disassembly does not prove a shared generic callback signature, nor does it prove that ignored wrapper arguments are intentional placeholders. Do not infer SDK behavior from the B2 logical callback implementation merely because that implementation compiles with the SDK flags. The fixed helper at SDK RVA `0x34d30` and the meanings of the wrapper's three stack slots remain unresolved.

No AVP2 ModelRender ancestry is claimed here. The SDK dispatcher has no callback indirection to anchor such a comparison; a sibling-source claim would need direct code or data alignment first.

Oracle references used:

- B2: `D:\Prog\blood2_recon\assets\b2.1\d3d.ren`
- SDK 24.2a: `D:\Prog\blood2_recon\build\engine_evidence\ltsdk242\data\core\d3d.ren`

Function hashes above cover the stated RVA byte ranges, not whole-image hashes. No search, codegen sweep, source mutation, or promotion was run.
