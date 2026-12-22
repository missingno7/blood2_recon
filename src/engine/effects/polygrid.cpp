// PolyGrid client object helpers.
// RECONSTRUCTED SOURCE -- not original Monolith source.
// Seed: AVP2-Reconstructed src/client/polygrid.cpp (Jupiter/Talon); adapted to the
// smaller Blood II PolyGrid view using Client.exe offsets and the pg_Init call shape.
// Shogo Mac symbols identify pg_Init and pg_Term.

#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "de_objects_lt1.h"
#include "de_memory.h"

void pg_Term(PolyGrid *pGrid);

BOOL pg_Init(PolyGrid *pGrid, DDWORD width, DDWORD height, BOOL bHalfTriangles)
{
	DDWORD xSize, ySize, x, y;
	WORD *pIndexPos;
	DDWORD upperLeftIndex;
	DDWORD nTrisPerSquare;

	pg_Term(pGrid);

	if(width < 2 || height < 2)
		return FALSE;
	else if(width*height > 65000)
		return FALSE;

	pGrid->m_Data = (char*)dalloc_z(width*height);

	// Each cell contributes one triangle in half-triangle mode or two for the full quad.
	xSize = width - 1;
	ySize = height - 1;

	nTrisPerSquare = bHalfTriangles ? 1 : 2;
	pGrid->m_nTris = xSize * ySize * nTrisPerSquare;
	pGrid->m_nIndices = pGrid->m_nTris * 3;
	pGrid->m_Indices = (WORD*)dalloc(sizeof(WORD) * pGrid->m_nIndices);

	for(y=0; y < ySize; y++)
	{
		pIndexPos = &pGrid->m_Indices[y * xSize * 3 * nTrisPerSquare];
		upperLeftIndex = y * width;

		for(x=0; x < xSize; x++)
		{
			*pIndexPos++ = (WORD)(upperLeftIndex+width+1);
			*pIndexPos++ = (WORD)(upperLeftIndex+1);
			*pIndexPos++ = (WORD)(upperLeftIndex);

			if(!bHalfTriangles)
			{
				*pIndexPos++ = (WORD)(upperLeftIndex+width);
				*pIndexPos++ = (WORD)(upperLeftIndex+width+1);
				*pIndexPos++ = (WORD)(upperLeftIndex);
			}

			++upperLeftIndex;
		}
	}

	pGrid->m_Width = width;
	pGrid->m_Height = height;

	return TRUE;
}

void pg_Term(PolyGrid *pGrid)
{
	void *pData;
	void *pIndices;

	pData = pGrid->m_Data;
	if(pData)
	{
		dfree(pData);
		pGrid->m_Data = DNULL;
	}

	pIndices = pGrid->m_Indices;
	if(pIndices)
	{
		dfree(pIndices);
		pGrid->m_Indices = DNULL;
	}
}