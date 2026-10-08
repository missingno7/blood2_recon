// Recovered ordinary source (written-unproven) for B2 d3d.ren RVA 0xbd00.  All OURS names and
// the C++ signature below are provisional.  The native entry receives the
// object/particle/count in EAX/EDX/ECX, a matrix and mode in stack slots, and
// the caller's radius in x87 ST0.  This source-level adapter models the
// observed caller value (particle system +0x1c0) as a float parameter; it is
// not a claim about the target's native C++ calling convention.
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#define ASSERT(exp)
#include "Dynarray.h"

struct OursParticle
{
    DVector velocity;       // +0x00, released DEParticle
    DVector color;          // +0x0c, released DEParticle
    OursParticle *next;     // +0x18, released DEParticle
    DVector position;       // +0x1c, released PSParticle
    float lifetime;         // +0x28, released PSParticle
    OursParticle *previous; // +0x2c, released PSParticle
};

struct OursParticleObject
{
    uint8 unknown00[0x30];
    uint8 colorRGBA[4];     // DObject color bytes +0x30..0x33
};

// Measured subset of common_draw.cpp's ViewParams.  The named offsets are
// existing ViewParams fields, with the matrix and edge reads confirmed in
// B2 bd00.  This measured partial view retains the existing global tag; port header consolidation remains pending.
struct ViewParams
{
    uint8 unknown00[0x1c];
    int rect[4];
    float screenMinX, screenMaxX, screenMinY, screenMaxY;
    uint8 unknown03c[0x4c];
    float m_NearZ, m_FarZ, m_ClipFarZ;
    float m_fFovXScale, m_fFovYScale;
    uint8 unknown09c[0xc0];
    DMatrix m_DeviceTimesProjection;
};

extern ViewParams g_ViewParams; // existing g_ViewParams at B2 +0x5255c
extern CMoArray<WORD> g_ParticleIndices;     // existing indices at B2 +0x536e0
extern int g_nParticlesDrawn;                // existing counter at B2 +0x52a00

// OURS ordinary shared globals; the unrecovered aef0 producer owns their updates.
// Measured values for the four values initialized by the caller at 0x52300..0x5230c.
float ours_ParticleUMin, ours_ParticleVMin;
float ours_ParticleUMax, ours_ParticleVMax;
// OURS ordinary shared globals; the unrecovered aef0 producer owns their updates.
// Measured values for the object-color multipliers set at 0x52310..0x52318.
float ours_ParticleSceneRed, ours_ParticleSceneGreen, ours_ParticleSceneBlue;

typedef char OursParticleSizeIs30[(sizeof(OursParticle)==0x30)?1:-1];
typedef char OursParticleRectOffset[(offsetof(ViewParams,rect)==0x1c)?1:-1];
typedef char OursParticleNearOffset[(offsetof(ViewParams,m_NearZ)==0x88)?1:-1];
typedef char OursParticleDeviceMatrixOffset[(offsetof(ViewParams,m_DeviceTimesProjection)==0x15c)?1:-1];
typedef char OursParticleVertexSize[(sizeof(TLVertex)==0x20)?1:-1];

// The mode-1 path transforms, clips, and appends up to count billboard quads.
// Returns the first particle after the number of nodes traversed.
OursParticle *ours_DrawParticleBatch(OursParticleObject *object,
    OursParticle *first, uint32 count, DMatrix *objectToCamera,
    int drawMode, float particleRadius)
{
    TLVertex vertices[128*4];
    OursParticle *particle=first;
    uint32 vertexCount=0;
    uint32 i;

    if(drawMode!=1 || count==0)
        return first;

    for(i=0; i<count; ++i)
    {
        const DVector &position=particle->position;
        OursParticle *next=particle->next;
        DVector camera;
        float inverseObjectW;
        float z;

        // The stack matrix supplied by the caller is m_mView*objectMatrix.
        // First form camera-space coordinates and homogeneous W.
        inverseObjectW=1.0f/(objectToCamera->m[3][0]*position.x
                            +objectToCamera->m[3][1]*position.y
                            +objectToCamera->m[3][2]*position.z
                            +objectToCamera->m[3][3]);
        camera.x=(objectToCamera->m[0][0]*position.x
                 +objectToCamera->m[0][1]*position.y
                 +objectToCamera->m[0][2]*position.z
                 +objectToCamera->m[0][3])*inverseObjectW;
        camera.y=(objectToCamera->m[1][0]*position.x
                 +objectToCamera->m[1][1]*position.y
                 +objectToCamera->m[1][2]*position.z
                 +objectToCamera->m[1][3])*inverseObjectW;
        camera.z=(objectToCamera->m[2][0]*position.x
                 +objectToCamera->m[2][1]*position.y
                 +objectToCamera->m[2][2]*position.z
                 +objectToCamera->m[2][3])*inverseObjectW;
        z=camera.z;

        // Native strict tests: near < z < far, then -z < x,y < z.
        if(z>g_ViewParams.m_NearZ && z<g_ViewParams.m_FarZ
            && camera.x>-z && camera.x<z
            && camera.y>-z && camera.y<z)
        {
            DMatrix *projection=&g_ViewParams.m_DeviceTimesProjection;
            float clipW=projection->m[3][0]*camera.x
                       +projection->m[3][1]*camera.y
                       +projection->m[3][2]*camera.z
                       +projection->m[3][3];
            float inverseClipW=1.0f/clipW;
            float centerX=(projection->m[0][0]*camera.x
                          +projection->m[0][1]*camera.y
                          +projection->m[0][2]*camera.z
                          +projection->m[0][3])*inverseClipW;
            float centerY=(projection->m[1][0]*camera.x
                          +projection->m[1][1]*camera.y
                          +projection->m[1][2]*camera.z
                          +projection->m[1][3])*inverseClipW;
            float projectedZ=(projection->m[2][0]*camera.x
                             +projection->m[2][1]*camera.y
                             +projection->m[2][2]*camera.z
                             +projection->m[2][3])*inverseClipW;
            float halfSize=particleRadius*g_ViewParams.m_fFovXScale
                          *(float)(g_ViewParams.rect[2]-g_ViewParams.rect[0])
                          *inverseClipW;
            float xLeft=centerX-halfSize;
            float xRight=centerX+halfSize;
            float yTop=centerY-halfSize;
            float yBottom=centerY+halfSize;

            // Texture endpoints intentionally inset the two-pixel border.
            float uLeft=ours_ParticleUMin;
            float uRight=ours_ParticleUMax;
            float vTop=ours_ParticleVMin;
            float vBottom=ours_ParticleVMax;
            float t;

            // Clip in native edge order.  Each edge intersection interpolates
            // only its associated texture coordinate.
            if(xLeft<g_ViewParams.screenMinX)
            {
                t=(g_ViewParams.screenMinX-xLeft)/(xRight-xLeft);
                uLeft+=(uRight-uLeft)*t;
                xLeft=g_ViewParams.screenMinX;
            }
            if(yTop<g_ViewParams.screenMinY)
            {
                t=(g_ViewParams.screenMinY-yTop)/(yBottom-yTop);
                vTop+=(vBottom-vTop)*t;
                yTop=g_ViewParams.screenMinY;
            }
            if(xRight>g_ViewParams.screenMaxX)
            {
                t=(xRight-g_ViewParams.screenMaxX)/(xRight-xLeft);
                uRight-=(uRight-uLeft)*t;
                xRight=g_ViewParams.screenMaxX;
            }
            if(yBottom>g_ViewParams.screenMaxY)
            {
                t=(yBottom-g_ViewParams.screenMaxY)/(yBottom-yTop);
                vBottom-=(vBottom-vTop)*t;
                yBottom=g_ViewParams.screenMaxY;
            }

            // Native FISTP conversion and raw DWORD packing.  No clamping or
            // byte masks occur before these converted values are ORed.
            {
                float objectRed=(float)object->colorRGBA[0]*ours_ParticleSceneRed;
                float objectGreen=(float)object->colorRGBA[1]*ours_ParticleSceneGreen;
                float objectBlue=(float)object->colorRGBA[2]*ours_ParticleSceneBlue;
                int red=RoundFloatToInt(particle->color.x*objectRed);
                int green=RoundFloatToInt(particle->color.y*objectGreen);
                int blue=RoundFloatToInt(particle->color.z*objectBlue);
                uint32 diffuse=((uint32)object->colorRGBA[3]<<24)
                              |((uint32)red<<16)
                              |((uint32)green<<8)
                              |(uint32)blue;
                TLVertex *out=vertices+vertexCount;

                out[0].m_Vec.x=xLeft;  out[0].m_Vec.y=yTop;
                out[1].m_Vec.x=xRight; out[1].m_Vec.y=yTop;
                out[2].m_Vec.x=xRight; out[2].m_Vec.y=yBottom;
                out[3].m_Vec.x=xLeft;  out[3].m_Vec.y=yBottom;
                out[0].m_Vec.z=out[1].m_Vec.z=out[2].m_Vec.z=out[3].m_Vec.z=projectedZ;
                out[0].rhw=out[1].rhw=out[2].rhw=out[3].rhw=inverseClipW;
                out[0].color=out[1].color=out[2].color=out[3].color=diffuse;
                out[0].tu=uLeft;  out[0].tv=vTop;
                out[1].tu=uRight; out[1].tv=vTop;
                out[2].tu=uRight; out[2].tv=vBottom;
                out[3].tu=uLeft;  out[3].tv=vBottom;
                vertexCount+=4;
            }
        }

        particle=next;
    }

    if(vertexCount)
    {
        uint32 quadCount=vertexCount/4;
        g_nParticlesDrawn+=(int)quadCount;
        g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0x1c4,
            vertices,vertexCount,g_ParticleIndices.GetArray(),quadCount*6,0x1c);
    }
    return particle;
}
