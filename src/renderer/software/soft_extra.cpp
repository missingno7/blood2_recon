// Soft 2.1 0x141d0 and 0x14210. Names from Shogo soft.ren.
#include <stdlib.h>
#include "soft_scanline.h"
#include "r_object_queues.h"
#define ASSERT(exp)
#include "struct_bank.h"

extern uint32 *g_ZBuffer;
extern int g_ZBufferPitch; // soft_draw.cpp, +0x40044
extern StructBank g_SLEdgeStructBank, g_SLPolygonStructBank;
void d3d_FreePaletteTables();
void d3d_TermObjectModules();
void r_DrawCommonTerm();
void r_TermTagNodes();

void r_InternalTermExtra()
{
    if(g_ZBuffer)
    {
        free(g_ZBuffer);
        g_ZBuffer = 0;
    }
    g_ZBufferPitch = 0;
    d3d_FreePaletteTables();
}

void r_TermExtra()
{
    d3d_TermObjectModules();
    r_DrawCommonTerm();
    r_TermTagNodes();
    if(g_pEdgeTable)
    {
        g_pEdgeTable->Term();
        delete g_pEdgeTable;
        g_pEdgeTable = 0;
    }
    sb_Term(&g_DLinkBank);
    sb_Term(&g_SLEdgeStructBank);
    sb_Term(&g_SLPolygonStructBank);
}
