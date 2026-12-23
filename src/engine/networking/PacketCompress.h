// Reconstructed source, not original Monolith source.
// Huffman packet compression and builders for Net_G.tbl and Net_UG.tbl.
// Original header name unknown. Shogo debug paths name the companion PacketCompress.cpp.
// PacketMeasure and the compressor names come from Shogo Linux. Member names are OURS.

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
