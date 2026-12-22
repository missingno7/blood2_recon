#ifndef SOFT_STIPPLE_H
#define SOFT_STIPPLE_H
struct SWStippleSkipPattern { uint8 draw[8][8], skip[8][8]; };

// OURS: eight row bit masks per opacity; CSWStipple name from Shogo symbols.
class CSWStipple {
public:
 CSWStipple();
 virtual ~CSWStipple();
 void SetupStippleMap(int begin, int end, uint8 *pattern);
 static uint8 *m_pStippleMap[100];
 uint8 *m_pattern;
 uint8 m_row;
 // Shogo Mac SW-Renderer 6738, 7c7c, 7c34. Each pattern repeats every eight pixels.
 void SetAlpha(uint8 alpha) { m_pattern = m_pStippleMap[(alpha * 100) / 256]; }
 void SetScanLine(int y) { m_row = m_pattern[y & 7]; }
 int IsPointOn(unsigned long x) { return m_row & (1 << (x & 7)); }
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
};
class CSWStippleSkip {
public:
 CSWStippleSkip();
 virtual ~CSWStippleSkip();
 void SetupStippleMap(int begin, int end, SWStippleSkipPattern *pattern);
 static SWStippleSkipPattern *s_pStippleMap[100];
 SWStippleSkipPattern *m_pattern;
 uint8 *m_draw, *m_skip;
 void InitStipplePatterns();
 void SetupStipplePattern(SWStippleSkipPattern *out, uint8 pattern[8][8]);
 void SetupStipplePixel(uint8 *draw, uint8 *skip, uint8 *row, int x);
 static SWStippleSkipPattern s_stipple_skip_0;
 static SWStippleSkipPattern s_stipple_skip_3;
 static SWStippleSkipPattern s_stipple_skip_6;
 static SWStippleSkipPattern s_stipple_skip_12;
 static SWStippleSkipPattern s_stipple_skip_25;
 static SWStippleSkipPattern s_stipple_skip_37;
 static SWStippleSkipPattern s_stipple_skip_50;
 static SWStippleSkipPattern s_stipple_skip_62;
 static SWStippleSkipPattern s_stipple_skip_75;
 static SWStippleSkipPattern s_stipple_skip_87;
 static SWStippleSkipPattern s_stipple_skip_93;
 static SWStippleSkipPattern s_stipple_skip_100;
};
#endif
