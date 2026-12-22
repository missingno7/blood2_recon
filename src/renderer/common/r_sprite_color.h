// B2 0x2e4c0: the sprite colour (static inline: its out-of-line copy takes -Qip register arguments and, compiled with
// the default heuristic only, calls w_GetLightVal; r_DrawSprite expands both). Lit sprites add the light-grid sample
// and the dynamic-light add to the object colour scaled by the scene's GlobalLightScale (0x10052a34..3c), clamped to
// 0..255; FLAG_NOLIGHT gives the scaled object colour unclamped. The third argument (the camera-space position) is
// not read. The FLAG_NOLIGHT case is tested first: native jumps to it out of line (then-part) and its rounding
// temporaries take the lowest frame slots (first defined).
#ifdef RENDERER_SOFT
// Mac and Linux software colour helper. 1dde7 and 1de28 use direct
// byte conversion (fistp qword), unlike the D3D fld/fistp helper.
#define r_SpriteColor r_GetSpriteColor
#define SPRITE_CHANNEL(v) ((uint8)(v))
#else
#define SPRITE_CHANNEL(v) ((uint8)RoundFloatToInt(v))
#endif
static
#ifndef SOFT_SPRITE_DRAW
inline
#endif
void r_SpriteColor(SpriteInstance_t *pInstance, TLRGB *pColor, DVector *pUnused)
{
    DVector add, c;
    SpriteRGB lightRGB;
    pColor->a=pInstance->m_Color.a;
    if(pInstance->m_Flags & FLAG_NOLIGHT)
    {
        pColor->r=SPRITE_CHANNEL((float)pInstance->m_Color.r*g_GlobalLightScale.x);
        pColor->g=SPRITE_CHANNEL((float)pInstance->m_Color.g*g_GlobalLightScale.y);
        pColor->b=SPRITE_CHANNEL((float)pInstance->m_Color.b*g_GlobalLightScale.z);
    }
    else
    {
        w_GetLightVal(&((SpriteMainWorld *)g_pMainWorld)->m_LightTable,&pInstance->m_Position,&lightRGB);
        r_CalcLightAdd((LTObject *)pInstance,&add);
        c.x=(float)pInstance->m_Color.r*g_GlobalLightScale.x+(float)lightRGB.r+add.x;
        c.x=c.x<0.0f ? 0.0f : (c.x>255.0f ? 255.0f : c.x);
        c.y=(float)pInstance->m_Color.g*g_GlobalLightScale.y+(float)lightRGB.g+add.y;
        c.y=c.y<0.0f ? 0.0f : (c.y>255.0f ? 255.0f : c.y);
        c.z=(float)pInstance->m_Color.b*g_GlobalLightScale.z+(float)lightRGB.b+add.z;
        c.z=c.z<0.0f ? 0.0f : (c.z>255.0f ? 255.0f : c.z);
        pColor->r=SPRITE_CHANNEL(c.x); pColor->g=SPRITE_CHANNEL(c.y); pColor->b=SPRITE_CHANNEL(c.z);
    }
}
#undef SPRITE_CHANNEL
