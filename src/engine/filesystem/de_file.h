// Reconstructed source, not original Monolith source.
// Shared interface for DOS directories and rez file trees.
// Original header name de_file.h is inferred from later source and Shogo debug paths.
// Shogo Linux supplies the df_* names and DFindInfo_t.
// The tree and directory entry names follow the later AVP2-Reconstructed de_file.h.

#ifndef __DE_FILE_H__
#define __DE_FILE_H__

class DStream;

typedef void* HDEFILETREE;      // OURS (name): a file tree identifier (void* in the Linux symbols)

enum TreeType
{
    RezFileTree,                // 0
    DosTree                     // 1 (df_GetTreeType(NULL) returns it)
};

#define DIRECTORY_TYPE  0
#define FILE_TYPE       1

#define DFOPEN_READ     0

struct DFindInfo_t
{
    int             m_Type;         // 0x000 DIRECTORY_TYPE / FILE_TYPE
    char            m_Name[256];    // 0x004
    unsigned long   m_Date;         // 0x104 file date/time identifier
    unsigned long   m_Size;         // 0x108 file size
    void            *m_pInternal;   // 0x10c df_FindNext state (0 before the first call)
};
typedef struct DFindInfo_t DFindInfo;

void        df_Init();
void        df_Term();      // empty (identical-code folded at Server.dll 0x25cdb)

int         df_OpenTree(char *pName, HDEFILETREE *pTreePointer);
void        df_CloseTree(HDEFILETREE hTree);
TreeType    df_GetTreeType(HDEFILETREE hTree);
int         df_GetFileInfo(HDEFILETREE hTree, char *pName, DFindInfo *pInfo);
int         df_GetFullFilename(HDEFILETREE hTree, char *pName, char *pOutName, int maxLen);
DStream*    df_Open(HDEFILETREE hTree, char *pName, int openMode=DFOPEN_READ);
int         df_FindNext(HDEFILETREE hTree, char *pDirName, DFindInfo *pInfo);
int         df_Save(DStream *hFile, char *pName);

// Where a file comes from, and what it holds. Names from Jupiter client_filemgr.h and AVP2-Reconstructed.
#define FILE_ANYFILE        0
#define FILE_CLIENTFILE     1
#define FILE_SERVERFILE     2

#define TYPECODE_WORLD      0
#define TYPECODE_MODEL      1
#define TYPECODE_SPRITE     2
#define TYPECODE_TEXTURE    3
#define TYPECODE_SOUND      4
#define TYPECODE_DLL        5

#endif  // __DE_FILE_H__
