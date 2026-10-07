// shellnet.cpp -- CClientShell's network side: the server-to-client packet handlers, the update
// unpacking and the handler table. Blood II 2.1 Client.exe 0x590a0..0x5ce4f (client only; link order
// shellbind.cpp < shellnet.cpp < slmessagehelper.cpp).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/client/shellnet.cpp (LT2.2 Talon,
//   byte-matched VC6 decompilation; structure, handler set, most names) back-evolved to LT1 from the
//   Client.exe code. Jupiter runtime/client/src/shellnet.cpp (secondary evidence: ReadEndPacket,
//   m_ServerPeriod, g_CV_UpdateRate) was read, not copied.
// Original file name: shellnet.cpp (Jupiter/AVP2 name; the LT1 evidence -- the Mac Shogo client's
//   traceback symbols, build/sibling_symbols/pef_retail10_2000-11_Shogo.json -- lists these functions as one
//   block in this order: SwitchModelAnim .. CClientShell::GetClientObject).
// Names: the Mac Shogo client symbols (SwitchModelAnim, PrintPacketDebugInfo, UnpackObjectChange,
//   ReadNewObjectInfo, OnYourIDPacket, OnLoadWorldPacket, OnUnloadWorldPacket, ReadPlaySound,
//   ReadNewSoundInfo, ReadObjectRemoves, ReadEndPacket, OnPacketGroupPacket, OnUpdatePacket,
//   ReadSoundSubPacket, ReadObjectSubPacket, OnUpdatePacket_C, OnUnguaranteedUpdatePacket(_C),
//   OnMessagePacket, OnChangeObjectFilenamesPacket, OnConsoleVar, OnSkyDef, OnInstantSpecialEffect,
//   OnClientObjectID, OnPortalFlagsPacket, RelightWorldPoints, w_DoFogLookup, OnFogLightPacket,
//   OnPreloadListPacket, OnNetProtocolVersionPacket, OnCTablePacket, the CClientShell methods, and the
//   callees' names / parameter types); the RETURN_ERROR strings ("OnMessageGroupPacket",
//   "ReadObjectSubPacket", "OnUpdatePacket_C", ...). Handler IDs: InitHandlers' stores into the
//   256-entry table (Client.exe 0x491730).
// LT1 vs the seed: one tracker per model (the animation byte: index | 0x80 looping, a 0..255 percent);
//   SwitchModelAnim checks the index; colors arrive as two bytes of nibbles expanded through
//   CClientShell::m_ColorTable; full-resolution positions / rotations as floats, others through
//   ic_ReadCompressWorldPosition / ic_ReadCompressRotation; attachments are followed by the model's
//   hidden-node list; sounds have no pitch, user data or fading; unguaranteed updates carry the flags in
//   the object ID word and a single animation byte; compression tables (OnCTablePacket) and the _C
//   handlers decompress with Huffman tables sent by the server; the fog light packet relights the
//   world's fog table (no global light, light animations, peer auth, thread loading in LT1).
// Inline budget (VC5 /O2; the decisive evidence for the packet reads): the handlers read through the
//   one-line CPacket accessors ReadByte() / ReadWord() / ReadDWord() / ReadFloat() / WriteByte() (Shogo
//   Linux symbols; packet.h, under this TU's guard), not ReadType directly: each accessor is a free inline
//   site and its ReadType child gets the share (budget - charges) / (1 + pending sites after it), which
//   is why the image calls the FIRST reads of a function out of line and inlines the later ones. With
//   packet.h's ASSERT(( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen) kept as an expression (the
//   StdLith release ASSERT, see GoodLinkList.h below) the ReadType cost equals the original's: the call
//   patterns of all 11 reading functions match the image. CClientMgr::SetupError (inline over
//   cm_SetupError) and CClientShell::GetWorld() (inline) are such sites too (OnUpdatePacket,
//   ReadPlaySound). Function order follows the Mac Shogo symbol order (ReadSoundSubPacket and the inline
//   ReadObjectSubPacket after OnUpdatePacket: OnUpdatePacket's operand order depends on it).
// Ours: the edits, the comments, names marked OURS.
#define __SHELLNET_WORLD__          // OURS: servermgr_lt1.h TU-context guard (WorldBsp_t::m_Polies, the fog table)
#define __PACKET_ACCESSORS__        // OURS: packet.h TU-context guard (CPacket::ReadByte .. WriteByte)
#include <windows.h>
#include <string.h>
#include "GoodLinkList.h"           // OURS (context hypothesis): the released StdLith header defines the release
                                    //   ASSERT as an empty object-like macro, so ASSERT(x) leaves the expression
                                    //   (x) in inline bodies -- it counts in VC's inline budget (packet.h ReadType)
#include "clientmgr_lt1.h"
#include "clientshell_de.h"
#include "concommand.h"
#include "streamsim.h"

#define SMSG_NETPROTOCOLVERSION		4
#define SMSG_UNLOADWORLD			5
#define SMSG_LOADWORLD				6
#define SMSG_CLIENTOBJECTID			7
#define SMSG_UPDATE					8
#define SMSG_UPDATE_C				9		// OURS (compressed update)
#define SMSG_UNGUARANTEEDUPDATE		10
#define SMSG_UNGUARANTEEDUPDATE_C	11		// OURS
#define SMSG_YOURID					12
#define SMSG_MESSAGE				13
#define SMSG_PACKETGROUP			14
#define SMSG_CHANGEOBJECTFILENAMES	15
#define SMSG_CONSOLEVAR				16
#define SMSG_SKYDEF					17
#define SMSG_INSTANTSPECIALEFFECT	18
#define SMSG_PORTALFLAGS			19
#define SMSG_FOGLIGHT				20		// OURS
#define SMSG_PRELOADLIST			21
#define SMSG_CTABLE					22		// OURS

// LT1 client-to-server packet IDs (Talon's plus 30; S_Net.cpp).
#define CMSG_GOODBYE				36
#define CMSG_CONNECTSTAGE			39

#define DE_NETVERSION				5		// OURS: name (Talon LT_NETVERSION 6)

#define LTEVENT_DISCONNECT			1

#define FILE_SERVERFILE				2		// (A) name

#define TYPECODE_SOUND				4		// (A) name

void cs_UnloadWorld(CClientShell *pShell);		// Client.exe 0x11430 (S)

// The debug packet level console variable (Client.exe 0x4902cc, (A) name).
extern int g_bDebugPackets;
// The server's update rate console variable (Client.exe 0x48776c; Jupiter name).
extern int g_CV_UpdateRate;

// Object change flags (CF_).
#define CF_NEWOBJECT		(1<<0)
#define CF_POSITION			(1<<1)
#define CF_ROTATION			(1<<2)
#define CF_FLAGS			(1<<3)
#define CF_SCALE			(1<<4)
#define CF_MODELINFO		(1<<5)
#define CF_COLORINFO		(1<<6)
#define CF_OTHER			(1<<7)		// More change flags follow.
#define CF_ATTACHMENTS		(1<<8)
#define CF_TELEPORT			(1<<9)
#define CF_SNAPROTATION		(1<<10)

// Update sub-packet types.
#define UPDATESUB_PLAYSOUND		0
#define UPDATESUB_SOUNDTRACK	1
#define UPDATESUB_OBJECTREMOVES	3

// Unguaranteed update flags (in the object ID word).
#define UUF_ANIMINFO		0x1000
#define UUF_ROT				0x2000
#define UUF_POS				0x4000
#define UUF_YROTATION		0x8000
#define UUF_IDMASK			0x0FFF
#define ID_TIMESTAMP		0xFFFF

// Preload list types.
#define PRELOADTYPE_START		0
#define PRELOADTYPE_END			1
#define PRELOADTYPE_MODEL		2
#define PRELOADTYPE_TEXTURE		3
#define PRELOADTYPE_SPRITE		4
#define PRELOADTYPE_SOUND		5

// Compression table packets (OURS: names).
#define CTABLE_START			0
#define CTABLE_UPDATE			1
#define CTABLE_END				2
#define NUM_CTABLES				2

#define ST_TAGGED				(1<<0)		// (A) name

#define RECORDTYPE_LTOBJECT	1
#define RECORDTYPE_SOUND	2

#define CONRGB(r, g, b)		(((r)<<16) | ((g)<<8) | (b))


// Client-side types (LT1 layouts from this TU's code; names (S) / (A)).
struct FileRef_t				// (S) type name; 12 bytes
{
	int			m_FileType;			// +0x00
	char		*m_pFilename;		// +0x04
	D_WORD		m_FileID;			// +0x08
};
typedef FileRef_t FileRef;

struct FileIdentifier_t;		// (S)
struct Sprite_t;				// (S)

typedef struct InternalObjectSetup_t	// (S) type name
{
	FileRef					m_Filename;		// +0x00
	FileRef					m_SkinName;		// +0x0c
	ObjectCreateStruct		*m_pSetup;		// +0x18
} InternalObjectSetup;

struct SharedTexture
{
	DDWORD		m_Flags;			// +0x00 ST_ (A)
};

#define FOGTABLE_SPACING		400.0f		// OURS: name

typedef struct WorldVertex_t	// OURS: a polygon vertex (0x18 bytes)
{
	DVector		*m_pPoint;			// +0x00
	BYTE		m_Unk_04[0x17 - 4];
	DBYTE		m_FogVal;			// +0x17
} WorldVertex;

typedef struct WorldPoly_t		// (A) name
{
	BYTE		m_Unk_00[0x40];
	D_WORD		m_nVertices;		// +0x40
	D_WORD		m_Unk_42;
	WorldVertex	m_Vertices[1];		// +0x44
} WorldPoly;

struct WorldPortal_t			// WorldBsp_t::m_Portals (0x24 bytes; OURS: name and layout, as s_client.cpp)
{
	BYTE		m_Unk_00[6];
	D_WORD		m_Flags;			// +0x06 (A m_Flags)
	BYTE		m_Unk_08[0x24 - 8];
};

typedef struct Sprite_t Sprite;

// The client sound manager / sound instances (SoundMgr.cpp; (S) names). Slot order OURS.
class CSoundInstance
{
public:
	virtual void		Slot0();		// OURS (stand-ins for the vtable up to SetPosition)
	virtual void		Slot1();
	virtual void		Slot2();
	virtual void		Slot3();
	virtual void		Slot4();
	virtual void		Slot5();
	virtual void		Slot6();
	virtual void		Slot7();
	virtual void		Slot8();
	virtual void		Slot9();
	virtual void		Slot10();
	virtual void		Slot11();
	virtual DRESULT		SetPosition(DVector &vPos, BOOL bTeleport);		// +0x30 (S)
};

class CSoundMgr
{
public:
	class CSoundBuffer*	CreateBuffer(FileIdentifier_t &fileIdent, DDWORD flags);	// Client.exe 0x61de0 (S)
	DRESULT		RemoveInstance(CSoundInstance &soundInstance);				// 0x62010 (S)
	DRESULT		UntagAllSoundBuffers();										// 0x63070 (S)
	DRESULT		RemoveAllUntaggedSoundBuffers();							// 0x630b0 (S)
};

// Other TUs.
DRESULT		cm_RemoveObjectFromClientWorld(CClientMgr *pClientMgr, DObject *pObject);		// Client.exe 0x10050 (S)
DRESULT		cm_AddObjectToClientWorld(CClientMgr *pClientMgr, unsigned short objectID,
				InternalObjectSetup *pSetup, DObject **ppObject, int bMove, int bRotate);	// 0xfeb0 (S)
DRESULT		cm_ScaleObject(CClientMgr *pClientMgr, DObject *pObject, DVector *pNewScale);	// 0x24b0 (S)
DRESULT		cm_RelocateObject(CClientMgr *pClientMgr, DObject *pObject);				// 0x25d0 (S)
void		cm_UpdateModelDims(CClientMgr *pClientMgr, ModelInstance *pInstance);		// 0x25f0 (S)
void		cm_UntagAllTextures(CClientMgr *pClientMgr);								// 0x2160 (S)
SharedTexture* cm_AddSharedTexture(CClientMgr *pClientMgr, FileRef *pRef);				// 0x1f90 (S; LT1 has two arguments)
DRESULT		so_ExtraInit(CClientMgr *pClientMgr, DObject *pObject, InternalObjectSetup *pSetup, int bNewObject);	// 0x58ef0 (S)
DRESULT		LoadSprite(CClientMgr *pClientMgr, FileRef *pRef, Sprite **ppSprite);		// 0x58970 (S)
DRESULT		LoadModel(CClientMgr *pClientMgr, FileRef *pRef, Model **ppModel);		// 0x58b10 (atlas name)
FileIdentifier_t* cf_GetFileIdentifier(ClientFileMgr_t *hFileMgr, FileRef_t *pRef, unsigned char typeCode);	// 0x4690 (S)
void		cf_ProcessPacket(ClientFileMgr_t *hFileMgr, CPacket *pPacket);				// 0x41e0 (S)
DRESULT		pd_OnObjectMove(CClientShell *pShell, DObject *pObject, DVector *pNewPos, int bNew, int bTeleport);			// 0x43d50 (S)
DRESULT		pd_OnObjectRotate(CClientShell *pShell, DObject *pObject, DRotation *pNewRot, int bNew, int bSnap);		// 0x43ed0 (S)
void		trk_SetCurAnim(AnimTracker *pTracker, DDWORD iAnim, DBOOL bAllowTransition);	// 0x1110 (S)
void		trk_SetCurTime(AnimTracker *pTracker, DDWORD curTime, DBOOL bAllowTransition);	// 0x10c0 (S)
void		ic_ReadCompressWorldPosition(CPacket *pPacket, DVector *pVec, struct MainWorld_t *pWorld);	// 0x2a6c0 (S)
void		ic_ReadCompressRotation(CPacket *pPacket, DRotation *pRot);					// 0x2af60 (S)
void		ic_ReadYRotation(CPacket *pPacket, DRotation *pRot);						// 0x2b9b0 (S)
DRESULT		om_CreateAttachment(ObjectMgr *pMgr, DObject *pParent, D_WORD childID, int iSocket,
				DVector *pOffset, DRotation *pRotationOffset, Attachment **ppAttachment);	// 0x42470 (S)
BOOL		pc_UncompressPacket(Huffman *pHuffman, CPacket *pPacket);					// 0x42da0 (S)
void		con_Printf(DDWORD color, int filterLevel, char *pMsg, ...);					// 0x16ca0 (S)
void		con_WhitePrintf(char *pMsg, ...);											// 0x16d00 (S)


// The main list of packet handlers.
typedef DRESULT (*ShellPacketHandlerFn)(CClientShell *pShell, CPacket *pPacket);
struct ShellPacketHandler
{
	ShellPacketHandlerFn	fn;
};
ShellPacketHandler g_ShellHandlers[256];		// Client.exe 0x491730


inline void om_RemoveAttachments(ObjectMgr *pMgr, DObject *pObj)		// (A) objectmgr.h
{
	Attachment *pCur, *pNext;

	pCur = pObj->m_Attachments;
	while(pCur)
	{
		pNext = pCur->m_pNext;
		sb_Free(&pMgr->m_AttachmentBank, pCur);
		pCur = pNext;
	}
	pObj->m_Attachments = DNULL;
}


static DRESULT ReadSoundSubPacket(CClientShell *pShell, CPacket *pPacket, D_WORD objectID, D_WORD flags);


// ------------------------------------------------------------------------- //
// Packet handlers.
// ------------------------------------------------------------------------- //

static DRESULT SwitchModelAnim(CClientShell *pShell, ModelInstance *pInstance, DDWORD animInfo,
	DDWORD nPercent, BOOL bAllowTransition, BOOL bAllowReset)
{
	AnimTracker *pTracker;
	ModelAnim *pAnim;
	DDWORD iAnim;
	BOOL bTransition;

	pTracker = &pInstance->m_AnimTracker;
	bTransition = (pInstance->m_Object.m_Flags & FLAG_ANIMTRANSITION) && bAllowTransition;

	iAnim = animInfo & ~0x80;
	if(iAnim >= pTracker->m_pModel->m_nAnims)
	{
		pShell->m_pClientMgr->SetupError(DE_INVALIDSERVERPACKET);
		RETURN_ERROR_PARAM(1, SwitchModelAnim, DE_INVALIDSERVERPACKET, "Invalid animation index");
}

	pAnim = &pTracker->m_pModel->m_Anims[iAnim];

	// Don't reset if they don't want.
	if(!bAllowReset && iAnim == (DDWORD)(pTracker->m_pCurAnim - pTracker->m_pModel->m_Anims))
		return DE_OK;

	if((DBYTE)(animInfo >> 7) & 1)
		pTracker->m_Flags |= AT_LOOPING;
	else
		pTracker->m_Flags &= ~AT_LOOPING;

	trk_SetCurAnim(pTracker, iAnim, (DBOOL)bTransition);
	cm_UpdateModelDims(pShell->m_pClientMgr, pInstance);
	trk_SetCurTime(pTracker, (pAnim->m_AnimLength * nPercent) / 255, (DBOOL)bTransition);

	return DE_OK;
}


static void PrintPacketDebugInfo(DObject *pObject, DDWORD flags)
{
	if(g_bDebugPackets == 2)
	{
		con_WhitePrintf(g_EmptyString);
		con_WhitePrintf("ObjectID: %d, type %d, flags %d",
			pObject->m_ObjectID, pObject->m_ObjectType, flags);

		if(flags & CF_NEWOBJECT)		con_WhitePrintf("CF_NEWOBJECT");
		if(flags & CF_POSITION)			con_WhitePrintf("CF_POSITION");
		if(flags & CF_ROTATION)			con_WhitePrintf("CF_ROTATION");
		if(flags & CF_FLAGS)			con_WhitePrintf("CF_FLAGS");
		if(flags & CF_SCALE)			con_WhitePrintf("CF_SCALE");
		if(flags & CF_MODELINFO)		con_WhitePrintf("CF_MODELINFO");
		if(flags & CF_COLORINFO)		con_WhitePrintf("CF_COLORINFO");
		if(flags & CF_ATTACHMENTS)		con_WhitePrintf("CF_ATTACHMENTS");
	}
	else if(g_bDebugPackets == 1)
	{
		if(flags & CF_NEWOBJECT)
		{
			con_WhitePrintf(g_EmptyString);
			con_WhitePrintf("ObjectID: %d, type: %d, flags %d",
				pObject->m_ObjectID, pObject->m_ObjectType, flags);
			con_WhitePrintf("CF_NEWOBJECT");
		}
	}
}


static DRESULT UnpackObjectChange(CClientShell *pShell, D_WORD changeFlags, DObject *pObject, CPacket *pPacket)
{
	DVector newPos, newScale, offset;
	DRotation newRot, rotationOffset;
	DDWORD nodeIndex, i, nHiddenNodes;
	DRESULT dResult;
	D_WORD childID;
	DBYTE animInfo;
	DDWORD nPercent;
	DBYTE color[2];
	ModelInstance *pInstance;

	// Do some debug output.
	PrintPacketDebugInfo(pObject, changeFlags);

	// Automatically teleport new objects.
	if(changeFlags & CF_NEWOBJECT)
		changeFlags |= CF_TELEPORT;

	if(changeFlags & CF_MODELINFO)
	{
		if(pObject->m_ObjectType == OT_MODEL)
		{
			animInfo = pPacket->ReadByte();
			nPercent = pPacket->ReadByte();
			dResult = SwitchModelAnim(pShell, (ModelInstance*)pObject, animInfo, nPercent,
				!(changeFlags & CF_NEWOBJECT), TRUE);
			if(dResult != DE_OK)
				return dResult;
		}
		else if(pObject->m_ObjectType == OT_SPRITE)
		{
			((SpriteInstance*)pObject)->m_ClipperPoly = pPacket->ReadDWord();
		}
}

	// Unpack the data.
	if(changeFlags & CF_FLAGS)
{
		// Read in the flags but keep the upper word.
		pObject->m_Flags = pPacket->ReadWord() | (pObject->m_Flags & 0xFFFF0000);
		pObject->m_UserFlags = pPacket->ReadDWord();
	}

	if(changeFlags & CF_COLORINFO)
	{
		color[0] = pPacket->ReadByte();
		color[1] = pPacket->ReadByte();
		pObject->m_ColorR = pShell->m_ColorTable[color[0] & 0x0F];
		pObject->m_ColorG = pShell->m_ColorTable[color[0] >> 4];
		pObject->m_ColorB = pShell->m_ColorTable[color[1] & 0x0F];
		pObject->m_ColorA = pShell->m_ColorTable[color[1] >> 4];

		if(pObject->m_ObjectType == OT_LIGHT)
		{
			((DynamicLight*)pObject)->m_LightRadius = (float)pPacket->ReadWord();

			// Relocate the object in the BSP (if it isn't going to be relocated anyway).
			if(!(changeFlags & CF_SCALE))
				cm_RelocateObject(pShell->m_pClientMgr, pObject);
		}
	}

	if(changeFlags & CF_SCALE)
	{
		newScale.x = pPacket->ReadFloat();
		newScale.y = pPacket->ReadFloat();

		if(pObject->m_ObjectType == OT_SPRITE)
			newScale.z = 1.0f;
		else
			newScale.z = pPacket->ReadFloat();

		cm_ScaleObject(pShell->m_pClientMgr, pObject, &newScale);
	}

	if(changeFlags & (CF_POSITION|CF_TELEPORT))
	{
		if(pObject->m_Flags & FLAG_FULLPOSITIONRES)
		{
			newPos.x = pPacket->ReadFloat();
			newPos.y = pPacket->ReadFloat();
			newPos.z = pPacket->ReadFloat();
		}
		else
		{
			ic_ReadCompressWorldPosition(pPacket, &newPos, pShell->m_pWorld);
		}

		pd_OnObjectMove(pShell, pObject, &newPos, changeFlags & CF_NEWOBJECT, changeFlags & CF_TELEPORT);
	}

	if(changeFlags & (CF_ROTATION|CF_SNAPROTATION))
	{
		if(pObject->m_Flags & FLAG_FULLPOSITIONRES)
		{
			newRot.m_Vec.x = pPacket->ReadFloat();
			newRot.m_Vec.y = pPacket->ReadFloat();
			newRot.m_Vec.z = pPacket->ReadFloat();
			newRot.m_Spin = pPacket->ReadFloat();
		}
		else
		{
			ic_ReadCompressRotation(pPacket, &newRot);
		}

		pd_OnObjectRotate(pShell, pObject, &newRot, changeFlags & CF_NEWOBJECT, changeFlags & (CF_TELEPORT|CF_SNAPROTATION));
	}

	if(changeFlags & CF_ATTACHMENTS)
	{
		// Remove its attachments.
		om_RemoveAttachments(&pShell->m_pClientMgr->m_ObjectMgr, pObject);

		while((childID = pPacket->ReadWord()) != 0xFFFF)
		{
			nodeIndex = pPacket->ReadDWord();
			offset.x = pPacket->ReadFloat();
			offset.y = pPacket->ReadFloat();
			offset.z = pPacket->ReadFloat();
			ic_ReadCompressRotation(pPacket, &rotationOffset);

			om_CreateAttachment(&pShell->m_pClientMgr->m_ObjectMgr, pObject, childID, nodeIndex,
				&offset, &rotationOffset, DNULL);
		}

		// The hidden node list.
		if(pObject->m_ObjectType == OT_MODEL)
		{
	pInstance = (ModelInstance*)pObject;
			if(pInstance->m_HiddenNodes)
			{
				dfree(pInstance->m_HiddenNodes);
				pInstance->m_HiddenNodes = DNULL;
			}

			nHiddenNodes = pPacket->ReadByte();
			if(nHiddenNodes > 0)
			{
				pInstance->m_HiddenNodes = (DBYTE*)dalloc(nHiddenNodes + 1);
				for(i=0; i < nHiddenNodes; i++)
				{
					pInstance->m_HiddenNodes[i] = pPacket->ReadByte();
				}
				pInstance->m_HiddenNodes[nHiddenNodes] = 0xFF;
		}
	}
}

	return DE_OK;
}


// A new object's type, filenames and special effect data.
static DRESULT ReadNewObjectInfo(CPacket *pPacket, InternalObjectSetup *pStruct, CPacket *pSFXData)
{
	BOOL bSFXMessage;
	DBYTE objectType, longSFXMark;

	objectType = pPacket->ReadByte();

	bSFXMessage = (objectType & 0x40);
	longSFXMark = (objectType & 0x80);
	objectType = objectType & 0x3F;

	// Read special effect information.
	if(bSFXMessage)
	{
		if(longSFXMark)
			pSFXData->m_DataLen = pPacket->ReadWord();
		else
			pSFXData->m_DataLen = pPacket->ReadByte();
	}
	else
	{
		pSFXData->m_DataLen = 0;
	}

	if(pSFXData->m_DataLen)
	{
		pPacket->ReadRaw(&pSFXData->m_Data[1], pSFXData->m_DataLen);
		pSFXData->m_DataLen++;
	}

	// Read filename and/or skin name.
	pStruct->m_Filename.m_FileType = FILE_SERVERFILE;
	if(objectType == OT_WORLDMODEL)
	{
		strncpy(pStruct->m_pSetup->m_Filename, pPacket->ReadString(), MAX_CS_FILENAME_LEN);
	}
	else if(objectType == OT_CONTAINER)
	{
		strncpy(pStruct->m_pSetup->m_Filename, pPacket->ReadString(), MAX_CS_FILENAME_LEN);
		pStruct->m_pSetup->m_ContainerCode = pPacket->ReadWord();
	}
	else if(objectType == OT_MODEL)
	{
		pStruct->m_Filename.m_FileID = pPacket->ReadWord();
		pStruct->m_SkinName.m_FileID = pPacket->ReadWord();
		pStruct->m_Filename.m_FileType = FILE_SERVERFILE;
		pStruct->m_SkinName.m_FileType = FILE_SERVERFILE;
	}
	else if(objectType == OT_SPRITE)
	{
		pStruct->m_Filename.m_FileID = pPacket->ReadWord();
		pStruct->m_Filename.m_FileType = FILE_SERVERFILE;
	}

	pStruct->m_pSetup->m_ObjectType = objectType;
	return DE_OK;
}


static DRESULT OnYourIDPacket(CClientShell *pShell, CPacket *pPacket)
{
	pShell->m_ClientID = pPacket->ReadWord();
	pShell->m_bLocal = pPacket->ReadByte();

	con_Printf(CONRGB(250,100,100), 1, "Got ID packet (%d)", pShell->m_ClientID);
	return DE_OK;
}


static DRESULT OnLoadWorldPacket(CClientShell *pShell, CPacket *pPacket)
{
	DRESULT dResult;
	CPacketRef pResponse;

	pShell->m_ClientObjectID = 0xFFFF;

	dResult = pShell->DoLoadWorld(pPacket, FALSE);
	if(dResult == DE_OK)
	{
		// Tell the server we're ready.
		pResponse = packet_Get();
		pPacket = pResponse;
		pPacket->m_Data[0] = CMSG_CONNECTSTAGE;
		pPacket->WriteByte(0);
		pShell->m_pClientMgr->m_NetMgr.SendPacket(pResponse, pShell->m_HostID, MESSAGE_GUARANTEED);
}

	return dResult;
}


static DRESULT OnUnloadWorldPacket(CClientShell *pShell, CPacket *pPacket)
{
	pShell->m_ClientObjectID = 0xFFFF;
	cs_UnloadWorld(pShell);
	return DE_OK;
}


static DRESULT ReadPlaySound(CClientShell *pShell, CPacket *pPacket)
{
	PlaySoundInfo playSoundInfo;
	FileRef playSoundFileRef;
	BOOL bLocalOverride;
	FileIDInfo *pFileIDInfo, fileIDInfoNew;

	PLAYSOUNDINFO_INIT(playSoundInfo);

	playSoundFileRef.m_FileType = FILE_SERVERFILE;
	playSoundFileRef.m_FileID = pPacket->ReadWord();

	// Get the saved fileid info structure...
	pFileIDInfo = pShell->GetClientFileIDInfo(playSoundFileRef.m_FileID);
	if(!pFileIDInfo)
		pFileIDInfo = &fileIDInfoNew;

	pFileIDInfo->m_nChangeFlags = pPacket->ReadByte();

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPLAYSOUNDFLAGS)
	{
		// Only a word's worth of data is needed for flags right now...
		pFileIDInfo->m_wSoundPlaySoundFlags = pPacket->ReadWord();
	}
	playSoundInfo.m_dwFlags = pFileIDInfo->m_wSoundPlaySoundFlags;

	playSoundInfo.m_dwFlags |= PLAYSOUND_CLIENT;
	bLocalOverride = (playSoundInfo.m_dwFlags & PLAYSOUND_CLIENTLOCAL) ? TRUE : FALSE;

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPRIORITY)
		pFileIDInfo->m_nSoundPriority = pPacket->ReadByte();

	playSoundInfo.m_nPriority = pFileIDInfo->m_nSoundPriority;

	if(playSoundInfo.m_dwFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
	{
		// If this is a remote positional sound, then get the radii info...
		if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_RADIUS)
		{
			pFileIDInfo->m_nSoundOuterRadius = pPacket->ReadWord();
			pFileIDInfo->m_nSoundInnerRadius = pPacket->ReadByte();
		}
		playSoundInfo.m_fOuterRadius = (float)pFileIDInfo->m_nSoundOuterRadius;
		playSoundInfo.m_fInnerRadius = (float)pFileIDInfo->m_nSoundInnerRadius * playSoundInfo.m_fOuterRadius * (1.0f / 255.0f);
	}

	if(playSoundInfo.m_dwFlags & PLAYSOUND_CTRL_VOL)
		playSoundInfo.m_nVolume = pPacket->ReadByte();
	else
		playSoundInfo.m_nVolume = 100;

	if(playSoundInfo.m_dwFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
	{
		// If this is a remote positional sound, then get the position...
		if(!bLocalOverride)
		{
			ic_ReadCompressWorldPosition(pPacket, &playSoundInfo.m_vPosition, pShell->GetWorld());
		}
		else
		{
			if(pShell->m_pFrameClientObject)
			{
				VEC_COPY(playSoundInfo.m_vPosition, pShell->m_pFrameClientObject->m_Pos);
			}
			else
			{
				VEC_INIT(playSoundInfo.m_vPosition);
			}
		}
	}

	pShell->m_pClientMgr->PlaySound(&playSoundInfo, &playSoundFileRef, 0.0f);

	return DE_OK;
}


static DRESULT ReadNewSoundInfo(CClientShell *pShell, CPacket *pPacket, PlaySoundInfo *pPlaySoundInfo,
	FileRef *pFileRef, float *pfOffsetTime)
{
	BOOL bLocalOverride;
	FileIDInfo *pFileIDInfo, fileIDInfoNew;
	DDWORD dwOffsetTime;

	PLAYSOUNDINFO_INIT(*pPlaySoundInfo);

	pFileRef->m_FileType = FILE_SERVERFILE;
	pFileRef->m_FileID = pPacket->ReadWord();

	// Get the saved fileid info structure...
	pFileIDInfo = pShell->GetClientFileIDInfo(pFileRef->m_FileID);
	if(!pFileIDInfo)
		pFileIDInfo = &fileIDInfoNew;

	// The fileidinfo change flags indicate which pieces of information were sent.  Most of the time,
	// the info doesn't change for a particular file id.
	pFileIDInfo->m_nChangeFlags = pPacket->ReadByte();

	// Only a word's worth of data is needed for flags right now...
	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPLAYSOUNDFLAGS)
		pFileIDInfo->m_wSoundPlaySoundFlags = pPacket->ReadWord();

	pPlaySoundInfo->m_dwFlags = pFileIDInfo->m_wSoundPlaySoundFlags;

	bLocalOverride = (pPlaySoundInfo->m_dwFlags & PLAYSOUND_CLIENTLOCAL) ? TRUE : FALSE;

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPRIORITY)
		pFileIDInfo->m_nSoundPriority = pPacket->ReadByte();

	pPlaySoundInfo->m_nPriority = pFileIDInfo->m_nSoundPriority;

	if(pPlaySoundInfo->m_dwFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
	{
		// If this is a remote positional sound, then get the radii info...
		if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_RADIUS)
		{
			pFileIDInfo->m_nSoundOuterRadius = pPacket->ReadWord();
			pFileIDInfo->m_nSoundInnerRadius = pPacket->ReadByte();
		}
		pPlaySoundInfo->m_fOuterRadius = (float)pFileIDInfo->m_nSoundOuterRadius;
		pPlaySoundInfo->m_fInnerRadius = (float)pFileIDInfo->m_nSoundInnerRadius * pPlaySoundInfo->m_fOuterRadius * (1.0f / 255.0f);
	}

	if(pPlaySoundInfo->m_dwFlags & PLAYSOUND_CTRL_VOL)
		pPlaySoundInfo->m_nVolume = pPacket->ReadByte();
	else
		pPlaySoundInfo->m_nVolume = 100;

	if(pPlaySoundInfo->m_dwFlags & PLAYSOUND_TIMESYNC)
	{
		dwOffsetTime = pPacket->ReadByte();
		if(dwOffsetTime == 0xFF)
			dwOffsetTime = pPacket->ReadDWord();

		*pfOffsetTime = dwOffsetTime * 0.001f;
	}
	else
	{
		*pfOffsetTime = 0;
	}

	if(bLocalOverride)
	{
		if(pShell->m_pFrameClientObject)
		{
			VEC_COPY(pPlaySoundInfo->m_vPosition, pShell->m_pFrameClientObject->m_Pos);
		}
		else
		{
			VEC_INIT(pPlaySoundInfo->m_vPosition);
		}
	}

	return DE_OK;
}


static DRESULT ReadObjectRemoves(CClientShell *pShell, CPacket *pPacket)
{
	D_WORD id;
	DRecord *pRecord;
	CClientMgr *pClientMgr;

	pClientMgr = pShell->m_pClientMgr;

	// Remove all the objects listed here.
	while(pPacket->NumBytesToRead() > 0)
	{
		id = pPacket->ReadWord();

		if(g_bDebugPackets == 1)
			con_WhitePrintf("Remove id %d", id);

		pRecord = cm_FindRecord(pClientMgr, id);
		if(pRecord && pRecord->m_pRecordData)
		{
			if(pRecord->m_nRecordType == RECORDTYPE_LTOBJECT)
			{
				cm_RemoveObjectFromClientWorld(pClientMgr, (DObject*)pRecord->m_pRecordData);
			}
			else
			{
				GetSoundMgr()->RemoveInstance(*(CSoundInstance*)pRecord->m_pRecordData);
			}
		}
	}

	return DE_OK;
}


static DRESULT ReadEndPacket(CClientShell *pShell, CPacket *pPacket)
{
	float newTime;

	newTime = pPacket->ReadFloat();
	if(newTime > pShell->m_GameTime)
	{
		pShell->m_GameTime = newTime;
	}

	// Update our server period estimate.
	pShell->m_ServerPeriod = 1.0f / g_CV_UpdateRate;

	return DE_OK;
}


static DRESULT OnPacketGroupPacket(CClientShell *pShell, CPacket *pPacket)
{
	CPacketRef pSubPacket;
	D_WORD nLength;
	DBYTE packetID;
	DRESULT dResult;

	pSubPacket = packet_Get();

	while(pPacket->NumBytesToRead() > 0)
	{
		nLength = pPacket->ReadByte();
		if((int)nLength > pPacket->NumBytesToRead())
		{
			pShell->m_pClientMgr->SetupError(DE_INVALIDSERVERPACKET);
			RETURN_ERROR_PARAM(1, OnMessageGroupPacket, DE_INVALIDSERVERPACKET, "invalid packet");
		}
		else if(nLength == 0)
		{
			// (This signals the end of the grouped packets).
			return DE_OK;
		}

		// Set up a sub-packet.
		pSubPacket->Init(nLength, MAX_PACKET_LEN);
		pPacket->ReadRaw(pSubPacket->m_Data.GetArray(), nLength);
		pSubPacket->m_DataLen = nLength;
		pSubPacket->m_ReadWritePos = 1;

		packetID = pSubPacket->GetPacketID();
		if(g_ShellHandlers[packetID].fn)
		{
			dResult = g_ShellHandlers[packetID].fn(pShell, pSubPacket);
			if(dResult != DE_OK)
				return dResult;
		}
	}

	return DE_OK;
}


inline DRESULT ReadObjectSubPacket(CClientShell *pShell, CPacket *pPacket, D_WORD objectID, D_WORD flags);


// Processes an update packet.  Any errors generated in here will cause
// a disconnection from the server.
static DRESULT OnUpdatePacket(CClientShell *pShell, CPacket *pPacket)
{
	D_WORD flags, objectID;
	DBYTE subType;
	DRESULT dResult;

	// Debug output..
	if(g_bDebugPackets > 3)
	{
		con_WhitePrintf("Update packet with game time %f", pShell->m_GameTime);
		con_WhitePrintf(g_EmptyString);
	}

	// The grouped sub-packets come first.
	dResult = OnPacketGroupPacket(pShell, pPacket);
	if(dResult != DE_OK)
		return dResult;

	while(pPacket->NumBytesToRead() > 0)
	{
		flags = pPacket->ReadByte();

		// Get more change flags if there are any.
		if(flags & CF_OTHER)
			flags |= (D_WORD)pPacket->ReadByte() << 8;

		// Object identification.
		if(flags)
		{
			objectID = pPacket->ReadWord();
			dResult = ReadObjectSubPacket(pShell, pPacket, objectID, flags);
			if(dResult != DE_OK)
				return dResult;
		}
		else
		{
			subType = pPacket->ReadByte();

			if(subType == UPDATESUB_PLAYSOUND)
			{
				dResult = ReadPlaySound(pShell, pPacket);
				if(dResult != DE_OK)
					return dResult;
			}
			else if(subType == UPDATESUB_SOUNDTRACK)
			{
				flags = pPacket->ReadByte();

				// Object identification.
				objectID = pPacket->ReadWord();
				dResult = ReadSoundSubPacket(pShell, pPacket, objectID, flags);
				if(dResult != DE_OK)
					return dResult;
			}
			else if(subType == UPDATESUB_OBJECTREMOVES)
			{
				dResult = ReadObjectRemoves(pShell, pPacket);
				if(dResult != DE_OK)
					return dResult;
			}
			else
			{
				pShell->m_pClientMgr->SetupError(DE_INVALIDSERVERPACKET);
				RETURN_ERROR(1, OnUpdatePacket, DE_INVALIDSERVERPACKET);
			}
		}
	}

	return DE_OK;
}


// Reads one object's update out of the packet.
inline DRESULT ReadObjectSubPacket(CClientShell *pShell, CPacket *pPacket, D_WORD objectID, D_WORD flags)
{
	DObject *pObject;
	DRESULT dResult;
	DRecord *pRecord;
	ClientShellDE *pClientShell;
	CPacketRef cSFXData;
	ObjectCreateStruct createStruct;
	InternalObjectSetup objectSetup;

	cSFXData = packet_Get();
	objectSetup.m_pSetup = &createStruct;
	pObject = DNULL;

	if(flags & CF_NEWOBJECT)
	{
		// If it already exists (which it really shouldn't), then get rid of the old object.
		if(objectID == 0xFFFF)
		{
			pObject = DNULL;
		}
		else
		{
			// Get rid of a previous object, if there is one.
			pRecord = cm_FindRecord(pShell->m_pClientMgr, objectID);
			if(pRecord && pRecord->m_pRecordData)
			{
				if(pRecord->m_nRecordType == RECORDTYPE_LTOBJECT)
				{
					cm_RemoveObjectFromClientWorld(pShell->m_pClientMgr, (DObject*)pRecord->m_pRecordData);
				}
				else
				{
					GetSoundMgr()->RemoveInstance(*(CSoundInstance*)pRecord->m_pRecordData);
				}
			}
		}

		INIT_OBJECTCREATESTRUCT(createStruct);
		ReadNewObjectInfo(pPacket, &objectSetup, cSFXData);

		// Add the object.  If a new position is coming or a new rotation, then we'll take care of that later...
		dResult = cm_AddObjectToClientWorld(pShell->m_pClientMgr, objectID, &objectSetup, &pObject,
			!(flags & CF_POSITION), !(flags & CF_ROTATION));
		if(dResult != DE_OK)
			return dResult;
	}
	else
	{
		pObject = cm_FindObject(pShell->m_pClientMgr, objectID);
		if(!pObject)
		{
			pShell->m_pClientMgr->SetupError(DE_INVALIDSERVERPACKET);
			RETURN_ERROR(1, ReadObjectSubPacket, DE_INVALIDSERVERPACKET);
		}
	}

	if(pObject)
	{
		dResult = UnpackObjectChange(pShell, flags, pObject, pPacket);
		if(dResult != DE_OK)
			return dResult;

		// If it was a new object and had special effect info, notify the client shell.
		if(flags & CF_NEWOBJECT)
		{
			if(cSFXData->m_DataLen > 0)
			{
				pClientShell = pShell->m_pClientMgr->m_pClientShell;
				if(pClientShell)
				{
					cSFXData->m_ReadWritePos = 1;
					pShell->m_pClientMgr->SetupPacket(cSFXData);
					pClientShell->SpecialEffectNotify(pClientShell, pObject, &cSFXData->m_Message);
				}
			}
		}
	}

	return DE_OK;
}


static DRESULT ReadSoundSubPacket(CClientShell *pShell, CPacket *pPacket, D_WORD objectID, D_WORD flags)
{
	CSoundInstance *pSoundInst;
	DRecord *pRecord;
	FileRef fileRef;
	float fOffsetTime;
	PlaySoundInfo playSoundInfo;

	pSoundInst = DNULL;

	if(flags & CF_NEWOBJECT)
	{
		// If it already exists (which it really shouldn't), then get rid of the old object.
		if(objectID != 0xFFFF)
		{
			// Get rid of a previous sound, if there is one.
			pRecord = cm_FindRecord(pShell->m_pClientMgr, objectID);
			if(pRecord && pRecord->m_pRecordData)
			{
				if(pRecord->m_nRecordType == RECORDTYPE_LTOBJECT)
				{
					cm_RemoveObjectFromClientWorld(pShell->m_pClientMgr, (DObject*)pRecord->m_pRecordData);
				}
				else
				{
					GetSoundMgr()->RemoveInstance(*(CSoundInstance*)pRecord->m_pRecordData);
				}
			}
		}

		ReadNewSoundInfo(pShell, pPacket, &playSoundInfo, &fileRef, &fOffsetTime);

		playSoundInfo.m_hSound = (HSOUNDDE)objectID;
	}
	else
	{
		// The playsound may have failed, which is not fatal...
		pRecord = cm_FindRecord(pShell->m_pClientMgr, objectID);
		if(pRecord && pRecord->m_pRecordData && pRecord->m_nRecordType == RECORDTYPE_SOUND)
			pSoundInst = (CSoundInstance*)pRecord->m_pRecordData;
	}

	// Object sound is attached to had a change of position.  This flag isn't set if the sound is
	// attached to the client object...
	if(flags & CF_POSITION)
	{
		ic_ReadCompressWorldPosition(pPacket, &playSoundInfo.m_vPosition, pShell->m_pWorld);

		if(pSoundInst)
			pSoundInst->SetPosition(playSoundInfo.m_vPosition, FALSE);
	}

	if(flags & CF_NEWOBJECT)
		g_pClientMgr->PlaySound(&playSoundInfo, &fileRef, fOffsetTime);

	return DE_OK;
}


// Processes a compressed update packet.
static DRESULT OnUpdatePacket_C(CClientShell *pShell, CPacket *pPacket)
{
	if(!pShell->m_pCompressTables[0])
	{
		RETURN_ERROR_PARAM(1, OnUpdatePacket_C, DE_INVALIDSERVERPACKET, "Missing compression table");
	}

	if(pc_UncompressPacket(pShell->m_pCompressTables[0], pPacket))
	{
		return OnUpdatePacket(pShell, pPacket);
	}
	else
	{
		RETURN_ERROR_PARAM(1, OnUpdatePacket_C, DE_INVALIDSERVERPACKET, "No room to uncompress");
	}
}


static DRESULT OnUnguaranteedUpdatePacket(CClientShell *pShell, CPacket *pPacket)
{
	D_WORD id, objectID;
	DVector newPos;
	DRotation newRot;
	DObject *pObject;
	DRESULT dResult;
	DDWORD animInfo;

	if(!pShell->m_pWorld)
		return DE_OK;

	// The grouped sub-packets come first.
	dResult = OnPacketGroupPacket(pShell, pPacket);
	if(dResult != DE_OK)
		return dResult;

	while(pPacket->NumBytesToRead() > 0)
	{
		id = pPacket->ReadWord();
		objectID = id & UUF_IDMASK;

		if(id == ID_TIMESTAMP)
		{
			// Read the rest of the packet.
			dResult = ReadEndPacket(pShell, pPacket);
			if(dResult != DE_OK)
				return dResult;
		}
		else
		{
		pObject = cm_FindObject(pShell->m_pClientMgr, objectID);

			if(id & UUF_POS)
			{
				ic_ReadCompressWorldPosition(pPacket, &newPos, pShell->m_pWorld);

				if(pObject)
					pd_OnObjectMove(pShell, pObject, &newPos, FALSE, FALSE);
			}

			if(id & UUF_YROTATION)
			{
				ic_ReadYRotation(pPacket, &newRot);

				if(pObject)
					pd_OnObjectRotate(pShell, pObject, &newRot, FALSE, FALSE);
			}
			else if(id & UUF_ROT)
			{
				ic_ReadCompressRotation(pPacket, &newRot);

				if(pObject)
					pd_OnObjectRotate(pShell, pObject, &newRot, FALSE, FALSE);
			}

			if(id & UUF_ANIMINFO)
			{
				animInfo = pPacket->ReadByte();

				if(pObject && pObject->m_ObjectType == OT_MODEL)
					SwitchModelAnim(pShell, (ModelInstance*)pObject, animInfo, 0, TRUE, FALSE);
			}
		}
	}

	return DE_OK;
}


static DRESULT OnUnguaranteedUpdatePacket_C(CClientShell *pShell, CPacket *pPacket)
{
	if(!pShell->m_pCompressTables[1])
	{
		RETURN_ERROR_PARAM(1, OnUnguaranteedUpdatePacket_C, DE_INVALIDSERVERPACKET, "Missing compression table");
	}

	if(pc_UncompressPacket(pShell->m_pCompressTables[1], pPacket))
	{
		return OnUnguaranteedUpdatePacket(pShell, pPacket);
	}
	else
	{
		RETURN_ERROR_PARAM(1, OnUnguaranteedUpdatePacket_C, DE_INVALIDSERVERPACKET, "No room to uncompress");
	}
}


static DRESULT OnMessagePacket(CClientShell *pShell, CPacket *pPacket)
{
	DBYTE messageID;

	// The message ID is the last byte.
	messageID = pPacket->PopType((DBYTE)0);

	pShell->m_pClientMgr->SetupPacket(pPacket);
	pShell->m_pClientMgr->m_pClientShell->OnMessage(pShell->m_pClientMgr->m_pClientShell, messageID, &pPacket->m_Message);
	return DE_OK;
}


static DRESULT OnChangeObjectFilenamesPacket(CClientShell *pShell, CPacket *pPacket)
{
	D_WORD objectID;
	DObject *pObject;
	ObjectCreateStruct createStruct;
	InternalObjectSetup objectSetup;

	INIT_OBJECTCREATESTRUCT(createStruct);
	objectSetup.m_pSetup = &createStruct;

	objectID = pPacket->ReadWord();
	objectSetup.m_Filename.m_FileID = pPacket->ReadWord();
	objectSetup.m_Filename.m_FileType = FILE_SERVERFILE;
	objectSetup.m_SkinName.m_FileID = pPacket->ReadWord();
	objectSetup.m_SkinName.m_FileType = FILE_SERVERFILE;

	pObject = cm_FindObject(pShell->m_pClientMgr, objectID);
	if(pObject)
	{
		// Reinitialize its 'extra data' stuff.
		return so_ExtraInit(pShell->m_pClientMgr, pObject, &objectSetup, FALSE);
	}

	return DE_OK;
}


static DRESULT OnConsoleVar(CClientShell *pShell, CPacket *pPacket)
{
	char *pVarName, *pVarValue;

	pVarName = pPacket->ReadString();
	pVarValue = pPacket->ReadString();
	cc_SetConsoleVariable(&pShell->m_pClientMgr->m_ConsoleState, pVarName, pVarValue);
	return DE_OK;
}


static DRESULT OnSkyDef(CClientShell *pShell, CPacket *pPacket)
{
	D_WORD i, nSkyObjects;

	pPacket->ReadRaw(&pShell->m_pClientMgr->m_SkyDef, sizeof(SkyDef));

	nSkyObjects = pPacket->ReadWord();
	if(nSkyObjects > MAX_SKYOBJECTS)
	{
		pShell->m_pClientMgr->SetupError(DE_INVALIDSERVERPACKET);
		RETURN_ERROR_PARAM(1, OnSkyDef, DE_ERROR, "invalid packet");
	}

	memset(pShell->m_pClientMgr->m_SkyObjects, 0xFF, sizeof(pShell->m_pClientMgr->m_SkyObjects));
	for(i=0; i < nSkyObjects; i++)
	{
		pShell->m_pClientMgr->m_SkyObjects[i] = pPacket->ReadWord();
	}

	return DE_OK;
}


static DRESULT OnInstantSpecialEffect(CClientShell *pShell, CPacket *pPacket)
{
	ClientShellDE *pClientShell;

	pClientShell = pShell->m_pClientMgr->m_pClientShell;
	if(pClientShell)
	{
		pShell->m_pClientMgr->SetupPacket(pPacket);
		pClientShell->SpecialEffectNotify(pClientShell, DNULL, &pPacket->m_Message);
	}

	return DE_OK;
}


static DRESULT OnClientObjectID(CClientShell *pShell, CPacket *pPacket)
{
	pShell->m_ClientObjectID = pPacket->ReadWord();
	return DE_OK;
}


static DRESULT OnPortalFlagsPacket(CClientShell *pShell, CPacket *pPacket)
{
	D_WORD iPortal;

	if(pShell->m_pWorld)
	{
		iPortal = pPacket->ReadWord();
		if(iPortal < pShell->m_pWorld->m_pWorldBsp->m_nPortals)
		{
			pShell->m_pWorld->m_pWorldBsp->m_Portals[iPortal].m_Flags = pPacket->ReadByte();
		}
		else
		{
			pShell->m_pClientMgr->SetupError(DE_INVALIDSERVERPACKET);
			RETURN_ERROR(1, OnPortalFlagsPacket, DE_INVALIDSERVERPACKET);
		}
	}

	return DE_OK;
}


// Trilinear lookup of the fog table at a point (0-255).
inline DBYTE w_DoFogLookup(FogTable *pTable, DVector *pPos)
{
	DVector pos;
	int ix, iy, iz;
	DBYTE *pData;
	float c[8], xVal[4], yVal[2];

	pos.x = (pPos->x - pTable->m_Min.x) * (1.0f / FOGTABLE_SPACING);
	pos.y = (pPos->y - pTable->m_Min.y) * (1.0f / FOGTABLE_SPACING);
	pos.z = (pPos->z - pTable->m_Min.z) * (1.0f / FOGTABLE_SPACING);

	ix = (int)pos.x;
	iy = (int)pos.y;
	iz = (int)pos.z;

	pos.x -= (float)floor(pos.x);
	pos.y -= (float)floor(pos.y);
	pos.z -= (float)floor(pos.z);

	pData = &pTable->m_pData[iz*pTable->m_ZStride + iy*pTable->m_SizeX + ix];
	c[0] = pData[0];
	c[1] = pData[1];
	c[2] = pData[pTable->m_SizeX];
	c[3] = pData[pTable->m_SizeX+1];
	pData += pTable->m_ZStride;
	c[4] = pData[0];
	c[5] = pData[1];
	c[6] = pData[pTable->m_SizeX];
	c[7] = pData[pTable->m_SizeX+1];

	xVal[0] = c[0] + (c[1] - c[0]) * pos.x;
	xVal[1] = c[2] + (c[3] - c[2]) * pos.x;
	xVal[2] = c[4] + (c[5] - c[4]) * pos.x;
	xVal[3] = c[6] + (c[7] - c[6]) * pos.x;
	yVal[0] = xVal[0] + (xVal[1] - xVal[0]) * pos.y;
	yVal[1] = xVal[2] + (xVal[3] - xVal[2]) * pos.y;
	return (DBYTE)(yVal[0] + (yVal[1] - yVal[0]) * pos.z);
}


static void RelightWorldPoints(WorldBsp *pWorld, FogTable *pTable)
{
	DDWORD i, j;
	WorldPoly *pPoly;
	WorldVertex *pVert;

	for(i=0; i < pWorld->m_nPolies; i++)
	{
		pPoly = pWorld->m_Polies[i];
		for(j=0; j < pPoly->m_nVertices; j++)
		{
			pVert = &pPoly->m_Vertices[j];
			pVert->m_FogVal = w_DoFogLookup(pTable, pVert->m_pPoint);
		}
	}
}


inline void w_SetFogTableVal(FogTable *pTable, DDWORD x, DDWORD y, DDWORD z, DBYTE val)
{
	pTable->m_pData[z*pTable->m_ZStride + y*pTable->m_SizeX + x] = val;
}


inline DBYTE w_GetFogTableVal(FogTable *pTable, DDWORD x, DDWORD y, DDWORD z)
{
	return pTable->m_pData[z*pTable->m_ZStride + y*pTable->m_SizeX + x];
}


static DRESULT OnFogLightPacket(CClientShell *pShell, CPacket *pPacket)
{
	DDWORD x, y, z;
	DBYTE val, curVal;
	DVector pos, gridPos;
	float radius, dist, xDist, yDist, zDist;
	FogTable *pTable;

	pos.x = pPacket->ReadFloat();
	pos.y = pPacket->ReadFloat();
	pos.z = pPacket->ReadFloat();
	radius = pPacket->ReadFloat();

	if(!pShell->m_pWorld)
		return DE_OK;

	pTable = &pShell->m_pWorld->m_FogTable;
	for(x=0; x < pTable->m_SizeX; x++)
	{
		gridPos.x = ((float)x * FOGTABLE_SPACING) + pTable->m_Min.x;
		for(y=0; y < pTable->m_SizeY; y++)
		{
			gridPos.y = ((float)y * FOGTABLE_SPACING) + pTable->m_Min.y;
			for(z=0; z < pTable->m_SizeZ; z++)
			{
				gridPos.z = ((float)z * FOGTABLE_SPACING) + pTable->m_Min.z;

				xDist = gridPos.x - pos.x;
				yDist = gridPos.y - pos.y;
				zDist = gridPos.z - pos.z;
				dist = (float)sqrt(xDist*xDist + yDist*yDist + zDist*zDist);
				if(dist < radius)
				{
					val = (DBYTE)(dist / radius * 255.0f);
					curVal = w_GetFogTableVal(pTable, x, y, z);
					if(val >= curVal)
						w_SetFogTableVal(pTable, x, y, z, 0);
					else
						w_SetFogTableVal(pTable, x, y, z, curVal - val);
				}
			}
		}
	}

	RelightWorldPoints(pShell->m_pWorld->m_pWorldBsp, pTable);
	return DE_OK;
}


// OURS: declare this helper immediately before its first caller.
void		model_Destroy(Model *pModel);												// 0x37220
static DRESULT OnPreloadListPacket(CClientShell *pShell, CPacket *pPacket)
{
	DBYTE type;
	FileRef ref;
	FileIdentifier_t *pFileIdent;
	Model *pModel;
	Sprite *pSprite;
	SharedTexture *pTexture;
	DLink *pCur, *pNext, *pListHead;
	CPacketRef cResponse;

	ref.m_FileType = FILE_SERVERFILE;

	type = pPacket->ReadByte();
	switch(type)
	{
		case PRELOADTYPE_START:
		{
			// Untag all the models.
			pListHead = &pShell->m_pClientMgr->m_Models.m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
			{
				((Model*)pCur->m_pData)->m_Flags &= ~MODELFLAG_CACHED;
			}

			// Untag all textures.
			cm_UntagAllTextures(pShell->m_pClientMgr);

			// Untag all sounds.
			GetSoundMgr()->UntagAllSoundBuffers();
		}
		break;

		case PRELOADTYPE_END:
		{
			// Get rid of sounds we don't need.
			GetSoundMgr()->RemoveAllUntaggedSoundBuffers();

			// Keep the models of the client-side model objects.
			pListHead = &pShell->m_pClientMgr->m_ObjectMgr.m_ObjectLists[OT_MODEL].m_Head;
			for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
			{
				if(((DObject*)pCur->m_pData)->m_ObjectID == 0xFFFF)
					((ModelInstance*)pCur->m_pData)->m_AnimTracker.m_pModel->m_Flags |= MODELFLAG_CACHED;
			}

			// Free the models that weren't in the list.
			pListHead = &pShell->m_pClientMgr->m_Models.m_Head;
	for(pCur=pListHead->m_pNext; pCur != pListHead; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		pModel = (Model*)pCur->m_pData;
				if(!(pModel->m_Flags & MODELFLAG_CACHED))
		{
			dl_Remove(&pModel->m_Link);
					model_Destroy(pModel);
				}
			}

			// Tell the server we're ready.
			cResponse = packet_Get();
			cResponse->m_Data[0] = CMSG_CONNECTSTAGE;
			cResponse->WriteByte(1);
			pShell->m_pClientMgr->m_NetMgr.SendPacket(cResponse, pShell->m_HostID, MESSAGE_GUARANTEED);
		}
		break;

		case PRELOADTYPE_MODEL:
		{
			while((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) > 0)
			{
				ref.m_FileID = pPacket->ReadWord();

				if(LoadModel(pShell->m_pClientMgr, &ref, &pModel) == DE_OK)
				{
					pModel->m_Flags |= MODELFLAG_CACHED;
				}
			}
		}
		break;

		case PRELOADTYPE_TEXTURE:
		{
			while((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) > 0)
			{
				ref.m_FileID = pPacket->ReadWord();
				pTexture = cm_AddSharedTexture(pShell->m_pClientMgr, &ref);
				if(pTexture)
				{
					pTexture->m_Flags |= ST_TAGGED;
				}
			}
		}
		break;

		case PRELOADTYPE_SPRITE:
		{
			while((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) > 0)
			{
				ref.m_FileID = pPacket->ReadWord();
				LoadSprite(pShell->m_pClientMgr, &ref, &pSprite);
			}
		}
		break;

		case PRELOADTYPE_SOUND:
		{
			while((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) > 0)
			{
				ref.m_FileID = pPacket->ReadWord();
				pFileIdent = cf_GetFileIdentifier(pShell->m_pClientMgr->m_hFileMgr, &ref, TYPECODE_SOUND);
				if(pFileIdent)
				{
					GetSoundMgr()->CreateBuffer(*pFileIdent, 0);
				}
			}
		}
		break;
	}

	return DE_OK;
}


static DRESULT OnNetProtocolVersionPacket(CClientShell *pShell, CPacket *pPacket)
{
	DDWORD version;

	version = pPacket->ReadDWord();
	if(version == DE_NETVERSION)
		return DE_OK;

	cm_SetupError(pShell->m_pClientMgr, LT_INVALIDNETVERSION, DE_NETVERSION, version);
	RETURN_ERROR(1, OnNetProtocolVersionPacket, LT_INVALIDNETVERSION);
}


// The server sends the packet compression tables in pieces.
static DRESULT OnCTablePacket(CClientShell *pShell, CPacket *pPacket)
{
	DBYTE type, index;
	DBYTE buf[MAX_PACKET_LEN];
	DDWORD nBytes;

	type = pPacket->ReadByte();
	index = pPacket->ReadByte();
	if(index >= NUM_CTABLES)
{
		RETURN_ERROR_PARAM(1, OnCTablePacket, DE_INVALIDSERVERPACKET, "invalid index");
	}

	if(type == CTABLE_START)
	{
		if(pShell->m_pCompressTables[index])
		{
			RETURN_ERROR_PARAM(1, OnCTablePacket, DE_INVALIDSERVERPACKET, "duplicate CTABLE_START");
}

		pShell->m_pCompressTables[index] = new Huffman;
		pShell->m_pCTableStreams[index] = streamsim_OpenMemStream();
		if(!pShell->m_pCompressTables[index] || !pShell->m_pCTableStreams[index])
{
			RETURN_ERROR(1, OnCTablePacket, DE_OUTOFMEMORY);
		}
	}
	else if(type == CTABLE_UPDATE)
	{
		if(!pShell->m_pCompressTables[index] || !pShell->m_pCTableStreams[index])
		{
			RETURN_ERROR_PARAM(1, OnCTablePacket, DE_INVALIDSERVERPACKET, "invalid CTABLE_UPDATE");
		}

		nBytes = pPacket->m_DataLen - pPacket->m_ReadWritePos;
		pPacket->ReadRaw(buf, (D_WORD)nBytes);
		pShell->m_pCTableStreams[index]->Write(buf, nBytes);
	}
	else if(type == CTABLE_END)
	{
		if(!pShell->m_pCompressTables[index] || !pShell->m_pCTableStreams[index])
		{
			RETURN_ERROR_PARAM(1, OnCTablePacket, DE_INVALIDSERVERPACKET, "invalid CTABLE_END");
		}

		pShell->m_pCTableStreams[index]->SeekTo(0);
		if(!pShell->m_pCompressTables[index]->Load(pShell->m_pCTableStreams[index]))
		{
			RETURN_ERROR_PARAM(1, OnCTablePacket, DE_INVALIDSERVERPACKET, "invalid table in CTABLE_END");
		}
	}
	else
	{
		RETURN_ERROR_PARAM(1, OnCTablePacket, DE_INVALIDSERVERPACKET, "invalid type");
	}

	return DE_OK;
}


// ------------------------------------------------------------------------- //
// Main routines.
// ------------------------------------------------------------------------- //

BOOL CClientShell::NewConnectionNotify(CBaseConn *id, BOOL bIsLocal)
{
	if(m_HostID)
	{
		return FALSE;
	}
	else
	{
		m_HostID = id;
		m_bOnServer = TRUE;
		return TRUE;
	}
}


void CClientShell::DisconnectNotify(CBaseConn *id)
{
	con_Printf(CONRGB(250,100,100), 1, "Disconnected from server");

	m_HostID = DNULL;

	if(m_pClientMgr->m_pClientShell)
	{
		m_pClientMgr->m_pClientShell->OnEvent(m_pClientMgr->m_pClientShell, LTEVENT_DISCONNECT, 0);
	}
}


void CClientShell::HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort)
{
}


void CClientShell::InitHandlers()
{
	memset(g_ShellHandlers, 0, sizeof(g_ShellHandlers));

	g_ShellHandlers[SMSG_YOURID].fn = OnYourIDPacket;
	g_ShellHandlers[SMSG_LOADWORLD].fn = OnLoadWorldPacket;
	g_ShellHandlers[SMSG_UNLOADWORLD].fn = OnUnloadWorldPacket;

	g_ShellHandlers[SMSG_UPDATE].fn = OnUpdatePacket;
	g_ShellHandlers[SMSG_UPDATE_C].fn = OnUpdatePacket_C;
	g_ShellHandlers[SMSG_UNGUARANTEEDUPDATE].fn = OnUnguaranteedUpdatePacket;
	g_ShellHandlers[SMSG_UNGUARANTEEDUPDATE_C].fn = OnUnguaranteedUpdatePacket_C;

	g_ShellHandlers[SMSG_MESSAGE].fn = OnMessagePacket;
	g_ShellHandlers[SMSG_PACKETGROUP].fn = OnPacketGroupPacket;
	g_ShellHandlers[SMSG_CHANGEOBJECTFILENAMES].fn = OnChangeObjectFilenamesPacket;
	g_ShellHandlers[SMSG_CONSOLEVAR].fn = OnConsoleVar;
	g_ShellHandlers[SMSG_SKYDEF].fn = OnSkyDef;
	g_ShellHandlers[SMSG_INSTANTSPECIALEFFECT].fn = OnInstantSpecialEffect;
	g_ShellHandlers[SMSG_CLIENTOBJECTID].fn = OnClientObjectID;
	g_ShellHandlers[SMSG_PORTALFLAGS].fn = OnPortalFlagsPacket;
	g_ShellHandlers[SMSG_FOGLIGHT].fn = OnFogLightPacket;
	g_ShellHandlers[SMSG_PRELOADLIST].fn = OnPreloadListPacket;
	g_ShellHandlers[SMSG_NETPROTOCOLVERSION].fn = OnNetProtocolVersionPacket;
	g_ShellHandlers[SMSG_CTABLE].fn = OnCTablePacket;
}


DRESULT CClientShell::ProcessPackets()
{
	CPacketRef pPacket;
	DBYTE packetID;
	DRESULT dResult;

	pPacket = packet_Get();

	// Process all the packets.
	m_pClientMgr->m_NetMgr.StartGettingPackets();
	while(m_pClientMgr->m_NetMgr.GetPacket(pPacket))
	{
		packetID = pPacket->GetPacketID();

		// Call the appropriate packet handler.
		if(g_ShellHandlers[packetID].fn)
		{
			dResult = g_ShellHandlers[packetID].fn(this, pPacket);
			if(dResult != DE_OK)
			{
				m_pClientMgr->m_NetMgr.EndGettingPackets();
				return dResult;
			}
		}
		else
		{
			cf_ProcessPacket(m_pClientMgr->m_hFileMgr, pPacket);
		}
	}

	m_pClientMgr->m_NetMgr.EndGettingPackets();
	return DE_OK;
}


void CClientShell::SendGoodbye()
{
	CPacketRef pPacket;

	pPacket = packet_Get();

	if(m_HostID)
	{
		pPacket->m_Data[0] = CMSG_GOODBYE;
		m_pClientMgr->m_NetMgr.SendPacket(pPacket, m_HostID, MESSAGE_GUARANTEED);
	}
}


DObject* CClientShell::GetClientObject()
{
	if(m_ClientObjectID == 0xFFFF)
		return DNULL;

		return cm_FindObject(m_pClientMgr, m_ClientObjectID);
}
