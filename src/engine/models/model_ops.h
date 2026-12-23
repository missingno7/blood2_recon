// OURS: engine model operations. Original file name unknown.
#ifndef ENGINE_MODEL_OPS_H
#define ENGINE_MODEL_OPS_H

#include "bdefs.h"

class DStream;
typedef struct Model_t Model;

Model *model_Load(DStream *pStream);
char *model_AddToStringList(Model *pModel, char *pString);
void model_ParseCommandString(Model *pModel);

#ifdef DE_CLIENT_COMPILE
void clienthack_InheritModel(Model *pModel); // Client.exe 0x116e0. Name from Shogo Mac.
extern DDWORD g_ModelGeometryMemory; // Shogo Linux name, Client.exe 0x490e60
extern DDWORD g_ModelAnimationMemory; // Shogo Linux name, Client.exe 0x490e64
#endif

#endif
