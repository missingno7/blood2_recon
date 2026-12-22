#ifndef D3D_POLYGON_QUEUE_H
#define D3D_POLYGON_QUEUE_H

struct WorldPoly_t;

// A queued world polygon from the 0x18-byte object queue bank.

struct PolyQ
{
    WorldPoly_t *m_pPoly;            // +0x00
    unsigned long m_FirstTLVertex;        // +0x04, index in g_pTLVertexBuffer
    unsigned long m_nTLVertices;          // +0x08
    unsigned long m_bRebuildFromPoly;     // +0x0c, zero selects the cached fast route
    unsigned long m_ClipMask;             // +0x10, copied to g_ClipMask on rebuild route
    PolyQ *m_pNext;                // +0x14
};

#endif
