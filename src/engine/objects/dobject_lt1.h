// OURS: shared server view of DObject. Original file name unknown.
// Member names follow AVP2-Reconstructed and Jupiter where supported.
// Reconstructed source, not original Monolith source.
#ifndef __DOBJECT_LT1_H__
#define __DOBJECT_LT1_H__

// ---------------------------------------------------------------------------------------------
// Server object layout.
// ---------------------------------------------------------------------------------------------
struct Attachment_t;
struct SObjData_t;
class DObject
	{
public:
// Name from AVP2-Reconstructed. Blood II tests a byte in sm_AddObjectToWorld.
    DBOOL       HasWorldModel()     {return m_ObjectType == OT_WORLDMODEL || m_ObjectType == OT_CONTAINER;}

    DLink       m_WTLink;           // OURS: self-link marks an object outside the tree.
    DLink       m_NodeLink;         // OURS: BSP node membership.
    void        *m_pBspLinks;       // OURS: null when the object is outside the BSP.
    DLink       m_Link;             // Object manager list membership. Jupiter names this member.
    DDWORD      m_Flags;
    DDWORD      m_UserFlags;
    BYTE        m_ColorR;
    BYTE        m_ColorG;
    BYTE        m_ColorB;
    BYTE        m_ColorA;
    struct Attachment_t *m_Attachments;
    DVector     m_Pos;
    DRotation   m_Rotation;
    DVector     m_Scale;
    float       m_Radius;
    float       m_TestRadiusSqr;    // Squared radius for sphere tests. Ordinary objects omit radius padding.
    WORD        m_ObjectID;
    WORD        m_SerializeID;
    D_WORD      m_WTFrameCode;      // Visit stamp used to avoid sending the same object twice.
    char        m_ObjectType;       // Signed OT_ index.
    BYTE        m_BPriority;
    void        *m_pUserData;
    DVector     m_Velocity;
    DVector     m_Acceleration;
    float       m_FrictionCoefficient;  // AVP2-Reconstructed name. Shogo writes this field as a float.
    float       m_Mass;
    float       m_ForceIgnoreLimitSqr;
    DObject     *m_pStandingOn;
    struct Node_t *m_pNodeStandingOn;
    DVector     m_MinBox;
    DVector     m_MaxBox;
    DVector     m_Dims;
    DLink       m_ObjectsStandingOn;
    DLink       m_StandingOnLink;
    DDWORD      m_InternalFlags;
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
    BYTE        cd[0x11c - 0xe0];
#endif
    WORD        m_ClientFlags;
    BYTE        m_Unk_11E[0x124 - 0x11e];
    SObjData_t    *sd;
};

// DObject::m_InternalFlags. Names and meanings: Jupiter de_objects.h; Shogo's assertions have IFLAG_INACTIVE_MASK.
#define IFLAG_OBJECTGOINGAWAY       (1<<0)
#define IFLAG_MOVING                (1<<1)      // Set while the object moves, so that pushed objects do not push back.
#define IFLAG_INWORLD               (1<<2)      // Set by sm_AddObjectToWorld, cleared by sm_RemoveObjectFromWorld.
#define IFLAG_INACTIVE              (1<<3)      // No physics, no updates and no touch notifies.
#define IFLAG_INACTIVE_TOUCH        (1<<4)      // Inactive, but gets touch notifies.
#define IFLAG_AUTODEACTIVATED       (1<<5)      // Name from AVP2-Reconstructed.
#define IFLAG_APPLYPHYSICS          (1<<6)
#define IFLAG_HASCLIENTREF          (1<<7)
#define IFLAG_INSKY                 (1<<8)

#define IFLAG_INACTIVE_TICK_MASK    0x18       // Name from AVP2-Reconstructed.

#define INVALID_SERIALIZEID         0xFFFF

#endif
