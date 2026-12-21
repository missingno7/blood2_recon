// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/dsys_interface.h). See docs/licensing.md.
// dsys_interface.h -- the engine's system interface (dsi_*) and the client globals (ClientGlob).
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: Jupiter tools/shared/engine/dsys_interface.h (the tools' older engine snapshot; the live
//   runtime/kernel/src/sys/win/dsys_interface.h has the same ClientGlob). Original name/location: the
//   LT1 file sat next to C:\proj\DE\win\dsys_interface.cpp (hypothesis).
//   dsys_interface.cpp function with g_ClientGlob at 0x48eda0 (m_bBreakOnError +0x5c dsi_OnReturnError,
//   m_hMainWnd +0x44, m_hInstance +0x48, m_WndCaption +0x50, m_bClientActive +0x60,
//   m_bRendererShutdown +0x70, m_KeyDowns +0x274, m_KeyUps +0x404, m_KeyDownReps +0x594,
//   m_nKeyDowns +0x724, m_bIsConsoleUp +0x728, m_bInputEnabled +0x72c, m_ExitMessage +0x730);
//   the fields in between keep the seed's order and sizes (not individually verified).
// Ours: the LT1 types (BOOL/DDWORD/DRESULT), comments, the subset of declarations.

#ifndef __DSYS_INTERFACE_H__
#define __DSYS_INTERFACE_H__
	
	#include <windows.h>
	#include <tchar.h>
	#include <mmsystem.h>
	#include <setjmp.h>

// SIBLING_SOURCE_GUIDED: platform marker and include closure from Jupiter Tools.
#define DSYS_INCLUDED

	#ifdef DE_CLIENT_COMPILE
		#define MAX_KEYBUFFER		100

		class CClientMgr;

		typedef struct
		{
			BOOL			m_bProcessWindowMessages;
			jmp_buf			m_MemoryJmp;
			HWND			m_hMainWnd;
			
			HINSTANCE		m_hInstance;
			
			char			*m_WndClassName;
			const char		*m_WndCaption;

			CClientMgr		*m_pClientMgr;

			BOOL			m_bInitializingRenderer;
			BOOL			m_bBreakOnError; // Break in dsi_OnReturnError?
			BOOL			m_bClientActive;
			BOOL			m_bLostFocus;
			BOOL			m_bAppClosing;
			BOOL			m_bDialogUp;
			BOOL			m_bRendererShutdown;	// They called ShutdownRender so we shouldn't
													// reinitialize the renderer.

			BOOL			m_bHost;
			char			*m_pGameResources;

			const char		*m_pWorldName;
			char			m_CachePath[500];

			DWORD			m_KeyDowns[MAX_KEYBUFFER];
			DWORD			m_KeyUps[MAX_KEYBUFFER];
			BOOL			m_KeyDownReps[MAX_KEYBUFFER];

			WORD			m_nKeyDowns;
			WORD			m_nKeyUps;

			BOOL			m_bIsConsoleUp;

			BOOL			m_bInputEnabled;

			char			m_ExitMessage[500];
		} ClientGlob;

		extern ClientGlob g_ClientGlob;     // Client.exe 0x48eda0
	#endif

// Jupiter runtime/kernel/src/sys/win/dsys_interface.h brings in the base
// definitions after ClientGlob. The record above needs only platform types.
#include "bdefs.h"
#include "basedefs_de.h"


// OURS: older J Tools API order/visibility rederived from genuine source.
// B-used LT1 signatures retained. Placement and unused API availability are hypotheses.
class CClientMgr;
class CClassMgr;
int dsi_Init();
void dsi_Term();
void dsi_OnReturnError(int err);
RMode* dsi_GetRenderModes();
void dsi_RelinquishRenderModes(RMode *pMode);
DRESULT dsi_GetRenderMode(RMode *pMode);
DRESULT dsi_SetRenderMode(RMode *pMode);
DRESULT dsi_ShutdownRender(DDWORD flags);
DRESULT dsi_InitClientShellDE(CClientMgr *pClientMgr);
DRESULT dsi_LoadServerObjects(CClassMgr *pInfo);
void dsi_OnMemoryFailure();
void dsi_ClientSleep(DDWORD ms);
BOOL dsi_IsInputEnabled();
WORD dsi_NumKeyDowns();
WORD dsi_NumKeyUps();
DDWORD dsi_GetKeyDown(DDWORD i);
DDWORD dsi_GetKeyDownRep(DDWORD i);
DDWORD dsi_GetKeyUp(DDWORD i);
void dsi_ClearKeyDowns();
void dsi_ClearKeyUps();
void dsi_ClearKeyMessages();
BOOL dsi_IsConsoleUp();
void dsi_SetConsoleUp(BOOL bUp);
BOOL dsi_IsClientActive();
void dsi_OnClientShutdown(char *pMsg);
DRESULT dsi_SetupMessage(char *pMsg, int maxMsgLen, DRESULT dResult, va_list marker);
DRESULT dsi_DoErrorMessage(char *pMessage);
void dsi_PrintToConsole(char *pMsg, ...);
void* dsi_GetInstanceHandle();
void* dsi_GetResourceModule();
void* dsi_GetMainWindow();
void dsi_MessageBox(const char *pMsg, const char *pTitle);
#endif // __DSYS_INTERFACE_H__
