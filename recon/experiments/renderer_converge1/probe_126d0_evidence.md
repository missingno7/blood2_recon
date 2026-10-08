# Probe_126d0 raw-distance discriminator (read-only)

Scope: B2.1 `d3d.ren` RVA `0x126d0`, SDK24.2a RVA `0x13bd0`, B2.0 corroboration, current source `recon/renderer/d3d/d3d_model_shadow_helpers.cpp`. This is private evidence only. No search, candidate edit, canonical edit, or BuildPlane experiment was run.

## Condition and owner

The suspicion that the current source converts the float *value* to an integer is false. The source assigns `ours_ModelDistance` to the `float` arm of a union and compares the `long` arm. Only the literal threshold is cast to `long`; the stored float is re-read as its 32 raw bits.

Native B2.1 begins:

```
126d0  sub esp,34h
126d3  mov eax,[1005240Ch]
126d8  cmp eax,44BB8000h
126dd  jle 126e5h
```

SDK24.2a does the same at `13bd0`: `mov eax,[10048400h]`, `cmp eax,44BB8000h`, `jle`. The `jle` is signed. `44BB8000h` decodes as binary32 `1500.0f`; the compare itself is integer. A floating compare or `(long)ours_ModelDistance` would have different NaN/negative-bit behavior and would not describe these bytes.

B2 `0x1005240c` is the static float currently named `ours_ModelDistance` in the merged model source. Native model draw body `0x11230` computes the three object-position minus camera-position deltas from offsets `+0x38/+0x3c/+0x40`, squares and sums them on x87, passes the resulting double to `0x411b0` (whose normal path executes `fsqrt`), then stores the float result with `fstp dword ptr [0x1005240c]` at `0x11319`. SDK's corresponding model draw body `0x11250` stores the same value at `0x10048400` with `fstp` at `0x11332`. Thus each owner value is a float Euclidean distance; Probe treats its memory representation as a signed integer to implement the 1500-bit threshold.

## Caller and Probe behavior

B2 caller function `0x28444` directly calls Probe at `0x28531`. It passes (1) `[0x10052418] + 0x38` (current object's position), (2) a 16-byte-stride scratch point record, and (3) `0x100523a8 + 4*index` (a matrix-row pointer). SDK caller `0x26464` likewise calls `0x13bd0` at `0x26561`, passing current object `+0x38`, the point-record scratch slot, and a matrix-row address. In both native Probe bodies, only argument 1 (`[esp+0x38]` after the local frame) and argument 2 (`[esp+0x3c]`) are read; the third placeholder is ignored.

If the threshold allows work, B2 Probe takes x and z from the object position, forms y minus 3000, reads the world BSP pointer from `0x10052a64` and its root at `+0x44`, then calls segment query `0xc390`; it returns that query's nonzero result as 0/1. SDK follows the same path with its relocated globals and query target `0xdde0`.

B2.0 and B2.1 are byte-identical for the complete 128-byte mapped Probe range at `0x126d0` (SHA-256 `87263ec4034bf803b01bbd8ffa43614a0d2e633f098a1771b31ec63b6a7531f1`). The 112-byte native body hash is `cadeb04ca8400748fb1a0c4db3131d66bfd1a09c81f9b30b97946208a86e4b80`; SDK body hash is `192cfbbb97c25c0e7c1e8d901491d637b75a7a5e34152b5ec0e7c79b1577d61c`.

Current HOT context still reports Probe unproven: B2 first-eight exact, 104/112 differing bytes; SDK first-eight exact, 100/112 differing bytes. `BuildPlane_12740` remains accepted EXACT_MATCH in B2 and was not changed or searched. Current canonical source hash is `30f0b89edab8519f5a01067193966022f0d4988badce33952a270cece5c19f69`.

No source discriminator is warranted for this condition: the union already expresses native's raw-bit signed comparison. The source has an isolated structural mismatch, but no condition rewrite or spelling trial was run; BuildPlane was left untouched.
