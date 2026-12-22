#ifndef SOFT_SPANS_H
#define SOFT_SPANS_H
struct EdgeCoord_t;
struct ScanInfo_t;
typedef void (*ScanFunc)(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawTRW(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_DrawFRW(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);
void r_RasterizePoly(TLVertex *, int, WORD, uint8, int, ScanFunc);

#endif
