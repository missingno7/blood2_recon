// OURS: client-only dependencies of clientmgr_lt1.h. Reconstructed, not original source.
// AVP2 clientmgr.h brings in motion, netmgr, console, object, world, music and sound
// declarations. The LT1 manager embeds these subsystems. Its shell holds the server
// manager by pointer only. Use the actual world definitions for surface registration.
// Header grouping and order inferred. See clientmgr_lt1.h for the member witnesses.
#ifndef CLIENTMGR_CLIENT_DEPS_LT1_H_OURS
#define CLIENTMGR_CLIENT_DEPS_LT1_H_OURS

// Request the complete client methods and embedded objects as in ClientMgr.cpp.
#define __CLIENTSHELL_METHODS__
#define __CLIENTMGR_IMPL__
#include "bdefs.h"
#include "dlink.h"
#include "object_bank.h"
#include "GoodLinkList.h"
#include "dhashtable.h"

#define RECORDTYPE_LTOBJECT     1                       // [STRICT sm_FindObject] (J)
#define RECORDTYPE_SOUNDTRACK   2                       // [TRACK CSoundTrack::Init 0x29038 stores 2] (ours)
#define MAX_ERRORSTRING_LEN     300                     // [STRICT sm_SetupError] (A) name
#define MAX_SKYOBJECTS          30                      // [INIT memset 0x3c] (A) name
#include "de_world_lt1.h"
typedef struct SObjData_t SObjData;
#include "dobject_lt1.h"

// Pointer dependencies of the client shell and manager.
class SMoveAbstract;
class CServerMgr;
class Huffman;

// Intact shared definitions from servermgr_lt1.h. Same provenance tags.
typedef struct DRecord_t
{
    BYTE    m_nRecordType;      // +0x0 [STRICT sm_CreateNewID, sm_FindObject, cm_FindObject] (J,A)
    void    *m_pRecordData;     // +0x4 [STRICT sm_FindObject, cm_FindObject] (J,A)
} DRecord;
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
    BYTE        m_Unk_000[0x44];
    StructBank  m_AttachmentBank;               // +0x44 [shellnet UnpackObjectChange: inline om_RemoveAttachments] (A)
    BYTE        m_Unk_060[0x178 - 0x60];
    DList       m_ObjectLists[NUM_OBJECTTYPES]; // +0x178 [STRICT sm_CacheEasyStuff (OT_MODEL, OT_SPRITE),
                                                //   sm_EndCachingFiles]; ends exactly at CServerMgr+0x760 (A)
} ObjectMgr;
typedef struct FileIDInfo_t
{
    BYTE        m_nChangeFlags;         // +0x0
    WORD        m_wSoundPlaySoundFlags; // +0x2
    BYTE        m_nSoundPriority;       // +0x4
    WORD        m_nSoundOuterRadius;    // +0x6
    BYTE        m_nSoundInnerRadius;    // +0x8
} FileIDInfo;

// ClientMgr.cpp supplies the CMusicMgr and SharedTexture definitions.
#include "../clientde_impl/musicmgr.h"
#include "soundmgr.h"
struct SharedTexture			// (A) name; 0x24 bytes (the shared texture bank: sb_Init(.., 0x24, ..))
{
	DDWORD		m_Unk_00[9];
};

class CMusicMgr : public SMusicMgr {};  // GetMusicMgr()

#endif
