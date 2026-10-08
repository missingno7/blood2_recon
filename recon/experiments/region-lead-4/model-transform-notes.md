# 0x37940 animation transform fragment

Scope is the recursive transform helper only: Client.exe `0x37940` (2,443 bytes), with read-only Server.dll dual oracle `0x14baf` (657 bytes). This is a private ordinary-source hypothesis; no binary was executed, no search/build/gate was run, and no strict result is claimed.

## Prototype and measured views

Invented source spelling for integration:

```cpp
DMatrix *ours_InterpolateAnimNodesRecursive(
    ours_AnimNode34 *nodeA,
    ours_AnimNode34 *nodeB,
    DMatrix *parentMatrix,
    DMatrix *outputCursor);
```

`DMatrix` is the released 64-byte `float m[4][4]` view from `recon/libs/appheaders/matrix_ops.h`. Translation is in `m[0][3]`, `m[1][3]`, `m[2][3]`. The Server call argument order confirms `output = parent * local`.

The private offset views in `transform_fragment.cpp` are all `ours_` labels. Native accesses establish these distinct shapes:

- `ours_AnimNode34`: associated ModelNode pointer at `+0x00`; local scale as 12 bytes at `+0x10`; local translation as 12 bytes at `+0x1c`; keyframe base pointer at `+0x28`; parent pointer at `+0x2c`; child-array pointer at `+0x30`; children are `0x34` bytes apart. The other slots remain unclassified.
- `ours_AnimKeyFrame1c`: three translation floats at `+0x00`, four quaternion floats at `+0x0c`; records are `0x1c` bytes apart. Quaternion component order x/y/z/w follows the called sibling header convention and remains a source-guided interpretation.
- `ours_ModelNode38`: flag word starts at `+0x2e`; child pointer at `+0x30`; child count at `+0x34`; this record is `0x38` bytes. Recursion takes the count from `nodeA->modelNode`, but walks the two animation-node child arrays at `+0x30`.

Keep `ModelNode38` separate from `AnimNode34`; the native child stepping is explicitly `+0x34`, while model-node child count is read from its `+0x34` field.

## Algorithm from the two oracles

The wrapper Client `0x37870` stores frame indices at `0x490e90/0x490e94`, fraction at `0x490ea0`, and passes the two animation roots at `AnimA+0x40` / `AnimB+0x40`, identity parent matrix, and output matrix to the recursive helper. The recursive prototype above follows its native four stack arguments. It returns the output cursor advanced by one 64-byte matrix for itself and by all descendant matrices. The wrapper leaves that return in EAX through its epilogue.

For each animation-node pair, the helper selects keyframes using the two global frame indices, Slerps their quaternions into scratch, converts the result to a 4x4 rotation matrix, and lerps the keyframe translations into the matrix. It writes `parent * local` to the current output slot. It then visits children in array order, passing the just-written matrix as each child's parent and the cursor returned by the previous child as the next output slot.

Only after all children, it checks the associated ModelNode byte at `+0x2e` for bit `4`. If set, it lerps the two AnimNode-local vectors at `+0x10` (scale) and `+0x1c` (translation), builds a matrix with that scale on the diagonal and translation in the last column, copies the current output matrix to static scratch, then multiplies `current = savedCurrent * scaleTranslation`. Bit `4`'s original flag name is unknown; it is left numeric in the fragment.

The scale/translation roles are confirmed by the actual Client stack and x87 sequence, not inferred from naming. At `0x380b3`, the code lerps node offsets `+0x10/+0x14/+0x18` first and caches those values at `0x490e80/84/88`. The first value remains on the x87 stack through local-matrix setup and is popped to `[esp+0x34]` at `0x38155` (`m[0][0]`); the other two feed `[esp+0x48]` and `[esp+0x5c]` (`m[1][1]`, `m[2][2]`). It then lerps offsets `+0x1c/+0x20/+0x24` into `0x490ea8/ac/b0`; those values feed `[esp+0x40]`, `[esp+0x50]`, `[esp+0x60]` (`m[0][3]`, `m[1][3]`, `m[2][3]`). Server `0x14baf` confirms the same slot mapping directly: `+0x10/+0x14/+0x18` go to local stack `M00/M11/M22` at `[ebp-0x40/-0x2c/-0x18]`, while `+0x1c/+0x20/+0x24` go to `M03/M13/M23` at `[ebp-0x34/-0x24/-0x14]` before `MatMul`.

Client `0x37940` expands Slerp and quaternion-to-matrix math in its body and expands the first parent/local matrix product. It calls Client `MatMul` at RVA `0x1d2d0` only for the post-order matrix product. Server `0x14baf` expresses the same steps with out-of-line helpers: Slerp at Server RVA `0xf939`, quaternion conversion at `0x14e40`, and MatMul at `0x8670` for both matrix products. The different byte counts and call shapes are expected build/module differences, not evidence of separate algorithms.

Client static storage observed by address: frame A `0x490e90`, frame B `0x490e94`, fraction `0x490ea0`, interpolated node scale `0x490e80..0x490e88`, interpolated node translation `0x490ea8..0x490eb0`, quaternion `0x490eb8..0x490ec4`, and saved matrix `0x490ec8..0x490f04`. Server counterparts include frames `0x4efd8/0x4efdc`, fraction `0x4efe8`, scale `0x4efc8..0x4efd0`, translation `0x4eff0..0x4eff8`, quaternion `0x4f000..0x4f00c`, and saved matrix `0x4f010..0x4f04c`.

Client `0x37940` lazily registers two no-op callbacks; the callback bodies at Client RVAs `0x382d0` and `0x382e0` each consist of `ret`. The released `DVector` definition has an empty default constructor. The static `DVector` temporaries in the fragment model the likely source shape, while leaving constructor/destructor registration to the historical compiler. Client RVA `0x382f0` is a separate 1,621-byte model-transform helper, not either callback or a DVector destructor; its parent-walk accesses `AnimNode +0x2c`, supporting the parent-pointer view.

## Names, ancestry, and limits

`analysis/atlas.json` has no name or TU attribution for Client `0x37940` or Server `0x14baf`. Server `0x14baf` has an identical-unique B2.0 ancestor at Server RVA `0x14b0e`; that is binary ancestry, not source ownership. Client wrapper `0x37870` is an identical-unique B1.0 ancestor, with no source name/TU. Atlas identifies Client `0x1d2d0` as medium-confidence sibling-symbol `MatMul(DMatrix*, DMatrix*, DMatrix*)`; Server `0x8670` carries the same name at lower xmodule-structural confidence. Server `0xf939` is sibling-symbol `quat_Slerp(float*,float*,float*,float)` with high-confidence `impl_common.cpp` TU attribution; that TU evidence belongs to the quaternion helper, not the recursive transform.

The strongest functional sibling is the pinned AVP2 source `assets/external/gh_avp2_recon`, commit `589e337b99e89de37529e1d7cc41999ea90f3528`, `src/model/transformmaker.cpp`. Its `TransformMaker::InitTransform` Slerps `NodeKeyFrame` quaternions and lerps translations; `TransformMaker::Recurse` converts quaternion to matrix, composes parent/local transforms, and descends child nodes. Pinned `include/model.h` calls the keyframe `NodeKeyFrame` and gives it the same `0x1c` translation-plus-quaternion layout. This is later Talon/Jupiter-derived AVP2 code with weight sets, node relations and callback machinery; its `AnimNode` and `ModelNode` layouts differ substantially from the measured Blood II `0x34`/`0x38` views. Treat names and algorithm lineage as sibling guidance, not original Blood II names or a body to transplant.

The local Blood II source-release snapshot `assets/blood2src` has game-side model classes but no engine model transform TU. Therefore an original TU/function name for `0x37940` remains unresolved. The `transformmaker` label of the WARM/atlas region only groups the MatMul helper and is explicitly not source-ownership evidence.

## Falsifiers and uncertainty

This candidate would be falsified by native evidence that child matrices are emitted before their parent, that the returned cursor does not advance by `0x40` plus descendant records, that the matrix order is `local * parent`, or that the bit-4 matrix product occurs before recursion. The Server oracle confirms the current ordering and product direction. Remaining uncertainty is source-level naming, exact declared types for the `+0x10/+0x1c` vectors, quaternion component-order proof in the Blood II loader, and the semantic name of ModelNode flag bit `4`. No candidate build or strict comparison was run, so there is no winner, strict delta, or gate result.
