// OURS: reconstructed declarations.
#ifndef ENGINE_FTSERV_H
#define ENGINE_FTSERV_H

// Engine declarations for ftserv.cpp.

#include "basetypes_de.h"

struct FTServ_t;

int fts_AddFile(FTServ_t *pServ, char *pFilename, DDWORD fileSize, DDWORD fileID, unsigned short flags);

#endif
