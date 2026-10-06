// de_objects_lt1.h -- LT1 client-object subclasses used by clientde_impl.cpp (layout draft).
//
// RECONSTRUCTED HEADER DRAFT -- Blood II reconstruction project, lineage-mining pass; NOT original source.
// Class and member names: AVP2-Reconstructed include/de_objects.h (A). Offsets: Blood II 2.1 Client.exe
// accessors (ClientDE functions of clientde_impl.cpp, cited per member). DObject (servermgr_lt1.h) is
// 0x128 bytes; the subclass members follow it directly (the camera rect at +0x128 confirms the size).
// Original file: de_objects.h (later-generation name; LT1 location unknown).

#ifndef __DE_OBJECTS_LT1_H__
#define __DE_OBJECTS_LT1_H__

class CameraInstance : public DObject
{
public:
    int         m_Left;             // +0x128 [ci_GetCameraRect/SetCameraRect]
    int         m_Top;              // +0x12c
    int         m_Right;            // +0x130
    int         m_Bottom;           // +0x134
    float       m_xFov;             // +0x138 [ci_GetCameraFOV]
    float       m_yFov;             // +0x13c
    int         m_bFullScreen;      // +0x140 [ci_SetCameraRect stores a dword, ci_GetCameraRect reads a byte]
    DVector     m_LightAdd;         // +0x144 [ci_Get/SetCameraLightAdd]
};

class LightObject : public DObject     // name ours (AVP2 DynamicLight; that tag is a released AppHeaders struct here)
{
public:
    float       m_LightRadius;      // +0x128 [ci_GetLightRadius/SetLightRadius]
};

class ContainerObject : public DObject // name ours (AVP2 ContainerInstance; released AppHeaders tag)
{
public:
    BYTE        m_Unk_128[0x1ac - 0x128];   // (AVP2: WorldModelInstance members)
    WORD        m_ContainerCode;    // +0x1ac [ci_GetContainerCode]
};

#endif  // __DE_OBJECTS_LT1_H__
