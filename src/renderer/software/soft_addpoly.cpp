// 2.1 114a0..12a2f. Mac SW-Renderer CSLEdgeTable::AddPolygon and
// r_FullSetupPoly2. Partial _SLPolygon fields and names are OURS.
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

struct _SLPolygon;
int d3d_SetTexturePolygon(_SLPolygon *, SharedTexture *, int, int);
extern StructBank g_SLPolygonStructBank;
void SLPolygonInit(_SLPolygon *,int);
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
 minimumZ=0x0fffffff;
 polygonCount=0;
}

int CSLEdgeTable::AddPolygon(WorldPoly_t *poly, ViewParams_t *params, int textured)
{
    if(poly->m_nVertices < 3) return 0;
    if(polygonCount > 2990) return 0;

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
    p->order=minimumZ;
    --minimumZ;
    p->world=poly;
    int mip=r_SelectMipmap(verts,count);
    if(!d3d_SetTexturePolygon((_SLPolygon *)p,poly->m_pSurface->m_pTexture,0,mip)) return 0;
    float scale=mipScale[mip];
    for(i=0; i<count; ++i)
    {
        verts[i].tu *= scale;
        verts[i].tv *= scale;
    }
    // The untextured branch at 128d9 skips all three output writes.
    // AddEdge only consumes these arguments in the textured case.
    float ours_w,ours_u,ours_v;
    if(textured)
        SetupTextureIncrements(p,verts,count,params,scale,&ours_w,&ours_u,&ours_v);
    for(i=0; i<count-1; ++i)
        AddEdge(&verts[i],&verts[i+1],p,ours_w,ours_u,ours_v);
    AddEdge(&verts[count-1],&verts[0],p,ours_w,ours_u,ours_v);
    return 1;
}

// Linux 191 and Mac cda8. The projected normal at 12fcc..1301a
// precedes the separate camera-space plane used for texture mapping.
// Linux 27f95..27fe1 stores the two screen edges consecutively.
// The derivative sums start with the negated dot product (284af..284c6).
void CSLEdgeTable::SetupTextureIncrements(_SLPolygon *p, TLVertex *verts, int count,
    ViewParams_t *params, float scale, float *ours_w, float *ours_u, float *ours_v)
{
    WorldPoly_t *poly = p->world;
    DVector ours_point;
    DPlane ours_plane;
    DVector ours_edges[2], ours_normal;
    DVector ours_O, ours_P, ours_Q;

    VEC_SUB(ours_edges[0], verts[1].m_Vec, verts[0].m_Vec);
    VEC_SUB(ours_edges[1], verts[2].m_Vec, verts[0].m_Vec);
    VEC_CROSS(ours_normal, ours_edges[0], ours_edges[1]);
    VEC_NORM(ours_normal);

    MatVMul_3x3(&ours_plane.m_Normal, &params->m_mInvView, &poly->m_pSurface->m_pPlane->m_Normal);
    MatVMul_H(&ours_point, &params->m_mInvView, poly->m_Vertices[0].m_pPoint);
    ours_plane.m_Dist = VEC_DOT(ours_plane.m_Normal, ours_point);
    float ours_inv = 1.0f / ours_plane.m_Dist;
    p->ours_dWdx = ours_plane.m_Normal.x * ours_inv * params->m_fInvProjectionScaleX;
    p->ours_dWdy = -ours_plane.m_Normal.y * ours_inv * params->m_fInvProjectionScaleY;
    p->ours_fixedDWdx = RoundFloatToInt(p->ours_dWdx * 268435456.0f);
    *ours_w = ours_plane.m_Normal.z * ours_inv - params->m_fScreenCenterX * p->ours_dWdx
              - params->m_fScreenCenterY * p->ours_dWdy;

    MatVMul_H(&ours_O, &params->m_mInvView, &poly->m_pSurface->O);
    MatVMul_3x3(&ours_P, &params->m_mInvView, &poly->m_pSurface->P);
    MatVMul_3x3(&ours_Q, &params->m_mInvView, &poly->m_pSurface->Q);
    float ours_u0 = VEC_DOT(ours_P, ours_O);
    float ours_v0 = VEC_DOT(ours_Q, ours_O);
    float ours_sz = params->m_fProjectionScaleProduct * ours_plane.m_Dist;
    float ours_sx = params->m_fProjectionScaleX * ours_plane.m_Dist;
    float ours_sy = params->m_fProjectionScaleY * ours_plane.m_Dist;
    float ours_factor = (1.0f / ours_sz) * scale;

    p->ours_dUdx = (-ours_u0 * ours_plane.m_Normal.x * params->m_fProjectionScaleY + ours_P.x * ours_sy) * ours_factor;
    p->ours_dUdy = -(-ours_u0 * ours_plane.m_Normal.y * params->m_fProjectionScaleX + ours_P.y * ours_sx) * ours_factor;
    *ours_u = (ours_P.z * ours_sz - ours_u0 * ours_plane.m_Normal.z * params->m_fProjectionScaleProduct) * ours_factor
             - p->ours_dUdx * params->m_fScreenCenterX - p->ours_dUdy * params->m_fScreenCenterY;
    p->ours_dVdx = (-ours_v0 * ours_plane.m_Normal.x * params->m_fProjectionScaleY + ours_Q.x * ours_sy) * ours_factor;
    p->ours_dVdy = -(-ours_v0 * ours_plane.m_Normal.y * params->m_fProjectionScaleX + ours_Q.y * ours_sx) * ours_factor;
    *ours_v = (ours_Q.z * ours_sz - ours_v0 * ours_plane.m_Normal.z * params->m_fProjectionScaleProduct) * ours_factor
             - p->ours_dVdx * params->m_fScreenCenterX - p->ours_dVdy * params->m_fScreenCenterY;
    p->ours_dUdx8 = p->ours_dUdx * 8;
    p->ours_dVdx8 = p->ours_dVdx * 8;
}

// 12b30. Edges cover a half-open range of integer scanlines.
int CSLEdgeTable::AddEdge(TLVertex *ours_a, TLVertex *ours_b, _SLPolygon *p,
                          float ours_w, float ours_u, float ours_v)
{
    TLVertex *Top, *Bottom;
    int side;
    if(ours_a->m_Vec.y < ours_b->m_Vec.y)
    {
        Top = ours_a;
        Bottom = ours_b;
        side = 1;
    }
    else
    {
        Top = ours_b;
        Bottom = ours_a;
        side = 0;
    }
    float ours_y1 = Top->m_Vec.y, ours_y2 = Bottom->m_Vec.y;
    int Y = (int)ceil(ours_y1);
    int endY = (int)ceil(ours_y2);
    if(Y == endY) return 0;

    _SLEdgeLink *edge = &ours_links[polygonCount++];
    if(Top->m_Vec.x == Bottom->m_Vec.x)
        edge->stepX = 0;
    else
        edge->stepX = (int)(65535.0f / ((Top->m_Vec.y - Bottom->m_Vec.y) / (Top->m_Vec.x - Bottom->m_Vec.x)));
    edge->side = side;
    edge->endY = endY;
    float ours_inv = 1.0f / (Bottom->m_Vec.y - Top->m_Vec.y);
    float ours_dx = (Bottom->m_Vec.x - Top->m_Vec.x) * ours_inv;
    float YPrestep = (float)ceil(Top->m_Vec.y) - Top->m_Vec.y;
    edge->x = (int)((Top->m_Vec.x + YPrestep * ours_dx) * 65535.0f);
    if(p->textured)
    {
        edge->stepLight = RoundFloatToInt(p->ours_dWdy * 268435456.0f);
        edge->light = RoundFloatToInt((ours_w + Y * p->ours_dWdy) * 268435456.0f);
        edge->u = ours_u + Y * p->ours_dUdy;
        edge->v = ours_v + Y * p->ours_dVdy;
        edge->stepU = p->ours_dUdy;
        edge->stepV = p->ours_dVdy;
    }
    else
    {
        float ours_Toptu = Top->tu;
        float ours_Toptv = Top->tv;
        float ours_Bottomtu = Bottom->tu;
        float ours_Bottomtv = Bottom->tv;
        float ours_topU = Top->rhw * ours_Toptu;
        float ours_topV = ours_Toptv * Top->rhw;
        float ours_dw = (Bottom->rhw - Top->rhw) * ours_inv;
        float du = (Bottom->rhw * ours_Bottomtu - ours_topU) * ours_inv;
        float dv = (ours_Bottomtv * Bottom->rhw - ours_topV) * ours_inv;
        edge->stepLight = RoundFloatToInt(ours_dw * 268435456.0f);
        edge->light = RoundFloatToInt((Top->rhw + YPrestep * ours_dw) * 268435456.0f);
        edge->u = ours_topU + du * YPrestep;
        edge->v = ours_topV + dv * YPrestep;
        edge->stepU = du;
        edge->stepV = dv;
    }
    float ours_z = Top->m_Vec.z * 65535.0f;
    float ours_dz = (Bottom->m_Vec.z * 65535.0f - ours_z) * ours_inv;
    edge->fixedStepV = (int)(ours_dz * 65535.0f);
    edge->fixedV = (uint32)((ours_z + YPrestep * ours_dz) * 65535.0f);
    float ours_shade = (float)(Top->rgb.r >> 3);
    float ours_dshade = ((Bottom->rgb.r >> 3) - ours_shade) * ours_inv;
    edge->fixedStepU = (int)(ours_dshade * 65535.0f);
    edge->fixedU = (int)(ours_shade * 65535.0f);
    edge->polygon = p;
    dl_Insert((DLink *)&edges[Y], (DLink *)edge);
    return 1;
}
