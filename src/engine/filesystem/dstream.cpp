// dstream.cpp -- default implementations of DStream::ReadString / DStream::WriteString.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: UNKNOWN. The two non-pure virtuals of DStream (released AppHeaders dstream.h) are
//   defined by the engine; in Blood II 2.1 Server.dll they lie between DPlayDriver2.cpp and
//   dsys_interface.cpp, i.e. (link order = alphabetical source order) in a file named
//   "DPlayDriver2" < name < "dsys_interface" -- "dstream.cpp" is OUR hypothesis, the directory too.
// Seed: none (binary-guided); the string format (16-bit length + bytes, no terminator) is the
//   one documented by the game code using DStream.
// Verified: ReadString (Server.dll 0xa7bc, Client.exe 0x21350) and WriteString (0xa870 / 0x21450)
//   strict in both modules. WriteString uses the header's template operator<< (the by-value
//   temporary is visible in the code). The Shogo Linux server.dll has DStream::ReadString/WriteString
//   right after dhashtable's functions, i.e. an engine file of their own.
// TU context: with only bdefs.h + dstream.h one SIB byte of ReadString differs ([pStr+len] vs the
//   original [len+pStr]); VC5's operand order depends on the amount of preceding declarations
//   (docs/seed_pass/util.md section 2). Including the released server_de.h (the engine's own
//   interface header) reproduces it in both modules. That this file included server_de.h is OUR
//   hypothesis -- the original include list is unknown; it stands for "the real, larger context".
// Ours: everything except the class/method names and signatures (released header).

#include "bdefs.h"
#include "dstream.h"
#include "server_de.h"          // OURS (TU-context hypothesis, see above)


DRESULT DStream::ReadString(char *pStr, unsigned long maxBytes)
{
    D_WORD len;
    DDWORD i;
    char tempChar;
    DRESULT dResult;

    *this >> len;
    if(len == 0)
    {
        pStr[0] = 0;
        return LT_OK;
    }

    // Just skip it?
    if(maxBytes == 0)
    {
        for(i=0; i < len; i++)
            *this >> tempChar;

        return LT_OK;
    }

    i = maxBytes - 1;
    if(len > i)
    {
        // Read what fits and skip the rest.
        dResult = Read(pStr, i);
        pStr[i] = 0;

        len -= i;
        while(len--)
            *this >> tempChar;
    }
    else
    {
        dResult = Read(pStr, len);
        pStr[len] = 0;      // encoded [len + pStr] only with enough preceding TU context (see top)
    }

    return dResult;
}


DRESULT DStream::WriteString(char *pStr)
{
    D_WORD len;

    len = (D_WORD)strlen(pStr);
    *this << len;       // DStream::operator<< (released dstream.h): copies len into a by-value temp
    return Write(pStr, len);
}
