#ifndef R_OBJECT_H
#define R_OBJECT_H

#include "r_common.h"

// The LT1 base object, without model or world-model payload. The members carry the names of the engine's DObject
// (engine/objects/dobject_lt1.h); the renderer only reads these.
struct Attachment_t;
struct SObjData_t;

class DObject
{
public:
    uint8 prefix00[0x28];
    uint32 m_Flags;
    uint32 m_UserFlags;
    uint8 m_ColorR, m_ColorG, m_ColorB, m_ColorA; // +0x30
    Attachment_t *m_Attachments; // +0x34
    DVector m_Pos; // Renderer observes +0x38..+0x40 in split-plane sphere tests.
    uint8 prefix44[0x1c];
    float m_Radius; // Renderer +0x60.
    uint8 prefix64[8];
    WORD m_WTFrameCode; // +0x6c
    signed char m_ObjectType; // +0x6e, OT_*.
    uint8 prefix6f[0xb5];
    SObjData_t *sd; // +0x124, server data; the renderer's object walks stop at the first server object.
};

#endif
