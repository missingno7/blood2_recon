// LT1 GameMath, reconstructed subset. File name follows Jupiter runtime/shared/src.
// Shogo Linux server.dll __4Math, _._4Math, g_Math, g_OctantLookup (8 bytes).
// Server.dll 0xe261 registers the empty destructor and calls the constructor
// at 0xe28b before gr_SetupTransformation. OURS comments and LT1 type mapping.
#include "bdefs.h"

// Local view of Math. The inline angle functions are used in impl_common.cpp.
class Math
{
public:
    Math();
    ~Math();
};

static uint8 g_OctantLookup[2][2][2];
Math g_Math;

Math::Math()
{
    // Jupiter gamemath.cpp indexes by positive x, positive y, then |x| > |y|.
    g_OctantLookup[TRUE ][TRUE ][TRUE ] = 0;
    g_OctantLookup[TRUE ][TRUE ][FALSE] = 1;
    g_OctantLookup[FALSE][TRUE ][FALSE] = 2;
    g_OctantLookup[FALSE][TRUE ][TRUE ] = 3;
    g_OctantLookup[FALSE][FALSE][TRUE ] = 4;
    g_OctantLookup[FALSE][FALSE][FALSE] = 5;
    g_OctantLookup[TRUE ][FALSE][FALSE] = 6;
    g_OctantLookup[TRUE ][FALSE][TRUE ] = 7;
}

Math::~Math()
{
}
