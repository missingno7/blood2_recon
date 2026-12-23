// Reconstructed source, not original Monolith source.
// Huffman trees and tables loaded by the network server.
// Original header name unknown. Shogo 2.2 debug records the companion Huffman.cpp.
// Shogo Linux symbols give the types and methods; Shogo debug names m_Sides.
// The other member names and Begin/FeedData return types are OURS.

#ifndef __HUFFMAN_H__
#define __HUFFMAN_H__

#include "bdefs.h"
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
    void        BuildHRep(Huffman *pMain, HRep cur);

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

#if defined(__HUFFMAN_DECODE_API__) && defined(DE_CLIENT_COMPILE)
// Client.exe decoder at 0x27920.
    BOOL        Decode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen);
#endif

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
    HBNode          *m_Sides[2];        // +0x8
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
