// FTClient.cpp -- native file-transfer client; complete LT1 source reconstruction.
// Seed: AVP2-Reconstructed src/shared/ftclient.cpp + include/ftclient.h, commit
// 589e337b99e89de37529e1d7cc41999ea90f3528; descendants are hypotheses, not proof.
// Native Client.exe 0x232c0..0x23730 follows ErrorLog and precedes separate FTServ.
// Layout: allocation 0x28, zero ten dwords, copy init seven dwords to +8;
// current file +0, ID +4, init +8, user data +0x24, global pointer VA0x490308.
// OURS: comments and unknown callback names; native code/protected callers determine ABI.
// 2026-10-14 (evidence, docs/vc5_phase_model.md section 4): ftc_ProcessPacket reads and writes through the LT1
//   typed wrappers; native calls ReadType<WORD>, ReadType<DWORD> and WriteType<WORD> out of line at every site
//   (the VC5 per-caller inline budget signature of wrapper calls). Its packet-ID test guards a block instead of
//   returning: native sends that path to the shared CPacketRef destructor test (0x23489, keeping the entry
//   xor edi,edi alive), which a return statement would fold past.
#define __LT1_PACKET_MEMBERS__     // LT1 CPacket inline member set (Shogo Linux symbols)
#include <string.h>
#include "servermgr_lt1.h"
#include "Packet.h"
#include "de_memory.h"

struct FTClient_t;
typedef int (*FTCNewFileFn)(FTClient_t*, char*, DDWORD, DDWORD);
typedef int (*FTCIntFn)(FTClient_t*);
typedef void (*FTCVoidFn)();
struct FTCInitStruct_t
{
    FTCNewFileFn m_NewFile;
    FTCIntFn m_Fn04;
    FTCVoidFn m_Fn08, m_Fn0C, m_Fn10;
    CNetMgr *m_pNetMgr;
    CBaseConn *m_ConnID;
};
struct FTClient_t
{
    void *m_pCurFile;
    D_WORD m_CurFileID;
    FTCInitStruct_t m_Init;
    void *m_pUserData1;
};
typedef void (*FTCFileFn)(FTClient_t*, void*, DDWORD);
typedef SmartPointer<CPacket> CPacketRef;
static FTClient_t *g_pFTClient;

FTClient_t* ftc_Init(FTCInitStruct_t *pStruct)
{
    FTClient_t *pClient;
    pClient = (FTClient_t*)dalloc(sizeof(FTClient_t));
    if(pClient)
    {
        memset(pClient, 0, sizeof(FTClient_t));
        memcpy(&pClient->m_Init, pStruct, sizeof(FTCInitStruct_t));
        g_pFTClient = pClient;
    }
    return pClient;
}

void ftc_Term(FTClient_t *pClient)
{
    if(!pClient) return;
    if(pClient->m_pCurFile)
        ((FTCFileFn)pClient->m_Init.m_Fn10)(pClient, pClient->m_pCurFile, pClient->m_CurFileID);
    dfree(pClient);
    g_pFTClient = NULL;
}

void* ftc_GetUserData1(FTClient_t *pClient)
{
    if(!pClient) return NULL;
    return pClient->m_pUserData1;
}

void ftc_SetUserData1(FTClient_t *pClient, void *pUser)
{
    if(pClient) pClient->m_pUserData1 = pUser;
}

void ftc_ProcessPacket(FTClient_t *pClient, CPacket *pPacket)
{
    CPacketRef pResponse;
    DDWORD i, fileID, fileSize;
    char *pFilename;
    int spaceLeft;
    if(!pClient) return;
    if(pPacket->GetPacketID() == 50)
    {
        pResponse = packet_Get();
        for(i=0; i<5000; ++i)
        {
            if(!pPacket->NumBytesToRead()) break;
            fileID = pPacket->ReadWord();
            fileSize = pPacket->ReadDWord();
            pFilename = pPacket->ReadString();
            if(pClient->m_Init.m_NewFile(pClient, pFilename, fileSize, fileID) == 0)
                fileID |= 0x8000;
            spaceLeft = pResponse->NumBytesToWrite();
            if((DDWORD)spaceLeft < sizeof(DDWORD))
            {
                pResponse->SetPacketID(54);
                pClient->m_Init.m_pNetMgr->SendPacket(pResponse, pClient->m_Init.m_ConnID, MESSAGE_GUARANTEED);
                pResponse->ResetWrite();
            }
            pResponse->WriteWord((D_WORD)fileID);
        }
        if(pResponse->NumBytesWritten() > 0)
        {
            pResponse->SetPacketID(54);
            pClient->m_Init.m_pNetMgr->SendPacket(pResponse, pClient->m_Init.m_ConnID, MESSAGE_GUARANTEED);
        }
    }
}

void clienthack_NewFile(D_WORD fileID, DDWORD fileSize, char *pFilename)
{
    if(g_pFTClient)
        g_pFTClient->m_Init.m_NewFile(g_pFTClient, pFilename, fileSize, fileID);
}
