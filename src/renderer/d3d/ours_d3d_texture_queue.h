// OURS: LT1 texture queue declaration and member labels, measured in the D3D dispatchers.
#ifndef D3D_TEXTURE_QUEUE_H
#define D3D_TEXTURE_QUEUE_H

struct SharedTexture;
struct PolyQ_t;

struct TextureQ_t
{
    SharedTexture *m_pTexture; // +0x00
    PolyQ_t *m_pPolies;           // +0x04
    TextureQ_t *m_pNext;         // +0x08
};

extern TextureQ_t *g_LMQHead;

struct StructBank_t;
typedef StructBank_t StructBank;
extern StructBank g_TextureQBank;

#endif
