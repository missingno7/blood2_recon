// Start state of a scanline polygon. File name and member names OURS. Shogo for Linux names the function and has it
// in an object of its own, between the edge table and the renderer class.

#include "soft_scanline.h"

void SLPolygonInit(_SLPolygon *p, int)
{
    p->active = 0;
    p->link = 0;
    p->edges[0] = 0;
    p->edges[1] = 0;
}
