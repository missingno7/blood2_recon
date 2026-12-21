// Native LT1 surface-effect registration record, shared with the world/shell consumer.
// Field offsets0/4/8/c/10 are measured; text follows existing reconstructed world header.
#ifndef ENGINE_SURFACE_EFFECT_LT1_H
#define ENGINE_SURFACE_EFFECT_LT1_H
typedef struct SurfaceEffectReg_t
{
    void*           (*InitEffect)(SurfaceData *pSurfaceData, int argc, char **argv);   // +0x00
    int             (*UpdateEffect)(SurfaceData *pSurfaceData, void *pData);           // +0x04
    void            (*TermEffect)(void *pData);                                        // +0x08
    struct SurfaceEffectReg_t *m_pNext;                                                // +0x0c
    char            m_Name[1];                                                         // +0x10
} SurfaceEffectReg;
#endif
