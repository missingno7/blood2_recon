// Mac SW-Renderer r_GetSpriteMipmap. Soft 2.1 calls this at 1df22 and
// expands the same descending distance thresholds at 1f6c6.
extern float g_SpriteDists[3];
#ifndef SOFT_MIP_EXTERNAL
inline
#endif
int r_GetSpriteMipmap(float distance)
{
    if(distance > g_SpriteDists[2]) return 3;
    if(distance > g_SpriteDists[1]) return 2;
    if(distance > g_SpriteDists[0]) return 1;
    return 0;
}

