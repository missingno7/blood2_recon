// OURS: ordinary reconstruction of native LT1 console command callbacks.
// Ancestry: assets/external/gh_avp2_recon/src/client/consolecommands.cpp; native Blood II
// bytes, data and call lifetimes establish target differences. Original target filename/TU
// attribution remains uncertain; strict proof is recorded per image in the ledger.
#define __CLIENTSHELL_METHODS__ // This TU calls InitConsole and SendCommandToServer.
#include <new.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bdefs.h"
#include "de_memory.h"
#include "concommand.h"
#include "dhashtable.h"
#include "clientmgr_lt1.h"
#include "render_host_lt1.h"
#include "render.h"


#include "dsys.h"
// OURS TU-private consumed views, measured in native callbacks. No shared-header context changes.
struct FileRef_t { int m_FileType; char *m_pFilename; unsigned short m_FileID; };
typedef FileRef_t FileRef;
struct FileIdentifier_t;
FileIdentifier_t *cf_GetFileIdentifier(ClientFileMgr_t *,FileRef_t *,DBYTE);
struct ConsoleInputView {
    unsigned char beforeScale[0x30];
    BOOL (*ScaleTrigger)(InputMgr *,char *,char *,float,float,float,float);
    unsigned char beforeShow[0x58-0x34];
    BOOL (*ShowDeviceObjects)(char *);
    BOOL (*ShowInputDevices)();
};
LT1_CHECKOFFSET(ConsoleInputView,ShowDeviceObjects,0x58)
LT1_CHECKOFFSET(ConsoleInputView,ShowInputDevices,0x5c)
#define INPUTEX ((ConsoleInputView *)INPUTMGR)
#define CONRGB(r,g,b) (((r)<<16)|((g)<<8)|(b))
#define FILE_ANYFILE 0
#define FILE_CLIENTFILE 1
#define LTCLAMP(v,lo,hi) ((v)<(lo)?(lo):((v)>(hi)?(hi):(v)))

#define TYPECODE_WORLD 0
#define INPUTMGR (g_pClientMgr2->m_InputMgr)

// The console commands' client manager (AVP2 g_pCommandClientMgr; set by ClientMgr.cpp). Client .bss 0x90044,
// directly after this unit's g_ClientConsoleState (0x8fff8 + 0x4c) and before de_file's data.
CClientMgr *g_pClientMgr2;
extern DVector g_ConsoleModelAdd;
extern DVector g_ConsoleModelDirAdd;
extern char g_SSFile[];
extern BOOL g_bUpdateServer;
extern int g_ScreenWidth;
extern int g_ScreenHeight;
extern void dm_HeapCompact();
extern void con_WhitePrintf(char *pMsg, ...);
extern void con_Printf(uint32 color, int bLine, char *pMsg, ...);
extern DEEngineVar *GetEngineVars();
extern int GetNumEngineVars();
extern void input_SaveBindings(FILE *fp);
extern void dsi_PrintToConsole(char *pMsg, ...);
extern DRESULT cm_StartRenderFromGlobals(CClientMgr *);
extern DRESULT cm_ProcessError(CClientMgr *, DRESULT);
extern DRESULT r_TermRender(CClientMgr *, int);
extern SharedTexture *cm_AddSharedTexture(CClientMgr *, FileRef *);

ConsoleState g_ClientConsoleState;

// Parent owns the exact command-registration table and its declarations. The target table contains 30 entries,
// including RenderCommand/RCom aliasing and Scale/RebindTextures defined by their separate owners.
extern LTSaveFn g_SaveFns[2];
extern DECommandStruct g_LTCommandStructs[30];
#define NUM_SAVEFNS 2
#define NUM_COMMANDSTRUCTS 30

void c_CommandHandler(char *);
void _AddSoftSkyTexture(CClientMgr *,int,char *,char *);
void con_DoWorldCommand(char *pWorldName, char *pRecordFilename);


// Command-table entry 0 ("BlastServer", Client 0x86600) points at the shared empty function 0x4480 (also the render
// callback slot 12, render.cpp). Every sibling consolecommands.cpp (AVP2, Jupiter, NOLF2) defines con_BlastServer
// first with an #ifdef _DEBUG body, so the release body is empty. LT1 is not static: render.cpp takes its address.
void con_BlastServer(int argc, char *argv[])
{
}

// Seed function: con_ModelAdd from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_ModelAdd(int argc, char *argv[])
{
	if(argc >= 3)
	{
		g_ConsoleModelAdd.x = (float)atof(argv[0]);
		g_ConsoleModelAdd.y = (float)atof(argv[1]);
		g_ConsoleModelAdd.z = (float)atof(argv[2]);

		g_ConsoleModelAdd.x = LTCLAMP(g_ConsoleModelAdd.x, 0.0f, 250.0f);
		g_ConsoleModelAdd.y = LTCLAMP(g_ConsoleModelAdd.y, 0.0f, 250.0f);
		g_ConsoleModelAdd.z = LTCLAMP(g_ConsoleModelAdd.z, 0.0f, 250.0f);
	}
}

// Seed function: con_ModelDirAdd from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_ModelDirAdd(int argc, char *argv[])
{
	if(argc >= 3)
	{
		g_ConsoleModelDirAdd.x = (float)atof(argv[0]);
		g_ConsoleModelDirAdd.y = (float)atof(argv[1]);
		g_ConsoleModelDirAdd.z = (float)atof(argv[2]);

		g_ConsoleModelDirAdd.x = LTCLAMP(g_ConsoleModelDirAdd.x, 0.0f, 250.0f);
		g_ConsoleModelDirAdd.y = LTCLAMP(g_ConsoleModelDirAdd.y, 0.0f, 250.0f);
		g_ConsoleModelDirAdd.z = LTCLAMP(g_ConsoleModelDirAdd.z, 0.0f, 250.0f);
	}
}

// Seed function: con_World from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_World(int argc, char *argv[])
{
	if(argc >= 1)
	{
		con_DoWorldCommand(argv[0], NULL);
	}
	else
	{
		dsi_PrintToConsole("World <world name>");
	}
}

// Target-native body for c_DoWorldCommand (RVA 0x17030); AVP2's later world-not-found branch is not present here.
void con_DoWorldCommand(char *pWorldName, char *pRecordFilename)
{
    CClientShell *pShell = NULL;
    char str[200], testName[200];
    FileRef ref;
    StartGameRequest request;

    memset(&request, 0, sizeof(request));
    sprintf(testName, "%s.dat", pWorldName);
    ref.m_pFilename = testName;
    ref.m_FileType = FILE_ANYFILE;
    if(!cf_GetFileIdentifier(g_pClientMgr2->m_hFileMgr, &ref, TYPECODE_WORLD))
    {
        sprintf(testName, "worlds\\%s.dat", pWorldName);
        ref.m_pFilename = testName;
        if(cf_GetFileIdentifier(g_pClientMgr2->m_hFileMgr, &ref, TYPECODE_WORLD))
        {
            sprintf(testName, "worlds\\%s", pWorldName);
            pWorldName = testName;
        }
    }

    if(pRecordFilename)
    {
        strncpy(request.m_RecordFilename, pRecordFilename, MAX_SGR_STRINGLEN - 1);
        request.m_RecordFilename[MAX_SGR_STRINGLEN - 1] = 0;
    }

    pShell = g_pClientMgr2->m_pCurShell;
    if(pShell && (pShell->m_ShellMode == STARTGAME_NORMAL || pShell->m_ShellMode == STARTGAME_HOST) &&
        request.m_RecordFilename[0] != 0)
    {
        sprintf(str, "world %s", pWorldName);
        pShell->SendCommandToServer(str);
    }
    else
    {
        request.m_Type = STARTGAME_NORMAL;
        strncpy(request.m_WorldName, pWorldName, MAX_SGR_STRINGLEN);
        g_pClientMgr2->StartShell(&request);
    }
}

// Seed function: con_TimeDemo from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_TimeDemo(int argc, char *argv[])
{
	char str[256];
	StartGameRequest request;

	if(argc >= 1)
	{
		if(!g_pClientMgr2->m_pCurShell)
		{
			memset(&request, 0, sizeof(request));
			request.m_Type = STARTGAME_NORMAL;
			g_pClientMgr2->StartShell(&request);
			if(!g_pClientMgr2->m_pCurShell)
			{
				dsi_PrintToConsole("Unable to start a server to run demo.");
				return;
			}
		}

		sprintf(str, "timedemo %s", argv[0]);
		g_pClientMgr2->m_pCurShell->SendCommandToServer(str);
	}
	else
	{
		dsi_PrintToConsole("TimeDemo <record filename (w/o extension)>");
	}
}

// Seed function: con_EnableDevice from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_EnableDevice(int argc, char *argv[])
{
	if( argc >= 1 )
	{
		if( !INPUTMGR->EnableDevice(INPUTMGR, argv[0]) )
			con_Printf( CONRGB(255,255,255), 1, "Error enabling device: %s", argv[0] );
	}
}

// Seed function: con_Bind from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_Bind( int argc, char *argv[] )
{
	int i;

	if( argc >= 2 )
	{
		INPUTMGR->ClearBindings(INPUTMGR, argv[0], argv[1]);

		for(i=2; i < argc; i++)
		{
			if(!INPUTMGR->AddBinding(INPUTMGR, argv[0], argv[1], argv[i], 0.0f, 0.0f))
			{
				con_Printf(CONRGB(255,255,255), 1, "Error binding device: %s, trigger: %s",
					argv[0], argv[1]);
			}
		}
	}
}

// Seed function: con_RangeBind from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_RangeBind( int argc, char *argv[] )
{
	int i, nActions;

	if( argc >= 4 )
	{
		INPUTMGR->ClearBindings(INPUTMGR, argv[0], argv[1]);

		nActions = (argc - 2) / 3;
		for(i=0; i < nActions; i++)
		{
			if(!INPUTMGR->AddBinding(INPUTMGR, argv[0], argv[1],
				argv[i*3+4], (float)atof(argv[i*3+2]), (float)atof(argv[i*3+3])))
			{
				con_Printf(CONRGB(255,255,255), 1, "Error binding device: %s, trigger: %s",
					argv[0], argv[1]);
			}
		}
	}
}

// Seed function: con_RangeScale from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_RangeScale( int argc, char *argv[] )
{
	if( argc >= 5 )
	{
		if( !INPUTEX->ScaleTrigger(INPUTMGR, argv[0], argv[1], (float)atof(argv[2]),
				(float)atof(argv[3]), (float)atof(argv[4]), (float)atof(argv[5]) ))
			con_Printf( CONRGB(255,255,255), 1, "Error finding device: %s, trigger: %s",
				argv[0], argv[1] );
	}
}

// Target command-table handler at RVA 0x17590. InputMgr slot +0x58 is parent-owned shared ABI work.
void con_ShowDeviceObjects(int argc, char *argv[])
{
    if(argc >= 1 && !INPUTEX->ShowDeviceObjects(argv[0]))
        con_Printf(CONRGB(255,255,255), 1, "Error finding device: %s", argv[0]);
}

// Target command-table handler at RVA 0x175d0. InputMgr slot +0x5c is parent-owned shared ABI work.
void con_ShowInputDevices(int argc, char *argv[])
{
    (void)argc; (void)argv;
    if(!INPUTEX->ShowInputDevices())
        con_Printf(CONRGB(255,255,255), 1, "Error unable to display input devices");
}

// Seed function: con_AddAction from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_AddAction(int argc, char *argv[])
{
	if(argc >= 2)
	{
		INPUTMGR->AddAction(INPUTMGR, argv[0], atoi(argv[1]));
	}
}

// Seed function: con_SSFile from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_SSFile( int argc, char *argv[] )
{
	if(argc >= 1)
	{
		strcpy(g_SSFile, argv[0]);
	}
}

// Seed function: con_UpdateServer from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_UpdateServer(int argc, char *argv[])
{
	// This is a command because you never really want to save this variable in the config file.
	if(argc >= 1)
	{
		g_bUpdateServer = (BOOL)atoi(argv[0]);
	}
}

// Seed function: con_RenderCommand from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_RenderCommand(int argc, char *argv[])
{
	if(r_GetRenderStruct())
		r_GetRenderStruct()->RenderCommand(argc, argv);
}

// Seed function: con_RestartConsole from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_RestartConsole(int argc, char *argv[])
{
	g_pClientMgr2->InitConsole();
}

// Seed function: con_RestartRender from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_RestartRender(int argc, char *argv[])
{
	char str[245];
	DRESULT dResult;

	// Set renderdll automatically.
	if(argc > 0)
	{
		sprintf(str, "renderDLL %s", argv[0]);
		c_CommandHandler(str);
	}

	r_TermRender(g_pClientMgr2, 1);

	if((dResult = cm_StartRenderFromGlobals(g_pClientMgr2)) != DE_OK)
	{
		cm_ProcessError(g_pClientMgr2, dResult | ERROR_SHUTDOWN);
	}
}

// Seed function: con_ResizeScreen from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_ResizeScreen(int argc, char *argv[])
{
	uint32 oldScreenWidth, oldScreenHeight;
	DRESULT dResult;

	if(argc >= 2)
	{
		oldScreenWidth = g_ScreenWidth;
		oldScreenHeight = g_ScreenHeight;

		g_ScreenWidth = atoi(argv[0]);
		g_ScreenHeight = atoi(argv[1]);

		con_Printf(CONRGB(0,255,0), 1, "Setting screen to %dx%d", g_ScreenWidth, g_ScreenHeight);

		r_TermRender(g_pClientMgr2, 1);

		if(cm_StartRenderFromGlobals(g_pClientMgr2) != DE_OK)
		{
			g_ScreenWidth = oldScreenWidth;
			g_ScreenHeight = oldScreenHeight;

			if((dResult = cm_StartRenderFromGlobals(g_pClientMgr2)) != DE_OK)
			{
				cm_ProcessError(g_pClientMgr2, dResult | ERROR_SHUTDOWN);
			}
		}
	}
}

// Seed function: con_ServerCommand from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_ServerCommand(int argc, char *argv[])
{
	char tempStr[300], fullCommand[500];
	int i;

	if(argc >= 1)
	{
		if(g_pClientMgr2->m_pCurShell)
		{
			// 'unparse' the string to send it to the server.
			fullCommand[0] = 0;
			for(i=0; i < argc; i++)
			{
				sprintf(tempStr, "\"%s\" ", argv[i]);
				strcat(fullCommand, tempStr);
			}

			g_pClientMgr2->m_pCurShell->SendCommandToServer(fullCommand);
		}
	}
}

// Seed function: con_Quit from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_Quit(int argc, char *argv[])
{
	dsi_OnClientShutdown( NULL );
}

// Seed function: con_ListInputDevices from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_ListInputDevices(int argc, char *argv[])
{
	INPUTMGR->ListDevices(INPUTMGR);
}

// Seed function: con_EnvMap from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_EnvMap(int argc, char *argv[])
{
	FileRef ref;

	if(g_pClientMgr2 && argc >= 1)
	{
		ref.m_FileType = FILE_CLIENTFILE;
		ref.m_pFilename = argv[0];
		g_Render.m_pEnvMapTexture = cm_AddSharedTexture(g_pClientMgr2, &ref);
		if(g_Render.m_pEnvMapTexture)
			dsi_PrintToConsole("Environment map set to %s.", argv[0]);
		else
			dsi_PrintToConsole("Couldn't find texture %s.", argv[0]);
	}
}

// Command-table handler "RebindTextures" at RVA 0x17960 (19 bytes: test g_pClientMgr2, call 0xfe90).
// Seed: AVP2-Reconstructed src/client/consolecommands.cpp con_RebindTextures (g_pCommandClientMgr there).
extern void cm_RebindTextures(CClientMgr *);	// ClientMgr.cpp 0xfe90
void con_RebindTextures(int argc, char *argv[])
{
	if(g_pClientMgr2)
	{
		cm_RebindTextures(g_pClientMgr2);
	}
}

// Target command-table handler at RVA 0x17980. Callee name/body evidence is in ClientMgr.cpp and Shogo Mac symbols.
extern void cm_SetMasterPalette(CClientMgr *, char *);
void con_MasterPalette(int argc, char *argv[])
{
    if(g_pClientMgr2)
    {
        if(argc == 0)
            cm_SetMasterPalette(g_pClientMgr2, NULL);
        else
            cm_SetMasterPalette(g_pClientMgr2, argv[0]);
    }
}

// Target command-table handler at RVA 0x179b0. Renderer callback variable name is an explicit scratch hypothesis;
// absolute target slot 0x4911b0 is proven, but its canonical symbol name is not.

void con_SoftSky(int argc, char *argv[])
{
    CClientMgr *pClientMgr = g_pClientMgr2;
    if(!pClientMgr)
        return;
    memset(pClientMgr->m_Unk_101C, 0, sizeof(pClientMgr->m_Unk_101C));
    if(argc > 0)
    {
        _AddSoftSkyTexture(pClientMgr, 0, argv[0], "_lf.dtx");
        _AddSoftSkyTexture(pClientMgr, 1, argv[0], "_rt.dtx");
        _AddSoftSkyTexture(pClientMgr, 2, argv[0], "_dn.dtx");
        _AddSoftSkyTexture(pClientMgr, 3, argv[0], "_up.dtx");
        _AddSoftSkyTexture(pClientMgr, 4, argv[0], "_bk.dtx");
        _AddSoftSkyTexture(pClientMgr, 5, argv[0], "_fr.dtx");
    }
    if(r_IsRenderInitted())
        r_GetRenderStruct()->SetSoftSky((SharedTexture **)pClientMgr->m_Unk_101C);
}

// Target helper at RVA 0x17a70; native name is supported by the Shogo Mac sibling symbol.
extern SharedTexture *cm_AddSharedTexture(CClientMgr *, FileRef *);
void _AddSoftSkyTexture(CClientMgr *pClientMgr, int nIndex, char *pTexture, char *pSuffix)
{
    char filename[256];
    FileRef ref;
    sprintf(filename, "%s%s", pTexture, pSuffix);
    ref.m_FileType = FILE_ANYFILE;
    ref.m_pFilename = filename;
    SharedTexture *pSharedTexture = cm_AddSharedTexture(pClientMgr, &ref);
    pClientMgr->m_Unk_101C[nIndex] = (DDWORD)pSharedTexture;
    if(!pSharedTexture)
        dsi_PrintToConsole("Unable to find sky texture '%s'", filename);
}

// Seed function: con_HeapCompact from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_HeapCompact(int argc, char *argv[])
{
	dm_HeapCompact();
}

// Target-native body for SaveModelAdd (RVA 0x17b00). The native string set contains only these two lines.
void SaveModelAdd(FILE *fp)
{
    fprintf(fp, "ModelAdd %f %f %f\n", g_ConsoleModelAdd.x, g_ConsoleModelAdd.y, g_ConsoleModelAdd.z);
    fprintf(fp, "ModelDirAdd %f %f %f\n", g_ConsoleModelDirAdd.x, g_ConsoleModelDirAdd.y, g_ConsoleModelDirAdd.z);
}

// Seed function: con_ListCommands from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_ListCommands(int argc, char *argv[])
{
	int i;

	for(i=0; i < g_ClientConsoleState.m_nCommandStructs; i++)
	{
		con_WhitePrintf(g_ClientConsoleState.m_pCommandStructs[i].pCmdName);
	}
}

// Seed function: con_Set from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void con_Set(int argc, char *argv[])
{
	DECommandVar *pCurVar;
	__hhashiterator *hIterator;
	__hhashelement *hElement;
	hIterator = hs_GetFirstElement( g_ClientConsoleState.m_VarHash );
	while(hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
		if( !hElement )
			continue;

		pCurVar = ( DECommandVar * )hs_GetElementUserData( hElement );
		cc_PrintVarDescription(&g_ClientConsoleState, pCurVar);
	}
}

// Target-native c_InitConsoleCommands (RVA 0x17c00): 30 entries, 2 save functions, three callback slots.
// OURS allocator-hook name; native callback17bf0 frees throughdfree.
void c_ConsoleFree(void *p) { dfree(p); }

void c_InitConsoleCommands()
{
	memset(&g_ClientConsoleState, 0, sizeof(g_ClientConsoleState));

	g_ClientConsoleState.m_SaveFns = g_SaveFns;
	g_ClientConsoleState.m_nSaveFns = NUM_SAVEFNS;

	g_ClientConsoleState.m_pEngineVars = GetEngineVars();
	g_ClientConsoleState.m_nEngineVars = GetNumEngineVars();

	g_ClientConsoleState.m_pCommandStructs = g_LTCommandStructs;
	g_ClientConsoleState.m_nCommandStructs = NUM_COMMANDSTRUCTS;

	g_ClientConsoleState.ConsolePrint = con_WhitePrintf;

	g_ClientConsoleState.Alloc = (void *(*)(unsigned long))(void *(*)(unsigned int))::operator new;
	g_ClientConsoleState.Free = c_ConsoleFree;

	cc_InitState(&g_ClientConsoleState);

}

// Seed function: c_TermConsoleCommands from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void c_TermConsoleCommands()
{
	cc_TermState(&g_ClientConsoleState);
}

// Seed function: c_CommandHandler from assets/external/gh_avp2_recon/src/client/consolecommands.cpp.
void c_CommandHandler(char *pCommand)
{
	cc_HandleCommand(&g_ClientConsoleState, pCommand);
}

// Native 30-entry registration table; aliases retained, separate-owner handlers remain dependencies.
extern void con_Scale(int,char **);
DECommandStruct g_LTCommandStructs[30] = {
    {"BlastServer",con_BlastServer,0},
    {"ListInputDevices",con_ListInputDevices,0},
    {"quit",con_Quit,0},
    {"serv",con_ServerCommand,0},
    {"ModelAdd",con_ModelAdd,0},
    {"ModelDirAdd",con_ModelDirAdd,0},
    {"World",con_World,0},
    {"TimeDemo",con_TimeDemo,0},
    {"EnableDevice",con_EnableDevice,0},
    {"RangeBind",con_RangeBind,0},
    {"Bind",con_Bind,0},
    {"Scale",con_Scale,0},
    {"RangeScale",con_RangeScale,0},
    {"AddAction",con_AddAction,0},
    {"SSFile",con_SSFile,0},
    {"UpdateServer",con_UpdateServer,0},
    {"RenderCommand",con_RenderCommand,0},
    {"RCom",con_RenderCommand,0},
    {"Set",con_Set,0},
    {"ListCommands",con_ListCommands,0},
    {"RestartConsole",con_RestartConsole,0},
    {"RestartRender",con_RestartRender,0},
    {"ResizeScreen",con_ResizeScreen,0},
    {"EnvMap",con_EnvMap,0},
    {"RebindTextures",con_RebindTextures,0},
    {"MasterPalette",con_MasterPalette,0},
    {"SoftSky",con_SoftSky,0},
    {"HeapCompact",con_HeapCompact,0},
    {"ShowDeviceObjects",con_ShowDeviceObjects,0},
    {"ShowInputDevices",con_ShowInputDevices,0},
};
LTSaveFn g_SaveFns[2] = {input_SaveBindings,SaveModelAdd};

// OUR candidate body for the existing Scale callback registration.
// AVP2-Reconstructed source: src/client/consolecommands.cpp, con_Scale at LITHTECH 0x4229d0.
// Blood II Client.exe command-table/atlas entry: RVA 0x17490, 104 bytes.
// Uses the current TU's consumed INPUTEX::ScaleTrigger view; no API or layout change is proposed.
void con_Scale(int argc, char *argv[])
{
    if(argc >= 3)
    {
        if(!INPUTEX->ScaleTrigger(INPUTMGR, argv[0], argv[1], (float)atof(argv[2]),
                                 0.0f, 0.0f, 0.0f))
        {
            con_Printf(CONRGB(255,255,255), 1, "Error finding device: %s, trigger: %s",
                       argv[0], argv[1]);
        }
    }
}
