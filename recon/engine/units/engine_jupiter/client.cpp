// Lead-owned startup ABI. CmdLineArgs is the seed's pointer/count record,
// independently recovered from both native entry paths. No shared header edits.
#define __CLIENTSHELL_METHODS__
#include "bdefs.h"
#include "clientmgr_lt1.h"
#include "dsys_interface.h"
#include "struct_bank.h"
#include <windows.h>
#include <mmsystem.h>
#include <float.h>
#include <stdlib.h>
#include <string.h>

class CmdLineArgs {
public:
    char **m_Argv;
    int m_Argc;
};
typedef char StartupGlob924[(sizeof(ClientGlob)==0x924)?1:-1];
typedef char StartupArgs8[(sizeof(CmdLineArgs)==8)?1:-1];
extern int g_CV_HighPriority, g_bShowRunningTime, g_bNullRender;
extern DWORD g_EngineStartMS;
char *cl_FindArg(const char *, int, char **);
BOOL StartClient(ClientGlob *, CmdLineArgs *);
CClientMgr *cm_Init();
LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);
void DebugOut(char *, ...);
void dsi_MessageBox(const char *, const char *);


// OURS: partial private reconstruction of the client startup TU from the AVP2/Jupiter
// runtime/kernel/src/sys/win/client.cpp helper sequence. LT1 source path remains a hypothesis.
#include <stdio.h>
#include <stdlib.h>
#include "helpers.h"
extern char g_EmptyString[];

char* cl_FindArg(const char *pArgName, int argc, char **argv)
{
	char dashArg[256];
	int i;

	sprintf(dashArg, "%s%s", "-", pArgName);

	for(i=0; i < argc; i++)
	{
		if(CHelpers::UpperStrcmp(argv[i], pArgName) || CHelpers::UpperStrcmp(argv[i], dashArg))
		{
			if(i < argc-1)
				return argv[i+1];
			else
				return g_EmptyString;
		}
	}

	return NULL;
}

char* cl_FindCommandLineArg(const char *pArgName)
{
	return cl_FindArg(pArgName, __argc, __argv);
}



// Back-evolved AVP2 startup. Native inline FPU-control assembly is represented
// by the ordinary CRT control-word API; this is a documented codegen residue,
// not a strict-byte claim or newly invented inline assembly.
BOOL StartClient(ClientGlob *glob, CmdLineArgs *args)
{
    _controlfp(_PC_24, _MCW_PC);
    glob->m_bHost = cl_FindArg("host", args->m_Argc, args->m_Argv) != 0;
    glob->m_pWorldName = cl_FindArg("world", args->m_Argc, args->m_Argv);
    char *trees[20];
    DWORD count=0;
    for(int i=0; i<args->m_Argc-1; ++i) {
        if(stricmp(args->m_Argv[i], "-rez")==0) {
            trees[count++]=args->m_Argv[i+1];
            if(count>=20) break;
        }
    }
    if(cl_FindArg("noinput", args->m_Argc, args->m_Argv)) glob->m_bInputEnabled=FALSE;
    char *directory=cl_FindArg("workingdir", args->m_Argc, args->m_Argv);
    if(directory) SetCurrentDirectory(directory);
    char *config=cl_FindArg("config", args->m_Argc, args->m_Argv);
    if(!config) config="autoexec.cfg";
    DWORD started=timeGetTime();
    if(glob->m_pClientMgr->Init(trees,count,config)!=DE_OK) return FALSE;
    // Native unsigned elapsed milliseconds promoted directly to double.
    DebugOut("LithTech build %s initialized in %.2f seconds.\n", "26.8",
        (double)(timeGetTime()-started)*0.001f);
    return TRUE;
}


// Private ordinary-source fragment for the Client startup body at RVA 0x3200.
// Primary source ancestry: pinned AVP2 src/kernel/sys/win/client.cpp at
// 589e337b99e89de37529e1d7cc41999ea90f3528, source SHA-256
// 64a22dd488792c9b97034cb9773aa95b32a177afc61a7867ba58b0b0587bf16b.
// This is back-evolved from that seed to the observed Blood II Client flow.
// Native deltas from the seed body: window class style is only CS_HREDRAW |
// CS_VREDRAW; the init message names de_msg.dll; cursor centering runs only
// when null rendering is off and focus is held, using the freshly-read main
// window width/height without its left/top origin; elapsed milliseconds are
// widened to unsigned 64-bit then multiplied as double by 0.001f; cleanup does
// not destroy the HWND or null the manager pointer.

int RunClientApp(HINSTANCE hInstance, CmdLineArgs *pArgs)
{
    MSG msg;
    WNDCLASS wndclass;
    ClientGlob *pGlob;
    char *pArg;
    RECT screenRect, wndRect;
    int status, nExitValue;
    BOOL bOutOfMemory;

    pGlob = &g_ClientGlob;

    memset(pGlob, 0, sizeof(*pGlob));
    nExitValue = 0;

    if (cl_FindArg("DebugStructBanks", pArgs->m_Argc, pArgs->m_Argv))
        g_bDebugStructBanks = TRUE;

    bOutOfMemory = FALSE;
    if (setjmp(g_ClientGlob.m_MemoryJmp) != 0) {
        bOutOfMemory = TRUE;
        goto END_MAINLOOP;
    }

    pArg = cl_FindArg("workingdir", pArgs->m_Argc, pArgs->m_Argv);
    if (pArg)
        SetCurrentDirectory(pArg);

    pGlob->m_bInputEnabled = TRUE;

    status = dsi_Init();
    if (status != 0) {
        if (status == 1)
            MessageBox(NULL, "Unable to load de_msg.dll.", "Error", MB_OK);
        else
            MessageBox(NULL, "Unknown error initializing engine.", "Error", MB_OK);

        dsi_Term();
        return -1;
    }

    pGlob->m_hInstance = hInstance;
    pGlob->m_WndClassName = "LithTech";
    pGlob->m_pClientMgr = cm_Init();
    pGlob->m_bClientActive = TRUE;

    pGlob->m_WndCaption = cl_FindArg("windowtitle", pArgs->m_Argc, pArgs->m_Argv);
    if (!pGlob->m_WndCaption)
        pGlob->m_WndCaption = "LithTech";

    pGlob->m_bBreakOnError =
        cl_FindArg("breakonerror", pArgs->m_Argc, pArgs->m_Argv) != NULL;

    wndclass.style = CS_HREDRAW | CS_VREDRAW;
    wndclass.lpfnWndProc = MainWndProc;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.hInstance = pGlob->m_hInstance;
    wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wndclass.lpszMenuName = NULL;
    wndclass.lpszClassName = pGlob->m_WndClassName;

    RegisterClass(&wndclass);
    GetWindowRect(GetDesktopWindow(), &screenRect);

    pGlob->m_hMainWnd = CreateWindow(
        pGlob->m_WndClassName,
        pGlob->m_WndCaption,
        WS_VISIBLE | WS_BORDER | WS_MAXIMIZEBOX,
        ((screenRect.right - screenRect.left) - 320) / 2,
        ((screenRect.bottom - screenRect.top) - 200) / 2,
        320,
        200,
        NULL,
        NULL,
        pGlob->m_hInstance,
        NULL);

    if (StartClient(pGlob, pArgs)) {
        pGlob->m_bProcessWindowMessages = TRUE;

        ShowWindow(pGlob->m_hMainWnd, SW_SHOWNORMAL);
        UpdateWindow(pGlob->m_hMainWnd);

        while (pGlob->m_pClientMgr->Update() == LT_OK) {
            if (g_CV_HighPriority) {
                dsi_PrintToConsole("Setting process to high priority");
                SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
            }

            if (g_bShowRunningTime) {
                DWORD elapsedMS = timeGetTime() - g_EngineStartMS;
                dsi_PrintToConsole("Running for %.1f seconds",
                         (double)elapsedMS * 0.001f);
            }

            if (!g_bNullRender && !pGlob->m_bLostFocus) {
                GetWindowRect(pGlob->m_hMainWnd, &wndRect);
                SetCursorPos((wndRect.right - wndRect.left) / 2,
                             (wndRect.bottom - wndRect.top) / 2);
            }

            while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    nExitValue = (int)msg.wParam;
                    goto END_MAINLOOP;
                }

                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
    }

END_MAINLOOP:
    if (pGlob->m_ExitMessage[0]) {
        r_TermRender(pGlob->m_pClientMgr, 2);
        dsi_MessageBox(pGlob->m_ExitMessage, pGlob->m_WndCaption);
    }

    pGlob->m_bProcessWindowMessages = FALSE;

    if (pGlob->m_pClientMgr)
        delete pGlob->m_pClientMgr;

    dsi_Term();

    if (bOutOfMemory) {
        ShowWindow(pGlob->m_hMainWnd, SW_HIDE);
        MessageBox(GetDesktopWindow(), "Out of memory", pGlob->m_WndCaption, MB_OK);
    }

    return nExitValue;
}
