// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/src/sys/win/bindmgr.h). See docs/licensing.md.
// Evidence: released AppHeaders types and AVP2-backed bindmgr seeded unit.
// Original header: bindmgr.h (debug-directory evidence); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// bindmgr.h -- binds the engine to modules (DLLs).
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: LithTech Jupiter runtime/kernel/toport/src/bindmgr.h (older, not-yet-ported copy inside the
//   Jupiter tree; later generation) -- names and BIND_* values.
// Verified against Blood II 2.1 Server.dll: bm_BindModule returns 0 (BIND_CANTFINDMODULE) on
//   LoadLibrary failure and -1 (BIND_NOERROR) on success (rva 0x13ab).
// LT1 form (back-evolved): module out-parameter as a pointer (identical code to Jupiter's reference),
//   no bTempFile parameter (absent in the 2.1 code).

#ifndef __BINDMGR_H__
#define __BINDMGR_H__

class __HBINDMODULE;

#define BIND_NOERROR            -1
#define BIND_CANTFINDMODULE     0

int     bm_BindModule(const char *pModuleName, __HBINDMODULE **ppModule);
void    bm_UnbindModule(__HBINDMODULE *hModule);
DRESULT bm_SetInstanceHandle(__HBINDMODULE *hModule);
void*   bm_GetFunctionPointer(__HBINDMODULE *hModule, const char *pFunctionName);

#endif  // __BINDMGR_H__
