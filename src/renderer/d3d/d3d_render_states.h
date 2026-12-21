#ifndef D3D_RENDER_STATES_H
#define D3D_RENDER_STATES_H

#define SETRS(state, value)				g_pD3DDevice->SetRenderState(state, value)
#define SETTSS(stage, state, value)		g_pD3DDevice->SetTextureStageState(stage, state, value)

#endif
