// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/shared/src/bdefs.cpp, "Base definition code body", created 3rd November 1995).
// See docs/licensing.md. The data of this file stands between animtracker.cpp and bindmgr.cpp in both images: the pointer
// at Client.exe 0x850d0 / Server.dll 0x470d0 with its text behind it, the level at 0x8ed90 / 0x4e920. Shogo's Linux
// server.dll has the same two variables side by side.
#include "bdefs.h"


int	g_DebugLevel=0;
char *g_ReturnErrString = "DE ERROR: %s returned %s (%s)";
