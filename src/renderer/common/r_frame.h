#ifndef R_FRAME_H
#define R_FRAME_H

#include "r_common.h"

// OURS: packed frame light colour, written by the common frame setup.
struct FramePackedColor { uint8 b, g, r, a; };
extern WORD g_CurFrameCode;

class TLVertex;

extern FramePackedColor g_GlobalLightScaleColor;
extern uint8 g_GlobalAlpha;
extern WORD g_CurObjectFrameCode; // Object visits use a separate counter from BSP visits.
int r_InitFrame(SceneDesc_t *pScene, TLVertex *pClipVerts); // d3d.ren 2.1 RVA 0x135c0.

#endif
