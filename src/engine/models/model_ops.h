// OURS: engine model operations. Original file name unknown.
#ifndef ENGINE_MODEL_OPS_H
#define ENGINE_MODEL_OPS_H

#include "bdefs.h"

class DStream;
typedef struct Model_t Model;

Model *model_Load(DStream *pStream);
char *model_AddToStringList(Model *pModel, char *pString);

void model_ParseCommandString(Model *pModel);

#endif
