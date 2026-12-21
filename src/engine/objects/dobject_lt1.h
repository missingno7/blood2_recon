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
    SObjData_t    *sd;                // +0x124 [STRICT] (A) (AVP2: +0x124 too)
};

#endif
