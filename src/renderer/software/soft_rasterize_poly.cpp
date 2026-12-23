// Shogo Mac soft_draw.cpp contains the polygon span setup.
// Each span has two edge samples and shares the polygon plane coefficients.
#include "soft_raster.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"
#include "soft_stipple.h"
#include "r_world_geometry.h"
#include "matrix_ops.h"
#include <math.h>

// Destination surface and depth buffer. Shogo Linux has these variables beside g_stipple, and the .bss of soft.ren agrees.
int g_ScreenPitch, g_ScreenPitchWords;
uint8 *g_pScreenBytes;
uint32 g_dwScreenHeight, g_dwScreenWidth, g_dwScreenWidthFixed;
int g_ZBPitch, g_ZBPitchDWords;
uint32 *g_pZbuffer;

// Their initializer follows r_RasterizePoly in soft.ren (0x14ef0) and in Shogo. Exit callbacks 0x14f30 and 0x14f40.
CSWStipple g_stipple;
CSWStippleSkip g_stippleSkip;
int g_nStippleShift;

// Lookup tables initialized by r_PreInitializeDevice. The Shogo software
// renderer also reserves the endpoint of each table.
unsigned char g_nShiftTable[(1 << 14) + 1];
float g_fRecipTable[8192 + 1], g_fRecipTableFixedPoint[8192 + 1];

extern float g_uMul,g_vMul;

// Bias the summed RGB channels before converting the result to a shade index.
inline uint32 r_CalcShade(TLRGB *rgb)
{
    return (uint8)(((rgb->r+rgb->g+rgb->b)>>2)+32);
}

// Winding determines the side of each span. Horizontal edges do not contribute.
static inline void r_CalcSpans(TLVertex *verts,int count,EdgeCoord_t *sideCoords,int *pMinY,int *pMaxY)
{
    *pMinY=300000;
    *pMaxY=-300000;
    TLVertex *pPrev=&verts[count-1], *pCur=verts;
    for(int i=0;i<count;++i)
    {
        int prevY=(int)ceil(pPrev->m_Vec.y);
        int curY=(int)ceil(pCur->m_Vec.y);
        TLVertex *Top,*Bottom;
        int start,end;
        EdgeCoord_t *edge;
        if(prevY<curY)
        {
            Top=pPrev; Bottom=pCur;
            start=prevY; end=curY;
            edge=&sideCoords[start*2+1];
        }
        else if(curY<prevY)
        {
            Top=pCur; Bottom=pPrev;
            start=curY; end=prevY;
            edge=&sideCoords[start*2];
        }
        else
        {
            pPrev=pCur++;
            continue;
        }

        if(start<*pMinY) *pMinY=start;
        if(end>*pMaxY) *pMaxY=end;
        float invHeight=1.0f/(Bottom->m_Vec.y-Top->m_Vec.y);
        float xStep=(Bottom->m_Vec.x-Top->m_Vec.x)*invHeight;
        float x=Top->m_Vec.x+(float)(ceil(Top->m_Vec.y)-Top->m_Vec.y)*xStep;
        float shade=(float)r_CalcShade(&Top->rgb);
        float shadeStep=((float)r_CalcShade(&Bottom->rgb)-shade)*invHeight;
        if(end>=(int)g_dwScreenHeight) end=g_dwScreenHeight-1;
        int Height=end-start;
        while(Height--)
        {
            edge->x=DMIN(DMAX(0.0f,x),g_ScreenWidth-1);
            edge->shade=shade;
            x+=xStep;
            shade+=shadeStep;
            edge+=2;
        }
        pPrev=pCur++;
    }
}

// Projects the four attributes separately onto the screen-space triangle, as in Shogo Mac 0xf770.
inline void r_SetupTexInfo(TLVertex *verts,int count,ScanInfo_t *info)
{
// Keep the screen X and Y alongside each attribute, as in Shogo Linux.
    DVector screenEdges[2],normal,attributeEdges[2];
    float uOverZ[3],vOverZ[3];
    VEC_SUB(screenEdges[0],verts[1].m_Vec,verts[0].m_Vec);
    VEC_SUB(screenEdges[1],verts[2].m_Vec,verts[0].m_Vec);
    VEC_CROSS(normal,screenEdges[0],screenEdges[1]);
    VEC_NORM(normal);
    info->dzdx=-normal.x/normal.z;
    info->dzdy=-normal.y/normal.z;
    info->z0=verts[0].m_Vec.z-info->dzdx*verts[0].m_Vec.x-info->dzdy*verts[0].m_Vec.y;
    info->depthStep=(uint32)(info->dzdx*65536.0f*65535.0f);

    VEC_SET(attributeEdges[0],screenEdges[0].x,screenEdges[0].y,verts[1].rhw-verts[0].rhw);
    VEC_SET(attributeEdges[1],screenEdges[1].x,screenEdges[1].y,verts[2].rhw-verts[0].rhw);
    VEC_CROSS(normal,attributeEdges[0],attributeEdges[1]);
    VEC_NORM(normal);
    info->dOneOverZdx=-normal.x/normal.z;
    info->dOneOverZdy=-normal.y/normal.z;
    info->oneOverZ0=verts[0].rhw-info->dOneOverZdx*verts[0].m_Vec.x-info->dOneOverZdy*verts[0].m_Vec.y;
    info->dOneOverZdx16=info->dOneOverZdx*16;

    uOverZ[0]=verts[0].tu*g_uMul*verts[0].rhw;
    uOverZ[1]=verts[1].tu*g_uMul*verts[1].rhw;
    uOverZ[2]=verts[2].tu*g_uMul*verts[2].rhw;
    VEC_SET(attributeEdges[0],screenEdges[0].x,screenEdges[0].y,uOverZ[1]-uOverZ[0]);
    VEC_SET(attributeEdges[1],screenEdges[1].x,screenEdges[1].y,uOverZ[2]-uOverZ[0]);
    VEC_CROSS(normal,attributeEdges[0],attributeEdges[1]);
    VEC_NORM(normal);
    info->dUOverZdx=-normal.x/normal.z;
    info->dUOverZdy=-normal.y/normal.z;
    info->uOverZ0=uOverZ[0]-info->dUOverZdx*verts[0].m_Vec.x-info->dUOverZdy*verts[0].m_Vec.y;
    info->dUOverZdx16=info->dUOverZdx*16;

    vOverZ[0]=verts[0].tv*g_vMul*verts[0].rhw;
    vOverZ[1]=verts[1].tv*g_vMul*verts[1].rhw;
    vOverZ[2]=verts[2].tv*g_vMul*verts[2].rhw;
    VEC_SET(attributeEdges[0],screenEdges[0].x,screenEdges[0].y,vOverZ[1]-vOverZ[0]);
    VEC_SET(attributeEdges[1],screenEdges[1].x,screenEdges[1].y,vOverZ[2]-vOverZ[0]);
    VEC_CROSS(normal,attributeEdges[0],attributeEdges[1]);
    VEC_NORM(normal);
    info->dVOverZdx=-normal.x/normal.z;
    info->dVOverZdy=-normal.y/normal.z;
    info->vOverZ0=vOverZ[0]-info->dVOverZdx*verts[0].m_Vec.x-info->dVOverZdy*verts[0].m_Vec.y;
    info->dVOverZdx16=info->dVOverZdx*16;
}

// ELF sideCoords and texInfo, 0x40050 and 0x43ed0.
void r_RasterizePoly(TLVertex *verts,int count,WORD color,uint8 alpha,int shift,ScanFunc draw)
{
    static EdgeCoord_t sideCoords[2000];
    static ScanInfo_t texInfo;
    int minY,maxY;
    r_SetupTexInfo(verts,count,&texInfo);
    r_CalcSpans(verts,count,sideCoords,&minY,&maxY);
    if(maxY>minY) draw(sideCoords,minY,maxY,color,alpha,shift,&texInfo);
}

// OURS helper and parameter names. Evaluate a texture axis over the projected plane.
inline void r_SetupTextureAxis(DVector &axis,DVector &origin,DVector &normal,float dist,
                               ViewParams_t &params,float invScale,float &dx,float &dy,float &atZero)
{
    float offset=-VEC_DOT(axis,origin);
    dx=(axis.x*dist+normal.x*offset)*params.m_fProjectionScaleY*invScale;
    dy=-(axis.y*dist+normal.y*offset)*params.m_fProjectionScaleX*invScale;
    atZero=(axis.z*dist+normal.z*offset)*params.m_fProjectionScaleProduct*invScale
           -dx*params.m_fScreenCenterX-dy*params.m_fScreenCenterY;
}

// Shogo Linux helper at 0x2af3c. Blood II retains its 16,064-byte buffer at 0x43f10, but omits the function.
void r_RasterizePoly2(WorldPoly_t *poly,TLVertex *verts,int count,WORD color,uint8 alpha,int shift,ScanFunc draw)
{
    static EdgeCoord_t sideCoords[2000];
    static ScanInfo_t texInfo;
    // OURS descriptive names for the plane and texture-axis temporaries.
    DVector screenEdges[2],screenNormal;
    VEC_SUB(screenEdges[0],verts[1].m_Vec,verts[0].m_Vec);
    VEC_SUB(screenEdges[1],verts[2].m_Vec,verts[0].m_Vec);
    VEC_CROSS(screenNormal,screenEdges[0],screenEdges[1]);
    VEC_NORM(screenNormal);
    texInfo.dzdx=-screenNormal.x/screenNormal.z;
    texInfo.dzdy=-screenNormal.y/screenNormal.z;
    texInfo.z0=verts[0].m_Vec.z-texInfo.dzdx*verts[0].m_Vec.x-texInfo.dzdy*verts[0].m_Vec.y;
    texInfo.depthStep=(uint32)(texInfo.dzdx*65536.0f*65535.0f);

    ViewParams_t &params=g_ViewParams;
    Surface *surface=poly->m_pSurface;
    DVector normal,point;
    MatVMul_3x3(&normal,&params.m_mInvView,&surface->m_pPlane->m_Normal);
    MatVMul_H(&point,&params.m_mInvView,poly->m_Vertices[0].m_pPoint);
    float dist=VEC_DOT(normal,point);
    float invDist=1.0f/dist;
    texInfo.dOneOverZdx=normal.x*invDist*params.m_fInvProjectionScaleX;
    texInfo.dOneOverZdy=-normal.y*invDist*params.m_fInvProjectionScaleY;
    texInfo.oneOverZ0=normal.z*invDist-texInfo.dOneOverZdx*params.m_fScreenCenterX
                                     -texInfo.dOneOverZdy*params.m_fScreenCenterY;
    texInfo.dOneOverZdx16=texInfo.dOneOverZdx*16;

    DVector origin,P,Q;
    MatVMul_H(&origin,&params.m_mInvView,&surface->O);
    MatVMul_3x3(&P,&params.m_mInvView,&surface->P);
    MatVMul_3x3(&Q,&params.m_mInvView,&surface->Q);
    float invScale=1.0f/(dist*params.m_fProjectionScaleProduct);
    r_SetupTextureAxis(P,origin,normal,dist,params,invScale,texInfo.dUOverZdx,texInfo.dUOverZdy,texInfo.uOverZ0);
    r_SetupTextureAxis(Q,origin,normal,dist,params,invScale,texInfo.dVOverZdx,texInfo.dVOverZdy,texInfo.vOverZ0);
    texInfo.dUOverZdx16=texInfo.dUOverZdx*16;
    texInfo.dVOverZdx16=texInfo.dVOverZdx*16;

    int minY,maxY;
    r_CalcSpans(verts,count,sideCoords,&minY,&maxY);
    if(maxY>minY) draw(sideCoords,minY,maxY,color,alpha,shift,&texInfo);
}
