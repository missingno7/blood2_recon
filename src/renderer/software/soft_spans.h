#ifndef SOFT_SPANS_H
#define SOFT_SPANS_H
// Field names inferred from r_SetupTexInfo and the scan callbacks.
struct EdgeCoord_t { float x, shade; };
struct ScanInfo_t
{
    float dzdx, dzdy, z0;
    uint32 depthStep;
    float dOneOverZdx, dOneOverZdy, dOneOverZdx16, oneOverZ0;
    float dUOverZdx, dUOverZdy, uOverZ0;
    float dVOverZdx, dVOverZdy, vOverZ0;
    float dUOverZdx16, dVOverZdx16;
};
typedef void (*ScanFunc)(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawTRW(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawTRWC(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawFRW(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_RasterizePoly(TLVertex *, int, WORD, uint8, int, ScanFunc);
struct WorldPoly_t;
void r_RasterizePoly2(WorldPoly_t *, TLVertex *, int, WORD, uint8, int, ScanFunc);

extern int g_nStippleShift;

#endif
