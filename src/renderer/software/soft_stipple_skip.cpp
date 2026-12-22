// SWStippleSkip.cpp in the Shogo Mac renderer. Each pattern records the lengths
// of the draw and skip runs at each starting pixel.
#include <string.h>
#include "r_common.h"
#include "soft_stipple.h"

_SWStippleSkipPattern *CSWStippleSkip::s_pStippleMap[100];
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_0;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_3;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_6;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_12;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_25;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_37;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_50;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_62;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_75;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_87;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_93;
_SWStippleSkipPattern CSWStippleSkip::s_stipple_skip_100;

CSWStippleSkip::~CSWStippleSkip() {}

void CSWStippleSkip::SetupStippleMap(int begin, int end, _SWStippleSkipPattern *pattern)
{
    for (int i = begin; i < end; ++i)
        s_pStippleMap[i] = pattern;
}

CSWStippleSkip::CSWStippleSkip()
{
    SetupStippleMap(0, 3, &s_stipple_skip_0);
    SetupStippleMap(3, 6, &s_stipple_skip_3);
    SetupStippleMap(6, 12, &s_stipple_skip_6);
    SetupStippleMap(12, 25, &s_stipple_skip_12);
    SetupStippleMap(25, 37, &s_stipple_skip_25);
    SetupStippleMap(37, 50, &s_stipple_skip_37);
    SetupStippleMap(50, 62, &s_stipple_skip_50);
    SetupStippleMap(62, 75, &s_stipple_skip_62);
    SetupStippleMap(75, 87, &s_stipple_skip_75);
    SetupStippleMap(87, 93, &s_stipple_skip_87);
    SetupStippleMap(93, 100, &s_stipple_skip_93);
    InitStipplePatterns();
}

void CSWStippleSkip::SetupStipplePixel(uint8 *draw, uint8 *skip, uint8 *row, int startX)
{
    int x = startX;
    int run = 0;

    while (x < 8 && row[x] != ' ')
    {
        ++x;
        ++run;
    }
    *draw = (uint8)run;

    run = 0;
    while (x < 8 && row[x] == ' ')
    {
        ++x;
        ++run;
    }
    *skip = (uint8)run;
}

void CSWStippleSkip::SetupStipplePattern(_SWStippleSkipPattern *out, uint8 pattern[8][8])
{
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            SetupStipplePixel(&out->draw[y][x], &out->skip[y][x], pattern[y], x);
}

void CSWStippleSkip::InitStipplePatterns()
{
    // Eight packed rows plus space for the final string terminator.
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
