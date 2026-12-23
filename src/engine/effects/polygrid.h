// Polygrid object. Shogo names PolyGrid_t. Members follow AVP2-Reconstructed include/de_objects.h.
// Reconstructed source, not original Monolith source.
#ifndef ENGINE_POLYGRID_H
#define ENGINE_POLYGRID_H

#include "client_de.h"
#include "sprite_lt1.h"

typedef struct PolyGrid_t : public DObject
{
    char            *m_Data;
    unsigned short  *m_Indices;
    Sprite_t        *m_pSprite;
    SpriteTracker_t m_SpriteTracker;
    SharedTexture   *m_pEnvMap;
    float           m_xPan;
    float           m_yPan;
    float           m_xScale;
    float           m_yScale;
    DDWORD          m_nTris;
    DDWORD          m_nIndices;
    DLink           m_LeafLinks;        // Leaves of the world that the grid touches.
    DDWORD          m_Width;
    DDWORD          m_Height;
    PGColor         m_ColorTable[256];
} PolyGrid;

#endif
