#ifndef R_TEXCOORD_POLICY_H
#define R_TEXCOORD_POLICY_H

// Leave texture coordinates unchanged. Shogo Mac uses this policy for clip and projection templates.
class TCoord_NoTranslate
{
public:
    template<class V> static void HandleTCoords(V *) {}
};

#endif
