// Debug output of the engine. Jupiter names debugging.cpp. The Linux build of Shogo has DebugOut in a file of its own,
// and the original link order is alphabetical: DebugOut stands between de_video.cpp and DemoMgr.cpp in Client.exe.
// Reconstructed source, not original Monolith source.
#include <stdio.h>
#include <stdarg.h>
#include "dsys.h"
#include "debug_output.h"

// Client.exe 0x1dba0, Server.dll 0x890b.
void DebugOut(char *pMsg, ...)
{
    char msg[10000];
    va_list marker;

    va_start(marker, pMsg);
    vsprintf(msg, pMsg, marker);
    va_end(marker);

    OutputDebugString(msg);
}
