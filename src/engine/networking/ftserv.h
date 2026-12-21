// OURS: reconstructed declarations.
#ifndef OURS_FTSERV_H
#define OURS_FTSERV_H

// Engine declarations for ftserv.cpp.

#include "basetypes_de.h"

struct FTServ_t;

int fts_AddFile(FTServ_t *pServ, char *pFilename, DDWORD fileSize, DDWORD fileID, short flags);

#endif
