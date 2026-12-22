// Model instance and model data fields the software model unit reads. Field names follow lt1_port_abi.h (OURS).
#ifndef SOFT_MODEL_H
#define SOFT_MODEL_H
#include "r_model.h"

struct UVPair_t;

struct ModelTri
{
    unsigned short m_Indices[3];
    uint8 m_Unknown06[3], m_iNode;
};

class DObject
{
public:
    uint8 m_Unknown00[0x30];
    uint8 m_ColorR, m_ColorG, m_ColorB, m_ColorA;
    uint8 m_Unknown34[0xf4];
    SharedTexture *m_pSkin;     // +0x128
};

struct Model
{
    uint8 m_Unknown00[0xa0];
    int m_nTris;               // +0xa0
    ModelTri *m_pTris;          // +0xa4
    UVPair_t *m_pTriUVs;        // +0xa8, three per face
    uint8 m_Unknownac[0x14];
    float m_MipmapDistanceAdd;      // +0xc0
};
#endif
