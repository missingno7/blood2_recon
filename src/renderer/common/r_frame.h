#ifndef R_FRAME_H
#define R_FRAME_H

#include "r_common.h"

// OURS: packed frame light colour, written by the common frame setup.
struct FramePackedColor { uint8 b, g, r, a; };
extern WORD g_CurFrameCode; // d3d.ren 2.1 RVA 0x52a5c.

class TLVertex;

extern FramePackedColor g_FrameLightColorPacked; // d3d.ren 2.1 RVA 0x52a18.
extern uint8 g_FrameByte_52a14;
extern WORD g_TagObjectFrameCode; // Distinct object frame counter, d3d.ren 2.1 RVA 0x52a58.
int r_InitFrame(SceneDesc *pScene, TLVertex *pClipVerts); // d3d.ren 2.1 RVA 0x135c0.

#endif
