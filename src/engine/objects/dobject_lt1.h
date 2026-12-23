// OURS: shared LT1 DObject declaration extracted intact from servermgr_lt1.h.
// Reconstructed, not original source. See the member evidence and the provenance
// in servermgr_lt1.h. The filename is OURS. Requires bdefs and DLink.
#ifndef __DOBJECT_LT1_H__
#define __DOBJECT_LT1_H__

// ---------------------------------------------------------------------------------------------
// DObject, server view (C:\proj\DE\Shared\de_objects.h in later generations). Only the members
// used by matched server code.
// ---------------------------------------------------------------------------------------------
struct Attachment_t;
struct SObjData_t;
class DObject
	{
public:
    // (A) inline: Blood II 2.1 inlines it as a DBOOL (byte) test in sm_AddObjectToWorld .
    DBOOL       HasWorldModel()     {return m_ObjectType == OT_WORLDMODEL || m_ObjectType == OT_CONTAINER;}

    DLink       m_WTLink;           // +0x00 [sm_ClearAutoDeactivate: m_pNext == &m_WTLink means
                                    //        'not in the world tree'] (ours; AVP2 m_Link60 plays this role)
    DLink       m_NodeLink;         // +0x0c BSP node membership (name ours).
    void        *m_pBspLinks;       // +0x18 (sm_UpdateInBspStatus: NULL = not in the BSP) (ours)
    DLink       m_Link;             // +0x1c ObjectMgr list membership (Jupiter om_CreateObject).
    DDWORD      m_Flags;            // +0x28 (con_DisableWMPhysics: FLAG_BOXPHYSICS) (A) (engine strand)
    DDWORD      m_UserFlags;        // +0x2c (FillPacketFromInfo) (A)
    BYTE        m_ColorR;           // +0x30 (FillPacketFromInfo) (A)
    BYTE        m_ColorG;           // +0x31 (A)
    BYTE        m_ColorB;           // +0x32 (A)
    BYTE        m_ColorA;           // +0x33 (A)
    struct Attachment_t *m_Attachments; // +0x34 (sm_RemoveObjectFromWorld) (A)
    DVector     m_Pos;              // +0x38 (sm_ClearAutoDeactivate) (A)
    DRotation   m_Rotation;         // +0x44 (FillPacketFromInfo) (A)
    DVector     m_Scale;            // +0x54 (FillPacketFromInfo) (A)
    float       m_Radius;           // +0x60 (sm_ClearAutoDeactivate; sm_CreateServerData = 1.0) (A)
    float       m_TestRadiusSqr;    // +0x64 sphere-test radius squared; ordinary objects omit m_Radius padding.
    WORD        m_ObjectID;         // +0x68 (sm_MergeClientChangeLists) (A)
    WORD        m_SerializeID;      // +0x6a (game_serialize.cpp) (A)
    D_WORD      m_WTFrameCode;      // +0x6c (ShouldSendToClients: != the current PVS visit's code) (A)
    char        m_ObjectType;       // +0x6e (sm_AddObjectToWorld) OT_ (A); signed char: movsx index loads (sm_InitExtraData/sm_TermExtraData)
    BYTE        m_BPriority;        // +0x6f (se_InitWorldModel) (A)
    void        *m_pUserData;       // +0x70 [clientde_impl ci_Get/SetObjectUserData] (A)
    DVector     m_Velocity;         // +0x74 (GetPhysicsVector) (A)
    DVector     m_Acceleration;     // +0x80 (GetPhysicsVector, UpdateObject) (A)
    float       m_FrictionCoefficient;  // +0x8c (game_serialize.cpp) (A name; float: Shogo Linux operator<<<float>)
    float       m_Mass;             // +0x90 (game_serialize.cpp) (A name)
    float       m_ForceIgnoreLimitSqr;  // +0x94 (game_serialize.cpp) (A name)
    DObject     *m_pStandingOn;     // +0x98 (MoveObject.cpp DetachObjectStanding) (A)
    struct Node_t *m_pNodeStandingOn; // +0x9c (MoveObject.cpp SetObjectStanding) (A)
    DVector     m_MinBox;           // +0xa0 (MoveObject.cpp SetObjectBoundingBox) (A)
    DVector     m_MaxBox;           // +0xac (MoveObject.cpp SetObjectBoundingBox) (A)
    DVector     m_Dims;             // +0xb8 (game_serialize.cpp, MoveObject.cpp SetupWorldModelDims) (A)
    DLink       m_ObjectsStandingOn; // +0xc4 (MoveObject.cpp DetachObjectsStandingOn) (A)
    DLink       m_StandingOnLink;   // +0xd0 (MoveObject.cpp SetObjectStanding) (A)
    DDWORD      m_InternalFlags;    // +0xdc (sm_ClearAutoDeactivate, sm_ActivateObject) IFLAG_ (A)
#if defined(__OBJECTMGR_IMPL__) || defined(__PREDICT_IMPL__)
    struct ClientPredictionData
    {
        float     m_fMoveAccumulatedTime;
        DVector   m_LastUpdatePosServer;
        DLink     m_MovingLink;
        float     m_fRotAccumulatedTime;
        DRotation m_rLastUpdateRotServer;
        DLink     m_RotatingLink;
    } cd;                         // +0xe0 client prediction state
#else
    BYTE        m_Unk_0E0[0x11c - 0xe0];
#endif
    WORD        m_ClientFlags;      // +0x11c [clientde_impl ci_Get/SetObjectClientFlags] (A)
    BYTE        m_Unk_11E[0x124 - 0x11e];
    SObjData_t    *sd;                // +0x124 (A) (AVP2: +0x124 too)
};

#define IFLAG_OBJECTGOINGAWAY       (1<<0)              // (sm_RemoveObjectFromWorld) (A) name
#define IFLAG_MOVING                (1<<1)              // (MoveObject.cpp) (A)
#define IFLAG_INWORLD               (1<<2)              // (sm_AddObjectToWorld: = 0x44) (A) name
#define IFLAG_APPLYPHYSICS          (1<<6)              // (sm_AddObjectToWorld) (A) name
#define IFLAG_INSKY                 (1<<8)              // (sm_RemoveObjectFromWorld) (A) name
#define IFLAG_AUTODEACTIVATED       (1<<5)              //  (A) name
#define IFLAG_HASCLIENTREF          (1<<7)              // (sm_DestroyServerData) (A) name
#define IFLAG_INACTIVE_TICK_MASK    0x18                //  (A) name

#endif
