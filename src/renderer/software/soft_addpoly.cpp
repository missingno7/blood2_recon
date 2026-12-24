// Edge table of the scanline renderer and polygon submission.
// File name OURS. Shogo Mac puts these functions before the end of soft_draw.cpp.

#include "soft_scanline.h"
#include <math.h>
#include "r_world_geometry.h"
#include "ours_lt1_view_params.h"
#include "../d3d/d3d_clip_state.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "../d3d/r_full_setup.h"
#define ASSERT(exp)
#include "struct_bank.h"

int d3d_SetTexturePolygon(_SLPolygon *, SharedTexture *, int, int);
extern StructBank g_SLPolygonStructBank;
void r_SoftLightVerts(WorldPoly_t *,TLVertex *,int);
int r_SelectMipmap(TLVertex *,int);

CSLEdgeTable::CSLEdgeTable() {
 mipScale[0]=1.0f;
 mipScale[1]=0.5f;
 mipScale[2]=0.25f;
 mipScale[3]=0.125f;
 initted=0;
 mipScale[4]=0.0625f;
 mipScale[5]=0.03125f;
 mipScale[6]=0.015625f;
 mipScale[7]=0.0078125f;
 mipScale[8]=0.00390625f;
}
void CSLEdgeTable::Term() {
 if(!edges) return;
 Clear();
 if(edges) {
  delete [] edges;
  edges=0;
 }
 initted=0;
}
void CSLEdgeTable::Clear() {
 for(int y=0;y<height;++y) {
  edges[y].next=&edges[y];
  edges[y].prev=&edges[y];
 }
 sb_FreeAll(&g_SLPolygonStructBank);
 nextPolyOrder=0x0fffffff;
 edgeCount=0;
}

int CSLEdgeTable::AddPolygon(WorldPoly_t *poly, ViewParams_t *params, int textured)
{
    if(poly->m_nVertices < 3) return 0;
    if(edgeCount > 2990) return 0;

    TLVertex *out = polygonStorage;
    SPolyVertex *src = poly->m_Vertices;
    int count = poly->m_nVertices;
    for(int i=count; i>0; --i)
    {
        out->m_Vec = *src->m_pPoint;
        out->rgb.r = src->m_Color[2];
        out->tu = src->m_U;
        out->tv = src->m_V;
        ++src;
        ++out;
    }

    r_SoftLightVerts(poly,polygonStorage,count);
    TLVertex *verts=polygonStorage;
    if(!r_FullSetupPoly2(&verts,&count,params)) return 0;

    _SLPolygon *p = (_SLPolygon *)sb_Allocate(&g_SLPolygonStructBank);
    SLPolygonInit(p,count);
    p->textured=textured;
    p->order=nextPolyOrder;
    --nextPolyOrder;
    p->world=poly;
    int mip=r_SelectMipmap(verts,count);
    if(!d3d_SetTexturePolygon(p,poly->m_pSurface->m_pTexture,0,mip)) return 0;
    float scale=mipScale[mip];
    for(i=0; i<count; ++i)
    {
        verts[i].tu *= scale;
        verts[i].tv *= scale;
    }
    // The untextured branch at 128d9 skips all three output writes.
    // AddEdge only consumes these arguments in the textured case.
    float oneOverZ0,uOverZ0,vOverZ0;
    if(textured)
        SetupTextureIncrements(p,verts,count,params,scale,&oneOverZ0,&uOverZ0,&vOverZ0);
    for(i=0; i<count-1; ++i)
        AddEdge(&verts[i],&verts[i+1],p,oneOverZ0,uOverZ0,vOverZ0);
    AddEdge(&verts[count-1],&verts[0],p,oneOverZ0,uOverZ0,vOverZ0);
    return 1;
}

// Transform the surface plane and texture axes into view space. The gradients
// describe 1/Z, U/Z and V/Z over screen coordinates.
void CSLEdgeTable::SetupTextureIncrements(_SLPolygon *p, TLVertex *verts, int count,
    ViewParams_t *params, float scale, float *oneOverZ0, float *uOverZ0, float *vOverZ0)
{
    WorldPoly_t *poly = p->world;
    DVector point;
    DPlane viewPlane;
    DVector screenEdges[2], screenNormal;
    DVector viewO, viewP, viewQ;

    VEC_SUB(screenEdges[0], verts[1].m_Vec, verts[0].m_Vec);
    VEC_SUB(screenEdges[1], verts[2].m_Vec, verts[0].m_Vec);
    VEC_CROSS(screenNormal, screenEdges[0], screenEdges[1]);
    VEC_NORM(screenNormal);

    MatVMul_3x3(&viewPlane.m_Normal, &params->m_mInvView, &poly->m_pSurface->m_pPlane->m_Normal);
    MatVMul_H(&point, &params->m_mInvView, poly->m_Vertices[0].m_pPoint);
    viewPlane.m_Dist = VEC_DOT(viewPlane.m_Normal, point);
    float reciprocal = 1.0f / viewPlane.m_Dist;
    p->dOneOverZdx = viewPlane.m_Normal.x * reciprocal * params->m_fInvProjectionScaleX;
    p->dOneOverZdy = -viewPlane.m_Normal.y * reciprocal * params->m_fInvProjectionScaleY;
    p->fixedDOneOverZdx = RoundFloatToInt(p->dOneOverZdx * 268435456.0f);
    *oneOverZ0 = viewPlane.m_Normal.z * reciprocal - params->m_fScreenCenterX * p->dOneOverZdx
              - params->m_fScreenCenterY * p->dOneOverZdy;

    MatVMul_H(&viewO, &params->m_mInvView, &poly->m_pSurface->O);
    MatVMul_3x3(&viewP, &params->m_mInvView, &poly->m_pSurface->P);
    MatVMul_3x3(&viewQ, &params->m_mInvView, &poly->m_pSurface->Q);
    float projectedUOrigin = VEC_DOT(viewP, viewO);
    float projectedVOrigin = VEC_DOT(viewQ, viewO);
    float projectionDenominator = params->m_fProjectionScaleProduct * viewPlane.m_Dist;
    float projectionX = params->m_fProjectionScaleX * viewPlane.m_Dist;
    float projectionY = params->m_fProjectionScaleY * viewPlane.m_Dist;
    float mipProjectionScale = (1.0f / projectionDenominator) * scale;

    p->dUOverZdx = (-projectedUOrigin * viewPlane.m_Normal.x * params->m_fProjectionScaleY + viewP.x * projectionY) * mipProjectionScale;
    p->dUOverZdy = -(-projectedUOrigin * viewPlane.m_Normal.y * params->m_fProjectionScaleX + viewP.y * projectionX) * mipProjectionScale;
    *uOverZ0 = (viewP.z * projectionDenominator - projectedUOrigin * viewPlane.m_Normal.z * params->m_fProjectionScaleProduct) * mipProjectionScale
             - p->dUOverZdx * params->m_fScreenCenterX - p->dUOverZdy * params->m_fScreenCenterY;
    p->dVOverZdx = (-projectedVOrigin * viewPlane.m_Normal.x * params->m_fProjectionScaleY + viewQ.x * projectionY) * mipProjectionScale;
    p->dVOverZdy = -(-projectedVOrigin * viewPlane.m_Normal.y * params->m_fProjectionScaleX + viewQ.y * projectionX) * mipProjectionScale;
    *vOverZ0 = (viewQ.z * projectionDenominator - projectedVOrigin * viewPlane.m_Normal.z * params->m_fProjectionScaleProduct) * mipProjectionScale
             - p->dVOverZdx * params->m_fScreenCenterX - p->dVOverZdy * params->m_fScreenCenterY;
    p->dUOverZdx8 = p->dUOverZdx * 8;
    p->dVOverZdx8 = p->dVOverZdx * 8;
}

// 12b30. Edges cover a half-open range of integer scanlines.
int CSLEdgeTable::AddEdge(TLVertex *pFirst, TLVertex *pSecond, _SLPolygon *p,
                          float oneOverZ0, float uOverZ0, float vOverZ0)
{
    TLVertex *Top, *Bottom;
    int side;
    if(pFirst->m_Vec.y < pSecond->m_Vec.y)
    {
        Top = pFirst;
        Bottom = pSecond;
        side = 1;
    }
    else
    {
        Top = pSecond;
        Bottom = pFirst;
        side = 0;
    }
    float topY = Top->m_Vec.y, bottomY = Bottom->m_Vec.y;
    int Y = (int)ceil(topY);
    int endY = (int)ceil(bottomY);
    if(Y == endY) return 0;

    _SLEdgeLink *edge = &edgePool[edgeCount++];
    if(Top->m_Vec.x == Bottom->m_Vec.x)
        edge->stepX = 0;
    else
        edge->stepX = (int)(65535.0f / ((Top->m_Vec.y - Bottom->m_Vec.y) / (Top->m_Vec.x - Bottom->m_Vec.x)));
    edge->side = side;
    edge->endY = endY;
    float reciprocal = 1.0f / (Bottom->m_Vec.y - Top->m_Vec.y);
    float xStep = (Bottom->m_Vec.x - Top->m_Vec.x) * reciprocal;
    float YPrestep = (float)ceil(Top->m_Vec.y) - Top->m_Vec.y;
    edge->x = (int)((Top->m_Vec.x + YPrestep * xStep) * 65535.0f);
    if(p->textured)
    {
        edge->stepOneOverZ = RoundFloatToInt(p->dOneOverZdy * 268435456.0f);
        edge->oneOverZ = RoundFloatToInt((oneOverZ0 + Y * p->dOneOverZdy) * 268435456.0f);
        edge->u = uOverZ0 + Y * p->dUOverZdy;
        edge->v = vOverZ0 + Y * p->dVOverZdy;
        edge->stepU = p->dUOverZdy;
        edge->stepV = p->dVOverZdy;
    }
    else
    {
        float topU = Top->tu;
        float topV = Top->tv;
        float bottomU = Bottom->tu;
        float bottomV = Bottom->tv;
        float topUOverZ = Top->rhw * topU;
        float topVOverZ = topV * Top->rhw;
        float oneOverZStep = (Bottom->rhw - Top->rhw) * reciprocal;
        float du = (Bottom->rhw * bottomU - topUOverZ) * reciprocal;
        float dv = (bottomV * Bottom->rhw - topVOverZ) * reciprocal;
        edge->stepOneOverZ = RoundFloatToInt(oneOverZStep * 268435456.0f);
        edge->oneOverZ = RoundFloatToInt((Top->rhw + YPrestep * oneOverZStep) * 268435456.0f);
        edge->u = topUOverZ + du * YPrestep;
        edge->v = topVOverZ + dv * YPrestep;
        edge->stepU = du;
        edge->stepV = dv;
    }
    float depth = Top->m_Vec.z * 65535.0f;
    float depthStep = (Bottom->m_Vec.z * 65535.0f - depth) * reciprocal;
    edge->stepDepth = (int)(depthStep * 65535.0f);
    edge->depth = (uint32)((depth + YPrestep * depthStep) * 65535.0f);
    float shade = (float)(Top->rgb.r >> 3);
    float shadeStep = ((Bottom->rgb.r >> 3) - shade) * reciprocal;
    edge->stepShade = (int)(shadeStep * 65535.0f);
    edge->shade = (int)(shade * 65535.0f);
    edge->polygon = p;
    dl_Insert((DLink *)&edges[Y], (DLink *)edge);
    return 1;
}

int CSLEdgeTable::Init(int h)
{
    height = h;
    edges = new _SLEdgeLink[height];
    edgeCount = 0;
    for(int y=0; y < height; ++y)
    {
        edges[y].next = &edges[y];
        edges[y].prev = &edges[y];
    }
    nextPolyOrder = 0x0fffffff;
    initted = 1;
    return 1;
}
