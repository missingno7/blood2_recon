// Evidence: Shogo Linux symbols and Blood II df_GetFileInfo/df_FindNext layouts.
// Original header: de_file.h (debug-directory hypothesis); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// de_file.h -- engine file trees: DOS directories and rez files behind one interface (df_*).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: de_file.h of the LT1 engine (C:\proj\DE\win\ per the Shogo 2.2 debug build's source
//   paths for the win directory; the exact location is a hypothesis).
// Names: function names and parameter types from the symbolised Shogo Linux server.dll
//   (df_OpenTree(char*, void**), df_GetFileInfo(void*, char*, DFindInfo_t*), df_Open(void*, char*, int),
//   df_FindNext(void*, char*, DFindInfo_t*), df_Save(DStream*, char*), ...); DFindInfo_t is the Linux
//   struct name; TreeType/RezFileTree/DosTree, DIRECTORY_TYPE/FILE_TYPE and the member names are those
//   of the Talon/Jupiter descendants (AVP2-Reconstructed include/de_file.h).
// Layout (DFindInfo_t, 0x110 bytes): every offset is used by Blood II 2.1 Server.dll df_GetFileInfo
//   (0x5304) and df_FindNext (0x5538).
// Ours: comments, the HDEFILETREE spelling of the tree handle type (Linux: void*).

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

#endif  // __DE_FILE_H__
