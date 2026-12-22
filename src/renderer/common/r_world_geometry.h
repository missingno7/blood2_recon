#ifndef R_WORLD_GEOMETRY_H
#define R_WORLD_GEOMETRY_H

#include "r_common.h"

#define SURF_INVISIBLE		(1<<2)
#define SURF_TRANSPARENT	(1<<3)		// translucent (Jupiter de_world.h)
#define SURF_SKY			(1<<4)
#define SURF_LIGHTMAP		(1<<7)
#define SURF_PANNINGSKY		(1<<15)		// OURS name: shows the panning cloud layer
#define SURF_GOURAUDSHADE	(1<<12)
#define SURF_PANNINGSKY		(1<<15)		// panning sky overlaid on the surface (Jupiter de_world.h)

struct LightLink;
struct LMPage_t;


struct Surface
{
    DVector O, P, Q;                    // +0x00, +0x0c, +0x18
    DVector m_LightmapP, m_LightmapQ;   // +0x24, +0x30, lightmap axes.
    DVector m_Unknown3c;                // Third serialized lightmap vector.
    SharedTexture *m_pTexture;          // +0x48
    DPlane *m_pPlane;              // +0x4c
    uint32 m_Flags;                     // +0x50
    WORD m_TextureFlags;                // +0x54
    WORD m_iTexture;                    // +0x56
    WORD m_iFirstPoly;                  // +0x58
    uint8 m_bNoFastNodes, m_Unknown5b;
};

struct SPolyVertex
{
    DVector *m_pPoint;                  // +0x00
    float m_U, m_V;                     // +0x04, +0x08
    float m_LMU, m_LMV;                 // +0x0c, +0x10
    // BGRA as in TLRGB. Shogo r_ConvertBSPLight and retail 14404..14410
    // read R, G and B separately, then replace R with the intensity.
    union
    {
        uint8 m_Color[4];               // +0x14
        struct { uint8 b, g, r, a; } ours_Color;
    };
};

struct WorldPoly_t
{
    DVector m_Center;                     // +0x00
    float m_Radius;                       // +0x0c
    Surface *m_pSurface;                  // +0x10
    uint32 m_Unknown14;
    LightLink *m_pLightLinks;          // +0x18 (world-light pass also observes this chain).
    uint32 m_Unknown1c;
    DVector m_LightmapOrigin;             // +0x20
    LMPage_t *m_pLightmapPage;        // +0x2c
    uint8 m_LMX, m_LMY, m_LMWidth, m_LMHeight; // +0x30..+0x33
    uint8 *m_pLightmapSource;             // +0x34: width, height, then WORD texels.
    WORD m_iNextPoly;
    WORD m_FrameCode;                     // +0x3a, visibility stamp.
    union                                 // +0x3c, used by the lightmap and sky passes.
    {
        uint32 m_LightmapProcessed;
        uint32 m_SkyClipMask;
    };
    WORD m_nVertices;                     // +0x40
    WORD m_nExtraVertices;                // +0x42
    SPolyVertex m_Vertices[1];            // +0x44, 0x18-byte records.
};

#endif
