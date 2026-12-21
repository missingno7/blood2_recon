// OURS: reconstructed declarations.
#ifndef ENGINE_FILE_REF_H
#define ENGINE_FILE_REF_H

// Tag from Shogo symbols. The native cf_* readers use a 16-bit ID at +0x08,
// and the LTClientDE::OpenFile stack frame accounts for the 12-byte record.
struct FileRef_t
{
    int m_FileType;
    char *m_pFilename;
    unsigned short m_FileID;
};

#endif
