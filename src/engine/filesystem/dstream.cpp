// Reconstructed source, not original Monolith source.
// Default DStream string I/O. Original file name unknown.
// The released dstream.h declares these methods. Strings store a 16-bit
// length followed by that many bytes, without a terminator.
// The code needs nothing from server_de.h; without it ReadString is no longer exact.

#include "bdefs.h"
#include "dstream.h"
#include "server_de.h"          // OURS (TU-context hypothesis, see above)


// ReadString: Server.dll 0xa7bc, Client.exe 0x21350.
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

    DDWORD bytesToRead = maxBytes - 1;
    if(len > bytesToRead)
    {
        // Read what fits and skip the rest.
        dResult = Read(pStr, bytesToRead);
        pStr[bytesToRead] = 0;

        len -= bytesToRead;
        while(len--)
            *this >> tempChar;
    }
    else
    {
        dResult = Read(pStr, len);
        pStr[len] = 0;
    }

    return dResult;
}


// WriteString: Server.dll 0xa870, Client.exe 0x21450.
DRESULT DStream::WriteString(char *pStr)
{
    D_WORD len;

    len = (D_WORD)strlen(pStr);
    *this << len;       
    return Write(pStr, len);
}
