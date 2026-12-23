// OURS: command parser declaration from conparse.cpp.
#ifndef ENGINE_CONPARSE_H
#define ENGINE_CONPARSE_H

#include "StdLithDefs.h"

BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);

#endif
