// PacketCompress.cpp -- packet measuring (Huffman statistics) and packet compression.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original: C:\proj\DE\Shared\PacketCompress.cpp; Blood II 2.1 Server.dll 0x1b201..0x1b321 (between
//   Packet.cpp and the world-info parser; the link order is alphabetical).
// Seed: none. Provenance: BINARY_DECOMPILED from Server.dll, names from the Shogo Linux
//   server.dll symbols (see PacketCompress.h). The destructor and EndMeasuring have the same body (the
//   linker folded them, Server.dll 0x1b268). Client.exe's copy also has pc_UncompressPacket (not
//   reconstructed here).
// Ours: the bodies' form and all comments.
#include <string.h>
#include "bdefs.h"
#include "packet.h"
#define __HUFFMAN_DECODE_API__ // Genuine decoder member used only by these Client bodies.
#include "Huffman.h"
#include "streamsim.h"
#include "PacketCompress.h"

#define COMPRESS_BUFFER_SIZE    0x2000      // (pc_CompressPacket) (OURS: name)


PacketMeasure::PacketMeasure(char *pFilename)
{
    m_pBuilder = NULL;
    m_pFilename = pFilename;
}


void PacketMeasure::UpdatePacket(CPacket *pPacket)
{
    if(pPacket->m_Len > 1)
        Update(&pPacket->m_Data.GetArray()[1], pPacket->m_Len - 1);
}


void PacketMeasure::Update(void *pData, DDWORD len)
{
    if(m_pBuilder)
        m_pBuilder->FeedData(pData, len);
}


void PacketMeasure::StartMeasuring()
{
    if(!m_pBuilder)
    {
        m_pBuilder = new HuffmanBuilder;
        if(m_pBuilder)
            m_pBuilder->Begin();
    }
}


void PacketMeasure::EndMeasuring()
{
    if(m_pBuilder)
    {
        delete m_pBuilder;
        m_pBuilder = NULL;
    }
}


PacketMeasure::~PacketMeasure()
{
    if(m_pBuilder)
    {
        delete m_pBuilder;
        m_pBuilder = NULL;
    }
}


void PacketMeasure::Save()
{
    DStream *pStream;

    if(m_pBuilder)
    {
        pStream = streamsim_Open(m_pFilename, "wb");
        if(pStream)
        {
            m_pBuilder->Save(pStream);
            pStream->Release();
        }
    }
}


BOOL pc_CompressPacket(Huffman *pHuffman, CPacket *pPacket)
{
    DBYTE cData[COMPRESS_BUFFER_SIZE];
    DBYTE *pData;
    DDWORD dataLen, cDataLen;

    if(pPacket->m_Len > 1)
    {
        pData = &pPacket->m_Data.GetArray()[1];
        dataLen = pPacket->m_Len - 1;
        cDataLen = sizeof(cData);

        if(!pHuffman->Encode(pData, dataLen, cData, cDataLen))
            return FALSE;

        // From a slightly later debug build (Shogo 2.2).
        ASSERT(cDataLen < sizeof(cData));
        if(cDataLen < dataLen)
        {
            memcpy(pData, cData, cDataLen);
            pPacket->m_ReadWritePos = pPacket->m_Len = (D_WORD)(cDataLen + 1);
            return TRUE;
        }
    }

    return FALSE;
}

#ifdef DE_CLIENT_COMPILE
// Native Client packet decompression and genuine shared Huffman API.
#define UNCOMPRESS_BUFFER_SIZE 0x2000 // OURS: local name for Client.exe's 0x2000 stack cData.

// Original TU attribution: C:\\proj\\DE\\Shared\\PacketCompress.cpp (name/path from
// PacketCompress.h and Shogo Linux symbol). Native body: Client.exe 0x42da0, 146 bytes.
BOOL pc_UncompressPacket(Huffman *pHuffman, CPacket *pPacket)
{
    DBYTE cData[UNCOMPRESS_BUFFER_SIZE];
    DBYTE *pData;
    DDWORD dataLen, cDataLen;

    if(pPacket->m_Len > 1)
    {
        pData = &pPacket->m_Data.GetArray()[1];
        dataLen = pPacket->m_Len - 1;
        cDataLen = sizeof(cData);

        pHuffman->Decode(pData, dataLen, cData, cDataLen);

        if(cDataLen + 1 <= pPacket->m_Data.GetSize())
        {
            memcpy(pData, cData, cDataLen);
            pPacket->m_ReadWritePos = 1;
            pPacket->m_Len = (D_WORD)(cDataLen + 1);
            return TRUE;
        }
    }

    return FALSE;
}

#endif
