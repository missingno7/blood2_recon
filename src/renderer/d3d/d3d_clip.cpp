// Software SDK 24.2a plain TLVertex clippers at 0x63f0..0x74af.
#include "r_common.h"
#include "ours_lt1_view_params.h"
#include "basetypes_de.h"
#include "3d_ops.h"

// SDK 24.2a retains the plain clippers here. Retail uses the native DoClip instances in drawmodel.cpp.
#ifdef D3D_SDK242
#define D3D_CLIPPER_OUT_OF_LINE
#include "d3d_clipper.h"
#endif
