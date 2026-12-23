// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/src/sys/win/bindmgr.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Module handles and procedure lookup. The original header name is inferred
// from Jupiter bindmgr.h and Shogo's path for the companion source file.

#ifndef __BINDMGR_H__
#define __BINDMGR_H__

class __HBINDMODULE;

#define BIND_NOERROR            -1
#define BIND_CANTFINDMODULE     0

int     bm_BindModule(const char *pModuleName, __HBINDMODULE **ppModule);
void    bm_UnbindModule(__HBINDMODULE *hModule);
DRESULT bm_SetInstanceHandle(__HBINDMODULE *hModule);
void*   bm_GetFunctionPointer(__HBINDMODULE *hModule, const char *pFunctionName);

DRESULT bm_GetInstanceHandle(__HBINDMODULE*,void**);

#endif  // __BINDMGR_H__
