// serverde_impl.cpp -- the server's ServerDE interface: LTServerDE (the ServerDE object handed to the
// game's object.dll), its PhysicsLT / CommonLT helper objects, and the si_* functions that fill the
// ServerDE function pointer table. Blood II 2.1 Server.dll 0x211b4..0x25cda (the whole TU) and its
// Client.exe copy (0x4e3c0..0x55100; the client links the server for local games).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original: C:\proj\DE\MiniServ\serverde_impl.cpp (path in the Shogo 2.2 debug server.dll; the Dreamcast
//   KISS build names LITH\DE\MiniServ\serverde_impl.cpp). Link position: after server_interface.cpp's
//   neighbours, before ServerMgr.cpp.
// Provenance: BINARY_DECOMPILED from Server.dll (statement order cross-checked against the Shogo 2.2
//   debug build where it has the function). No seed text: the later generations (AVP2 CLTServer,
//   Jupiter) restructured this file completely; AVP2-Reconstructed / Jupiter only supplied names
//   (g_CV_DebugMaxDims, g_SphereFindCount, CLTServer method order).
// Names: Shogo Linux server.dll symbols (LTServerDE, Eng_SPhysicsLT, ServerCommonLT, si_* with their
//   parameter types, si_RecurseAndFindObjectsInSphere/Cone, si_AnyPointsOnFrontside/Backside,
//   _FindProp, _SetNumProp, si_SetColorInfoChangeFlag, si_DoObjectRotation, _RecurseAndFindContainers,
//   w_DoLightLookup, LightTable_t, DRGBColor, w_FindPortal, trk_Reset, du_UpperStrcmp); the ServerDE
//   members and their prototypes are the released Blood II AppHeaders (server_de.h, physics_lt.h,
//   common_de.h); RETURN_ERROR function names are the strings in the image. Everything else (struct views,
//   local names, comments) is OURS.
// Layout views: the parts of engine structures this TU reads that servermgr_lt1.h does not spell out are
//   declared here as views (SI* types, OURS) instead of growing the shared header (TU-context: the shared
//   header's declaration count shifts S_Net.cpp's code, recon/engine/LOG.md).
#define __SOUNDTRACK_ISDONE__   // OURS: CSoundTrack::IsDone inline for si_IsSoundDone (servermgr_lt1.h guard)
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
// OURS: include order and GetLMessage call sites inferred. See packet.h for the LT1 accessor.
// The shared slot types now work without the identity casts discussed in impl_common.h.
#define __LT1_PACKET_MEMBERS__   // OURS: full LT1 CPacket interface as in NetMgr.cpp.
#include "bdefs.h"
#include "StdLith.h"
#include "dsys.h"
#include "ServerMgr.h"
#include "physics_lt.h"
#include "common_de.h"
#include "impl_common.h"
#include "stringmgr.h"
#include "counter.h"
#include "s_Object.h"
#include "server_extradata.h"
#include "moveobject.h"
#include "matrix_ops.h"
#include "quat_lt1.h"

// ---------------------------------------------------------------------------------------------
// Views (OURS) of engine structures; offsets [STRICT] from this TU's code.
// ---------------------------------------------------------------------------------------------

// Light table sample: b, g, r (+ pad), 4 bytes (w_DoLightLookup indexes by 4).
struct DRGBColor
{
    DBYTE       b, g, r, a;
};

// The world's light grid (MainWorld_t +0x2c).
typedef struct LightTable_t
{
    DRGBColor   *m_pData;           // +0x00
    DDWORD      m_Unk_04;
    DDWORD      m_Dims[3];          // +0x08
    int         m_DimsMinus1[3];    // +0x14 (signed compares)
    DDWORD      m_XSizeTimesYSize;  // +0x20
    DVector     m_BlockSize;        // +0x24
    DVector     m_InvBlockSize;     // +0x30
    DVector     m_LookupStart;      // +0x3c
} LightTable;

// OURS: same staged sampling and inferred locals as clientde_impl.cpp.
inline void w_DoLightLookup(LightTable *pTable, DVector *pPos, DRGBColor *pRGB)
{
    DRGBColor *pBase;
    DVector fSamplePt, inv, result;
    int grid[3];
    DVector samples[8], ySamples[2], xySamples[2];

    VEC_SUB(fSamplePt, *pPos, pTable->m_LookupStart);
    VEC_MUL(fSamplePt, fSamplePt, pTable->m_InvBlockSize);

    grid[0] = (int)fSamplePt.x;
    grid[1] = (int)fSamplePt.y;
    grid[2] = (int)fSamplePt.z;

    if(grid[0] < 0)
        grid[0] = 0;
    else if(grid[0] > pTable->m_DimsMinus1[0])
        grid[0] = pTable->m_DimsMinus1[0];

    if(grid[1] < 0)
        grid[1] = 0;
    else if(grid[1] > pTable->m_DimsMinus1[1])
        grid[1] = pTable->m_DimsMinus1[1];

    if(grid[2] < 0)
        grid[2] = 0;
    else if(grid[2] > pTable->m_DimsMinus1[2])
        grid[2] = pTable->m_DimsMinus1[2];

    fSamplePt.x -= (float)floor(fSamplePt.x);
    fSamplePt.y -= (float)floor(fSamplePt.y);
    fSamplePt.z -= (float)floor(fSamplePt.z);

    inv.x = 1.0f - fSamplePt.x;
    inv.y = 1.0f - fSamplePt.y;
    inv.z = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[grid[0] + grid[1]*pTable->m_Dims[0] + grid[2]*pTable->m_XSizeTimesYSize];
    samples[0].x = pBase[pTable->m_Dims[0]].r;
    samples[0].y = pBase[pTable->m_Dims[0]].g;
    samples[0].z = pBase[pTable->m_Dims[0]].b;
    samples[1].x = pBase[pTable->m_Dims[0] + 1].r;
    samples[1].y = pBase[pTable->m_Dims[0] + 1].g;
    samples[1].z = pBase[pTable->m_Dims[0] + 1].b;
    samples[2].x = pBase[0].r;
    samples[2].y = pBase[0].g;
    samples[2].z = pBase[0].b;
    samples[3].x = pBase[1].r;
    samples[3].y = pBase[1].g;
    samples[3].z = pBase[1].b;

    pBase += pTable->m_XSizeTimesYSize;
    samples[4].x = pBase[pTable->m_Dims[0]].r;
    samples[4].y = pBase[pTable->m_Dims[0]].g;
    samples[4].z = pBase[pTable->m_Dims[0]].b;
    samples[5].x = pBase[pTable->m_Dims[0] + 1].r;
    samples[5].y = pBase[pTable->m_Dims[0] + 1].g;
    samples[5].z = pBase[pTable->m_Dims[0] + 1].b;
    samples[6].x = pBase[0].r;
    samples[6].y = pBase[0].g;
    samples[6].z = pBase[0].b;
    samples[7].x = pBase[1].r;
    samples[7].y = pBase[1].g;
    samples[7].z = pBase[1].b;

    VEC_MULSCALAR(ySamples[0], samples[2], inv.y);
    VEC_ADDSCALED(ySamples[0], ySamples[0], samples[0], fSamplePt.y);
    VEC_MULSCALAR(ySamples[1], samples[3], inv.y);
    VEC_ADDSCALED(ySamples[1], ySamples[1], samples[1], fSamplePt.y);
    VEC_MULSCALAR(xySamples[0], ySamples[0], inv.x);
    VEC_ADDSCALED(xySamples[0], xySamples[0], ySamples[1], fSamplePt.x);

    VEC_MULSCALAR(ySamples[0], samples[6], inv.y);
    VEC_ADDSCALED(ySamples[0], ySamples[0], samples[4], fSamplePt.y);
    VEC_MULSCALAR(ySamples[1], samples[7], inv.y);
    VEC_ADDSCALED(ySamples[1], ySamples[1], samples[5], fSamplePt.y);
    VEC_MULSCALAR(xySamples[1], ySamples[0], inv.x);
    VEC_ADDSCALED(xySamples[1], xySamples[1], ySamples[1], fSamplePt.x);

    VEC_MULSCALAR(result, xySamples[0], inv.z);
    VEC_ADDSCALED(result, result, xySamples[1], fSamplePt.z);

    pRGB->r = (DBYTE)result.x;
    pRGB->g = (DBYTE)result.y;
    pRGB->b = (DBYTE)result.z;
}

// A world poly (0x34 bytes) and its surface / texture, as GetPolyTextureFlags reads them.
struct SITexture
{
    BYTE        m_Unk_00[0x54];
    D_WORD      m_Flags;            // +0x54
};
struct SISurface
{
    BYTE        m_Unk_00[0x10];
    SITexture   *m_pTexture;        // +0x10
};
struct SIWorldPoly
{
    DDWORD      m_Unk_00;
    SISurface   *m_pSurface;        // +0x04
    BYTE        m_Unk_08[0x34 - 8];
};

// The BSP nodes (s_client.cpp has the same views).
struct Node_t
{
    DDWORD      m_Flags;            // +0x00 (bit 0/1: in/out leaf)
    DDWORD      m_Unk_04;
    DPlane      *m_pPlane;          // +0x08
    BYTE        m_Unk_0C[0x24 - 0xc];
    float       m_Radius;           // +0x24 (the root node's bounding radius)
};
// OURS: layout of the plane referenced by Node_t and the point tests.
LT1_CHECKOFFSET(DPlane, m_Dist, 0xc)
LT1_CHECKSIZE(DPlane, 0x10)

struct FastNode_t
{
    DLink       m_Objects;          // +0x00 objects in this node (m_pData = DObject)
    Node_t      *m_pNode;           // +0x0c
    FastNode_t  *m_Sides[2];        // +0x10 back, front
};

struct WorldPortal_t
{
    DDWORD      m_Unk_00;
    D_WORD      m_Unk_04;
    D_WORD      m_Flags;            // +0x06
    BYTE        m_Unk_08[0x24 - 8];
};

struct SIWorldBsp
{
    BYTE        m_Unk_00[0x10];
    SIWorldPoly *m_Polies;          // +0x10
    DDWORD      m_nPolies;          // +0x14
    BYTE        m_Unk_18[0x44 - 0x18];
    Node_t      *m_RootNode;        // +0x44
    FastNode_t  *m_FastRoot;        // +0x48
};

struct SIMainWorld
{
    DDWORD      m_Unk_00;
    SIWorldBsp  *m_pWorldBsp;       // +0x04
    BYTE        m_Unk_08[0x2c - 8];
    LightTable  m_LightTable;       // +0x2c
    BYTE        m_Unk_74[0xa0 - 0x74];
    WorldData   **m_WorldModels;    // +0xa0
    DDWORD      m_nWorldModels;     // +0xa4
};
#define SIWORLD(pWorld) ((SIMainWorld*)(pWorld))
#define SIBSP(pBsp)     ((SIWorldBsp*)(pBsp))

// WorldData (WorldModel data): the original and the transformed BSP.
struct SIWorldData
{
    SIWorldBsp  *m_pOriginalBsp;    // +0x00
    SIWorldBsp  *m_pWorldBsp;       // +0x04
};

// Model animation key frame (ModelAnim +0x34 points at the current one).
struct SIKeyFrame
{
    DDWORD      m_Time;
    DVector     m_BoxMin;           // +0x04
    DVector     m_BoxMax;           // +0x10
};

// A model instance as this TU reads it (ModelInstance_t, with the tracker's word flags and key frame).
struct SIModelInstance
{
    DObject     m_Object;
    BYTE        m_Unk_128[4];
    BYTE        m_TrkUnk_00[0x14];  // +0x12c AnimTracker
    Model       *m_pModel;          // +0x140
    BYTE        m_TrkUnk_18[4];
    D_WORD      m_TrkFlags;         // +0x148 AT_
    BYTE        m_TrkUnk_1E[6];
    SIKeyFrame  *m_pCurKeyFrame;    // +0x150
    BYTE        m_TrkUnk_28[8];
    ModelAnim   *m_pCurAnim;        // +0x15c
};
#define SIMODEL(hObj) ((SIModelInstance*)(hObj))

struct SIModel                      // Model_t
{
    BYTE        m_Unk_00[0x80];
    char        ***m_Nodes;         // +0x80 node pointers (the first field of a node is its name)
    DDWORD      m_nNodes;           // +0x84
    BYTE        m_Unk_88[0xd0 - 0x88];
    char        *m_CommandString;   // +0xd0
};

struct SIContainer                  // ContainerInstance_t
{
    DObject     m_Object;
    SIWorldData *m_pWorldData;      // +0x128
    BYTE        m_Unk_12C[0x16c - 0x12c];
    DMatrix     m_BackTransform;    // +0x16c world -> container space
    D_WORD      m_ContainerCode;    // +0x1ac
};

struct SIClientRef                  // ClientRef
{
    DLink       m_Link;
    DDWORD      m_ClientFlags;      // +0x0c CFLAG_; DDWORD as ClientRef in servermgr_lt1.h (A); the native byte-load forms (Server movzx, Client dword+0xff) need the dword field
    D_WORD      m_ObjectID;         // +0x10
    char        m_ClientName[1];    // +0x12
};

struct SIClient                     // Client_t: the user data the game stores
{
    BYTE        m_Unk_00[0x2a8];
    void        *m_pUserData;       // +0x2a8
};

// What the server keeps for an LMessage (LMessageImpl::m_Unknown0C, packet.h).
struct LMessageInfo
{
    DDWORD      m_MsgType;          // +0x0c MSGTYPE_
    HCLIENT     m_hClient;          // +0x10
    HOBJECT     m_hSender;          // +0x14
    HOBJECT     m_hObject;          // +0x18
    DDWORD      m_MsgID;            // +0x1c
    DVector     m_Pos;              // +0x20
};
#define MSGINFO(pMsg)   ((LMessageInfo*)((LMessageImpl*)(pMsg))->m_Unknown0C)
#define MSGPACKET(pMsg) (((LMessageImpl*)(pMsg))->m_pPacket)

#define MSGTYPE_TOOBJECT        0
#define MSGTYPE_TOCLIENT        1
#define MSGTYPE_OBJECTSFX       2
#define MSGTYPE_INSTANTSFX	3
#define MSGTYPE_TOSERVER        4

// A world object property (the string props given to CreateObjectProps; 0xc0 bytes).
typedef struct PropEntry_t
{
    int         m_Type;             // +0x00 PT_
    char        m_Name[0x50];       // +0x04
    struct PropEntry_t *m_pNext;    // +0x54
    char        m_String[0x68];     // +0x58 the value: the string, or a vector / float / bool (below)
} PropEntry;
#define PROP_VEC(pEntry)    (*(DVector*)(pEntry)->m_String)
#define PROP_FLOAT(pEntry)  (*(float*)(pEntry)->m_String)
#define PROP_BOOL(pEntry)   (*(DBOOL*)(pEntry)->m_String)

#define SMSG_MESSAGE            13
#define SMSG_CHANGEOBJECTFILENAMES	15
#define SMSG_SFXMESSAGE		18

#define CF_ROTATION		(1<<2)
#define CF_FLAGS		(1<<3)
#define CF_SCALE		(1<<4)
#define CF_MODELINFO	(1<<5)
#define CF_RENDERINFO	(1<<6)
#define CF_ATTACHMENTS	(1<<8)
#define CF_SNAPROTATION	(1<<10)
#define CF_SENTINFO             (1<<12)

#define IFLAG_INACTIVE			(1<<3)
#define IFLAG_INACTIVE_TOUCH	(1<<4)
#define IFLAG_INACTIVE_MASK     (IFLAG_INACTIVE|IFLAG_INACTIVE_TOUCH|IFLAG_AUTODEACTIVATED)

#define CFLAG_CLIENTINFOMASK    (CIF_FULLRES|CIF_SENDCOBJROTATION|CIF_FORCENEXTUPDATE)
#define CFLAG_VIRTUAL				(1<<6)

#define MO_SETCHANGEFLAG	(1<<1)

#define SIFLAG_PLAYINGDEMO      (1<<2)  // CServerMgr::m_InternalFlags (as s_record.cpp)
#define SIFLAG_CACHING          (1<<4)

// Inline helpers (Shogo Linux ToModel cast; the tracker's current animation index and looping flag;
// OURS: IsObjectInBsp, trk_SetLooping's name).
inline void trk_SetLooping(AnimTracker *pTracker, DBOOL bLooping)
{
    if(bLooping)
				pTracker->m_Flags |= AT_LOOPING;
			else
				pTracker->m_Flags &= ~AT_LOOPING;
}

inline ModelInstance* ToModel(DObject *pObj)    {return (ModelInstance*)pObj;}
inline DDWORD trk_GetCurAnim(AnimTracker *pTracker) {return pTracker->m_pCurAnim - pTracker->m_pModel->m_Anims;}
inline DBOOL IsObjectInBsp(DObject *pObj)       {return pObj->m_pBspLinks != NULL;}

// ---------------------------------------------------------------------------------------------
// Externals.
// ---------------------------------------------------------------------------------------------
extern float    g_CV_DebugMaxDims;          // Server.dll 0x47ce8 "DebugMaxDims" (A name)

int         ci_IsPointInsideBSP(Node_t *pRoot, DVector *pPoint);         // impl_common.cpp 0xf351 (S)
DDWORD      ic_EndCounter(DCounter *pCounter);                           // 0xf90f (S)
float       ic_Random(float min, float max);                             // 0x10a55 (S)
void        ic_FreeString(HSTRING hString);                              // 0x108c7 (S)
void        ic_BuildFrameOfReference(DVector *pVec, DVector *pUp, DVector *pRight, DVector *pNewUp,
                                     DVector *pForward);                 // 0xf1c7 (S)
void        DebugOut(char *pMsg, ...);                                   // 0x890b (S)
int         du_UpperStrcmp(const char *pStr1, const char *pStr2);       // 0xae5d (S name; TRUE when equal)
WorldPortal_t*  w_FindPortal(WorldBsp *pBsp, char *pName);               // 0x7dcd (S)
void        trk_Reset(AnimTracker *pTracker);                            // 0x115d (S)
DBOOL       trk_IsStopped(AnimTracker *pTracker);                        // 0x106f (S)
DBOOL       trk_SetCurAnim(AnimTracker *pTracker, DDWORD iAnim, DBOOL bAllowTransition);  // 0x10e1 (S)
DRESULT     om_CreateAttachment(ObjectMgr *pMgr, DObject *pParent, D_WORD childID, int iSocket,
                                DVector *pOffset, DRotation *pRotOffset, Attachment **ppAttachment);  // 0x1addb (S)
DRESULT     om_RemoveAttachment(ObjectMgr *pMgr, DObject *pParent, Attachment *pAttachment);  // 0x1ae6e (S)
void        RotateWorldModel(MoveState *pState, DRotation *pRot);       // 0x17dfd (S)
void        RetransformWorldModel(WorldModelInstance *pInstance);       // 0x15c43 (S)
DBOOL       ServerIntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo);   // 0x1dba9
void        FullMoveObject(CServerMgr *pServerMgr, DObject *pObj, DVector *pNewPos, DDWORD flags);  // SMoveAbstract.cpp
void        SendToClient(CServerMgr *pServerMgr, Client *pClient, DBYTE packetID, CPacket *pPacket,
                         BOOL bOnlyIfVisible, DDWORD flags);             // S_Net.cpp 0x1e0f2
DDWORD      sm_AddOrQueueClientMessage(CServerMgr *pServerMgr, Client *pClient, DBYTE packetID,
                                       CPacket *pPacket, DDWORD flags);  // S_Net.cpp 0x1e15d
DRESULT     sm_SendToVisibleClients(CServerMgr *pServerMgr, DBYTE packetID, CPacket *pPacket,
                                    BOOL bOnlyIfVisible, DVector *pPos, DDWORD flags);  // 0x28536 (S)
void        sm_SetObjectSpecialEffectMessage(CServerMgr *pServerMgr, DObject *pObj, CPacket *pPacket);  // 0x1f79d
void        AddObjectToRemoveList(CServerMgr *pServerMgr, DObject *pObj);   // 0x1f677
DRESULT     sm_SetPortalFlags(CServerMgr *pServerMgr, char *pPortalName, DDWORD flags);   // 0x283b6
void        sm_PingObjectsFromObject(CServerMgr *pServerMgr, DObject *pObj);   // 0x2830a (S)
DRESULT     sm_AttachClient(CServerMgr *pServerMgr, Client *pParent, Client *pChild);   // s_client.cpp
DRESULT     sm_DetachClient(CServerMgr *pServerMgr, Client *pClient);   // s_client.cpp
void        sm_SaveObjects(CServerMgr *pServerMgr, DStream *pStream, ObjectList *pList, DDWORD dwParam,
                           DDWORD flags);                                // 0xcc07 (S)
DRESULT     sm_RestoreObjects(CServerMgr *pServerMgr, DStream *pStream, DDWORD dwParam, DDWORD flags);  // 0xd4b2 (S)
FileEntry*  sf_GetFileList(ServerFileMgr *pMgr, char *pDirName);        // 0x206ed (S)
void        BPrint(char *pMsg, ...);                                     // 0x27f6e (S)
int         cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);

// Sphere search counters reported by ServerMgr.cpp.
DDWORD      g_SphereFindTicks;              // Server.dll 0x4f58c (ours: name)
DDWORD      g_SphereFindCount;              // 0x4f590 (A name)

void si_SetupServerDE(ServerDE *pServerDE);


// ---------------------------------------------------------------------------------------------
// The interface classes.
// ---------------------------------------------------------------------------------------------

class Eng_SPhysicsLT : public PhysicsLT
{
public:
                    Eng_SPhysicsLT(CServerMgr *pServerMgr)
	{
		m_pServerMgr = pServerMgr;
		m_ClientServerType = ServerType;
	}

    virtual DRESULT SetVelocity(HOBJECT hObj, DVector *pVel);
    virtual DRESULT SetAcceleration(HOBJECT hObj, DVector *pAccel);
    virtual DRESULT MoveObject(HOBJECT hObj, DVector *pPos, DDWORD flags);
    virtual DRESULT SetObjectDims(HOBJECT hObj, DVector *pNewDims, DDWORD flags);
    virtual DRESULT GetWorldObject(HOBJECT *hObj);
    virtual DRESULT GetGlobalForce(DVector &vec);
    virtual DRESULT SetGlobalForce(DVector &vec);

    CServerMgr      *m_pServerMgr;      // +0x08
};

// The shared CommonLT implementation (impl_common.cpp: Parse, GetObjectType, GetModelAnimUserDims,
// GetRotationVectors, SetupEuler).
class SharedCommonLT : public CommonLT
{
public:
    virtual DRESULT Parse(ConParse *pParse);
    virtual DRESULT GetObjectType(HOBJECT hObj, DDWORD *type);
    virtual DRESULT GetModelAnimUserDims(HOBJECT hObject, DVector *pDims, HMODELANIM hAnim);
    virtual DRESULT GetRotationVectors(DRotation &rot, DVector &up, DVector &right, DVector &forward);
    virtual DRESULT SetupEuler(DRotation &rot, float pitch, float yaw, float roll);
};

class ServerCommonLT : public SharedCommonLT
{
public:
                    ServerCommonLT(CServerMgr *pServerMgr)  {m_pServerMgr = pServerMgr;}

    virtual DRESULT CreateMessage(LMessage* &pMsg);
    virtual DRESULT GetPointStatus(DVector *pPoint);
    virtual DRESULT GetPointShade(DVector *pPoint, DVector *pColor);
    virtual DRESULT GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags);

    CServerMgr      *m_pServerMgr;      // +0x04
};

class LTServerDE : public ServerDE
{
public:
    // Inline (Client.exe expands both; Server.dll /O1 keeps them out of line after their first user).
    static ServerDE*        CreateLTServerDE(CServerMgr *pServerMgr)
    {
        LTServerDE *pRet;

        pRet = new LTServerDE;
        if(pRet)
        {
            pRet->m_pServerMgr = pServerMgr;
            si_SetupServerDE(pRet);
            pRet->m_pCommonLT = new ServerCommonLT(pServerMgr);
            pRet->m_pPhysicsLT = new Eng_SPhysicsLT(pServerMgr);
        }

        return pRet;
    }

    virtual                 ~LTServerDE()
    {
        delete m_pPhysicsLT;
        delete m_pCommonLT;
    }

	virtual HMESSAGEWRITE	StartHMessageWrite();

    virtual DRESULT         GetClientPing(HCLIENT hClient, float &ping);
    virtual DRESULT         GetNetFlags(HOBJECT hObj, DDWORD &flags);
    virtual DRESULT         SetNetFlags(HOBJECT hObj, DDWORD flags);
    virtual DRESULT         GetWorldBox(DVector &min, DVector &max);
	virtual float		GetForceIgnoreLimit(HOBJECT hObj, float &limit);
	virtual void		SetForceIgnoreLimit(HOBJECT hObj, float limit);
    virtual DRESULT         GetVelocity(HOBJECT hObj, DVector *pVel);
    virtual DRESULT         SetVelocity(HOBJECT hObj, DVector *pVel);
    virtual DRESULT         GetAcceleration(HOBJECT hObj, DVector *pAccel);
    virtual DRESULT         SetAcceleration(HOBJECT hObj, DVector *pAccel);
	virtual float		GetObjectMass(HOBJECT hObj);
	virtual void		SetObjectMass(HOBJECT hObj, float mass);
    virtual DRESULT         MoveObject(HOBJECT hObj, DVector *pNewPos);
    virtual DRESULT         GetStandingOn(HOBJECT hObj, CollisionInfo *pInfo);
    virtual void            GetObjectDims(HOBJECT hObj, DVector *pNewDims);
    virtual DRESULT         SetObjectDims(HOBJECT hObj, DVector *pNewDims);
    virtual DRESULT         SetObjectDims2(HOBJECT hObj, DVector *pNewDims);
    virtual HOBJECT         GetWorldObject();
    virtual DRESULT         GetGlobalForce(DVector *pVec);
    virtual DRESULT         SetGlobalForce(DVector *pVec);
    virtual DRESULT         SetFrictionCoefficient(HOBJECT hObj, float coeff);
    virtual DRESULT         GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags);
    virtual DRESULT         GetModelAnimUserDims(HOBJECT hObj, DVector *pDims, HMODELANIM hAnim);
    virtual DRESULT         GetRotationVectors(DRotation *pRotation, DVector *pUp, DVector *pRight,
                                DVector *pForward);
    virtual DRESULT         SetupEuler(DRotation *pRotation, float pitch, float yaw, float roll);
    virtual HMESSAGEWRITE   StartMessageToObject(LPBASECLASS pSender, HOBJECT hSendTo, DDWORD messageID);
    virtual HMESSAGEWRITE   StartMessage(HCLIENT hSendTo, DBYTE messageID);
    virtual DRESULT         StartMessageToServer(LPBASECLASS pSender, DDWORD messageID, HMESSAGEWRITE *hWrite);
    virtual HMESSAGEWRITE   StartInstantSpecialEffectMessage(DVector *pPos);
	virtual HMESSAGEWRITE	StartSpecialEffectMessage(LPBASECLASS pObject);
    virtual DRESULT         EndMessage2(HMESSAGEWRITE hMessage, DDWORD flags);
    virtual DRESULT         EndMessage(HMESSAGEWRITE hMessage);
    virtual DRESULT         SendToClient(LMessage &msg, DBYTE msgID, HCLIENT hSendTo, DDWORD flags);
    virtual DRESULT         SendToObject(LMessage &msg, DDWORD msgID, HOBJECT hSender, HOBJECT hSendTo,
                                DDWORD flags);
    virtual DRESULT         SetObjectSFXMessage(HOBJECT hObject, LMessage &msg);
    virtual DRESULT         SendSFXMessage(LMessage &msg, DVector &pos, DDWORD flags);
    virtual DRESULT         SendToServer(LMessage &msg, DDWORD msgID, HOBJECT hSender, DDWORD flags);

    CServerMgr              *m_pServerMgr;      // +0x2ac
};


// ---------------------------------------------------------------------------------------------
// Point shading.
// ---------------------------------------------------------------------------------------------

DBOOL si_GetPointShade(DVector *pPoint, DVector *pColor)
{
    DRGBColor color;

    if(g_pServerMgr->m_pWorld)
    {
        w_DoLightLookup(&SIWORLD(g_pServerMgr->m_pWorld)->m_LightTable, pPoint, &color);
        pColor->x = (float)color.r;
        pColor->y = (float)color.g;
        pColor->z = (float)color.b;
        return TRUE;
    }

    return FALSE;
}


// ---------------------------------------------------------------------------------------------
// Creation.
// ---------------------------------------------------------------------------------------------

ServerDE* CreateLTServerDE(CServerMgr *pServerMgr)
{
    return LTServerDE::CreateLTServerDE(pServerMgr);
}



// ---------------------------------------------------------------------------------------------
// Eng_SPhysicsLT.
// ---------------------------------------------------------------------------------------------

DRESULT Eng_SPhysicsLT::SetVelocity(HOBJECT hObj, DVector *pVel)
{
    if(hObj && pVel)
{
        if(VEC_DISTSQR(hObj->m_Velocity, *pVel) < 0.001f)
		return LT_OK;

	hObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;
        VEC_COPY(hObj->m_Velocity, *pVel);
        return LT_OK;
    }

    RETURN_ERROR(1, ServerDE::SetVelocity, DE_INVALIDPARAMS);
}

DRESULT Eng_SPhysicsLT::SetAcceleration(HOBJECT hObj, DVector *pAccel)
{
    if(!hObj)
        RETURN_ERROR(1, ServerDE::SetAcceleration, DE_INVALIDPARAMS);

    if(VEC_DISTSQR(hObj->m_Acceleration, *pAccel) < 0.001f)
		return LT_OK;

	hObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;
    VEC_COPY(hObj->m_Acceleration, *pAccel);
    return LT_OK;
}

DRESULT Eng_SPhysicsLT::MoveObject(HOBJECT hObj, DVector *pPos, DDWORD flags)
{
    if(!hObj)
        RETURN_ERROR(1, ServerDE::MoveObject, DE_INVALIDPARAMS);

    FullMoveObject(m_pServerMgr, hObj, pPos, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);
    return LT_OK;
}

DRESULT Eng_SPhysicsLT::SetObjectDims(HOBJECT hObj, DVector *pNewDims, DDWORD flags)
{
    MoveState moveState;
    DVector newDims;

    newDims = *pNewDims;
    if(!hObj || !pNewDims)
        RETURN_ERROR(2, SPhysicsLT::SetObjectDims, DE_INVALIDPARAMS);

    if(pNewDims->x > g_CV_DebugMaxDims || pNewDims->y > g_CV_DebugMaxDims || pNewDims->z > g_CV_DebugMaxDims)
    {
        dsi_PrintToConsole("ServerDE::SetObjectDims: dims larger than 'DebugMaxDims'");
        dsi_PrintToConsole("Object class: %s, dims (%.2f, %.2f, %.2f)",
            hObj->sd->m_pClass->m_ClassName, pNewDims->x, pNewDims->y, pNewDims->z);
    }

    if(hObj->m_ObjectType == OT_CONTAINER || hObj->m_ObjectType == OT_WORLDMODEL)
        return DE_INVALIDPARAMS;

    moveState.SetupBP((WorldBsp*)g_pServerMgr->m_pWorld->m_pWorldBsp, g_pServerMgr->m_pMoveAbstract, hObj);
    if(ChangeObjectDimensions(&moveState, newDims, flags & SETDIMS_PUSHOBJECTS, TRUE))
        return LT_OK;

    *pNewDims = newDims;
    return LT_ERROR;
}

DRESULT Eng_SPhysicsLT::GetWorldObject(HOBJECT *hObj)
{
    *hObj = m_pServerMgr->m_pWorldObject;
    return LT_OK;
}

DRESULT Eng_SPhysicsLT::GetGlobalForce(DVector &vec)
{
    vec = m_pServerMgr->m_MotionInfo.m_Force;
    return LT_OK;
}

DRESULT Eng_SPhysicsLT::SetGlobalForce(DVector &vec)
{
    m_pServerMgr->m_MotionInfo.SetForce(&vec);
	return LT_OK;
}


// ---------------------------------------------------------------------------------------------
// ServerCommonLT.
// ---------------------------------------------------------------------------------------------

DRESULT ServerCommonLT::GetPointStatus(DVector *pPoint)
{
    if(!m_pServerMgr->m_pWorld)
        return DE_NOTINWORLD;

    return ci_IsPointInsideBSP(SIWORLD(m_pServerMgr->m_pWorld)->m_pWorldBsp->m_RootNode, pPoint) ?
        DE_INSIDE : DE_OUTSIDE;
	}

DRESULT ServerCommonLT::GetPointShade(DVector *pPoint, DVector *pColor)
{
	return si_GetPointShade(pPoint, pColor);
}

inline SISurface* w_GetSurfaceFromHPoly(SIMainWorld *pWorld, HPOLY hPoly)
{
    DDWORD iWorld, iPoly;
    SIWorldBsp *pBsp;

    iWorld = hPoly >> 16;
    iPoly = hPoly & 0xFFFF;
    if(iWorld == 0xFFFF)
    {
        pBsp = pWorld->m_pWorldBsp;
    }
    else
    {
        if(iWorld >= pWorld->m_nWorldModels)
            return NULL;

        pBsp = SIBSP(pWorld->m_WorldModels[iWorld]->m_pOriginalBsp);
    }

    if(iPoly >= pBsp->m_nPolies)
        return NULL;

    return pBsp->m_Polies[iPoly].m_pSurface;
}

DRESULT ServerCommonLT::GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags)
{
    SISurface *pSurface;

    if(!m_pServerMgr->m_pWorld)
		RETURN_ERROR(2, CommonLT::GetPolyTextureFlags, LT_NOTINITIALIZED);

    *pFlags = 0;
    pSurface = w_GetSurfaceFromHPoly(SIWORLD(m_pServerMgr->m_pWorld), hPoly);
    if(pSurface)
    {
        *pFlags = pSurface->m_pTexture->m_Flags;
		return LT_OK;
    }

    RETURN_ERROR(2, CommonLT::GetPolyTextureFlags, DE_ERROR);
}

DRESULT ServerCommonLT::CreateMessage(LMessage* &pMsg)
{
    pMsg = m_pServerMgr->GetPacket()->GetLMessage();
	return LT_OK;
}


// ---------------------------------------------------------------------------------------------
// LTServerDE virtuals.
// ---------------------------------------------------------------------------------------------

DRESULT LTServerDE::GetClientPing(HCLIENT hClient, float &ping)
{
    CBaseConn *pConn;

    if(!hClient)
        RETURN_ERROR(2, ServerDE::GetClientPing, DE_INVALIDPARAMS);

    pConn = ((Client*)hClient)->m_ConnectionID;
    if(pConn)
	{
        ping = pConn->m_Ping;
	return LT_OK;
}

    RETURN_ERROR(2, ServerDE::GetPing, LT_NOTINITIALIZED);
		}

DRESULT LTServerDE::GetNetFlags(HOBJECT hObj, DDWORD &flags)
		{
    if(!hObj)
        RETURN_ERROR(2, GetNetFlags, DE_INVALIDPARAMS);

	flags = hObj->sd->m_NetFlags;
	return LT_OK;
}

DRESULT LTServerDE::SetNetFlags(HOBJECT hObj, DDWORD flags)
{
    if(!hObj)
        RETURN_ERROR(2, SetNetFlags, DE_INVALIDPARAMS);

    // Only models can have unguaranteed animation info.
    if(hObj->m_ObjectType != OT_MODEL)
		flags &= ~NETFLAG_ANIMUNGUARANTEED;

    hObj->sd->m_NetFlags = (WORD)flags;
	return LT_OK;
}

DRESULT LTServerDE::GetWorldBox(DVector &min, DVector &max)
{
    if(m_pServerMgr->m_pWorld && m_pServerMgr->m_pWorld->m_pWorldBsp)
{
        min = m_pServerMgr->m_pWorld->m_pWorldBsp->m_PosMin;
        max = m_pServerMgr->m_pWorld->m_pWorldBsp->m_PosMax;
	return LT_OK;
}

    RETURN_ERROR(2, ServerDE::GetWorldBox, LT_NOTINITIALIZED);
	}

float LTServerDE::GetForceIgnoreLimit(HOBJECT hObj, float &limit)
{
    float ret;

    ret = 0.0f;
	m_pPhysicsLT->GetForceIgnoreLimit(hObj, ret);
	return ret;
}

void LTServerDE::SetForceIgnoreLimit(HOBJECT hObj, float limit)
{
	m_pPhysicsLT->SetForceIgnoreLimit(hObj, limit);
}

DRESULT LTServerDE::GetVelocity(HOBJECT hObj, DVector *pVel)
{
	return m_pPhysicsLT->GetVelocity(hObj, pVel);
}

DRESULT LTServerDE::SetVelocity(HOBJECT hObj, DVector *pVel)
{
	return m_pPhysicsLT->SetVelocity(hObj, pVel);
}

DRESULT LTServerDE::GetAcceleration(HOBJECT hObj, DVector *pAccel)
{
	return m_pPhysicsLT->GetAcceleration(hObj, pAccel);
}

DRESULT LTServerDE::SetAcceleration(HOBJECT hObj, DVector *pAccel)
{
	return m_pPhysicsLT->SetAcceleration(hObj, pAccel);
}

float LTServerDE::GetObjectMass(HOBJECT hObj)
{
	float mass;

	m_pPhysicsLT->GetObjectMass(hObj, mass);
	return mass;
}

void LTServerDE::SetObjectMass(HOBJECT hObj, float mass)
{
	m_pPhysicsLT->SetObjectMass(hObj, mass);
}

DRESULT LTServerDE::MoveObject(HOBJECT hObj, DVector *pNewPos)
{
	return m_pPhysicsLT->MoveObject(hObj, pNewPos, 0);
}

DRESULT LTServerDE::GetStandingOn(HOBJECT hObj, CollisionInfo *pInfo)
{
	return m_pPhysicsLT->GetStandingOn(hObj, pInfo);
}

void LTServerDE::GetObjectDims(HOBJECT hObj, DVector *pNewDims)
{
	m_pPhysicsLT->GetObjectDims(hObj, pNewDims);
}

DRESULT LTServerDE::SetObjectDims(HOBJECT hObj, DVector *pNewDims)
{
	return m_pPhysicsLT->SetObjectDims(hObj, pNewDims, 0);
}

DRESULT LTServerDE::SetObjectDims2(HOBJECT hObj, DVector *pNewDims)
{
	return m_pPhysicsLT->SetObjectDims(hObj, pNewDims, SETDIMS_PUSHOBJECTS);
}

HOBJECT LTServerDE::GetWorldObject()
{
    HOBJECT hObj;

    if(m_pPhysicsLT->GetWorldObject(&hObj) == LT_OK)
        return hObj;

    return NULL;
}

DRESULT LTServerDE::GetGlobalForce(DVector *pVec)
{
    if(!pVec)
        RETURN_ERROR(2, ServerDE::GetGlobalForce, DE_INVALIDPARAMS);

	return m_pPhysicsLT->GetGlobalForce(*pVec);
}

DRESULT LTServerDE::SetGlobalForce(DVector *pVec)
{
    if(!pVec)
        RETURN_ERROR(2, ServerDE::SetGlobalForce, DE_INVALIDPARAMS);

	return m_pPhysicsLT->SetGlobalForce(*pVec);
}

DRESULT LTServerDE::SetFrictionCoefficient(HOBJECT hObj, float coeff)
{
	return m_pPhysicsLT->SetFrictionCoefficient(hObj, coeff);
}

DRESULT LTServerDE::GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags)
{
	return m_pCommonLT->GetPolyTextureFlags(hPoly, pFlags);
}

DRESULT LTServerDE::GetModelAnimUserDims(HOBJECT hObj, DVector *pDims, HMODELANIM hAnim)
{
	return m_pCommonLT->GetModelAnimUserDims(hObj, pDims, hAnim);
}

DRESULT LTServerDE::GetRotationVectors(DRotation *pRotation, DVector *pUp, DVector *pRight, DVector *pForward)
{
	if(pRotation && pUp && pRight && pForward)
        return m_pCommonLT->GetRotationVectors(*pRotation, *pUp, *pRight, *pForward);

    RETURN_ERROR(2, ServerDE::GetRotationVectors, DE_INVALIDPARAMS);
}

DRESULT LTServerDE::SetupEuler(DRotation *pRotation, float pitch, float yaw, float roll)
{
    if(!pRotation)
        RETURN_ERROR(2, ServerDE::SetupEuler, DE_INVALIDPARAMS);

    return m_pCommonLT->SetupEuler(*pRotation, pitch, yaw, roll);
}

HMESSAGEWRITE LTServerDE::StartMessageToObject(LPBASECLASS pSender, HOBJECT hSendTo, DDWORD messageID)
{
    LMessage *pMsg;

    if(pSender && hSendTo)
    {
        pMsg = m_pServerMgr->GetPacket()->GetLMessage();
        MSGINFO(pMsg)->m_MsgType = MSGTYPE_TOOBJECT;
        MSGINFO(pMsg)->m_hSender = pSender->m_hObject;
        MSGINFO(pMsg)->m_hObject = hSendTo;
        MSGINFO(pMsg)->m_MsgID = messageID;
	return pMsg;
}

    RETURN_ERROR(2, ServerDE::StartMessageToObject, NULL);
}

HMESSAGEWRITE LTServerDE::StartMessage(HCLIENT hSendTo, DBYTE messageID)
{
    LMessage *pMsg;

    pMsg = m_pServerMgr->GetPacket()->GetLMessage();
    MSGINFO(pMsg)->m_MsgType = MSGTYPE_TOCLIENT;
    MSGINFO(pMsg)->m_hClient = hSendTo;
    MSGINFO(pMsg)->m_MsgID = messageID;
	return pMsg;
}

DRESULT LTServerDE::StartMessageToServer(LPBASECLASS pSender, DDWORD messageID, HMESSAGEWRITE *hWrite)
{
    LMessage *pMsg;

    if(pSender && hWrite)
    {
        pMsg = m_pServerMgr->GetPacket()->GetLMessage();
        MSGINFO(pMsg)->m_MsgType = MSGTYPE_TOSERVER;
        MSGINFO(pMsg)->m_MsgID = messageID;
        MSGINFO(pMsg)->m_hSender = pSender->m_hObject;
	*hWrite = pMsg;
	return LT_OK;
}

    RETURN_ERROR(2, ServerDE::StartMessageToServer, DE_INVALIDPARAMS);
}

HMESSAGEWRITE LTServerDE::StartInstantSpecialEffectMessage(DVector *pPos)
{
    LMessage *pMsg;

    if(!pPos)
        RETURN_ERROR(2, ServerDE::StartInstantSpecialEffectMessage, NULL);

    pMsg = m_pServerMgr->GetPacket()->GetLMessage();
    MSGINFO(pMsg)->m_MsgType = MSGTYPE_INSTANTSFX;
    MSGINFO(pMsg)->m_Pos = *pPos;
	return pMsg;
}

HMESSAGEWRITE LTServerDE::StartSpecialEffectMessage(LPBASECLASS pObject)
{
    LMessage *pMsg;

    if(!pObject)
        RETURN_ERROR(2, ServerDE::StartSpecialEffectMessage, NULL);

    pMsg = m_pServerMgr->GetPacket()->GetLMessage();
    MSGINFO(pMsg)->m_MsgType = MSGTYPE_OBJECTSFX;
    MSGINFO(pMsg)->m_hObject = pObject->m_hObject;
	return pMsg;
}

HMESSAGEWRITE LTServerDE::StartHMessageWrite()
{
	CPacket *pPacket;

    pPacket = m_pServerMgr->GetPacket();
    pPacket->Init(0x2000, 0x400);
    return pPacket->GetLMessage();
}

DRESULT LTServerDE::EndMessage2(HMESSAGEWRITE hMessage, DDWORD flags)
{
    DRESULT dResult;

    if(!hMessage)
        RETURN_ERROR(2, ServerDE::EndMessage2, DE_INVALIDPARAMS);

    switch(MSGINFO(hMessage)->m_MsgType)
	{
        case MSGTYPE_TOCLIENT:
		{
            dResult = SendToClient(*hMessage, (DBYTE)MSGINFO(hMessage)->m_MsgID, MSGINFO(hMessage)->m_hClient, flags);
            hMessage->Release();
			return dResult;
		}

        case MSGTYPE_TOOBJECT:
		{
            dResult = SendToObject(*hMessage, MSGINFO(hMessage)->m_MsgID, MSGINFO(hMessage)->m_hSender,
                MSGINFO(hMessage)->m_hObject, flags);
            hMessage->Release();
			return dResult;
		}

        case MSGTYPE_OBJECTSFX:
		{
            dResult = SetObjectSFXMessage(MSGINFO(hMessage)->m_hObject, *hMessage);
            hMessage->Release();
			return dResult;
		}

		case MSGTYPE_INSTANTSFX:
		{
            SendSFXMessage(*hMessage, MSGINFO(hMessage)->m_Pos, flags);
            hMessage->Release();
			return LT_OK;
		}

        case MSGTYPE_TOSERVER:
		{
            SendToServer(*hMessage, MSGINFO(hMessage)->m_MsgID, MSGINFO(hMessage)->m_hSender, flags);
            hMessage->Release();
			return LT_OK;
		}

		default:
		{
			RETURN_ERROR(1, EndMessage, LT_ERROR);
		}
	}
}

DRESULT LTServerDE::EndMessage(HMESSAGEWRITE hMessage)
{
	return EndMessage2(hMessage, MESSAGE_GUARANTEED);
}

DRESULT LTServerDE::SendToClient(LMessage &msg, DBYTE msgID, HCLIENT hSendTo, DDWORD flags)
{
    DLink *pCur;

    MSGPACKET(&msg)->WriteType(msgID);
    if(hSendTo)
	{
        sm_AddOrQueueClientMessage(m_pServerMgr, (Client*)hSendTo, SMSG_MESSAGE, MSGPACKET(&msg), flags);
	}
	else
	{
        for(pCur=m_pServerMgr->m_Clients.m_Head.m_pNext; pCur != &m_pServerMgr->m_Clients.m_Head; pCur=pCur->m_pNext)
        {
            sm_AddOrQueueClientMessage(m_pServerMgr, (Client*)pCur->m_pData, SMSG_MESSAGE, MSGPACKET(&msg), flags);
        }
	}

	return LT_OK;
}

DRESULT LTServerDE::SendToObject(LMessage &msg, DDWORD msgID, HOBJECT hSender, HOBJECT hSendTo, DDWORD flags)
{
    if(!hSendTo)
        RETURN_ERROR(2, ServerDE::SendToObject, DE_INVALIDPARAMS);

    MSGPACKET(&msg)->m_ReadWritePos = 1;
    MSGINFO(&msg)->m_MsgID = msgID;
    hSendTo->sd->m_pClass->m_ObjectMessageFn(hSendTo->sd->m_pObject, hSender, msgID, &msg);
	return LT_OK;
}

DRESULT LTServerDE::SetObjectSFXMessage(HOBJECT hObject, LMessage &msg)
{
    sm_SetObjectSpecialEffectMessage(m_pServerMgr, hObject, MSGPACKET(&msg));
	return LT_OK;
}

DRESULT LTServerDE::SendSFXMessage(LMessage &msg, DVector &pos, DDWORD flags)
{
    sm_SendToVisibleClients(m_pServerMgr, SMSG_SFXMESSAGE, MSGPACKET(&msg), FALSE, &pos, flags);
	return LT_OK;
}

DRESULT LTServerDE::SendToServer(LMessage &msg, DDWORD msgID, HOBJECT hSender, DDWORD flags)
{
    ServerShellDE *pShell;

	pShell = g_pServerMgr->m_ClassMgr.m_pServerShell;
    if(pShell)
	{
        MSGPACKET(&msg)->m_ReadWritePos = 1;
        pShell->OnObjectMessage(pShell, MSGINFO(&msg)->m_hSender->sd->m_pObject, MSGINFO(&msg)->m_MsgID, &msg);
		return LT_OK;
	}

    RETURN_ERROR(2, ServerDE::SendToServer, LT_NOTINITIALIZED);
}



// ---------------------------------------------------------------------------------------------
// Object lists.
// ---------------------------------------------------------------------------------------------

void si_RelinquishList(ObjectList *pList)
{
	ObjectLink *pCur, *pNext;

	pCur = pList->m_pFirstLink;
    while(pCur)
	{
		pNext = pCur->m_pNext;
		sb_Free(&g_pServerMgr->m_ObjectLinkBank, pCur);
		pCur = pNext;
	}

	sb_Free(&g_pServerMgr->m_ObjectListBank, pList);
}

ObjectList* si_CreateObjectList()
{
	ObjectList *pRet;

	pRet = (ObjectList*)sb_Allocate(&g_pServerMgr->m_ObjectListBank);
    pRet->m_pFirstLink = NULL;
	pRet->m_nInList = 0;
	return pRet;
}

ObjectLink* si_AddObjectToList(ObjectList *pList, HOBJECT hObj)
{
	ObjectLink *pLink;

	pLink = (ObjectLink*)sb_Allocate(&g_pServerMgr->m_ObjectLinkBank);
	pLink->m_pNext = pList->m_pFirstLink;
	pList->m_pFirstLink = pLink;
	pLink->m_hObject = hObj;
	pList->m_nInList++;
	return pLink;
}

void si_RemoveObjectFromList(ObjectList *pList, HOBJECT hObj)
{
    ObjectLink **ppPrev, *pCur;

    ppPrev = &pList->m_pFirstLink;
	pCur = pList->m_pFirstLink;
    while(pCur)
	{
        if(pCur->m_hObject == hObj)
		{
			*ppPrev = pCur->m_pNext;
            pList->m_nInList--;
			sb_Free(&g_pServerMgr->m_ObjectLinkBank, pCur);
			return;
		}

		ppPrev = &pCur->m_pNext;
		pCur = pCur->m_pNext;
	}
}

DRESULT si_GetModelFrameBox(HOBJECT hObj, DVector *pMin, DVector *pMax)
{
    SIKeyFrame *pFrame;

    if(hObj && hObj->m_ObjectType == OT_MODEL)
	{
        pFrame = SIMODEL(hObj)->m_pCurKeyFrame;
        if(pFrame)
        {
            VEC_ADD(*pMin, pFrame->m_BoxMin, hObj->m_Pos);
            VEC_ADD(*pMax, pFrame->m_BoxMax, hObj->m_Pos);
            return LT_OK;
}

        RETURN_ERROR(1, si_GetModelFrameBox, DE_ERROR);
    }

    RETURN_ERROR(1, ServerDE::GetModelFrameBox, DE_INVALIDPARAMS);
}


// ---------------------------------------------------------------------------------------------
// Save / load / session.
// ---------------------------------------------------------------------------------------------

DRESULT si_SaveObjects(char *pszSaveFileName, ObjectList *pList, DDWORD dwParam, DDWORD flags)
{
    DStream *pStream;

    pStream = streamsim_Open(pszSaveFileName, "wb");
    if(!pStream)
        RETURN_ERROR(2, ServerDE::SaveObjects, DE_ERROR);

	sm_SaveObjects(g_pServerMgr, pStream, pList, dwParam, flags);
	pStream->Release();
	return LT_OK;
}

DRESULT si_RestoreObjects(char *pszRestoreFileName, DDWORD dwParam, DDWORD flags)
{
    DStream *pStream;
    DRESULT dResult;

    pStream = streamsim_Open(pszRestoreFileName, "rb");
    if(!pStream)
        RETURN_ERROR(2, ServerDE::RestoreObjects, DE_ERROR);

    dResult = sm_RestoreObjects(g_pServerMgr, pStream, dwParam, flags);
	pStream->Release();
    return dResult;
}

DRESULT si_LoadWorld(char *pszWorldFileName, DDWORD flags)
{
	return g_pServerMgr->DoStartWorld(pszWorldFileName, flags, g_pServerMgr->m_LastTime);
}

DRESULT si_RunWorld()
{
	return g_pServerMgr->DoRunWorld();
}

DRESULT si_UpdateSessionName(const char *sName)
{
    return g_pServerMgr->m_NetMgr.SetSessionName(sName);
}

DRESULT si_GetSessionName(char *sName, DDWORD dwBufferSize)
{
    if(!sName)
        RETURN_ERROR(1, ServerDE::GetSessionName, DE_INVALIDPARAMS);

	return g_pServerMgr->m_NetMgr.GetSessionName(sName, dwBufferSize);
}

DRESULT si_GetTcpIpAddress(char *sAddress, DDWORD dwBufferSize, D_WORD &hostPort)
{
    if(!sAddress)
        RETURN_ERROR(1, ServerDE::GetTcpIpAddress, DE_INVALIDPARAMS);

	return g_pServerMgr->m_NetMgr.GetLocalIpAddress(sAddress, dwBufferSize, hostPort);
}

DRESULT si_SendToServerApp(char *pMsg)
{
    if(g_pServerMgr->m_pServerAppHandler)
        return g_pServerMgr->m_pServerAppHandler->ShellMessageFn(pMsg);

    return DE_NOTFOUND;
}


// ---------------------------------------------------------------------------------------------
// The function table.
// ---------------------------------------------------------------------------------------------

static DRESULT si_GetGameInfo(void **ppData, DDWORD *pLen);
static HCLASS si_GetClass(char *pName);
static DRESULT si_GetStaticObject(HCLASS hClass, HOBJECT *obj);
static HCLASS si_GetObjectClass(HOBJECT hObject);
static DBOOL si_IsKindOf(HCLASS hClass, HCLASS hTest);
static LPBASECLASS si_CreateObject(HCLASS hClass, ObjectCreateStruct *pStruct);
static LPBASECLASS si_CreateObjectProps(HCLASS hClass, ObjectCreateStruct *pStruct, char *pszProps);
static void si_RemoveObject(HOBJECT hObject);
static float si_GetTime();
static float si_GetFrameTime();
static DDWORD si_GetServerFlags();
static DDWORD si_SetServerFlags(DDWORD flags);
static DRESULT si_CacheFile(DDWORD fileType, char *pFilename);
static DRESULT si_GetNextPoly(HPOLY *hPoly);
static int si_IntRandom(int min, int max);
static float si_RandomScale(float scale);
static void si_BPrint(char *pMsg, ...);
static void si_CPrint(char *pMsg, ...);
static DRESULT si_GetSkyDef(SkyDef *pDef);
static DRESULT si_SetSkyDef(SkyDef *pDef);
static DRESULT si_AddObjectToSky(HOBJECT hObj, DDWORD index);
static DRESULT si_RemoveObjectFromSky(HOBJECT hObj);
static HSTRING si_FormatString(int messageCode, ...);
static HSTRING si_CopyString(HSTRING hString);
static HSTRING si_CreateString(char *pString);
static DBOOL si_CompareStrings(HSTRING hString1, HSTRING hString2);
static DBOOL si_CompareStringsUpper(HSTRING hString1, HSTRING hString2);
static char* si_GetStringData(HSTRING hString);
static DRESULT si_GetPortalFlags(char *pPortalName, DDWORD *pFlags);
static DRESULT si_SetPortalFlags(char *pPortalName, DDWORD flags);
static DBOOL si_CastRay(IntersectQuery *pQuery, IntersectInfo *pInfo);
static ObjectList* si_FindNamedObjects(char *pName);
static ObjectList* si_FindObjectsTouchingSphere(DVector *pPosition, float radius);
static ObjectList* si_FindObjectsTouchingCone(DVector *pPos, DVector *pDir, float angle, float dist);
static DRESULT si_GetPropString(char *pPropName, char *pRet, int maxLen);
static DRESULT si_GetPropVector(char *pPropName, DVector *pRet);
static DRESULT si_GetPropReal(char *pPropName, float *pRet);
static DRESULT si_GetPropFlags(char *pPropName, DDWORD *pRet);
static DRESULT si_GetPropBool(char *pPropName, DBOOL *pRet);
static DRESULT si_GetPropLongInt(char *pPropName, long *pRet);
static DRESULT si_GetPropRotation(char *pPropName, DRotation *pRet);
static DRESULT si_GetPropRotationEuler(char *pPropName, DVector *pAngles);
static DRESULT si_GetPropGeneric(char *pPropName, GenericProp *pProp);
static DRESULT si_DoesPropExist(char *pPropName, int *pPropType);
static HOBJECT si_ObjectToHandle(LPBASECLASS pObject);
static LPBASECLASS si_HandleToObject(HOBJECT hObject);
static DRESULT si_AttachClient(HCLIENT hParent, HCLIENT hChild);
static DRESULT si_DetachClient(HCLIENT hClient);
static HCLIENT si_GetNextClient(HCLIENT hPrev);
static HCLIENTREF si_GetNextClientRef(HCLIENTREF hRef);
static DDWORD si_GetClientRefInfoFlags(HCLIENTREF hClient);
static DBOOL si_GetClientRefName(HCLIENTREF hClient, char *pName, int maxLen);
static HOBJECT si_GetClientRefObject(HCLIENTREF hClient);
static DDWORD si_GetClientID(HCLIENT hClient);
static DBOOL si_GetClientName(HCLIENT hClient, char *pName, int maxLen);
static void si_SetClientInfoFlags(HCLIENT hClient, DDWORD dwClientFlags);
static DDWORD si_GetClientInfoFlags(HCLIENT hClient);
static void si_SetClientUserData(HCLIENT hClient, void *pData);
static void* si_GetClientUserData(HCLIENT hClient);
static void si_KickClient(HCLIENT hClient);
static DRESULT si_SetClientViewPos(HCLIENT hClient, DVector *pPos);
static void si_RunGameConString(char *pString);
static void si_SetGameConVar(char *pName, char *pVal);
static HCONVAR si_GetGameConVar(char *pName);
static float si_GetVarValueFloat(HCONVAR hVar);
static char* si_GetVarValueString(HCONVAR hVar);
static DBOOL si_IsCommandOn(HCLIENT hClient, int command);
static DRESULT si_GetLastCollision(CollisionInfo *pInfo);
static void si_SetupRotationAroundPoint(DMatrix *pMat, DRotation *pRot, DVector *pPoint);
static DRESULT si_PlaySound(PlaySoundInfo *pPlaySoundInfo);
static DRESULT si_GetSoundDuration(HSOUNDDE hSound, DFLOAT *fDuration);
static DRESULT si_IsSoundDone(HSOUNDDE hSound, DBOOL *bDone);
static DRESULT si_KillSound(HSOUNDDE hSound);
static DRESULT si_CreateInterObjectLink(HOBJECT hOwner, HOBJECT hLinked);
static void si_BreakInterObjectLink(HOBJECT hOwner, HOBJECT hLinked);
static DRESULT si_CreateAttachment(HOBJECT hParent, HOBJECT hChild, char *pNodeName, DVector *pOffset,
    DRotation *pRotationOffset, HATTACHMENT *pAttachment);
static DRESULT si_RemoveAttachment(HATTACHMENT hAttachment);
static DRESULT si_FindAttachment(HOBJECT hParent, HOBJECT hChild, HATTACHMENT *hAttachment);
static DRESULT si_GetAttachedModelNodeTransform(HATTACHMENT hAttachment, char *pChildNodeName, DVector *pPos,
    DRotation *pRot);
static DBOOL si_GetObjectColor(HOBJECT hObject, float *r, float *g, float *b, float *a);
static DBOOL si_SetObjectColor(HOBJECT hObject, float r, float g, float b, float a);
static DDWORD si_GetObjectUserFlags(HOBJECT hObj);
static DRESULT si_SetObjectUserFlags(HOBJECT hObj, DDWORD flags);
static HOBJECT si_GetNextObject(HOBJECT hObj);
static HOBJECT si_GetNextInactiveObject(HOBJECT hObj);
static char* si_GetObjectName(HOBJECT hObject);
static void si_SetNextUpdate(HOBJECT hObj, DFLOAT nextUpdate);
static void si_SetDeactivationTime(HOBJECT hObj, DFLOAT fDeactivationTime);
static void si_PingObjects(HOBJECT hObj);
static void si_GetObjectPos(HOBJECT hObj, DVector *pos);
static void si_SetObjectPos(HOBJECT hObj, DVector *pos);
static void si_ScaleObject(HOBJECT hObj, DVector *pNewScale);
static DRESULT si_GetObjectScale(HOBJECT hObj, DVector *pScale);
static DRESULT si_TeleportObject(HOBJECT hObj, DVector *pNewPos);
static DRESULT si_GetObjectRotation(HOBJECT hObj, DRotation *pRotation);
static DRESULT si_SetObjectRotation(HOBJECT hObj, DRotation *pRotation);
static DRESULT si_RotateObject(HOBJECT hObj, DRotation *pRotation);
static void si_TiltToPlane(HOBJECT hObj, DVector *pNormal);
static DDWORD si_GetObjectFlags(HOBJECT hObj);
static void si_SetObjectFlags(HOBJECT hObj, DDWORD flags);
static void si_SetObjectState(HOBJECT hObj, int state);
static int si_GetObjectState(HOBJECT hObj);
static void si_SetBlockingPriority(HOBJECT hObj, DBYTE pri);
static DBYTE si_GetBlockingPriority(HOBJECT hObj);
static DRESULT si_ClipSprite(HOBJECT hObj, HPOLY hPoly);
static void si_GetLightColor(HOBJECT hObj, float *r, float *g, float *b);
static void si_SetLightColor(HOBJECT hObj, float r, float g, float b);
static float si_GetLightRadius(HOBJECT hObj);
static void si_SetLightRadius(HOBJECT hObj, float radius);
static DRESULT si_GetModelCommandString(HOBJECT hObj, char *pStr, DDWORD maxLen);
static DRESULT si_SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden);
static void si_SetModelAnimation(HOBJECT hObj, HMODELANIM hAnim);
static HMODELANIM si_GetModelAnimation(HOBJECT hObj);
static DRESULT si_ResetModelAnimation(HOBJECT hObj);
static DDWORD si_GetModelPlaybackState(HOBJECT hObj);
static void si_SetModelLooping(HOBJECT hObj, DBOOL bLoop);
static DBOOL si_GetModelLooping(HOBJECT hObj);
static DBOOL si_GetModelFilenames(HOBJECT hObj, char *pFilename, int fileBufLen, char *pSkinName, int skinBufLen);
static DRESULT si_SetObjectFilenames(HOBJECT hObj, char *pFilename, char *pSkinName);
static int si_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);
static DBOOL si_GetContainerCode(HOBJECT hObj, D_WORD *pCode);
static DDWORD si_GetObjectContainers(HOBJECT hObj, HOBJECT *pContainerList, DDWORD *pFlagList, DDWORD maxListSize);
static DDWORD si_GetContainedObjects(HOBJECT hContainer, HOBJECT *pObjectList, DDWORD *pFlagList, DDWORD maxListSize);
static DDWORD si_GetPointContainers(DVector *pPoint, HOBJECT *pList, DDWORD maxListSize);
static FileEntry* si_GetFileList(char *pDirName);

void si_SetupServerDE(ServerDE *pServerDE)
{
    pServerDE->GetGameInfo = si_GetGameInfo;
    pServerDE->GetClass = si_GetClass;
    pServerDE->GetStaticObject = si_GetStaticObject;
    pServerDE->GetObjectClass = si_GetObjectClass;
    pServerDE->IsKindOf = si_IsKindOf;
    pServerDE->CreateObject = si_CreateObject;
    pServerDE->CreateObjectProps = si_CreateObjectProps;
    pServerDE->RemoveObject = si_RemoveObject;
    pServerDE->GetTime = si_GetTime;
    pServerDE->GetFrameTime = si_GetFrameTime;
    pServerDE->GetServerFlags = si_GetServerFlags;
    pServerDE->SetServerFlags = si_SetServerFlags;
    pServerDE->CacheFile = si_CacheFile;
    pServerDE->GetNextPoly = si_GetNextPoly;
    pServerDE->StartCounter = ic_StartCounter;
    pServerDE->EndCounter = ic_EndCounter;
    pServerDE->Random = ic_Random;
    pServerDE->IntRandom = si_IntRandom;
    pServerDE->RandomScale = si_RandomScale;
    pServerDE->BPrint = si_BPrint;
    pServerDE->CPrint = si_CPrint;
    pServerDE->DebugOut = DebugOut;
    pServerDE->GetSkyDef = si_GetSkyDef;
    pServerDE->SetSkyDef = si_SetSkyDef;
    pServerDE->AddObjectToSky = si_AddObjectToSky;
    pServerDE->RemoveObjectFromSky = si_RemoveObjectFromSky;
    pServerDE->FormatString = si_FormatString;
    pServerDE->CopyString = si_CopyString;
    pServerDE->CreateString = si_CreateString;
    pServerDE->FreeString = ic_FreeString;
    pServerDE->CompareStrings = si_CompareStrings;
    pServerDE->CompareStringsUpper = si_CompareStringsUpper;
    pServerDE->GetStringData = si_GetStringData;
    pServerDE->GetPortalFlags = si_GetPortalFlags;
    pServerDE->SetPortalFlags = si_SetPortalFlags;
    pServerDE->IntersectSegment = ServerIntersectSegment;
    pServerDE->CastRay = si_CastRay;
    pServerDE->GetPointShade = si_GetPointShade;
    pServerDE->FindNamedObjects = si_FindNamedObjects;
    pServerDE->FindObjectsTouchingSphere = si_FindObjectsTouchingSphere;
    pServerDE->FindObjectsTouchingCone = si_FindObjectsTouchingCone;
    pServerDE->RelinquishList = si_RelinquishList;
    pServerDE->ObjectToHandle = si_ObjectToHandle;
    pServerDE->HandleToObject = si_HandleToObject;
    pServerDE->CreateObjectList = si_CreateObjectList;
    pServerDE->AddObjectToList = si_AddObjectToList;
    pServerDE->RemoveObjectFromList = si_RemoveObjectFromList;
    pServerDE->GetPropString = si_GetPropString;
    pServerDE->GetPropVector = si_GetPropVector;
    pServerDE->GetPropColor = si_GetPropVector;
    pServerDE->GetPropReal = si_GetPropReal;
    pServerDE->GetPropFlags = si_GetPropFlags;
    pServerDE->GetPropBool = si_GetPropBool;
    pServerDE->GetPropLongInt = si_GetPropLongInt;
    pServerDE->GetPropRotation = si_GetPropRotation;
    pServerDE->GetPropRotationEuler = si_GetPropRotationEuler;
    pServerDE->GetPropGeneric = si_GetPropGeneric;
    pServerDE->DoesPropExist = si_DoesPropExist;
    pServerDE->AttachClient = si_AttachClient;
    pServerDE->DetachClient = si_DetachClient;
    pServerDE->GetNextClient = si_GetNextClient;
    pServerDE->GetNextClientRef = si_GetNextClientRef;
    pServerDE->GetClientRefInfoFlags = si_GetClientRefInfoFlags;
    pServerDE->GetClientRefName = si_GetClientRefName;
    pServerDE->GetClientRefObject = si_GetClientRefObject;
    pServerDE->GetClientID = si_GetClientID;
    pServerDE->GetClientName = si_GetClientName;
    pServerDE->SetClientInfoFlags = si_SetClientInfoFlags;
    pServerDE->GetClientInfoFlags = si_GetClientInfoFlags;
    pServerDE->SetClientUserData = si_SetClientUserData;
    pServerDE->GetClientUserData = si_GetClientUserData;
    pServerDE->KickClient = si_KickClient;
    pServerDE->SetClientViewPos = si_SetClientViewPos;
    pServerDE->RunGameConString = si_RunGameConString;
    pServerDE->SetGameConVar = si_SetGameConVar;
    pServerDE->GetGameConVar = si_GetGameConVar;
    pServerDE->GetVarValueFloat = si_GetVarValueFloat;
    pServerDE->GetVarValueString = si_GetVarValueString;
    pServerDE->IsCommandOn = si_IsCommandOn;
    pServerDE->GetRotationVectorsFromMatrix = ic_GetRotationVectorsFromMatrix;
    pServerDE->UpperStrcmp = ic_UpperStrcmp;
    pServerDE->RotateAroundAxis = ic_RotateAroundAxis;
    pServerDE->EulerRotateX = ic_EulerRotateX;
    pServerDE->EulerRotateY = ic_EulerRotateY;
    pServerDE->EulerRotateZ = ic_EulerRotateZ;
    pServerDE->AlignRotation = ic_AlignRotation;
    pServerDE->InterpolateRotation = ic_InterpolateRotation;
    pServerDE->GetLastCollision = si_GetLastCollision;
    pServerDE->SetupTransformationMatrix = ic_SetupTransformationMatrix;
    pServerDE->SetupTranslationMatrix = ic_SetupTranslationMatrix;
    pServerDE->SetupRotationMatrix = ic_SetupRotationMatrix;
    pServerDE->SetupTranslationFromMatrix = ic_SetupTranslationFromMatrix;
    pServerDE->SetupRotationFromMatrix = ic_SetupRotationFromMatrix;
    pServerDE->SetupRotationAroundPoint = si_SetupRotationAroundPoint;
    pServerDE->PlaySound = si_PlaySound;
    pServerDE->IsSoundDone = si_IsSoundDone;
    pServerDE->GetSoundDuration = si_GetSoundDuration;
    pServerDE->KillSound = si_KillSound;
    pServerDE->CreateInterObjectLink = si_CreateInterObjectLink;
    pServerDE->BreakInterObjectLink = si_BreakInterObjectLink;
    pServerDE->CreateAttachment = si_CreateAttachment;
    pServerDE->RemoveAttachment = si_RemoveAttachment;
    pServerDE->FindAttachment = si_FindAttachment;
    pServerDE->GetObjectColor = si_GetObjectColor;
    pServerDE->SetObjectColor = si_SetObjectColor;
    pServerDE->GetObjectUserFlags = si_GetObjectUserFlags;
    pServerDE->SetObjectUserFlags = si_SetObjectUserFlags;
    pServerDE->GetNextObject = si_GetNextObject;
    pServerDE->GetNextInactiveObject = si_GetNextInactiveObject;
    pServerDE->GetObjectName = si_GetObjectName;
    pServerDE->SetNextUpdate = si_SetNextUpdate;
    pServerDE->SetDeactivationTime = si_SetDeactivationTime;
    pServerDE->PingObjects = si_PingObjects;
    pServerDE->GetObjectPos = si_GetObjectPos;
    pServerDE->SetObjectPos = si_SetObjectPos;
    pServerDE->ScaleObject = si_ScaleObject;
    pServerDE->GetObjectScale = si_GetObjectScale;
    pServerDE->TeleportObject = si_TeleportObject;
    pServerDE->GetObjectRotation = si_GetObjectRotation;
    pServerDE->SetObjectRotation = si_SetObjectRotation;
    pServerDE->RotateObject = si_RotateObject;
    pServerDE->GetBlockingPriority = si_GetBlockingPriority;
    pServerDE->SetBlockingPriority = si_SetBlockingPriority;
    pServerDE->ClipSprite = si_ClipSprite;
    pServerDE->TiltToPlane = si_TiltToPlane;
    pServerDE->GetObjectFlags = si_GetObjectFlags;
    pServerDE->SetObjectFlags = si_SetObjectFlags;
    pServerDE->GetObjectState = si_GetObjectState;
    pServerDE->SetObjectState = si_SetObjectState;
    pServerDE->GetLightColor = si_GetLightColor;
    pServerDE->SetLightColor = si_SetLightColor;
    pServerDE->GetLightRadius = si_GetLightRadius;
    pServerDE->SetLightRadius = si_SetLightRadius;
    pServerDE->GetNextModelNode = ic_GetNextModelNode;
    pServerDE->GetModelNodeName = ic_GetModelNodeName;
    pServerDE->GetModelCommandString = si_GetModelCommandString;
    pServerDE->GetModelNodeHideStatus = ic_GetModelNodeHideStatus;
    pServerDE->SetModelNodeHideStatus = si_SetModelNodeHideStatus;
    pServerDE->GetModelNodeTransform = ic_GetModelNodeTransform;
    pServerDE->GetAttachedModelNodeTransform = si_GetAttachedModelNodeTransform;
    pServerDE->GetAnimIndex = ic_GetAnimIndex;
    pServerDE->SetModelAnimation = si_SetModelAnimation;
    pServerDE->GetModelAnimation = si_GetModelAnimation;
    pServerDE->ResetModelAnimation = si_ResetModelAnimation;
    pServerDE->GetModelPlaybackState = si_GetModelPlaybackState;
    pServerDE->SetModelLooping = si_SetModelLooping;
    pServerDE->GetModelLooping = si_GetModelLooping;
    pServerDE->GetModelFilenames = si_GetModelFilenames;
    pServerDE->SetModelFilenames = si_SetObjectFilenames;
    pServerDE->SetObjectFilenames = si_SetObjectFilenames;
    pServerDE->GetModelFrameBox = si_GetModelFrameBox;
    pServerDE->Parse = si_Parse;
    pServerDE->GetContainerCode = si_GetContainerCode;
    pServerDE->GetObjectContainers = si_GetObjectContainers;
    pServerDE->GetContainedObjects = si_GetContainedObjects;
    pServerDE->GetPointContainers = si_GetPointContainers;
    pServerDE->SaveObjects = si_SaveObjects;
    pServerDE->RestoreObjects = si_RestoreObjects;
    pServerDE->LoadWorld = si_LoadWorld;
    pServerDE->RunWorld = si_RunWorld;
    pServerDE->UpdateSessionName = si_UpdateSessionName;
    pServerDE->GetSessionName = si_GetSessionName;
    pServerDE->SendToServerApp = si_SendToServerApp;
    pServerDE->GetTcpIpAddress = si_GetTcpIpAddress;
    pServerDE->GetFileList = si_GetFileList;
    pServerDE->FreeFileList = ic_FreeFileList;
}


// ---------------------------------------------------------------------------------------------
// Classes and objects.
// ---------------------------------------------------------------------------------------------

static DRESULT si_GetGameInfo(void **ppData, DDWORD *pLen)
{
	*ppData = g_pServerMgr->m_pGameInfo;
	*pLen = g_pServerMgr->m_GameInfoLen;
	return LT_OK;
}

static HCLASS si_GetClass(char *pName)
{
    HHASHELEMENT hElement;

    hElement = hs_FindElement(g_pServerMgr->m_ClassMgr.m_hClassNameHash, pName, strlen(pName));
    if(hElement)
		return (HCLASS)hs_GetElementUserData(hElement);

    return NULL;
}

static DRESULT si_GetStaticObject(HCLASS hClass, HOBJECT *obj)
{
    CClassData *pClassData;

    *obj = NULL;
    pClassData = (CClassData*)hClass;
    if(!pClassData)
        RETURN_ERROR(1, ServerDE::GetStaticObject, DE_INVALIDPARAMS);

    if(pClassData->m_pStaticObject)
	{
		*obj = pClassData->m_pStaticObject;
		return LT_OK;
	}

    RETURN_ERROR(1, ServerDE::GetStaticObject, DE_ERROR);
}

static HCLASS si_GetObjectClass(HOBJECT hObject)
{
    if(!hObject)
        RETURN_ERROR(1, ServerDE::GetObjectClass, DNULL);

	return (HCLASS)hObject->sd->m_pClass->m_pInternal[g_pServerMgr->m_ClassMgr.m_ClassIndex];
}

static DBOOL si_IsKindOf(HCLASS hClass, HCLASS hTest)
{
    ClassDef *pClass;

    if(!hClass || !hTest)
        return FALSE;

    pClass = ((CClassData*)hClass)->m_pClass;
    while(pClass)
	{
        if(pClass == ((CClassData*)hTest)->m_pClass)
            return TRUE;

		pClass = pClass->m_ParentClass;
	}

    return FALSE;
}

static DRESULT si_GetPortalFlags(char *pPortalName, DDWORD *pFlags)
{
    WorldPortal_t *pPortal;

    if(!g_pServerMgr->m_pWorld)
        RETURN_ERROR(1, ServerDE::GetPortalFlags, DE_NOTINWORLD);

    pPortal = w_FindPortal(g_pServerMgr->m_pWorld->m_pWorldBsp, pPortalName);
    if(!pPortal)
        RETURN_ERROR(1, ServerDE::GetPortalFlags, DE_NOTFOUND);

	*pFlags = pPortal->m_Flags;
	return LT_OK;
}

static DRESULT si_SetPortalFlags(char *pPortalName, DDWORD flags)
{
	return sm_SetPortalFlags(g_pServerMgr, pPortalName, flags);
}

static DBOOL si_CastRay(IntersectQuery *pQuery, IntersectInfo *pInfo)
{
    float mag;

    mag = VEC_MAG(pQuery->m_Direction);
    if(mag < 0.00001f)
        return FALSE;

    mag = 10000.0f / mag;
    pQuery->m_To.x = pQuery->m_From.x + pQuery->m_Direction.x * mag;
    pQuery->m_To.y = pQuery->m_From.y + pQuery->m_Direction.y * mag;
    pQuery->m_To.z = pQuery->m_From.z + pQuery->m_Direction.z * mag;
	return ServerIntersectSegment(pQuery, pInfo);
}

static ObjectList* si_FindNamedObjects(char *pName)
{
    ObjectList *pList;
    ObjectLink *pLink;
    HHASHELEMENT hElement;
    DObject *pObj;
    DDWORD nameLen;

    pList = (ObjectList*)sb_Allocate(&g_pServerMgr->m_ObjectListBank);
    pList->m_nInList = 0;
    pList->m_pFirstLink = NULL;

    nameLen = strlen(pName) + 1;
    hElement = hs_FindElement(g_pServerMgr->m_hNameTable, pName, nameLen);
    while(hElement)
    {
        pObj = (DObject*)hs_GetElementUserData(hElement);
        if(!(pObj->m_InternalFlags & IFLAG_OBJECTGOINGAWAY))
        {
	pLink = (ObjectLink*)sb_Allocate(&g_pServerMgr->m_ObjectLinkBank);
            pLink->m_hObject = pObj;
	pLink->m_pNext = pList->m_pFirstLink;
	pList->m_pFirstLink = pLink;
            pList->m_nInList++;
}

        hElement = hs_FindNextElement(g_pServerMgr->m_hNameTable, hElement, pName, nameLen);
    }

    return pList;
}


// ---------------------------------------------------------------------------------------------
// Sphere and cone searches through the world's fast-node tree.
// ---------------------------------------------------------------------------------------------

// OURS: Shogo debug 0x5186e, 0x52058 and 0x569bb call the predicate at 0x1fa60.
inline BOOL IsServerObject(DObject *pObj)
{
    return pObj->sd != NULL;
}

// OURS: names from Shogo Linux, declaration grouping inferred.
static ObjectList   *g_pSphereTouchList;
static DVector      *g_pSphereTouchPos;
static float        g_SphereTouchRadius;
static float        g_SphereTouchRadiusSqr;
static float        g_SphereTouchRadiusTimes2;

static void si_RecurseAndFindObjectsInSphere(FastNode_t *pNode)
{
    FastNode_t *nodeStack[600];
    FastNode_t **pStackPos;
    DVector vTo;
    DLink *pCur;
    DObject *pObj;
    ObjectLink *pLink;
    float dist, distSqr;    // OURS: squared-distance local as at debug 0x518e4.

    pStackPos = nodeStack;

    // OURS: inferred loop label. Pop consecutive leaves before scanning objects.
NextNode:
    while(pNode->m_pNode->m_Flags & 3)
    {
        if(pStackPos == nodeStack)
            return;

        pStackPos--;
        pNode = *pStackPos;
    }

    for(pCur=pNode->m_Objects.m_pNext; pCur != &pNode->m_Objects; pCur=pCur->m_pNext)
    {
        pObj = (DObject*)pCur->m_pData;
        if(!IsServerObject(pObj))
            break;

        VEC_SUB(vTo, pObj->m_Pos, *g_pSphereTouchPos);
        distSqr = VEC_MAGSQR(vTo);
        if(distSqr < pObj->m_Radius*g_SphereTouchRadiusTimes2 + pObj->m_Unk_64 + g_SphereTouchRadiusSqr)
        {
            pLink = (ObjectLink*)sb_Allocate(&g_pServerMgr->m_ObjectLinkBank);
            pLink->m_hObject = pObj;
            pLink->m_pNext = g_pSphereTouchList->m_pFirstLink;
            g_pSphereTouchList->m_pFirstLink = pLink;
            g_pSphereTouchList->m_nInList++;
        }
    }

    dist = DIST_TO_PLANE(*g_pSphereTouchPos, *pNode->m_pNode->m_pPlane);
    if(dist < -g_SphereTouchRadius)
    {
        pNode = pNode->m_Sides[0];
    }
    else if(dist > g_SphereTouchRadius)
    {
        pNode = pNode->m_Sides[1];
    }
    else
    {
        *pStackPos = pNode->m_Sides[0];
        pStackPos++;
        pNode = pNode->m_Sides[1];
    }

    goto NextNode;
}

static ObjectList* si_FindObjectsTouchingSphere(DVector *pPosition, float radius)
{
    Counter cnt;

    g_pSphereTouchList = (ObjectList*)sb_Allocate(&g_pServerMgr->m_ObjectListBank);
    g_pSphereTouchList->m_nInList = 0;
    g_pSphereTouchList->m_pFirstLink = NULL;

    g_SphereTouchRadiusSqr = radius * radius;
    g_pSphereTouchPos = pPosition;
    g_SphereTouchRadius = radius;
    g_SphereTouchRadiusTimes2 = radius + radius;

    cnt_StartCounter(&cnt);
    si_RecurseAndFindObjectsInSphere(SIWORLD(g_pServerMgr->m_pWorld)->m_pWorldBsp->m_FastRoot);
    g_SphereFindTicks += cnt_EndCounter(&cnt);
    g_SphereFindCount += g_pSphereTouchList->m_nInList;

    return g_pSphereTouchList;
}

// OURS: Shogo Linux 0x87a1c constructs direction, points, then center.
static DVector      g_ConeDir;
static DVector      g_ConePts[5];
static DVector      g_ConeCenter;
static DVector      *g_pConePos;
static float        g_ConeAngle;
static float        g_CosConeAngle;
static float        g_ConeRadius;
static float        g_ConeRadiusTimes2;

inline BOOL si_AnyPointsOnFrontside(DVector *pPoints, int nPoints, DPlane *pPlane)
{
    while(nPoints--)
    {
        if(DIST_TO_PLANE(*pPoints, *pPlane) > 0.0f)
            return TRUE;

        pPoints++;
    }

    return FALSE;
}

inline BOOL si_AnyPointsOnBackside(DVector *pPoints, int nPoints, DPlane *pPlane)
{
    while(nPoints--)
    {
        if(DIST_TO_PLANE(*pPoints, *pPlane) < 0.0f)
            return TRUE;

        pPoints++;
    }

    return FALSE;
}

static void si_RecurseAndFindObjectsInCone(FastNode_t *pNode)
{
    DVector vTo;
    DLink *pCur;
    DObject *pObj;
    ObjectLink *pLink;
    float dist, distSqr;    // OURS: locals inferred from Shogo debug 0x5215e and 0x520ac.
    DPlane *pPlane;

    while(!(pNode->m_pNode->m_Flags & 3))
    {
        for(pCur=pNode->m_Objects.m_pNext; pCur != &pNode->m_Objects; pCur=pCur->m_pNext)
        {
            pObj = (DObject*)pCur->m_pData;
            if(!IsServerObject(pObj))
                break;

            VEC_SUB(vTo, pObj->m_Pos, g_ConeCenter);
            distSqr = VEC_MAGSQR(vTo);
            if(distSqr < pObj->m_Radius*g_ConeRadiusTimes2 + pObj->m_Unk_64 + g_ConeRadius)
            {
                pLink = (ObjectLink*)sb_Allocate(&g_pServerMgr->m_ObjectLinkBank);
                pLink->m_hObject = pObj;
                pLink->m_pNext = g_pSphereTouchList->m_pFirstLink;
                g_pSphereTouchList->m_pFirstLink = pLink;
                g_pSphereTouchList->m_nInList++;
            }
        }

        pPlane = pNode->m_pNode->m_pPlane;
        dist = DIST_TO_PLANE(g_ConeCenter, *pPlane);
        if(dist < -g_ConeRadius)
        {
            if(-VEC_DOT(g_ConeDir, pPlane->m_Normal) > g_CosConeAngle &&
                si_AnyPointsOnBackside(g_ConePts, 5, pPlane))
            {
                pNode = pNode->m_Sides[0];
                continue;
            }
            return;
        }
        else if(dist > g_ConeRadius)
        {
            if(VEC_DOT(g_ConeDir, pPlane->m_Normal) > g_CosConeAngle &&
                si_AnyPointsOnFrontside(g_ConePts, 5, pPlane))
            {
                pNode = pNode->m_Sides[1];
                continue;
            }
            return;
        }

        if(-VEC_DOT(g_ConeDir, pPlane->m_Normal) > g_CosConeAngle &&
            si_AnyPointsOnBackside(g_ConePts, 5, pPlane))
        {
            si_RecurseAndFindObjectsInCone(pNode->m_Sides[0]);
        }

        if(VEC_DOT(g_ConeDir, pPlane->m_Normal) > g_CosConeAngle &&
            si_AnyPointsOnFrontside(g_ConePts, 5, pPlane))
        {
            pNode = pNode->m_Sides[1];
            continue;
        }
        return;
    }
}

static ObjectList* si_FindObjectsTouchingCone(DVector *pPos, DVector *pDir, float angle, float dist)
{
    DVector vSum, vB, vA, vEnd, vUp, vForward, vNewUp, vRight;
    float fRadius, distSqr;
    int i;

    g_pSphereTouchList = (ObjectList*)sb_Allocate(&g_pServerMgr->m_ObjectListBank);
    g_pSphereTouchList->m_nInList = 0;
    g_pSphereTouchList->m_pFirstLink = NULL;

    g_pConePos = pPos;
    VEC_COPY(g_ConeDir, *pDir);
    VEC_NORM(g_ConeDir);
    g_ConeAngle = angle;
    g_CosConeAngle = (float)cos(angle);

    // The cone's end cap: four points around the end of the axis.
    VEC_SET(vUp, 0.0f, 1.0f, 0.0f);
    ic_BuildFrameOfReference(pDir, &vUp, &vRight, &vNewUp, &vForward);

    angle *= 0.5f;
    if(fabs(angle - MATH_HALFPI) < 0.0001f)
        angle = MATH_HALFPI + 0.001f;

    fRadius = (float)tan(angle);
    VEC_MULSCALAR(vA, vForward, fRadius * dist);
    VEC_MULSCALAR(vB, vNewUp, fRadius * dist);
    VEC_ADDSCALED(vEnd, *pPos, g_ConeDir, dist);

    VEC_COPY(g_ConePts[0], *pPos);
    g_ConePts[1].x = vEnd.x + vA.x + vB.x;
    g_ConePts[1].y = vEnd.y + vA.y + vB.y;
    g_ConePts[1].z = vEnd.z + vA.z + vB.z;
    g_ConePts[2].x = vEnd.x + vA.x - vB.x;
    g_ConePts[2].y = vEnd.y + vA.y - vB.y;
    g_ConePts[2].z = vEnd.z + vA.z - vB.z;
    g_ConePts[3].x = vEnd.x - vA.x - vB.x;
    g_ConePts[3].y = vEnd.y - vA.y - vB.y;
    g_ConePts[3].z = vEnd.z - vA.z - vB.z;
    g_ConePts[4].x = vEnd.x - vA.x + vB.x;
    g_ConePts[4].y = vEnd.y - vA.y + vB.y;
    g_ConePts[4].z = vEnd.z - vA.z + vB.z;

    VEC_INIT(vSum);
    for(i=0; i < 5; i++)
    {
        VEC_ADD(vSum, vSum, g_ConePts[i]);
    }
    VEC_MULSCALAR(g_ConeCenter, vSum, 0.2f);

    g_ConeRadius = 0.0f;
    for(i=0; i < 5; i++)
    {
        distSqr = VEC_DISTSQR(g_ConeCenter, g_ConePts[i]);
        if(distSqr > g_ConeRadius)
            g_ConeRadius = distSqr;
    }

    g_ConeRadius = (float)sqrt(g_ConeRadius);
    g_ConeRadiusTimes2 = g_ConeRadius + g_ConeRadius;

    si_RecurseAndFindObjectsInCone(SIWORLD(g_pServerMgr->m_pWorld)->m_pWorldBsp->m_FastRoot);
    return g_pSphereTouchList;
}


// ---------------------------------------------------------------------------------------------
// Object properties (valid during an object's MID_PRECREATE from CreateObjectProps / the world load).
// ---------------------------------------------------------------------------------------------

static PropEntry* _FindProp(char *pName);

static DRESULT si_GetPropString(char *pPropName, char *pRet, int maxLen)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_STRING)
    {
        strncpy(pRet, pEntry->m_String, maxLen-1);
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static PropEntry* _FindProp(char *pName)
{
	PropEntry *pCur;

    for(pCur=(PropEntry*)g_pServerMgr->m_pCurProps; pCur; pCur=pCur->m_pNext)
	{
        if(strcmp(pCur->m_Name, pName) == 0)
			return pCur;
	}

    return NULL;
}

static DRESULT si_GetPropVector(char *pPropName, DVector *pRet)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry && (pEntry->m_Type == PT_VECTOR || pEntry->m_Type == PT_COLOR))
{
        VEC_COPY(*pRet, PROP_VEC(pEntry));
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static DRESULT si_GetPropReal(char *pPropName, float *pRet)
{
    PropEntry *pEntry;
    float *pValue;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_REAL)
	{
        pValue = (float*)pEntry->m_String;
        *pRet = *pValue;
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static DRESULT si_GetPropFlags(char *pPropName, DDWORD *pRet)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_FLAGS)
	{
        *pRet = (DDWORD)PROP_FLOAT(pEntry);
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static DRESULT si_GetPropBool(char *pPropName, DBOOL *pRet)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_BOOL)
	{
        *pRet = PROP_BOOL(pEntry);
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static DRESULT si_GetPropLongInt(char *pPropName, long *pRet)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_LONGINT)
	{
        *pRet = (long)PROP_FLOAT(pEntry);
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static DRESULT si_GetPropRotation(char *pPropName, DRotation *pRet)
{
    PropEntry *pEntry;
    float x, y, z;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_ROTATION)
	{
        x = PROP_VEC(pEntry).x;
        y = PROP_VEC(pEntry).y;
        z = PROP_VEC(pEntry).z;
        ic_SetupEuler(pRet, x, y, z);
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static DRESULT si_GetPropRotationEuler(char *pPropName, DVector *pAngles)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry && pEntry->m_Type == PT_ROTATION)
	{
        VEC_COPY(*pAngles, PROP_VEC(pEntry));
		return LT_OK;
	}

    return DE_NOTFOUND;
}

static void _SetNumProp(GenericProp *pProp, float val);

static DRESULT si_GetPropGeneric(char *pPropName, GenericProp *pProp)
{
    PropEntry *pEntry;
    DVector *pVec;
    DRotation rot;

    pEntry = _FindProp(pPropName);
    if(!pEntry)
        return DE_NOTFOUND;

    VEC_INIT(pProp->m_Vec);
    ROT_INIT(pProp->m_Rotation);
    pProp->m_String[0] = 0;
    pProp->m_Long = 0;
    pProp->m_Float = 0.0f;
    pProp->m_Bool = FALSE;

    switch(pEntry->m_Type)
	{
		case PT_STRING:
		{
            _SetNumProp(pProp, (float)atof(pEntry->m_String));
            sscanf(pEntry->m_String, "%f %f %f", &pProp->m_Vec.x, &pProp->m_Vec.y, &pProp->m_Vec.z);
            if(du_UpperStrcmp(pEntry->m_String, "true"))
                _SetNumProp(pProp, 1.0f);
            else if(du_UpperStrcmp(pEntry->m_String, "false"))
                _SetNumProp(pProp, 0.0f);

            strncpy(pProp->m_String, pEntry->m_String, MAX_GP_STRING_LEN);
		}
        break;

		case PT_VECTOR:
		case PT_COLOR:
		{
            pVec = (DVector*)&PROP_VEC(pEntry);
            sprintf(pProp->m_String, "%f %f %f", pVec->x, pVec->y, pVec->z);
            pProp->m_Vec = *pVec;
            pProp->m_Color = *pVec;
		}
        break;

		case PT_REAL:
		case PT_FLAGS:
		case PT_LONGINT:
		{
            // OURS: Client /O2 native pushes the value dword raw (mov eax,[pEntry+0x58]; push eax); plain *(float*) deref matches, the PROP_FLOAT macro does not.
            _SetNumProp(pProp, *(float*)pEntry->m_String);
        }
        break;

        case PT_BOOL:
        {
            _SetNumProp(pProp, (float)PROP_BOOL(pEntry));
        }
        break;

        case PT_ROTATION:
        {
            ROT_COPY(rot, *(DRotation*)pEntry->m_String);
            VEC_COPY(pProp->m_Vec, rot.m_Vec);
            ic_SetupEuler(&pProp->m_Rotation, pProp->m_Vec.x, pProp->m_Vec.y, pProp->m_Vec.z);
        }
        break;

        default:
        {
            return DE_NOTFOUND;
        }
    }

			return LT_OK;
		}

static void _SetNumProp(GenericProp *pProp, float val)
		{
	sprintf(pProp->m_String, "%f", val);
    pProp->m_Float = val;
    pProp->m_Long = (long)val;
    pProp->m_Bool = (DBOOL)val;
}

static DRESULT si_DoesPropExist(char *pPropName, int *pPropType)
{
    PropEntry *pEntry;

    pEntry = _FindProp(pPropName);
    if(pEntry)
    {
        *pPropType = pEntry->m_Type;
			return LT_OK;
		}

    return DE_NOTFOUND;
	}

static HOBJECT si_ObjectToHandle(LPBASECLASS pObject)
{
    if(!pObject)
        return NULL;

	return pObject->m_hObject;
}

static LPBASECLASS si_HandleToObject(HOBJECT hObject)
{
    if(!hObject)
        return NULL;

	return hObject->sd->m_pObject;
}

static LPBASECLASS si_CreateObject(HCLASS hClass, ObjectCreateStruct *pStruct)
{
    CClassData *pClassData;
    LPBASECLASS pObject;
    HOBJECT hObj;

    pClassData = (CClassData*)hClass;
    pObject = sm_AllocateObjectOfClass(g_pServerMgr, pClassData->m_pClass);
    pClassData->m_pClass->m_EngineMessageFn(pObject, MID_PRECREATE, pStruct, 0.0f);
    if(sm_AddObjectToWorld(g_pServerMgr, pObject, pClassData->m_pClass, pStruct, 0xFFFF, 0.0f, &hObj) == LT_OK)
        return pObject;

    sm_DeleteObjectOfClass(g_pServerMgr, pClassData->m_pClass, pObject);
    return NULL;
}

static LPBASECLASS si_CreateObjectProps(HCLASS hClass, ObjectCreateStruct *pStruct, char *pszProps)
{
    CClassData *pClassData;
    LPBASECLASS pObject;
    ConParse parse;
    PropEntry *pEntry, *pNext;
    HOBJECT hObj;
    int i, totalLen;

    pClassData = (CClassData*)hClass;
    pObject = sm_AllocateObjectOfClass(g_pServerMgr, pClassData->m_pClass);

    // Make the property list.
    g_pServerMgr->m_pCurProps = NULL;
    if(pszProps)
{
        parse.Init(pszProps);
        while(parse.Parse())
	{
            if(parse.m_nArgs <= 0)
				continue;

            pEntry = (PropEntry*)sb_Allocate(&g_pServerMgr->m_Bank3C0);
            pEntry->m_Type = PT_STRING;
            pEntry->m_Name[0] = 0;
            pEntry->m_String[0] = 0;
            strncpy(pEntry->m_Name, parse.m_Args[0], sizeof(pEntry->m_Name)-1);
            pEntry->m_Name[sizeof(pEntry->m_Name)-1] = 0;

            totalLen = 0;
            for(i=1; i < parse.m_nArgs; i++)
			{
                totalLen += strlen(parse.m_Args[i]);
                if(totalLen > 100)
					break;

                if(i != 1)
                    strcat(pEntry->m_String, " ");

                strcat(pEntry->m_String, parse.m_Args[i]);
			}

            pEntry->m_pNext = (PropEntry*)g_pServerMgr->m_pCurProps;
            g_pServerMgr->m_pCurProps = pEntry;
		}
	}

    pClassData->m_pClass->m_EngineMessageFn(pObject, MID_PRECREATE, pStruct, PRECREATE_STRINGPROP);

	// Free the property list.
    pEntry = (PropEntry*)g_pServerMgr->m_pCurProps;
    while(pEntry)
	{
        pNext = pEntry->m_pNext;
        sb_Free(&g_pServerMgr->m_Bank3C0, pEntry);
        pEntry = pNext;
	}
    g_pServerMgr->m_pCurProps = NULL;

    if(sm_AddObjectToWorld(g_pServerMgr, pObject, pClassData->m_pClass, pStruct, 0xFFFF, PRECREATE_STRINGPROP, &hObj) == LT_OK)
        return pObject;

    sm_DeleteObjectOfClass(g_pServerMgr, pClassData->m_pClass, pObject);
    return NULL;
}

static void si_RemoveObject(HOBJECT hObject)
{
    if(hObject)
        AddObjectToRemoveList(g_pServerMgr, hObject);
}

static float si_GetTime()
{
	return g_pServerMgr->m_GameTime;
}

static float si_GetFrameTime()
{
	return g_pServerMgr->m_FrameTime;
}

static DDWORD si_GetServerFlags()
{
    DDWORD flags;

    flags = g_pServerMgr->m_ServerFlags | ((g_pServerMgr->m_InternalFlags & SIFLAG_PLAYINGDEMO) ? SS_DEMOPLAYBACK : 0);

    if(g_pServerMgr->m_InternalFlags & SIFLAG_CACHING)
		flags |= SS_CACHING;

	return flags;
}

static DDWORD si_SetServerFlags(DDWORD flags)
{
    g_pServerMgr->m_ServerFlags = flags & SS_PAUSED;
	return g_pServerMgr->m_ServerFlags;
}

static DRESULT si_CacheFile(DDWORD fileType, char *pFilename)
{
	return sm_CacheFile(g_pServerMgr, fileType, pFilename);
}

static DRESULT si_GetNextPoly(HPOLY *hPoly)
{
    SIMainWorld *pWorld;
    DDWORD iWorld, iPoly;

    if(!hPoly)
        RETURN_ERROR(1, ServerDE::GetNextPoly, DE_INVALIDPARAMS);

    pWorld = SIWORLD(g_pServerMgr->m_pWorld);
    if(!pWorld)
        RETURN_ERROR(1, ServerDE::GetNextPoly, LT_NOTINITIALIZED);

    if(*hPoly == INVALID_HPOLY)
	{
        *hPoly = 0xFFFF0000;
		return LT_OK;
	}

    iWorld = *hPoly >> 16;
	iPoly = (*hPoly & 0xFFFF) + 1;
    if(iWorld == 0xFFFF)
	{
        if(iPoly >= pWorld->m_pWorldBsp->m_nPolies)
        {
            iWorld = 0;
            iPoly = 0;
	}
}
    else
{
        if(iPoly >= SIBSP(pWorld->m_WorldModels[iWorld]->m_pOriginalBsp)->m_nPolies)
	{
		iWorld++;
		iPoly = 0;
	}
    }

    if(iWorld != 0xFFFF && iWorld >= pWorld->m_nWorldModels)
        return DE_FINISHED;

	*hPoly = (iWorld << 16) | (iPoly & 0xFFFF);
	return LT_OK;
}

static int si_IntRandom(int min, int max)
{
    return (rand() % (max - min + 1)) + min;
}

static float si_RandomScale(float scale)
{
    return ((float)rand() / RAND_MAX) * scale;
}

static void si_BPrint(char *pMsg, ...)
{
    char msg[500];
	va_list marker;

	va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
	va_end(marker);

	BPrint(msg);
}

static void si_CPrint(char *pMsg, ...)
{
	char msg[500];
	va_list marker;

	va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
	va_end(marker);

    dsi_PrintToConsole(msg);
}

static DRESULT si_GetSkyDef(SkyDef *pDef)
{
	memcpy(pDef, &g_pServerMgr->m_SkyDef, sizeof(SkyDef));
	return LT_OK;
}

static DRESULT si_SetSkyDef(SkyDef *pDef)
{
	memcpy(&g_pServerMgr->m_SkyDef, pDef, sizeof(SkyDef));
	sm_SetSendSkyDef(g_pServerMgr);
	return LT_OK;
}

static DRESULT si_AddObjectToSky(HOBJECT hObj, DDWORD index)
{
    if(!hObj)
        RETURN_ERROR_PARAM(1, ServerDE::AddObjectToSky, DE_ERROR, "object is NULL");

    if(index >= MAX_SKYOBJECTS)
        RETURN_ERROR_PARAM(1, ServerDE::AddObjectToSky, DE_ERROR, "invalid index");

    if(!(hObj->m_InternalFlags & IFLAG_INSKY))
	{
	hObj->m_InternalFlags |= IFLAG_INSKY;
	g_pServerMgr->m_SkyObjects[index] = hObj->m_ObjectID;
	sm_SetSendSkyDef(g_pServerMgr);
    }

	return LT_OK;
}

static DRESULT si_RemoveObjectFromSky(HOBJECT hObj)
{
    if(!hObj)
        RETURN_ERROR_PARAM(1, ServerDE::RemoveObjectFromSky, DE_ERROR, "object is NULL");

	return sm_RemoveObjectFromSky(g_pServerMgr, hObj);
}


// ---------------------------------------------------------------------------------------------
// Strings.
// ---------------------------------------------------------------------------------------------

static HSTRING si_FormatString(int messageCode, ...)
{
    va_list marker;
    BYTE *pBuffer;
    HSTRING hString;
    int len;

    if(g_pServerMgr->m_ClassMgr.m_hServerResourceModule)
	{
		va_start(marker, messageCode);
        pBuffer = str_FormatString(g_pServerMgr->m_ClassMgr.m_hServerResourceModule, messageCode, &marker, &len);
        va_end(marker);

        if(pBuffer)
        {
            hString = str_CreateString(pBuffer);
			str_FreeStringBuffer(pBuffer);
            return hString;
        }
}

    return NULL;
}

static HSTRING si_CopyString(HSTRING hString)
{
	return str_CopyString(hString);
}

static HSTRING si_CreateString(char *pString)
{
	return str_CreateStringAnsi(pString);
}

static DBOOL si_CompareStrings(HSTRING hString1, HSTRING hString2)
{
	return str_CompareStrings(hString1, hString2);
}

static DBOOL si_CompareStringsUpper(HSTRING hString1, HSTRING hString2)
	{
	return str_CompareStringsUpper(hString1, hString2);
}

static char* si_GetStringData(HSTRING hString)
{
	return str_GetStringData(hString);
}


// ---------------------------------------------------------------------------------------------
// Clients.
// ---------------------------------------------------------------------------------------------

static DRESULT si_AttachClient(HCLIENT hParent, HCLIENT hChild)
{
    if(hParent && hChild)
	return sm_AttachClient(g_pServerMgr, (Client*)hParent, (Client*)hChild);

    RETURN_ERROR(1, ServerDE::AttachClient, DE_INVALIDPARAMS);
}

static DRESULT si_DetachClient(HCLIENT hClient)
{
    if(!hClient)
        RETURN_ERROR(1, ServerDE::DetachClient, DE_INVALIDPARAMS);

    return sm_DetachClient(g_pServerMgr, (Client*)hClient);
}

static HCLIENT si_GetNextClient(HCLIENT hPrev)
{
    DLink *pLink;

    if(hPrev)
    {
        pLink = ((Client*)hPrev)->m_Link.m_pNext;
        if(pLink == &g_pServerMgr->m_Clients.m_Head)
            return NULL;

        return (HCLIENT)pLink->m_pData;
	}
	else
	{
        if(g_pServerMgr->m_Clients.m_nElements == 0)
            return NULL;

		return (HCLIENT)g_pServerMgr->m_Clients.m_Head.m_pNext->m_pData;
	}
}

static HCLIENTREF si_GetNextClientRef(HCLIENTREF hRef)
{
    DLink *pLink;

    pLink = hRef ? &((SIClientRef*)hRef)->m_Link : &g_pServerMgr->m_ClientReferences.m_Head;
    pLink = pLink->m_pNext;
    if(pLink == &g_pServerMgr->m_ClientReferences.m_Head)
        return NULL;

    return (HCLIENTREF)pLink->m_pData;
	}

// Seed form (serverde_impl.cpp si_GetClientRefInfoFlags): CFLAG_LOCAL test selects CIF_LOCAL.
// Native evidence: Server.dll 0x242be and Client.exe 0x51f10 both EXACT with DDWORD m_ClientFlags.
static DDWORD si_GetClientRefInfoFlags(HCLIENTREF hClient)
{
    if(!hClient)
        return 0;

    if(((SIClientRef*)hClient)->m_ClientFlags & CFLAG_LOCAL)
        return CIF_LOCAL;
    else
        return 0;
}

static DBOOL si_GetClientRefName(HCLIENTREF hClient, char *pName, int maxLen)
{
    if(!hClient)
    {
        pName[0] = 0;
        return FALSE;
}

    strncpy(pName, ((SIClientRef*)hClient)->m_ClientName, maxLen-1);
    return TRUE;
	}

static HOBJECT si_GetClientRefObject(HCLIENTREF hClient)
{
    if(!hClient)
        return NULL;

    return sm_FindObject(g_pServerMgr, ((SIClientRef*)hClient)->m_ObjectID);
}

static DDWORD si_GetClientID(HCLIENT hClient)
{
    if(!hClient)
        return (DDWORD)-1;

	return ((Client*)hClient)->m_ClientID;
}

static DBOOL si_GetClientName(HCLIENT hClient, char *pName, int maxLen)
{
    if(!hClient)
        return FALSE;

    strncpy(pName, ((Client*)hClient)->m_Name, maxLen-1);
    return TRUE;
}

static void si_SetClientInfoFlags(HCLIENT hClient, DDWORD dwClientFlags)
{
    Client *pClient;

    pClient = (Client*)hClient;
    if(!pClient)
		return;

    pClient->m_ClientFlags &= ~CFLAG_CLIENTINFOMASK;
    if(dwClientFlags & CIF_FULLRES)
        pClient->m_ClientFlags |= CIF_FULLRES;

    if(dwClientFlags & CIF_SENDCOBJROTATION)
        pClient->m_ClientFlags |= CIF_SENDCOBJROTATION;

    if(dwClientFlags & CIF_FORCENEXTUPDATE)
        pClient->m_ClientFlags |= CIF_FORCENEXTUPDATE;
}

static DDWORD si_GetClientInfoFlags(HCLIENT hClient)
{
    Client *pClient;
    DDWORD flags;

    pClient = (Client*)hClient;
    if(!pClient)
        return 0;

    flags = 0;
    if(pClient->m_ClientFlags & CFLAG_LOCAL)
        flags |= CIF_LOCAL;

    if(pClient->m_ClientFlags & CFLAG_VIRTUAL)
			flags |= CIF_PLAYBACK;

    if(pClient->m_ClientFlags & CIF_FULLRES)
			flags |= CIF_FULLRES;

    if(pClient->m_ClientFlags & CIF_SENDCOBJROTATION)
			flags |= CIF_SENDCOBJROTATION;

    if(pClient->m_ClientFlags & CIF_FORCENEXTUPDATE)
			flags |= CIF_FORCENEXTUPDATE;

	return flags;
}

static void si_SetClientUserData(HCLIENT hClient, void *pData)
{
    if(hClient)
        ((SIClient*)hClient)->m_pUserData = pData;
}

static void* si_GetClientUserData(HCLIENT hClient)
{
    if(!hClient)
        return NULL;

    return ((SIClient*)hClient)->m_pUserData;
}

static void si_KickClient(HCLIENT hClient)
{
    if(hClient)
        sm_RemoveClient(g_pServerMgr, (Client*)hClient);
}

static DRESULT si_SetClientViewPos(HCLIENT hClient, DVector *pPos)
{
    if(!hClient)
        RETURN_ERROR(0, SetClientViewPos, DE_INVALIDPARAMS);

    VEC_COPY(((Client*)hClient)->m_ViewPos, *pPos);
	return LT_OK;
}

static void si_RunGameConString(char *pString)
{
	cc_HandleCommand(&g_pServerMgr->m_ConsoleState, pString);
}

static void si_SetGameConVar(char *pName, char *pVal)
{
	cc_SetConsoleVariable(&g_pServerMgr->m_ConsoleState, pName, pVal);
}

static HCONVAR si_GetGameConVar(char *pName)
{
	return (HCONVAR)cc_FindConsoleVar(&g_pServerMgr->m_ConsoleState, pName);
}

static float si_GetVarValueFloat(HCONVAR hVar)
{
    if(!hVar)
        return 0.0f;

    return ((DECommandVar*)hVar)->floatVal;
}

static char* si_GetVarValueString(HCONVAR hVar)
{
    if(!hVar)
        return NULL;

    return ((DECommandVar*)hVar)->pStringVal;
	}

static DBOOL si_IsCommandOn(HCLIENT hClient, int command)
{
    Client *pClient;

    pClient = (Client*)hClient;
    if(pClient && command < 255)
	return pClient->m_Commands[pClient->m_iCurCommands][command];

    return FALSE;
}


// ---------------------------------------------------------------------------------------------
// Physics, math, sounds.
// ---------------------------------------------------------------------------------------------

static DRESULT si_GetLastCollision(CollisionInfo *pInfo)
{
    if(!pInfo)
        RETURN_ERROR(1, ServerDE::GetLastCollision, DE_INVALIDPARAMS);

    if(!g_pServerMgr->m_pCollisionInfo)
        return DE_ERROR;

    PLANE_COPY(pInfo->m_Plane, g_pServerMgr->m_pCollisionInfo->m_Plane);
	pInfo->m_hObject = g_pServerMgr->m_pCollisionInfo->m_hObject;
	pInfo->m_hPoly = g_pServerMgr->m_pCollisionInfo->m_hPoly;
    VEC_COPY(pInfo->m_vStopVel, g_pServerMgr->m_pCollisionInfo->m_vStopVel);
	return LT_OK;
}

static void si_SetupRotationAroundPoint(DMatrix *pMat, DRotation *pRot, DVector *pPoint)
{
    DMatrix mTranslation, mTemp, mRotation, mBackTranslation;

    ic_SetupTranslationMatrix(&mTranslation, pPoint);
    ic_SetupRotationMatrix(&mRotation, pRot);
    MatMul(&mTemp, &mTranslation, &mRotation);
    MatMul(pMat, &mTemp, &mBackTranslation);
}

static DRESULT si_PlaySound(PlaySoundInfo *pPlaySoundInfo)
{
    return g_pServerMgr->AddSound(pPlaySoundInfo) ? LT_OK : LT_ERROR;
}

static DRESULT si_GetSoundDuration(HSOUNDDE hSound, DFLOAT *fDuration)
{
	CSoundTrack *pSoundTrack;
    float duration;

	pSoundTrack = (CSoundTrack*)hSound;
    if(pSoundTrack && pSoundTrack->m_pSoundData)
{
        duration = pSoundTrack->m_fDuration;
        *fDuration = duration;
	return LT_OK;
}

    RETURN_ERROR(1, ServerDE::GetSoundDuration, DE_INVALIDPARAMS);
}

static DRESULT si_IsSoundDone(HSOUNDDE hSound, DBOOL *bDone)
{
	CSoundTrack *pSoundTrack;

	pSoundTrack = (CSoundTrack*)hSound;
    if(!pSoundTrack)
        RETURN_ERROR(1, ServerDE::GetSoundDuration, DE_INVALIDPARAMS);

    *bDone = pSoundTrack->IsDone();
    return LT_OK;
	}

static DRESULT si_KillSound(HSOUNDDE hSound)
{
	CSoundTrack *pSoundTrack;

	pSoundTrack = (CSoundTrack*)hSound;
    if(pSoundTrack->m_dwFlags & PLAYSOUND_GETHANDLE)
    {
	pSoundTrack->m_fTimeLeft = 0.0f;
        pSoundTrack->m_bRemove = TRUE;
}

    return LT_OK;
}


// ---------------------------------------------------------------------------------------------
// Links and attachments.
// ---------------------------------------------------------------------------------------------

static DRESULT si_CreateInterObjectLink(HOBJECT hOwner, HOBJECT hLinked)
{
    if(hOwner && hLinked)
	return CreateInterLink(g_pServerMgr, hOwner, hLinked, LINKTYPE_INTERLINK);

    RETURN_ERROR(1, ServerDE::CreateInterObjectLink, DE_INVALIDPARAMS);
}

static void si_BreakInterObjectLink(HOBJECT hOwner, HOBJECT hLinked)
{
    if(hOwner && hLinked)
        DisconnectLinks(g_pServerMgr, hOwner, hLinked);
}

static DRESULT si_CreateAttachment(HOBJECT hParent, HOBJECT hChild, char *pNodeName, DVector *pOffset,
    DRotation *pRotationOffset, HATTACHMENT *pAttachment)
{
    DDWORD iNode;
    Attachment *pAttach;
    DRESULT dResult;

    if(!hParent || !hChild)
        RETURN_ERROR(1, ServerDE::CreateAttachment, DE_INVALIDPARAMS);

    iNode = (DDWORD)-1;
    if(hParent->m_ObjectType == OT_MODEL && pNodeName)
    {
        if(!ic_FindModelNode(SIMODEL(hParent)->m_pModel, pNodeName, &iNode))
            RETURN_ERROR(1, ServerDE::CreateAttachment, DE_NODENOTFOUND);
    }

    dResult = om_CreateAttachment(&g_pServerMgr->m_ObjectMgr, hParent, hChild->m_ObjectID, iNode,
        pOffset, pRotationOffset, &pAttach);
    if(dResult != LT_OK)
        return dResult;

	SetObjectChangeFlags(g_pServerMgr, hParent, CF_ATTACHMENTS);
    if(pAttachment)
        *pAttachment = (HATTACHMENT)pAttach;

    return LT_OK;
}

static DRESULT si_RemoveAttachment(HATTACHMENT hAttachment)
{
    Attachment *pAttach;
    DObject *pParent;

    pAttach = (Attachment*)hAttachment;
    if(!pAttach)
        RETURN_ERROR(1, ServerDE::RemoveAttachment, DE_INVALIDPARAMS);

    pParent = sm_FindObject(g_pServerMgr, pAttach->m_nParentID);
    if(!pParent)
        RETURN_ERROR(1, ServerDE::RemoveAttachment, DE_ERROR);

    if(om_RemoveAttachment(&g_pServerMgr->m_ObjectMgr, pParent, pAttach) == LT_OK)
	{
		SetObjectChangeFlags(g_pServerMgr, pParent, CF_ATTACHMENTS);
        return LT_OK;
    }

    RETURN_ERROR(1, ServerDE::RemoveAttachment, DE_NOTFOUND);
}

static DRESULT si_FindAttachment(HOBJECT hParent, HOBJECT hChild, HATTACHMENT *hAttachment)
{
    Attachment *pCur;

    if(hParent && hChild && hAttachment)
    {
        *hAttachment = NULL;
        for(pCur=hParent->m_Attachments; pCur; pCur=pCur->m_pNext)
        {
            if(sm_FindObject(g_pServerMgr, pCur->m_nChildID) == hChild)
            {
                *hAttachment = (HATTACHMENT)pCur;
                return LT_OK;
            }
        }

        return DE_NOTFOUND;
    }

    RETURN_ERROR(1, ServerDE::FindAttachment, DE_INVALIDPARAMS);
}

static DRESULT si_GetAttachedModelNodeTransform(HATTACHMENT hAttachment, char *pChildNodeName, DVector *pPos,
    DRotation *pRot)
{
    Attachment *pAttach;
    DObject *pParent, *pChild;
    Model_t *pModel;
    AnimTracker *pTracker;
    DDWORD iNode;
    // OURS: names; child node result lifetime and constructor order follow Shogo debug.
    DVector nodePos;
    DRotation nodeRot;
    DVector right, up, forward;
    DMatrix mParent, mOffset, mNode, mTemp;

    pAttach = (Attachment*)hAttachment;
    if(!pAttach)
        return DE_ERROR;

    pParent = sm_FindObject(g_pServerMgr, pAttach->m_nParentID);
    if(!pParent)
        return DE_ERROR;

    pChild = sm_FindObject(g_pServerMgr, pAttach->m_nChildID);
    if(!pChild)
        return DE_ERROR;

    pTracker = &ToModel(pChild)->m_AnimTracker;
    pModel = pTracker->m_pModel;
    if(!pTracker->m_pCurAnim)
        return DE_ERROR;

    if(!ic_FindModelNode(pModel, pChildNodeName, &iNode))
        return DE_ERROR;

    // The attachment point on the parent.
    if(pParent->m_ObjectType == OT_MODEL)
    {
        AnimTracker *pParentTracker = &ToModel(pParent)->m_AnimTracker;
        if(!pParentTracker->m_pCurAnim)
            return DE_ERROR;

        ic_SetupModelNodeTransform(ToModel(pParent), pAttach->m_iSocket, pPos, pRot);
    }
    else
    {
        VEC_INIT(*pPos);
        ROT_INIT(*pRot);
    }

    quat_GetVectors((float*)&pParent->m_Rotation, (float*)&right, (float*)&up, (float*)&forward);
    VEC_ADDSCALED(*pPos, *pPos, right, pAttach->m_OffsetPos.x);
    VEC_ADDSCALED(*pPos, *pPos, up, pAttach->m_OffsetPos.y);
    VEC_ADDSCALED(*pPos, *pPos, forward, pAttach->m_OffsetPos.z);

    quat_ConvertToMatrix((float*)pRot, mParent.m);
    quat_ConvertToMatrix((float*)&pAttach->m_OffsetRot, mOffset.m);
    MatMul(&mTemp, &mOffset, &mParent);
    quat_ConvertFromMatrix((float*)pRot, mTemp.m);

    // Back out the child's node.
    ic_SetupModelNodeTransform2(ToModel(pChild), NULL, NULL, &pParent->m_Scale, iNode, &mNode);
    ic_SetupTranslationFromMatrix(&nodePos, &mNode);
    ic_SetupRotationFromMatrix(&nodeRot, &mNode);

    quat_GetVectors((float*)pRot, (float*)&right, (float*)&up, (float*)&forward);
    // OURS: sequential composition follows Shogo 2.2 debug 0x54d55+0x376..0x40f.
    VEC_ADDSCALED(*pPos, *pPos, right, nodePos.x);
    VEC_ADDSCALED(*pPos, *pPos, up, nodePos.y);
    VEC_ADDSCALED(*pPos, *pPos, forward, nodePos.z);

    quat_ConvertToMatrix((float*)&nodeRot, mOffset.m);
    MatMul(&mParent, &mOffset, &mTemp);
    quat_ConvertFromMatrix((float*)pRot, mParent.m);
    return LT_OK;
}


// ---------------------------------------------------------------------------------------------
// Object state.
// ---------------------------------------------------------------------------------------------

static DBOOL si_GetObjectColor(HOBJECT hObject, float *r, float *g, float *b, float *a)
{
    if(!hObject)
        return FALSE;

    if(r)
        *r = (float)hObject->m_ColorR / 255.0f;

    if(g)
        *g = (float)hObject->m_ColorG / 255.0f;

    if(b)
        *b = (float)hObject->m_ColorB / 255.0f;

    if(a)
        *a = (float)hObject->m_ColorA / 255.0f;

    return TRUE;
}

static void si_SetColorInfoChangeFlag(DObject *pObj);

static DBOOL si_SetObjectColor(HOBJECT hObject, float r, float g, float b, float a)
{
    DBYTE color[4];

    if(!hObject)
        return FALSE;

    color[0] = (DBYTE)(r * 255.0f);
    color[1] = (DBYTE)(g * 255.0f);
    color[2] = (DBYTE)(b * 255.0f);
    color[3] = (DBYTE)(a * 255.0f);
    if(hObject->m_ColorR != color[0] || hObject->m_ColorG != color[1] || hObject->m_ColorB != color[2] || hObject->m_ColorA != color[3])
    {
        hObject->m_ColorR = color[0];
        hObject->m_ColorG = color[1];
        hObject->m_ColorB = color[2];
        hObject->m_ColorA = color[3];
        si_SetColorInfoChangeFlag(hObject);
    }

    return TRUE;
}

static void si_SetColorInfoChangeFlag(DObject *pObj)
{
    SetObjectChangeFlags(g_pServerMgr, pObj, CF_RENDERINFO);
}

static DDWORD si_GetObjectUserFlags(HOBJECT hObj)
{
    if(!hObj)
		return 0;

	return hObj->m_UserFlags;
}

static DRESULT si_SetObjectUserFlags(HOBJECT hObj, DDWORD flags)
{
    if(!hObj)
        RETURN_ERROR(1, ServerDE::SetObjectUserFlags, DE_ERROR);

    if(hObj->m_UserFlags != flags)
	{
		hObj->m_UserFlags = flags;
		SetObjectChangeFlags(g_pServerMgr, hObj, CF_FLAGS);
	}

	return LT_OK;
}

static HOBJECT si_GetNextObject(HOBJECT hObj)
{
    DLink *pLink;
    DObject *pObj;

    if(hObj)
	{
		pLink = &hObj->sd->m_ListNode;
		pLink = pLink->m_pNext;
        if(pLink == &g_pServerMgr->m_Objects.m_Head)
            return NULL;
	}
	else
	{
		pLink = g_pServerMgr->m_Objects.m_Head.m_pNext;
        if(pLink == &g_pServerMgr->m_Objects.m_Head)
            return NULL;
	}

    pObj = (DObject*)pLink->m_pData;
    if(pObj->m_InternalFlags & IFLAG_INACTIVE_MASK)
        return NULL;

		return pObj;
	}

static HOBJECT si_GetNextInactiveObject(HOBJECT hObj)
{
    DLink *pLink;
    DObject *pObj;

    if(hObj)
	{
		pLink = &hObj->sd->m_ListNode;
        pLink = pLink->m_pPrev;
        if(pLink == &g_pServerMgr->m_Objects.m_Head)
            return NULL;
	}
	else
	{
		pLink = g_pServerMgr->m_Objects.m_Head.m_pPrev;
        if(pLink == &g_pServerMgr->m_Objects.m_Head)
            return NULL;
	}

    pObj = (DObject*)pLink->m_pData;
    if(pObj->m_InternalFlags & IFLAG_INACTIVE_MASK)
		return pObj;

    return NULL;
}

static char* si_GetObjectName(HOBJECT hObject)
{
    if(hObject && hObject->sd->m_hName)
        return (char*)hs_GetElementKey(hObject->sd->m_hName, NULL);

    return g_EmptyString;
}

static void si_SetNextUpdate(HOBJECT hObj, DFLOAT nextUpdate)
{
    if(hObj)
	hObj->sd->m_NextUpdate = nextUpdate;
}

static void si_SetDeactivationTime(HOBJECT hObj, DFLOAT fDeactivationTime)
{
    if(!hObj)
		return;

	hObj->sd->m_fDeactivationTime = fDeactivationTime;
	hObj->sd->m_fDeactivateTimer = fDeactivationTime;
    if(hObj->m_InternalFlags & IFLAG_AUTODEACTIVATED)
        sm_SetObjectStateFlags(g_pServerMgr, hObj, hObj->m_InternalFlags & IFLAG_INACTIVE_TICK_MASK);

    if(g_bAutoDeactivate && !IsObjectInBsp(hObj))
    {
        obj_AddNodeObjToBsp(g_pServerMgr->m_pWorld->m_pWorldBsp, hObj, &hObj->m_Pos, hObj->m_Radius);
    }
}

static void si_PingObjects(HOBJECT hObj)
{
    if(hObj)
        sm_PingObjectsFromObject(g_pServerMgr, hObj);
}

static void si_GetObjectPos(HOBJECT hObj, DVector *pos)
{
    if(!hObj)
	{
        VEC_INIT(*pos);
		return;
	}

    VEC_COPY(*pos, hObj->m_Pos);
}

static void si_SetObjectPos(HOBJECT hObj, DVector *pos)
{
    if(hObj)
        FullMoveObject(g_pServerMgr, hObj, pos, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS|MO_TELEPORT);
}

static DDWORD si_GetObjectFlags(HOBJECT hObj)
{
    if(hObj)
        return hObj->m_Flags;

    return 0;
}

static void si_SetObjectFlags(HOBJECT hObj, DDWORD flags)
{
    DDWORD oldFlags;

    if(!hObj || hObj->m_Flags == flags)
		return;

	hObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;
    if((flags ^ hObj->m_Flags) & 0xFFFF)
		SetObjectChangeFlags(g_pServerMgr, hObj, CF_FLAGS);

			oldFlags = hObj->m_Flags;
    hObj->m_Flags = flags;
    if(hObj->HasWorldModel())
    {
        if((oldFlags & FLAG_BOXPHYSICS) && !(flags & FLAG_BOXPHYSICS))
				RetransformWorldModel((WorldModelInstance*)hObj);
}

    sm_UpdateInBspStatus(g_pServerMgr, hObj);
}

static void si_SetObjectState(HOBJECT hObj, int state)
{
    DDWORD flags;

    if(!hObj)
		return;

    switch(state)
	{
        case OBJSTATE_INACTIVE:         flags = IFLAG_INACTIVE; break;
        case OBJSTATE_INACTIVE_TOUCH:   flags = IFLAG_INACTIVE_TOUCH; break;
		case OBJSTATE_AUTODEACTIVATE_NOW:
        {
            if(!g_bAutoDeactivate)
                return;

            flags = IFLAG_AUTODEACTIVATED;
        }
			break;
        default:                        flags = 0; break;
	}

    sm_SetObjectStateFlags(g_pServerMgr, hObj, flags);
}

static int si_GetObjectState(HOBJECT hObj)
{
    if(!hObj)
		return OBJSTATE_INACTIVE;

    if(hObj->m_InternalFlags & IFLAG_INACTIVE)
		return OBJSTATE_INACTIVE;
    else if(hObj->m_InternalFlags & IFLAG_INACTIVE_TOUCH)
		return OBJSTATE_INACTIVE_TOUCH;
	else
		return OBJSTATE_ACTIVE;
}

static DRESULT si_GetObjectRotation(HOBJECT hObj, DRotation *pRotation)
{
    if(!hObj)
	{
        ROT_INIT(*pRotation);
        RETURN_ERROR(1, ServerDE::GetObjectRotation, DE_ERROR);
	}

    ROT_COPY(*pRotation, hObj->m_Rotation);
	return LT_OK;
}

static DRESULT si_DoObjectRotation(HOBJECT hObj, DRotation *pRotation, BOOL bSnap)
{
	MoveState moveState;

    if(!hObj)
        RETURN_ERROR(1, ServerDE::SetObjectRotation, DE_ERROR);

    if(hObj->m_Rotation.m_Vec.x == pRotation->m_Vec.x && hObj->m_Rotation.m_Vec.y == pRotation->m_Vec.y &&
        hObj->m_Rotation.m_Vec.z == pRotation->m_Vec.z && hObj->m_Rotation.m_Spin == pRotation->m_Spin)
	{
        return LT_OK;
	}

    if(hObj->HasWorldModel())
	{
        moveState.SetupBP((WorldBsp*)g_pServerMgr->m_pWorld->m_pWorldBsp, g_pServerMgr->m_pMoveAbstract, hObj);
        RotateWorldModel(&moveState, pRotation);
	}
	else
	{
        ROT_COPY(hObj->m_Rotation, *pRotation);
	}

    SetObjectChangeFlags(g_pServerMgr, hObj, CF_ROTATION | (bSnap ? CF_SNAPROTATION : 0));
	return LT_OK;
}

static DRESULT si_SetObjectRotation(HOBJECT hObj, DRotation *pRotation)
{
    return si_DoObjectRotation(hObj, pRotation, TRUE);
}

static DRESULT si_RotateObject(HOBJECT hObj, DRotation *pRotation)
{
    return si_DoObjectRotation(hObj, pRotation, FALSE);
}

static void si_ScaleObject(HOBJECT hObj, DVector *pNewScale)
{
    VEC_COPY(hObj->m_Scale, *pNewScale);
	SetObjectChangeFlags(g_pServerMgr, hObj, CF_SCALE);
}

static DRESULT si_GetObjectScale(HOBJECT hObj, DVector *pScale)
{
    if(hObj && pScale)
    {
	VEC_COPY(*pScale, hObj->m_Scale);
	return LT_OK;
}

    RETURN_ERROR(1, ServerDE::GetObjectScale, DE_ERROR);
}

static DRESULT si_TeleportObject(HOBJECT hObj, DVector *pNewPos)
{
    if(!hObj)
        RETURN_ERROR(1, ServerDE::TeleportObject, DE_INVALIDPARAMS);

	si_SetObjectPos(hObj, pNewPos);
	return LT_OK;
}

static DBYTE si_GetBlockingPriority(HOBJECT hObj)
{
    if(hObj)
		return hObj->m_BPriority;

		return 0;
}

static DRESULT si_ClipSprite(HOBJECT hObj, HPOLY hPoly)
{
    if(!hObj)
        return DE_ERROR;

	if(hObj->m_ObjectType != OT_SPRITE)
        return DE_ERROR;

    if(((SpriteInstance*)hObj)->m_ClipperPoly != hPoly)
	{
		((SpriteInstance*)hObj)->m_ClipperPoly = hPoly;
		SetObjectChangeFlags(g_pServerMgr, hObj, CF_MODELINFO);
	}

	return LT_OK;
}

static void si_SetBlockingPriority(HOBJECT hObj, DBYTE pri)
{
    if(hObj)
		hObj->m_BPriority = pri;
}

static void si_TiltToPlane(HOBJECT hObj, DVector *pNormal)
{
    DVector right, forward;
    // OURS: object local attested by Shogo debug 0x55c45.
    DObject *pObj = hObj;

    VEC_CROSS(right, *pNormal, pObj->m_Acceleration);
    if(VEC_MAGSQR(right) > 0.001f)
	{
        VEC_NORM(right);
        VEC_CROSS(forward, right, *pNormal);
        VEC_MULSCALAR(pObj->m_Acceleration, forward, VEC_MAG(pObj->m_Acceleration));
	}
}

static void si_GetLightColor(HOBJECT hObj, float *r, float *g, float *b)
{
    if(hObj)
        si_GetObjectColor(hObj, r, g, b, NULL);
}

static void si_SetLightColor(HOBJECT hObj, float r, float g, float b)
{
    if(hObj)
        si_SetObjectColor(hObj, r, g, b, (float)hObj->m_ColorA * (1.0f / 255.0f));
}

static float si_GetLightRadius(HOBJECT hObj)
{
    if(hObj->m_ObjectType == OT_LIGHT)
		return ((DynamicLight*)hObj)->m_LightRadius;

		return 1.0f;
}

static void si_SetLightRadius(HOBJECT hObj, float radius)
{
    if(hObj->m_ObjectType == OT_LIGHT)
	{
		((DynamicLight*)hObj)->m_LightRadius = radius;
		SetObjectChangeFlags(g_pServerMgr, hObj, CF_RENDERINFO);
	}
}


// ---------------------------------------------------------------------------------------------
// Models.
// ---------------------------------------------------------------------------------------------

// OURS: object and tracker locals in the model accessors follow Shogo debug 0x55f5f..0x5629d.
static DRESULT si_GetModelCommandString(HOBJECT hObj, char *pStr, DDWORD maxLen)
{
    DObject *pObj = hObj;
    // OURS: model view; retained model local follows Shogo 2.2 debug + AVP2 ancestry.
    SIModel *pModel;

    if(!pObj || !pStr || pObj->m_ObjectType != OT_MODEL)
        RETURN_ERROR(1, ServerDE::GetModelCommandString, DE_INVALIDPARAMS);

    pModel = (SIModel*)ToModel(pObj)->m_AnimTracker.m_pModel;
    if(!pModel->m_CommandString)
        RETURN_ERROR(1, ServerDE::GetModelCommandString, DE_ERROR);

    strncpy(pStr, pModel->m_CommandString, maxLen);
    return LT_OK;
}

static DRESULT si_SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden)
{
    DRESULT dResult;

    dResult = ic_SetModelNodeHideStatus(hObj, pNodeName, bHidden);
    if(dResult == LT_OK)
        SetObjectChangeFlags(g_pServerMgr, hObj, CF_ATTACHMENTS);

    return dResult;
}

static void si_SetModelAnimation(HOBJECT hObj, HMODELANIM hAnim)
	{
    DObject *pObj = hObj;
    AnimTracker *pTracker;

    if(pObj->m_ObjectType == OT_MODEL)
		{
        pTracker = &ToModel(pObj)->m_AnimTracker;
        if(hAnim != trk_GetCurAnim(pTracker))
        {
            trk_SetCurAnim(pTracker, hAnim, (pObj->m_Flags & FLAG_ANIMTRANSITION) != 0);
		SetObjectChangeFlags(g_pServerMgr, pObj, CF_MODELINFO);
		}
	}
}

static HMODELANIM si_GetModelAnimation(HOBJECT hObj)
{
    DObject *pObj = hObj;
    if(pObj->m_ObjectType == OT_MODEL)
    {
        AnimTracker *pTracker = &ToModel(pObj)->m_AnimTracker;
        return trk_GetCurAnim(pTracker);
    }

    return (HMODELANIM)-1;
}

static DRESULT si_ResetModelAnimation(HOBJECT hObj)
{
    DObject *pObj = hObj;
    if(pObj && pObj->m_ObjectType == OT_MODEL)
	{
        // OURS: tracker local inferred from the Shogo debug build.
        AnimTracker *pTracker = &ToModel(pObj)->m_AnimTracker;
        trk_Reset(pTracker);
		SetObjectChangeFlags(g_pServerMgr, pObj, CF_MODELINFO);
        return LT_OK;
	}

    RETURN_ERROR(1, ServerDE::ResetModelAnimation, DE_ERROR);
	}

static DDWORD si_GetModelPlaybackState(HOBJECT hObj)
{
    DObject *pObj = hObj;
    if(pObj->m_ObjectType == OT_MODEL)
    {
        // OURS: tracker local inferred from the Shogo debug build.
        AnimTracker *pTracker = &ToModel(pObj)->m_AnimTracker;
        if(trk_IsStopped(pTracker))
            return MS_PLAYDONE;
}

    return 0;
	}

static void si_SetModelLooping(HOBJECT hObj, DBOOL bLoop)
{
    DObject *pObj = hObj;
    AnimTracker *pTracker;

    if(pObj->m_ObjectType == OT_MODEL)
{
        pTracker = &ToModel(pObj)->m_AnimTracker;
        if(((pTracker->m_Flags & AT_LOOPING) != 0) != (bLoop != 0))
	{
            trk_SetLooping(pTracker, bLoop);
		SetObjectChangeFlags(g_pServerMgr, pObj, CF_MODELINFO);
			}
		}
	}

static DBOOL si_GetModelLooping(HOBJECT hObj)
{
    DObject *pObj = hObj;
    AnimTracker *pTracker;

    if(pObj->m_ObjectType == OT_MODEL)
    {
        pTracker = &ToModel(pObj)->m_AnimTracker;
        return (pTracker->m_Flags & AT_LOOPING) != 0;
}

    return FALSE;
}

static DBOOL si_GetModelFilenames(HOBJECT hObj, char *pFilename, int fileBufLen, char *pSkinName, int skinBufLen)
{
    if(!hObj)
        return FALSE;

    if(hObj->m_ObjectType != OT_MODEL)
        return FALSE;

    if(hObj->sd->m_pFile)
        strncpy(pFilename, sf_GetUsedFilename(&g_pServerMgr->m_FileMgr, hObj->sd->m_pFile), fileBufLen-1);
    else
        pFilename[0] = 0;

    if(hObj->sd->m_pSkin)
        strncpy(pSkinName, sf_GetUsedFilename(&g_pServerMgr->m_FileMgr, hObj->sd->m_pSkin), skinBufLen-1);
    else
        pSkinName[0] = 0;

    return TRUE;
}

static DRESULT si_SetObjectFilenames(HOBJECT hObj, char *pFilename, char *pSkinName)
	{
    CPacketRef cPacket;
	ObjectCreateStruct theStruct;
    ExtraDataBackup backup;
    SIModel *pOldModel, *pNewModel;
    Attachment *pCur;
    DLink *pLink, *pHead;
    Client *pClient;
    DDWORD iNode;
    DRESULT dResult;

    if(!hObj || (hObj->m_ObjectType != OT_MODEL && hObj->m_ObjectType != OT_SPRITE) || !pFilename)
        RETURN_ERROR(0, SetObjectFilenames, DE_INVALIDPARAMS);

    pOldModel = NULL;
    if(hObj->m_ObjectType == OT_MODEL)
        pOldModel = (SIModel*)ToModel(hObj)->m_AnimTracker.m_pModel;

    cPacket = packet_Get();

    // Reinitialize the object's extra data with the new files.
    memset(&theStruct, 0, sizeof(theStruct));
    // OURS: scale initialization inferred from both builds and the packet write inlining.
    theStruct.m_Scale.Init(1.0f, 1.0f, 1.0f);
    theStruct.m_Rotation.m_Spin = 1.0f;
    strncpy(theStruct.m_Filename, pFilename, MAX_CS_FILENAME_LEN);
    strncpy(theStruct.m_SkinName, pSkinName ? pSkinName : g_EmptyString, MAX_CS_FILENAME_LEN);

    BackupExtraData(hObj, &backup);
    sm_TermExtraData(g_pServerMgr, hObj);
    dResult = sm_InitExtraData(g_pServerMgr, hObj, &theStruct);
    if(dResult != LT_OK)
		{
        RestoreExtraData(hObj, &backup);
        return dResult;
    }

    // Tell the clients that know about the object.
    cPacket->ResetWrite();
    cPacket->WriteWord((D_WORD)hObj->m_ObjectID);
    cPacket->WriteWord((D_WORD)hObj->sd->m_pFile->m_FileID);
    cPacket->WriteWord(hObj->sd->m_pSkin ? (D_WORD)hObj->sd->m_pSkin->m_FileID : (D_WORD)0xFFFF);
    pHead = &g_pServerMgr->m_Clients.m_Head;
    for(pLink=pHead->m_pNext; pLink != pHead; pLink=pLink->m_pNext)
			{
        pClient = (Client*)pLink->m_pData;
        if(pClient->m_ObjInfos[hObj->m_ObjectID].m_ChangeFlags & CF_SENTINFO)
            SendToClient(g_pServerMgr, pClient, SMSG_CHANGEOBJECTFILENAMES, cPacket, FALSE, MESSAGE_GUARANTEED);
    }

    // Move the attachments to the new model's nodes.
    if(pOldModel)
    {
        pNewModel = (SIModel*)ToModel(hObj)->m_AnimTracker.m_pModel;
        for(pCur=hObj->m_Attachments; pCur; pCur=pCur->m_pNext)
        {
            if(pCur->m_iSocket != (DDWORD)-1 && pCur->m_iSocket < pOldModel->m_nNodes)
            {
                if(ic_FindModelNode((Model*)pNewModel, *pOldModel->m_Nodes[pCur->m_iSocket], &iNode))
                    pCur->m_iSocket = iNode;
			}
		}
	}

    return LT_OK;
}

static int si_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)
{
    return cp_Parse(pCommand, pNewCommandPos, argBuffer, argPointers, nArgs);
}


// ---------------------------------------------------------------------------------------------
// Containers.
// ---------------------------------------------------------------------------------------------

static DBOOL si_GetContainerCode(HOBJECT hObj, D_WORD *pCode)
{
    if(!hObj)
        return FALSE;

    if(hObj->m_ObjectType != OT_CONTAINER)
        return FALSE;

    *pCode = ((ContainerInstance*)hObj)->m_ContainerCode;
    return TRUE;
}

static DDWORD si_GetObjectContainers(HOBJECT hObj, HOBJECT *pContainerList, DDWORD *pFlagList, DDWORD maxListSize)
{
    DLink *pCur, *pHead;
    InterLink *pInterLink;
    DDWORD nContainers;

    if(!hObj)
        return 0;

    nContainers = 0;
    pHead = &hObj->sd->m_Links;
    for(pCur=pHead->m_pNext; pCur != pHead; pCur=pCur->m_pNext)
    {
        pInterLink = (InterLink*)pCur->m_pData;
        if(pInterLink->m_Type == LINKTYPE_CONTAINER && hObj != pInterLink->m_pOwner)
        {
            if(nContainers >= maxListSize)
                return nContainers;

            pContainerList[nContainers] = pInterLink->m_pOwner;
            pFlagList[nContainers] = 0;
            nContainers++;
        }
    }

    return nContainers;
}

static DDWORD si_GetContainedObjects(HOBJECT hContainer, HOBJECT *pObjectList, DDWORD *pFlagList, DDWORD maxListSize)
{
    DLink *pCur, *pHead;
    InterLink *pInterLink;
    DDWORD nObjects;

    if(!hContainer)
        return 0;

    nObjects = 0;
    pHead = &hContainer->sd->m_Links;
    for(pCur=pHead->m_pNext; pCur != pHead; pCur=pCur->m_pNext)
    {
        pInterLink = (InterLink*)pCur->m_pData;
        if(pInterLink->m_Type == LINKTYPE_CONTAINER && hContainer == pInterLink->m_pOwner)
        {
            if(nObjects >= maxListSize)
                return nObjects;

            pObjectList[nObjects] = (HOBJECT)pInterLink->m_pOther;
            pFlagList[nObjects] = 0;
            nObjects++;
        }
    }

    return nObjects;
}

static DDWORD _RecurseAndFindContainers(FastNode_t *pNode, DVector *pPoint, HOBJECT *pList, DDWORD maxListSize)
{
    DVector localPt;
    DDWORD nFound;
    DLink *pCur;
    SIContainer *pContainer;
    DObject *pObj;
    float distSqr, radius;

    nFound = 0;
    while(1)
    {
        if(pNode->m_pNode->m_Flags & 3)
            return nFound;

        for(pCur=pNode->m_Objects.m_pNext; pCur != &pNode->m_Objects; pCur=pCur->m_pNext)
        {
            pObj = (DObject*)pCur->m_pData;
            if(!IsServerObject(pObj))
                break;

            if(pObj->m_ObjectType == OT_CONTAINER)
            {
                pContainer = (SIContainer*)pObj;
                if(pContainer->m_pWorldData)
                {
                    distSqr = VEC_DISTSQR(*pPoint, pContainer->m_Object.m_Pos);
                    radius = pContainer->m_pWorldData->m_pOriginalBsp->m_RootNode->m_Radius;
                    // OURS: float conversion inferred from both Client x87 schedules.
                    if(distSqr < (float)(radius*radius))
                    {
                        MatVMul_H(&localPt, &pContainer->m_BackTransform, pPoint);
                        if(!ci_IsPointInsideBSP(pContainer->m_pWorldData->m_pWorldBsp->m_RootNode, &localPt))
                        {
                            pList[nFound] = pObj;
                            nFound++;
                            pObj->m_Flags |= FLAG_INTERNAL2;
                            if(nFound >= maxListSize)
                                return nFound;
                        }
                    }
                }
            }
        }

        pNode = pNode->m_Sides[DIST_TO_PLANE(*pPoint, *pNode->m_pNode->m_pPlane) > 0.0f];
    }
}

static DDWORD si_GetPointContainers(DVector *pPoint, HOBJECT *pList, DDWORD maxListSize)
{
    return _RecurseAndFindContainers(SIWORLD(g_pServerMgr->m_pWorld)->m_pWorldBsp->m_FastRoot, pPoint, pList, maxListSize);
}

static FileEntry* si_GetFileList(char *pDirName)
{
    if(!pDirName)
        return NULL;

	return sf_GetFileList(&g_pServerMgr->m_FileMgr, pDirName);
}
