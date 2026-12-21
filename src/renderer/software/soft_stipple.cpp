// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: software stipple unit; precise original filename is unestablished.
// Seed: none. OURS: binary-derived source, names supported by Shogo Linux symbols.
// Verification: scripts/build_renderer.py, soft.ren 2.1 and SDK 24.2a.
// Constructors/destructors are EXACT_MATCH; InitStipplePatterns and the emitted private helpers remain UNPROVEN.
// OURS: class/member representations; Shogo names do not establish every original declaration.
// The 100-entry selector maps and 8x8 draw/skip tables follow the observed constructor and rasterizer accesses.
#include <string.h>
typedef unsigned char uint8;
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
uint8 CSWStipple::s_stipple_3[8] = { 0x00, 0x20, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00 };
uint8 CSWStipple::s_stipple_6[8] = { 0x20, 0x00, 0x02, 0x00, 0x80, 0x00, 0x08, 0x00 };
uint8 CSWStipple::s_stipple_12[8] = { 0x20, 0x02, 0x80, 0x08, 0x20, 0x02, 0x80, 0x08 };
uint8 CSWStipple::s_stipple_25[8] = { 0x44, 0x11, 0x44, 0x11, 0x44, 0x11, 0x44, 0x11 };
uint8 CSWStipple::s_stipple_37[8] = { 0xaa, 0x44, 0xaa, 0x11, 0xaa, 0x44, 0xaa, 0x11 };
uint8 CSWStipple::s_stipple_50[8] = { 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa };
uint8 CSWStipple::s_stipple_62[8] = { 0x55, 0xbb, 0x55, 0xee, 0xbb, 0xee, 0xbb, 0xee };
uint8 CSWStipple::s_stipple_75[8] = { 0xbb, 0xee, 0xbb, 0xee, 0xbb, 0xee, 0xbb, 0xee };
uint8 CSWStipple::s_stipple_87[8] = { 0xdf, 0xfd, 0x7f, 0xf7, 0xdf, 0xfd, 0x7f, 0xf7 };
uint8 CSWStipple::s_stipple_93[8] = { 0xff, 0xdf, 0xff, 0xff, 0xff, 0xfd, 0xff, 0xff };
uint8 CSWStipple::s_stipple_100[8] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

uint8 *CSWStipple::m_pStippleMap[100];
CSWStipple::~CSWStipple() {}
void CSWStipple::SetupStippleMap(int begin, int end, uint8 *pattern)
{
 for(int i=begin; i<end; ++i) m_pStippleMap[i]=pattern;
}
CSWStipple::CSWStipple()
{
 SetupStippleMap(0,4,s_stipple_3);
 SetupStippleMap(4,9,s_stipple_6);
 SetupStippleMap(9,19,s_stipple_12);
 SetupStippleMap(19,31,s_stipple_25);
 SetupStippleMap(31,44,s_stipple_37);
 SetupStippleMap(44,56,s_stipple_50);
 SetupStippleMap(56,68,s_stipple_62);
 SetupStippleMap(68,81,s_stipple_75);
 SetupStippleMap(81,90,s_stipple_87);
 SetupStippleMap(90,96,s_stipple_93);
 SetupStippleMap(96,100,s_stipple_100);
}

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
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_0;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_3;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_6;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_12;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_25;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_37;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_50;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_62;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_75;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_87;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_93;
SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_100;

SWStippleSkipPattern *CSWStippleSkip::s_pStippleMap[100];
CSWStippleSkip::~CSWStippleSkip() {}
void CSWStippleSkip::SetupStippleMap(int begin, int end, SWStippleSkipPattern *pattern)
{
 for(int i=begin; i<end; ++i) s_pStippleMap[i]=pattern;
}
CSWStippleSkip::CSWStippleSkip()
{
 SetupStippleMap(0,3,&s_stipple_skip_0);
 SetupStippleMap(3,6,&s_stipple_skip_3);
 SetupStippleMap(6,12,&s_stipple_skip_6);
 SetupStippleMap(12,25,&s_stipple_skip_12);
 SetupStippleMap(25,37,&s_stipple_skip_25);
 SetupStippleMap(37,50,&s_stipple_skip_37);
 SetupStippleMap(50,62,&s_stipple_skip_50);
 SetupStippleMap(62,75,&s_stipple_skip_62);
 SetupStippleMap(75,87,&s_stipple_skip_75);
 SetupStippleMap(87,93,&s_stipple_skip_87);
 SetupStippleMap(93,100,&s_stipple_skip_93);
 InitStipplePatterns();
}

void CSWStippleSkip::SetupStipplePixel(uint8 *draw, uint8 *skip, uint8 *row, int x)
{
 int run=0;
 while(x < 8 && row[x] != ' ') { ++x; ++run; }
 *draw=(uint8)run;
 run=0;
 while(x < 8 && row[x] == ' ') { ++x; ++run; }
 *skip=(uint8)run;
}
void CSWStippleSkip::SetupStipplePattern(SWStippleSkipPattern *out, uint8 pattern[8][8])
{
 for(int y=0; y<8; ++y)
  for(int x=0; x<8; ++x)
   SetupStipplePixel(&out->draw[y][x], &out->skip[y][x], pattern[y], x);
}
void CSWStippleSkip::InitStipplePatterns()
{
 // OURS: packed eight-byte rows with a spare row for strcpy's final terminator.
 // The target reserves 72 bytes here; its exact original array declaration is uncertain.
 uint8 pattern[9][8];
 strcpy((char*)pattern[0], "        ");
 strcpy((char*)pattern[1], "        ");
 strcpy((char*)pattern[2], "        ");
 strcpy((char*)pattern[3], "        ");
 strcpy((char*)pattern[4], "        ");
 strcpy((char*)pattern[5], "        ");
 strcpy((char*)pattern[6], "        ");
 strcpy((char*)pattern[7], "        ");
 SetupStipplePattern(&s_stipple_skip_0, pattern);
 strcpy((char*)pattern[0], "        ");
 strcpy((char*)pattern[1], "        ");
 strcpy((char*)pattern[2], "  *     ");
 strcpy((char*)pattern[3], "        ");
 strcpy((char*)pattern[4], "        ");
 strcpy((char*)pattern[5], "      * ");
 strcpy((char*)pattern[6], "        ");
 strcpy((char*)pattern[7], "        ");
 SetupStipplePattern(&s_stipple_skip_3, pattern);
 strcpy((char*)pattern[0], "  *     ");
 strcpy((char*)pattern[1], "        ");
 strcpy((char*)pattern[2], "      * ");
 strcpy((char*)pattern[3], "        ");
 strcpy((char*)pattern[4], "*       ");
 strcpy((char*)pattern[5], "        ");
 strcpy((char*)pattern[6], "    *   ");
 strcpy((char*)pattern[7], "        ");
 SetupStipplePattern(&s_stipple_skip_6, pattern);
 strcpy((char*)pattern[0], "  *     ");
 strcpy((char*)pattern[1], "      * ");
 strcpy((char*)pattern[2], "*       ");
 strcpy((char*)pattern[3], "    *   ");
 strcpy((char*)pattern[4], "  *     ");
 strcpy((char*)pattern[5], "      * ");
 strcpy((char*)pattern[6], "*       ");
 strcpy((char*)pattern[7], "     *  ");
 SetupStipplePattern(&s_stipple_skip_12, pattern);
 strcpy((char*)pattern[0], " *   *  ");
 strcpy((char*)pattern[1], "   *   *");
 strcpy((char*)pattern[2], " *   *  ");
 strcpy((char*)pattern[3], "   *   *");
 strcpy((char*)pattern[4], " *   *  ");
 strcpy((char*)pattern[5], "   *   *");
 strcpy((char*)pattern[6], " *   *  ");
 strcpy((char*)pattern[7], "   *   *");
 SetupStipplePattern(&s_stipple_skip_25, pattern);
 strcpy((char*)pattern[0], "* * * * ");
 strcpy((char*)pattern[1], " *   *  ");
 strcpy((char*)pattern[2], "* * * * ");
 strcpy((char*)pattern[3], "   *   *");
 strcpy((char*)pattern[4], "* * * * ");
 strcpy((char*)pattern[5], " *   *  ");
 strcpy((char*)pattern[6], "* * * * ");
 strcpy((char*)pattern[7], "   *   *");
 SetupStipplePattern(&s_stipple_skip_37, pattern);
 strcpy((char*)pattern[0], "* * * * ");
 strcpy((char*)pattern[1], " * * * *");
 strcpy((char*)pattern[2], "* * * * ");
 strcpy((char*)pattern[3], " * * * *");
 strcpy((char*)pattern[4], "* * * * ");
 strcpy((char*)pattern[5], " * * * *");
 strcpy((char*)pattern[6], "* * * * ");
 strcpy((char*)pattern[7], " * * * *");
 SetupStipplePattern(&s_stipple_skip_50, pattern);
 strcpy((char*)pattern[0], " * * * *");
 strcpy((char*)pattern[1], "* *** **");
 strcpy((char*)pattern[2], " * * * *");
 strcpy((char*)pattern[3], "*** *** ");
 strcpy((char*)pattern[4], " * * * *");
 strcpy((char*)pattern[5], "* *** **");
 strcpy((char*)pattern[6], " * * * *");
 strcpy((char*)pattern[7], "*** *** ");
 SetupStipplePattern(&s_stipple_skip_62, pattern);
 strcpy((char*)pattern[0], "* *** **");
 strcpy((char*)pattern[1], "*** *** ");
 strcpy((char*)pattern[2], "* *** **");
 strcpy((char*)pattern[3], "*** *** ");
 strcpy((char*)pattern[4], "* *** **");
 strcpy((char*)pattern[5], "*** *** ");
 strcpy((char*)pattern[6], "* *** **");
 strcpy((char*)pattern[7], "*** *** ");
 SetupStipplePattern(&s_stipple_skip_75, pattern);
 strcpy((char*)pattern[0], "** *****");
 strcpy((char*)pattern[1], "****** *");
 strcpy((char*)pattern[2], " *******");
 strcpy((char*)pattern[3], "**** ***");
 strcpy((char*)pattern[4], "** *****");
 strcpy((char*)pattern[5], "****** *");
 strcpy((char*)pattern[6], " *******");
 strcpy((char*)pattern[7], "**** ***");
 SetupStipplePattern(&s_stipple_skip_87, pattern);
 strcpy((char*)pattern[0], "********");
 strcpy((char*)pattern[1], "** *****");
 strcpy((char*)pattern[2], "********");
 strcpy((char*)pattern[3], "********");
 strcpy((char*)pattern[4], "********");
 strcpy((char*)pattern[5], "****** *");
 strcpy((char*)pattern[6], "********");
 strcpy((char*)pattern[7], "********");
 SetupStipplePattern(&s_stipple_skip_93, pattern);
 strcpy((char*)pattern[0], "********");
 strcpy((char*)pattern[1], "********");
 strcpy((char*)pattern[2], "********");
 strcpy((char*)pattern[3], "********");
 strcpy((char*)pattern[4], "********");
 strcpy((char*)pattern[5], "********");
 strcpy((char*)pattern[6], "********");
 strcpy((char*)pattern[7], "********");
 SetupStipplePattern(&s_stipple_skip_100, pattern);
}
