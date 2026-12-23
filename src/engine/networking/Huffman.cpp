// Huffman.cpp -- static Huffman coder: tree loading, code table, encoding; and the builder that
// counts byte frequencies and saves a tree.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\Shared\Huffman.cpp (Shogo 2.2 debug build); Blood II 2.1 Server.dll
//   0xe3a7..0xea5c (between FullIntersectLine.cpp and impl_common.cpp in link order).
// Names: from the symbolised Shogo Linux server.dll (see Huffman.h). The Linux build also has
//   HNode::GetIndex, HNode::TracePath, Huffman::Decode and ShowBytes; Blood II 2.1 Server.dll has no
//   copy of them (not referenced in the server). Client.exe has Huffman::Decode at 0x27920 (called by
//   pc_UncompressPacket): it is written below under DE_CLIENT_COMPILE, binary-guided;
//   the other three have no Blood II copy and stay out (LT1 bodies unknown).
// Seed: none (binary-guided decompilation).
// Keep the static helper definition order for historical compiler output.
// Ours: all statement text and local names. g_Masks: Shogo Linux.

#include "bdefs.h"
#include <string.h>
#include "dstream.h"
#if defined(DE_CLIENT_COMPILE)
#define __HUFFMAN_DECODE_API__
#endif
#include "Huffman.h"


// Masks that clear bit n of a byte.
// The code uses the first eight entries; the original table has 32.
static unsigned char g_Masks[32] = {
    0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F,
    0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F,
    0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F,
    0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F
};


// ------------------------------------------------------------------ //
// HNode
// ------------------------------------------------------------------ //

HNode::HNode()
{
    m_pParent = m_Children[0] = m_Children[1] = NULL;
}

BOOL HNode::Load(Huffman *pHuffman, DStream *pStream, DWORD &curNode)
{
    // OURS name; Shogo debug 0x2338d stores and tests the recursive result.
    BOOL bRet;
    unsigned char bHasChildren;
    HNode *pChild;
    DWORD i;

    pStream->Read(&m_Value, 1);
    pStream->Read(&bHasChildren, 1);

    if(bHasChildren)
    {
        for(i=0; i < 2; i++)
        {
            curNode++;
            pChild = &pHuffman->m_Nodes[curNode];
            bRet = pChild->Load(pHuffman, pStream, curNode);
            if(bRet)
            {
                pChild->m_pParent = this;
                m_Children[i] = pChild;
            }
            else
            {
                return FALSE;
            }
        }
    }
    else
    {
        m_Children[0] = m_Children[1] = NULL;
    }

    return TRUE;
}


void HNode::BuildHRep(Huffman *pMain, HRep cur)
{
    HRep newRep;

    if(m_Children[0] && m_Children[1])
    {
        newRep = cur;
        newRep.m_nBits++;
        m_Children[0]->BuildHRep(pMain, newRep);

        newRep = cur;
        newRep.m_Bits[cur.m_nBits >> 3] |= (1 << (cur.m_nBits & 7));
        newRep.m_nBits++;
        m_Children[1]->BuildHRep(pMain, newRep);
    }
    else
    {
        pMain->m_Reps[m_Value] = cur;
    }
}



// ------------------------------------------------------------------ //
// Huffman
// ------------------------------------------------------------------ //

Huffman::Huffman()
{
    m_TotalOut = m_TotalIn = 1;
}


BOOL Huffman::Load(DStream *pStream)
{
    unsigned short nNodes;
    DWORD curNode;
    HRep rep;

    pStream->Read(&nNodes, sizeof(nNodes));
    if(!m_Nodes.SetSize(nNodes))
        return FALSE;

    curNode = 0;
    if(m_Nodes[0].Load(this, pStream, curNode))
    {
        memset(&rep, 0, sizeof(rep));
        m_Nodes[0].BuildHRep(this, rep);
        return TRUE;
    }

    return FALSE;
}


BOOL Huffman::Encode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen)
{
    unsigned char *pIn, *pOut;
    DWORD i, curOutBit, maxOutBits, nLeft;
    HRep *pRep;

    pIn = (unsigned char*)pInput;
    pOut = (unsigned char*)pOutput;

    curOutBit = 3;
    maxOutBits = outputLen << 3;

    nLeft = inputLen;
    while(nLeft)
    {
        nLeft--;
        pRep = &m_Reps[*pIn];
        if(curOutBit + pRep->m_nBits >= maxOutBits)
            return FALSE;
        for(i=0; i < pRep->m_nBits; i++)
        {
            pOut[curOutBit >> 3] = (((pRep->m_Bits[i >> 3] >> (i & 7)) & 1) << (curOutBit & 7)) |
                (pOut[curOutBit >> 3] & g_Masks[curOutBit & 7]);
            curOutBit++;
        }
        pIn++;
    }
    pOut[0] &= 0xF8;
    outputLen = curOutBit >> 3;
    if(curOutBit & 7)
    {
        pOut[0] |= 8 - (curOutBit & 7);
        outputLen++;
    }
    m_TotalIn += inputLen;
    m_TotalOut += (outputLen < inputLen) ? outputLen : inputLen;
    return TRUE;
}


// Decodes the packet bitstream (Client.exe 0x27920).
#if defined(DE_CLIENT_COMPILE)
// The first three bits give the number of padding bits at the end.
BOOL Huffman::Decode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen)
{
    unsigned char *pIn, *pOut;
    DWORD curBit, maxInBits, bit;
    HNode *pNode;

    pIn = (unsigned char*)pInput;
    pOut = (unsigned char*)pOutput;

    curBit = 3;
    maxInBits = inputLen << 3;
    maxInBits -= pIn[0] & 7;
    while(curBit < maxInBits)
    {
        pNode = &m_Nodes[0];
        do
        {
            bit = (pIn[curBit >> 3] >> (curBit & 7)) & 1;
            curBit++;
            pNode = pNode->m_Children[bit];
        }
        while(pNode->m_Children[0]);

        *pOut = pNode->m_Value;
        pOut++;
    }

    outputLen = pOut - (unsigned char*)pOutput;
    return TRUE;
}
#endif



// ------------------------------------------------------------------ //
// HBNode
// ------------------------------------------------------------------ //

HBNode::HBNode()
{
    m_Count = 0;
    m_Value = 0;
    m_Sides[0] = m_Sides[1] = NULL;
}


HBNode::HBNode(DWORD count, unsigned char value)
{
    m_Count = count;
    m_Value = value;
    m_Sides[0] = m_Sides[1] = NULL;
}


void HBNode::Write(DStream *pStream)
{
    pStream->Write(&m_Value, 1);
    if(m_Sides[0] && m_Sides[1])
    {
        *pStream << (unsigned char)1;
        m_Sides[0]->Write(pStream);
        m_Sides[1]->Write(pStream);
    }
    else
    {
        // From a slightly later debug build (Shogo 2.2).
        ASSERT(!m_Sides[0] && !m_Sides[1]);
        *pStream << (unsigned char)0;
    }
}


DWORD HBNode::Count()
{
    DWORD count;

    count = 1;
    if(m_Sides[0])
        count += m_Sides[0]->Count();

    if(m_Sides[1])
        count += m_Sides[1]->Count();

    return count;
}



// ------------------------------------------------------------------ //
// HuffmanBuilder
// ------------------------------------------------------------------ //


DRESULT HuffmanBuilder::Begin()
{
    memset(m_Counts, 0, sizeof(m_Counts));
    return DE_OK;
}


DRESULT HuffmanBuilder::FeedData(void *pData, DWORD len)
{
    unsigned char *pBytes;

    pBytes = (unsigned char*)pData;
    while(len--)
    {
        m_Counts[*pBytes]++;
        pBytes++;
    }

    return DE_OK;
}


// Preserve the native statement and declaration order for historical compiler output.
static HBNode* PopSmallest(CMoArray<HBNode*> &nodes)
{
    DWORD i, iSmallest;
    HBNode *pRet;

    iSmallest = 0;
    for(i=0; i < nodes.GetSize(); i++)
    {
        if(nodes[i]->m_Count < nodes[iSmallest]->m_Count)
            iSmallest = i;
    }

    pRet = nodes[iSmallest];
    nodes.Remove(iSmallest);
    return pRet;
}


BOOL HuffmanBuilder::Save(DStream *pStream)
{
    // Source-order hypothesis from Shogo Linux's unoptimized local allocation; names remain OURS.
    // Both sibling builds store the node count in a 16-bit local.
    CMoArray<HBNode*> nodes;
    DWORD i;
    HBNode *pNode, *pSmallest2, *pSmallest1;
    unsigned short nNodes;

    for(i=0; i < 256; i++)
    {
        nodes.Append(new HBNode(m_Counts[i], (unsigned char)i));
    }

    while(nodes.GetSize() > 1)
    {
        pSmallest1 = PopSmallest(nodes);
        pSmallest2 = PopSmallest(nodes);

        pNode = new HBNode;
        pNode->m_Count = pSmallest1->m_Count + pSmallest2->m_Count;
        pNode->m_Sides[0] = pSmallest1;
        pNode->m_Sides[1] = pSmallest2;
        nodes.Append(pNode);
    }

    nNodes = nodes[0]->Count();
    pStream->Write(&nNodes, 2);
    nodes[0]->Write(pStream);
    return TRUE;
}

