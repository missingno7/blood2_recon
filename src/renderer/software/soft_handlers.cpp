// Blood II 2.1 software handler table, RVA 0x379e0.
#include "r_object_types.h"
#include "r_object_queues.h"

extern void r_InitModelDraw();
extern void r_TermModelDraw();
extern void r_ModelPreFrame();
extern void d3d_ProcessModel(DObject *);
extern void d3d_ProcessWorldModel(DObject *);
extern void d3d_SpritePreFrame();
extern void d3d_ProcessSprite(DObject *);
extern void r_ProcessLight(DObject *);
extern void r_ParticlePreFrame();
extern void r_ProcessParticles(DObject *);
extern void r_InitPolyGridDraw();
extern void r_TermPolyGridDraw();
extern void d3d_PolyGridPreFrame();
extern void d3d_ProcessPolyGrid(DObject *);

ObjectHandler g_ObjectHandlers[10] =
{
    {0, 0, 0, 0, 0},
    {r_InitModelDraw, r_TermModelDraw, 0, r_ModelPreFrame, d3d_ProcessModel},
    {0, 0, 0, 0, d3d_ProcessWorldModel},
    {0, 0, 0, d3d_SpritePreFrame, d3d_ProcessSprite},
    {0, 0, 0, 0, r_ProcessLight},
    {0, 0, 0, 0, 0},
    {0, 0, 0, r_ParticlePreFrame, r_ProcessParticles},
    {r_InitPolyGridDraw, r_TermPolyGridDraw, 0, d3d_PolyGridPreFrame, d3d_ProcessPolyGrid},
    {0, 0, 0, 0, 0},
    {0, 0, 0, 0, d3d_ProcessWorldModel}
};
