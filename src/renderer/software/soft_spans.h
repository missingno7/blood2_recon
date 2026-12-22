#ifndef SOFT_SPANS_H
#define SOFT_SPANS_H
// Field names inferred from r_SetupTexInfo and the scan callbacks.
struct EdgeCoord_t { float x, ours_shade; };
struct ScanInfo_t
{
    float dzdx, dzdy, z0;
    uint32 step;
    float ours_dwdx, ours_dwdy, ours_dw16, ours_w0;
    float ours_dudx, ours_dudy, ours_u0;
    float ours_dvdx, ours_dvdy, ours_v0;
    float ours_du16, ours_dv16;
};
typedef void (*ScanFunc)(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawTRW(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawTRWC(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawFRW(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_RasterizePoly(TLVertex *, int, WORD, uint8, int, ScanFunc);

#endif
