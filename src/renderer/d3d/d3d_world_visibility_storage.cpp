// g_VisiblePolies: a StdLith CMoArray<WorldPoly_t*> with a wanted cache of 500 (12 bytes). Its static constructor and
// destructor are d3d.ren 2.1 0x40760/0x40773 and 0x407b0/0x407f5. The file that held it originally is unknown.
#include "r_common.h"
#define ASSERT(exp)
#include "libraries/stdlith/renderer/Dynarray.h"
#include "d3d_gouraud_light_api.h"
CMoArray<WorldPoly_t *> g_VisiblePolies(500);
uint32 g_nVisiblePolies;
typedef char OursWorldQueueSize[(sizeof(g_VisiblePolies)==12)?1:-1];
