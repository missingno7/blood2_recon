// The selector maps opacity to an 8x8 repeating coverage pattern.
#include "r_common.h"
#include "soft_stipple.h"

uint8 *CSWStipple::m_pStippleMap[100];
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

CSWStipple::~CSWStipple() {}

void CSWStipple::SetupStippleMap(int begin, int end, uint8 *pattern)
{
    for (int i = begin; i < end; ++i)
        m_pStippleMap[i] = pattern;
}

CSWStipple::CSWStipple()
{
    SetupStippleMap(0, 4,s_stipple_3);
    SetupStippleMap(4, 9,s_stipple_6);
    SetupStippleMap(9, 19,s_stipple_12);
    SetupStippleMap(19, 31,s_stipple_25);
    SetupStippleMap(31, 44,s_stipple_37);
    SetupStippleMap(44, 56,s_stipple_50);
    SetupStippleMap(56, 68,s_stipple_62);
    SetupStippleMap(68, 81,s_stipple_75);
    SetupStippleMap(81, 90,s_stipple_87);
    SetupStippleMap(90, 96,s_stipple_93);
    SetupStippleMap(96, 100,s_stipple_100);
}
