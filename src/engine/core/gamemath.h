// LT1 Math declarations, based on Jupiter gamemath.h and Shogo Linux.
#ifndef ENGINE_GAMEMATH_H
#define ENGINE_GAMEMATH_H

class Math
{
public:
    Math();
    ~Math();

    // Returns the angle in [0, MATH_CIRCLE].
    static float ATan2(float x, float y);
};

#endif
