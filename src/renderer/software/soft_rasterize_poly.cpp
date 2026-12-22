// Linux 227-228. The rasterizer's constants at 63ff4..64008 precede
// the independent flat and textured span pools (64030 and 64050).
#include "soft_raster.h"
#include "r_tl_vertex.h"
#include "soft_spans.h"
#include <math.h>

extern float g_uMul,g_vMul;

// Mac SW-Renderer 6ab4 and f354. The two sides of each row are
// determined by winding. Horizontal edges do not contribute.
inline uint32 r_CalcShade(TLRGB *rgb)
{
    return (uint8)(((rgb->r+rgb->g+rgb->b)>>2)+32);
}

inline void r_CalcSpans(TLVertex *verts,int count,EdgeCoord_t *sideCoords,int *ours_min,int *ours_max)
{
    *ours_min=300000;
    *ours_max=-300000;
    TLVertex *ours_prev=&verts[count-1], *ours_cur=verts;
    for(int i=0;i<count;++i)
    {
        int ours_y0=(int)ceil(ours_prev->m_Vec.y);
        int ours_y1=(int)ceil(ours_cur->m_Vec.y);
        TLVertex *Top,*Bottom;
        int start,end;
        EdgeCoord_t *edge;
        if(ours_y0<ours_y1)
        {
            Top=ours_prev; Bottom=ours_cur;
            start=ours_y0; end=ours_y1;
            edge=&sideCoords[start*2+1];
        }
        else if(ours_y1<ours_y0)
        {
            Top=ours_cur; Bottom=ours_prev;
            start=ours_y1; end=ours_y0;
            edge=&sideCoords[start*2];
        }
        else
        {
            ours_prev=ours_cur++;
            continue;
        }

        if(start<*ours_min) *ours_min=start;
        if(end>*ours_max) *ours_max=end;
        float ours_inv=1.0f/(Bottom->m_Vec.y-Top->m_Vec.y);
        float ours_dx=(Bottom->m_Vec.x-Top->m_Vec.x)*ours_inv;
        float x=Top->m_Vec.x+(float)(ceil(Top->m_Vec.y)-Top->m_Vec.y)*ours_dx;
        float ours_shade=(float)r_CalcShade(&Top->rgb);
        float ours_ds=((float)r_CalcShade(&Bottom->rgb)-ours_shade)*ours_inv;
        if(end>=(int)g_dwScreenHeight) end=g_dwScreenHeight-1;
        int Height=end-start;
        while(Height--)
        {
            edge->x=DMIN(DMAX(0.0f,x),g_ScreenWidth-1);
            edge->ours_shade=ours_shade;
            x+=ours_dx;
            ours_shade+=ours_ds;
            edge+=2;
        }
        ours_prev=ours_cur++;
    }
}

// Mac f770, inlined at 14792..14be4. Project the four attributes
// independently onto the screen-space triangle.
inline void r_SetupTexInfo(TLVertex *verts,int count,ScanInfo_t *info)
{
    // ELF 2aa83 and 2ab9d store the projected and attribute edges in
    // adjacent pairs. Keep the screen-space x and y for each attribute.
    DVector ours_edges[2],ours_normal,ours_delta[2];
    float ours_u[3],ours_v[3];
    VEC_SUB(ours_edges[0],verts[1].m_Vec,verts[0].m_Vec);
    VEC_SUB(ours_edges[1],verts[2].m_Vec,verts[0].m_Vec);
    VEC_CROSS(ours_normal,ours_edges[0],ours_edges[1]);
    VEC_NORM(ours_normal);
    info->dzdx=-ours_normal.x/ours_normal.z;
    info->dzdy=-ours_normal.y/ours_normal.z;
    info->z0=verts[0].m_Vec.z-info->dzdx*verts[0].m_Vec.x-info->dzdy*verts[0].m_Vec.y;
    info->step=(uint32)(info->dzdx*65536.0f*65535.0f);

    VEC_SET(ours_delta[0],ours_edges[0].x,ours_edges[0].y,verts[1].rhw-verts[0].rhw);
    VEC_SET(ours_delta[1],ours_edges[1].x,ours_edges[1].y,verts[2].rhw-verts[0].rhw);
    VEC_CROSS(ours_normal,ours_delta[0],ours_delta[1]);
    VEC_NORM(ours_normal);
    info->ours_dwdx=-ours_normal.x/ours_normal.z;
    info->ours_dwdy=-ours_normal.y/ours_normal.z;
    info->ours_w0=verts[0].rhw-info->ours_dwdx*verts[0].m_Vec.x-info->ours_dwdy*verts[0].m_Vec.y;
    info->ours_dw16=info->ours_dwdx*16;

    ours_u[0]=verts[0].tu*g_uMul*verts[0].rhw;
    ours_u[1]=verts[1].tu*g_uMul*verts[1].rhw;
    ours_u[2]=verts[2].tu*g_uMul*verts[2].rhw;
    VEC_SET(ours_delta[0],ours_edges[0].x,ours_edges[0].y,ours_u[1]-ours_u[0]);
    VEC_SET(ours_delta[1],ours_edges[1].x,ours_edges[1].y,ours_u[2]-ours_u[0]);
    VEC_CROSS(ours_normal,ours_delta[0],ours_delta[1]);
    VEC_NORM(ours_normal);
    info->ours_dudx=-ours_normal.x/ours_normal.z;
    info->ours_dudy=-ours_normal.y/ours_normal.z;
    info->ours_u0=ours_u[0]-info->ours_dudx*verts[0].m_Vec.x-info->ours_dudy*verts[0].m_Vec.y;
    info->ours_du16=info->ours_dudx*16;

    ours_v[0]=verts[0].tv*g_vMul*verts[0].rhw;
    ours_v[1]=verts[1].tv*g_vMul*verts[1].rhw;
    ours_v[2]=verts[2].tv*g_vMul*verts[2].rhw;
    VEC_SET(ours_delta[0],ours_edges[0].x,ours_edges[0].y,ours_v[1]-ours_v[0]);
    VEC_SET(ours_delta[1],ours_edges[1].x,ours_edges[1].y,ours_v[2]-ours_v[0]);
    VEC_CROSS(ours_normal,ours_delta[0],ours_delta[1]);
    VEC_NORM(ours_normal);
    info->ours_dvdx=-ours_normal.x/ours_normal.z;
    info->ours_dvdy=-ours_normal.y/ours_normal.z;
    info->ours_v0=ours_v[0]-info->ours_dvdx*verts[0].m_Vec.x-info->ours_dvdy*verts[0].m_Vec.y;
    info->ours_dv16=info->ours_dvdx*16;
}

// ELF sideCoords and texInfo, 0x40050 and 0x43ed0.
void r_RasterizePoly(TLVertex *verts,int count,WORD color,uint8 alpha,int shift,ScanFunc draw)
{
    static EdgeCoord_t sideCoords[2000];
    static ScanInfo_t texInfo;
    int ours_min,ours_max;
    r_SetupTexInfo(verts,count,&texInfo);
    r_CalcSpans(verts,count,sideCoords,&ours_min,&ours_max);
    if(ours_max>ours_min) draw(sideCoords,ours_min,ours_max,color,alpha,shift,&texInfo);
}
