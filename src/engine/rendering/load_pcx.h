// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/load_pcx.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// 8-bit PCX and in-memory bitmap layouts. Original header name unknown.
// The Blood II LoadedBitmap layout is OURS.

#ifndef __LOAD_PCX_H__
#define __LOAD_PCX_H__

	
	#include "dstream.h"


	// PCX header structures.
	struct REZ_PCXRGB
	{
		DBYTE r, g, b;
	};

	struct REZ_PCXHDR
	{
		char 			manufacturer;
		char			version;
		char 			encoding;
		char			bitsPerPixel;
		short 			x0, y0, x1, y1;
		short			xDPI, yDPI;
		REZ_PCXRGB		pal16[16];
		char		 	reserved;
		char			planes;
		short 			bytesPerLine;
		short			paletteInfo;
		short			xScreenSize, yScreenSize;
		char 			filler[54];
	};


	// This is a PCX file loaded into memory.. 
	// LoadedBitmaps are just malloc()'d into one big block of memory.
	typedef struct LoadedBitmap_t
	{
		DDWORD	m_Width, m_Height, m_Pitch;
		DBYTE	m_Palette[768];
		DBYTE	m_Data[1];
	} LoadedBitmap;


	LoadedBitmap* pcx_Create(DStream *pStream);
	void pcx_Destroy(LoadedBitmap *pBitmap);	


#endif  // __LOAD_PCX_H__
