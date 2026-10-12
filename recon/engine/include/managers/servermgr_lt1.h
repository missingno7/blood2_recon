// servermgr_lt1.h -- server-side manager layouts (LithTech 1.0, Blood II 2.1 Server.dll / Client.exe):
// CServerMgr, Client, ObjInfo, DRecord, SObjData, DObject (server view), CSoundTrack, CSoundData.
//
// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, seed pass "managers"; NOT original
// Monolith source. Staging only (build/seedpass/managers); adoption into recon/engine is the Server.dll
// worker's decision. Compiled into every staging TU, so every [STRICT] offset below is re-proven by
// each build (scripts/seed_mgr_build.py) -- a wrong offset breaks an EXACT match.
//
// Provenance per field:
//   [STRICT fn]  offset/size used by the strictly matched (EXACT_MATCH) function fn, compiled from this
//                header with the Blood II toolchain (Server.dll /O1 and Client.exe /O2)
//   [TRACK]      offset seen through a CServerMgr-typed register in not-yet-matched code
//                (scripts/seed_mgr_fields.py --propagate 0x4f5c0); size from the access only
//   [INIT]       written by CServerMgr::Init (Server.dll 0x25ee3) / Term (0x2631a), not yet matched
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
#include "dhashtable.h"          // worker's reconstruction (recon/engine/DE/Shared), hs_* API

// Compile-time layout checks (VC5 has no static_assert).
#define LT1_CHECKOFFSET(type, member, off) \
    typedef char LT1_check_##type##_##member[(offsetof(type, member) == (off)) ? 1 : -1];
#define LT1_CHECKSIZE(type, size) \
    typedef char LT1_checksize_##type[(sizeof(type) == (size)) ? 1 : -1];


// ---------------------------------------------------------------------------------------------
// Object IDs.
// ---------------------------------------------------------------------------------------------

#define INVALID_OBJECTID        ((unsigned short)-1)    // [STRICT sm_AllocateID] (J) name
#define IDFLAG_BLOCKEDID        (1<<30)                 // [STRICT sm_AllocateID, sm_FindInFreeList] (J)
#define IDFLAG_MASK             IDFLAG_BLOCKEDID        // (J)
#define SM_MAX_ALLOCATED_IDS    0xFFFF0FFF              // [STRICT sm_CreateNewID] (ours; AVP2: MAX_OBJECTIDS)
#define UPDATEINFO_CACHESIZE    40                      // [STRICT ResizeUpdateInfos] (J)
#define UPDATEINFO_NUMSTART     200                     // [INIT m_nObjInfos = 200] (A)
#define RECORDTYPE_LTOBJECT     1                       // [STRICT sm_FindObject] (J)
#define RECORDTYPE_SOUNDTRACK   2                       // [TRACK CSoundTrack::Init 0x29038 stores 2] (ours)
#define MAX_ERRORSTRING_LEN     300                     // [STRICT sm_SetupError] (A) name
#define MAX_SKYOBJECTS          30                      // [INIT memset 0x3c] (A) name

#define SIFLAG_REMOVINGALLOBJECTS   1                   // [STRICT sm_RemoveAllObjectsFromWorld] (A)
#define SFLAG_BUILDINGCACHELIST     (1<<4)              // [STRICT sm_StartCachingFiles] (A) (in m_InternalFlags)

#define CLIENT_INWORLD          3                       // [STRICT sm_MergeClientChangeLists] (A)
#define DISCONNECTREASON_KICKED 6                       // [STRICT BootPlayer] (J) name

inline DWORD GetLinkID(DLink *pLink)            {return (DWORD)pLink->m_pData;}    // (J)
inline void  SetLinkID(DLink *pLink, DWORD id)  {pLink->m_pData = (void*)id;}      // (J)


// [STRICT CMoArray<DRecord>::Insert, sm_CreateNewID, sm_FindObject] 8 bytes. (J) DRecord;
// AVP2 calls it ObjectMapEntry.
typedef struct DRecord_t
{
    BYTE    m_nRecordType;      // +0x0 [STRICT sm_CreateNewID, sm_FindObject, cm_FindObject] (J,A)
    void    *m_pRecordData;     // +0x4 [STRICT sm_FindObject, cm_FindObject] (J,A)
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
// CSoundData (C:\proj\DE\win\SoundData.cpp; worker's recon/engine/DE/win/SoundData.h has the class).
// 0x18 bytes [INIT sb_Init2(&m_SoundDataBank, 0x18, ..)].
// NOTE for the worker: +0x14 is a flags DWORD (bit 0 = touched): UntouchAllSoundData does
// 'and [x+0x14], ~1', sm_RemoveAllUnusedSoundData 'test byte [x+0x14], 1' [STRICT]. Jupiter has
// m_dwFlags exactly at +0x14 (m_bTouched follows at +0x18, absent in LT1).
// ---------------------------------------------------------------------------------------------
#define SOUNDDATAFLAG_TOUCHED   1                       // (ours)

class CSoundData
{
public:
    BOOL        Init(UsedFile *pFile, class DStream *pStream, DDWORD dwFileSize);  // worker: 0x28e5f
    void        Term();                                                             // worker: 0x28ed0

    DLink       m_Link;         // +0x00 [STRICT sm_RemoveAllUnusedSoundData dl_RemoveAt] (J)
    UsedFile    *m_pFile;       // +0x0c [STRICT FindSoundData] (J)
    float       m_fDuration;    // +0x10 [STRICT worker CSoundData::Init 0x28e5f] (J)
    DWORD       m_dwFlags;      // +0x14 [STRICT UntouchAllSoundData, sm_RemoveAllUnusedSoundData] (J)
};


// ---------------------------------------------------------------------------------------------
// InterLink (interlink.cpp): only m_pOwner is used here.
// ---------------------------------------------------------------------------------------------
struct InterLink                    // 0x14 bytes [INIT sb_Init2(&m_InterLinkBank, 0x14, ..)]
{
    DWORD       m_Type;         // +0x00 [STRICT interlink.cpp] LINKTYPE_ (A)
    DObject    *m_pOwner;      // +0x04 [STRICT CSoundTrack::GetObject (0x1e573), interlink.cpp] (A)
    void        *m_pOther;      // +0x08 [STRICT interlink.cpp] (A)
    DLink       *m_pOwnerLink;  // +0x0c [STRICT interlink.cpp] (A)
    DLink       *m_pOtherLink;  // +0x10 [STRICT interlink.cpp] (A)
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
                    CSoundData *pSoundData);        // Server.dll 0x29038 (SoundTrack.cpp) [STRICT]
    void        Update(float fDeltaTime);           // Server.dll 0x2922d (SoundTrack.cpp) [STRICT]
    BOOL        GetRemove()     {return m_bRemove;}  // (A) inline
    // Inline in SoundTrack.h: Client.exe inlines it (OnSoundUpdatePacket 0x4bb20); the Server.dll
    // out-of-line copy is 0x1c2a7 (s_client.cpp's COMDAT) [STRICT].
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
                                 //   every TU, shift strict functions in C_Util, MoveObject, NetMgr, S_Net, s_client, shellnet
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
    // Some sounds the client has to tell us when it's done (A; mask 0x228 [STRICT Server.dll 0x1e591,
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
    DLink       *m_pIDLink;         // +0x0c [STRICT] (A)
    BOOL        m_bRemove;          // +0x10 [STRICT UpdateSounds] (A)
    UsedFile    *m_pFile;           // +0x14 [STRICT sm_RemoveAllUnusedSoundTracks] (A)
    CSoundData  *m_pSoundData;      // +0x18 [STRICT] (A)
    float       m_fStartTime;       // +0x1c (A)
    float       m_fTimeLeft;        // +0x20 (A)
    float       m_fDuration;        // +0x24 (A)
    DDWORD      m_nClientRefs;      // +0x28 [STRICT UpdateSounds] (A)
    WORD        m_wChangeFlags;     // +0x2c [STRICT] (A)
    CSoundTrack *m_pChangedNext;    // +0x30 [STRICT] (A)
    DDWORD      m_dwFlags;          // +0x34 [STRICT] PLAYSOUND_ (A)
    union
{
        InterLink   *m_pInterLink;
        DObject    *m_pClientLocalObject;
    };                              // +0x38 [STRICT GetObject] (A)
    BYTE        m_nPriority;        // +0x3c [TRACK] (A)
    float       m_fOuterRadius;     // +0x40 [TRACK] (A)
    float       m_fInnerRadius;     // +0x44 [TRACK] (A)
    BYTE        m_nVolume;          // +0x48 [TRACK] (A)
    DVector     m_vPosition;        // +0x4c [TRACK] (A)
};


// CPacket / SmartPointer<CPacket>: the packet strand's Packet.h / refobj.h (seeded unit "packet",
// verified EXACT there). Engine strand integration: the former stub class here (vtable slots, +0x34
// m_DataLen, +0x38 m_Pos) is the real CPacket (m_Pos = m_ReadWritePos); CPacketRef (AVP2 name) is LT1's
// SmartPointer<CPacket> (Shogo Linux symbols), whose operator=(CPacket*) is Server.dll 0xe1c2 [STRICT].
#include "packet.h"
typedef SmartPointer<CPacket> CPacketRef;

// ---------------------------------------------------------------------------------------------
// Server object data (AVP2 ServerData / Jupiter SObjData). 0x4c bytes [INIT ObjectBank Term:
// sb_Init(&m_SObjBank.m_Bank, 0x4c, 32)].
// ---------------------------------------------------------------------------------------------
typedef struct SObjData_t
{
    DLink       m_Links;            // +0x00 [STRICT sm_CreateServerData] (A)
    HHASHELEMENT m_hName;           // +0x0c [STRICT sm_CreateServerData, sm_DestroyServerData] (A)
    float       m_NextUpdate;       // +0x10 [STRICT sm_CreateServerData] (A)
    float       m_fDeactivationTime;// +0x14 [STRICT sm_CreateServerData, sm_ClearAutoDeactivate] (A)
    float       m_fDeactivateTimer; // +0x18 [STRICT] (A)
    struct Client_t *m_pClient;       // +0x1c [STRICT] (A)
    LPBASECLASS m_pObject;          // +0x20 [STRICT sm_RemoveAllObjectsFromWorld] (A)
    ClassDef    *m_pClass;          // +0x24 [STRICT sm_RemoveAllObjectsFromWorld] (A)
    DLink       *m_pIDLink;         // +0x28 [STRICT sm_CreateServerData] (A)
    CPacketRef  m_SFXMsg;           // +0x2c [STRICT sm_CreateServerData; ObjectBank ctor/dtor] (A m_pSFXMsg)
    UsedFile    *m_pFile;           // +0x30 [STRICT sm_CreateServerData] (A)
    UsedFile    *m_pSkin;           // +0x34 [STRICT sm_CreateServerData] (J m_pSkin; AVP2 has 4 skins)
    DLink       m_ListNode;         // +0x38 [STRICT sm_CreateServerData, sm_DestroyServerData] (A)
    DObject    *m_pChangeNext;     // +0x44 [STRICT sm_ClearChangedObjectList] (A) (AVP2 +0x50)
    WORD        m_ChangeFlags;      // +0x48 [STRICT sm_MergeClientChangeLists] (A) (AVP2 +0x58)
    WORD        m_NetFlags;         // +0x4a (A)
} SObjData;
LT1_CHECKSIZE(SObjData, 0x4c)


// ---------------------------------------------------------------------------------------------
// DObject, server view (C:\proj\DE\Shared\de_objects.h in later generations). Only the members
// used by matched server code.
// ---------------------------------------------------------------------------------------------
struct Attachment_t;
class DObject
	{
public:
    // (A) inline: Blood II 2.1 inlines it as a DBOOL (byte) test in sm_AddObjectToWorld [STRICT].
    DBOOL       HasWorldModel()     {return m_ObjectType == OT_WORLDMODEL || m_ObjectType == OT_CONTAINER;}

    DLink       m_WTLink;           // +0x00 [STRICT sm_ClearAutoDeactivate: m_pNext == &m_WTLink means
                                    //        'not in the world tree'] (ours; AVP2 m_Link60 plays this role)
    BYTE        m_Unk_00C[0x18 - 0xc];
    void        *m_pBspLinks;       // +0x18 [STRICT sm_UpdateInBspStatus: NULL = not in the BSP] (ours)
    BYTE        m_Unk_01C[0x28 - 0x1c];
    DDWORD      m_Flags;            // +0x28 [STRICT con_DisableWMPhysics: FLAG_BOXPHYSICS] (A) (engine strand)
    DDWORD      m_UserFlags;        // +0x2c [STRICT FillPacketFromInfo] (A)
    BYTE        m_ColorR;           // +0x30 [STRICT FillPacketFromInfo] (A)
    BYTE        m_ColorG;           // +0x31 (A)
    BYTE        m_ColorB;           // +0x32 (A)
    BYTE        m_ColorA;           // +0x33 (A)
    struct Attachment_t *m_Attachments; // +0x34 [STRICT sm_RemoveObjectFromWorld] (A)
    DVector     m_Pos;              // +0x38 [STRICT sm_ClearAutoDeactivate] (A)
    DRotation   m_Rotation;         // +0x44 [STRICT FillPacketFromInfo] (A)
    DVector     m_Scale;            // +0x54 [STRICT FillPacketFromInfo] (A)
    float       m_Radius;           // +0x60 [STRICT sm_ClearAutoDeactivate; sm_CreateServerData = 1.0] (A)
    float       m_Unk_64;           // +0x64 [STRICT sm_CreateServerData = 1.0] (ours)
    WORD        m_ObjectID;         // +0x68 [STRICT sm_MergeClientChangeLists] (A)
    WORD        m_SerializeID;      // +0x6a [STRICT game_serialize.cpp] (A)
    D_WORD      m_WTFrameCode;      // +0x6c [STRICT ShouldSendToClients: != the current PVS visit's code] (A)
    char        m_ObjectType;       // +0x6e [STRICT sm_AddObjectToWorld] OT_ (A); signed char: movsx index loads [STRICT sm_InitExtraData/sm_TermExtraData]
    BYTE        m_BPriority;        // +0x6f [STRICT se_InitWorldModel] (A)
    void        *m_pUserData;       // +0x70 [clientde_impl ci_Get/SetObjectUserData] (A)
    DVector     m_Velocity;         // +0x74 [STRICT GetPhysicsVector] (A)
    DVector     m_Acceleration;     // +0x80 [STRICT GetPhysicsVector, UpdateObject] (A)
    float       m_FrictionCoefficient;  // +0x8c [STRICT game_serialize.cpp] (A name; float: Shogo Linux operator<<<float>)
    float       m_Mass;             // +0x90 [STRICT game_serialize.cpp] (A name)
    float       m_ForceIgnoreLimitSqr;  // +0x94 [STRICT game_serialize.cpp] (A name)
    DObject     *m_pStandingOn;     // +0x98 [STRICT MoveObject.cpp DetachObjectStanding] (A)
    struct Node_t *m_pNodeStandingOn; // +0x9c [STRICT MoveObject.cpp SetObjectStanding] (A)
    DVector     m_MinBox;           // +0xa0 [STRICT MoveObject.cpp SetObjectBoundingBox] (A)
    DVector     m_MaxBox;           // +0xac [STRICT MoveObject.cpp SetObjectBoundingBox] (A)
    DVector     m_Dims;             // +0xb8 [STRICT game_serialize.cpp, MoveObject.cpp SetupWorldModelDims] (A)
    DLink       m_ObjectsStandingOn; // +0xc4 [STRICT MoveObject.cpp DetachObjectsStandingOn] (A)
    DLink       m_StandingOnLink;   // +0xd0 [STRICT MoveObject.cpp SetObjectStanding] (A)
    DDWORD      m_InternalFlags;    // +0xdc [STRICT sm_ClearAutoDeactivate, sm_ActivateObject] IFLAG_ (A)
    BYTE        m_Unk_0E0[0x11c - 0xe0];
    WORD        m_ClientFlags;      // +0x11c [clientde_impl ci_Get/SetObjectClientFlags] (A)
    BYTE        m_Unk_11E[0x124 - 0x11e];
    SObjData    *sd;                // +0x124 [STRICT] (A) (AVP2: +0x124 too)
};

#define IFLAG_OBJECTGOINGAWAY       (1<<0)              // [STRICT sm_RemoveObjectFromWorld] (A) name
#define IFLAG_INWORLD               (1<<2)              // [STRICT sm_AddObjectToWorld: = 0x44] (A) name
#define IFLAG_APPLYPHYSICS          (1<<6)              // [STRICT sm_AddObjectToWorld] (A) name
#define IFLAG_INSKY                 (1<<8)              // [STRICT sm_RemoveObjectFromWorld] (A) name
#define IFLAG_AUTODEACTIVATED       (1<<5)              // [STRICT] (A) name
#define IFLAG_HASCLIENTREF          (1<<7)              // [STRICT sm_DestroyServerData] (A) name
#define IFLAG_INACTIVE_TICK_MASK    0x18                // [STRICT] (A) name


// Model (model.cpp): only what the caching code touches.
typedef struct Model_t
{
    DLink       m_Link;             // +0x00 [shellnet OnPreloadListPacket: CClientMgr::m_Models] (A)
    char        *m_pFilename;       // +0x0c [STRICT sm_EndCachingFiles] (ours; Jupiter GetFilename())
#ifdef __CLIENTSHELL_WORLD__        // OURS: TU-context guard (ClientShell.cpp only)
    BYTE        m_Unk_10[0x34 - 0x10];
    Nexus       m_Nexus;            // +0x34 [ClientShell.cpp clienthack_InheritModel: the leech list] (A m_Nexus)
#else
    BYTE        m_Unk_10[0x40 - 0x10];
#endif
    DDWORD      m_FileID;           // +0x40 [STRICT se_LoadModel] (A)
    DDWORD      m_Flags;            // +0x44 [STRICT sm_StartCachingFiles, sm_EndCachingFiles] MODELFLAG_ (A)
    BYTE        m_Unk_48[0xf4 - 0x48];
    struct ModelAnim_t *m_Anims;    // +0xf4 [STRICT FillPacketFromInfo] (ours; AVP2 m_Anims)
    DDWORD      m_nAnims;           // +0xf8 [shellnet SwitchModelAnim] (ours; AVP2 NumAnims())
} Model;
#define MODELFLAG_CACHED        (1<<0)                  // [STRICT] (A)

// Model animation (model.h): 0x74 bytes (FillPacketFromInfo indexes Model_t::m_Anims by pointer
// difference); only the length is used here. Names ours (AVP2 ModelAnim::GetAnimTime()).
typedef struct ModelAnim_t
{
    DDWORD      m_Unk_00;
    DDWORD      m_AnimLength;       // +0x04 [STRICT FillPacketFromInfo] ms
    BYTE        m_Unk_08[0x74 - 8];
} ModelAnim;

// Animation tracker (LT1 animtracker; name: Shogo Linux AnimTracker / trk_*; one per model instance,
// embedded at ModelInstance+0x12c). Only the fields the server code touches; names ours unless (A).
typedef struct AnimKeyFrame_t
{
    BYTE        m_Unk_00[0x1c];
    char        *m_pString;         // +0x1c [STRICT ServerStringKeyCallback] (A)
} AnimKeyFrame;
typedef void (*StringKeyCallbackFn)(struct AnimTracker_t *pTracker, AnimKeyFrame *pFrame);
typedef struct AnimTracker_t
{
    BYTE        m_Unk_00[0xc];
    StringKeyCallbackFn m_StringKeyCallback;    // +0x0c [STRICT UpdateServerObjectStuff] (A)
    void        *m_pUserData;       // +0x10 [STRICT ServerStringKeyCallback] the instance
    Model       *m_pModel;          // +0x14 [STRICT sm_EndCachingFiles, FillPacketFromInfo] (Linux GetCurAnim)
    BYTE        m_Unk_18[4];
    D_WORD      m_Flags;            // +0x1c [STRICT FillPacketFromInfo, se_InitModel: or byte; game_serialize.cpp: 2 bytes; shellnet SwitchModelAnim: and word] AT_ (A)
    BYTE        m_Unk_1E[2];
    BYTE        m_Unk_20[0x30 - 0x20];
    ModelAnim   *m_pCurAnim;        // +0x30 [STRICT FillPacketFromInfo]
    BYTE        m_Unk_34[4];
    DDWORD      m_CurTime;          // +0x38 [STRICT FillPacketFromInfo] ms into the animation
    BYTE        m_Unk_3C[0x44 - 0x3c];  // sizeof 0x44 [STRICT BackupExtraData: 0x11 dwords]
} AnimTracker;
#define AT_DOCALLBACKS      (1<<2)  // [STRICT se_InitModel] (A)

// ModelInstance_t: (S) name; a DObject of type OT_MODEL. The Mac Shogo ASSERT text
// 'pInstance->m_Object.m_ObjectType == OT_MODEL' shows the DObject is the member m_Object (C-style).
typedef struct ModelInstance_t
{
    DObject     m_Object;           // +0x000 (S) name; sizeof(DObject) = 0x128
    BYTE        m_Unk_128[4];
    AnimTracker m_AnimTracker;      // +0x12c [STRICT UpdateServerObjectStuff: trk_Update(&+0x12c)] (ours: name)
    BYTE        m_Unk_170[0x17c - 0x170];
    DBYTE       *m_HiddenNodes;     // +0x17c [STRICT FillPacketFromInfo] om_GetNumHiddenNodes entries (ours)
} ModelInstance;
#define AT_LOOPING          (1<<1)  // [STRICT FillPacketFromInfo] (A)

// Other object types, C-style like ModelInstance_t (names: Shogo Linux ToWorldModel/ToContainer/
// ToSprite/ToDynamicLight casts and AVP2 members; layouts: Blood II FillPacketFromInfo).
typedef struct WorldBsp_t
{
#ifdef __CLIENTSHELL_WORLD__        // OURS: TU-context guard (ClientShell.cpp only)
    BYTE        m_Unk_00[0x20];
    struct Surface_t *m_Surfaces;   // +0x20 [ClientShell.cpp SetWorldBspTexturePointers] (A)
    DDWORD      m_nSurfaces;        // +0x24 (A)
    BYTE        m_Unk_28[0x40 - 0x28];
#else
    BYTE        m_Unk_00[0x40];
#endif
    DDWORD      m_LeafListDataSize; // +0x40 [STRICT PreUpdateObjects: auto-deactivation needs vis data] (de_mainworld: leaf-list data size; name ours)
    struct Node_t *m_RootNode;      // +0x44 [STRICT sm_UpdateClientInWorld: FindPointInTree] (A)
    BYTE        m_Unk_48[4];
#if defined(__SHELLNET_WORLD__) || defined(__CLIENTSHELL_WORLD__)  // OURS: TU-context guard (shellnet.cpp, ClientShell.cpp): the new tag WorldPoly_t in
                                    //   this header costs Server.dll serverde_impl si_AnyPointsOnFrontside
                                    //   (declaration-count window, recon/engine/LOG.md)
    struct WorldPoly_t **m_Polies;  // +0x4c [shellnet RelightWorldPoints] (A m_Polies)
    DDWORD      m_nPolies;          // +0x50 [shellnet RelightWorldPoints] (A)
#else
    BYTE        m_Unk_4C[8];
#endif
    BYTE        m_Unk_54[0x5c - 0x54];
    struct WorldPortal_t *m_Portals; // +0x5c [STRICT sm_UpdatePuttingInWorld] (A; type in s_client.cpp)
    DDWORD      m_nPortals;         // +0x60 [STRICT sm_UpdatePuttingInWorld] (A)
    DDWORD      m_Unk_64;
    char        **m_TextureNames;   // +0x68 [STRICT CServerMgr::LoadWorld] (name ours)
    DDWORD      m_nTextures;        // +0x6c [STRICT CServerMgr::LoadWorld] (name ours)
#ifdef __CLIENTSHELL_WORLD__
    char        m_WorldName[0x64];  // +0x70 (A WorldBsp::m_WorldName)
    DDWORD      m_Unk_D4;
    DObject     *m_pClientWorldObject;  // +0xd8 [ClientShell.cpp DoLoadWorld: CClientMgr +0xd24; ClientMgr.cpp cm_AddObjectToClientWorld] (ours)
#else
    char        m_WorldName[0xdc - 0x70];   // +0x70 [STRICT FillPacketFromInfo] (A WorldBsp::m_WorldName)
#endif
    DObject     *m_pWorldObject;    // +0xdc [STRICT CreateTheWorldObject, se_InitWorldModel] (ours)
    DVector     m_MinBox;           // +0xe0 [STRICT se_InitWorldModel] (A)
    DVector     m_MaxBox;           // +0xec [STRICT se_InitWorldModel] (A)
    DVector     m_PosMin;           // +0xf8 [STRICT UpdateObject: remove-if-outside extents] (ours)
    DVector     m_PosMax;           // +0x104 [STRICT UpdateObject] (ours)
    BYTE        m_Unk_110[0x11c - 0x110];
    DVector     m_WorldTranslation; // +0x11c [STRICT se_InitWorldModel] (A)
} WorldBsp;
typedef struct WorldData_t          // (A WorldData; LT1 layout ours)
{
    WorldBsp    *m_pOriginalBsp;    // +0x00 [STRICT FillPacketFromInfo] (A; AVP2 +0x04)
#ifdef __CLIENTSHELL_WORLD__        // OURS: TU-context guard (ClientShell.cpp only)
    WorldBsp    *m_pBsp04;          // +0x04 [ClientShell.cpp SetPolyTexturePointers] (de_world_lt1.h: m_pOriginalBsp)
#endif
} WorldData;
typedef struct WorldModelInstance_t
{
    DObject     m_Object;
    WorldData   *m_pWorldData;      // +0x128 [STRICT FillPacketFromInfo] (ours)
    DMatrix     m_Transform;        // +0x12c [STRICT MoveObject.cpp RetransformWorldModel] (A)
} WorldModelInstance;
typedef struct ContainerInstance_t
{
    DObject     m_Object;
    WorldData   *m_pWorldData;      // +0x128 [STRICT FillPacketFromInfo] (ours)
    BYTE        m_Unk_12C[0x1ac - 0x12c];
    D_WORD      m_ContainerCode;    // +0x1ac [STRICT FillPacketFromInfo] (A)
} ContainerInstance;
typedef struct SpriteInstance_t
{
    DObject     m_Object;
    BYTE        m_Unk_128[0x13c - 0x128];
    DDWORD      m_ClipperPoly;      // +0x13c [STRICT FillPacketFromInfo] (A HPOLY)
} SpriteInstance;
typedef struct DynamicLight_t
{
    DObject     m_Object;
    float       m_LightRadius;      // +0x128 [STRICT FillPacketFromInfo] (A)
} DynamicLight;
void        clienthack_TouchClientModels();             // Client.exe 0x117e0 (S) name

// ---------------------------------------------------------------------------------------------
// Client (server side, s_client.h).
// ---------------------------------------------------------------------------------------------
struct ObjInfo                      // [STRICT ResizeUpdateInfos, sm_AllocateID] 4 bytes
{
    WORD    m_ChangeFlags;          // +0 (J)
    BYTE    m_nSoundFlags;          // +2 (J)
};

// A client's naggled packet group. m_pPacket is a CPacketRef: Client_t's implicit constructor clears
// it and its implicit destructor releases it (Server.dll 0x1c02d / 0x1c39d, s_client.cpp COMDATs)
// [STRICT s_client.cpp].
struct ClientPacketBuf              // 0xc bytes [STRICT DoEndWorld]
{
    CPacketRef  m_pPacket;          // +0x00 (A)
    float       m_fNagleTime;       // +0x04 [STRICT sm_OnNewConnection: 5.0 / 15.0] (ours: name; A m_Unknown4)
    DDWORD      m_PacketFlags;      // +0x08 [STRICT sm_AddOrQueueClientMessage] (A m_Unknown8) (engine strand)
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

    Counter     m_Counter;          // +0x00 (A) [STRICT LTTimer::LTTimer calls Counter::Counter(0)]
    float       m_UpdateRate;       // +0x08 (A)
    float       m_Adjust;           // +0x0c (A)
};

// The objects sent to a client in one update (Shogo Linux SentList_t; members (J)).
struct SentList_t
{
    D_WORD      m_nObjectIDs;       // +0x0 [STRICT s_client.cpp]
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
    UsedFile    *m_pUsedFile;       // +0x004 [STRICT FillInPlaysoundMessage] (A)
    PlaySoundInfo m_PlaySoundInfo;  // +0x008 [STRICT FillInPlaysoundMessage] (A; released AppHeaders struct, 0x130)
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

// Server-side client; 0x2d8 bytes [STRICT sm_OnNewConnection: new + memset(0x2d8)]. No user-declared
// constructor or destructor: the compiler-generated ones construct m_Timer and the packet refs.
typedef struct Client_t
{
    DLink       m_Link;             // +0x00 in CServerMgr::m_Clients [STRICT sm_OnNewConnection] (A)
    char        *m_pClientData;     // +0x0c [STRICT OnHelloPacket] (A)
    DDWORD      m_ClientDataLen;    // +0x10 [STRICT OnHelloPacket] (A)
    LTTimer     m_Timer;            // +0x14 [STRICT OnClientUpdatePacket] (A)
    float       m_Unk_24;           // +0x24 [STRICT sm_OnNewConnection = 35.0] (A m_Unknown12C)
    DDWORD      m_Unk_28;           // +0x28 (A m_Unknown130)
    ClientPacketBuf m_PacketBufs[2][2]; // +0x2c [STRICT DoEndWorld] (A) (AVP2 +0x134)
    DLink       m_AttachmentLink;   // +0x5c in the parent's m_Attachments [STRICT sm_AttachClient] (A)
    struct Client_t *m_pAttachmentParent;   // +0x68 [STRICT sm_AttachClient] (A)
    DVector     m_ViewPos;          // +0x6c [STRICT con_SpawnObject] (A)
    DLink       m_Attachments;      // +0x78 [STRICT SendToClient] (A)
    struct FTServ_t *m_hFTServ;     // +0x84 [STRICT sf_AddUsedFile] (A)
    ObjInfo     *m_ObjInfos;        // +0x88 [STRICT ResizeUpdateInfos, sm_AllocateID] (J)
    SentList_t  m_SentLists[2];     // +0x8c [STRICT sm_FreeClient] (J)
    DDWORD      m_iPrevSentList;    // +0x9c [STRICT sm_UpdateClientInWorld] (J)
    BYTE        m_Commands[2][255]; // +0xa0 [STRICT HandleCommandChanges] (A)
    BYTE        m_Unk_29E[2];
    DDWORD      m_iCurCommands;     // +0x2a0 [STRICT HandleCommandChanges] (A)
    DObject    *m_pObject;         // +0x2a4 [STRICT s_DisassociateClientsFromObjects] (J)
    BYTE        m_Unk_2A8[4];
    WORD        m_ClientID;         // +0x2ac [STRICT BootPlayer, GetPlayerInfo] (J)
    WORD        m_VirtualID;        // +0x2ae [STRICT s_record.cpp] demo playback client's recorded ID (ours)
    DDWORD      m_State;            // +0x2b0 [STRICT sm_MergeClientChangeLists] CLIENT_ (A)
    DDWORD      m_PuttingIntoWorldStage;    // +0x2b4 [STRICT OnConnectStagePacket] (A)
    DDWORD      m_ClientFlags;      // +0x2b8 [STRICT sm_AddOrQueueClientMessage] CFLAG_ (A)
    char        *m_Name;            // +0x2bc [STRICT InternalGetPlayerName] (ours; Jupiter m_Name)
    CBaseConn   *m_ConnectionID;    // +0x2c0 [STRICT BootPlayer, GetPlayerInfo] (J)
    DList       m_Events;           // +0x2c4 [STRICT CreateServerEvent] (A)
    HHASHTABLE  m_hFileIDTable;     // +0x2d4 FileIDInfo by file ID [STRICT sm_GetClientFileIDInfo] (A)
} Client;
#define CFLAG_LOCAL         (1<<1)  // [STRICT] (A)
#define CFLAG_GOT_HELLO     (1<<8)  // [STRICT OnHelloPacket] (A)
#define CLIENT_INWORLD      3       // [STRICT SendToClientsInWorld] (A)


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
    BYTE        m_Unk_000[0x44];
    StructBank  m_AttachmentBank;               // +0x44 [shellnet UnpackObjectChange: inline om_RemoveAttachments] (A)
    BYTE        m_Unk_060[0x178 - 0x60];
    DList       m_ObjectLists[NUM_OBJECTTYPES]; // +0x178 [STRICT sm_CacheEasyStuff (OT_MODEL, OT_SPRITE),
                                                //   sm_EndCachingFiles]; ends exactly at CServerMgr+0x760 (A)
} ObjectMgr;
// Server file manager (server_filemgr.cpp; names: Shogo Linux ServerFileMgr_t / ServerFileTree_t /
// UsedFile_t, members (A)); every offset [STRICT server_filemgr.cpp].
typedef struct ServerFileTree_t     // a resource tree (dir or rez file); 0x10 bytes (dalloc(0x10))
{
    DLink       m_Link;             // +0x00 in ServerFileMgr::m_ResTrees, m_pData = this
    void        *m_hFileTree;       // +0x0c df_* tree handle (also dsi _GetOrCopyFile)
} ServerFileTree;

struct ServerFileMgr_t                                      // +0x770 in CServerMgr, 0x38 bytes
{
    DLink       m_ResTrees;         // +0x00 list of ServerFileTree
    DDWORD      m_CurrentFileID;    // +0x0c
    HHASHTABLE  m_hFileTable;       // +0x10 [STRICT con_ShowUsedFiles] filename -> UsedFile
    CServerMgr  *m_pServerMgr;      // +0x14
    ObjectBank<struct UsedFile_t> m_UsedFileBank;   // +0x18 (Init(64, 512), 0x14-byte UsedFiles)
};
#include "concommand.h"         // engine strand: ConsoleState_t (0x4c; sm_InitConsoleCommands memsets 0x4c)

// SkyDef: (R) released AppHeaders (basedefs_de.h), 0x30 bytes.

// UsedFile (server file manager entry).
typedef struct UsedFile_t
{
    // (A) inline: the file name is the hash key (sf_AddUsedFile evaluates it before the other
    // fts_AddFile arguments, as an inline call does) [STRICT].
    char*       GetFilename()   {return (char*)hs_GetElementKey(m_hElement, NULL);}

    HHASHELEMENT m_hElement;        // +0x00 [STRICT sf_AddUsedFile] (A)
    DDWORD      m_FileSize;         // +0x04 [STRICT GetSoundData] (A)
    DDWORD      m_FileID;           // +0x08 [STRICT sf_AddUsedFile] (A)
    short       m_Flags;            // +0x0c [STRICT sf_AddUsedFile] (A)
    ServerFileTree *m_pTree;        // +0x10 [STRICT sf_OpenFile2] (A)
} UsedFile;

#include "de_file.h"            // engine strand: TreeType enum (4 bytes) [STRICT AddResources: 50*4]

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

// SMoveAbstract (SMoveAbstract.cpp, Server.dll 0x28be6..0x28e5e; vtable 0x42bc0, 12 slots named by the
// Shogo Linux symbols, same order as AVP2; no virtual destructor: Term deletes it with a plain operator
// delete). Inline constructor. Return types: BOOL where the image returns a full int (sbb/neg, push 1/pop).
struct MoveState;
class SMoveAbstract
{
public:
                    SMoveAbstract(CServerMgr *pServerMgr)   {m_pServerMgr = pServerMgr;}

    virtual void    SetObjectChangeFlags(DObject *pObj, DDWORD flags);   // void [Client.exe 0x5d490: result dropped]
    virtual CollisionInfo*& GetCollisionInfo();
    virtual void    DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag);
    virtual void    PutObjectInContainer(DObject *pObj, DObject *pContainer);
    virtual void    BreakContainerLinks(DObject *pObj);
	virtual void			MoveAttachments(MoveState *pState);
    virtual BOOL    ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee);
    virtual void    DoCrush(DObject *pObject, DObject *pCrusher);
    virtual void    CheckMaxPos(MoveState *pState, DVector *pPos);
    virtual BOOL    IsServer();
    virtual BOOL    CanOptimizeObject(DObject *pObj);
    virtual char*   GetObjectClassName(DObject *pObj);

    CServerMgr      *m_pServerMgr;  // +0x04
};

// SLMessageHelper (Shogo Linux name): 8 bytes, out-of-line constructor 0x28a96 {vtable 0x42bf0,
// CServerMgr*}; no virtual destructor (Term: plain delete). The full declaration (LMessageHelper base,
// the 4 virtuals) is lmessagehelper.h, included by slmessagehelper.cpp only: this TU-context-neutral
// stand-in keeps the declaration count S_Net.cpp was matched with (recon/engine/LOG.md).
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
    DObject     *m_pObj;            // +0x00 [STRICT GetPhysicsVector] (A)
    float       m_dt;               // +0x04 (A)
    DDWORD      m_Flags;            // +0x08 (A)
    DVector     *m_pVelocity;       // +0x0c (A)
    DVector     *m_pAcceleration;   // +0x10 (A)
    DVector     m_Force;            // +0x14 [STRICT serverde_impl.cpp GetGlobalForce] (ours: names of the force fields)
    DVector     m_ForceDir;         // +0x20 [STRICT SetForce]
    float       m_ForceMag;         // +0x2c [STRICT SetForce]
    float       m_SlideRatio;       // +0x30 [ClientShell.cpp: inline CServerMgr ctor = -0.7071f] (A MotionState m_SlideRatio)
    DVector     m_Offset;           // +0x34 (A)

#if defined(__CLIENTSHELL_METHODS__) || defined(__SERVERMGR_INLINES__)  // OURS: TU-context guard
    // (A) MotionState(): the default gravity; inline (the CServerMgr / CClientMgr constructors call the
    // out-of-line SetForce copy, Client.exe 0xf620).
    MotionInfo_t();
#endif
    // (S) name. Inline: Client.exe expands it into Eng_SPhysicsLT::SetGlobalForce; Server.dll keeps an
    // out-of-line COMDAT (0x20fef, emitted with server_interface.cpp's neighbours) [STRICT both].
    void        SetForce(DVector *pForce)
	{
		m_Force = *pForce;
		m_ForceMag = m_Force.Mag();
		if(m_ForceMag > 0.00001f)
		{
            m_ForceDir = m_Force;
            m_ForceDir /= m_ForceMag;
        }
        else
        {
            VEC_INIT(m_ForceDir);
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
                CServerMgr();       // inline in the original (COMDAT at 0x20f30); not reconstructed (engine strand)
    virtual     ~CServerMgr();      // inline in the original (COMDAT at 0x2106e); not reconstructed

    virtual BOOL    NewConnectionNotify(CBaseConn *id, BOOL bIsLocal);     // 0x1dbd5 (S_Net.cpp)
    virtual void    DisconnectNotify(CBaseConn *id);                       // 0x1dbf5
    virtual void    HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort);  // 0x1dc0d

    BOOL        Init();                                                     // 0x25ee3 (engine strand)
    void        Term();                                                     // 0x2631a
    BOOL        Update(long flags, float curTime);                          // 0x26c3b (engine strand: server_interface) BOOL [STRICT: 32-bit returns]
    BOOL        AddResources(char **pResources, DDWORD nResources);         // 0x2663d [STRICT]
    void        SetGameInfo(void *pData, DDWORD dataLen);                   // 0x266b5 [STRICT]
    int         GetNumClients();                                            // 0x266f7 [STRICT]
    BOOL        GetPlayerName(int index, char *pName, int nMaxLen);         // 0x266fe [STRICT]
    BOOL        GetPlayerInfo(int index, ClientInfo *pCi);                  // 0x26743 [STRICT]
    BOOL        BootPlayer(DDWORD dwClientID);                              // 0x267b0 [STRICT]
    void        UpdateSounds(float fDeltaTime);                             // 0x26b66 [STRICT]
    void        RemoveSounds();                                             // 0x26ba0 [STRICT]
    void        SetupGlobals();                                             // 0x26f9e [STRICT]
    int         GetErrorCode();                                             // 0x26fb1 [STRICT]
    void        GetErrorString(char *pStr, int maxLen);                     // 0x26fb5 [STRICT]
    void        ResizeUpdateInfos(DWORD nAllocatedIDs);                     // 0x270b8 [STRICT]
    DRESULT     DoRunWorld();                                               // 0x27ae7 [STRICT] (R) name
    DRESULT     DoStartWorld(char *pWorldName, DDWORD flags, float curTime);  // 0x27859 (A) (engine strand)
#ifdef __SERVERMGR_IMPL__ // OURS: TU-context guard -- ServerMgr.cpp's own methods; declared here they cost
                          // serverde_impl si_AnyPointsOn* / S_Net / s_client declaration-count windows
    DRESULT     LoadWorld(DStream *pStream, char *pWorldName);              // 0x26fcc (A)
    void        PreUpdateObjects();                                         // 0x26845 (S)
#endif
#if defined(__CLIENTSHELL_METHODS__) || defined(__SERVERMGR_LOCAL_DRIVER_API__) // Genuine local-driver API consumers.
    BOOL        Listen(char *pDriverInfo, char *pListenInfo);               // Client.exe 0x55b50 (A)
    BOOL        TransferNetDriver(CBaseDriver *pDriver);                    // Client.exe 0x55ba0 (A)
    CBaseDriver* GetLocalDriver();                                          // Client.exe 0x57790 (A)
#endif
    void        SetupPacket(CPacket *pPacket);                              // 0x2886c (engine strand: name from the managers note)
    void        DoEndWorld(BOOL bKeepGeometryAround);                       // 0x27b67 [STRICT] (A) name
    void        InternalGetPlayerName(Client *pClient, char *pStr, int nMaxLen);  // 0x27ce2 [STRICT]
    void        UntouchAllSoundData();                                      // 0x2813d [STRICT]
    void        HandleCommandChanges(Client *pClient, BYTE *pCommands, int nCommands);  // 0x27c90 [STRICT]
    CSoundData* FindSoundData(UsedFile *pFile);                             // 0x27eb9 [STRICT]
    CSoundData* GetSoundData(UsedFile *pFile);                              // 0x27edb [STRICT]
    CPacket*    GetPacket();                                                // 0x2881a (S) [STRICT serverde_impl.cpp]
    DBOOL       AddSound(PlaySoundInfo *pPlaySoundInfo);                    // 0x27cff (S) [STRICT si_PlaySound: DBOOL]

public:
    // +0x00 vtable (CNetHandler)
    StructBank  m_SoundDataBank;    // +0x004 [STRICT sm_RemoveAllSounds] (A)
    StructBank  m_SoundTrackBank;   // +0x020 [STRICT RemoveSounds] (A)
    DList       m_SoundDataList;    // +0x03c [STRICT] (A)
    DList       m_SoundTrackList;   // +0x04c [STRICT] (A)
    int         m_LastErrorCode;    // +0x05c [STRICT sm_SetupError, GetErrorCode] (A)
    char        m_ErrorString[MAX_ERRORSTRING_LEN+1];  // +0x060 [STRICT sm_SetupError] (A)
    DDWORD      m_State;            // +0x190 [INIT =1] SERV_ (A)
    DDWORD      m_ServerFlags;      // +0x194 [TRACK] (A)
    DDWORD      m_InternalFlags;    // +0x198 [STRICT sm_RemoveAllObjectsFromWorld] SIFLAG_ (A)
    struct MainWorld_t *m_pWorld; // +0x19c [TRACK 29 fns; Term: if(x) fn_7a5c(x), x=0] (ours; AVP2 MainWorld m_World)
    BOOL        m_bTrackChanges;     // +0x1a0 [STRICT DoEndWorld; LoadWorld sets 1] (A) (AVP2 0x664: "changed objects go on m_pChangeListHead")
    UsedFile    *m_pWorldFile;      // +0x1a4 [STRICT Init; sm_ConnectClientToWorld: m_FileID] (A) (engine strand)
    MotionInfo  m_MotionInfo;       // +0x1a8 [STRICT GetPhysicsVector] (S MotionInfo; AVP2 GetMotionState())
    SMoveAbstract *m_pMoveAbstract; // +0x1e8 [STRICT Init: new(8){vtable 0x42bc0, this}; Term: delete] (A)
    CollisionInfo *m_pCollisionInfo;   // +0x1ec [INIT =0 last; STRICT SMoveAbstract::GetCollisionInfo, DoTouchNotify] (A)
    float       m_FrameTime;        // +0x1f0 [INIT 0.0] (A) (timing block, AVP2 0xabc..0xae4)
    float       m_LastServerFPS;    // +0x1f4 [STRICT DoRunWorld] (A)
    float       m_TimeOffset;       // +0x1f8 [STRICT Init] (A) (engine strand: the timing block in the
    float       m_TargetTimeBase;   // +0x1fc                     Shogo 2.2 debug Init's statement order,
    float       m_TargetTime;       // +0x200                     names in AVP2's order)
    DDWORD      m_nTargetTimeSteps; // +0x204
    float       m_LastTargetTimeBase;   // +0x208
    float       m_GameTime;         // +0x20c
    DDWORD      m_FrameCode;        // +0x210
    float       m_TrueFrameTime;    // +0x214
    float       m_LastTime;         // +0x218
    DDWORD      m_Unk_21C;          // +0x21c [STRICT sm_PlayDemo = 0]
    CNetMgr     m_NetMgr;           // +0x220 [INIT m_NetMgr.Init("SERVER_PLAYER"); STRICT BootPlayer] (A)
    DList       m_Clients;          // +0x2f4 [STRICT] (A)
    CMemoryIO   m_MemoryIO;         // +0x304 [STRICT Init: SetCacheSize(5000) = word +0x31e] (ours: name)
    DDWORD      m_Unk_324;          // +0x324 [STRICT Init = 0]
    DDWORD      m_Unk_328;          // +0x328 [STRICT Init = 0]
    SLMessageHelper *m_pMessageHelper;  // +0x32c [STRICT Init/Term] new(8) + ctor 0x28a96 (ours: name;
                                    //   class name from the Mac order; SetupPacket 0x2886c copies it into CPacket+0xc)
    DStream     *m_pCompressStreams[NUM_COMPRESSION_TABLES];    // +0x330 [STRICT Init/Term] (ours: name)
    Huffman     *m_pCompressors[NUM_COMPRESSION_TABLES];        // +0x338 [STRICT Init/Term] (ours: name)
    DStream     *m_pTracePacketFile;    // +0x340 [STRICT Init/Term] (A)
    CClassMgr   m_ClassMgr;         // +0x344 [STRICT AddResources, SetupGlobals] (A)
    DObject     *m_pWorldObject;    // +0x378 [INIT =0; STRICT CreateTheWorldObject] (ours)
    DLink       m_RemovedObjectHead;// +0x37c [STRICT sm_FinishUpdateFrame] (A)
    StructBank  m_InterLinkBank;    // +0x388 [INIT sb_Init2(.., 0x14, 32, 32)] (A)
    StructBank  m_ClientStructNodeBank; // +0x3a4 [INIT (.., 0x18, 32, 16)] (A)
    StructBank  m_Bank3C0;          // +0x3c0 [INIT (.., 0xc0, 16, 16)] (ours: name; element type unknown)
    StructBank  m_FileIDInfoBank;   // +0x3dc [INIT (.., 0xa, 32, 32); STRICT sm_GetClientFileIDInfo: 0xa-byte FileIDInfo] (A m_BankCAC)
    DWORD       m_nObjInfos;        // +0x3f8 [STRICT ResizeUpdateInfos] (J,A)
    DWORD       m_nAllocatedIDs;    // +0x3fc [STRICT sm_CreateNewID] (J,A)
    HHASHTABLE  m_hNameTable;       // +0x400 [STRICT sm_CreateServerData; INIT hs_CreateHashTable(500, 2)] (J,A)
    DLink       m_FreeIDs;          // +0x404 [STRICT] (J,A)
    DLink       m_IDs;              // +0x410 [STRICT] (J,A)
    DList       m_Objects;          // +0x41c [STRICT sm_RemoveAllObjectsFromWorld] (J,A)
    DList       m_ClientReferences; // +0x42c [TRACK] (A)
    CUnk43C     *m_pUnk43C;         // +0x43c [INIT =0; STRICT sm_Fn1F935] (ours)
    CMoArray<DRecord> m_ObjectMap; // +0x440 [STRICT] (J,A) (cache words +0x448/+0x44a; Init SetCacheSize(100))
    DObject    *m_pChangeListHead; // +0x44c [STRICT sm_ClearChangedObjectList] (A)
    CSoundTrack *m_ChangedSoundTrackHead;   // +0x450 [STRICT] (J,A)
    HHASHTABLE  m_hModelTable;      // +0x454 [INIT hs_CreateHashTable(100, 1)] (A)
    void        *m_CacheList;       // +0x458 [INIT] (A)
    DDWORD      m_CacheListSize;    // +0x45c [INIT] (A)
    DDWORD      m_CacheListAllocedSize; // +0x460 [INIT] (A)
    ServerDE    *m_pServerInterface;// +0x464 [INIT; STRICT con_SpawnObject: ServerDE::GetClass, CreateObjectProps] (A)
    SkyDef      m_SkyDef;           // +0x468 [INIT -10/10/0/0] (A)
    WORD        m_SkyObjects[MAX_SKYOBJECTS];   // +0x498 [INIT memset 0xff] (A)
    StructBank  m_ObjectListBank;   // +0x4d4 [INIT (.., 8, 16, 4)] (A)
    StructBank  m_ObjectLinkBank;   // +0x4f0 [INIT (.., 8, 128, 64)] (A)
    StructBank  m_ServerEventBank;  // +0x50c [INIT (.., 0x158, 48, 32)] (A)
    ObjectBank<SObjData> m_SObjBank;// +0x528 [INIT SetCacheSize(64); Term] (A)
    ObjectMgr   m_ObjectMgr;        // +0x548 [INIT om_Init(&m_ObjectMgr, 0)] (A)
    CStringHolder m_StringHolder;   // +0x760 [INIT SetAllocSize(300)] (A)
    ServerFileMgr m_FileMgr;        // +0x770 [STRICT AddResources] (A)
    void        *m_pCurProps;       // +0x7a8 [INIT =0; STRICT LoadObjects] (A) PropEntry list
    void        *m_pGameInfo;       // +0x7ac [STRICT SetGameInfo] (J,A)
    DDWORD      m_GameInfoLen;      // +0x7b0 [STRICT SetGameInfo] (J,A)
    ConsoleState m_ConsoleState;    // +0x7b4 [INIT sm_InitConsoleCommands(this, &m_ConsoleState)] (A)
                                    //   (engine strand: the real ConsoleState_t, 0x4c bytes)
    BYTE        m_Unk_800[8];
    void        *m_pDemoFile;       // +0x808 [STRICT Init = 0; s_record.cpp] FILE* of the demo recording (ours)
    DBYTE       *m_pDemoBuffer;     // +0x80c [STRICT Init = 0; sm_PlayDemo] the demo file being played (ours)
    DBYTE       *m_pDemoPos;        // +0x810 [STRICT Init = 0; sm_ReadDemoData] (ours)
    DBYTE       *m_pDemoEnd;        // +0x814 [STRICT Init = 0; sm_ReadDemoData] (ours)
    float       m_DemoStartTime;    // +0x818 [STRICT sm_PlayDemo, sm_StopDemoPlayback] (ours)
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
// TU-context note: every typedef here shifts the symbol context of all TUs including this header (one
// check = 3 units); the set is chosen so S_Net.cpp keeps the context its strictly verified functions need
// (Server OnSoundUpdatePacket: a window of 8 mod 16; Client CMoArray<BYTE>::Insert: a ~256-wide window) after
// the s_client.cpp and serverde_impl.cpp additions (recon/engine/LOG.md 2026-10).


// Globals.
extern CServerMgr           *g_pServerMgr;          // Server.dll 0x4f5c0 [STRICT SetupGlobals] (J)
extern CClassMgr            *g_pClassMgr;           // Server.dll 0x4f5c4 [STRICT SetupGlobals] (A)
extern ObjectBank<DLink>    g_DLinkBank;            // Server.dll 0x4f5a0 [STRICT] (J)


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
// The loaded world (opaque here). +4: the main world (BSP/world tree owner).
#if !defined(__NETMGR_DRIVER_CALLS__) && !defined(__S_CLIENT_CPP__)
// OURS: TU-context guard. Two member-function declarations that the earlier draft carried here (as a
// stand-in for the world stream at MainWorld+0x9c); serverde_impl.cpp (si_AnyPointsOn*) and
// game_serialize.cpp (sm_RestoreNextObject) only match with them in the declaration count, NetMgr.cpp
// (CheckUnguaranteedInternal, Server) and s_client.cpp (sm_ProcessNagledPackets, sm_UpdateClientInWorld,
// Client) only without them.
class CTUContextPad
{
public:
    virtual void    Slot0();
    virtual void    Slot1();
};
#endif
#if defined(__SHELLNET_WORLD__) || defined(__CLIENTSHELL_WORLD__)  // OURS: TU-context guard (shellnet.cpp, ClientShell.cpp; see WorldBsp_t)
// The world's fog table (OURS: layout from shellnet OnFogLightPacket / RelightWorldPoints; (S) type name).
typedef struct FogTable_t
{
    DBYTE       *m_pData;           // +0x00
    DDWORD      m_Unk_04;
    DDWORD      m_SizeX;            // +0x08
    DDWORD      m_SizeY;            // +0x0c
    DDWORD      m_SizeZ;            // +0x10
    DDWORD      m_ZStride;          // +0x14 (m_SizeX * m_SizeY)
    DVector     m_Min;              // +0x18
} FogTable;
#endif
typedef struct MainWorld_t
{
#ifdef __CLIENTSHELL_WORLD__
    struct SurfaceEffectInst_t *m_pSurfaceEffects; // +0x00 [ClientShell.cpp cs_UpdateSurfaceEffects] (A)
#else
    DDWORD      m_Unk_00;
#endif
    struct WorldBsp_t *m_pWorldBsp;      // +0x04 [STRICT sm_ClearAutoDeactivate] (ours)
#if defined(__SHELLNET_WORLD__) || defined(__CLIENTSHELL_WORLD__)
    FogTable    m_FogTable;         // +0x08 [shellnet OnFogLightPacket] (ours)
    BYTE        m_Unk_2C[0x98 - 0x2c];
#else
    BYTE        m_Unk_08[0x98 - 8];
#endif
    BOOL        m_bLoaded;          // +0x98 [STRICT DoStartWorld: =TRUE] (ours: name)
    DStream     *m_pWorldStream;    // +0x9c [STRICT DoStartWorld, DoEndWorld: Release] (A m_World.m_pWorldStream)
    BYTE        m_Unk_A0[0xac - 0xa0];
    DLink       m_WorldModels;      // +0xac [STRICT se_InitWorldModel: w_FindWorldModel(&+0xac)] (ours)
#ifdef __CLIENTSHELL_WORLD__
    char        *m_pInfoString;     // +0xb8 (de_mainworld.cpp)
    DLink       m_ShellLink;        // +0xbc [ClientShell.cpp DoLoadWorld: CClientShell::m_Worlds] (ours)
    void        *m_hRenderContext;  // +0xc8 [ClientShell.cpp BindWorlds/UnbindWorlds] (ours; AVP2 m_Unknown1C8)
#endif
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
    DVector     m_OffsetPos;        // +0x00 [STRICT FillPacketFromInfo] (A m_Offset.m_Pos)
    DRotation   m_OffsetRot;        // +0x0c [STRICT FillPacketFromInfo] (A m_Offset.m_Rot)
    WORD        m_nParentID;        // +0x1c (A)
    WORD        m_nChildID;         // +0x1e [STRICT sm_RemoveObjectFromWorld] (A)
    DDWORD      m_iSocket;          // +0x20 [STRICT FillPacketFromInfo] (A)
    struct Attachment_t *m_pNext;   // +0x24 [STRICT sm_RemoveObjectFromWorld] (A)
} Attachment;
// MID_PARENTATTACHMENTREMOVED (10): (R) released AppHeaders serverobj_de.h [STRICT].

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
extern DDWORD g_ObjectMemory;       // Server.dll 0x4f588 [STRICT] (J,A)
DRESULT     sm_CreateServerData(CServerMgr *pServerMgr, ObjectCreateStruct *pStruct, ClassDef *pClass,
                                DObject *pObject, LPBASECLASS pBaseClass, SObjData **ppData);
DRESULT     sm_DestroyServerData(CServerMgr *pServerMgr, DObject *pObject);

// Client references (S_Object.cpp).
struct ClientRef
{
    DLink       m_Link;             // +0x00 [STRICT sm_DestroyServerData] (A)
    DDWORD      m_ClientFlags;      // +0x0c [STRICT sm_CreateNextObject: dword store] (A)
    WORD        m_ObjectID;         // +0x10 [TRACK sm_FindClientRefFromObject 0x1f904] (A)
    char        m_ClientName[1];    // +0x12 [STRICT sm_CreateNextObject: dalloc(0x14 + strlen)] (A)
};
ClientRef*  sm_FindClientRefFromObject(CServerMgr *pServerMgr, DObject *pObject);   // 0x1f904 (A) name
#define LINKTYPE_INTERLINK      0   // [STRICT] (A)
#define LINKTYPE_CONTAINER      1   // [STRICT] (A)
#define LINKTYPE_SOUND          2   // [STRICT] (A)
void        BreakInterLinks(CServerMgr *pServerMgr, DObject *pObject, DDWORD linkType, BOOL bNotify);  // 0x11197 (A)
#define CLIENT_WAITINGTOENTERWORLD  1                   // [STRICT DoEndWorld] (A) name
#define SERV_RUNNINGWORLD           0                   // [STRICT DoRunWorld] (A)
#define SERV_NOSTATE                1                   // [STRICT DoEndWorld] (A)
void       *obj_AddNodeObjToBsp(struct WorldBsp_t *pWorldBsp, DObject *pObj, DVector *pPos, float radius);  // 0x8287 (ours: name; returns the node)
void        sm_UpdateClientState(CServerMgr *pServerMgr, Client *pClient);     // s_client.cpp 0x1c655
void        sm_UpdateClientInWorld(CServerMgr *pServerMgr, Client *pClient);   // s_client.cpp 0x1ccea
void        sm_RemoveObjectsThatNeedToGetRemoved(CServerMgr *pServerMgr);      // S_Object.cpp 0x1f6d4
void        DisconnectLinks(CServerMgr *pServerMgr, DObject *pObj, void *pOther); // interlink 0x110ed (ours: types)

// s_Object.h (the inventory attributes Server.dll 0x1f0ad to C:\proj\DE\MiniServ\s_Object.h): inline,
// out-of-line COMDAT in Server.dll, inlined into Client.exe's sm_AddObjectToWorld [STRICT both].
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

// CSoundTrack::Term (inline, SoundTrack.h): Server.dll 0x26c19 [STRICT], inlined in Client.exe.
inline void CSoundTrack::Term()
{
    if(m_pIDLink)
        sm_FreeID(g_pServerMgr, m_pIDLink);

    m_pSoundData = NULL;
    m_pIDLink = NULL;
}

// SoundTrack.h (Linux: weak SetSoundTrackChangeFlags__FP10CServerMgrP11CSoundTrackUl): inline, out-of-line
// COMDAT with SoundTrack.cpp at Server.dll 0x291b1 [STRICT]. The Linux build splits the change-list add
// into sm_GetNewSoundTrackChangeFlags / AddSoundTrackToChangeList inlines (later form); LT1 adds the
// track when its change flags were 0, like SetObjectChangeFlags.
inline DRESULT SetSoundTrackChangeFlags(CServerMgr *pServerMgr, CSoundTrack *pSoundTrack, DDWORD flags)
{
    if(pServerMgr->m_ObjectMap[GetLinkID(pSoundTrack->m_pIDLink)].m_nRecordType != RECORDTYPE_SOUNDTRACK ||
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
extern char *g_CompressionTableNames[NUM_COMPRESSION_TABLES];          // Server.dll 0x49ef8 (ours: name)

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

#ifdef __SERVERMGR_INLINES__       // OURS: TU-context guard (the TUs that construct a CServerMgr)
// The CServerMgr constructor and destructor are inline in the original ServerMgr.h (COMDATs first emitted by
// server_interface.cpp, Server 0x20f30/0x2106e, and ClientShell.cpp in Client; the Mac build calls them out of
// line). MotionInfo's constructor sets the default gravity.
inline MotionInfo_t::MotionInfo_t()
{
	DVector vGravity;

	VEC_SET(vGravity, 0.0f, -2000.0f, 0.0f);
	SetForce(&vGravity);
	m_SlideRatio = -0.7071f;
}

inline CServerMgr::CServerMgr()
{
}

inline CServerMgr::~CServerMgr()
{
	Term();
}
#endif

#endif  // __SERVERMGR_LT1_H__
