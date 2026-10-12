// Lead-owned startup ABI. CmdLineArgs is the seed's pointer/count record,
// independently recovered from both native entry paths. No shared header edits.
#define __CLIENTSHELL_METHODS__
#include "bdefs.h"
#include "clientmgr_lt1.h"
#include "render_host_lt1.h"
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
    char *m_pArgBuffer; // native SetupArgs +8; seed name
};
typedef char StartupGlob924[(sizeof(ClientGlob)==0x924)?1:-1];
typedef char StartupArgs12[(sizeof(CmdLineArgs)==12)?1:-1];
extern int g_CV_HighPriority, g_bShowRunningTime, g_bNullRender;
// Startup globals (AVP2/Jupiter kernel/sys/win/client.cpp define both; g_ClientGlob: Client .data 0x8eda0, 0x924 bytes).
ClientGlob g_ClientGlob;
DWORD g_EngineStartMS;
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
// Form: Jupiter runtime/kernel/src/sys/win/client.cpp StartClient: the original FPU control-word
// _asm block (single precision), the -rez resource-tree scan and the noinput/workingdir/config
// handling, back-evolved to LT1 cl_FindArg and CClientMgr::Init [Client.exe 0x3590].
// The _asm block is the original LithTech source block (Jupiter client.cpp, identical text); the native
// prologue has the same wait/fnstcw/and/fldcw sequence on the [ebp-2] control word and no _controlfp call.
// The host test goes through a pointer local (OURS name): VC5 emits the native xor/test/setne only then.
BOOL StartClient(ClientGlob *pGlob, CmdLineArgs *pArgs)
{
	DDWORD initStartTime;
	char *resTrees[20];
	DDWORD nResTrees;
	int i;
	char *pDir, *pConfig, *pArg;
	short control;

	_asm {
		fstcw	control			// Get FPU control word
		and		control, 0xfcff	// PC field = 00 for single precision
		fldcw	control
	}

	// Init the client mugger.
	pArg = cl_FindArg("host", pArgs->m_Argc, pArgs->m_Argv);
	pGlob->m_bHost = pArg != NULL;
	pGlob->m_pWorldName = cl_FindArg("world", pArgs->m_Argc, pArgs->m_Argv);

	// Find all the res trees.
	nResTrees = 0;
	for(i=0; i < pArgs->m_Argc-1; i++)
	{
		if(stricmp(pArgs->m_Argv[i], "-rez") == 0)
		{
			resTrees[nResTrees++] = pArgs->m_Argv[i+1];
			if(nResTrees >= 20)
				break;
		}
	}

	if(cl_FindArg("noinput", pArgs->m_Argc, pArgs->m_Argv))
		pGlob->m_bInputEnabled = FALSE;

	pDir = cl_FindArg("workingdir", pArgs->m_Argc, pArgs->m_Argv);
	if(pDir)
		SetCurrentDirectory(pDir);

	pConfig = cl_FindArg("config", pArgs->m_Argc, pArgs->m_Argv);
	if(!pConfig)
		pConfig = "autoexec.cfg";

	initStartTime = timeGetTime();
	if(pGlob->m_pClientMgr->Init(resTrees, nResTrees, pConfig) != DE_OK)
		return FALSE;

	DebugOut("LithTech build %s initialized in %.2f seconds.\n", "26.8",
		(double)((timeGetTime() - initStartTime) * 0.001f));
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

// OURS private boundary declarations/prefix view, all measured in native3700.
// Reuse genuine/recovered shared layouts, never alter shared headers.
#include "musicmgr.h"
#include "soundmgr.h"
class CMusicMgr : public SMusicMgr {};
CSoundMgr *GetSoundMgr();
CMusicMgr *GetMusicMgr();
extern RMode g_RMode;
DRESULT r_InitRender(CClientMgr *, RMode *);
void dsi_OnClientShutdown(char *);
BOOL dsi_IsConsoleUp();
void con_CycleCommandsBack();
void con_CycleCommandsForward();
extern int g_CV_NumConsoleLines;
extern char g_SSFile[];
// OURS projection of genuine renderer table MakeScreenShot slot at491228.
inline BOOL ours_WindowSoundIsValid(CSoundMgr *sound)
{
    return sound->IsValid();
}


// AVP2/Jupiter callback back-evolved to native LT1 3700. No original source
// claim; key/console/focus paths below follow the shipping oracle.
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    char messageString[256], fileName[200];
    int i;
    FILE *fp;
    PAINTSTRUCT ps;
    WPARAM wSysParam;
    if(g_ClientGlob.m_bProcessWindowMessages) {
        switch(message) {
        case WM_PAINT:
            BeginPaint(hwnd,&ps);
            EndPaint(hwnd,&ps);
            return 0;
        case WM_DESTROY:
            dsi_OnClientShutdown(0);
            return 0;
// OURS: bounded WM_KEYDOWN / WM_KEYUP / WM_CHAR cases for Client.exe
// MainWndProc at RVA 0x3700. Control flow is read from the native asm;
// AVP2 client.cpp supplies source ancestry for the screenshot filename pattern.

case WM_KEYDOWN:
{
	if (wParam == 0xC0)
	{
		if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) &&
			(GetAsyncKeyState(VK_CONTROL) & 0x8000))
			g_CV_NumConsoleLines = 0;
		else if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			++g_CV_NumConsoleLines;
		else if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
		{
			--g_CV_NumConsoleLines;
		}
		else
		{
			g_ClientGlob.m_bIsConsoleUp = !g_ClientGlob.m_bIsConsoleUp;
			if (!g_ClientGlob.m_bIsConsoleUp &&
				g_ClientGlob.m_pClientMgr &&
				g_ClientGlob.m_pClientMgr->m_InputMgr)
			{
				g_ClientGlob.m_pClientMgr->m_InputMgr->FlushInputBuffers(
					g_ClientGlob.m_pClientMgr->m_InputMgr);
			}
		}

		if (g_CV_NumConsoleLines < 0)
			g_CV_NumConsoleLines = 0;
		else if (g_CV_NumConsoleLines > 90)
			g_CV_NumConsoleLines = 90;
		return 0;
	}

	// The native handler performs these as separate calls in this order.
	if (dsi_IsConsoleUp() && wParam == VK_UP)
	{
		con_CycleCommandsBack();
		return 0;
	}
	if (dsi_IsConsoleUp() && wParam == VK_DOWN)
	{
		con_CycleCommandsForward();
		return 0;
	}
	if (dsi_IsConsoleUp())
		return 0;

	if (g_ClientGlob.m_nKeyDowns < MAX_KEYBUFFER)
	{
		g_ClientGlob.m_KeyDowns[g_ClientGlob.m_nKeyDowns] = (DWORD)wParam;
		g_ClientGlob.m_KeyDownReps[g_ClientGlob.m_nKeyDowns] = (BOOL)(lParam & 0x7FFF);
		++g_ClientGlob.m_nKeyDowns;
	}
	return 0;
}

case WM_KEYUP:
{
	if (wParam == VK_F8)
	{
		// OURS local names; the native search limit and file pattern are observed.
		char screenshotName[200];
		FILE *screenshotFile;
		int screenshotIndex;

		for (screenshotIndex = 0; screenshotIndex < 3000; ++screenshotIndex)
		{
			sprintf(screenshotName, "%s%d.bmp", g_SSFile, screenshotIndex);
			screenshotFile = fopen(screenshotName, "rb");
			if (screenshotFile)
			{
				fclose(screenshotFile);
			}
			else
			{
				g_Render.MakeScreenShot(screenshotName);
				break;
			}
		}
	}
	else if (!dsi_IsConsoleUp() && g_ClientGlob.m_nKeyUps < MAX_KEYBUFFER)
	{
		g_ClientGlob.m_KeyUps[g_ClientGlob.m_nKeyUps++] = (DWORD)wParam;
	}
	return 0;
}

case WM_CHAR:
{
	if (!dsi_IsConsoleUp())
		return 0;

	if (wParam == 0x60 || g_ClientGlob.m_nKeyDowns >= MAX_KEYBUFFER)
		return 0;

	g_ClientGlob.m_KeyDowns[g_ClientGlob.m_nKeyDowns] = (DWORD)(wParam & 0x7F);
	g_ClientGlob.m_KeyDownReps[g_ClientGlob.m_nKeyDowns] =
		(BOOL)(((DWORD)lParam >> 14) & 1);
	++g_ClientGlob.m_nKeyDowns;
	return 0;
}

// Native message-table has no WM_ERASEBKGND or null-render focus event paths.
case WM_ACTIVATEAPP:
    if(!g_bNullRender && !g_ClientGlob.m_bDialogUp) {
        if(wParam) {
            if(g_ClientGlob.m_bLostFocus) {
                if(!g_ClientGlob.m_bRendererShutdown) {
                    OutputDebugString("Regained focus.. initializing renderer.\n");
                    if(r_InitRender(g_ClientGlob.m_pClientMgr, &g_RMode)!=DE_OK) {
                        dsi_SetupMessage(messageString, sizeof(messageString)-1,
                            DE_UNABLETORESTOREVIDEO, 0);
                        dsi_OnClientShutdown(messageString);
                    }
                }
                CSoundMgr *sound=(CSoundMgr*)g_ClientGlob.m_pClientMgr->m_SoundMgr;
                if(ours_WindowSoundIsValid(sound)) sound->ReacquireDigitalHandle();
            }
            g_ClientGlob.m_pClientMgr->ClearInput();
            g_ClientGlob.m_bLostFocus=FALSE;
            g_ClientGlob.m_bClientActive=TRUE;
        } else {
            OutputDebugString("Losing focus.. shutting down renderer.\n");
            r_TermRender(g_ClientGlob.m_pClientMgr,1);
            g_ClientGlob.m_pClientMgr->ClearInput();
            g_ClientGlob.m_bLostFocus=TRUE;
            g_ClientGlob.m_bClientActive=FALSE;
            if(!g_ClientGlob.m_bAppClosing) {
                CSoundMgr *sound=(CSoundMgr*)g_ClientGlob.m_pClientMgr->m_SoundMgr;
                if(ours_WindowSoundIsValid(sound)) sound->ReleaseDigitalHandle();
            }
        }
    }
    return 0;
case WM_SYSCOMMAND:
    wSysParam=wParam & 0xfff0;
    if(wSysParam==SC_KEYMENU) return TRUE;
    if(wSysParam==SC_SCREENSAVE || wSysParam==SC_MONITORPOWER) {
        if(!IsIconic(hwnd)) return TRUE;
    }
    if(wSysParam==SC_CLOSE) {
        g_ClientGlob.m_bAppClosing=TRUE;
        if(ours_WindowSoundIsValid(GetSoundMgr())) GetSoundMgr()->StopAllSounds();
        if(GetMusicMgr() && GetMusicMgr()->m_bValid) GetMusicMgr()->Stop(0);
    }
    break;

        }
    }
    return DefWindowProc(hwnd,message,wParam,lParam);
}

// Native Client.exe 0x3d50. Back-evolved from AVP2 kernel/sys/win/client.cpp.
// LT1 has no command-file expansion here; the native CRT allocations are retained.
BOOL SetupArgs(CmdLineArgs *pArgs)
{
    enum { MAX_NUM_ARGS = 150, MAX_ARG_LENGTH = 200 };
    typedef int (*GetLithtechCommandLineFn)(int, char **, int *, char **, int, int);
    int nArgs, i, status;
    char *argPointers[MAX_NUM_ARGS];
    char argBuffer[MAX_NUM_ARGS][MAX_ARG_LENGTH];
    HINSTANCE hModule;
    GetLithtechCommandLineFn fn;
    unsigned long totalLen;
    char *pCur;

    for (i = 0; i < MAX_NUM_ARGS; ++i)
    {
        argPointers[i] = argBuffer[i];
        argBuffer[i][0] = 0;
    }

    if (cl_FindCommandLineArg("launch"))
    {
        status = 0;
        hModule = LoadLibrary("launch.dll");
        if (hModule)
        {
            fn = (GetLithtechCommandLineFn)GetProcAddress(hModule, "GetLithTechCommandLine");
            if (fn)
                status = fn(__argc, __argv, &nArgs, argPointers, MAX_NUM_ARGS, MAX_ARG_LENGTH);
            FreeLibrary(hModule);
        }
        if (!status)
        {
            MessageBox(NULL, "Unable to load launch.dll.", "LithTech", MB_OK);
            return FALSE;
        }
    }
    else
    {
        for (i = 0; i < __argc; ++i)
        {
            strncpy(argBuffer[i], __argv[i], MAX_ARG_LENGTH);
            argBuffer[i][MAX_ARG_LENGTH - 1] = 0;
        }
        nArgs = __argc;
    }

    totalLen = 0;
    for (i = 0; i < nArgs; ++i)
        totalLen += strlen(argPointers[i]) + 1;

    pArgs->m_pArgBuffer = (char *)malloc(totalLen);
    pArgs->m_Argv = (char **)malloc(nArgs * sizeof(char *));
    if (!pArgs->m_pArgBuffer || !pArgs->m_Argv)
        return FALSE;

    pCur = pArgs->m_pArgBuffer;
    for (i = 0; i < nArgs; ++i)
    {
        strcpy(pCur, argPointers[i]);
        pArgs->m_Argv[i] = pCur;
        pCur += strlen(argPointers[i]) + 1;
    }
    pArgs->m_Argc = nArgs;
    return TRUE;
}

// Native Client.exe 0x3f30 (228 bytes; same body in B1.0, B2.0, the B2 demo and the Shogo demo).
// AVP2 kernel/sys/win/client.cpp ClientWinMain without the PlayDemoReps loop and the __try wrapper.
// The two hInstance hooks: their bodies are proven by the call targets (0x6bdc0 `return TRUE`, 0x20b40 empty),
// which the linker folded with other identical bodies (DummyPortalTest / SMoveAbstract::IsServer, cm_Ping / df_Term
// ...). No sibling WinMain has them (B1.0/B2.0/Shogo demo call the same); their original names and units are
// unknown -- OURS names, defined here.
BOOL ours_StartupCheck(HINSTANCE hInstance)
{
    return TRUE;
}

void ours_StartupInit(HINSTANCE hInstance)
{
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    CmdLineArgs args;
    int ret;

    args.m_Argv = NULL;
    args.m_Argc = 0;
    args.m_pArgBuffer = NULL;

    g_EngineStartMS = timeGetTime();

    if (!ours_StartupCheck(hInstance))
    {
        if (args.m_Argv)
            free(args.m_Argv);
        if (args.m_pArgBuffer)
            free(args.m_pArgBuffer);
        return 0;
    }

    ours_StartupInit(hInstance);

    // Setup our command line args.
    if (!SetupArgs(&args))
    {
        if (args.m_Argv)
            free(args.m_Argv);
        if (args.m_pArgBuffer)
            free(args.m_pArgBuffer);
        return -1;
    }

    ret = RunClientApp(hInstance, &args);

    if (args.m_Argv)
        free(args.m_Argv);
    if (args.m_pArgBuffer)
        free(args.m_pArgBuffer);

    return ret;
}
