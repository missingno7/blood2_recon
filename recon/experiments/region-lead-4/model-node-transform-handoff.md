# Node transform bounded reconstruction

Scope: private, static-read audit and ordinary C++ candidate for Client.exe `0x382f0` (1,621 B)
and Server.dll `0x14f57` (535 B). Candidate source is `node-transform-fragment.cpp`; Server
disassembly is `server-get-node-transform.asm`. No canonical source, manifest, provenance, accepted
state, other lane scratch, or binaries were edited. The binaries were only read by the existing PE
disassembly helper.

The Shogo-supported signature is nine arguments:
`void model_GetNodeTransform(Model *, ModelAnim *, ModelAnim *, unsigned long, unsigned long,
float, unsigned long, DMatrix *, DMatrix *)`. The body does not read its first Model pointer.
Client uses globals at `0x490e90`, `0x490e94`, and `0x490ea0` for the two frames and fraction;
Server uses corresponding DLL globals. These are the same OURS globals used by the `0x37870`
wrapper candidate.

Both images load `Anim+0x3c[nodeIndex]` for each animation. The selected A node's associated
`ModelNode+0x2e` flag bit 4 chooses an initial affine matrix from selected B node `+0x10..+0x24`
(three diagonal values and three translations); otherwise the accumulator is identity. Each loop
interpolates the two nodes' frame records (`AnimNode+0x28`, stride `0x1c`), converts the blended
quaternion to a matrix, adds the interpolated frame translation, and multiplies that pose by the
accumulator. It then advances both node pointers through `AnimNode+0x2c`, a parent pointer inferred
from the paired disassemblies. The final multiply is `out = instance * accumulator`.

When the current A node's associated model node has flag bit 4 and A/B animation-node pointers
differ, both key pointers are set to A's `frameA` record; the quaternion and translation are then
unchanged by interpolation. The branch is pointer-based, not an animation-id or model-node-id test.
This `+0x2c` parent walk is separate from `0x37940`'s child recursion through `AnimNode+0x30`.

All record and field names in the candidate are OURS. The behavior hypothesis is that the source
can call the existing `quat_Slerp`, `quat_ConvertToMatrix`, `Mat_Identity`, and `MatMul` routines
over the measured record layouts. Prediction: it should preserve node-path order, interpolation
inputs, and multiply order. Falsifiers include a search result with a different matrix multiply
orientation, parent walk, key selection, or shared-global usage. No search, compile, oracle run,
or promotion gate was performed; strict movement, first non-strict differences, winner, and gate
status are unmeasured. The designated lead owns integration and verification.

Candidate SHA-256: `7e198291559b80759de5c8f82b1ec327b098149918310a36376d4a3554f4ca47`.
