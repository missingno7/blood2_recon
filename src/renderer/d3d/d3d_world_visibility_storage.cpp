// OURS: world visibility pointer-queue lifetime/storage owner.
// Native B2 startup40760/73 and destructor407b0/45 operate a12-byte
// CMoArray<WorldPoly_t*> with wanted cache500. The released ordinary template
// supplies Clear/Init/Term and compiler-generated C++ startup/atexit machinery.
// Original TU boundary/name unknown; this is no fixed placement/entry claim.
#include "r_common.h"
#define ASSERT(exp)
#include "libraries/stdlith/renderer/Dynarray.h"
struct WorldPoly_t;
CMoArray<WorldPoly_t *> g_QueuedWorldPolies(500);
typedef char OursWorldQueueSize[(sizeof(g_QueuedWorldPolies)==12)?1:-1];
