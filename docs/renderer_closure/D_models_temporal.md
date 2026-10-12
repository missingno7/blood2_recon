# D. Models, animation and the temporal contract (renderer-visible)

> Published 2026-10-12 from the renderer knowledge-closure pass. The coordinator adjudications X1..X4 in
> [../renderer_closure.md](../renderer_closure.md) take precedence over this section where they differ; corrected
> statements are marked "[X#]". Paths under `build/` name local scratch scanners and are not tracked.

Scope: d3d.ren 2.1 model chain (0x10630..0x12c01, pose 0x3e1d0..0x3e7f3, vertex blend 0x3f200, backend 0x29190, mesh
0x5250, fallbacks 0x26d0/0x1000, shadows 0x28444/0x8990/0x6d10), the engine side that feeds it (AnimTracker, attachments,
node-transform queries, client frame loop), and what a renderer can and cannot learn per `RenderScene`.
Evidence labels as in the brief. "B2" = assets/b2.1. RVAs are image-relative.

## D.0 Summary verdicts

| Topic | Status | One-line answer |
|---|---|---|
| Who evaluates the pose | CLOSED_WITH_LIMITATIONS | **The renderer.** d3d.ren evaluates every node matrix itself from the AnimTracker tuple (prevAnim, prevFrame, curAnim, curFrame, percent). The engine evaluates node transforms separately, and only for sockets and attachments. |
| Interpolation | CLOSED | Per-keyframe node keys {pos, quat}. Slerp (shortest arc, linear fallback) plus position lerp. Node quat→matrix is the **transposed** form, in both the renderer and the engine. |
| Cross-animation blend | CLOSED | The tracker freezes the old animation's *current key* (not its interpolated pose) as "prev" and blends to the new animation over ModelTransitionMS (200 ms). |
| Vertex transform | CLOSED_WITH_LIMITATIONS | Rigid single-node skinning: vertex +0x17 selects one node matrix. Normals are never transformed. |
| Vertex animation | CLOSED_WITH_LIMITATIONS | Nodes with ModelNode flag 4 store 3-byte quantized positions per key. The renderer lerps them **into the shared Model vertex array** and dequantizes through the node's scale/translation. |
| Model+0xa8 | CLOSED (correction) | Per-face texel UV triples (0x18 bytes per face). The "0x30 per frame" stride is per **LOD level** (2 faces). No per-frame positions live there. |
| LOD | CLOSED_WITH_LIMITATIONS | Progressive mesh: 1 collapse = 2 faces and 1 vertex per level. Level comes from distance (LodScale/LodOffset). Past the far distance the model is not drawn. |
| Attachments | CLOSED_WITH_LIMITATIONS | During traversal the renderer calls engine `GetAttachmentObject`. That callback **moves the child object** to the parent socket, which it evaluates from the same tracker state. |
| Model hook | CLOSED | Called once per drawn model per RenderScene. The renderer reads back m_Flags (MHF_USETEXTURE) and m_ObjectFlags (wireframe, shadow, really-close). |
| Lighting | CLOSED_WITH_LIMITATIONS | Ambient, dynamic, light-grid, cloud and a 16-step half-Lambert ramp. **The directional light is a fixed WORLD direction (0,2,1)/√5, not camera-relative** (correction). |
| Warble / env map / shadows / really-close | CLOSED_WITH_LIMITATIONS | Details in D.8–D.11, including several native quirks to keep for parity. |
| Temporal contract | CLOSED_WITH_LIMITATIONS | The ABI gives current state only. No IDs safe against reuse, no destroy or teleport or cut events. A legacy adapter must keep its own history (D.13). |

## D.1 Ownership of pose evaluation

| Claim | Evidence |
|---|---|
| The d3d.ren model body reads the tracker at object +0x12c (+0x20 prevAnim, +0x2c prevFrame, +0x30 curAnim, +0x3c curFrame, +0x40 percent). It calls the pose builder 0x3e710 up to 3× per model: world pose → PoseBufferA when env-mapped, (world→camera)·obj → PoseBufferB for lighting when unclipped, and final → Model+0xc8. | NATIVE d3d.ren 0x11923..0x11947, 0x119a7..0x119d6, 0x1219a (`call 0x1003e710`). WRITTEN_UNPROVEN recon/renderer/d3d/d3d_model_core.cpp:838-855 |
| Pose builder: root key at ModelAnim+0x40+0x28, children recurse in **pre-order**. Each node writes one 0x40 matrix = parent·local. | NATIVE 0x3e2d0 (`imul ebp,ebp,0x1c` frame stride; `add …,[esi+0x30]` children 0x34 stride; `mov ecx,[eax+0x34]` child count; `call 0x1000fb60` MatMul). WRITTEN_UNPROVEN d3d_model_pose.cpp:236-316 |
| The engine has its **own** copy of pose evaluation: model_MakeTransforms (whole tree, identity parent), used by model_GenerateGeometry, and model_GetNodeTransform (walks from one node up through parents), used by ic_SetupModelNodeTransform for sockets and attachments. | STRICT Client.exe 0x37870 model_MakeTransforms, Server.dll 0xf3df ic_SetupModelNodeTransform. WRITTEN_UNPROVEN Client 0x37940 / 0x382f0 (model_construct.cpp:1232, 1370) |
| The engine node quat→matrix (Server 0x14e40) uses the **same transposed convention** as the renderer's 0x3e1d0: m[1][0]=xy−wz, m[0][1]=xy+wz, m[0][2]=xz−wy, m[2][0]=xz+wy. Renderer pose and engine socket pose therefore agree. | NATIVE Server.dll 0x14edf..0x14f29 (`fsub [ebp-8]`→[eax+0x10]; `fadd [ebp-8]`→[eax+4]). STRICT d3d.ren 0x3e1d0 ours_D3DQuatToMatrix, CROSS_VERSION SDK d3d 0x33cd0 |
| Object rotations use the *untransposed* released quat_ConvertToMatrix (strict 0xac10). The object matrix is quat·diag(scale) with translation = pos, then **column 2 is negated** (handedness flip). The engine does the same flip in ic_SetupModelNodeTransform. | NATIVE d3d.ren 0x11691..0x11914. STRICT Server.dll 0xf3df (impl_common.cpp:612-627 flip before and after model_GetNodeTransform) |

Consequence for a new renderer: pose evaluation is renderer work. The ABI exposes no evaluated node matrices for the
current frame; Model+0xc8 is a renderer scratch output. The renderer must reproduce 0x3e710 exactly (D.2). Socket transforms that the
engine computes for attachments use the same math, apart from one vertex-animated-node quirk (D.6).

## D.2 Animation interpolation

| Item | Behaviour | Evidence |
|---|---|---|
| Node key | 0x1c bytes {float pos[3]; float quat[4] (x,y,z,w)}. **One key per AnimKeyFrame** (keyCount × 0x1c per AnimNode), so frame index = keyframe index, including non-position keys. | STRICT Client 0x36f60 model_LoadAnimNode (model_construct.cpp:821-823) |
| Rotation | dot<0 → negate qB. If 1−dot > 1e-5 (double const): ω = atan2(√((1+d)(1−d)), d), weights sin((1−t)ω)/sinω and sin(tω)/sinω. Otherwise linear weights. The result is **not renormalized**; quat→matrix divides by \|q\|². | NATIVE d3d.ren 0x3e36e (`fcom [0x592f0]`), 0x3e3f2 (`fcomp qword [0x592e0]`), 0x3e424..0x3e46b (`fsqrt, fpatan, fsin×3`). CROSS_VERSION Client 0x37a54..0x37b0c (same form inline) |
| Translation | pos = a + (b−a)·t | NATIVE 0x3e4f0..0x3e506 |
| Node quat→matrix | Transposed standard form. A port that uses the standard form gets splayed limbs. | STRICT d3d.ren 0x3e1d0 |
| ModelNode flag 4 | After the children are posed from the un-modified node matrix, node matrix ← node · [diag(s) \| t], with s and t lerped from AnimNode +0x10/+0x1c (per (anim,node) constants, not per key). | NATIVE 0x3e58c..0x3e590 (`movzx eax,[eax+0x2e]; test eax,4`), 0x3e5a3..0x3e6ed. STRICT loader reads +0x10/+0x1c once per AnimNode (model_construct.cpp:828-829) |
| Blend t | t = tracker m_Percent (+0x40). Within an animation it is (curTime − prevKey.time)/(curKey.time − prevKey.time). During a transition it is InterpolationMS/ModelTransitionMS. | STRICT Client 0x11e0 trk_ScanToKeyFrame, Server 0x136c trk_UpdatePositionInterpolant |
| Cross-animation (FLAG_ANIMTRANSITION) | trk_SetCurAnim copies the 16-byte cur {anim, keyptr, time, index} to prev (**the next key of the old animation, not its blended pose**), sets cur = new anim key 0 and InterpolationMS = 0. Each update adds ms. After ModelTransitionMS (engine CV, default 200) it resets and continues. Without FLAG_ANIMTRANSITION prev=cur (hard snap). | STRICT Client 0x1110 trk_SetCurAnim, 0x11e0; RELEASED basetypes_de.h:314; WRITTEN_UNPROVEN engine_vars.cpp:62 default |
| Renderer use of prev ≠ cur animation | Slerps node keys of two different animations (prev anim node tree, cur anim node tree, same topology). | NATIVE 0x3e2d0 (two node pointers walked in parallel) |

## D.3 Vertex transformation, normals and the produced vertex

| Item | Behaviour | Evidence |
|---|---|---|
| ModelVertex (0x1c) | pos[3] f32; u,v f32 (per-vertex copy of a face UV, used only by the far path); int8 nx,ny,nz (×127); **u8 node index +0x17**; WORD remapA/B +0x18/+0x1a (LOD collapse). | NATIVE 0x10e7c (vertex type ×0x40 into matrices). STRICT Client 0x36070 model_FinishGeometry writes +0x0c/+0x10 from face UVs |
| Skinning | One node per vertex, rigid: clip = M[node]·pos, projected with 1/w into rhw. No weights, no blending. | STRICT d3d.ren 0x10c50 d3d_TransformModelVert (MatVMul_H) |
| Normals | Never transformed. The light vector is transformed into each node's space instead (D.7). | NATIVE 0x12294.. loop over model+0xcc nodes. WRITTEN_UNPROVEN d3d_model_core.cpp:862-883 |
| Output | D3D TL vertex FVF 0x1c4, 32 B. Colour from the light ramp, UV from the face table (near path) or the vertex (far path). | see port_notes/model.md (candidate); NATIVE mesh 0x5740.. |

## D.4 Vertex (per-frame) animation (answers "does LT1 store per-frame vertex positions?")

Yes, but not at Model+0xa8, and only for nodes whose ModelNode flag bit 2 (value 4) is set.

| Item | Behaviour | Evidence |
|---|---|---|
| Storage | AnimNode+0x08 = ModelNode+0x24 (vertex count) × keyCount × 3 bytes, quantized xyz per key. ModelNode+0x20 = WORD map to model vertex indices. ModelAnim+0x14 = array of AnimNode* for the flagged nodes. Model+0x8c = flagged-node count. | STRICT Client 0x36f60 (model_construct.cpp:825-827), 0x375c0 model_BuildFlaggedNodeArray |
| Renderer blend (0x3f200, called first thing in the vertex dispatch 0x10e70) | q = trunc(t·16384) (`fistp` with RC=truncate). Each component: ((a<<14) + (b−a)·q) · (1/16384), with a from prevAnim/prevFrame and b from curAnim/curFrame. **Written into Model+0x98 vertex positions**, which is shared by every instance of the model. | NATIVE d3d.ren 0x3f223..0x3f24a, 0x3f2b0..0x3f337; consts 0x59344=16384.0, 0x59348=1/16384 |
| Dequantization | Positions are 0..255 floats. Flag-4 node matrices are post-multiplied by diag(AnimNode+0x10)+translation(AnimNode+0x1c) (D.2), so world = node·(s⊙p+t). | NATIVE 0x3e590.. ; INFERENCE (same flag drives both paths) |
| Port consequence | Instance state is written into shared model data and recomputed per draw. A renderer that caches GPU vertex buffers per Model must treat flagged-node vertices as per-instance dynamic data, keyed by the tracker tuple. | INFERENCE |

## D.5 Model data, LOD and per-face UVs

| Field / rule | Behaviour | Evidence |
|---|---|---|
| Model+0xa8 | Per-face UVs: 3 (u,v) texel pairs = 0x18 B per face (alloc triangleCount·24). | STRICT Client 0x36960 model_LoadGeometry, 0x36070 model_FinishGeometry |
| LOD L | Faces start at face 2L (`lea edi,[ebp+ebp*8]` = 20L bytes), UV table at +0x30·L, face count −2L. Vertex loop starts at WORD table +0xc4[L], then L collapse records past +0x9c are walked backwards and redirect remap slots +0x18/+0x1a. This is an edge-collapse progressive mesh (2 faces and 1 vertex per level). | NATIVE d3d.ren 0x5740..0x5776; WRITTEN_UNPROVEN d3d_model_core.cpp:584-635 (dispatch 0x10e7c); INFERENCE (semantics) |
| LOD from distance | d = \|pos − camera\|; near = +0xb4·LodScale, step = +0xb8·LodScale, far = +0xbc·LodScale. d<near → 0; **d>far → not drawn**; else trunc((d−near)/step). Then +LodOffset, clamped to [0, +0xb0−1]. The model is drawn only if 2L < face count (+0xa0). | NATIVE 0x11325..0x113d7, CV table LodScale→0x4e178 (1.0), LodOffset→0x52b7c (0) at 0x4e824/0x4e83c |
| Near vs far path | ModelMode = d ≥ Model+0xd8. Near (mode 0, 0x5740): per-face UVs, software back-face test (area > 0.7), ≤1500-vertex batches. Far (mode 1, 0x5f60): indexed, per-vertex UVs (last face wins at shared vertices), CULL_CCW. Clip-crossing models take 0x26d0. Hook flag 0x40 takes 0x1000. | NATIVE 0x1140c..0x11423, 0x5284..0x52a5, 0x6c40/0x6c7e |
| Shadow LOD | LOD += ShadowLodOffset (CV, default 100), clamped to [0, +0xb0] (**count, not count−1**; native quirk). | NATIVE d3d.ren 0x28624..0x28650; CV 0x4e7fc |
| ModelDist1..3 | CVs exist (150/250/350). No consumer was found in the reconstructed d3d model path. | WRITTEN_UNPROVEN d3d_renderer_tables.cpp:197-199; INFERENCE |

## D.6 Attachments, sockets, hidden nodes

| Item | Behaviour | Evidence |
|---|---|---|
| Who moves attached objects (client) | During traversal, after processing a visible parent, the renderer walks parent+0x34 attachments and calls RenderStruct+0x00 `GetAttachmentObject(parent, attachment)` = engine r_ProcessAttachment. That **moves and rotates the child** (cm_MoveObject / cm_RotateObject) to the socket transform, then the renderer processes the child once per render (object +0x6c tag). | STRICT d3d.ren 0x3f370 r_ProcessObjectAttachments; STRICT Client 0x44e50 r_InitRenderStruct (callback 0); NATIVE Client 0x44450 (`cmp byte [edi+0x6e],1`; `call 0x428a40`; `call 0x4026b0`) |
| Socket transform | ic_SetupModelNodeTransform: object matrix (col-2 flip) · model_GetNodeTransform(prevAnim, curAnim, prevFrame, curFrame, percent, node), flipped back. Scale is removed from the basis, then converted to a quaternion. | STRICT Server 0xf3df; WRITTEN_UNPROVEN Client 0x28a40 (same source) |
| Socket quirk | For flag-4 nodes with prevAnim node ≠ curAnim node, model_GetNodeTransform uses keyA for both ends (no cross-animation blend), and its accumulator starts from node B's scale/translation. | NATIVE Server 0x14f57 (WRITTEN_UNPROVEN model_construct.cpp:1406-1424); CROSS_VERSION Shogo 2.2 debug server 0x31653..0x316be |
| Ordering hazards | (1) A child already processed earlier in the same traversal (its own leaf) is not re-processed after being moved. d3d.ren queues pointers and draws at flush, so it is drawn at the new position but was culled at the old one. (2) If the parent is culled, the child is not moved this frame and keeps a stale transform. (3) Blood II also calls ProcessAttachments(client object) before RenderCamera. | STRICT 0x3f370 (frame-code check); RELEASED BloodClientShell.cpp:2747-2750 |
| Server attachments | The server moves attachments on its own tick (SMoveAbstract::MoveAttachments). The client CMoveAbstract version is empty. | WRITTEN_UNPROVEN SMoveAbstract.cpp:61-75, cmoveabstract.cpp:9 |
| Hidden nodes | ModelInstance+0x17c = 0xff-terminated node indices. The renderer clears a per-node byte table (size Model+0x90 dwords) and skips faces whose byte +9 maps to a hidden node. | STRICT Client 0x42400/0x42430 om_GetNumHiddenNodes / om_IsModelNodeHidden; WRITTEN_UNPROVEN d3d_model_core.cpp:885-894 |

## D.7 Lighting (model)

| Stage | Behaviour | Evidence |
|---|---|---|
| Ambient A | A = object rgb (+0x30..32), or 0 when the TintModels opaque path applies (FLAG_MODELTINT and alpha 255), + SceneDesc ModelAdd (+0x1c). Without FLAG_NOLIGHT: + Σ dynamic lights at the object **origin** ((2c−255)·0.7·(1−d/r)). Then ×GlobalLightScale, clamp 0..255, then the hook may rewrite A. | STRICT d3d.ren 0x10840, 0x12d40 d3d_CalcLightAdd, 0x10630 hook |
| Light list | Lights register for models while lights are processed in the same traversal: max 40, skips FLAG_FOGLIGHT (0x80) and FLAG_ONLYLIGHTWORLD (0x20). LightModels CV (0x4e168) gates d3d_CalcLightAdd. | STRICT 0x12d40; WRITTEN_UNPROVEN d3d_world_light_add.cpp:94-100 |
| Directional D | D = light-grid sample + ModelDirAdd (+0x28), ×GlobalLightScale, capped per channel at 255−A (cap not scaled), × cloud-shadow factor. FLAG_NOLIGHT: D=(255−A)·scale. | STRICT 0x10840, 0xfde0 w_GetLightVal, 0x10680 |
| Light direction | PreFrame sets L = normalize(0,−2,−1). The body negates it and transforms it by **ViewParams+0x9c = S·Rᵀ·T(−camPos), the world→camera matrix** (despite the source name "m_mInvView"). It then transforms the result by the transpose of each node's (world→camera)·obj·node pose. The node-space vector is therefore the fixed **world** direction normalize(0,2,1): lit from +Y and +Z, **independent of the camera**. | STRICT 0x12840; NATIVE 0x143b6..0x14621 (rotation transpose, `fsubr` pos, MatMul into +0x9c), 0x121df..0x1227f (row-major M·v with 0x525f8..) |
| Clipped-path quirk | When a model crosses a clip plane, the lighting pose is Model+0xc8 = (+0x11c)·obj·node, where +0x11c = FOV-scale·shear·(+0x9c), not orthonormal. After renormalization the light direction is mildly distorted by FOV scaling, so a model's shading can shift slightly when it crosses the screen edge. | NATIVE 0x11daa (0x52678 used for the clipped pose), 0x11e0a (PoseCurrent=+0xc8); INFERENCE magnitude |
| Ramp | colour[k] = A + k·D/16, k=0..15 (round-to-nearest). k = (n_int8·l_int(×1024) + 0x20000)>>14 ≈ 8(1+cosθ): half-Lambert. Alpha = object alpha. | NATIVE 0x10ef7.., 0x1103c..0x11073 |

## D.8 Warble (ModelWarble)

| Item | Behaviour | Evidence |
|---|---|---|
| Enable | CV "ModelWarble" (int, default 0) → 0x52bf0 selects the warble transform callback. | NATIVE CV record 0x4e52c → 0x52bf0; NATIVE 0x124ab |
| Table | Rebuilt when WarbleScale (default 0.92) changes. table2[i] = s + a + a·sin(2πi/32), a = (1−clamp(s,0,1))/2; table1[i] = table2[i+1]−table2[i]. | STRICT 0x12a60 r_SetupWarbleTable; STRICT d3d_RenderScene 0x19970 rebuild test |
| Time | At the end of every RenderScene: start += WarbleSpeed(25)·SceneDesc.m_FrameTime; frac = start − floor(start) → 0x52424. | STRICT d3d.ren 0x19970 (0x1a2e2..0x1a31e) |
| Per vertex | index starts at (int)start for each model and advances once per transformed vertex. scale = table1[i&31]·frac + table2[i&31]; pos ×= scale before the node matrix. | STRICT 0x10cd0, 0x10d10 |
| Temporal note | Warble phase advances per **RenderScene call**, not per client frame. | STRICT 0x19970; INFERENCE |

## D.9 Skins, texture passes, env map, tint, fullbright

| Item | Behaviour | Evidence |
|---|---|---|
| Skin | ModelInstance+0x128 SharedTexture*. Bound only if hook m_Flags & MHF_USETEXTURE (0x4e0c4 bit 0) and TextureModels CV (0x4e158). Otherwise the stage is cleared (untextured, Gouraud only). UVs are texels × the bound texture's 1/size. | NATIVE 0x291c4..0x291eb; RELEASED basedefs_de.h:238-247 |
| Route select | (1) EnvMapAll && RenderStruct+0xdc env texture → **env map only** (no skin, no EnvMapEnable check). (2) Else if feature mode (FLAG_ENVIRONMENTMAP (or EnvMapAll) && EnvMapEnable && env tex): env pass, then skin with SRCALPHA/INVSRCALPHA blend. (3) Else the normal skin pass. | NATIVE 0x2919b..0x291be; WRITTEN_UNPROVEN d3d_model_backend.cpp:256-300 |
| Env UV | u = (n·row0 of world node pose)·EnvUScale + EnvUAdd, v likewise with row1. n is the raw int8 normal. EnvUScale = (1/254)/EnvScale; EnvUAdd = EnvPanSpeed·cam.x + 0.5 (z for v), set per RenderScene. | STRICT 0x19970 (env params); WRITTEN_UNPROVEN 0x10de0 |
| Wireframe | Hook m_ObjectFlags & FLAG_MODELWIREFRAME (0x10) → FILLMODE 2 for this model. | NATIVE 0x293d3..0x293dd, 0x298a8 |
| Tint / fullbright / CoolFog | As in port_notes/model.md: ColorChannelShift buckets, DTX fullbright second pass, fog-volume alpha minus bias. | STRICT 0x5210 ours_ColorChannelShift; CROSS_VERSION SDK d3d 0x14330 ours_SampleModelFogAlpha; rest WRITTEN_UNPROVEN |

## D.10 Shadows (FLAG_SHADOW)

| Item | Behaviour | Evidence |
|---|---|---|
| Gate | Hook-returned m_ObjectFlags & FLAG_SHADOW (2), MaxModelShadows (CV, default 1, ≤3) and the shadows global. | NATIVE 0x29afb..0x29b10 |
| Geometry | Up to 3 fixed **world** directions (normalize(0,−1,−1), (−2,−2,−2), (2,−2,−1)). A ground probe goes 3000 units down (model distance ≤1500), and plane.y must be > 0.7. Projection matrix from the plane and direction. Alpha = min(110, (1000−min(d,1000))·0.255). | STRICT 0x12840, 0x126d0, 0x12740, 0x8520; WRITTEN_UNPROVEN 0x28444 |
| Quirk | The shadow pose passes **prevAnim for both animA and animB** (tracker+0x20 twice) with prevFrame/curFrame/percent. During a cross-animation transition the shadow indexes the old animation with the new animation's frame. | NATIVE d3d.ren 0x28e2b..0x28e63 |

## D.11 First-person / FLAG_REALLYCLOSE

| Item | Behaviour | Evidence |
|---|---|---|
| Source | Blood II view weapons are client-created objects (m_ObjectID 0xFFFF). The client shell places them in **world space** each frame from the camera (UpdateGun → SetObjectPos/Rotation), with FLAG_REALLYCLOSE \| FLAG_MODELGOURAUDSHADE. | RELEASED ViewWeapon.cpp:1315, 348-395; BloodClientShell.cpp:5426-5460 |
| Draw gate | Skipped when CV DrawGuns (0x52cbc, default 1) = 0. | NATIVE 0x1129e..0x112af; CV record 0x4e194 |
| Culling | The sphere test uses the really-close plane set: a copy of the 6 planes with the near plane moved to 0.01 in front of the camera. | STRICT 0x12580; NATIVE 0x157cd..0x15894 |
| Projection | Same FOV and projection as the world. The hook flag 0x40 forces clip-mask bit 0 and g_NearZ = 0.01, and the mesh routes to the biased fallback 0x1000. Vertices are projected with ProjectVertexWithBias(bias = **+7.0** camera-z): x,y use the true w, z and rhw use z+7. Afterwards g_NearZ is hard-reset to 7.0 (the normal near plane, passed as 7.0 by the view setup). The gun is depth-tested against the world with a depth pushed 7 units back. | STRICT 0x50f0 ProjectVertexWithBias; NATIVE 0x11662..0x11675, 0x5272..0x527e, 0x15c3 (`mov [esp+8],0x40e00000`), 0x29b23..0x29b2f, 0x13d73 |

## D.12 Engine timing (what drives the per-frame state)

| Step (client frame, CClientShell::Update) | Evidence |
|---|---|
| 1. m_FrameTime = CurTime − LastTime (wall clock, s, unclamped; updated only while the client is active; read from the stream during demo playback). | STRICT Client 0x1e250 DemoMgr::UpdateFrameTime |
| 2. The local server Update (single-player). Then ProcessPackets: CF_MODELINFO → SwitchModelAnim (trk_SetCurAnim + trk_SetCurTime(len·pct/255), transition allowed unless new). CF_POSITION/ROTATION → pd_OnObjectMove/Rotate. | STRICT Client 0x109b0, 0x5a320 SwitchModelAnim, 0x43d50, 0x43ed0 |
| 3. pd_Update (Prediction=1 in Blood II): server objects are lerped/slerped toward the last server target over ServerPeriod×1.1. New objects and CF_TELEPORT/CF_SNAPROTATION snap. | WRITTEN_UNPROVEN Client 0x44040 (86/864 bytes differ); RELEASED autoexec.cfg "Prediction" "1", BloodClientShell.cpp:1002 |
| 4. Game shell Update → **RenderCamera** → cm_Render (SceneDesc fill, m_FrameCode = om_IncFrameCode, m_FrameTime copy) → RenderScene. | STRICT Client 0x109b0, 0xfb40 cm_Render, 0x425a0; RELEASED BloodClientShell.cpp:2745-2752 |
| 5. **After rendering:** UpdateObjects → cm_UpdateAnimations: ms = _ftol(m_FrameTime·1000) (truncation, remainder discarded; ms ≤ 0 → no update) → trk_Update for every model, sprite trackers. | STRICT Client 0x1970, 0x1ac0; NATIVE Client 0x1ac8..0x1add (`fmul [0x47f3a4]`=1000.0, `call 0x46c460` ftol) |
| Consequences: a frame shows animation advanced by the *previous* frames' deltas (one frame of animation lag relative to positions). At high frame rates animation runs slow by the truncated fraction (e.g. 144 fps: 6 of 6.94 ms per frame). MaxFPS default 0 = unlimited; non-zero is clamped to 10..200. There is no sub-frame interpolation between simulation and render: one render per client loop. | INFERENCE from the STRICT steps above; STRICT Client 0xed30 cm_HandleMaxFPS |

## D.13 Temporal contract for a renderer (legacy .ren adapter and native port)

### Available from the ABI per RenderScene (current state only)
| Data | Where | Evidence |
|---|---|---|
| Camera pos/rot/FOV/rect/FarZ | SceneDesc +0xc4/+0xd0/+0xb8/+0xa8/+0xc0 | STRICT Client 0xfb40 cm_Render |
| Frame duration | SceneDesc +0x68 m_FrameTime (the same value for every render in one client frame) | STRICT 0xfb40 |
| Render serial | SceneDesc +0x6c m_FrameCode: +1 per cm_Render. At 0xFFFF it wraps to 1 and every object's +0x6c tag resets to 0. | STRICT Client 0x425a0 om_IncFrameCode |
| Object transform | DObject +0x38 pos, +0x44 quat, +0x54 scale, +0x28 flags, +0x30 rgba | STRICT servermgr_lt1.h layout (renderer_port_abi.md 4.1) |
| Animation state | ModelInstance+0x12c tracker (+0x1e InterpolationMS, +0x20/+0x2c/+0x30/+0x3c/+0x40, +0x38 CurTime), +0x140 Model* | STRICT trk_* (both images) |
| Identity hints | DObject pointer; +0x68 m_ObjectID (server-assigned, **0xFFFF for every client-created object**); +0x6e type; +0x140 Model*; +0x128 skin | STRICT Client 0x420e0 om_CreateObject (ID=0xffff), WRITTEN_UNPROVEN ClientMgr.cpp:1562 |
| World lifetime | CreateContext/DeleteContext slots 7/8 (world load/unload) | port ABI slot table |
| Frame boundary | SwapBuffers slot (once per presented frame). A frame may contain several RenderScene calls (interface models use DRAWMODE_OBJECTLIST via ci_RenderObjects). | STRICT Client 0x7970 ci_RenderObjects; INFERENCE |

### Not available (engine-only); the adapter must infer it or do without
| Missing information | Why it matters | Best available substitute |
|---|---|---|
| Previous camera transform / camera cut flag | Motion vectors, history rejection | Store per view key (drawMode, rect, FOV). Treat large position/rotation deltas, world change and DRAWMODE_OBJECTLIST renders as cuts. |
| Object destroy / create events | History keyed by pointer becomes wrong | Objects come from per-type **LIFO** StructBanks (a freed slot is the next allocation of that type), and server IDs are recycled. Key by (ptr, type, ID, Model*, skin*) plus "seen last presented frame". Treat any mismatch or a gap as a new object. |
| Teleport / snap (CF_TELEPORT, CF_SNAPROTATION, new object) | Velocity spikes | Engine-only (pd_OnObjectMove bTeleport). Use a displacement threshold relative to radius and frame time. |
| Previous pose / previous animated vertices | Skinned motion vectors | Store the previous tracker tuple (anim ptrs, frame indices, percent) and object transform. Re-evaluate 0x3e710 (+0x3f200 for flag-4 nodes) for the previous state. Valid while the Model is loaded. |
| Animation discontinuities | Reject history | Detect: curAnim pointer change; InterpolationMS leaving 0xFFFF (transition start = pose pop to old key); CurTime decreasing (loop wrap/reset); SwitchModelAnim time resync (8-bit percent). |
| Model unload / pointer reuse | GPU caches keyed by Model* | No notification. Flush at Create/DeleteContext, and validate by Model+0x0c filename and counts. |
| Server tick, interpolation targets, ServerPeriod | True object velocity | Not exposed. Only the interpolated current position is visible. |
| Attachment-moved children | Their transform is written *during* RenderScene by the callback | Read child transforms after traversal (at flush), as d3d.ren does. |
| Hook side effects | Time-varying glow (GetTime), per-frame flag overrides | Call the hook exactly once per model per RenderScene and never cache the result. |

The original timing must not change: one RenderScene per client loop, with the engine's own ms truncation and update order.

## Corrections to existing docs/headers

1. docs/seed_pass/port_notes/model.md "Lighting": *"transformed by the inverse view matrix. That makes it camera-relative: the light comes from above and behind the viewer"* → **wrong**. ViewParams+0x9c is S·Rᵀ·T(−pos), the world→camera matrix (NATIVE d3d.ren 0x143b6..0x14621), so the model light is the fixed world direction normalize(0,2,1). The same error is in D:/Prog/LithTech-1-Renderer/source/vulkan_renderer.d:3488-3493 (`2*up − forward`).
2. recon/renderer/common/common_draw.cpp:46-48 and d3d_model_core.cpp ViewParams field names `m_mInvView`(+0x9c) / `m_mView`(+0x11c) are misleading. +0x9c = world→camera (rigid, × view-box scale); +0x11c = FOV-scale·shear·(+0x9c) ("normalized clip camera space" for the 45° clippers). The labels are OURS and should be renamed or annotated.
3. renderer_port_abi.md 4.3 "0xa8 UV/frame data (0x30 per frame)" → per-face texel UVs, 0x18 B per face. 0x30 is the per-LOD-level stride (2 faces). STRICT Client 0x36960/0x36070; NATIVE d3d.ren 0x5740..0x5776.
4. d3d_model_core.cpp `ours_ModelFrame`, `frameStarts`, `ours_ModelBaseFrame` are LOD quantities (LOD index, LOD vertex-start table, LodOffset CV), not animation frames.
5. `ours_ModelClipScale` (0x4e0c8) is ModelHookData.m_ObjectFlags, and `ours_ModelTextureGate4e0c4` is ModelHookData.m_Flags (record at 0x4e0c0; RELEASED basedefs_de.h:239-247; STRICT 0x10630). port_notes "FLAG_MODELWIREFRAME-style debug (global bit 0x10)" → the per-model, hook-returned m_ObjectFlags & FLAG_MODELWIREFRAME. Shadow (bit 2) and really-close (bit 0x40) handling also read the hook-returned flags.
6. CV names (NATIVE CV table): 0x52cbc `ours_ModelAlternatePlaneMode` = **DrawGuns** (1); 0x4e190 = TintModels (1); 0x52bf0 `ours_ModelForceHookMode` = **ModelWarble** (0, an on/off switch); 0x4e158 = TextureModels (1); 0x52ba4 = ShowFullbriteModels (0); 0x52b74 = ModelBoxes; 0x4e178 = LodScale (1.0); 0x52b7c = LodOffset (0); 0x4e170 = ShadowLodOffset (100); 0x4e174 = MaxModelShadows (1). port_notes "the console names … recorded by address" is now resolved.
7. port_notes "ModelWarble (candidate default 0.92)" and "scaled by table1[i&31]×ModelWarble + table2" → 0.92 is the **WarbleScale** default (the table base). The table1 multiplier is frac(g_WarbleStart), which advances by WarbleSpeed(25)·m_FrameTime per RenderScene (STRICT 0x19970). The table is rebuilt when **WarbleScale** changes, not ModelWarble.
8. recon/engine/DE/Shared/model_construct.cpp:1172-1213 `quat_ConvertToMatrix` (used by the unproven 0x37940/0x382f0 rewrites) writes the standard form (m[0][1]=xy−wz). Native Server 0x14e40 stores the **transposed** form (m[0][1]=xy+wz), like d3d.ren 0x3e1d0. This is a semantic error in written-unproven engine source.
9. port_notes "Optional affine (node flags bit 4)" → the mask is value 4 (bit 2) at ModelNode+0x2e. Its scale/translation are per (anim,node) constants (AnimNode+0x10/+0x1c) used to dequantize vertex animation, not per-key data.

## Open issues (6-point format)

1. **World-fixed model light, runtime confirmation.** (1) Whether shading on models stays fixed in world space as the camera orbits (native reading says yes). (2) It decides model shading orientation everywhere. (3) classic, legacy_plugin, x64. (4) NATIVE 0x143b6..0x14621, 0x121df..0x1227f; the D renderer uses camera-relative. (5) Experiment: original game with d3d.ren, stand still beside a static lit model and rotate the camera 180°; capture before and after. World-fixed means the lit side does not move. (6) Does not block now (implement as native); confirmation is wanted before calling parity closed.
2. **Unproven large model bodies** (0x11230 body, 0x10e7c dispatch, 0x3e2d0/0x3e710 pose, 0x3f200 blend, 0x29190 backend, 0x5250 mesh, 0x26d0/0x1000 fallbacks, 0x28444/0x8990/0x6d10 shadows). (1) Byte residue only; the semantics above are native-read. (2) Exact x87 ordering is a parity detail. (3) classic. (4) Native spot reads listed per row, D renderer working implementation (pose, vertex anim, lighting), CROSS_VERSION SDK strict helpers. (5) Continue strict reconstruction; no semantic experiment is needed. (6) Not blocking.
3. **LOD collapse semantics.** (1) The exact meaning of the WORD +0xc4 start table and the remap words, and why the shadow clamp allows L = count. (2) Needed for LOD-parity geometry and safe bounds. (3) classic, x64. (4) NATIVE 0x5740.., 0x28624; loader strict for counts only. (5) Read model_LoadGeometry (strict) fields for +0xb0..+0xc4 and +0x94 and confirm that the table has count+1 entries. (6) Not blocking; full detail (LOD 0) is a valid fallback.
4. **pd_Update and r_ProcessAttachment exactness.** (1) Both are unproven (86 and 1223 bytes differ). (2) They define client-side position smoothing and attachment pose timing. (3) temporal, legacy_plugin. (4) Native call graph checked (Client 0x44450 calls 0x28a40/0x26b0). (5) Strict reconstruction, or a trace logging object pos per frame. (6) Not blocking.
5. **Multi-view history keying.** (1) No view ID exists in SceneDesc. (2) Temporal history could mix views (interface ObjectList renders, any second camera). (3) temporal. (4) STRICT cm_Render and ci_RenderObjects. (5) Runtime trace of RenderScene calls per SwapBuffers in Blood II (counts, drawMode, rect) across menus, gameplay and cutscenes. (6) Blocks only temporal features.
6. **Clipped-path lighting distortion.** (1) The actual visible magnitude. (2) A parity renderer should reproduce it (or knowingly not). (3) classic. (4) NATIVE 0x11daa/0x11e0a. (5) Capture a model straddling the screen edge versus fully inside. (6) Not blocking.
