// Reconstructed source, not original Monolith source.
// File lookup reference. Original header name unknown.
#ifndef ENGINE_FILE_REF_H
#define ENGINE_FILE_REF_H

// Shogo symbols name this 12-byte record. Client readers use a 16-bit ID at +0x08.
struct FileRef_t
{
    int m_FileType;
    char *m_pFilename;
    unsigned short m_FileID;
};

#endif
