// Blood II reconstruction -- LT1 renderer common helpers: allocation wrappers, debug print, the renderer's console
// variable table. One source for both renderers: d3d.ren 0x16430-0x1667b (ICL -O1 -Qip) and soft.ren
// 0x4b40-0x4e0f (ICL -O2 -Qip). OURS: written from the binary, SIBLING_SOURCE_GUIDED by the LT2.2 Talon
// sys/d3d/common_stuff unit (AVP2-Reconstructed: dalloc / dfree / dsi_ConsolePrint-AddDebugMessage /
// d3d_CreateConsoleVariables / d3d_ReadConsoleVariables / string helpers in this order) back-evolved to the LT1
// form: a static table of console variables (the Talon unit uses ConVar objects with constructors) and the LT1
// RenderStruct callbacks (verified ABI, docs/seed_pass/renderer.md). Names are Talon's where the function exists
// there, else ours. See docs/seed_pass/renderer_avp2.md.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include "r_common.h"

// SIBLING_SOURCE_GUIDED: shared main-global responsibility from surviving Jupiter
// common_stuff.cpp; native LT1 setup/Init/read references and initial storage
// corroborate these definitions. Original Windows emitting TU is unrecovered.
// LT1 uses four-byte int window-mode storage; Jupiter uses later bool spelling.
RenderStruct *g_pStruct = NULL;
HWND g_hWnd;
int g_bRunWindowed;
int g_bFogDisabled; // OURS name; native software-mode flag (original Linux g_bSoftware), initial0.
uint32 g_ScreenWidth, g_ScreenHeight;
// Genuine sibling int scale state, initialized by common_init and read by SwapBuffers.
int g_ScreenScaleX, g_ScreenScaleY;
int g_bScreen555; // OURS name; native DWORD 5-5-5 format result, initial0, set by common_init.

// One renderer console variable: created with its default by d3d_CreateConsoleVariables, copied into the int or
// float it is linked to by d3d_ReadConsoleVariables (20 bytes; d3d.ren table 0x1004e194, soft.ren 0x10037184).
struct RConVar
{
	char		*m_pName;
	int			*m_pIntLink;
	float		*m_pFloatLink;
	float		m_DefaultVal;
	HCONSOLEVAR	m_hVar;
};

#ifndef NUM_RCONVARS
#define NUM_RCONVARS	95		// Blood II 2.0/2.1 (LithTech SDK 24.2a: 94)
#endif

extern RConVar g_ConVars[NUM_RCONVARS];
extern int g_DebugLevel;			// d3d.ren 0x10052b68, soft.ren 0x1003ba08: AddDebugMessage threshold
extern int g_bFogDisabled;			// d3d.ren 0x10052c7c, soft.ren 0x1003bb1c (ours: meaning unverified)
extern int g_FogEnableVar;			// d3d.ren 0x1004e188, soft.ren 0x10037178 (ours: meaning unverified)
void d3d_ReadExtraConsoleVariables();	// d3d.ren 0x1bcf0 (Talon/Jupiter d3d_init name: fog / filter render states); soft.ren: empty

void *dalloc(unsigned long size)
{
	void *ptr;

	ptr = malloc(size);
	if (!ptr && g_pStruct)
		g_pStruct->CPrint("d3drender.dll: out of memory");
	return ptr;
}

void *dalloc_z(unsigned long size)
{
	void *ptr;

	ptr = malloc(size);
	if (!ptr)
	{
		if (g_pStruct)
			g_pStruct->CPrint("d3drender.dll: out of memory");
	}
	else
	{
		memset(ptr, 0, size);
	}
	return ptr;
}

void dfree(void *ptr)
{
	if (ptr)
		free(ptr);
}

void AddDebugMessage(int level, const char *pMsg, ...)
{
	char msg[256];
	va_list marker;

	if (level <= g_DebugLevel)
	{
		va_start(marker, pMsg);
		vsprintf(msg, pMsg, marker);
		va_end(marker);
		g_pStruct->CPrint(msg);
	}
}

void d3d_CreateConsoleVariables()
{
	char str[256];
	unsigned int i;
	char *pName;
	float fDefault;
	HCONSOLEVAR hVar;

	for (i = 0; i < NUM_RCONVARS; i++)
	{
		pName = g_ConVars[i].m_pName;
		fDefault = g_ConVars[i].m_DefaultVal;
		hVar = g_pStruct->GetConsoleVar(pName);
		if (!hVar)
		{
			sprintf(str, "%s %f", pName, fDefault);
			g_pStruct->RunConsoleString(str);
			hVar = g_pStruct->GetConsoleVar(pName);
		}
		g_ConVars[i].m_hVar = hVar;
	}
}

void d3d_ReadConsoleVariables()
{
	unsigned int i;

	for (i = 0; i < NUM_RCONVARS; i++)
	{
		if (g_ConVars[i].m_pIntLink)
			*g_ConVars[i].m_pIntLink = RoundFloatToInt(g_pStruct->GetVarValueFloat(g_ConVars[i].m_hVar));
		else if (g_ConVars[i].m_pFloatLink)
			*g_ConVars[i].m_pFloatLink = g_pStruct->GetVarValueFloat(g_ConVars[i].m_hVar);
	}

	d3d_ReadExtraConsoleVariables();
	if (g_bFogDisabled)
		g_FogEnableVar = 0;
}

void d3d_StrUpper(char *pStr)
{
	unsigned int i;

	for (i = 0; i < strlen(pStr); i++)
		pStr[i] = toupper(pStr[i]);
}

int d3d_CountSetBits(uint32 mask)
{
#ifdef D3D_SDK242
	WORD i, count;		// LithTech SDK 24.2a: 16-bit counters (and 0xffff after each increment)
#else
	int i, count;
#endif

	count = 0;
	for (i = 0; i < 32; i++)
	{
		if (mask & 1)
			count++;
		mask >>= 1;
	}
	return count;
}
