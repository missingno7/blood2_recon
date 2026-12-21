// SPDX-License-Identifier: GPL-2.0-or-later
// Notice of the original file: COPYRIGHT : MONOLITH Inc 1996 All Rights Reserved
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: sprite.cpp (Shogo Mac symbol evidence; LT1 directory unconfirmed).
// Seed: AVP2-Reconstructed src/client/sprite.cpp, licence unclear; copied lines are stored only as pinned copy ranges.
// Evidence: Blood II 2.1 sprite loader, destroy and tracker bodies; Shogo sprite names.
// OURS: LT1 layout adaptation, Sprite_t view spelling, declarations and guard reconstruction.
// Verified: Create/Destroy/InitTracker/UpdateTracker are EXACT_MATCH in Client.exe under the unchanged full-module verifier.
// The cm_AddSharedTexture dependency is bound by call evidence; its implementation is outside this TU.

// SIBLING_SOURCE_GUIDED: base declarations precede the sprite implementation.
#include "bdefs.h"
#include "de_memory.h"
#include "sprite_lt1.h"
#include "file_ref.h"
#include "clientmgr_utils.h"


void spr_Destroy(Sprite_t *pSprite)
{
    unsigned long i;
    if(pSprite->m_Anims)
    {
        for(i = 0; i < pSprite->m_nAnims; ++i)
		{
			if(pSprite->m_Anims[i].m_Frames)
				dfree(pSprite->m_Anims[i].m_Frames);
			}
        dfree(pSprite->m_Anims);
    }
    dfree(pSprite);
}

void spr_InitTracker(SpriteTracker_t *pTracker, Sprite_t *pSprite)
{
	pTracker->m_pSprite = pSprite;
    pTracker->m_pCurAnim = pSprite->m_Anims;
	if(pTracker->m_pCurAnim->m_nFrames > 0)
    {
        pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_Frames;
	pTracker->m_MsCurTime = 0;
        pTracker->m_Flags = 3;
    }
    else
    {
        pTracker->m_pCurFrame = 0;
	pTracker->m_MsCurTime = 0;
        pTracker->m_Flags = 3;
    }
}

void spr_UpdateTracker(SpriteTracker_t *pTracker, unsigned long msFrameTime)
{
    SpriteAnim_t *pAnim = pTracker->m_pCurAnim;
    unsigned long nTicksPerFrame;
    if(pAnim)
    {
        if(pAnim->m_AnimLength)
        {
    if(pTracker->m_Flags & 1)
        pTracker->m_MsCurTime += msFrameTime;
    if(pTracker->m_MsCurTime >= pAnim->m_AnimLength && !(pTracker->m_Flags & 2))
        pTracker->m_MsCurTime = pAnim->m_AnimLength - 1;
    else
        pTracker->m_MsCurTime %= pAnim->m_AnimLength;
    nTicksPerFrame = 1000 / pAnim->m_FrameRate;
    pTracker->m_pCurFrame = pAnim->m_Frames +
        ((pTracker->m_MsCurTime / nTicksPerFrame) % pAnim->m_nFrames);
        }
        else
            pTracker->m_pCurFrame = 0;
    }
}

// OURS: LT1 loader declarations; FileRef_t is the sibling native type, measured 12-byte layout.
#include "bdefs.h"
#include "dstream.h"
#include <string.h>
class CClientMgr;
struct SharedTexture;
typedef FileRef_t FileRef;
enum { FILE_CLIENTFILE = 1 };

Sprite_t* spr_Create(CClientMgr *pClientMgr, DStream *pStream)
{
	unsigned long nFrames, nFrameRate, bTransparent, bTranslucent, colourKey;
	unsigned long i, iAnim;
	char s[1024];
	Sprite_t *pSprite;
	SpriteAnim_t *pAnim;
	unsigned short strLen;
	FileRef ref;

	// Setup the Sprite.
	pSprite = (Sprite_t*)dalloc(sizeof(Sprite_t));
	memset(pSprite, 0, sizeof(Sprite_t));
	*(Sprite_t **)(pSprite->m_Link + 8) = pSprite;

	// Read in the animations
	pSprite->m_nAnims = 1;  // Sprites only get one animation currently...
	pSprite->m_Anims = (SpriteAnim_t*)dalloc(sizeof(SpriteAnim_t) * pSprite->m_nAnims);
	memset(pSprite->m_Anims, 0, sizeof(SpriteAnim_t) * pSprite->m_nAnims);

	for(iAnim=0; iAnim < pSprite->m_nAnims; iAnim++)
	{
		pAnim = &pSprite->m_Anims[iAnim];

		STREAM_READ(nFrames);
		STREAM_READ(nFrameRate);
		STREAM_READ(bTransparent);
		STREAM_READ(bTranslucent);
		STREAM_READ(colourKey);

		// Allocate array for resource ID's
		pAnim->m_Frames = (SpriteEntry_t*)dalloc(sizeof(SpriteEntry_t) * nFrames);

		// Record the name of the animation
		strncpy(pAnim->m_Name, "Untitled", sizeof(pAnim->m_Name) - 1);

		// Set the number of frames in this animation to zero
		pAnim->m_nFrames = nFrames;
		pAnim->m_FrameRate = nFrameRate;
		pAnim->m_AnimLength = (1000 / nFrameRate) * nFrames;
		pAnim->m_Keyed = (unsigned char)bTransparent;
		pAnim->m_Translucent = (unsigned char)bTranslucent;
		pAnim->m_ColourKey = colourKey;

		// Read in the frames for the animation.
		for(i=0; i < nFrames; i++)
		{
			// Read in frame file name
			STREAM_READ(strLen);
			if(strLen > 1000)
			{
				spr_Destroy(pSprite);
				return 0;
			}

			pStream->Read(s, strLen);
			s[strLen] = 0;

			ref.m_FileType = FILE_CLIENTFILE;
			ref.m_pFilename = s;
			pAnim->m_Frames[i].m_Value = (unsigned long)cm_AddSharedTexture(pClientMgr, &ref);
		}
	}

	if(pStream->ErrorStatus() != LT_OK)
	{
		spr_Destroy(pSprite);
		return 0;
	}
	else
	{
		return pSprite;
	}
}


