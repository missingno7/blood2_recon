// OURS: reconstructed LT1 declaration.
#ifndef ENGINE_CLIENTSHELL_SURFACE_SPRITE_H
#define ENGINE_CLIENTSHELL_SURFACE_SPRITE_H

#include "sprite_lt1.h"

typedef struct SurfaceSprite_t	// (A) name; 0x20 bytes
{
	struct Surface_t		*m_pSurface;	// +0x00 (A)
	struct SurfaceSprite_t	*m_pNext;		// +0x04 (A)
	Sprite_t					*m_pSprite;		// +0x08 (A)
	SpriteTracker_t			m_SpriteTracker;	// +0x0c (A)
} SurfaceSprite;

#endif
