// OURS: LT1 texture queue declaration and member labels, measured in the D3D dispatchers.
#ifndef OURS_D3D_TEXTURE_QUEUE_H
#define OURS_D3D_TEXTURE_QUEUE_H

struct SharedTexture;
struct PolyQ;

struct TextureQ
{
    SharedTexture *m_pTexture; // +0x00
    PolyQ *m_pPolies;           // +0x04
    TextureQ *m_pNext;         // +0x08
};

extern TextureQ *g_LMQHead;

struct StructBank_t;
typedef StructBank_t StructBank;
extern StructBank g_TextureQBank;

#endif
