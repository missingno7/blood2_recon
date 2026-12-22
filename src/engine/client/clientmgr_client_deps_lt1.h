// OURS: client-only dependencies of clientmgr_lt1.h. Reconstructed, not original source.
// AVP2 clientmgr.h brings in motion, netmgr, console, object, world, music and sound
// declarations. The LT1 manager embeds these subsystems. Its shell holds the server
// manager by pointer only. Use the actual world definitions for surface registration.
// Header grouping and order inferred. See clientmgr_lt1.h for the member witnesses.
#ifndef ENGINE_CLIENTMGR_CLIENT_DEPS_LT1_H
#define ENGINE_CLIENTMGR_CLIENT_DEPS_LT1_H

// Request the complete client methods and embedded objects as in ClientMgr.cpp.
#define __CLIENTSHELL_METHODS__
#define __CLIENTMGR_IMPL__
#include "bdefs.h"
#include "dlink.h"
#include "object_bank.h"
#include "GoodLinkList.h"
#include "dhashtable.h"

#define RECORDTYPE_LTOBJECT     1                       // (sm_FindObject) (J)
#define RECORDTYPE_SOUND        2                       // a sound or sound track [TRACK CSoundTrack::Init 0x29038 stores 2] (A)
#define MAX_ERRORSTRING_LEN     300                     // (sm_SetupError) (A) name
#define MAX_SKYOBJECTS          30                      // [INIT memset 0x3c] (A) name
#include "de_world_lt1.h"
typedef struct SObjData_t SObjData;
#include "dobject_lt1.h"

// Pointer dependencies of the client shell and manager.
class SMoveAbstract;
class CServerMgr;
class Huffman;

// Intact shared definitions from servermgr_lt1.h. Same provenance tags.
// servermgr_lt1.h also defines DRecord_t. The shared record header changed
// exact Client and Server code despite identical fields.
typedef struct DRecord_t
{
    BYTE    m_nRecordType;      // +0x0 (sm_CreateNewID, sm_FindObject, cm_FindObject) (J,A)
    void    *m_pRecordData;     // +0x4 (sm_FindObject, cm_FindObject) (J,A)
} DRecord;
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
#include "packet.h"
typedef SmartPointer<CPacket> CPacketRef;
#include "netmgr_lt1.h"
class CNetHandler
{
public:
	virtual			~CNetHandler() {}
    virtual BOOL    NewConnectionNotify(CBaseConn *id, BOOL bIsLocal)=0;    // (A) s_net.cpp
    virtual void    DisconnectNotify(CBaseConn *id)=0;                      // (A)
    virtual void    HandleUnknownPacket(CPacket *pPacket, DBYTE senderAddr[4], D_WORD senderPort)=0;  // (S)
};
#include "concommand.h"
typedef struct ObjectMgr_t
{
    DLink       m_InternalLink;
    StructBank  m_ParticleBank, m_LineBank;
    StructBank  m_AttachmentBank;               // +0x44 [shellnet UnpackObjectChange: inline om_RemoveAttachments] (A)
    StructBank  m_ObjectBanks[NUM_OBJECTTYPES];
    DList       m_ObjectLists[NUM_OBJECTTYPES]; // +0x178 [sm_CacheEasyStuff (OT_MODEL, OT_SPRITE),
                                                //   sm_EndCachingFiles]; ends exactly at CServerMgr+0x760 (A)
} ObjectMgr;
// servermgr_lt1.h also defines FileIDInfo_t. Moving this and DRecord into
// one header changes exact manager consumers.
typedef struct FileIDInfo_t
{
    BYTE        m_nChangeFlags;         // +0x0
    WORD        m_wSoundPlaySoundFlags; // +0x2
    BYTE        m_nSoundPriority;       // +0x4
    WORD        m_nSoundOuterRadius;    // +0x6
    BYTE        m_nSoundInnerRadius;    // +0x8
} FileIDInfo;

// ClientMgr.cpp supplies the CMusicMgr and SharedTexture definitions.
#include "musicmgr.h"
#include "soundmgr.h"
// The layout of shared_texture.h; including that header changes effects.cpp Rotate_Init.
// m_pEngineData is a TextureData * (naming the type here changes unrelated functions).
struct SharedTexture			// (A) name; 0x24 bytes (the shared texture bank: sb_Init(.., 0x24, ..))
{
    unsigned long m_Flags;                       // +0x00 ST_ (A) tag bits
    void *m_pEngineData;                         // +0x04 engine buffer
    void *m_pRenderData;                         // +0x08 renderer data
    DLink m_Link;                                // +0x0c
    void *m_pQueues[2];                          // +0x18 renderer queue heads (TextureQ_t, r_shared_texture.h)
    struct FileIdentifier_t *m_pFile;            // +0x20
};

#include "client_music_mgr.h"

#endif
