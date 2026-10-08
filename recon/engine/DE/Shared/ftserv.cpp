// Experimental LT1 back-evolution from AVP2/Jupiter shared/src/ftserv.cpp.
// FTServ_t / FTFile_t layouts and this TU boundary remain hypotheses.
#include <string.h>
#include "servermgr_lt1.h"
#include "Packet.h"
#include "StringHolder.h"
#include "object_bank.h"
#define NUM_UNVERIFIED_BLOCKS 6
#define STC_FILEDESC 50
#define STC_CANCELFILETRANSFER 52
#define STC_FILEBLOCK 53
#define CTS_FILESTATUS 54
#define CTS_DATARECEIVED 56
#define FTSTATE_NONE 0
#define FTSTATE_TRANSFERRING 1
#define FFLAG_NEEDED 1
#define FFLAG_SENDWAIT 2
#define FFLAG_CLIENTWANTS 2
#define FFLAG_TRANSFERRING 4
#define FTSFLAG_ONLYSENDNEEDED 1
#define FTSFLAG_DONTSENDANYTHING 2
#define FTSFLAG_LOCAL 4
#define TODO_RETURN 0
#define TODO_REMOVEFILE 1
struct FTServ_t;
struct FTInitStruct_t { DStream* (*m_OpenFn)(FTServ_t*,char*); void (*m_CloseFn)(FTServ_t*,DStream*); int (*m_CantOpenFileFn)(FTServ_t*,char*); CNetMgr *m_pNetMgr; CBaseConn *m_ConnID; };
typedef FTInitStruct_t FTInitStruct;
struct FTFile_t { DLink m_Link; DDWORD m_FileID,m_FileSize; char *m_Filename; D_WORD m_Flags; };
struct FTServ_t { CStringHolder m_Strings; ObjectBank<FTFile_t> m_FTFileBank; DLink m_Files; int m_nNeededFiles,m_nTotalFiles,m_State; DDWORD m_ServerFlags; float m_BytesPerSecond,m_TimeDelta; FTInitStruct m_InitStruct; void *m_UserData1; DStream *m_pCurFileStream; FTFile_t *m_pCurFile; DDWORD m_nUnverifiedBlocks,m_nBytesLeft; };
typedef SmartPointer<CPacket> CPacketRef;
void fts_ClearFiles(FTServ_t*);
void fts_StopTransfer(FTServ_t*);
void clienthack_NewFile(D_WORD,DDWORD,char*);
#ifndef DE_CLIENT_COMPILE
// Server.dll: the local-client file hook is empty (fts_AddFile's call target is the folded empty function 0x25cdb);
// the client's is ftclient.cpp. Shogo Linux keeps the server's file hook (clienthack_FileDesc) in this unit.
void clienthack_NewFile(D_WORD fileID,DDWORD fileSize,char *pFilename){}
#endif
static FTFile_t* fts_FindFileToSend(FTServ_t*);
static FTFile_t* fts_FindFileByID(FTServ_t*,D_WORD);
static void fts_RemoveFile(FTServ_t*,FTFile_t*);
static void fts_MaybeSendDataBlock(FTServ_t*);
static CPacket* fts_AddRef(const CPacketRef&);
static int fts_FileDescLen(FTFile_t*);
static void fts_WriteFileDesc(FTFile_t*,CPacket*);
static void fts_WriteFileDescPacket(FTFile_t*,CPacket*);
static FTFile_t* fts_FindFileToSend(FTServ_t *p){ DLink *l; FTFile_t *f; for(l=p->m_Files.m_pNext;l!=&p->m_Files;l=l->m_pNext){ f=(FTFile_t*)l->m_pData; if(f->m_Flags&FFLAG_CLIENTWANTS)return f;} return NULL; }
static FTFile_t* fts_FindFileByID(FTServ_t *p,D_WORD id){ DLink *l; FTFile_t *f; for(l=p->m_Files.m_pNext;l!=&p->m_Files;l=l->m_pNext){ f=(FTFile_t*)l->m_pData; if(f->m_FileID==id)return f;} return NULL; }
static void fts_RemoveFile(FTServ_t *p,FTFile_t *f){ --p->m_nTotalFiles; if(f->m_Flags&FFLAG_NEEDED)--p->m_nNeededFiles; dl_Remove(&f->m_Link); p->m_FTFileBank.Free(f); }
static void fts_MaybeSendDataBlock(FTServ_t *p){ DDWORD n=MAX_PACKET_LEN-40; if(p->m_nUnverifiedBlocks==NUM_UNVERIFIED_BLOCKS)return; CPacketRef packet; packet=packet_Get(); float rate=(float)n/p->m_TimeDelta; if(rate<=p->m_BytesPerSecond){ DBYTE b[MAX_PACKET_LEN]; BOOL done=FALSE; packet->m_Data[0]=STC_FILEBLOCK; if(n>=p->m_nBytesLeft){done=TRUE;n=p->m_nBytesLeft;} p->m_pCurFileStream->Read(b,n); packet->WriteRaw(b,(D_WORD)n); p->m_InitStruct.m_pNetMgr->SendPacket(packet,p->m_InitStruct.m_ConnID,MESSAGE_GUARANTEED); if(done){fts_RemoveFile(p,p->m_pCurFile);p->m_pCurFile=NULL;p->m_InitStruct.m_CloseFn(p,p->m_pCurFileStream);p->m_pCurFileStream=NULL;} ++p->m_nUnverifiedBlocks;p->m_TimeDelta=0;} }
static inline CPacket* fts_AddRef(const CPacketRef& ref){CPacket *p=ref.m_pObj;if(p)p->AddRef();return p;}
static inline int fts_FileDescLen(FTFile_t *p){return sizeof(D_WORD)+sizeof(DDWORD)+strlen(p->m_Filename);}
static inline void fts_WriteFileDesc(FTFile_t *f,CPacket *p){p->WriteType((D_WORD)f->m_FileID);p->WriteType(f->m_FileSize);p->WriteString(f->m_Filename);}
static inline void fts_WriteFileDescPacket(FTFile_t *f,CPacket *p){p->m_Data[0]=STC_FILEDESC;fts_WriteFileDesc(f,p);}
FTServ_t* fts_Init(FTInitStruct *s,DDWORD flags){FTServ_t *p=new FTServ_t;p->m_nNeededFiles=0;p->m_nTotalFiles=0;p->m_State=0;p->m_ServerFlags=flags;p->m_TimeDelta=0.0f;p->m_UserData1=NULL;p->m_pCurFileStream=NULL;p->m_pCurFile=NULL;p->m_nUnverifiedBlocks=0;p->m_nBytesLeft=0;p->m_Strings.SetAllocSize(4096);p->m_FTFileBank.Init(128,128);memcpy(&p->m_InitStruct,s,sizeof(FTInitStruct));dl_TieOff(&p->m_Files);p->m_State=FTSTATE_NONE;p->m_BytesPerSecond=100000.0f;p->m_ServerFlags=0;return p;} // m_ServerFlags=0: still present in 1998 (native store); Jupiter ftserv.cpp keeps it commented out "(PLH 10/25/99)"
void fts_Term(FTServ_t *p){fts_ClearFiles(p);fts_StopTransfer(p);delete p;}
void* fts_GetUserData1(FTServ_t *p){if(p)return p->m_UserData1;else return NULL;}
void fts_SetUserData1(FTServ_t *p,void *v){if(p)p->m_UserData1=v;}
DDWORD fts_GetNumNeededFiles(FTServ_t *p){if(p)return p->m_nNeededFiles;else return 0;}
DDWORD fts_GetNumTotalFiles(FTServ_t *p){if(p)return p->m_nTotalFiles;else return 0;}
int fts_AddFile(FTServ_t *p,char *name,DDWORD size,DDWORD id,short flags){FTFile_t *f;CPacketRef packet;if(!p)return 0;f=p->m_FTFileBank.Allocate();f->m_Link.m_pData=f;f->m_Flags=flags;f->m_FileID=id;f->m_FileSize=size;f->m_Filename=name;if(flags&FFLAG_NEEDED){dl_Insert(&p->m_Files,&f->m_Link);++p->m_nNeededFiles;}else dl_Insert(p->m_Files.m_pPrev,&f->m_Link);if(!(flags&FFLAG_SENDWAIT)){packet=packet_Get();fts_WriteFileDescPacket(f,packet);p->m_InitStruct.m_pNetMgr->SendPacket(packet,p->m_InitStruct.m_ConnID,MESSAGE_GUARANTEED);}if(p->m_ServerFlags&FTSFLAG_LOCAL)clienthack_NewFile((D_WORD)id,size,name);++p->m_nTotalFiles;return 1;}
void fts_FlushAddedFiles(FTServ_t *p){CPacketRef packet;DLink *l;FTFile_t *f;int space,len;if(!p)return;packet=packet_Get();l=p->m_Files.m_pNext;while(l!=&p->m_Files){f=(FTFile_t*)l->m_pData;if(f->m_Flags&FFLAG_SENDWAIT){len=fts_FileDescLen(f);space=packet->m_wMaxPacketLen-packet->m_ReadWritePos-7;if(space<0)space=0;if(len>=space){p->m_InitStruct.m_pNetMgr->SendPacket(packet,p->m_InitStruct.m_ConnID,MESSAGE_GUARANTEED);packet->m_DataLen=packet->m_ReadWritePos=1;}fts_WriteFileDescPacket(f,packet);f->m_Flags&=~FFLAG_SENDWAIT;}l=l->m_pNext;}if((packet->m_DataLen-1)>0)p->m_InitStruct.m_pNetMgr->SendPacket(packet,p->m_InitStruct.m_ConnID,MESSAGE_GUARANTEED);}
void fts_ClearFiles(FTServ_t *p){DLink *l,*next;FTFile_t *f;l=p->m_Files.m_pNext;while(l!=&p->m_Files){next=l->m_pNext;f=(FTFile_t*)l->m_pData;if(!(f->m_Flags&FFLAG_TRANSFERRING))fts_RemoveFile(p,f);l=next;}}
void fts_StopTransfer(FTServ_t *p){CPacket *packet;if(!p||p->m_State!=FTSTATE_TRANSFERRING)return;packet=fts_AddRef(packet_Get());packet->m_Data[0]=STC_CANCELFILETRANSFER;p->m_InitStruct.m_pNetMgr->SendPacket(packet,p->m_InitStruct.m_ConnID,MESSAGE_GUARANTEED);p->m_InitStruct.m_CloseFn(p,p->m_pCurFileStream);p->m_pCurFile->m_Flags&=~FFLAG_TRANSFERRING;p->m_pCurFile=NULL;p->m_pCurFileStream=NULL;p->m_State=FTSTATE_NONE;packet->Release();}
BOOL fts_ProcessPacket(FTServ_t *p,CPacket *packet){DBYTE id;D_WORD fileID;FTFile_t *f;id=packet->m_Data[0]&0x3f;if(id==CTS_FILESTATUS){while(packet->NumBytesToRead()>0){fileID=packet->ReadType((D_WORD)0);f=fts_FindFileByID(p,fileID&0x7fff);if(f){if(fileID&0x8000)fts_RemoveFile(p,f);else f->m_Flags|=FFLAG_CLIENTWANTS;}}}else if(id==CTS_DATARECEIVED){if(p->m_State==FTSTATE_TRANSFERRING)p->m_nUnverifiedBlocks=0;}else return FALSE;return TRUE;} // returns 1/0 natively (Jupiter: bool, default -> false); NumBytesToRead: Shogo Linux CPacket symbol
void fts_Update(FTServ_t *p,float dt){FTFile_t *f;DStream *s;int todo;if(!p)return;if(p->m_State==FTSTATE_NONE){f=fts_FindFileToSend(p);if(f){p->m_TimeDelta=0.0f;if(p->m_ServerFlags&FTSFLAG_DONTSENDANYTHING)return;if((p->m_ServerFlags&FTSFLAG_ONLYSENDNEEDED)&&!(f->m_Flags&FFLAG_NEEDED))return;s=p->m_InitStruct.m_OpenFn(p,f->m_Filename);if(s){f->m_Flags|=FFLAG_TRANSFERRING;p->m_pCurFile=f;p->m_pCurFileStream=s;p->m_State=FTSTATE_TRANSFERRING;p->m_nUnverifiedBlocks=0;p->m_nBytesLeft=f->m_FileSize;}else{todo=p->m_InitStruct.m_CantOpenFileFn(p,f->m_Filename);if(todo==TODO_REMOVEFILE){dl_Remove(&f->m_Link);p->m_FTFileBank.Free(f);}else if(todo==TODO_RETURN)return;}}}else if(p->m_State==FTSTATE_TRANSFERRING){p->m_TimeDelta+=dt;fts_MaybeSendDataBlock(p);}}
