// Packet.cpp -- packet allocation (free list) and the out-of-line CPacket members.
//
// SEED-PASS CANDIDATE (Blood II reconstruction, packet strand) -- NOT original Monolith source.
// Original: C:\proj\DE\NewNet\Packet.cpp (Shogo 2.2 debug server.dll; its ASSERTs: line 36
//   "g_FreePackets.GetSize() == g_nPacketsAllocated", lines 113 / 146 "(m_ReadWritePos+len) <= m_wMaxPacketLen").
//   Blood II 2.1 Server.dll: between objectmgr.cpp and PacketCompress.cpp (alphabetical link order), 0x1af58..0x1b1fe.
// Seed: AVP2-Reconstructed src/kernel/net/packet.cpp (Talon), back-evolved: packet_Get() takes no size
//   arguments (Init(MAX_PACKET_LEN, MAX_PACKET_LEN)); LT1 member names (debug ASSERTs) and LT1 function names
//   from the Shogo Linux server.dll symbols (ShutdownRefObj, Append, WriteRaw, SmartPointer<CPacket>).
//   packet_Term expands the delete loop inline; WriteString's zero byte is a function-scope local.
// Ours: comments, local names, the placement of the debug ASSERTs (codegen-neutral in release).

#include "bdefs.h"
#include "packet.h"
#include <string.h>


static CMultiLinkList<CPacket*> g_FreePackets;
static int g_PacketInitCount = 0;
static DDWORD   g_nPacketsAllocated = 0;


void packet_Init()
{
	++g_PacketInitCount;
}


void packet_Term()
{
	if(g_PacketInitCount > 0)
	{
		--g_PacketInitCount;
		if(g_PacketInitCount == 0)
		{
            ASSERT(g_FreePackets.GetSize() == g_nPacketsAllocated);
            // Expanded inline in Blood II (the released StdLith MDeleteAndRemoveElements template is not
            // inline under /Ob1): either written out like this or an inline helper in the engine's StdLith.
            MPOS pos;
            for(pos=g_FreePackets.GetHeadPosition(); pos != NULL; )
                delete g_FreePackets.GetNext(pos);
            g_FreePackets.RemoveAll();
			g_nPacketsAllocated = 0;
		}
	}
}


SmartPointer<CPacket> packet_Get()
{
	CPacket *pPacket;

	if(g_FreePackets.GetSize() > 0)
	{
		pPacket = g_FreePackets.GetHead();
		g_FreePackets.RemoveAt(&pPacket->m_FreeLink);
	}
	else
	{
		pPacket = new CPacket;
		if(pPacket)
			++g_nPacketsAllocated;
	}

	if(pPacket)
        pPacket->Init(MAX_PACKET_LEN, MAX_PACKET_LEN);

    return SmartPointer<CPacket>(pPacket);
}


void CPacket::ShutdownRefObj()
{
	g_FreePackets.AddHead(this, &m_FreeLink);
}


// Appends packet's data (without its ID byte) if it fits. Linked into Client.exe only (0x42950).
BOOL CPacket::Append(CPacket &packet)
{
    if(NumBytesToWrite() >= packet.NumBytesWritten())
	{
        WriteRaw(packet.GetData() + 1, packet.NumBytesWritten());
		return TRUE;
	}

	return FALSE;
}


char* CPacket::ReadString()
{
	char *pRet;

    pRet = (char*)&m_Data[m_ReadWritePos];
    while(m_ReadWritePos < m_wMaxPacketLen && m_ReadWritePos < m_Data.GetSize() && m_Data[m_ReadWritePos] != 0)
	{
        ++m_ReadWritePos;
	}

    ++m_ReadWritePos;
	return pRet;
}


void CPacket::ReadRaw(void *pData, D_WORD len)
{
    D_WORD nBytes = len;

    ASSERT((m_ReadWritePos+len) <= m_wMaxPacketLen);
    if(m_ReadWritePos + nBytes >= m_wMaxPacketLen)
        nBytes = m_wMaxPacketLen - m_ReadWritePos;

    if(m_ReadWritePos + nBytes >= (D_WORD)m_Data.GetSize())
        nBytes = (D_WORD)m_Data.GetSize() - m_ReadWritePos;

    memcpy(pData, &m_Data[m_ReadWritePos], nBytes);
    m_ReadWritePos += nBytes;
}


void CPacket::WriteString(char *pStr)
{
    char zero;      // function scope: its own stack slot ([ebp-1]); Talon's block-scope form reuses pStr's slot

	if(pStr)
	{
		WriteRaw(pStr, strlen(pStr) + 1);
	}
	else
	{
        zero = 0;
		WriteRaw(&zero, 1);
	}
}


// OURS: active byte specialization follows the released Dynarray.h CMoArray<T>::Insert algorithm.
// Its presence in the original Packet TU is unknown; this is a source-context hypothesis.
// WriteRaw uses the released Push -> Append -> Insert path below.
template<> inline BOOL CMoArray<DBYTE>::Insert(DWORD index, const DBYTE &toInsert)
{
    DBYTE *pNewArray;
    DWORD newSize, i;

    ASSERT(index <= m_nElements);

    newSize = m_nElements + 1;
    if(m_Cache.GetCacheSize() == 0)
    {
        pNewArray = _AllocateTArray(newSize + m_Cache.GetWantedCache());
        if(!pNewArray)
            return FALSE;

        for(i = 0; i < index; i++)
            pNewArray[i] = m_pArray[i];

        for(i = index; i < m_nElements; i++)
            pNewArray[i + 1] = m_pArray[i];

        if(m_pArray)
            _DeleteAndDestroyArray();

        m_Cache.SetCacheSize(m_Cache.GetWantedCache());
        m_pArray = pNewArray;
    }
    else
    {
        for(i = m_nElements; i > index; i--)
            m_pArray[i] = m_pArray[i - 1];

        m_Cache.SetCacheSize(m_Cache.GetCacheSize() - 1);
    }

    ++m_nElements;
    m_pArray[index] = toInsert;
    return TRUE;
}


void CPacket::WriteRaw(void *pData, D_WORD len)
{
    D_WORD nBytes = len;

    ASSERT((m_ReadWritePos+len) <= m_wMaxPacketLen);
    if(m_ReadWritePos + nBytes >= m_wMaxPacketLen)
        nBytes = m_wMaxPacketLen - m_ReadWritePos;

    while(m_ReadWritePos + nBytes >= (D_WORD)m_Data.GetSize())
		m_Data.Push((DBYTE)0);

    memcpy(&m_Data[m_ReadWritePos], pData, nBytes);
    m_ReadWritePos += nBytes;
	m_DataLen += nBytes;
}
