#ifndef SOFT_STIPPLE_H
#define SOFT_STIPPLE_H
struct _SWStippleSkipPattern { uint8 draw[8][8], skip[8][8]; };

// Each opacity range selects eight row masks.
class CSWStipple
{
public:
    CSWStipple();
    virtual ~CSWStipple();
    void SetupStippleMap(int begin, int end, uint8 *pattern);
    uint8 *m_pattern;
    uint8 m_row;
    // Shogo Mac SW-Renderer 6738, 7c7c, 7c34. Each pattern repeats every eight pixels.
    void SetAlpha(uint8 alpha) { m_pattern = m_pStippleMap[(alpha * 100) / 256]; }
    void SetScanLine(int y) { m_row = m_pattern[y & 7]; }
    int IsPointOn(unsigned long x) { return m_row & (1 << (x & 7)); }
    static uint8 s_stipple_0[8];
    static uint8 s_stipple_3[8];
    static uint8 s_stipple_6[8];
    static uint8 s_stipple_12[8];
    static uint8 s_stipple_25[8];
    static uint8 s_stipple_37[8];
    static uint8 s_stipple_50[8];
    static uint8 s_stipple_62[8];
    static uint8 s_stipple_75[8];
    static uint8 s_stipple_87[8];
    static uint8 s_stipple_93[8];
    static uint8 s_stipple_100[8];
    static uint8 *m_pStippleMap[100];
};

class CSWStippleSkip
{
public:
    CSWStippleSkip();
    virtual ~CSWStippleSkip();
    void SetupStippleMap(int begin, int end, _SWStippleSkipPattern *pattern);
    _SWStippleSkipPattern *m_pattern;
    uint8 *m_draw, *m_skip;
    void InitStipplePatterns();
    void SetupStipplePattern(_SWStippleSkipPattern *out, uint8 pattern[8][8]);
    void SetupStipplePixel(uint8 *draw, uint8 *skip, uint8 *row, int x);
    static _SWStippleSkipPattern s_stipple_skip_0;
    static _SWStippleSkipPattern s_stipple_skip_3;
    static _SWStippleSkipPattern s_stipple_skip_6;
    static _SWStippleSkipPattern s_stipple_skip_12;
    static _SWStippleSkipPattern s_stipple_skip_25;
    static _SWStippleSkipPattern s_stipple_skip_37;
    static _SWStippleSkipPattern s_stipple_skip_50;
    static _SWStippleSkipPattern s_stipple_skip_62;
    static _SWStippleSkipPattern s_stipple_skip_75;
    static _SWStippleSkipPattern s_stipple_skip_87;
    static _SWStippleSkipPattern s_stipple_skip_93;
    static _SWStippleSkipPattern s_stipple_skip_100;
    static _SWStippleSkipPattern *s_pStippleMap[100];
};
#endif
