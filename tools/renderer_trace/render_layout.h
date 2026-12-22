#ifndef RENDERER_TRACE_LAYOUT_H
#define RENDERER_TRACE_LAYOUT_H

#include <stddef.h>
#include "r_slots.h"
#include "r_scene.h"

// The x86 thunks treat the contiguous function slots as pointer-sized cells.
inline void **RenderSlots(RenderStruct *pRender)
{
    return reinterpret_cast<void **>(&pRender->Init);
}

#endif
