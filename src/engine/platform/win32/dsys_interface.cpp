// dsys_interface.cpp -- the server engine's system interface (dsi_*): startup/shutdown of the engine
// subsystems, error messages from the message DLL, loading of the object module and server shell.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\win\dsys_interface.cpp (ASSERT path in the Shogo 2.2 debug server.dll).
// Names: every function name and the globals g_StringMap/g_hResourceModule agree with the symbolised
//   Shogo Linux server.dll (SIBLING_SYMBOL), whose dsi_LoadServerObjects has the same call sequence;
//   RETURN_ERROR names are the original strings of Blood II 2.1 (note "LoadObjectsInDirectory").
// Seed: Jupiter Tools/shared/engine/dsys_interface.cpp and runtime/kernel/src/sys/win/dsys_interface.cpp
//   (later generation) -- dsi_SetupMessage, _GetOrCopyFile, dsi_LoadServerObjects statement shapes.
// Back-evolved to 2.1 (binary-guided): de_msg.dll; the object module and the server shell come from
//   object.lto (cb_LoadModule, then sb_LoadModule on the same file); sres.dll is bound as the server
//   resource module; dsi_Init also initializes an extra subsystem (0x1a2f4/0x1a30a, not in the Linux
//   build: names OURS); dsi_PrintToConsole/dsi_OnMemoryFailure report through the server
//   application's ServerAppHandler; dsi_OnReturnError is empty (its body is folded with other empty
//   functions at 0x25cdb, among them df_Term).
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: comments, local names, the names of the extra init/term pair.
// Client.exe (DE_CLIENT_COMPILE; legacy seed pass, docs/seed_pass/jupiter_legacy.md): the same file is
//   compiled into Client.exe (0x21490..0x22519, between DStream and dtxmgr in link order); the server part
//   above compiles unchanged, the client part is back-evolved from the DE_CLIENT_COMPILE branch of Jupiter
//   tools/shared/engine/dsys_interface.cpp (same functions in the same order as the image). LT1 deltas
//   (binary-guided): r_TermRender(mgr, 1) / r_InitRender(mgr, mode); no localized cresl.dll; no
//   GetDefaultWorld / GetVersionInfo; dsi_ClientSleep without the ms>0 test; dsi_PrintToConsole formats
//   with vsprintf; dsi_DoErrorMessage tests the renderer's m_bInitted global.
// Ours (client part): the CClientMgr fields used (clientmgr_lt1.h), the extern declarations below.

#include "bdefs.h"
#include <stdio.h>
#include <objbase.h>
#include "bindmgr.h"
#include "de_memory.h"
#include "stringmgr.h"
#include "ServerMgr.h"
#include "appresource.h"
#include "de_file.h"
#include "dsys_interface.h"



void    obj_Init();
void    obj_Term();
void    packet_Init();
void    packet_Term();
int     ld_InitLeechBank();         // OURS (name): Server.dll 0x1a2f4
int     ld_TermLeechBank();         // OURS (name): Server.dll 0x1a30a

struct ShellBindModule;
int     sb_LoadModule(char *pModuleName, char *pShellName, ShellBindModule **ppModule, int version, int *pVersion);
void    sb_UnloadShellModule(ShellBindModule *pModule);
void    sb_GetShellFunctions(ShellBindModule *pModule, CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete);

int     dsi_Init();
void    dsi_Term();

#define SB_CANTFINDMODULE   0       // OURS (names); values from dsi_LoadServerObjects
#define SB_NOTSHELLMODULE   1
#define SB_VERSIONMISMATCH  2


BOOL g_bComInitialized = FALSE;
HINSTANCE g_hResourceModule = NULL;


	struct LTSysResultString
	{
		unsigned long dResult;
		unsigned long string_id;
	};
	
	LTSysResultString g_StringMap[] =
	{
    DE_SERVERERROR,             IDS_SERVERERROR,
    DE_ERRORLOADINGRENDERDLL,   IDS_ERRORLOADINGRENDERDLL,
    DE_MISSINGWORLDMODEL,       IDS_MISSINGWORLDMODEL,
    DE_CANTLOADGAMERESOURCES,   IDS_CANTLOADGAMERESOURCES,
    DE_CANTINITIALIZEINPUT,     IDS_CANTINITIALIZEINPUT,
    DE_MISSINGSHELLDLL,         IDS_MISSINGSHELLDLL,
    DE_INVALIDSHELLDLL,         IDS_INVALIDSHELLDLL,
    DE_INVALIDSHELLDLLVERSION,  IDS_INVALIDSHELLDLLVERSION,
    DE_CANTCREATECLIENTSHELL,   IDS_CANTCREATECLIENTSHELL,
    DE_UNABLETOINITSOUND,       IDS_UNABLETOINITSOUND,
    DE_MISSINGWORLDFILE,        IDS_MISSINGWORLDFILE,
    DE_INVALIDWORLDFILE,        IDS_INVALIDWORLDFILE,
    DE_INVALIDSERVERPACKET,     IDS_INVALIDSERVERPACKET,
    DE_MISSINGSPRITEFILE,       IDS_MISSINGSPRITEFILE,
    DE_INVALIDSPRITEFILE,       IDS_INVALIDSPRITEFILE,
    DE_MISSINGMODELFILE,        IDS_MISSINGMODELFILE,
    DE_INVALIDMODELFILE,        IDS_INVALIDMODELFILE,
    DE_UNABLETORESTOREVIDEO,    IDS_UNABLETORESTOREVIDEO,
    DE_MISSINGCLASS,            IDS_MISSINGCLASS,
    DE_CANTCREATESERVERSHELL,   IDS_CANTCREATESERVERSHELL,
    DE_INVALIDOBJECTDLLVERSION, IDS_INVALIDOBJECTDLLVERSION,
    DE_ERRORINITTINGNETDRIVER,  IDS_ERRORINITTINGNETDRIVER,
    DE_USERCANCELED,            IDS_USERCANCELED,
    DE_CANTRESTOREOBJECT,       IDS_CANTRESTOREOBJECT,
    LT_NOGAMERESOURCES,         IDS_NOGAMERESOURCES,
    LT_ERRORCOPYINGFILE,        IDS_ERRORCOPYINGFILE,
    LT_INVALIDNETVERSION,       IDS_INVALIDNETVERSION
	};

	#define STRINGMAP_SIZE (sizeof(g_StringMap) / sizeof(g_StringMap[0]))


void dsi_OnReturnError(int err)
{
#ifdef DE_CLIENT_COMPILE
	if(g_ClientGlob.m_bBreakOnError)
	{
		DebugBreak();
	}
#endif
}


	// --------------------------------------------------------------- //
	// Internal functions.
	// --------------------------------------------------------------- //

static BOOL dsi_LoadResourceModule()
	{
    g_hResourceModule = LoadLibrary("de_msg.dll");
		return !!g_hResourceModule;
	}

	static void dsi_UnloadResourceModule()
	{
		if(g_hResourceModule)
		{
			FreeLibrary(g_hResourceModule);
        g_hResourceModule = NULL;
		}
	}


DRESULT dsi_SetupMessage(char *pMsg, int maxMsgLen, DRESULT dResult, va_list marker)
	{
		int i;
		unsigned long resultCode, stringID;
    BOOL bFound;
    DDWORD args[4], nBytes;
		char tempBuffer[500];

		pMsg[0] = 0;

		if(!g_hResourceModule)
		{
			sprintf(pMsg, "<missing resource DLL>");
			return LT_ERROR;
		}

		// Try to find the error code.
    bFound = FALSE;
		resultCode = ERROR_CODE(dResult);
		for(i=0; i < STRINGMAP_SIZE; i++)
		{
			if(g_StringMap[i].dResult == resultCode)
			{
            bFound = TRUE;
				stringID = g_StringMap[i].string_id;
				break;
			}
		}

		if(bFound)
		{
			nBytes = LoadString(g_hResourceModule, stringID, tempBuffer, sizeof(tempBuffer)-1);
			if(nBytes > 0)
			{
				// Format it.
				nBytes = FormatMessage(FORMAT_MESSAGE_FROM_STRING,
					tempBuffer,
					0,
					0,
					pMsg,
					maxMsgLen,
					&marker
					);

				if(nBytes > 0)
					return LT_OK;
			}
		}

		// Ok, format the default message.
		args[0] = resultCode;
		nBytes = FormatMessage(FORMAT_MESSAGE_FROM_HMODULE|FORMAT_MESSAGE_ARGUMENT_ARRAY,
			g_hResourceModule,
			IDS_GENERIC_ERROR,
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			pMsg,
			maxMsgLen,
			(va_list*)args
			);

		if(nBytes > 0)
		{
			return LT_OK;
		}
		else
		{
			sprintf(pMsg, "<invalid resource DLL>");
			return LT_ERROR;
		}
	}


	// --------------------------------------------------------------- //
	// External functions.
	// --------------------------------------------------------------- //

	int dsi_Init()
	{
		HRESULT hResult;

    hResult = CoInitialize(NULL);
		if(SUCCEEDED(hResult))
		{
        g_bComInitialized = TRUE;
		}
		else
		{
			return 1;
		}

		dm_Init();	// Memory manager.
    ld_InitLeechBank();
		str_Init();	// String manager.
		df_Init();	// File manager.
		obj_Init();	// Object manager.
		packet_Init();

		if(dsi_LoadResourceModule())
		{
			return 0;
		}
		else
		{
			dsi_Term();
			return 1;
		}
	}


	void dsi_Term()
	{
		packet_Term();
		obj_Term();
		df_Term();
		str_Term();
    ld_TermLeechBank();
		dm_Term();

		dsi_UnloadResourceModule();
		
		if(g_bComInitialized)
		{
			CoUninitialize();
        g_bComInitialized = FALSE;
		}
	}


DRESULT _GetOrCopyFile(CServerMgr *pMgr, char *pTempPath, char *pFilename, char *pOutName, int outNameLen)
	{
		ServerFileTree *pTree;
		int status;
    DRESULT dResult;
		char tempFilename[MAX_PATH];
		
    if(sf_DoesFileExist(&pMgr->m_FileMgr, pFilename, &pTree, NULL) && (df_GetTreeType(pTree->m_hFileTree) == DosTree))
		{
			status = df_GetFullFilename(pTree->m_hFileTree, pFilename, pOutName, outNameLen);
			ASSERT(status != 0);
			return LT_OK;
		}
		else
		{		
			sprintf(pOutName, "%s%s", pTempPath, pFilename);
			dResult = sf_CopyFile(&pMgr->m_FileMgr, pFilename, pOutName);
			if(dResult == LT_OK)
			{
				return LT_OK;
			}
			else
			{
				// Try a temp file.
				if(GetTempFileName(pTempPath, pFilename, 0, tempFilename))
				{
					dResult = sf_CopyFile(&pMgr->m_FileMgr, pFilename, tempFilename);
					if(dResult == LT_OK)
					{
						strncpy(pOutName, tempFilename, outNameLen-1);
						return LT_OK;
					}
					else
					{
						return dResult;
					}
				}
				else
				{
					return dResult;
				}
			}
		}
	}


DRESULT dsi_LoadServerObjects(CClassMgr *pInfo)
	{
		char fileName[256], path[200];
		int status, version;
		CServerMgr *pMgr;
		char *pDLLName;


		pMgr = pInfo->m_pServerMgr;

		// Get the temp path.
		if(!GetTempPath(sizeof(path), path))
		{
			strcpy(path, ".\\");
		}

    // Load the object module.
		pDLLName = "object.lto";
		if(_GetOrCopyFile(pMgr, path, pDLLName, fileName, sizeof(fileName)) == LT_OK)
		{
        status = cb_LoadModule(fileName, pMgr->m_pServerInterface, &pInfo->m_ClassModule, &version);
        if(status == CB_NOERROR)
        {
            // Load the server shell (it's in the same module).
            status = sb_LoadModule(fileName, "ServerShell", &pInfo->m_hShellModule, SERVERSHELL_VERSION, &version);
			if(status == SB_CANTFINDMODULE)
			{
                sm_SetupError(pMgr, DE_MISSINGSHELLDLL, fileName);
                RETURN_ERROR_PARAM(1, LoadServerObjects, DE_MISSINGSHELLDLL, pDLLName);
			}
			else if(status == SB_NOTSHELLMODULE)
			{
                sm_SetupError(pMgr, DE_INVALIDSHELLDLL, fileName);
                RETURN_ERROR_PARAM(1, LoadServerObjects, DE_INVALIDSHELLDLL, pDLLName);
			}
			else if(status == SB_VERSIONMISMATCH)
			{
                sm_SetupError(pMgr, DE_INVALIDSHELLDLLVERSION, fileName, version, SERVERSHELL_VERSION);
                RETURN_ERROR_PARAM(1, LoadServerObjects, DE_INVALIDSHELLDLLVERSION, pDLLName);
            }

            sb_GetShellFunctions(pInfo->m_hShellModule, &pInfo->m_CreateServerShellFn, &pInfo->m_DeleteServerShellFn);

            // Load the server resource module.
            if(_GetOrCopyFile(pMgr, path, "sres.dll", fileName, sizeof(fileName)) == LT_OK)
            {
                if(bm_BindModule(fileName, &pInfo->m_hServerResourceModule) == BIND_NOERROR)
                    return LT_OK;
            }

            sb_UnloadShellModule(pInfo->m_hShellModule);
            pInfo->m_hShellModule = NULL;

					sm_SetupError(pMgr, LT_ERRORCOPYINGFILE, "sres.dll");
					RETURN_ERROR_PARAM(1, LoadServerObjects, LT_ERRORCOPYINGFILE, "sres.dll");
				}
		else if(status == CB_CANTFINDMODULE)
		{
            sm_SetupError(pMgr, DE_INVALIDOBJECTDLL, pDLLName);
            RETURN_ERROR_PARAM(1, LoadObjectsInDirectory, DE_INVALIDOBJECTDLL, pDLLName);
		}
		else if(status == CB_NOTCLASSMODULE)
		{
            sm_SetupError(pMgr, DE_INVALIDOBJECTDLL, pDLLName);
            RETURN_ERROR_PARAM(1, LoadObjectsInDirectory, DE_INVALIDOBJECTDLL, pDLLName);
        }
        else
        {
            sm_SetupError(pMgr, DE_INVALIDOBJECTDLLVERSION, pDLLName, version, SERVEROBJ_VERSION);
            RETURN_ERROR_PARAM(1, LoadObjectsInDirectory, DE_INVALIDOBJECTDLLVERSION, pDLLName);
        }
		}
		else
		{
			sm_SetupError(pMgr, LT_ERRORCOPYINGFILE, pDLLName);
			RETURN_ERROR_PARAM(1, LoadServerObjects, LT_ERRORCOPYINGFILE, pDLLName);
		}
	}


#ifdef DE_CLIENT_COMPILE
		#include <io.h>
		#include "de_memory.h"
		#include "clientmgr_lt1.h"
		#include "render_host_lt1.h"

		// Other client TUs (ours: declarations; names (S)/(A)/(J), addresses Client.exe).
		#define CONRGB(r,g,b) (((DDWORD)(b)<<16) | ((DDWORD)(g)<<8) | (DDWORD)(r))   // as concommand.cpp
		void    con_PrintString(DDWORD theColor, int filterLevel, char *pMsg);         // 0x16bb0
		DRESULT r_InitRender(CClientMgr *pClientMgr, RMode *pMode);                     // 0x45230
		extern RMode g_RMode;                                                           // 0x490fb0 (J name)
		void    ee_InitSurfaceEffects(CClientMgr *pClientMgr);                          // 0x23120 (J name)

		struct FileIdentifier_t                 // (A) FileIdentifier; LT1 tag name ours
		{
			void        *m_pData;
			DLink       m_Link;
			HDEFILETREE m_hFileTree;            // +0x10 [STRICT _GetOrCopyClientFile]
		};
		struct FileRef_t                        // (S) type name (cf_GetFileIdentifier mangling)
		{
			int         m_FileType;
			char        *m_pFilename;
			void        *m_pUnknown;            // OURS: LT1 FileRef_t is 12 bytes (stack frame of _GetOrCopyClientFile)
		};
		#define FILE_ANYFILE    0               // (A) name; value from the image
		#define TYPECODE_DLL    5               // (A) name; value from the image
		FileIdentifier_t* cf_GetFileIdentifier(ClientFileMgr_t *hFileMgr, FileRef_t *pRef, unsigned char typeCode);   // 0x4690 (S)
		DRESULT cf_CopyFile(ClientFileMgr_t *hFileMgr, char *pSrcFilename, char *pDestFilename);                        // 0x4940 (S)

		struct ShellBindModule;
		#define SB_NOERROR      -1              // OURS (name); value from dsi_InitClientShellDE
		// shellbind.cpp is one TU for both shells (Client.exe 0x58f20..0x5909f): the client calls the same
		// sb_UnloadShellModule (0x59050) and sb_GetShellFunctions (0x59070) declared above for the server.
		typedef void* (*CreateShellFn)(void *pClientDE);
		typedef void  (*DeleteShellFn)(void *pShell);

		typedef RMode* (*GetSupportedModesFn)();                   // render DLL exports (J names)
		typedef void (*FreeModeListFn)(RMode *pModes);


		static void dsi_GetDLLModes(char *pDLLName, RMode **pMyList)
		{
			HINSTANCE hDLL;
			GetSupportedModesFn getModes;
			FreeModeListFn freeModes;
			RMode *pMyMode;
			RMode *pListHead, *pCur;

			hDLL = LoadLibrary(pDLLName);
			if(hDLL)
			{
				getModes = (GetSupportedModesFn)GetProcAddress(hDLL, "GetSupportedModes");
				freeModes = (FreeModeListFn)GetProcAddress(hDLL, "FreeModeList");
				
				if(getModes && freeModes)
				{
					pListHead = getModes();
					
					// Copy the mode list.
					pCur = pListHead;
					while(pCur)
					{
						pMyMode = (RMode*)dalloc(sizeof(RMode));
						memcpy(pMyMode, pCur, sizeof(RMode));
						strncpy(pMyMode->m_RenderDLL, pDLLName, sizeof(pMyMode->m_RenderDLL)-1);

						pMyMode->m_pNext = *pMyList;
						*pMyList = pMyMode;
						
						pCur = pCur->m_pNext;
					}						
				
					freeModes(pListHead);
				}

				FreeLibrary(hDLL);
			}
		}


		RMode* dsi_GetRenderModes()
		{
			RMode *pList;
			_finddata_t data;
			long handle, status;


			pList = NULL;

			handle = status = _findfirst("*.ren", &data);
			while(status != -1)
			{
				if(!(data.attrib & _A_SUBDIR))
				{
					dsi_GetDLLModes(data.name, &pList);
				}

				status = _findnext(handle, &data);
			}

			return pList;
		}


		void dsi_RelinquishRenderModes(RMode *pMode)
		{
			RMode *pCur, *pNext;

			pCur = pMode;
			while(pCur)
			{
				pNext = pCur->m_pNext;
				dfree(pCur);
				pCur = pNext;
			}
		}


		DRESULT dsi_GetRenderMode(RMode *pMode)
		{
			memcpy(pMode, &g_RMode, sizeof(RMode));
			return LT_OK;
		}


		DRESULT dsi_SetRenderMode(RMode *pMode)
		{
			RMode currentMode;
			char message[256];
			
			if(r_TermRender(g_pClientMgr, 1) != LT_OK)
			{
				dsi_SetupMessage(message, sizeof(message)-1, DE_UNABLETORESTOREVIDEO, NULL);
				dsi_OnClientShutdown( message );
				RETURN_ERROR(0, SetRenderMode, DE_UNABLETORESTOREVIDEO);
			}

			memcpy(&currentMode, &g_RMode, sizeof(RMode));

			// Try to set the new mode.
			if(r_InitRender(g_pClientMgr, pMode) != LT_OK)
			{
				// Ok, try to restore the old mode.
				if(r_InitRender(g_pClientMgr, &currentMode) != LT_OK)
				{
					RETURN_ERROR(0, SetRenderMode, DE_UNABLETORESTOREVIDEO);
				}

				RETURN_ERROR(1, SetRenderMode, LT_KEPTSAMEMODE);
			}

			g_ClientGlob.m_bRendererShutdown = FALSE;
			return LT_OK;
		}

		
		DRESULT dsi_ShutdownRender(DDWORD flags)
		{
			r_TermRender(g_pClientMgr, 1);

			if(flags & RSHUTDOWN_MINIMIZEWINDOW)
			{
				ShowWindow(g_ClientGlob.m_hMainWnd, SW_MINIMIZE);
			}

	   		if(flags & RSHUTDOWN_HIDEWINDOW)
			{
				ShowWindow(g_ClientGlob.m_hMainWnd, SW_HIDE);
			}

			g_ClientGlob.m_bRendererShutdown = TRUE;
			return LT_OK;
		}

	
		DRESULT _GetOrCopyClientFile(CClientMgr *pMgr, char *pTempPath, char *pFilename, char *pOutName, int outNameLen)
		{
			FileIdentifier_t *pIdent;
			FileRef_t ref;
			int status;
			DRESULT dResult;
			char tempFilename[MAX_PATH];

						
			ref.m_FileType = FILE_ANYFILE;
			ref.m_pFilename = pFilename;
			pIdent = cf_GetFileIdentifier(pMgr->m_hFileMgr, &ref, TYPECODE_DLL);
			if(pIdent && ((df_GetTreeType(pIdent->m_hFileTree) == DosTree)))
			{
				status = df_GetFullFilename(pIdent->m_hFileTree, pFilename, pOutName, outNameLen);
				ASSERT(status != 0);
				return LT_OK;
			}
			else
			{
				sprintf(pOutName, "%s%s", pTempPath, pFilename);
				dResult = cf_CopyFile(pMgr->m_hFileMgr, pFilename, pOutName);
				if(dResult == LT_OK)
				{
					return LT_OK;
				}
				else
				{
					// Try a temp file.
					if(GetTempFileName(pTempPath, pFilename, 0, tempFilename))
					{
						dResult = cf_CopyFile(pMgr->m_hFileMgr, pFilename, tempFilename);
						if(dResult == LT_OK)
						{
							strncpy(pOutName, tempFilename, outNameLen-1);
							return LT_OK;
						}
						else
						{
							return dResult;
						}
					}
					else
					{
						return dResult;
					}
				}
			}
		}


		DRESULT dsi_InitClientShellDE(CClientMgr *pClientMgr)
		{
			char fileName[256], path[200];
			int status, version;
			DRESULT dResult;
			CreateShellFn createFn;
			DeleteShellFn deleteFn;


			pClientMgr->m_hClientResourceModule = NULL;
			pClientMgr->m_hShellModule = NULL;

			// Get the temp path.
			if(!GetTempPath(sizeof(path), path))
			{
				strcpy(path, ".\\");
			}

			// Setup the cshell.dll.
			dResult = _GetOrCopyClientFile(pClientMgr, path, "cshell.dll", fileName, sizeof(fileName));
			if(dResult != LT_OK)
			{
				cm_SetupError(pClientMgr, LT_ERRORCOPYINGFILE, "cshell.dll");
				RETURN_ERROR_PARAM(1, InitClientShellDE, LT_ERRORCOPYINGFILE, "cshell.dll");
			}

			status = sb_LoadModule(fileName, "ClientShell", &pClientMgr->m_hShellModule, CLIENTSHELL_VERSION, &version);

			// Get clientres.dll out of this directory..
			if(status == SB_NOERROR)
			{
				// Try to setup cres.dll.
				dResult = _GetOrCopyClientFile(pClientMgr, path, "cres.dll", fileName, sizeof(fileName));
				if((dResult == LT_OK) &&
					(bm_BindModule(fileName, &pClientMgr->m_hClientResourceModule) == BIND_NOERROR))
				{
				}
				else
				{
					sb_UnloadShellModule(pClientMgr->m_hShellModule);
					pClientMgr->m_hShellModule = NULL;
					cm_SetupError(pClientMgr, LT_ERRORCOPYINGFILE, "cres.dll");
					RETURN_ERROR_PARAM(1, InitClientShellDE, LT_ERRORCOPYINGFILE, "cres.dll");
				}

				// Try to create a client shell.
				sb_GetShellFunctions(pClientMgr->m_hShellModule, (CreateServerShellFn*)&createFn, (DeleteServerShellFn*)&deleteFn);

				pClientMgr->m_pClientShell = (ClientShellDE*)createFn(pClientMgr->m_pClientDE);
				if(!pClientMgr->m_pClientShell)
				{
					RETURN_ERROR(1, InitClientShellDE, DE_CANTCREATECLIENTSHELL);
				}

				ee_InitSurfaceEffects(pClientMgr);
				return LT_OK;
			}
			else if(status == SB_CANTFINDMODULE)
			{
				cm_SetupError(pClientMgr, DE_MISSINGSHELLDLL, "cshell.dll");
				RETURN_ERROR(1, InitClientShellDE, DE_MISSINGSHELLDLL);
			}
			else if(status == SB_NOTSHELLMODULE)
			{
				cm_SetupError(pClientMgr, DE_INVALIDSHELLDLL, "cshell.dll");
				RETURN_ERROR(1, InitClientShellDE, DE_INVALIDSHELLDLL);
			}
			else// if(status == SB_VERSIONMISMATCH)
			{
				cm_SetupError(pClientMgr, DE_INVALIDSHELLDLLVERSION, "cshell.dll", version, CLIENTSHELL_VERSION);
				RETURN_ERROR(1, InitClientShellDE, DE_INVALIDSHELLDLLVERSION);
			}
		}


		void dsi_OnMemoryFailure()
		{
			longjmp(g_ClientGlob.m_MemoryJmp, 1);
		}


		// Client-only functions.
		void dsi_ClientSleep(DDWORD ms)
			{
				Sleep(ms);
			}

		BOOL dsi_IsInputEnabled()
		{
			return g_ClientGlob.m_bInputEnabled;
		}

		WORD dsi_NumKeyDowns()
		{
			return g_ClientGlob.m_nKeyDowns;
		}

		WORD dsi_NumKeyUps()
		{
			return g_ClientGlob.m_nKeyUps;
		}

		DDWORD dsi_GetKeyDown(DDWORD i)
		{
			ASSERT(i < MAX_KEYBUFFER);
			return g_ClientGlob.m_KeyDowns[i];
		}

		DDWORD dsi_GetKeyDownRep(DDWORD i)
		{
			ASSERT(i < MAX_KEYBUFFER);
			return g_ClientGlob.m_KeyDownReps[i];
		}

		DDWORD dsi_GetKeyUp(DDWORD i)
		{
			ASSERT(i < MAX_KEYBUFFER);
			return g_ClientGlob.m_KeyUps[i];
		}

		void dsi_ClearKeyDowns()
		{
			g_ClientGlob.m_nKeyDowns=0;
		}

		void dsi_ClearKeyUps()
		{
			g_ClientGlob.m_nKeyUps=0;
		}

		void dsi_ClearKeyMessages()
		{
			MSG msg;
			int i;

			for (i = 0; i < 500; i++)
			{
				if (!PeekMessage(&msg, g_ClientGlob.m_hMainWnd, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE))
				{
					break;
				}
			}

			for (i = 0; i < 500; i++)
			{
				if (!PeekMessage(&msg, g_ClientGlob.m_hMainWnd, WM_KEYUP, WM_KEYUP, PM_REMOVE))
				{
					break;
				}
			}
		}

		BOOL dsi_IsConsoleUp()
		{
			return g_ClientGlob.m_bIsConsoleUp;
		}

		void dsi_SetConsoleUp(BOOL bUp)
		{
			g_ClientGlob.m_bIsConsoleUp = bUp;
		}

		BOOL dsi_IsClientActive()
		{
			return g_ClientGlob.m_bClientActive;
		}

		void dsi_OnClientShutdown( char *pMsg )
		{
			if( pMsg && pMsg[0] )
			{
				strncpy( g_ClientGlob.m_ExitMessage, pMsg, sizeof( g_ClientGlob.m_ExitMessage ) - 1 );
				g_ClientGlob.m_ExitMessage[ sizeof( g_ClientGlob.m_ExitMessage ) - 1 ] = '\0';
			}
			else
			{
				g_ClientGlob.m_ExitMessage[0] = '\0';
			}

			if(	g_ClientGlob.m_bProcessWindowMessages )
			{
				PostQuitMessage(0);
			}
		}



		void dsi_PrintToConsole(char *pMsg, ...)
		{
			char msg[500];
			va_list marker;

			va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
			va_end(marker);

			con_PrintString(CONRGB(255,255,0), 0, msg);
		}

		void* dsi_GetInstanceHandle()
		{
			return (void*)g_ClientGlob.m_hInstance;
		}

		void* dsi_GetMainWindow()
		{
			return (void*)g_ClientGlob.m_hMainWnd;
		}

		DRESULT dsi_DoErrorMessage(char *pMessage)
		{
			con_PrintString(CONRGB(255,255,255), 0, pMessage);
			
			if(!g_Render.m_bInitted)
			{
				MessageBox(g_ClientGlob.m_hMainWnd, pMessage, g_ClientGlob.m_WndCaption, MB_OK);
			}

			return LT_OK;
		}

		void dsi_MessageBox(const char *pMessage, const char *pTitle)
		{
			int i;
			i = MessageBox(g_ClientGlob.m_hMainWnd, pMessage, pTitle, MB_OK);
		}

	#else
		void dsi_PrintToConsole(char *pMsg, ...)
		{
			va_list marker;
			char msg[1000];

			if(g_pServerMgr && g_pServerMgr->m_pServerAppHandler)
			{
				va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
				va_end(marker);

				g_pServerMgr->m_pServerAppHandler->ConsoleOutputFn(msg);
			}
		}


		void dsi_OnMemoryFailure()
		{
			if(g_pServerMgr && g_pServerMgr->m_pServerAppHandler)
			{
				g_pServerMgr->m_pServerAppHandler->OutOfMemory();
			}

			MessageBox(GetDesktopWindow(), "Out of memory", "LithTech", MB_OK);
			exit(2222);
		}
	#endif
