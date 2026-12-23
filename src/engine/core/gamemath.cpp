// Reconstructed source, not original Monolith source.
// Octant lookup and Math initialization.
// The file name follows Jupiter runtime/shared/src/gamemath.cpp.
// Shogo Linux names the Math methods and globals. Blood II types are OURS.
#include "bdefs.h"
#include "gamemath.h"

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

// Shogo Linux and Jupiter have this routine. Only its constants link into Blood II.
float Math::ATan2(float x, float y)
{
    float answer;
    uint8 octant;

    if(x == 0)
    {
        if(y == 0)
            return 0.0f;
        else if(y > 0)
            return MATH_HALFPI;
        else
            return MATH_PI + MATH_HALFPI;
    }

    if(y == 0)
    {
        if(x > 0)
            return 0.0f;
        else
            return MATH_PI;
    }

    octant = g_OctantLookup[x > 0][y > 0][DABS(x) > DABS(y)];
    switch(octant)
    {
        case 0:
            answer = y / x;
            break;
        case 1:
            answer = 1 - x / y;
            break;
        case 2:
            answer = DABS(x) / y;
            break;
        case 3:
            answer = 1 - y / DABS(x);
            break;
        case 4:
            answer = y / x;
            break;
        case 5:
            answer = 1 - x / y;
            break;
        case 6:
            answer = x / DABS(y);
            break;
        default:
            answer = 1 - DABS(y) / x;
            break;
    }

    answer += octant;
    answer = (answer * MATH_CIRCLE) / 8;
    return answer;
}
