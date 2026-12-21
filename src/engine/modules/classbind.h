// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/classbind.h). See docs/licensing.md.
// classbind.h -- loads an object module (object.lto) and gets the list of classes it supports.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: Jupiter Tools/shared/engine/classbind.h (gh_jupiter; later generation) --
//   names, CB_* values (verified: Blood II 2.1 cb_LoadModule returns 0/1/2/-1 for the same cases).
// LT1 form: ServerDE* instead of ILTServer*, char* names. cb_FindClass and cb_IsClassFlagSet are in
//   Blood II 2.1 (0x1571, 0x15a8); Jupiter's cb_FindVarFull/cb_IsChildClass are not (absent or unused).
// Parameter types (void* server, char* names): SIBLING_SYMBOL (Shogo Linux server.dll cb_LoadModule__FPCcPvPPvPi).
// Ours: file name/location (link order puts it between bindmgr.cpp and ClassMgr.cpp).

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
