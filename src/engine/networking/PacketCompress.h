// Evidence: Shogo Linux symbols and Blood II Server.dll 0x1b201..0x1b2ac.
// Original header: PacketCompress.h (our filename hypothesis); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// PacketCompress.h -- Huffman compression of update packets and the packet measuring that builds the
// compression tables (Net_G.tbl / Net_UG.tbl).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: C:\proj\DE\Shared\PacketCompress.cpp (Blood II atlas / Shogo 2.2 debug build path); the
//   header name is a hypothesis.
// Names: class PacketMeasure with PacketMeasure(char*), ~PacketMeasure(), IsMeasuring(), UpdatePacket(CPacket*),
//   Update(void*, unsigned long), StartMeasuring(), EndMeasuring(), Save(), and pc_CompressPacket /
//   pc_UncompressPacket(Huffman*, CPacket*): Shogo Linux server.dll symbols. IsMeasuring is inline there
//   (weak). Layout (8 bytes: builder, file name) and member names: OURS, from Blood II 2.1 Server.dll
//   0x1b201..0x1b2ac. Return types: from the Blood II code (Save returns nothing; pc_CompressPacket a BOOL).

#ifndef __PACKETCOMPRESS_H__
#define __PACKETCOMPRESS_H__

class CPacket;
class Huffman;
class HuffmanBuilder;

class PacketMeasure
{
public:

                PacketMeasure(char *pFilename);
                ~PacketMeasure();

    BOOL        IsMeasuring()   {return !!m_pBuilder;}

    // Feeds the packet's data (without the packet ID) to the statistics.
    void        UpdatePacket(CPacket *pPacket);
    void        Update(void *pData, DDWORD len);

    void        StartMeasuring();
    void        EndMeasuring();

    // Writes the Huffman table built from the statistics into the file.
    void        Save();

    HuffmanBuilder  *m_pBuilder;        // +0x0 non-NULL while measuring
    char            *m_pFilename;       // +0x4
};


// Compresses the packet's data in place (the packet ID byte stays). Returns FALSE (packet unchanged)
// if the encoded data would not be smaller.
BOOL    pc_CompressPacket(Huffman *pHuffman, CPacket *pPacket);

#endif  // __PACKETCOMPRESS_H__
