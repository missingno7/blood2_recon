// PolyGrid client object helpers.
// RECONSTRUCTED SOURCE -- not original Monolith source.
// Seed: AVP2-Reconstructed src/client/polygrid.cpp (Jupiter/Talon); adapted to the
// smaller Blood II PolyGrid view using Client.exe offsets and the pg_Init call shape.
// Names pg_Init/pg_Term are supported by Shogo Mac symbols. The LT1 native TU name is
// not established. The fields below are a private measured view, not a recovered class.

#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "de_objects_lt1.h"
#include "de_memory.h"

struct PolyGridInitView
{
	BYTE m_DObject[0x128];
	char *m_Data;
	WORD *m_Indices;
	BYTE m_Unk_130[0x2c];
	DDWORD m_nTris;
	DDWORD m_nIndices;
	BYTE m_Unk_164[0x0c];
	DDWORD m_Width;
	DDWORD m_Height;
};

void pg_Term(PolyGrid *pGrid);

BOOL pg_Init(PolyGrid *pGrid, DDWORD width, DDWORD height, BOOL bHalfTriangles)
{
	DDWORD xSize, ySize, x, y;
	WORD *pIndexPos;
	DDWORD upperLeftIndex;
	DDWORD nTrisPerSquare;

	pg_Term(pGrid);

	if(width < 2 || height < 2)
		return 0;
	else if(width*height > 65000)
		return 0;

	((PolyGridInitView*)pGrid)->m_Data = (char*)dalloc_z(width*height);

	// Seed topology from AVP2; LT1 field offsets come from Blood II client accessors
	// and pg_Init's strict-oracle field accesses.
	xSize = width - 1;
	ySize = height - 1;

	nTrisPerSquare = bHalfTriangles ? 1 : 2;
	((PolyGridInitView*)pGrid)->m_nTris = xSize * ySize * nTrisPerSquare;
	((PolyGridInitView*)pGrid)->m_nIndices = ((PolyGridInitView*)pGrid)->m_nTris * 3;
	((PolyGridInitView*)pGrid)->m_Indices = (WORD*)dalloc(sizeof(WORD) * ((PolyGridInitView*)pGrid)->m_nIndices);

	for(y=0; y < ySize; y++)
	{
		pIndexPos = &((PolyGridInitView*)pGrid)->m_Indices[y * xSize * 3 * nTrisPerSquare];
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

	((PolyGridInitView*)pGrid)->m_Width = width;
	((PolyGridInitView*)pGrid)->m_Height = height;

	return 1;
}

void pg_Term(PolyGrid *pGrid)
{
	void *pData;
	void *pIndices;

	pData = ((PolyGridInitView*)pGrid)->m_Data;
	if(pData)
	{
		dfree(pData);
		((PolyGridInitView*)pGrid)->m_Data = DNULL;
	}

	pIndices = ((PolyGridInitView*)pGrid)->m_Indices;
	if(pIndices)
	{
		dfree(pIndices);
		((PolyGridInitView*)pGrid)->m_Indices = DNULL;
	}
}