// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/load_pcx.cpp). See docs/licensing.md.
// load_pcx.cpp -- PCX loading for the client (console background "console.pcx", con_LoadBackground).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (proposed, Jupiter legacy seed pass docs/seed_pass/jupiter_legacy.md): Jupiter
//   runtime/kernel/toport/src/load_pcx.cpp (statement shapes of the header read, palette read and RLE
//   loop). Of the Jupiter-family copies it is the closest to Blood II (deltaclass pcx_Create2 vs
//   Client.exe 0x353c0: toport 0.61, tools/shared/engine 0.46, runtime 0.43 event ratio).
// Back-evolved to 2.1 (binary-guided, Client.exe 0x353c0 / 0x35550, between the lasm/lithtech TUs and
//   LocalDriver.cpp in link order): one dalloc'd block instead of new + CMoArray; 8-bit palettized only
//   (no PFormat, no 24-bit planes, no TGA loader); the palette is copied as read; pcx_Destroy dfree's.
// Names: pcx_Create / pcx_Destroy / LoadedBitmap / REZ_PCXHDR (seed); the image has no symbols here.
// Ours: the edits and comments.

#include "bdefs.h"
#include "de_memory.h"
#include "load_pcx.h"




LoadedBitmap* pcx_Create(DStream *pStream)
{
	REZ_PCXHDR pcxHdr;
	LoadedBitmap *pBitmap;
	DBYTE *pDestBuffer, *pDestPos;
	int width, height;
	int bytesLeft, nInSpan, i, y;
	unsigned char temp;
	unsigned long curPos;

	
	// Read in the header.
	STREAM_READ(pcxHdr);
	if(pcxHdr.bitsPerPixel != 8 || pcxHdr.planes != 1)
	{
		return NULL;
	}

	// Try to create a surface.
	width = (pcxHdr.x1 - pcxHdr.x0 + 1);
	height = (pcxHdr.y1 - pcxHdr.y0 + 1);

	pBitmap = (LoadedBitmap*)dalloc(sizeof(LoadedBitmap) - 1 + width*height);
	pBitmap->m_Width = width;
	pBitmap->m_Height = height;
	pBitmap->m_Pitch = width;

	// Read in the palette.
	pStream->GetPos(&curPos);
	pStream->SeekTo(pStream->GetLen() - sizeof(pBitmap->m_Palette));
	pStream->Read(pBitmap->m_Palette, sizeof(pBitmap->m_Palette));
	pStream->SeekTo(curPos);


	// Uncompress!
	pDestBuffer = pBitmap->m_Data;
	if(pDestBuffer)
	{
		for(y=0; y < height; y++)
		{
			pDestPos = &pDestBuffer[y*pBitmap->m_Pitch];
			
			bytesLeft = pcxHdr.bytesPerLine;
			while( bytesLeft > 0 )
			{
				STREAM_READ(temp);
				
				if( (temp & 0xC0) == 0xC0 )
				{
					nInSpan = temp & 0x3F;

					// Read the pixel.
					STREAM_READ(temp);

					for( i=0; i < nInSpan; i++ )
						*pDestPos++ = temp;

					bytesLeft -= nInSpan;
				}
				else
				{
					*pDestPos++ = temp;
						--bytesLeft;
				}
			}
		}
	}

	if(pStream->ErrorStatus() != LT_OK)
	{
		dfree(pBitmap);
		return NULL;
	}

	return pBitmap;
}


void pcx_Destroy(LoadedBitmap *pBitmap)
{
	if(pBitmap)
		dfree(pBitmap);
}
