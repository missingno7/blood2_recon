// Evidence: Shogo Linux symbols and Blood II Server.dll 0xe3a7..0xea5c.
// Original header: Huffman.h (paired debug source path); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// Huffman.h -- static Huffman coder used for packet compression (Huffman tables are built offline by
// HuffmanBuilder and loaded from a file by the server; see CServerMgr::Init).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: C:\proj\DE\Shared\Huffman.cpp / Huffman.h (Shogo 2.2 debug build source path of the .cpp).
// Names: classes HNode, Huffman, HBNode, HuffmanBuilder, struct HRep and every method name/parameter list
//   from the symbolised Shogo Linux server.dll (HNode::Load(Huffman*, DStream*, unsigned long&),
//   HNode::BuildHRep(Huffman*, HRep) by value, Huffman::Encode(void*, unsigned long, void*,
//   unsigned long&), HBNode::HBNode(unsigned long, unsigned char), HuffmanBuilder::Save(DStream*), ...).
// Layout (all offsets from Blood II 2.1 Server.dll code, 0xe3a7..0xea5c):
//   HNode 0x10: value byte +0, parent +4, children +8/+0xC (HNode::Load, BuildHRep);
//   HRep 8 bytes: code bits +0 (LSB first), bit count byte +6 (Encode, BuildHRep);
//   Huffman 0x814 (CServerMgr::Init allocates 0x814): two statistics counters +0/+4 (Encode),
//     HRep table [256] +8, CMoArray<HNode> node array +0x808 (Load);
//   HBNode 0x10: count +0, value byte +4, children +8/+0xC; HuffmanBuilder: counts [256].
// Ours: every member name, the return types DRESULT of Begin/FeedData (they return 0 = DE_OK).

#ifndef __HUFFMAN_H__
#define __HUFFMAN_H__

#include "Dynarray.h"

class DStream;
class Huffman;


// The code of one byte value: up to 48 bits, least significant bit first.
struct HRep
{
    unsigned char   m_Bits[6];          // +0
    unsigned char   m_nBits;            // +6
    unsigned char   m_Pad;              // +7 OURS (the table stride is 8)
};


// A node of the decoding tree.
class HNode
{
public:

                HNode();

    BOOL        Load(Huffman *pHuffman, DStream *pStream, DWORD &curNode);
    void        BuildHRep(Huffman *pHuffman, HRep rep);

    unsigned char   m_Value;            // +0x0
    HNode           *m_pParent;         // +0x4
    HNode           *m_Children[2];     // +0x8
};


class Huffman
{
public:

                Huffman();

    // Load the tree saved by HuffmanBuilder::Save.
    BOOL        Load(DStream *pStream);

    // Encode inputLen bytes. outputLen is the size of pOutput on entry and the number of bytes
    // written on exit. Returns FALSE if the output doesn't fit.
    BOOL        Encode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen);

    // Native Client27920 decoder; incoming capacity is ignored by the historical body.
    BOOL        Decode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen);

    DWORD           m_TotalOut;         // +0x000 statistics: bytes out (never more than in)
    DWORD           m_TotalIn;          // +0x004 statistics: bytes in
    HRep            m_Reps[256];        // +0x008
    CMoArray<HNode> m_Nodes;            // +0x808
};


// A node of the tree while building it.
class HBNode
{
public:

                HBNode();
                HBNode(DWORD count, unsigned char value);

    void        Write(DStream *pStream);
    DWORD       Count();

    DWORD           m_Count;            // +0x0
    unsigned char   m_Value;            // +0x4
    HBNode          *m_Children[2];     // +0x8
};


class HuffmanBuilder
{
public:

    DRESULT     Begin();
    DRESULT     FeedData(void *pData, DWORD len);
    BOOL        Save(DStream *pStream);

    DWORD       m_Counts[256];
};

#endif  // __HUFFMAN_H__
