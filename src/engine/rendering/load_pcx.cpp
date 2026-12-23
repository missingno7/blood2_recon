// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/load_pcx.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Loads 8-bit palettised PCX files, including the console background.
// Original file name follows Jupiter and the Blood II link order.
// pcx_Create and pcx_Destroy are at Client.exe 0x353c0 and 0x35550.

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
