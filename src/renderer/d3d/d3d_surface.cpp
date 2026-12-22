// Blood II reconstruction -- LT1 renderer surface interface (RenderStruct slots CreateSurface .. SwapBuffers).
// One source for both renderers: d3d.ren 0x1ed10-0x1f5b0 (ICL -O1 -Qip) and soft.ren 0x4eb0-0x5940
// (ICL -O2 -Qip, RENDERER_SOFT). OURS: written from the binary, SIBLING_SOURCE_GUIDED by the structure of the
// LT2.2 Talon d3d_surface unit (AVP2-Reconstructed, DX7) back-evolved to DirectDraw 4 / Direct3DDevice3 and to the
// LT1 RSurface_t / BlitRequest layouts. Function names follow Talon (d3d_*); the slot identities are the verified
// LT1 ABI (docs/seed_pass/renderer.md). Statement forms (early returns, block-local DDCOLORKEY, the inline
// rectangle copy) are the ones Intel C/C++ 2.4 needs to reproduce the ICL-2.4-era builds of this unit (LithTech
// SDK 24.2a / Blood II 1.0 renderers) byte for byte. See docs/seed_pass/renderer_avp2.md.
// Blood II 2.1 (ICL 3.0, docs/seed_pass/renderer_phase3.md): ICL 3.0 assigns the frame slots of locals in the order
// of their first reference, so ReallyBlitToScreen declares its locals first and sets fx.dwSize after both rectangle
// copies; SwapBuffers flips in the else branch of the primary-surface test (the Flip path shares the epilogue).
#include <stdio.h>
#include <string.h>
#include "r_common.h"

void d3d_DestroyTiles(RSurface_t *pSurface);			// d3d.ren 0x1ded0 (optimized-surface tiles); soft.ren: empty
void d3d_BlitToScreen3D(BlitRequest *pRequest);		// d3d.ren 0x1e990, soft.ren 0x23ea0

extern int g_bScreenLocked;			// d3d.ren 0x10053240 / soft.ren 0x1003bb70 (defined with the screen state)
extern RECT g_ScreenLockRect;		// d3d.ren 0x10053244 / soft.ren 0x1003bb74

RSurface_t *d3d_CreateSurface(int width, int height)
{
	DDSURFACEDESC2 ddsd;
	LPDIRECTDRAWSURFACE4 pSurface;
	RSurface_t *pRSurface;

	if (!g_pDirectDraw)
		return NULL;
	if (!width || !height)
		return NULL;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
	ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
	ddsd.dwWidth = width;
	ddsd.dwHeight = height;
	if (g_pDirectDraw->CreateSurface(&ddsd, &pSurface, NULL) != DD_OK)
		return NULL;

	pRSurface = (RSurface_t *)dalloc_z(sizeof(RSurface_t));
	if (!pRSurface)
	{
		pSurface->Release();
		return NULL;
	}

	pRSurface->m_pSurface = pSurface;

	// No colour key yet (the first transparent blit sets it).
	DDCOLORKEY colorKey;
	colorKey.dwColorSpaceLowValue = 0;
	colorKey.dwColorSpaceHighValue = 0;
	pSurface->SetColorKey(DDCKEY_SRCBLT, &colorKey);
	pRSurface->m_LastTransparentColor = 0;

	memset(&pRSurface->m_Desc, 0, sizeof(pRSurface->m_Desc));
	pRSurface->m_Desc.dwSize = sizeof(pRSurface->m_Desc);
	pSurface->GetSurfaceDesc(&pRSurface->m_Desc);
	return pRSurface;
}

void d3d_DeleteSurface(RSurface_t *pSurface)
{
	if (!pSurface)
		return;
	d3d_DestroyTiles(pSurface);
	pSurface->m_pSurface->Release();
	dfree(pSurface);
}

void d3d_GetSurfaceInfo(RSurface_t *pSurface, uint32 *pWidth, uint32 *pHeight, long *pPitch)
{
	if (!pSurface)
		return;
	if (pWidth)
		*pWidth = pSurface->m_Desc.dwWidth;
	if (pHeight)
		*pHeight = pSurface->m_Desc.dwHeight;
	if (pPitch)
		*pPitch = pSurface->m_Desc.lPitch;
}

void *d3d_LockSurface(RSurface_t *pSurface)
{
	DDSURFACEDESC2 ddsd;

	if (!pSurface)
		return NULL;
	ddsd.dwSize = sizeof(ddsd);
	if (pSurface->m_pSurface->Lock(NULL, &ddsd, 0, NULL) == DD_OK)
		return ddsd.lpSurface;
		return NULL;
}

void d3d_UnlockSurface(RSurface_t *pSurface)
{
	if (!pSurface)
		return;
	pSurface->m_pSurface->Unlock(NULL);
}

int d3d_LockScreen(int left, int top, int right, int bottom, void **pData, long *pPitch)
{
	DDSURFACEDESC2 ddsd;

	if (!g_pOffscreen || g_bScreenLocked)
		return 0;

		g_ScreenLockRect.left = left;
		g_ScreenLockRect.top = top;
		g_ScreenLockRect.right = right;
		g_ScreenLockRect.bottom = bottom;
		ddsd.dwSize = sizeof(ddsd);
	if (g_pOffscreen->Lock(&g_ScreenLockRect, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return 0;
			if (pData)
				*pData = ddsd.lpSurface;
			if (pPitch)
				*pPitch = ddsd.lPitch;
			g_bScreenLocked = 1;
	return 1;
}

void d3d_UnlockScreen()
{
	if (!g_pOffscreen || !g_bScreenLocked)
		return;
		g_pOffscreen->Unlock(&g_ScreenLockRect);
		g_bScreenLocked = 0;
}

static inline void LTRectToRect(RECT *pDest, LTRect *pSrc)
{
	pDest->left = pSrc->left;
	pDest->top = pSrc->top;
	pDest->right = pSrc->right;
	pDest->bottom = pSrc->bottom;
}

void d3d_ReallyBlitToScreen(BlitRequest *pRequest)
{
	RSurface_t *pSurface = pRequest->m_hBuffer;

	if (g_bIn3D)
	{
		AddDebugMessage(20, "Warning: drawing a nonoptimized surface while in 3D mode.");
#ifndef RENDERER_SOFT
		if (g_pD3DDevice)
			g_pD3DDevice->EndScene();
#endif
	}

	RECT srcRect;
	RECT destRect;
	DWORD flags;
	DDBLTFX fx;

	LTRectToRect(&srcRect, pRequest->m_pSrcRect);
	LTRectToRect(&destRect, pRequest->m_pDestRect);
	fx.dwSize = sizeof(fx);
	flags = 0;

	if (pRequest->m_BlitOptions & BLIT_TRANSPARENT)
	{
		if (pSurface->m_LastTransparentColor != pRequest->m_TransparentColor)
		{
			DDCOLORKEY colorKey;
			colorKey.dwColorSpaceLowValue = pRequest->m_TransparentColor;
			colorKey.dwColorSpaceHighValue = pRequest->m_TransparentColor;
			pSurface->m_pSurface->SetColorKey(DDCKEY_SRCBLT, &colorKey);
			pSurface->m_LastTransparentColor = pRequest->m_TransparentColor;
		}
		flags = DDBLT_KEYSRC;
	}

	g_pOffscreen->Blt(&destRect, pSurface->m_pSurface, &srcRect, flags, &fx);

#ifndef RENDERER_SOFT
	if (g_bIn3D)
	{
		if (g_pD3DDevice)
			g_pD3DDevice->BeginScene();
	}
#endif
}

void d3d_BlitToScreen(BlitRequest *pRequest)
{
	if (!g_pOffscreen || !pRequest || !pRequest->m_hBuffer)
		return;

	if (pRequest->m_hBuffer->m_pTiles && g_bInOptimized2D && g_bIn3D)
		d3d_BlitToScreen3D(pRequest);
	else
		d3d_ReallyBlitToScreen(pRequest);
	}

void d3d_MakeScreenShot(const char *pFilename)
{
	DDSURFACEDESC2 ddsd;
	BITMAPFILEHEADER fileHeader;
	BITMAPINFOHEADER infoHeader;
	FILE *fp;
	uint32 nWidth, nHeight, nPixels, x, y;
	long pitch;
	unsigned short *pBits, *pLine;
	int color;
	unsigned char r, g, b;

	if (!g_pOffscreen)
		return;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	g_pOffscreen->GetSurfaceDesc(&ddsd);
	nWidth = ddsd.dwWidth;
	nHeight = ddsd.dwHeight;
	nPixels = nWidth * nHeight;

	fp = fopen(pFilename, "wb");
	if (!fp)
		return;

	memset(&fileHeader, 0, sizeof(fileHeader));
	memset(&infoHeader, 0, sizeof(infoHeader));
	fileHeader.bfType = 0x4d42;
	fileHeader.bfSize = nPixels * 3 + sizeof(fileHeader) + sizeof(infoHeader);
	fileHeader.bfOffBits = sizeof(fileHeader) + sizeof(infoHeader);
	infoHeader.biSize = sizeof(infoHeader);
	infoHeader.biWidth = nWidth;
	infoHeader.biHeight = nHeight;
	infoHeader.biPlanes = 1;
	infoHeader.biBitCount = 24;
	infoHeader.biCompression = BI_RGB;
	fwrite(&fileHeader, sizeof(fileHeader), 1, fp);
	fwrite(&infoHeader, sizeof(infoHeader), 1, fp);

	ddsd.dwSize = sizeof(ddsd);
	if (g_pOffscreen->Lock(NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
	{
		fclose(fp);
		return;
	}

	pBits = (unsigned short *)ddsd.lpSurface;
	pitch = ddsd.lPitch >> 1;
	y = nHeight;
	while (y > 0)
		{
		y--;
		pLine = &pBits[pitch * y];
		if (!g_BufferFormat)
		{
			for (x = 0; x < nWidth; x++)
			{
				color = *pLine++;
				r = (color >> 11) << 3;
				g = ((color >> 5) & 0x3f) << 2;
				b = (color & 0x1f) << 3;
				fwrite(&b, 1, 1, fp);
				fwrite(&g, 1, 1, fp);
				fwrite(&r, 1, 1, fp);
			}
		}
		else
		{
			for (x = 0; x < nWidth; x++)
			{
				color = *pLine++;
				r = (color >> 10) << 3;
				g = ((color >> 5) & 0x1f) << 3;
				b = (color & 0x1f) << 3;
				fwrite(&b, 1, 1, fp);
				fwrite(&g, 1, 1, fp);
				fwrite(&r, 1, 1, fp);
			}
		}
	}

	g_pOffscreen->Unlock(NULL);
	fclose(fp);
}

int d3d_GetBufferFormat()
{
	return g_BufferFormat;
}

void d3d_SwapBuffers()
{
	RECT rect;
	POINT pt;
	RECT srcRect;
	DDBLTFX fx;
	RECT destRect;

	if (!g_pBackBuffer)
		return;

			if (g_pPrimary)
			{
				if (g_bRunWindowed)
				{
			GetClientRect(g_hWnd, &rect);
			pt.x = rect.left;
			pt.y = rect.top;
					ClientToScreen(g_hWnd, &pt);
				}
				else
				{
			GetWindowRect(GetDesktopWindow(), &rect);
			pt.x = rect.left;
			pt.y = rect.top;
				}

				srcRect.left = 0;
				srcRect.top = 0;
				srcRect.right = g_ScreenWidth;
				srcRect.bottom = g_ScreenHeight;
		if (g_ScreenScaleX != 1 || g_ScreenScaleY != 1)
		{
				destRect.left = pt.x;
				destRect.top = pt.y;
			destRect.right = g_ScreenWidth * g_ScreenScaleX + pt.x;
			destRect.bottom = g_ScreenHeight * g_ScreenScaleY + pt.y;
			memset(&fx, 0, sizeof(fx));
			fx.dwSize = sizeof(fx);
			g_pPrimary->Blt(&destRect, g_pBackBuffer, &srcRect, DDBLT_WAIT, &fx);
			}
			else
			{
			g_pPrimary->BltFast(pt.x, pt.y, g_pBackBuffer, &srcRect, DDBLTFAST_WAIT);
			}
	}
				else
	{
					g_pBackBuffer->Flip(NULL, DDFLIP_WAIT);
			}
		}
