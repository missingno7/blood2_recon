// Lit sprites add grid light and dynamic light to the scene-scaled colour and clamp it to 0-255.
// FLAG_NOLIGHT uses the scene-scaled colour without clamping. d3d.ren 2.1 RVA 0x2e4c0.
#ifdef RENDERER_SOFT
// Software rounds directly to a byte. Shogo Mac and Linux use the same path.
#define SPRITE_CHANNEL(v) ((uint8)(v))
#else
#define SPRITE_CHANNEL(v) ((uint8)RoundFloatToInt(v))
#endif
static inline void r_GetSpriteColor(DObject *pObject, RGBColor *pColor, DVector *pUnused)
{
    DVector add, c;
    DRGBColor lightRGB;
    pColor->rgb.a=pObject->m_ColorA;
    if(pObject->m_Flags & FLAG_NOLIGHT)
    {
        pColor->rgb.r=SPRITE_CHANNEL((float)pObject->m_ColorR*g_GlobalLightScale.x);
        pColor->rgb.g=SPRITE_CHANNEL((float)pObject->m_ColorG*g_GlobalLightScale.y);
        pColor->rgb.b=SPRITE_CHANNEL((float)pObject->m_ColorB*g_GlobalLightScale.z);
    }
    else
    {
        w_GetLightVal(&g_pMainWorld->m_LightTable,&pObject->m_Pos,&lightRGB);
        r_CalcLightAdd(pObject,&add);
        c.x=(float)pObject->m_ColorR*g_GlobalLightScale.x+(float)lightRGB.r+add.x;
        c.x=c.x<0.0f ? 0.0f : (c.x>255.0f ? 255.0f : c.x);
        c.y=(float)pObject->m_ColorG*g_GlobalLightScale.y+(float)lightRGB.g+add.y;
        c.y=c.y<0.0f ? 0.0f : (c.y>255.0f ? 255.0f : c.y);
        c.z=(float)pObject->m_ColorB*g_GlobalLightScale.z+(float)lightRGB.b+add.z;
        c.z=c.z<0.0f ? 0.0f : (c.z>255.0f ? 255.0f : c.z);
        pColor->rgb.r=SPRITE_CHANNEL(c.x); pColor->rgb.g=SPRITE_CHANNEL(c.y); pColor->rgb.b=SPRITE_CHANNEL(c.z);
    }
}
#undef SPRITE_CHANNEL
