// Reconstructed source, not original Monolith source.
// Client file-transfer callbacks and API. Original header name unknown.
// Related source is AVP2-Reconstructed include/ftclient.h. Unknown callback names are OURS.
#ifndef ENGINE_FTCLIENT_H
#define ENGINE_FTCLIENT_H

#include "basetypes_de.h"

class CNetMgr;
class CBaseConn;

#define NF_HAVEFILE 0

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

extern FTClient_t *ftc_Init(FTCInitStruct_t *pInit);
extern void ftc_Term(FTClient_t *hClient);
extern void *ftc_GetUserData1(FTClient_t *hClient);

extern void ftc_SetUserData1(FTClient_t *hClient, void *pUserData);

#endif
