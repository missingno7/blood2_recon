#ifndef ENGINE_SCENE_DESC_LT1_H
#define ENGINE_SCENE_DESC_LT1_H

// What cm_Render hands the renderer (RenderStruct::RenderScene; OURS: LT1 layout from cm_Render, names
// after AVP2 / Jupiter SceneDesc).
typedef struct SceneDesc_t
{
	int			m_DrawMode;						// 0x00 DRAWMODE_
	DDWORD		*m_pTicks_Render_Objects;		// 0x04
	DDWORD		*m_pTicks_Render_Models;		// 0x08
	DDWORD		*m_pTicks_Render_Sprites;		// 0x0c
	DDWORD		*m_pTicks_Render_WorldModels;	// 0x10
	DDWORD		*m_pTicks_Render_ParticleSystems;	// 0x14
	DDWORD		*m_pTicks_Lighting;		// 0x18
	DVector		m_GlobalModelLightAdd;			// 0x1c console "ModelAdd"
	DVector		m_GlobalModelDirAdd;			// 0x28
	struct RenderContext_t	*m_hRenderContext;		// 0x34 the world's render context (MainWorld +0xc8)
	DVector		m_GlobalLightColor;					// 0x38 CClientMgr::m_GlobalLightColor
	DVector		m_GlobalLightDir;					// 0x44 CClientMgr::m_GlobalLightDir
	DVector		m_GlobalLightScale;				// 0x50
	DVector		m_GlobalLightAdd;				// 0x5c the camera's light add
	float		m_FrameTime;					// 0x68
	D_WORD		m_FrameCode;					// 0x6c
	SkyDef		m_SkyDef;						// 0x70
	DObject		**m_SkyObjects;					// 0xa0
	int			m_nSkyObjects;					// 0xa4
	DRect		m_Rect;							// 0xa8
	float		m_xFov, m_yFov;					// 0xb8
	float		m_FarZ;							// 0xc0
	DVector		m_Pos;							// 0xc4
	DRotation	m_Rotation;						// 0xd0
	DObject		**m_pObjectList;				// 0xe0
	int			m_ObjectListSize;				// 0xe4
	ModelHookFn	m_ModelHookFn;					// 0xe8
	void		*m_ModelHookUser;				// 0xec
} SceneDesc;

#endif
