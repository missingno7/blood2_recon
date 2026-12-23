// Reconstructed source, not original Monolith source.
// Packet compression and Huffman statistics.
// Shogo 2.2 debug supports C:\proj\DE\Shared\PacketCompress.cpp.
// Shogo Linux symbols name the functions. The destructor and EndMeasuring
// share their Server.dll body at 0x1b268.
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
        Update(pPacket->GetData() + 1, pPacket->m_Len - 1);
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
// Client.exe 0x42da0.
BOOL pc_UncompressPacket(Huffman *pHuffman, CPacket *pPacket)
{
    DBYTE cData[COMPRESS_BUFFER_SIZE];
    DBYTE *pData;
    DDWORD dataLen, cDataLen;

    if(pPacket->m_Len > 1)
    {
        pData = pPacket->GetData() + 1;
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
