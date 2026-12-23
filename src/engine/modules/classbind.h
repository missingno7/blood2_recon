// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/classbind.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Class definition lookup for object modules. Original header name unknown.
// Shogo Linux supplies the cb_LoadModule parameter types.

#ifndef __CLASSBIND_H__
#define __CLASSBIND_H__

#include "serverobj_de.h"

typedef void* HCLASSMODULE;

#define CB_NOERROR          -1
#define CB_CANTFINDMODULE   0
#define CB_NOTCLASSMODULE   1
#define CB_VERSIONMISMATCH  2

// Returns a CB_ status. version is set if it returns CB_VERSIONMISMATCH.
int         cb_LoadModule(char *pModuleName, void *pServerDE, HCLASSMODULE *phModule, int *version);
void        cb_UnloadModule(HCLASSMODULE hModule);

int         cb_GetNumClassDefs(HCLASSMODULE hModule);
ClassDef**  cb_GetClassDefs(HCLASSMODULE hModule);

// Helpers..
ClassDef*   cb_FindClass(HCLASSMODULE hModule, char *pClassName);
ClassDef*   cb_IsClassFlagSet(HCLASSMODULE hModule, ClassDef *pClass, DDWORD dwClassFlag);

#endif  // __CLASSBIND_H__
