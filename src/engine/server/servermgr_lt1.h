// servermgr_lt1.h -- server-side manager layouts (LithTech 1.0, Blood II 2.1 Server.dll / Client.exe):
// CServerMgr, Client, ObjInfo_t, DRecord, SObjData, DObject (server view), CSoundTrack, CSoundData.
// RECONSTRUCTED HEADER -- NOT original Monolith source.
// Provenance per field:
//   (fn)        corresponding function using the annotated offset or size
//   [TRACK]      layout observed through a CServerMgr pointer
//   [INIT]       accessed by CServerMgr::Init (Server.dll 0x25ee3) or Term (0x2631a)
//   (A) name     AVP2-Reconstructed include/*.h (LT2.2, byte-matched, VC6) -- same member order as LT1
//                wherever both are known; hypothesis for LT1
//   (J) name     Jupiter runtime/server/src/*.h -- hypothesis
//   (R) name     original (Blood II RETURN_ERROR string, released AppHeaders/Misc headers)
//   (ours)       placeholder
// LT1 vs later generations: sm_* functions take CServerMgr* explicitly (as AVP2; Jupiter uses
// g_pServerMgr); DLink/DList (AppHeaders dlink.h) instead of LTLink/LTList; DRESULT.

#ifndef __SERVERMGR_LT1_H__
#define __SERVERMGR_LT1_H__

#include <stdarg.h>
#include <stddef.h>
#include "bdefs.h"
#include "dlink.h"
#include "StdLithDefs.h"         // (R) released StdLith (BAD_INDEX)
#include "Dynarray.h"
#include "object_bank.h"
#include "struct_bank.h"
#include "StringHolder.h"
#include "serverobj_de.h"        // (R) ClassDef, CF_ flags, LPBASECLASS
#include "server_interface.h"    // (R) ClientInfo, ServerAppHandler
#include "servershell_de.h"      // (R) ServerShellDE (C function-pointer interface)
#include "GoodLinkList.h"        // (R) released StdLith CGLinkedList
#include "dhashtable.h"          // reconstruction (recon/engine/DE/Shared), hs_* API

// Compile-time layout checks (VC5 has no static_assert).
#define LT1_CHECKOFFSET(type, member, off) \
    typedef char LT1_check_##type##_##member[(offsetof(type, member) == (off)) ? 1 : -1];
#define LT1_CHECKSIZE(type, size) \
    typedef char LT1_checksize_##type[(sizeof(type) == (size)) ? 1 : -1];


// ---------------------------------------------------------------------------------------------
// Object IDs.
// ---------------------------------------------------------------------------------------------

#define INVALID_OBJECTID        ((unsigned short)-1)    // (sm_AllocateID) (J) name
#define IDFLAG_BLOCKEDID        (1<<30)                 // (sm_AllocateID, sm_FindInFreeList) (J)
#define IDFLAG_MASK             IDFLAG_BLOCKEDID        // (J)
#define SM_MAX_ALLOCATED_IDS    0xFFFF0FFF              // (sm_CreateNewID) (ours; AVP2: MAX_OBJECTIDS)
#define UPDATEINFO_CACHESIZE    40                      // (ResizeUpdateInfos) (J)
#define UPDATEINFO_NUMSTART     200                     // [INIT m_nObjInfos = 200] (A)
#define RECORDTYPE_LTOBJECT     1                       // (sm_FindObject) (J)
#define RECORDTYPE_SOUND        2                       // a sound or sound track [TRACK CSoundTrack::Init 0x29038 stores 2] (A)
#define MAX_ERRORSTRING_LEN     300                     // (sm_SetupError) (A) name
#define MAX_SKYOBJECTS          30                      // [INIT memset 0x3c] (A) name

#define SIFLAG_REMOVINGALLOBJECTS   1                   // (sm_RemoveAllObjectsFromWorld) (A)
#define SFLAG_BUILDINGCACHELIST     (1<<4)              // (sm_StartCachingFiles) (A) (in m_InternalFlags)

#define CLIENT_INWORLD          3                       // (sm_MergeClientChangeLists, SendToClientsInWorld) (A)
#define DISCONNECTREASON_KICKED 6                       // (BootPlayer) (J) name

inline DWORD GetLinkID(DLink *pLink)            {return (DWORD)pLink->m_pData;}    // (J)
inline void  SetLinkID(DLink *pLink, DWORD id)  {pLink->m_pData = (void*)id;}      // (J)


// (CMoArray<DRecord>::Insert, sm_CreateNewID, sm_FindObject) 8 bytes. (J) DRecord;
// AVP2 calls it ObjectMapEntry.
typedef struct DRecord_t
{
    BYTE    m_nRecordType;      // +0x0 (sm_CreateNewID, sm_FindObject, cm_FindObject) (J,A)
    void    *m_pRecordData;     // +0x4 (sm_FindObject, cm_FindObject) (J,A)
} DRecord;


// ---------------------------------------------------------------------------------------------
// Forward declarations of engine types used only through pointers here.
// ---------------------------------------------------------------------------------------------
class  CServerMgr;
class  CNetHandler;
class  CBaseConn;
class  CSoundTrack;
struct UsedFile_t;
typedef struct UsedFile_t UsedFile;
struct ServerFileMgr_t;
typedef struct ServerFileMgr_t ServerFileMgr;
struct InterLink;
class  DObject;


// ---------------------------------------------------------------------------------------------
// CSoundData (C:\proj\DE\win\SoundData.cpp).
// 0x18 bytes [INIT sb_Init2(&m_SoundDataBank, 0x18, ..)].
// NOTE for the +0x14 is a flags DWORD (bit 0 = touched): UntouchAllSoundData does
// 'and [x+0x14], ~1', sm_RemoveAllUnusedSoundData 'test byte [x+0x14], 1' . Jupiter has
// m_dwFlags exactly at +0x14 (m_bTouched follows at +0x18, absent in LT1).
// ---------------------------------------------------------------------------------------------
#define SOUNDDATAFLAG_TOUCHED   1                       // (ours)

// audio/SoundData.h owns the complete CSoundData declaration.
// Importing it changed exact manager and ServerDE routines.
class CSoundData
{
public:
    BOOL        Init(UsedFile *pFile, class DStream *pStream, DDWORD dwFileSize);  // 0x28e5f
    void        Term();                                                             // 0x28ed0

    DLink       m_Link;         // +0x00 (sm_RemoveAllUnusedSoundData dl_RemoveAt) (J)
    UsedFile_t  *m_pFile;       // +0x0c (FindSoundData) (J)
    float       m_fDuration;    // +0x10 (CSoundData::Init 0x28e5f) (J)
    DWORD       m_dwFlags;      // +0x14 (UntouchAllSoundData, sm_RemoveAllUnusedSoundData) (J)
};


// ---------------------------------------------------------------------------------------------
// InterLink (interlink.cpp): only m_pOwner is used here.
// ---------------------------------------------------------------------------------------------
struct InterLink                    // 0x14 bytes [INIT sb_Init2(&m_InterLinkBank, 0x14, ..)]
{
    DWORD       m_Type;         // +0x00 (interlink.cpp) LINKTYPE_ (A)
    DObject    *m_pOwner;      // +0x04 (CSoundTrack::GetObject (0x1e573), interlink.cpp) (A)
    void        *m_pOther;      // +0x08 (interlink.cpp) (A)
    DLink       *m_pOwnerLink;  // +0x0c (interlink.cpp) (A)
    DLink       *m_pOtherLink;  // +0x10 (interlink.cpp) (A)
};


// ---------------------------------------------------------------------------------------------
// CSoundTrack (C:\proj\DE\MiniServ\SoundTrack.cpp/.h). 0x58 bytes [INIT sb_Init2(.., 0x58, ..)].
// Order and offsets equal AVP2's up to +0x48 (AVP2 adds m_fPitchShift; LT1 has the position at
// +0x4c) -- CSoundTrack::Init 0x29038 [TRACK].
// ---------------------------------------------------------------------------------------------
class CSoundTrack
{
public:
    BOOL        Init(PlaySoundInfo *pPlaySoundInfo, float fStartTime, UsedFile *pFile,
                    CSoundData *pSoundData);        // Server.dll 0x29038 (SoundTrack.cpp)
    void        Update(float fDeltaTime);           // Server.dll 0x2922d (SoundTrack.cpp)
    BOOL        GetRemove()     {return m_bRemove;}  // (A) inline
    // Inline in SoundTrack.h: Client.exe inlines it (OnSoundUpdatePacket 0x4bb20); the Server.dll
    // out-of-line copy is 0x1c2a7 (s_client.cpp's COMDAT) .
	void			Release(BYTE *pnClientSoundFlags)
	{
		// Some sounds the client has to tell us when it's done...
		if (m_dwFlags & (PLAYSOUND_TIME | PLAYSOUND_TIMESYNC | PLAYSOUND_ATTACHED) &&
			!(m_dwFlags & PLAYSOUND_LOOP))
		{
			*pnClientSoundFlags |= 1;	// OBJINFOSOUNDF_CLIENTDONE

			// Remove client reference count to sound.
			if (m_nClientRefs > 0)
			{
				m_nClientRefs--;
			}

			// Time it out if no references left...
			if (m_nClientRefs == 0)
				m_fTimeLeft = 0.0f;
		}
	}
    void        SetRemove(BOOL bRemove) {m_bRemove = bRemove;}  // (A) inline (Linux: SetRemove__11CSoundTracki)
    float       GetTimeLeft()   {return m_fTimeLeft;}           // (A) inline (Linux: GetTimeLeft__11CSoundTrack)
#ifdef __SOUNDTRACK_ISDONE__     // OURS: TU-context guard (serverde_impl.cpp only): these genuine inlines, declared for
                                 //   every TU, shift functions in C_Util, MoveObject, NetMgr, S_Net, s_client, shellnet
    BOOL        IsTrackTime()   {return m_pSoundData != NULL;}  // (S) inline (Linux: IsTrackTime__11CSoundTrack); body OURS
    BOOL        IsDone()        // (S) inline (Linux: IsDone__11CSoundTrack); Jupiter form without the later client refs
    {
        if(!IsTrackTime())
            return FALSE;
        if(m_fTimeLeft > 0.0f)
            return FALSE;
        return TRUE;
    }
#endif
    float       GetStartTime()  {return m_fStartTime;}          // (A) inline (Linux: GetStartTime__11CSoundTrack)
    // Some sounds the client has to tell us when it's done (A; mask 0x228 [Server.dll 0x1e591,
    // out-of-line COMDAT of S_Net.cpp]; the Shogo 2.2 debug build tests 0x828).
    void        AddRef()
    {
        if((m_dwFlags & (PLAYSOUND_TIME | PLAYSOUND_TIMESYNC | PLAYSOUND_ATTACHED)) && !(m_dwFlags & PLAYSOUND_LOOP))
            m_nClientRefs++;
    }

    // Inline in SoundTrack.h; out-of-line COMDAT in S_Net.cpp at Server.dll 0x1e573.
    DObject*   GetObject()
    {
        if(m_dwFlags & PLAYSOUND_ATTACHED)
        {
            if(m_pInterLink)
				return m_pInterLink->m_pOwner;
		}
        else if(m_dwFlags & PLAYSOUND_CLIENTLOCAL)
		{
			return m_pClientLocalObject;
		}

        return NULL;
    }

    // Inline in SoundTrack.h (the Blood II inventory attributes Server.dll 0x26c19 to
    // C:\proj\DE\MiniServ\SoundTrack.h); out-of-line COMDAT with the ServerMgr.cpp object.
    // Name (ours): the AVP2/Jupiter callers spell these three statements out.
    inline void Term();             // defined below (needs sm_FreeID / g_pServerMgr)

    DLink       m_Link;             // +0x00 (A)
    DLink       *m_pIDLink;         // +0x0c (A)
    BOOL        m_bRemove;          // +0x10 (UpdateSounds) (A)
    UsedFile    *m_pFile;           // +0x14 (sm_RemoveAllUnusedSoundTracks) (A)
    CSoundData  *m_pSoundData;      // +0x18 (A)
    float       m_fStartTime;       // +0x1c (A)
    float       m_fTimeLeft;        // +0x20 (A)
    float       m_fDuration;        // +0x24 (A)
    DDWORD      m_nClientRefs;      // +0x28 (UpdateSounds) (A)
    WORD        m_wChangeFlags;     // +0x2c (A)
    CSoundTrack *m_pChangedNext;    // +0x30 (A)
    DDWORD      m_dwFlags;          // +0x34  PLAYSOUND_ (A)
    union
{
        InterLink   *m_pInterLink;
        DObject    *m_pClientLocalObject;
    };                              // +0x38 (GetObject) (A)
    BYTE        m_nPriority;        // +0x3c [TRACK] (A)
    float       m_fOuterRadius;     // +0x40 [TRACK] (A)
    float       m_fInnerRadius;     // +0x44 [TRACK] (A)
    BYTE        m_nVolume;          // +0x48 [TRACK] (A)
    DVector     m_vPosition;        // +0x4c [TRACK] (A)
};


// CPacket / SmartPointer<CPacket>: the packet strand's Packet.h / refobj.h (seeded unit "packet",
// verified EXACT there). Engine strand integration: the former stub class here (vtable slots, +0x34
// m_Len, +0x38 m_Pos) is the real CPacket (m_Pos = m_ReadWritePos); CPacketRef (AVP2 name) is LT1's
// SmartPointer<CPacket> (Shogo Linux symbols), whose operator=(CPacket*) is Server.dll 0xe1c2 .
#include "packet.h"
typedef SmartPointer<CPacket> CPacketRef;

// ---------------------------------------------------------------------------------------------
// Server object data (AVP2 ServerData / Jupiter SObjData). 0x4c bytes [INIT ObjectBank Term:
// sb_Init(&m_SObjBank.m_Bank, 0x4c, 32)].
// ---------------------------------------------------------------------------------------------
typedef struct SObjData_t
{
    DLink       m_Links;            // +0x00 (sm_CreateServerData) (A)
    HHASHELEMENT m_hName;           // +0x0c (sm_CreateServerData, sm_DestroyServerData) (A)
    float       m_NextUpdate;       // +0x10 (sm_CreateServerData) (A)
    float       m_fDeactivationTime;// +0x14 (sm_CreateServerData, sm_ClearAutoDeactivate) (A)
    float       m_fDeactivateTimer; // +0x18 (A)
    struct Client_t *m_pClient;       // +0x1c (A)
    LPBASECLASS m_pObject;          // +0x20 (sm_RemoveAllObjectsFromWorld) (A)
    ClassDef    *m_pClass;          // +0x24 (sm_RemoveAllObjectsFromWorld) (A)
    DLink       *m_pIDLink;         // +0x28 (sm_CreateServerData) (A)
    CPacketRef  m_SFXMsg;           // +0x2c (sm_CreateServerData; ObjectBank ctor/dtor) (A m_pSFXMsg)
    UsedFile    *m_pFile;           // +0x30 (sm_CreateServerData) (A)
    UsedFile    *m_pSkin;           // +0x34 (sm_CreateServerData) (J m_pSkin; AVP2 has 4 skins)
    DLink       m_ListNode;         // +0x38 (sm_CreateServerData, sm_DestroyServerData) (A)
    DObject    *m_pChangeNext;     // +0x44 (sm_ClearChangedObjectList) (A) (AVP2 +0x50)
    WORD        m_ChangeFlags;      // +0x48 (sm_MergeClientChangeLists) (A) (AVP2 +0x58)
    WORD        m_NetFlags;         // +0x4a (A)
} SObjData;

#include "dobject_lt1.h"

// Model (model.cpp), 0xfc bytes.
// servermgr_lt1.h, core/impl_common.cpp and models/animtracker.cpp each declare this layout;
// one shared header changes unrelated functions (VC5 numbers every declaration of a unit).
typedef struct Model_t
{
    DLink       m_Link;             // +0x00 [shellnet OnPreloadListPacket: CClientMgr::m_Models] (A)
    char        *m_pFilename;       // +0x0c (sm_EndCachingFiles) (ours; Jupiter GetFilename())
    DDWORD      m_GeometryMemory, m_AnimationMemory;
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30 (ModelGetRadius)
    Nexus       m_Nexus;            // +0x34 [ClientShell.cpp clienthack_InheritModel: the leech list] (A m_Nexus)
    DDWORD      m_FileID;           // +0x40 (se_LoadModel) (A)
    DDWORD      m_Flags;            // +0x44 (sm_StartCachingFiles, sm_EndCachingFiles) MODELFLAG_ (A)
    char        m_RootNode[0x38];   // +0x48
    void        **m_FlatNodeList;   // +0x80; model nodes
    DDWORD      m_nNodes;           // +0x84
    void        *m_DNodeList;       // +0x88
    DDWORD      m_nDNodes, m_nNodeDWords;
    DDWORD      m_nVerts;           // +0x94
    void        *m_pVerts;          // +0x98; ModelVert_t
    DDWORD      m_nBaseVerts, m_nTris;
    void        *m_pTris;           // +0xa4; ModelTri
    void        *m_pTriUVs;
    float       *m_pSkinCoords;
    DDWORD      m_nLODs;            // +0xb0
    float       m_LODStartDistance, m_LODIncrement, m_LODMaxDistance, m_MipmapDistanceAdd;
    WORD        *m_pLODVertStarts;
    DMatrix     *m_pTransforms;
    DDWORD      m_nTransforms;      // +0xcc
    char        *m_CommandString;  // +0xd0
    void        *m_StringList;      // +0xd4
    float       m_DrawIndexedDistance; // +0xd8
    DDWORD      *m_pStripLengths;
    DDWORD      m_nStrips;
    WORD        *m_pStripIndices;
    DDWORD      m_nStripIndices;
    void        **m_pStripTris;
    DDWORD      m_nStripTris;
    struct ModelAnim_t *m_Anims;    // +0xf4 (FillPacketFromInfo) (ours; AVP2 m_Anims)
    DDWORD      m_nAnims;           // +0xf8 [shellnet SwitchModelAnim] (ours; AVP2 NumAnims())
} Model;
#define MODELFLAG_CACHED        (1<<0)                  //  (A)

// Model animation record (0x74 bytes). The server uses the animation length to
// send the tracker time as a fraction of the full animation.
typedef struct ModelAnim_t
{
    char        *m_pName;
    DDWORD      m_AnimLength;       // +0x04 (FillPacketFromInfo) ms
    DVector     m_vDims;            // +0x08
    void        *m_pDNodes;         // +0x14
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30
    struct AnimKeyFrame_t *m_KeyFrames; // +0x34
    DDWORD      m_nKeyFrames;       // +0x38
    void        *m_pNodes;          // +0x3c
    char        m_RootNode[0x34];   // +0x40
} ModelAnim;

// Animation tracker (LT1 animtracker; name: Shogo Linux AnimTracker / trk_*; one per model instance,
// embedded at ModelInstance+0x12c); names ours unless (A). AnimKeyFrame_t is 0x2c bytes.
typedef void (*StringKeyCallbackFn)(struct AnimTracker_t *pTracker, struct AnimKeyFrame_t *pFrame);
typedef struct AnimKeyFrame_t
{
    DDWORD      m_Time;
    DVector     m_MinBounds, m_MaxBounds;
    char        *m_pString;         // +0x1c (ServerStringKeyCallback) (A)
    DBYTE       m_KeyType;          // +0x20
    BYTE        m_Pad21[3];
    StringKeyCallbackFn m_Callback; // +0x24
    void        *m_pUser;           // +0x28
} AnimKeyFrame;
typedef struct AnimTracker_t
{
    DLink       m_Link;            // +0x00 (Jupiter LTAnimTracker::m_Link)
    StringKeyCallbackFn m_StringKeyCallback;    // +0x0c (UpdateServerObjectStuff) (A)
    void        *m_pUserData;       // +0x10 (ServerStringKeyCallback) the instance
    Model       *m_pModel;          // +0x14 (sm_EndCachingFiles, FillPacketFromInfo) (Linux GetCurAnim)
    DDWORD      m_CurKey;           // +0x18 (trk_ScanToKeyFrame)
    D_WORD      m_Flags;            // +0x1c (FillPacketFromInfo, se_InitModel: or byte; game_serialize.cpp: 2 bytes; shellnet SwitchModelAnim: and word) AT_ (A)
    D_WORD      m_InterpolationMS;  // +0x1e; 0xffff when not transitioning
    ModelAnim   *m_pPrevAnim;       // +0x20
    struct AnimKeyFrame_t *m_pPrevFrame;     // +0x24
    DDWORD      m_PrevTime;         // +0x28
    DDWORD      m_iPrevFrame;       // +0x2c
    ModelAnim   *m_pCurAnim;        // +0x30 (FillPacketFromInfo)
    struct AnimKeyFrame_t *m_pCurFrame;      // +0x34
    DDWORD      m_CurTime;          // +0x38 (FillPacketFromInfo) ms into the animation
    DDWORD      m_iCurFrame;        // +0x3c
    float       m_Percent;          // +0x40; sizeof 0x44
} AnimTracker;
#define AT_DOCALLBACKS      (1<<2)  // (se_InitModel) (A)

// ModelInstance_t: (S) name; a DObject of type OT_MODEL. The Mac Shogo ASSERT text
// 'pInstance->m_Object.m_ObjectType == OT_MODEL' shows the DObject is the member m_Object (C-style).
typedef struct ModelInstance_t
{
    DObject     m_Object;           // +0x000 (S) name; sizeof(DObject) = 0x128
    void        *m_pSkin;           // +0x128
    AnimTracker m_AnimTracker;      // +0x12c (UpdateServerObjectStuff: trk_Update(&+0x12c)) (ours: name)
    DVector     m_LightDirection_OURS; // +0x170 (ModelInit); meaning inferred
    DBYTE       *m_HiddenNodes;     // +0x17c (FillPacketFromInfo) om_GetNumHiddenNodes entries (ours)
} ModelInstance;
#define AT_LOOPING          (1<<1)  // (FillPacketFromInfo) (A)

// Other object types, C-style like ModelInstance_t (names: Shogo Linux ToWorldModel/ToContainer/
// ToSprite/ToDynamicLight casts and AVP2 members; layouts: Blood II FillPacketFromInfo).
// The loader in world_bsp_lt1.h owns the 0x168 BSP including its block table.
typedef struct WorldBsp_t
{
    DDWORD               m_MemoryUse;         // +0x000
    DDWORD               m_ClientDataPos;     // +0x004 file position of the lightmap data (w_ReadClientData)
    DPlane               *m_Planes;           // +0x008
    DDWORD               m_nPlanes;           // +0x00c
    struct Node_t        *m_Nodes;            // +0x010
    DDWORD               m_nNodes;            // +0x014
    void                 *m_FastNodes;        // +0x018 FastNode_t
    DDWORD               m_nFastNodes;        // +0x01c
#if defined(__CLIENTSHELL_WORLD__)
    struct Surface_t     *m_Surfaces;         // +0x020
    DDWORD               m_nSurfaces;         // +0x024
    struct LeafList_t    *m_LeafLists;        // +0x028
    DDWORD               m_nLeafLists;        // +0x02c
    struct Leaf_t        *m_Leafs;            // +0x030
    DDWORD               m_nLeafs;            // +0x034
    struct WorldPoly_t   **m_LeafPolies;      // +0x038
    DDWORD               m_nLeafPolies;       // +0x03c
#else
    void                 *m_Surfaces;         // +0x020 Surface_t
    DDWORD               m_nSurfaces;         // +0x024
    void                 *m_LeafLists;        // +0x028 LeafList_t
    DDWORD               m_nLeafLists;        // +0x02c
    void                 *m_Leafs;            // +0x030 Leaf_t
    DDWORD               m_nLeafs;            // +0x034
    void                 **m_LeafPolies;      // +0x038 WorldPoly_t
    DDWORD               m_nLeafPolies;       // +0x03c
#endif
    DDWORD               m_LeafListDataSize;  // +0x040
    struct Node_t        *m_RootNode;         // +0x044
    void                 *m_FastRoot;         // +0x048 FastNode_t
#if defined(__CLIENTSHELL_WORLD__) || defined(__SHELLNET_WORLD__)
    struct WorldPoly_t   **m_Polies;          // +0x04c
#else
    void                 **m_Polies;          // +0x04c WorldPoly_t
#endif
    DDWORD               m_nPolies;           // +0x050
    void                 *m_Points;           // +0x054 WorldPoint_t
    DDWORD               m_nPoints;           // +0x058
    struct WorldPortal_t *m_UserPortals;      // +0x05c
    DDWORD               m_nUserPortals;      // +0x060
    char                 *m_TextureNameData;  // +0x064
    char                 **m_TextureNames;    // +0x068
    DDWORD               m_nTextures;         // +0x06c
    char                 m_WorldName[0x64];   // +0x070
    DDWORD          m_Unknown0D4;
    HOBJECT              m_WorldObjects[2];   // +0x0d8 the world DObject of the client [0] / server [1]
                                        //   (S_Object.cpp: +0xdc; FullIntersectLine.cpp: [bServer])
    DVector              m_MinBox;            // +0x0e0
    DVector              m_MaxBox;            // +0x0ec
    DVector              m_PosMin;            // +0x0f8 m_MinBox - 100
    DVector              m_PosMax;            // +0x104 m_MaxBox + 100
    DDWORD               m_WorldInfoFlags;    // +0x110
    DDWORD               m_Unknown114;        // +0x114 (client data)
    DDWORD               m_bLightmapped;      // +0x118 a poly has a lightmap (client)
    DVector              m_WorldTranslation;  // +0x11c
    DBYTE                *m_pLightmapData;    // +0x128 the polies' lightmaps (client: w_ReadClientData)
    D_WORD               m_Index;             // +0x12c world model index (0xffff: the main world)
    D_WORD          m_Unknown12E;
    DBYTE                *m_PolyData;         // +0x130 the polies (one block)
    DBYTE                *m_LeafListData;     // +0x134
    DBYTE                m_PBlockTable[0x30]; // +0x138 PBlockTable_t (world_bsp_lt1.h)
} WorldBsp;
// de_bsp_lt1.h owns the allocated 0x14 WorldData_t.
// The shared narrow header changed NetMgr and ServerDE code; this declaration includes the same link at +0x08.
typedef struct WorldData_t
{
    WorldBsp    *m_pWorldBsp;       // +0x00 world-space copy (FillPacketFromInfo)
    WorldBsp    *m_pOriginalBsp;    // +0x04 untransformed (ClientShell.cpp SetPolyTexturePointers)
    DLink       m_Link;             // +0x08 in MainWorld_t::m_WorldModelList
} WorldData;
#include "../world/world_model_instance.h"
typedef struct ContainerInstance_t
{
    DObject     m_Object;
    WorldData   *m_pWorldData;      // +0x128 (FillPacketFromInfo) (ours)
    DMatrix     m_Transform;        // +0x12c container -> world space
    DMatrix     m_BackTransform;    // +0x16c world -> container space
    D_WORD      m_ContainerCode;    // +0x1ac (FillPacketFromInfo) (A)
} ContainerInstance;
#ifdef __OBJECTMGR_IMPL__
#include "sprite_lt1.h"
#endif
typedef struct SpriteInstance_t
{
    DObject     m_Object;
#ifdef __OBJECTMGR_IMPL__
    SpriteTracker_t m_SpriteTracker; // +0x128
#else
    BYTE        m_SpriteTracker[0x13c - 0x128]; // +0x128 SpriteTracker_t
#endif
    HPOLY       m_ClipperPoly;       // +0x13c (FillPacketFromInfo) (A)
#ifdef __OBJECTMGR_IMPL__
    struct SpriteControlImpl
    {
        void             *m_VTable_OURS;
        SpriteInstance_t *m_pSprite;
    } m_SCImpl;                     // +0x140
#endif
} SpriteInstance;
typedef struct DynamicLight_t
{
    DObject     m_Object;
    float       m_LightRadius;      // +0x128 (FillPacketFromInfo) (A)
} DynamicLight;
void        clienthack_TouchClientModels();             // Client.exe 0x117e0 (S) name

// ---------------------------------------------------------------------------------------------
// Client (server side, s_client.h).
// ---------------------------------------------------------------------------------------------
struct ObjInfo_t                      // (ResizeUpdateInfos, sm_AllocateID) 4 bytes
{
    WORD    m_ChangeFlags;          // +0 (J)
    BYTE    m_nSoundFlags;          // +2 (J)
};

// A client's naggled packet group. m_pPacket is a CPacketRef: Client_t's implicit constructor clears
// it and its implicit destructor releases it (Server.dll 0x1c02d / 0x1c39d, s_client.cpp COMDATs)
// (s_client.cpp).
struct ClientPacketBuf              // 0xc bytes (DoEndWorld)
{
    CPacketRef  m_pPacket;          // +0x00 (A)
    float       m_fNagleTime;       // +0x04 (sm_OnNewConnection: 5.0 / 15.0) (ours: name; A m_Unknown4)
    DDWORD      m_PacketFlags;      // +0x08 (sm_AddOrQueueClientMessage) (A m_Unknown8) (engine strand)
};

// Client update-rate timer (Client_t +0x14). Class and method names: Shogo Linux LTTimer symbols;
// methods out of line in their own TU (Server.dll 0x13762 ctor, 0x1377a SetUpdateRate, 0x1378e
// GetUpdateRate, 0x13792 Update); layout AVP2 lttimer.h (0x10 bytes; the ctor sets +8 / +0xc).
#include "counter.h"             // Counter (LTTimer::m_Counter); also included by netmgr_lt1.h
class LTTimer
{
public:
                LTTimer();
    void        SetUpdateRate(float rate);
    float       GetUpdateRate();
    BOOL        Update();           // TRUE when the timer fired

    Counter     m_Counter;          // +0x00 (A) (LTTimer::LTTimer calls Counter::Counter(0))
    float       m_UpdateRate;       // +0x08 (A)
    float       m_Adjust;           // +0x0c (A)
};

// The objects sent to a client in one update (Shogo Linux SentList_t; members (J)).
struct SentList_t
{
    D_WORD      m_nObjectIDs;       // +0x0 (s_client.cpp)
    D_WORD      m_AllocatedSize;    // +0x2
    D_WORD      *m_ObjectIDs;       // +0x4
};

// Server events (engine strand; (A) names, LT1 layout from CreateServerEvent 0x1e291).
#define EVENT_PLAYSOUND		0
typedef struct ClientStructNode_t   // 0x18 [sb_Init2(&m_ClientStructNodeBank, 0x18, ..)]
{
    DLink       m_mllNode;          // +0x00 in Client_t::m_Events, m_pData = the event
    DLink       m_Link;             // +0x0c in CServerEvent::m_ClientStructNodeList, m_pData = this
} ClientStructNode;

class CServerEvent                  // 0x158 [sb_Init2(&m_ServerEventBank, 0x158, ..)]
{
public:
    int         m_EventType;        // +0x000 EVENT_
    UsedFile    *m_pUsedFile;       // +0x004 (FillInPlaysoundMessage) (A)
    PlaySoundInfo m_PlaySoundInfo;  // +0x008 (FillInPlaysoundMessage) (A; released AppHeaders struct, 0x130)
    DList       m_ClientStructNodeList; // +0x138
    DDWORD      m_RefCount;         // +0x148 (= number of clients when created)

    void        DecrementRefCount();    // Server.dll 0x25cdc (S); not reconstructed
    BYTE        m_Unk_14C[0x158 - 0x14c];
};

// Per-client file ID info (sound parameters last sent); LT1 layout from GetSoundFileIDInfoFlags 0x1e5a2.
#define FILEIDINFOF_SOUNDPLAYSOUNDFLAGS		(1<<0)
#define FILEIDINFOF_SOUNDPRIORITY			(1<<1)
#define FILEIDINFOF_RADIUS					(1<<2)
typedef struct FileIDInfo_t
{
    BYTE        m_nChangeFlags;         // +0x0
    WORD        m_wSoundPlaySoundFlags; // +0x2
    BYTE        m_nSoundPriority;       // +0x4
    WORD        m_nSoundOuterRadius;    // +0x6
    BYTE        m_nSoundInnerRadius;    // +0x8
} FileIDInfo;

// Server-side client; 0x2d8 bytes (sm_OnNewConnection: new + memset(0x2d8)). No user-declared
// constructor or destructor: the compiler-generated ones construct m_Timer and the packet refs.
typedef struct Client_t
{
    DLink       m_Link;             // +0x00 in CServerMgr::m_Clients (sm_OnNewConnection) (A)
    char        *m_pClientData;     // +0x0c (OnHelloPacket) (A)
    DDWORD      m_ClientDataLen;    // +0x10 (OnHelloPacket) (A)
    LTTimer     m_Timer;            // +0x14 (OnClientUpdatePacket) (A)
    float       m_Unk_24;           // +0x24 (sm_OnNewConnection = 35.0) (A m_Unknown12C)
    DDWORD      m_Unk_28;           // +0x28 (A m_Unknown130)
    ClientPacketBuf m_PacketBufs[2][2]; // +0x2c (DoEndWorld) (A) (AVP2 +0x134)
    DLink       m_AttachmentLink;   // +0x5c in the parent's m_Attachments (sm_AttachClient) (A)
    struct Client_t *m_pAttachmentParent;   // +0x68 (sm_AttachClient) (A)
    DVector     m_ViewPos;          // +0x6c (con_SpawnObject) (A)
    DLink       m_Attachments;      // +0x78 (SendToClient) (A)
    struct FTServ_t *m_hFTServ;     // +0x84 (sf_AddUsedFile) (A)
    ObjInfo_t     *m_ObjInfos;        // +0x88 (ResizeUpdateInfos, sm_AllocateID) (J)
    SentList_t  m_SentLists[2];     // +0x8c (sm_FreeClient) (J)
    DDWORD      m_iPrevSentList;    // +0x9c (sm_UpdateClientInWorld) (J)
    BYTE        m_Commands[2][255]; // +0xa0 (HandleCommandChanges) (A)
    BYTE        m_Unk_29E[2];
    DDWORD      m_iCurCommands;     // +0x2a0 (HandleCommandChanges) (A)
    DObject    *m_pObject;         // +0x2a4 (s_DisassociateClientsFromObjects) (J)
    void        *m_pUserData;       // Game-owned data for this client
    WORD        m_ClientID;         // +0x2ac (BootPlayer, GetPlayerInfo) (J)
    WORD        m_VirtualID;        // +0x2ae (s_record.cpp) demo playback client's recorded ID (ours)
    DDWORD      m_State;            // +0x2b0 (sm_MergeClientChangeLists) CLIENT_ (A)
    DDWORD      m_PuttingIntoWorldStage;    // +0x2b4 (OnConnectStagePacket) (A)
    DDWORD      m_ClientFlags;      // +0x2b8 (sm_AddOrQueueClientMessage) CFLAG_ (A)
    char        *m_Name;            // +0x2bc (InternalGetPlayerName) (ours; Jupiter m_Name)
    CBaseConn   *m_ConnectionID;    // +0x2c0 (BootPlayer, GetPlayerInfo) (J)
    DList       m_Events;           // +0x2c4 (CreateServerEvent) (A)
    HHASHTABLE  m_hFileIDTable;     // +0x2d4 FileIDInfo by file ID (sm_GetClientFileIDInfo) (A)
} Client;
#define CFLAG_LOCAL         (1<<1)  //  (A)
#define CFLAG_GOT_HELLO     (1<<8)  // (OnHelloPacket) (A)


// ---------------------------------------------------------------------------------------------
// Network: CNetMgr (C:\proj\DE\NewNet\NetMgr.cpp) as embedded in CServerMgr (0xd4 bytes).
// ---------------------------------------------------------------------------------------------
#include "netmgr_lt1.h"         // CNetMgr, CBaseConn, CBaseDriver (layouts/netmgr_lt1.h)



// ---------------------------------------------------------------------------------------------
// Embedded subsystem objects whose layout is outside this draft (sizes from CServerMgr offsets).
// ---------------------------------------------------------------------------------------------
// CClassMgr / CClassData: the engine strand's ClassMgr.h (recon/engine/DE/MiniServ, ClassMgr.cpp EXACT):
// m_pServerShell +0x14, m_ClassIndex +0x2c, CClassData::m_ObjectBank +0x08 as this draft had them.
#include "ClassMgr.h"

// ObjectMgr_t (objectmgr.cpp, om_*; (S) name ObjectMgr_t). 0x218 bytes at CServerMgr+0x548.
typedef struct ObjectMgr_t
{
    DLink       m_InternalLink;
    StructBank  m_ParticleBank, m_LineBank;
    StructBank  m_AttachmentBank;               // +0x44 [shellnet UnpackObjectChange: inline om_RemoveAttachments] (A)
    StructBank  m_ObjectBanks[NUM_OBJECTTYPES];
    DList       m_ObjectLists[NUM_OBJECTTYPES]; // +0x178 [sm_CacheEasyStuff (OT_MODEL, OT_SPRITE),
                                                //   sm_EndCachingFiles]; ends exactly at CServerMgr+0x760 (A)
} ObjectMgr;
// Server file manager (server_filemgr.cpp; names: Shogo Linux ServerFileMgr_t / ServerFileTree_t /
// UsedFile_t, members (A)); every offset (server_filemgr.cpp).
typedef struct ServerFileTree_t     // a resource tree (dir or rez file); 0x10 bytes (dalloc(0x10))
{
    DLink       m_Link;             // +0x00 in ServerFileMgr::m_ResTrees, m_pData = this
    void        *m_hFileTree;       // +0x0c df_* tree handle (also dsi _GetOrCopyFile)
} ServerFileTree;

struct ServerFileMgr_t                                      // +0x770 in CServerMgr, 0x38 bytes
{
    DLink       m_ResTrees;         // +0x00 list of ServerFileTree
    DDWORD      m_CurrentFileID;    // +0x0c
    HHASHTABLE  m_hFileTable;       // +0x10 (con_ShowUsedFiles) filename -> UsedFile
    CServerMgr  *m_pServerMgr;      // +0x14
    ObjectBank<struct UsedFile_t> m_UsedFileBank;   // +0x18 (Init(64, 512), 0x14-byte UsedFiles)
};
#include "concommand.h"         // engine strand: ConsoleState_t (0x4c; sm_InitConsoleCommands memsets 0x4c)

// SkyDef: (R) released AppHeaders (basedefs_de.h), 0x30 bytes.

// UsedFile (server file manager entry).
typedef struct UsedFile_t
{
    // (A) inline: the file name is the hash key (sf_AddUsedFile evaluates it before the other
    // fts_AddFile arguments, as an inline call does) .
    char*       GetFilename()   {return (char*)hs_GetElementKey(m_hElement, NULL);}

    HHASHELEMENT m_hElement;        // +0x00 (sf_AddUsedFile) (A)
    DDWORD      m_FileSize;         // +0x04 (GetSoundData) (A)
    DDWORD      m_FileID;           // +0x08 (sf_AddUsedFile) (A)
    short       m_Flags;            // +0x0c (sf_AddUsedFile) (A)
    ServerFileTree *m_pTree;        // +0x10 (sf_OpenFile2) (A)
} UsedFile;

#include "de_file.h"            // engine strand: TreeType enum (4 bytes) (AddResources: 50*4)

// File manager entry points (server_filemgr.cpp in later generations; LT1 file unknown).
void    sf_AddResources(ServerFileMgr *pMgr, char **pResources, int nResources,   // int: Shogo Linux sf_AddResources__FP15ServerFileMgr_tPPciP8TreeTypePi
                        TreeType *pTreeTypes, int *nTreesLoaded);           // Server.dll 0x20522
char*   sf_GetUsedFilename(ServerFileMgr *pMgr, UsedFile *pFile);         // Server.dll 0x20881
class DStream;
DStream* sf_OpenFile(ServerFileMgr *pMgr, char *pFilename);              // Server.dll 0x2059d
void    sf_Init(ServerFileMgr *pMgr, CServerMgr *pServerMgr);            // 0x20486 (engine strand)
void    sf_Term(ServerFileMgr *pMgr);                                     // 0x204d6
DStream* sf_OpenFile2(ServerFileMgr *pMgr, char *pFilename, int bAddUsedFile, short flags);  // 0x205b2
void    sf_CloseFile(ServerFileMgr *pMgr, DStream *pStream);             // 0x2063a (ours: name)
DRESULT sf_CopyFile(ServerFileMgr *pMgr, char *pSrc, char *pDest);       // 0x20643
BOOL    sf_DoesFileExist(ServerFileMgr *pMgr, char *pFilename, ServerFileTree **ppTree, DDWORD *pFileSize);  // 0x20695
int     sf_AddUsedFile(ServerFileMgr *pMgr, char *pFilename, short flags, UsedFile **ppFile);  // 0x20738
void    sf_ClearUsedFiles(ServerFileMgr *pMgr);                           // 0x20835

DRESULT dsi_SetupMessage(char *pMsg, int maxMsgLen, DRESULT dResult, va_list marker);   // Server.dll 0xa8a7


// ---------------------------------------------------------------------------------------------
// CServerMgr (Blood II 2.1: g_pServerMgr at Server.dll 0x4f5c0, Client.exe 0x91728).
// Size >= 0x820 ([TRACK] max offset 0x81c). The vtable at +0 is CNetHandler's (Init stores 'this'
// unadjusted into m_NetMgr.m_pHandler); LT1 has no ILTSoundMgr second vtable (AVP2 +0x04).
// ---------------------------------------------------------------------------------------------
// Engine strand: classes CServerMgr owns (Init/Term).
#include "MemoryIO.h"               // released StdLith CMemoryIO
#include "Huffman.h"                // engine strand Huffman.cpp
#include "streamsim.h"              // engine strand streamsim.h
#define NUM_COMPRESSION_TABLES  2   // Net_G.tbl, Net_UG.tbl (ours: name)

#include "smoveabstract_lt1.h"

// Keep these declarations local to preserve historical compiler context.
#ifndef __LMESSAGEHELPER_H__
class SLMessageHelper
{
public:
                    SLMessageHelper(CServerMgr *pServerMgr);
    virtual void    Slot0();        // OURS (stand-in for the vtable)
    CServerMgr      *m_pServerMgr;  // +0x04
};
#endif

// Engine strand: vtable order dtor, NewConnectionNotify, DisconnectNotify, HandleUnknownPacket (Shogo Linux
// __vt_10CServerMgr / __vt_11CNetHandler; Blood II 2.1 CServerMgr vtable at Server.dll 0x42868 =
// {0x21052, 0x1dbd5, 0x1dbf5, 0x1dc0d}).
class CNetHandler
{
public:
	virtual			~CNetHandler() {}
    virtual BOOL    NewConnectionNotify(CBaseConn *id, BOOL bIsLocal)=0;    // (A) s_net.cpp
    virtual void    DisconnectNotify(CBaseConn *id)=0;                      // (A)
    virtual void    HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort)=0;  // (S)
};

// Motion state of CalcMotion (motion.cpp; (S) MotionInfo): 0x40 bytes at CServerMgr+0x1a8.
typedef struct MotionInfo_t
{
    DObject     *m_pObj;            // +0x00 (GetPhysicsVector) (A)
    float       m_dt;               // +0x04 (A)
    DDWORD      m_Flags;            // +0x08 (A)
    DVector     *m_pVelocity;       // +0x0c (A)
    DVector     *m_pAcceleration;   // +0x10 (A)
    DVector     m_Force;            // +0x14 (serverde_impl.cpp GetGlobalForce) (ours: names of the force fields)
    DVector     m_UnitForce;         // +0x20 (SetForce)
    float       m_ForceMag;         // +0x2c (SetForce)
    float       m_SlideRatio;       // +0x30 [ClientShell.cpp: inline CServerMgr ctor = -0.7071f] (A MotionState m_SlideRatio)
    DVector     m_Offset;           // +0x34 (A)

    // (A) MotionState(): the default gravity; inline (the CServerMgr / CClientMgr constructors call the
    // out-of-line SetForce copy, Client.exe 0xf620).
    MotionInfo_t();
    // (S) name. Inline: Client.exe expands it into Eng_SPhysicsLT::SetGlobalForce; Server.dll keeps an
    // out-of-line COMDAT (0x20fef, emitted with server_interface.cpp's neighbours) (both).
    void        SetForce(DVector *pForce)
	{
		m_Force = *pForce;
		m_ForceMag = m_Force.Mag();
		if(m_ForceMag > 0.00001f)
		{
            m_UnitForce = m_Force;
            m_UnitForce /= m_ForceMag;
        }
        else
        {
            VEC_INIT(m_UnitForce);
        }
    }
} MotionInfo;

// The object at CServerMgr+0x43c: an interface released through vtable slot 1 (ours).
class CUnk43C
{
public:
    virtual void    Slot0();
    virtual void    Release();
};

class CServerMgr : public CNetHandler
{
public:
    // Server app interface (server_interface.cpp wraps these; (R) ServerInterface method names
    // GetNumClients/GetClientName/GetClientInfo/BootClient/GetErrorCode/GetErrorString; the
    // CServerMgr member names are (J)).
                CServerMgr();       // defined in servermgr_inl.h (Server.dll 0x20f30)
    virtual     ~CServerMgr();      // defined in servermgr_inl.h (Server.dll 0x2106e)

    virtual BOOL    NewConnectionNotify(CBaseConn *id, BOOL bIsLocal);     // 0x1dbd5 (S_Net.cpp)
    virtual void    DisconnectNotify(CBaseConn *id);                       // 0x1dbf5
    virtual void    HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort);  // 0x1dc0d

    BOOL        Init();                                                     // 0x25ee3 (engine strand)
    void        Term();                                                     // 0x2631a
    BOOL        Update(long flags, float curTime);                          // 0x26c3b (engine strand: server_interface) BOOL [32-bit returns]
    BOOL        AddResources(char **pResources, DDWORD nResources);         // 0x2663d
    void        SetGameInfo(void *pData, DDWORD dataLen);                   // 0x266b5
    int         GetNumClients();                                            // 0x266f7
    BOOL        GetPlayerName(int index, char *pName, int nMaxLen);         // 0x266fe
    BOOL        GetPlayerInfo(int index, ClientInfo *pCi);                  // 0x26743
    BOOL        BootPlayer(DDWORD dwClientID);                              // 0x267b0
    void        UpdateSounds(float fDeltaTime);                             // 0x26b66
    void        RemoveSounds();                                             // 0x26ba0
    void        SetupGlobals();                                             // 0x26f9e
    int         GetErrorCode();                                             // 0x26fb1
    void        GetErrorString(char *pStr, int maxLen);                     // 0x26fb5
    void        ResizeUpdateInfos(DWORD nAllocatedIDs);                     // 0x270b8
    DRESULT     DoRunWorld();                                               // 0x27ae7  (R) name
    DRESULT     DoStartWorld(char *pWorldName, DDWORD flags, float curTime);  // 0x27859 (A) (engine strand)
#ifdef __SERVERMGR_IMPL__ // OURS: TU-context guard -- ServerMgr.cpp's own methods; declared here they cost
// Keep these declarations local to preserve historical compiler context.
    DRESULT     LoadWorld(DStream *pStream, char *pWorldName);              // 0x26fcc (A)
    void        PreUpdateObjects();                                         // 0x26845 (S)
#endif
#if defined(__CLIENTSHELL_METHODS__) || defined(__SERVERMGR_IMPL__) // Genuine local-driver API consumers.
    BOOL        Listen(char *pDriverInfo, char *pListenInfo);               // Client.exe 0x55b50 (A)
    BOOL        TransferNetDriver(CBaseDriver *pDriver);                    // Client.exe 0x55ba0 (A)
    CBaseDriver* GetLocalDriver();                                          // Client.exe 0x57790 (A)
#endif
    void        SetupPacket(CPacket *pPacket);                              // 0x2886c (engine strand: name from the managers note)
    void        DoEndWorld(BOOL bKeepGeometryAround);                       // 0x27b67  (A) name
    void        InternalGetPlayerName(Client *pClient, char *pStr, int nMaxLen);  // 0x27ce2
    void        UntouchAllSoundData();                                      // 0x2813d
    void        HandleCommandChanges(Client *pClient, BYTE *pCommands, int nCommands);  // 0x27c90
    CSoundData* FindSoundData(UsedFile *pFile);                             // 0x27eb9
    CSoundData* GetSoundData(UsedFile *pFile);                              // 0x27edb
    CPacket*    GetPacket();                                                // 0x2881a (S) (serverde_impl.cpp)
    DBOOL       AddSound(PlaySoundInfo *pPlaySoundInfo);                    // 0x27cff (S) (si_PlaySound: DBOOL)

public:
    // +0x00 vtable (CNetHandler)
    StructBank  m_SoundDataBank;    // +0x004 (sm_RemoveAllSounds) (A)
    StructBank  m_SoundTrackBank;   // +0x020 (RemoveSounds) (A)
    DList       m_SoundDataList;    // +0x03c (A)
    DList       m_SoundTrackList;   // +0x04c (A)
    int         m_LastErrorCode;    // +0x05c (sm_SetupError, GetErrorCode) (A)
    char        m_ErrorString[MAX_ERRORSTRING_LEN+1];  // +0x060 (sm_SetupError) (A)
    DDWORD      m_State;            // +0x190 [INIT =1] SERV_ (A)
    DDWORD      m_ServerFlags;      // +0x194 [TRACK] (A)
    DDWORD      m_InternalFlags;    // +0x198 (sm_RemoveAllObjectsFromWorld) SIFLAG_ (A)
    struct MainWorld_t *m_pWorld; // +0x19c [TRACK 29 fns; Term: if(x) fn_7a5c(x), x=0] (ours; AVP2 MainWorld m_World)
    BOOL        m_bTrackChanges;     // +0x1a0 (DoEndWorld; LoadWorld sets 1) (A) (AVP2 0x664: "changed objects go on m_pChangeListHead")
    UsedFile    *m_pWorldFile;      // +0x1a4 (Init; sm_ConnectClientToWorld: m_FileID) (A) (engine strand)
    MotionInfo  m_MotionInfo;       // +0x1a8 (GetPhysicsVector) (S MotionInfo; AVP2 GetMotionState())
    SMoveAbstract *m_pMoveAbstract; // +0x1e8 (Init: new(8){vtable 0x42bc0, this}; Term: delete) (A)
    CollisionInfo *m_pCollisionInfo;   // +0x1ec [INIT =0 last; SMoveAbstract::GetCollisionInfo, DoTouchNotify] (A)
    float       m_FrameTime;        // +0x1f0 [INIT 0.0] (A) (timing block, AVP2 0xabc..0xae4)
    float       m_LastServerFPS;    // +0x1f4 (DoRunWorld) (A)
    float       m_TimeOffset;       // +0x1f8 (Init) (A) (engine strand: the timing block in the
    float       m_TargetTimeBase;   // +0x1fc                     Shogo 2.2 debug Init's statement order,
    float       m_TargetTime;       // +0x200                     names in AVP2's order)
    DDWORD      m_nTargetTimeSteps; // +0x204
    float       m_LastTargetTimeBase;   // +0x208
    float       m_GameTime;         // +0x20c
    DDWORD      m_FrameCode;        // +0x210
    float       m_TrueFrameTime;    // +0x214
    float       m_LastTime;         // +0x218
    DDWORD      m_DemoFramesRemaining;          // +0x21c (sm_PlayDemo = 0)
    CNetMgr     m_NetMgr;           // +0x220 [INIT m_NetMgr.Init("SERVER_PLAYER"); BootPlayer] (A)
    DList       m_Clients;          // +0x2f4 (A)
    CMemoryIO   m_MemoryIO;         // +0x304 (Init: SetCacheSize(5000) = word +0x31e) (ours: name)
    DDWORD      m_Unk_324;          // +0x324 (Init = 0)
    DDWORD      m_Unk_328;          // +0x328 (Init = 0)
    SLMessageHelper *m_pMessageHelper;  // +0x32c (Init/Term) new(8) + ctor 0x28a96 (ours: name;
                                    //   class name from the Mac order; SetupPacket 0x2886c copies it into CPacket+0xc)
    DStream     *m_pCompressStreams[NUM_COMPRESSION_TABLES];    // +0x330 (Init/Term) (ours: name)
    Huffman     *m_pCompressors[NUM_COMPRESSION_TABLES];        // +0x338 (Init/Term) (ours: name)
    DStream     *m_pTracePacketFile;    // +0x340 (Init/Term) (A)
    CClassMgr   m_ClassMgr;         // +0x344 (AddResources, SetupGlobals) (A)
    DObject     *m_pWorldObject;    // +0x378 [INIT =0; CreateTheWorldObject] (ours)
    DLink       m_RemovedObjectHead;// +0x37c (sm_FinishUpdateFrame) (A)
    StructBank  m_InterLinkBank;    // +0x388 [INIT sb_Init2(.., 0x14, 32, 32)] (A)
    StructBank  m_ClientStructNodeBank; // +0x3a4 [INIT (.., 0x18, 32, 16)] (A)
    StructBank  m_PropBank;         // +0x3c0 temporary properties for CreateObjectProps
    StructBank  m_FileIDInfoBank;   // +0x3dc [INIT (.., 0xa, 32, 32); sm_GetClientFileIDInfo: 0xa-byte FileIDInfo] (A m_BankCAC)
    DWORD       m_nObjInfos;        // +0x3f8 (ResizeUpdateInfos) (J,A)
    DWORD       m_nAllocatedIDs;    // +0x3fc (sm_CreateNewID) (J,A)
    HHASHTABLE  m_hNameTable;       // +0x400 (sm_CreateServerData; INIT hs_CreateHashTable(500, 2)) (J,A)
    DLink       m_FreeIDs;          // +0x404 (J,A)
    DLink       m_IDs;              // +0x410 (J,A)
    DList       m_Objects;          // +0x41c (sm_RemoveAllObjectsFromWorld) (J,A)
    DList       m_ClientReferences; // +0x42c [TRACK] (A)
    CUnk43C     *m_pUnk43C;         // +0x43c [INIT =0; sm_Fn1F935] (ours)
    CMoArray<DRecord> m_ObjectMap; // +0x440 (J,A) (cache words +0x448/+0x44a; Init SetCacheSize(100))
    DObject    *m_pChangeListHead; // +0x44c (sm_ClearChangedObjectList) (A)
    CSoundTrack *m_ChangedSoundTrackHead;   // +0x450 (J,A)
    HHASHTABLE  m_hModelTable;      // +0x454 [INIT hs_CreateHashTable(100, 1)] (A)
    void        *m_CacheList;       // +0x458 [INIT] (A)
    DDWORD      m_CacheListSize;    // +0x45c [INIT] (A)
    DDWORD      m_CacheListAllocedSize; // +0x460 [INIT] (A)
    ServerDE    *m_pServerInterface;// +0x464 [INIT; con_SpawnObject: ServerDE::GetClass, CreateObjectProps] (A)
    SkyDef      m_SkyDef;           // +0x468 [INIT -10/10/0/0] (A)
    WORD        m_SkyObjects[MAX_SKYOBJECTS];   // +0x498 [INIT memset 0xff] (A)
    StructBank  m_ObjectListBank;   // +0x4d4 [INIT (.., 8, 16, 4)] (A)
    StructBank  m_ObjectLinkBank;   // +0x4f0 [INIT (.., 8, 128, 64)] (A)
    StructBank  m_ServerEventBank;  // +0x50c [INIT (.., 0x158, 48, 32)] (A)
    ObjectBank<SObjData> m_SObjBank;// +0x528 [INIT SetCacheSize(64); Term] (A)
    ObjectMgr   m_ObjectMgr;        // +0x548 [INIT om_Init(&m_ObjectMgr, 0)] (A)
    CStringHolder m_StringHolder;   // +0x760 [INIT SetAllocSize(300)] (A)
    ServerFileMgr m_FileMgr;        // +0x770 (AddResources) (A)
    void        *m_pCurProps;       // +0x7a8 [INIT =0; LoadObjects] (A) PropEntry list
    void        *m_pGameInfo;       // +0x7ac (SetGameInfo) (J,A)
    DDWORD      m_GameInfoLen;      // +0x7b0 (SetGameInfo) (J,A)
    ConsoleState m_ConsoleState;    // +0x7b4 [INIT sm_InitConsoleCommands(this, &m_ConsoleState)] (A)
                                    //   (engine strand: the real ConsoleState_t, 0x4c bytes)
    BYTE        m_Unk_800[8];
    FILE        *m_pDemoFile;       // +0x808 demo recording
    DBYTE       *m_pDemoBuffer;     // +0x80c (Init = 0; sm_PlayDemo) the demo file being played (ours)
    DBYTE       *m_pDemoPos;        // +0x810 (Init = 0; sm_ReadDemoData) (ours)
    DBYTE       *m_pDemoEnd;        // +0x814 (Init = 0; sm_ReadDemoData) (ours)
    float       m_DemoStartTime;    // +0x818 (sm_PlayDemo, sm_StopDemoPlayback) (ours)
    ServerAppHandler *m_pServerAppHandler;  // +0x81c [INIT; TRACK dsi_PrintToConsole] (A)
};

LT1_CHECKOFFSET(CServerMgr, m_SoundDataBank, 0x4)
LT1_CHECKOFFSET(CServerMgr, m_LastErrorCode, 0x5c)
LT1_CHECKOFFSET(CServerMgr, m_State, 0x190)
LT1_CHECKOFFSET(CServerMgr, m_FrameTime, 0x1f0)
LT1_CHECKOFFSET(CServerMgr, m_NetMgr, 0x220)
LT1_CHECKOFFSET(CServerMgr, m_Clients, 0x2f4)
LT1_CHECKOFFSET(CServerMgr, m_ClassMgr, 0x344)
LT1_CHECKOFFSET(CServerMgr, m_RemovedObjectHead, 0x37c)
LT1_CHECKOFFSET(CServerMgr, m_nObjInfos, 0x3f8)
LT1_CHECKOFFSET(CServerMgr, m_ObjectMap, 0x440)
LT1_CHECKOFFSET(CServerMgr, m_SkyDef, 0x468)
LT1_CHECKOFFSET(CServerMgr, m_SObjBank, 0x528)
LT1_CHECKOFFSET(CServerMgr, m_ObjectMgr, 0x548)
LT1_CHECKOFFSET(CServerMgr, m_FileMgr, 0x770)
LT1_CHECKOFFSET(CServerMgr, m_ConsoleState, 0x7b4)
LT1_CHECKOFFSET(CServerMgr, m_pServerAppHandler, 0x81c)
// Keep these layout checks in place to preserve historical compiler context.


// Globals.
extern CServerMgr           *g_pServerMgr;          // Server.dll 0x4f5c0 (SetupGlobals) (J)
extern CClassMgr            *g_pClassMgr;           // Server.dll 0x4f5c4 (SetupGlobals) (A)
extern ObjectBank<DLink>    g_DLinkBank;            // Server.dll 0x4f5a0  (J)


// ---------------------------------------------------------------------------------------------
// sm_* functions (LT1 signatures: explicit CServerMgr*).
// ---------------------------------------------------------------------------------------------
DRESULT     sm_AllocateID(CServerMgr *pServerMgr, DLink **ppIDLink, WORD objectID);
void        sm_FreeID(CServerMgr *pServerMgr, DLink *pIDLink);
DRESULT     sm_CreateNewID(CServerMgr *pServerMgr, DLink **pID);
DRESULT     sm_SetupError(CServerMgr *pServerMgr, DRESULT theError, ...);
void        sm_RemoveAllObjectsFromWorld(CServerMgr *pServerMgr, BOOL bRemoveStaticObjects);
DRESULT     sm_RemoveObjectFromWorld(CServerMgr *pServerMgr, LPBASECLASS pObject);   // 0x27517
void        sm_ClearChangedObjectList(CServerMgr *pServerMgr);
void        sm_ClearChangedSoundTrackList(CServerMgr *pServerMgr);
void        sm_FinishUpdateFrame(CServerMgr *pServerMgr);
void sm_UpdateClientStates(CServerMgr *pServerMgr);
void sm_UpdateClientsInWorld(CServerMgr *pServerMgr);
void sm_MergeClientChangeLists(CServerMgr *pServerMgr);
DRESULT     sm_CheckObjectIntegrity(CServerMgr *pServerMgr);
void sm_RemoveAllSounds(CServerMgr *pServerMgr);
void sm_RemoveAllUnusedSoundData(CServerMgr *pServerMgr);
void sm_RemoveAllUnusedSoundTracks(CServerMgr *pServerMgr);
void sm_RemoveAllSoundInstances(CServerMgr *pServerMgr);

void s_DisassociateClientsFromObjects(CServerMgr *pServerMgr);
void sm_ClearAutoDeactivate(CServerMgr *pServerMgr);
void        sm_ActivateObject(DObject *pObj, void *pUser);

// Other TUs.
void        sm_SetObjectStateFlags(CServerMgr *pServerMgr, DObject *pObj, DDWORD flags);  // S_Object.cpp 0x1f832
extern BOOL g_bAutoDeactivate;      // Server.dll 0x4eec8 (A) name
// The loaded world points to the main BSP at +4.
#if !defined(__NETMGR_DRIVER_CALLS__) && !defined(__S_CLIENT_CPP__)
// Keep this opaque local view conditional to preserve historical compiler context.
class CTUContextPad
{
public:
    virtual void    Slot0();
    virtual void    Slot1();
};
#endif
#if defined(__SHELLNET_WORLD__) || defined(__CLIENTSHELL_WORLD__)  // OURS: TU-context guard (shellnet.cpp, ClientShell.cpp; see WorldBsp_t)
// The world's fog table (OURS: layout from shellnet OnFogLightPacket / RelightWorldPoints; (S) type name).
// de_world_lt1.h has the fog-grid dimensions as an array in FogTable_t.
// Moving both grid declarations to a common header changed exact world and network routines.
typedef struct FogTable_t
{
    DBYTE       *m_pData;           // +0x00
    DDWORD      m_DataSize;         // +0x04
    int         m_Dims[3];          // +0x08
    int         m_XSizeTimesYSize;  // +0x14
    DVector     m_Min;              // +0x18
} FogTable;
#endif
// de_world_lt1.h owns the allocated 0xcc MainWorld_t.
// The client shell updates effects and the network handler updates fog samples directly.
typedef struct MainWorld_t
{
#ifdef __CLIENTSHELL_WORLD__
    struct SurfaceEffectInst_t *m_pSurfaceEffects;   // +0x00
#else
    void            *m_pSurfaceEffects; // +0x00 SurfaceEffectInst_t
#endif
    WorldBsp        *m_pWorldBsp;       // +0x04
#if defined(__SHELLNET_WORLD__) || defined(__CLIENTSHELL_WORLD__)
    FogTable        m_FogTable;         // +0x08
#else
    DBYTE           m_FogTable[0x24];   // +0x08 FogTable_t
#endif
    DBYTE           m_LightTable[0x48]; // +0x2c LightTable_t
    DVector         m_ExtentsMin;       // +0x74 world box - 200
    DVector         m_ExtentsMax;       // +0x80 world box + 200
    DVector         m_ExtentsDiffInv;   // +0x8c 1 / (max - min)
    BOOL            m_bLoaded;          // +0x98 (DoStartWorld)
    DStream         *m_pWorldStream;    // +0x9c the open world file (DoStartWorld / DoEndWorld)
    WorldData       **m_WorldModels;    // +0xa0
    DDWORD          m_nWorldModels;     // +0xa4
    DList           m_WorldModelList;   // +0xa8
    char            *m_pInfoString;     // +0xb8
    DLink           m_ShellLink;        // +0xbc CClientShell::m_Worlds (ClientShell.cpp)
    void            *m_hRenderContext;  // +0xc8 (ClientShell.cpp BindWorlds / UnbindWorlds)
} MainWorld;
void        w_DestroyWorld(MainWorld *pWorld);                      // Server.dll 0x7a5c (ours: name)
extern float g_ServerFPS;           // Server.dll 0x47ce0 (A) name
DRESULT     sm_StartCachingFiles(CServerMgr *pServerMgr, BOOL bBuildCacheList);    // 0x27690 (S)
DRESULT     sm_EndCachingFiles(CServerMgr *pServerMgr);                 // 0x276ee (S)
DRESULT     sm_CacheEasyStuff(CServerMgr *pServerMgr);                  // 0x2779e (S)
DRESULT     sm_CacheFile(CServerMgr *pServerMgr, DDWORD fileType, char *pFilename);   // 0x2864e (S)
void        model_Destroy(Model *pModel);                               // 0x1462f (ours: name)
void        sm_RemoveOldClientRefObjects(CServerMgr *pServerMgr);       // S_Object.cpp 0x1f954 (A) name
void        sm_ClearClientReferenceList(CServerMgr *pServerMgr);        // S_Object.cpp 0x1f8c6 (A) name
BOOL        sm_SetClientState(CServerMgr *pServerMgr, Client *pClient, int state);  // s_client 0x1c3ba (A)
void        DeleteTheWorldObject(CServerMgr *pServerMgr);               // S_Object.cpp 0x1ed3b (S)
DRESULT     sm_StopDemoRecord(CServerMgr *pServerMgr);                  // s_record.cpp 0x1fa24 (ours: name)
DRESULT     sm_StopDemoPlayback(CServerMgr *pServerMgr);                // s_record.cpp 0x1fce7 (ours: name)
// Destroys and frees a game object. Inline (header; AVP2 has it inline in servermgr.cpp): out-of-line
// COMDAT at Server.dll 0x23c27 (first user's TU), inlined into Client.exe's sm_FreeObjectScript.
inline void sm_DeleteObjectOfClass(CServerMgr *pServerMgr, ClassDef *pClass, LPBASECLASS pObject);
void        sm_FreeObjectScript(CServerMgr *pServerMgr, DObject *pObject);
DRESULT     sm_AddObjectToWorld(CServerMgr *pServerMgr, LPBASECLASS pBaseClass, ClassDef *pClass,
                                ObjectCreateStruct *pStruct, WORD objectID, float initialUpdateReason,
                                DObject **ppOut);   // (S) Shogo Linux signature

typedef struct Attachment_t         // (A) Attachment
{
    DVector     m_OffsetPos;        // +0x00 (FillPacketFromInfo) (A m_Offset.m_Pos)
    DRotation   m_OffsetRot;        // +0x0c (FillPacketFromInfo) (A m_Offset.m_Rot)
    WORD        m_nParentID;        // +0x1c (A)
    WORD        m_nChildID;         // +0x1e (sm_RemoveObjectFromWorld) (A)
    DDWORD      m_iSocket;          // +0x20 (FillPacketFromInfo) (A)
    struct Attachment_t *m_pNext;   // +0x24 (sm_RemoveObjectFromWorld) (A)
} Attachment;
// MID_PARENTATTACHMENTREMOVED (10): (R) released AppHeaders serverobj_de.h .

struct ObjectMgr_t;
DRESULT     om_CreateObject(ObjectMgr *pMgr, ObjectCreateStruct *pStruct, DObject **ppObject);  // 0x1aaab (R)
DRESULT     om_DestroyObject(ObjectMgr *pMgr, DObject *pObject);                               // 0x1acd2 (S)
DRESULT     sm_InitExtraData(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct);  // 0x20357 (S)
DRESULT     sm_TermExtraData(CServerMgr *pServerMgr, DObject *pObject);                         // 0x2037c (S)
struct WorldModelInstance_t;
void        InitialWorldModelRotate(struct WorldModelInstance_t *pInstance);                    // 0x15eb3 (S)
DRESULT     sm_UpdateInBspStatus(CServerMgr *pServerMgr, DObject *pObject);                     // 0x1ed47 (S)
inline DRESULT SetObjectChangeFlags(CServerMgr *pServerMgr, DObject *pObj, DDWORD flags);      // s_Object.h, below
DDWORD      sm_GetNewObjectChangeFlags(CServerMgr *pServerMgr, DObject *pObject);               // 0x1edbd (S)
void        sm_SetSendSkyDef(CServerMgr *pServerMgr);                                           // 0x1d422 (A)
DRESULT     sm_RemoveObjectFromSky(CServerMgr *pServerMgr, DObject *pObject);                   // 0x1d4d1 (A)
void        DetachObjectStanding(DObject *pObject);                                              // 0x15b99 (S)
void        DetachObjectsStandingOn(DObject *pObject);                                           // 0x15bcd (S)
void        obj_RemoveNodeObjFromBsp(DObject *pObject);                                          // 0x835d (S)
extern DDWORD g_ObjectMemory;       // Server.dll 0x4f588  (J,A)
DRESULT     sm_CreateServerData(CServerMgr *pServerMgr, ObjectCreateStruct *pStruct, ClassDef *pClass,
                                DObject *pObject, LPBASECLASS pBaseClass, SObjData **ppData);
DRESULT     sm_DestroyServerData(CServerMgr *pServerMgr, DObject *pObject);

// Client references (S_Object.cpp).
struct ClientRef
{
    DLink       m_Link;             // +0x00 (sm_DestroyServerData) (A)
    DDWORD      m_ClientFlags;      // +0x0c (sm_CreateNextObject: dword store) (A)
    WORD        m_ObjectID;         // +0x10 [TRACK sm_FindClientRefFromObject 0x1f904] (A)
    char        m_ClientName[1];    // +0x12 (sm_CreateNextObject: dalloc(0x14 + strlen)) (A)
};
ClientRef*  sm_FindClientRefFromObject(CServerMgr *pServerMgr, DObject *pObject);   // 0x1f904 (A) name
#define LINKTYPE_INTERLINK      0   //  (A)
#define LINKTYPE_CONTAINER      1   //  (A)
#define LINKTYPE_SOUND          2   //  (A)
void        BreakInterLinks(CServerMgr *pServerMgr, DObject *pObject, DDWORD linkType, BOOL bNotify);  // 0x11197 (A)
#define CLIENT_WAITINGTOENTERWORLD  1                   // (DoEndWorld) (A) name
#define SERV_RUNNINGWORLD           0                   // (DoRunWorld) (A)
#define SERV_NOSTATE                1                   // (DoEndWorld) (A)
void       *obj_AddNodeObjToBsp(struct WorldBsp_t *pWorldBsp, DObject *pObj, DVector *pPos, float radius);  // 0x8287 (ours: name; returns the node)
void        sm_UpdateClientState(CServerMgr *pServerMgr, Client *pClient);     // s_client.cpp 0x1c655
void        sm_UpdateClientInWorld(CServerMgr *pServerMgr, Client *pClient);   // s_client.cpp 0x1ccea
void        sm_RemoveObjectsThatNeedToGetRemoved(CServerMgr *pServerMgr);      // S_Object.cpp 0x1f6d4
void        DisconnectLinks(CServerMgr *pServerMgr, DObject *pObj, void *pOther); // interlink 0x110ed (ours: types)

// s_Object.h (the inventory attributes Server.dll 0x1f0ad to C:\proj\DE\MiniServ\s_Object.h): inline,
// out-of-line COMDAT in Server.dll, inlined into Client.exe's sm_AddObjectToWorld (both).
// LT1 vs AVP2: no IFLAG_OBJECTGOINGAWAY test; the change list is only fed while a world is loaded
// (m_bTrackChanges and m_pWorld).
inline DRESULT SetObjectChangeFlags(CServerMgr *pServerMgr, DObject *pObj, DDWORD flags)
{
    // This object should be in the world..
    if(!(pObj->m_InternalFlags & IFLAG_INWORLD))
    {
        RETURN_ERROR_PARAM(1, SetObjectChangeFlags, DE_OBJECTNOTINWORLD, pObj->sd->m_pClass->m_ClassName);
	}

    if(pServerMgr->m_ObjectMap[pObj->m_ObjectID].m_nRecordType != RECORDTYPE_LTOBJECT ||
		!pServerMgr->m_ObjectMap[pObj->m_ObjectID].m_pRecordData)
	{
        RETURN_ERROR_PARAM(1, SetObjectChangeFlags, DE_ERROR, pObj->sd->m_pClass->m_ClassName);
    }

    // Make sure not to re-add it and screw it up.
    if(pObj->sd->m_ChangeFlags == 0 && pServerMgr->m_bTrackChanges && pServerMgr->m_pWorld)
{
		pObj->sd->m_pChangeNext = pServerMgr->m_pChangeListHead;
		pServerMgr->m_pChangeListHead = pObj;
	}

	pObj->sd->m_ChangeFlags |= flags;
    return DE_OK;
}

inline void sm_DeleteObjectOfClass(CServerMgr *pServerMgr, ClassDef *pClass, LPBASECLASS pObject)
{
	CClassData *pClassData;

	pClassData = (CClassData*)pClass->m_pInternal[pServerMgr->m_ClassMgr.m_ClassIndex];
	pClass->m_DestructFn(pObject);
	sb_Free(&pClassData->m_ObjectBank, pObject);
}

// CSoundTrack::Term (inline, SoundTrack.h): Server.dll 0x26c19 , inlined in Client.exe.
inline void CSoundTrack::Term()
{
    if(m_pIDLink)
        sm_FreeID(g_pServerMgr, m_pIDLink);

    m_pSoundData = NULL;
    m_pIDLink = NULL;
}

// SoundTrack.h (Linux: weak SetSoundTrackChangeFlags__FP10CServerMgrP11CSoundTrackUl): inline, out-of-line
// COMDAT with SoundTrack.cpp at Server.dll 0x291b1 . The Linux build splits the change-list add
// into sm_GetNewSoundTrackChangeFlags / AddSoundTrackToChangeList inlines (later form); LT1 adds the
// track when its change flags were 0, like SetObjectChangeFlags.
inline DRESULT SetSoundTrackChangeFlags(CServerMgr *pServerMgr, CSoundTrack *pSoundTrack, DDWORD flags)
{
    if(pServerMgr->m_ObjectMap[GetLinkID(pSoundTrack->m_pIDLink)].m_nRecordType != RECORDTYPE_SOUND ||
		!pServerMgr->m_ObjectMap[GetLinkID(pSoundTrack->m_pIDLink)].m_pRecordData)
	{
        RETURN_ERROR(1, SetSoundTrackChangeFlags, DE_ERROR);
    }

    if(pSoundTrack->m_wChangeFlags == 0)
{
	pSoundTrack->m_pChangedNext = pServerMgr->m_ChangedSoundTrackHead;
	pServerMgr->m_ChangedSoundTrackHead = pSoundTrack;
}

	pSoundTrack->m_wChangeFlags |= flags;
    return DE_OK;
}

// interlink.cpp (Server.dll 0x11269; name and parameter types: Shogo Linux symbols).
DRESULT     CreateInterLink(CServerMgr *pServerMgr, DObject *pOwner, void *pOther, DDWORD linkType);

// Engine strand (Init/Term callees).
DRESULT     om_Init(ObjectMgr *pMgr, BOOL bClient);                     // objectmgr.cpp 0x1a8c9 (A)
DRESULT        om_Term(ObjectMgr *pMgr);                                   // objectmgr.cpp 0x1aa46 (A)
ServerDE*   CreateLTServerDE(CServerMgr *pServerMgr);                   // serverde_impl.cpp 0x215a7 (S)
void        InitServerNetHandlers();                                    // S_Net.cpp 0x1e932 (A) name
void        sm_RemoveClient(CServerMgr *pServerMgr, Client *pClient);   // s_client.cpp 0x1c1ea (S)
void        DeleteModels(CServerMgr *pServerMgr);                       // S_Object.cpp 0x1ee88 (S)
void        sm_Fn1F935(CServerMgr *pServerMgr);                         // S_Object.cpp 0x1f935 (unidentified, ours)
void        sm_InitConsoleCommands(CServerMgr *pServerMgr, ConsoleState *pState);  // s_concommand.cpp
void sm_TermConsoleCommands(ConsoleState *pState);
void        str_ShowAllStringsAllocated(void (*fn)(char *pString, void *pUser), void *pUser);  // stringmgr.cpp
void        _ServerStringWhine(char *pString, void *pUser);             // ServerMgr.cpp 0x2662c (S)
extern char *g_CFilenames[NUM_COMPRESSION_TABLES];          // Server.dll 0x49ef8 (Shogo Linux name)

// S_Net.cpp neighbours (engine strand).
typedef DRESULT (*ServerPacketHandlerFn)(CServerMgr *pServerMgr, CPacket *pPacket, Client *pClient);
struct FTServ_t;
Client*     sm_OnNewConnection(CServerMgr *pServerMgr, CBaseConn *id, BOOL bIsLocal);  // s_client.cpp 0x1babc (S)
void        sm_OnBrokenConnection(CServerMgr *pServerMgr, CBaseConn *id);   // s_client.cpp 0x1c04b (A) name
Client*     sm_FindClient(CServerMgr *pServerMgr, CBaseConn *id);           // s_client.cpp 0x1d3c6 (S)
BOOL        fts_ProcessPacket(struct FTServ_t *hServ, CPacket *pPacket);    // ftserv.cpp 0xb2f2 (S)
DRESULT     sm_DemoRecordPacket(CServerMgr *pServerMgr, Client *pClient, CPacket *pPacket);   // s_record.cpp 0x1fabc (ours: name)
void        FillInPlaysoundMessage(CServerEvent *pEvent, Client *pClient, CPacket *pPacket);  // S_Net.cpp 0x1e62e (A)

// S_Object.cpp
DObject*   sm_FindObject(CServerMgr *pServerMgr, WORD objectID);
DRecord*   sm_FindRecord(CServerMgr *pServerMgr, WORD objectID);
DLink*      sm_FindInFreeList(CServerMgr *pServerMgr, WORD objectID);


#endif  // __SERVERMGR_LT1_H__
