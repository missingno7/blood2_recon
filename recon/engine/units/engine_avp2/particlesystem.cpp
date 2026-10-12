// particlesystem.cpp -- ordinary native LT1 particle-system recovery.
// Source family: AVP2-Reconstructed src/client/particlesystem.cpp, commit
// 589e337b99e89de37529e1d7cc41999ea90f3528; Jupiter sibling source and Shogo Mac
// ps_* names/order corroborate ownership. Native Client.exe0x43180..0x43b7b.
// OURS: complete TU-private ParticleSystem_t view; existing ClientDE consumed fields
// and native instructions establish offsets. No later alpha/size/total-lifetime fields.
// No shared header edits, template body duplication or force-placement techniques.
#define __LT1_PACKET_MEMBERS__   // OURS: packet.h TU-context guard (full LT1 CPacket member set; Shogo Linux symbols)
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include "clientmgr_lt1.h"
#include "client_de.h"
#include "sprite_lt1.h"
#include "dutil.h"
#include "struct_bank.h"

struct FileRef_t { int m_FileType; char *m_pFilename; unsigned short m_FileID; };
typedef FileRef_t FileRef;
typedef struct PSParticle_t : public DEParticle
{
    DVector m_Pos;
    float m_Lifetime;
    PSParticle_t *m_pPrev;
} PSParticle;
typedef struct ParticleSystem_t : public DObject
{
    PSParticle m_ParticleHead;       // +128
    StructBank *m_pParticleBank;     // +158
    SharedTexture *m_pCurTexture;    // +15c
    DBYTE m_SoftwareR, m_SoftwareG, m_SoftwareB, m_Unknown163;
    Sprite_t *m_pSprite;            // +164
    SpriteTracker_t m_SpriteTracker;// +168, sizeof14
    DVector m_SystemCenter;         // +17c
    float m_SystemRadius;           // +188
    DVector m_OldCenter;            // +18c
    float m_OldRadius;              // +198
    DDWORD m_nParticles, m_nChangedParticles; // +19c,1a0
    DVector m_MinPos, m_MaxPos;     // +1a4,1b0
    float m_GravityAccel, m_ParticleRadius; // +1bc,1c0
    DDWORD m_PSFlags;              // +1c4
} ParticleSystem;
LT1_CHECKSIZE(PSParticle_t,0x30)
LT1_CHECKOFFSET(ParticleSystem_t,m_pCurTexture,0x15c)
LT1_CHECKOFFSET(ParticleSystem_t,m_SpriteTracker,0x168)
LT1_CHECKOFFSET(ParticleSystem_t,m_SystemCenter,0x17c)
LT1_CHECKOFFSET(ParticleSystem_t,m_MinPos,0x1a4)
LT1_CHECKSIZE(ParticleSystem_t,0x1c8)
extern DRESULT LoadSprite(CClientMgr*,FileRef_t*,Sprite_t**);
extern SharedTexture *cm_AddSharedTexture(CClientMgr*,FileRef_t*);
extern DBOOL ci_IntersectSegment(ClientIntersectQuery*,ClientIntersectInfo*);
void ps_UpdateParticleBoundingBox(ParticleSystem*);
#define VINTERP(dest,v1,v2,t1,t2,t3) (dest).Init((v1).x+((v2).x-(v1).x)*(t1),(v1).y+((v2).y-(v1).y)*(t2),(v1).z+((v2).z-(v1).z)*(t3));

// Stretch the bounding box to fit the vector's position (Talon ignores the particle size).
inline void ps_UpdateBox(ParticleSystem *pSystem, DVector *pPos)
{
	if(pPos->x < pSystem->m_MinPos.x)	pSystem->m_MinPos.x = pPos->x;
	if(pPos->y < pSystem->m_MinPos.y)	pSystem->m_MinPos.y = pPos->y;
	if(pPos->z < pSystem->m_MinPos.z)	pSystem->m_MinPos.z = pPos->z;
	if(pPos->x > pSystem->m_MaxPos.x)	pSystem->m_MaxPos.x = pPos->x;
	if(pPos->y > pSystem->m_MaxPos.y)	pSystem->m_MaxPos.y = pPos->y;
	if(pPos->z > pSystem->m_MaxPos.z)	pSystem->m_MaxPos.z = pPos->z;
}

// Remove a particle.
inline void ps_RemoveParticle(ParticleSystem *pSystem, PSParticle *pParticle)
{
	pParticle->m_pPrev->m_pNext = (PSParticle*)pParticle->m_pNext;
	((PSParticle*)pParticle->m_pNext)->m_pPrev = pParticle->m_pPrev;
	sb_Free((StructBank*)pSystem->m_pParticleBank, pParticle);
	pSystem->m_nParticles--;
}

// Add a particle.
inline PSParticle* ps_AddParticle(ParticleSystem *pSystem, DVector *pPos, DVector *pColor, DVector *pVel, float lifeTime)
{
	PSParticle *pParticle;

	pParticle = (PSParticle*)sb_Allocate((StructBank*)pSystem->m_pParticleBank);
	if(!pParticle)
		return NULL;

	ps_UpdateBox(pSystem, pPos);

	// Member-wise VEC_COPY (DVector.h) matches the native copies; struct assignment emits a base lea first.
	VEC_COPY(pParticle->m_Pos, *pPos);
	VEC_COPY(pParticle->m_Color, *pColor);
	VEC_COPY(pParticle->m_Velocity, *pVel);
	pParticle->m_Lifetime = lifeTime;

	// Add it to the end of the list.
	pParticle->m_pPrev = pSystem->m_ParticleHead.m_pPrev;
	pParticle->m_pNext = &pSystem->m_ParticleHead;
	((PSParticle*)pParticle->m_pNext)->m_pPrev = pParticle;
	pParticle->m_pPrev->m_pNext = pParticle;

	++pSystem->m_nParticles;
	++pSystem->m_nChangedParticles;
	return pParticle;
}


// AVP2 seed location (not Blood II native): 0x00469710
DRESULT ps_SetTexture(ParticleSystem *pSystem, CClientMgr *pClientMgr, char *pName)
{
	FileRef ref;
	int len;
	char endChars[4];
	DRESULT dResult;

	pSystem->m_pCurTexture = NULL;
	pSystem->m_pSprite = NULL;

	ref.m_FileType = 1;
	ref.m_pFilename = pName;

	len = strlen(pName);
	if(len > 3)
	{
		endChars[0] = pName[len-3];
		endChars[1] = pName[len-2];
		endChars[2] = pName[len-1];
		endChars[3] = 0;

		if(du_UpperStrcmp(endChars, "DTX"))
		{
			pSystem->m_pCurTexture = cm_AddSharedTexture(pClientMgr, &ref);
		}
		else if(du_UpperStrcmp(endChars, "SPR"))
		{
			dResult = LoadSprite(pClientMgr, &ref, &pSystem->m_pSprite);
			if(dResult != LT_OK)
				return dResult;

			spr_InitTracker((SpriteTracker_t*)&pSystem->m_SpriteTracker, pSystem->m_pSprite);
			if(((SpriteTracker_t*)&pSystem->m_SpriteTracker)->m_pCurFrame)
				pSystem->m_pCurTexture = (SharedTexture*)((SpriteTracker_t*)&pSystem->m_SpriteTracker)->m_pCurFrame->m_Value;
		}
	}

	return LT_OK;
}


// AVP2 seed location (not Blood II native): 0x00469810
void ps_AddParticles(ParticleSystem *pSystem, DDWORD nParticles,
					DVector *minOffset, DVector *maxOffset,
					DVector *minVel, DVector *maxVel,
					DVector *minColor, DVector *maxColor,
					float minLifetime, float maxLifetime )
{
	DDWORD		i;
	float		t[6];
	DVector	offset, vel, color;
	float		lifeTime;

	for(i=0; i < nParticles; i++)
	{
		t[0] = (float)rand() / RAND_MAX;
		t[1] = (float)rand() / RAND_MAX;
		t[2] = (float)rand() / RAND_MAX;
		t[3] = (float)rand() / RAND_MAX;
		t[4] = (float)rand() / RAND_MAX;
		t[5] = (float)rand() / RAND_MAX;

		VINTERP(offset, (*minOffset), (*maxOffset), t[0], t[1], t[2]);
		VINTERP(vel, (*minVel), (*maxVel), t[3], t[4], t[5]);
		VINTERP(color, (*minColor), (*maxColor), t[0], t[5], t[3]);
		lifeTime = minLifetime + (maxLifetime-minLifetime) * t[3];

		ps_AddParticle(pSystem, &offset, &color, &vel, lifeTime);
	}
}


// AVP2 seed location (not Blood II native): 0x00469b00
void ps_UpdateParticles(ParticleSystem *pSystem, float t)
{
	ClientIntersectQuery iQuery;
	ClientIntersectInfo iInfo;
	// Member-wise VEC_COPY (DVector.h) matches the native copy of m_Pos; struct initialization emits a base lea first.
	DVector basePos;
	VEC_COPY(basePos, pSystem->m_Pos);
	DDWORD flags = pSystem->m_PSFlags;

	// See if this is a dumb particle system. If it is, bail.
	if(flags & PS_DUMB)
		return;

	float gravityAccel = t * pSystem->m_GravityAccel;

	// Take one of 2 loops.
	PSParticle *pParticle = (PSParticle*)pSystem->m_ParticleHead.m_pNext;
	PSParticle *pEnd = &pSystem->m_ParticleHead;
	PSParticle *pNext;

	if(flags & PS_NEVERDIE)
	{
		while(pParticle != pEnd)
		{
			pParticle->m_Pos.x += pParticle->m_Velocity.x * t;
			pParticle->m_Pos.y += pParticle->m_Velocity.y * t;
			pParticle->m_Pos.z += pParticle->m_Velocity.z * t;
			ps_UpdateBox(pSystem, &pParticle->m_Pos);
			pParticle->m_Velocity.y += gravityAccel;

			pParticle = (PSParticle*)pParticle->m_pNext;
		}
	}
	else
	{
		while(pParticle != pEnd)
		{
			pParticle->m_Lifetime -= t;
			if(pParticle->m_Lifetime < 0.0f)
			{
				pNext = (PSParticle*)pParticle->m_pNext;
				ps_RemoveParticle(pSystem, pParticle);
				pParticle = pNext;
				continue;
			}

			pParticle->m_Pos.x += pParticle->m_Velocity.x * t;
			pParticle->m_Pos.y += pParticle->m_Velocity.y * t;
			pParticle->m_Pos.z += pParticle->m_Velocity.z * t;
			ps_UpdateBox(pSystem, &pParticle->m_Pos);
			pParticle->m_Velocity.y += gravityAccel;

			pParticle = (PSParticle*)pParticle->m_pNext;
		}
	}

	// Bounce the particles.
	if(flags & PS_BOUNCE)
	{
		VEC_COPY(iQuery.m_From, basePos);
		VEC_COPY(iQuery.m_To, iQuery.m_From);
		iQuery.m_To.y -= 400.0f;

		if(ci_IntersectSegment(&iQuery, &iInfo))
		{
			float yCoord = iInfo.m_Plane.m_Normal.y * iInfo.m_Plane.m_Dist;
			yCoord -= basePos.y;

			pParticle = (PSParticle*)pSystem->m_ParticleHead.m_pNext;
			pEnd = &pSystem->m_ParticleHead;
			while(pParticle != pEnd)
			{
				if(pParticle->m_Velocity.y < 0.0f)
				{
					if(pParticle->m_Pos.y < yCoord)
					{
						pParticle->m_Pos.y = yCoord;
						pParticle->m_Velocity.y = pParticle->m_Velocity.y * -0.5f;
					}
				}

				pParticle = (PSParticle*)pParticle->m_pNext;
			}
		}
	}
}


// Native frame is one 12-byte halfBox (sub esp,0xc): Max-Min goes straight into halfBox, then the 0.5f scale.
// AVP2 seed location (not Blood II native): 0x00469ea0. OURS: VEC_* macros (no operator temporaries, no vSize local).
void ps_UpdateParticleBoundingBox(ParticleSystem *pSystem)
{
	DVector halfBox;
	VEC_SUB(halfBox, pSystem->m_MaxPos, pSystem->m_MinPos);
	VEC_MULSCALAR(halfBox, halfBox, 0.5f);

	VEC_ADD(pSystem->m_SystemCenter, pSystem->m_MinPos, halfBox);
	VEC_ADD(pSystem->m_SystemCenter, pSystem->m_SystemCenter, pSystem->m_Pos);

	pSystem->m_SystemRadius = VEC_MAG(halfBox);
}


// AVP2 seed location (not Blood II native): 0x00469fc0
void ps_StartUpdatingPositions(ParticleSystem *pSystem)
{
	// Member-wise VEC_COPY (DVector.h) matches the native eax-relative copy; plain struct assignment adds lea/push.
	VEC_COPY(pSystem->m_OldCenter, pSystem->m_SystemCenter);
	pSystem->m_OldRadius = pSystem->m_SystemRadius;
}


// AVP2 seed location (not Blood II native): 0x00469ff0
BOOL ps_EndUpdatingPositions(ParticleSystem *pSystem)
{
	ps_UpdateParticleBoundingBox(pSystem);

	if(pSystem->m_OldCenter.x != pSystem->m_SystemCenter.x ||
		pSystem->m_OldCenter.y != pSystem->m_SystemCenter.y ||
		pSystem->m_OldCenter.z != pSystem->m_SystemCenter.z ||
		pSystem->m_SystemRadius > pSystem->m_OldRadius)
	{
		return DTRUE;
	}

	return DFALSE;
}


// AVP2 seed location (not Blood II native): 0x0046a060
void ps_OptimizeParticles(ParticleSystem *pSystem)
{
	PSParticle *pCur;

	// Native: the empty-list test and the else-branch share one head.next load, and the
	// Init stores use VEC_INIT (z,y,x order); -MinPos folds to the literal -100000.0f.
	if(pSystem->m_ParticleHead.m_pNext == &pSystem->m_ParticleHead)
	{
		VEC_INIT(pSystem->m_MinPos);
		VEC_INIT(pSystem->m_MaxPos);
		VEC_INIT(pSystem->m_SystemCenter);
		pSystem->m_SystemRadius = 1.0f;
	}
	else
	{
		pCur = (PSParticle*)pSystem->m_ParticleHead.m_pNext;
		pSystem->m_MinPos.Init(100000.0f, 100000.0f, 100000.0f);
		pSystem->m_MaxPos.Init(-100000.0f, -100000.0f, -100000.0f);
		while(pCur != &pSystem->m_ParticleHead)
		{
			if (pCur->m_Pos.x < pSystem->m_MinPos.x)	pSystem->m_MinPos.x = pCur->m_Pos.x;
			if (pCur->m_Pos.y < pSystem->m_MinPos.y)	pSystem->m_MinPos.y = pCur->m_Pos.y;
			if (pCur->m_Pos.z < pSystem->m_MinPos.z)	pSystem->m_MinPos.z = pCur->m_Pos.z;

			if (pCur->m_Pos.x > pSystem->m_MaxPos.x)	pSystem->m_MaxPos.x = pCur->m_Pos.x;
			if (pCur->m_Pos.y > pSystem->m_MaxPos.y)	pSystem->m_MaxPos.y = pCur->m_Pos.y;
			if (pCur->m_Pos.z > pSystem->m_MaxPos.z)	pSystem->m_MaxPos.z = pCur->m_Pos.z;

			pCur = (PSParticle*)pCur->m_pNext;
		}

		ps_UpdateParticleBoundingBox(pSystem);
	}
}
