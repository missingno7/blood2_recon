// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/text_mgr.cpp). See docs/licensing.md.
// text_mgr.cpp -- the client's font / text-to-surface manager (ClientDE font functions).
// Blood II 2.1 Client.exe 0x67090..0x67b72 (the whole TU; client only).
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/kernel/sys/win/text_mgr.cpp (= Jupiter
//   runtime/kernel/src/sys/win/text_mgr.cpp, LT2.2) back-evolved to LT1. File name: the seed's; the link
//   order fits (visit_pvs.cpp < text_mgr.cpp < timemgr.cpp; the atlas labels the range visit_pvs).
// Names: the seed's (tmgr_*); tmgr_Init is called by clientde_impl_sys.cpp's cis_Init (Client.exe 0x670d0).
// LT1 vs the seed: ClientDE (released client_de.h) slots, no Set/GetFontExtraSpace; fonts are malloc'ed;
//   16-bit only: the text is rasterized straight into the locked 16-bit surface, colours converted to
//   5-6-5 or 5-5-5 after the renderer's GetBufferFormat (RenderStruct +0xa4) (masks).
// OURS: the conversion helper name and the LT1 header split. The dependency
// order follows Jupiter text_mgr.cpp. The bdefs group ends at nexus.h.
// clientmgr -> objectmgr -> de_objects supplies world and object types.
// sysclientde_impl -> winclientde_impl supplies load_pcx before interface_helpers.
#include <windows.h>
#include <string.h>
#include "bdefs.h"
#include "dsys.h"
#include "StdLith.h"
#include "de_memory.h"
#include "nexus.h"
#include "de_world_lt1.h"
#include "dobject_lt1.h"
#include "cpp_client_de.h"
#include "load_pcx.h"
#include "interface_helpers.h"
#include "stringmgr.h"


struct DeFont : public CGLLNode
{
	HFONT		m_hFont;		// 0x08
};


// ----------------------------------------------------------------- //
// Globals.
// ----------------------------------------------------------------- //

// All the fonts.
static CGLinkedList<DeFont*> g_Fonts;			// Client.exe 0x91b78

static HDC g_hTextDC = NULL;							// 0x91b80
static HBITMAP g_hTextBitmap = NULL;					// 0x91b84
static HBITMAP g_hOldTextBitmap = NULL;				// 0x91b88
static HBRUSH g_hOldBrush = NULL;						// 0x91b8c
static DDWORD g_TextBitmapWidth = 0;				// 0x91b90
static DDWORD g_TextBitmapHeight = 0;				// 0x91b94
static DDWORD g_TextBitmapPitch = 0;				// 0x91b98
static DBYTE *g_pTextBitmapBits = NULL;				// 0x91b9c


static HDEFONT tmgr_CreateFont(char *pFontName, int width, int height, DBOOL bItalic,
	DBOOL bUnderline, DBOOL bBold);
static void tmgr_DeleteFont(HDEFONT hFont);
static void tmgr_DeleteFont(DeFont *pFont);
static void tmgr_GetStringDimensions(HDEFONT hFont, HSTRING hString, int *sizeX, int *sizeY);
static void tmgr_DrawStringToSurface(HSURFACE hDest, HDEFONT hFont, HSTRING hString,
	DRect *pRect, HDECOLOR hForeColor, HDECOLOR hBackColor);
static HSURFACE tmgr_CreateSurfaceFromString(HDEFONT hFont, HSTRING hString,
	HDECOLOR hForeColor, HDECOLOR hBackColor, int extraPixelsX, int extraPixelsY);
static void tmgr_InternalDrawStringToSurface(HSURFACE hDest, HDEFONT hFont, HSTRING hString,
	DRect *pRect, HDECOLOR hForeColor, HDECOLOR hBackColor, SIZE *pSize);
static void tmgr_SizeTextSurface(SIZE *pSize);
static void tmgr_DrawTextToSurface(CisSurface *pDest, DRect *pSrcRect, DRect *pDestRect,
	HDECOLOR hForeColor, HDECOLOR hBackColor);
static void tmgr_DeleteAllFonts();


// ----------------------------------------------------------------- //
// Main exposed functions.
// ----------------------------------------------------------------- //

void tmgr_Init(ClientDE *pClientDE)
{
	// Setup interface pointers.
	pClientDE->CreateFont = tmgr_CreateFont;
	pClientDE->DeleteFont = tmgr_DeleteFont;
	pClientDE->GetStringDimensions = tmgr_GetStringDimensions;
	pClientDE->DrawStringToSurface = tmgr_DrawStringToSurface;
	pClientDE->CreateSurfaceFromString = tmgr_CreateSurfaceFromString;


	// Setup the HDC we will draw all the text into.
	g_hTextDC = CreateCompatibleDC(NULL);
	g_hOldBrush = (HBRUSH)SelectObject(g_hTextDC, GetStockObject(BLACK_BRUSH));
	SetTextColor(g_hTextDC, RGB(255,255,255));

//	SetBkMode(g_hTextDC, TRANSPARENT);
	SetBkMode(g_hTextDC, OPAQUE);
	SetTextColor(g_hTextDC, RGB(255,255,255));
	SetBkColor(g_hTextDC, RGB(0,0,0));

	g_hTextBitmap = 0;
	g_hOldTextBitmap = 0;
	g_TextBitmapWidth = g_TextBitmapHeight = 0;
	g_pTextBitmapBits = NULL;
}


// ----------------------------------------------------------------- //
// Interface implementation functions.
// ----------------------------------------------------------------- //

static HDEFONT tmgr_CreateFont(char *pFontName, int width, int height, DBOOL bItalic,
	DBOOL bUnderline, DBOOL bBold)
{
	HFONT hFont;
	DeFont *pFont;

	hFont = CreateFont(height, width, 0, 0, bBold?FW_BOLD:FW_NORMAL,
		bItalic, bUnderline, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH|FF_DONTCARE, pFontName);

	if(!hFont)
		return NULL;

	pFont = (DeFont*)malloc(sizeof(DeFont));
	pFont->m_hFont = hFont;
	g_Fonts.AddHead(pFont);

	return (HDEFONT)pFont;
}

static void tmgr_DeleteFont(HDEFONT hFont)
{
	DeFont *pFont;

	pFont = (DeFont*)hFont;
	if(pFont)
	{
		tmgr_DeleteFont(pFont);
	}
}

static void tmgr_DeleteFont(DeFont *pFont)
{
	DeleteObject(pFont->m_hFont);
	g_Fonts.RemoveAt(pFont);
	free(pFont);
}

static void tmgr_GetStringDimensions(HDEFONT hFont, HSTRING hString, int *sizeX, int *sizeY)
{
	DeFont *pFont;
	int nChars;
	SIZE size;
	HFONT hOldFont;

	// Make sure they have valid parameters.
	pFont = (DeFont*)hFont;
	if(!pFont || !hString)
	{
		*sizeX = *sizeY = 0;
		return;
	}

	hOldFont = (HFONT)SelectObject(g_hTextDC, pFont->m_hFont);
		nChars = str_GetNumStringCharacters(hString);
		GetTextExtentPoint32(g_hTextDC, (char*)str_GetStringBytes(hString, NULL), nChars, &size);
	SelectObject(g_hTextDC, hOldFont);

	*sizeX = size.cx;
	*sizeY = size.cy;
}


static void tmgr_DrawStringToSurface(HSURFACE hDest, HDEFONT hFont, HSTRING hString,
	DRect *pRect, HDECOLOR hForeColor, HDECOLOR hBackColor)
{
	DeFont *pFont;
	SIZE size;
	int nChars;
	HFONT hOldFont;


	// Parameter validation.
	if(!hFont || !hString || !hDest || !g_hTextDC)
		return;

	pFont = (DeFont*)hFont;

	// Make sure the HDC is big enough..
	hOldFont = (HFONT)SelectObject(g_hTextDC, pFont->m_hFont);
		nChars = str_GetNumStringCharacters(hString);
		GetTextExtentPoint32(g_hTextDC, (char*)str_GetStringBytes(hString, NULL), nChars, &size);
	SelectObject(g_hTextDC, hOldFont);

	tmgr_InternalDrawStringToSurface(hDest, hFont, hString, pRect, hForeColor, hBackColor, &size);
}


// ----------------------------------------------------------------- //
// Internal helpers.
// ----------------------------------------------------------------- //

static void tmgr_InternalDrawStringToSurface(HSURFACE hDest, HDEFONT hFont, HSTRING hString,
	DRect *pRect, HDECOLOR hForeColor, HDECOLOR hBackColor, SIZE *pSize)
{
	DeFont *pFont;
	CisSurface *pDest;
	HFONT hOldFont;
	int nChars;
	DRect textRect, destRect;


	pFont = (DeFont*)hFont;
	pDest = (CisSurface*)hDest;

	// Make sure we even have a DC.
	if(!hString || !pFont || !pDest)
		return;

	tmgr_SizeTextSurface(pSize);

	// Did it size?
	if(!g_hTextBitmap || !g_pTextBitmapBits)
		return;


	// Clear the HDC and draw the text into it.
	hOldFont = (HFONT)SelectObject(g_hTextDC, pFont->m_hFont);
		nChars = str_GetNumStringCharacters(hString);
		Rectangle(g_hTextDC, 0, 0, pSize->cx, pSize->cy);
		TextOut(g_hTextDC, 0, 0, (char*)str_GetStringBytes(hString, NULL), nChars);
	SelectObject(g_hTextDC, hOldFont);

	// Convert from that into the surface.
	if(pRect)
	{
		destRect = *pRect;
	}
	else
	{
		destRect.left = destRect.top = 0;
		destRect.right = pDest->m_Width;
		destRect.bottom = pDest->m_Height;
	}

	textRect.left = textRect.top = 0;
	textRect.right = pSize->cx;
	textRect.bottom = pSize->cy;
	tmgr_DrawTextToSurface(pDest, &textRect, &destRect, hForeColor, hBackColor);
}


static void tmgr_SizeTextSurface(SIZE *pSize)
{
	struct {
		BITMAPINFOHEADER bmi;
	} bmi;
	int fullWidth;


	if(pSize->cx > (int)g_TextBitmapWidth || pSize->cy > (int)g_TextBitmapHeight)
	{
		// Get rid of the old stuff if it exists.
		if(g_hOldTextBitmap)
			SelectObject(g_hTextDC, g_hOldTextBitmap);

		if(g_hTextBitmap)
			DeleteObject(g_hTextBitmap);


		// Create the new bitmap.
		fullWidth = pSize->cx;
		if(fullWidth % 32 != 0)
			fullWidth += (32 - (fullWidth % 32));

		memset(&bmi, 0, sizeof(bmi));

		bmi.bmi.biSize         = sizeof(BITMAPINFOHEADER);
		bmi.bmi.biWidth        = fullWidth;
		bmi.bmi.biHeight       = - (int)pSize->cy;
		bmi.bmi.biBitCount     = 16;
		bmi.bmi.biPlanes       = 1;
		bmi.bmi.biCompression  = BI_RGB;

		g_hTextBitmap = CreateDIBSection(g_hTextDC,
			(BITMAPINFO*)&bmi, DIB_RGB_COLORS, (void**)&g_pTextBitmapBits, NULL, 0);

		g_hOldTextBitmap = (HBITMAP)SelectObject(g_hTextDC, g_hTextBitmap);
		g_TextBitmapWidth = fullWidth;
		g_TextBitmapHeight = pSize->cy;
		g_TextBitmapPitch = fullWidth * 2;
	}
}


// OURS: the 24-bit colour -> screen pixel conversion (the renderer reports 5-6-5 or 5-5-5).
inline WORD tmgr_ConvertColor(HDECOLOR hColor)
{
	if(!g_pCisRenderStruct->GetBufferFormat())
		return (WORD)(((hColor >> 3) & 0x1F) | ((hColor >> 5) & 0x7E0) | ((hColor >> 8) & 0xF800));
	else
		return (WORD)(((hColor >> 3) & 0x1F) | ((hColor >> 6) & 0x3E0) | ((hColor >> 9) & 0x7C00));
}

inline void tmgr_RasterizeTextBackground(
	DBYTE *pSrcLine, DDWORD srcX, WORD *pDestLine,
	DDWORD destPitch, DDWORD rectWidth, DDWORD rectHeight, WORD bkColor)
{
	WORD *pSrcPos, *pDestPos, *pDestEnd;
	DDWORD y;

	for(y=0; y < rectHeight; y++)
	{
		pSrcPos = ((WORD*)pSrcLine) + srcX;
		pDestPos = pDestLine;
		pDestEnd = pDestLine + rectWidth;
		for(; pDestPos < pDestEnd; pDestPos++)
		{
			if(!(*pSrcPos))
				*pDestPos = bkColor;
			++pSrcPos;
		}

		pSrcLine += g_TextBitmapPitch;
		pDestLine += destPitch;
	}
}

inline void tmgr_RasterizeTextForeground(
	DBYTE *pSrcLine, DDWORD srcX, WORD *pDestLine,
	DDWORD destPitch, DDWORD rectWidth, DDWORD rectHeight, WORD fgColor)
{
	WORD *pSrcPos, *pDestPos, *pDestEnd;
	DDWORD y;

	for(y=0; y < rectHeight; y++)
	{
		pSrcPos = ((WORD*)pSrcLine) + srcX;
		pDestPos = pDestLine;
		pDestEnd = pDestLine + rectWidth;
		for(; pDestPos < pDestEnd; pDestPos++)
		{
			if(*pSrcPos)
				*pDestPos = fgColor;
			++pSrcPos;
		}

		pSrcLine += g_TextBitmapPitch;
		pDestLine += destPitch;
	}
}

inline void tmgr_RasterizeText(
	DBYTE *pSrcLine, DDWORD srcX, WORD *pDestLine,
	DDWORD destPitch, DDWORD rectWidth, DDWORD rectHeight, WORD fgColor, WORD bkColor)
{
	WORD *pSrcPos, *pDestPos, *pDestEnd;
	DDWORD y;

	for(y=0; y < rectHeight; y++)
	{
		pSrcPos = ((WORD*)pSrcLine) + srcX;
		pDestPos = pDestLine;
		pDestEnd = pDestLine + rectWidth;
		for(; pDestPos < pDestEnd; pDestPos++)
		{
			if(*pSrcPos)
				*pDestPos = fgColor;
			else
				*pDestPos = bkColor;
			++pSrcPos;
		}

		pSrcLine += g_TextBitmapPitch;
		pDestLine += destPitch;
	}
}


static void tmgr_DrawTextToSurface(CisSurface *pDest, DRect *pSrcRect, DRect *pDestRect,
	HDECOLOR hForeColor, HDECOLOR hBackColor)
{
	LTRect srcRect, destRect;
	WORD *pDestLine;
	DBYTE *pSrcLine;
	DDWORD destPitch;

	if(!g_pTextBitmapBits)
		return;

	// Clip the rectangles..
	if(!cis_ClipRectsNonScaled(
		g_TextBitmapWidth, g_TextBitmapHeight,
		pSrcRect->left, pSrcRect->top, pSrcRect->right, pSrcRect->bottom,
		pDest->m_Width, pDest->m_Height,
		pDestRect->left, pDestRect->top, &srcRect, &destRect))
	{
		return;
	}

	// Draw!
	pDestLine = cis_LockSurface(pDest, destPitch);
	if(!pDestLine)
		return;

	pSrcLine = g_pTextBitmapBits + srcRect.top*g_TextBitmapPitch;
	pDestLine += destRect.top*destPitch + destRect.left;

	// Handle the four transparency cases..
	if(GETT(hForeColor) && GETT(hBackColor))
	{
		// Nothing would get drawn!
	}
	else if(GETT(hForeColor))
	{
		tmgr_RasterizeTextBackground(
				pSrcLine, srcRect.left, pDestLine, destPitch,
				srcRect.right - srcRect.left, srcRect.bottom - srcRect.top,
			tmgr_ConvertColor(hBackColor));
		}
	else if(GETT(hBackColor))
		{
		tmgr_RasterizeTextForeground(
				pSrcLine, srcRect.left, pDestLine, destPitch,
				srcRect.right - srcRect.left, srcRect.bottom - srcRect.top,
			tmgr_ConvertColor(hForeColor));
	}
	else
	{
		tmgr_RasterizeText(
				pSrcLine, srcRect.left, pDestLine, destPitch,
				srcRect.right - srcRect.left, srcRect.bottom - srcRect.top,
			tmgr_ConvertColor(hForeColor), tmgr_ConvertColor(hBackColor));
	}

	cis_UnlockSurface(pDest);
}


static HSURFACE tmgr_CreateSurfaceFromString(HDEFONT hFont, HSTRING hString,
	HDECOLOR hForeColor, HDECOLOR hBackColor, int extraPixelsX, int extraPixelsY)
{
	CisSurface *pDest;
	int nChars;
	DeFont *pFont;
	HFONT hOldFont;
	SIZE size;

	// Parameter validation.
	if(!hFont || !g_hTextDC)
		return NULL;

	pFont = (DeFont*)hFont;

	// Find out how big the surface needs to be.
	if(hString)
	{
		hOldFont = (HFONT)SelectObject(g_hTextDC, pFont->m_hFont);
			nChars = str_GetNumStringCharacters(hString);
			GetTextExtentPoint32(g_hTextDC, (char*)str_GetStringBytes(hString, NULL), nChars, &size);
		SelectObject(g_hTextDC, hOldFont);
	}
	else
	{
		size.cx = size.cy = 1;
	}

	size.cx += extraPixelsX;
	size.cy += extraPixelsY;
	pDest = cis_InternalCreateSurface(size.cx, size.cy);
	if(!pDest)
		return NULL;

	tmgr_InternalDrawStringToSurface((HSURFACE)pDest, hFont, hString, NULL, hForeColor, hBackColor, &size);
	return (HSURFACE)pDest;
}


void tmgr_Term()
{
	tmgr_DeleteAllFonts();

	// Get rid of the text DC and bitmaps.
	if(g_hTextDC)
	{
		SelectObject(g_hTextDC, g_hOldBrush);
		SelectObject(g_hTextDC, g_hOldTextBitmap);
		DeleteDC(g_hTextDC);
	}

	if(g_hTextBitmap)
	{
		DeleteObject(g_hTextBitmap);
	}

	g_hOldTextBitmap = NULL;
	g_hTextBitmap = NULL;
	g_hTextDC = NULL;
}


static void tmgr_DeleteAllFonts()
{
	GPOS pos;
	DeFont *pFont;

	for(pos=g_Fonts; pos; )
	{
		pFont = g_Fonts.GetNext(pos);

		tmgr_DeleteFont(pFont);
	}
}
