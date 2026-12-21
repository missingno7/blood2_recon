// s_concommand.cpp -- the server's console commands and console state setup.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/s_concommand.cpp with our
//   back-evolution edits. Original file name: s_concommand.cpp is the seed's; in Blood II 2.1 Server.dll
//   the unit lies between s_client.cpp and S_Net.cpp (alphabetical link order), 0x1d5e3..0x1dbd4.
// Names: sc_Alloc, sc_Free, con_*, sm_NewVar, sm_VarChange, sm_InitConsoleCommands,
//   sm_TermConsoleCommands, sm_HandleCommand, ServerIntersectSegment, _FindClassInList, BPrint,
//   sm_SetPortalFlags, SendServerMessage, i_IntersectSegment, GetEngineVars: Shogo Linux symbols.
// Back-evolved to 2.1 (Server.dll code): the console allocates through sc_Alloc/sc_Free (dalloc/dfree);
//   PlayDemo / timedemo commands; the class name table is [500][50]; ServerIntersectSegment lives here;
//   sm_NewVar sends SMSG_CONSOLEVAR through SendServerMessage with a CPacketRef.
// Ours: the edits, sm_PlayDemo (name of Server.dll 0x1fb7e), comments.
#include <stdlib.h>
#include <string.h>
#include "servermgr_lt1.h"
#include "server_de.h"
#include "de_memory.h"

// LT1 spellings of the seed's Talon types (ours).
#define LTRESULT        DRESULT
#define LTBOOL          BOOL
#define LTTRUE          TRUE
#define LTFALSE         FALSE
#define LTNULL          NULL
#define LTLink          DLink
#define LTObject        DObject
#define LTCommandVar    DECommandVar
#define LTCommandStruct DECommandStruct
#define LTEngineVar     DEEngineVar
#define HHashIterator   __hhashiterator
#define HHashElement    __hhashelement
#define dsi_ConsolePrint dsi_PrintToConsole

extern LTEngineVar* GetEngineVars();
extern int GetNumEngineVars();

float time_GetTime();
void BPrint(char *pMsg, ...);
LTRESULT sm_SetPortalFlags(CServerMgr *pServerMgr, char *pPortalName, DDWORD flags);
void sm_ClearAutoDeactivate(CServerMgr *pServerMgr);
void SendServerMessage(CServerMgr *pServerMgr, DBYTE msgID, CPacket *pPacket, DDWORD packetFlags);	// void: S_Net.cpp strict definition
LTRESULT sm_PlayDemo(CServerMgr *pServerMgr, char *pFilename, BOOL bTimeDemo);      // Server.dll 0x1fb7e (ours: name)
BOOL i_IntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo, struct WorldBsp_t *pWorldBsp, int bServer);   // FullIntersectLine.cpp (S: int bServer; returns int)

#define SMSG_CONSOLEVAR					0x10
#define LOADWORLD_LOADWORLDOBJECTS		(1<<0)
#define LOADWORLD_RUNWORLD				(1<<1)
#define IFLAG_INACTIVE_MASK				0x38

// Each server console command can return a status by setting this.
static LTRESULT g_CommandStatus;


// ------------------------------------------------------------------ //
// Console allocation (LT1: ConsoleState::Alloc/Free go through dalloc/dfree).
// ------------------------------------------------------------------ //

void* sc_Alloc(unsigned long size)
{
	return dalloc(size);
}

void sc_Free(void *ptr)
{
	dfree(ptr);
}


// ------------------------------------------------------------------ //
// Command functions.
// ------------------------------------------------------------------ //

static void con_Portal(int argc, char *argv[])
{
	if (argc >= 2)
	{
		sm_SetPortalFlags(g_pServerMgr, argv[0], atoi(argv[1]));
	}
}

static void con_ShowUsedFiles(int argc, char *argv[])
{
	HHashIterator *hIterator;
	HHashElement *hElement;

	if (g_pServerMgr)
	{
		hIterator = hs_GetFirstElement(g_pServerMgr->m_FileMgr.m_hFileTable);
		while (hIterator)
		{
			hElement = hs_GetNextElement(&hIterator);
			BPrint("Used file: %s", (char*)hs_GetElementKey(hElement, LTNULL));
		}
	}
}

static void con_ShowGameVars(int argc, char *argv[])
{
	LTCommandVar *pCurVar;
	HHashIterator *hIterator;
	HHashElement *hElement;
	ConsoleState *pState;

	if (g_pServerMgr)
	{
		pState = &g_pServerMgr->m_ConsoleState;

		dsi_ConsolePrint("Game vars --------------------");
		hIterator = hs_GetFirstElement(pState->m_VarHash);
		while (hIterator)
		{
			hElement = hs_GetNextElement(&hIterator);
			if (!hElement)
				continue;

			pCurVar = (LTCommandVar*)hs_GetElementUserData(hElement);
			cc_PrintVarDescription(pState, pCurVar);
		}
	}
}

static void con_ServerWorld(int argc, char *argv[])
{
	DDWORD flags;

	if (argc >= 1)
	{
		flags = LOADWORLD_LOADWORLDOBJECTS | LOADWORLD_RUNWORLD;
		if (argc >= 2 && !atoi(argv[1]))
			flags &= ~LOADWORLD_LOADWORLDOBJECTS;

		g_CommandStatus = g_pServerMgr->DoStartWorld(argv[0], flags, time_GetTime());
	}
}

// LT1: demo playback commands (not in the seed).
static void con_PlayDemo(int argc, char *argv[])
{
	char fileName[256];

	if (argc >= 1)
	{
		sprintf(fileName, "%s.rec", argv[0]);
		sm_PlayDemo(g_pServerMgr, fileName, FALSE);
	}
}

static void con_TimeDemo(int argc, char *argv[])
{
	char fileName[256];

	if (argc >= 1)
	{
		sprintf(fileName, "%s.rec", argv[0]);
		sm_PlayDemo(g_pServerMgr, fileName, TRUE);
	}
}

static LTBOOL _FindClassInList(char *pClassName, char classNames[500][50], int nClassNames, int *pIndex);

static void con_ObjectInfo(int argc, char *argv[])
{
	LTLink *pCur, *pListHead;
	LTObject *pObj;
	char classNames[500][50];
	int classCounts[500], nActiveClassCounts[500], totalClassBytes[500];
	int totalBytes, nClassNames, index, i;
	DDWORD dwNumActiveObjects;

	// Count them up.
	nClassNames = 0;
	memset(classCounts, 0, sizeof(classCounts));
	memset(nActiveClassCounts, 0, sizeof(nActiveClassCounts));
	memset(totalClassBytes, 0, sizeof(totalClassBytes));
	dwNumActiveObjects = 0;

	pListHead = &g_pServerMgr->m_Objects.m_Head;
	for (pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pObj = (LTObject*)pCur->m_pData;

		if (!_FindClassInList(pObj->sd->m_pClass->m_ClassName, classNames, nClassNames, &index))
		{
			if (nClassNames >= 500)
				continue;

			index = nClassNames;
			strncpy(classNames[nClassNames], pObj->sd->m_pClass->m_ClassName, 49);
			++nClassNames;
		}

		++classCounts[index];
		totalClassBytes[index] += pObj->sd->m_pClass->m_ClassObjectSize;

		if (!(pObj->m_InternalFlags & IFLAG_INACTIVE_MASK))
		{
			nActiveClassCounts[index]++;
			dwNumActiveObjects++;
		}
	}

	// Show the list.
	totalBytes = 0;
	for (i=0; i < nClassNames; i++)
	{
		totalBytes += totalClassBytes[i];
		dsi_ConsolePrint("%d (%d) instance(s) of '%s' (%d bytes)", classCounts[i],
			nActiveClassCounts[i], classNames[i], totalClassBytes[i]);
	}

	dsi_ConsolePrint("--- Total objects: %d (Active: %d) (Bytes: %d) ---",
		g_pServerMgr->m_Objects.m_nElements, dwNumActiveObjects, totalBytes);
}

static LTBOOL _FindClassInList(char *pClassName, char classNames[500][50], int nClassNames, int *pIndex)
{
	int i;

	for (i=0; i < nClassNames; i++)
	{
		if (strcmp(pClassName, classNames[i]) == 0)
		{
			*pIndex = i;
			return LTTRUE;
		}
	}

	return LTFALSE;
}

static void con_DisableWMPhysics(int argc, char **argv)
{
	LTLink *pCur, *pListHead;
	LTObject *pObj;

	pListHead = &g_pServerMgr->m_Objects.m_Head;
	for (pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
	{
		pObj = (LTObject*)pCur->m_pData;
		pObj->m_Flags |= FLAG_BOXPHYSICS;
	}
}

static void con_ExhaustMemory(int argc, char **argv)
{
}

static void con_SpawnObject(int argc, char **argv)
{
	HCLASS hClass;
	LPBASECLASS pRet;
	ObjectCreateStruct theStruct;
	Client *pClient;
	char *pSpawnArgs;

	if (argc == 0 || !g_pServerMgr || !g_pServerMgr->m_pServerInterface ||
		g_pServerMgr->m_Clients.m_nElements == 0)
	{
		dsi_ConsolePrint("SpawnObject <class name> \"spawn args\"");
		return;
	}

	if (argc >= 2)
		pSpawnArgs = argv[1];
	else
		pSpawnArgs = g_EmptyString;

	hClass = g_pServerMgr->m_pServerInterface->GetClass(argv[0]);
	if (!hClass)
	{
		dsi_ConsolePrint("Can't find class %s", argv[0]);
		return;
	}

	// Put it near the first client.
	INIT_OBJECTCREATESTRUCT(theStruct);

	pClient = (Client*)g_pServerMgr->m_Clients.m_Head.m_pNext->m_pData;
	theStruct.m_Pos = pClient->m_ViewPos;
	theStruct.m_Pos.z += 200.0f;

	pRet = g_pServerMgr->m_pServerInterface->CreateObjectProps(hClass, &theStruct, pSpawnArgs);
	if (pRet)
	{
		dsi_ConsolePrint("%s spawned successfully", argv[0]);
	}
	else
	{
		dsi_ConsolePrint("Error in CreateObjectProps");
	}
}


// ------------------------------------------------------------------ //
// Tables.
// ------------------------------------------------------------------ //

static LTCommandStruct g_ServerCommandStructs[] =
{
	{ "Portal", con_Portal, 0 },
	{ "ShowGameVars", con_ShowGameVars, 0 },
	{ "ShowUsedFiles", con_ShowUsedFiles, 0 },
	{ "world", con_ServerWorld, 0 },
	{ "PlayDemo", con_PlayDemo, 0 },
	{ "timedemo", con_TimeDemo, 0 },
	{ "objectinfo", con_ObjectInfo, 0 },
	{ "DisableWMPhysics", con_DisableWMPhysics, 0 },
	{ "ExhaustMemory", con_ExhaustMemory, 0 },
	{ "SpawnObject", con_SpawnObject, 0 },
};

#define NUM_SERVERCOMMANDSTRUCTS	(sizeof(g_ServerCommandStructs) / sizeof(LTCommandStruct))


// Console callbacks.
void sm_NewVar(ConsoleState *pState, LTCommandVar *pVar)
{
	CPacketRef pPacket;

	if (!pState->m_Unknown38)
		return;

	pPacket = packet_Get();

	if (stricmp(pVar->pVarName, "AutoDeactivate") == 0)
	{
		sm_ClearAutoDeactivate(g_pServerMgr);
	}

	pPacket->ResetWrite();
	pPacket->WriteString(pVar->pVarName);
	pPacket->WriteString(pVar->pStringVal);
	SendServerMessage((CServerMgr*)pState->m_Unknown38, SMSG_CONSOLEVAR, pPacket, MESSAGE_GUARANTEED);
}

void sm_VarChange(ConsoleState *pState, LTCommandVar *pVar)
{
	sm_NewVar(pState, pVar);
}


// ------------------------------------------------------------------ //
// Interface functions.
// ------------------------------------------------------------------ //

void sm_InitConsoleCommands(CServerMgr *pServerMgr, ConsoleState *pState)
{
	memset(pState, 0, sizeof(ConsoleState));

	pState->m_SaveFns = LTNULL;
	pState->m_nSaveFns = 0;

	pState->m_pEngineVars = GetEngineVars();
	pState->m_nEngineVars = GetNumEngineVars();

	pState->m_pCommandStructs = g_ServerCommandStructs;
	pState->m_nCommandStructs = NUM_SERVERCOMMANDSTRUCTS;

	pState->ConsolePrint = dsi_ConsolePrint;

	pState->Alloc = sc_Alloc;
	pState->Free = sc_Free;

	pState->NewVar = sm_NewVar;
	pState->VarChange = sm_VarChange;
	pState->m_Unknown38 = (DDWORD)pServerMgr;

	cc_InitState(pState);
}

void sm_TermConsoleCommands(ConsoleState *pState)
{
	cc_TermState(pState);
}

LTRESULT sm_HandleCommand(ConsoleState *pState, char *pCommand)
{
	g_CommandStatus = LT_OK;
	cc_HandleCommand(pState, pCommand);
	return g_CommandStatus;
}


// LT1: the server side of ServerDE::IntersectSegment (Shogo Linux: ServerIntersectSegment).
DBOOL ServerIntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo)
{
	if (g_pServerMgr && g_pServerMgr->m_pWorld)
		return i_IntersectSegment(pQuery, pInfo, g_pServerMgr->m_pWorld->m_pWorldBsp, TRUE);

	return FALSE;
}
