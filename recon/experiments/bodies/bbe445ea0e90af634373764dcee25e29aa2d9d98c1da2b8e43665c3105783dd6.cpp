{
	Counter cnt;
	CollideRequest request;
	CollideRequest *pOldRequest;
	CollideInfo *pOldInfo;
	WorldBsp *pWorld;
	PBlockTable *pTable;
	int i;
	DDWORD nHits;

	g_nClipPolyIntoBoxCalls = 0;
	g_SetupBoxTicks = 0;
	g_ClipPolyTicks = 0;
	g_AddAndPushAwayTicks = 0;
	g_ClipBoxIntoTreeTicks = 0;
	g_nClassifyPointsCalls = 0;
	g_nNodesTested = 0;
	cnt_StartCounter(&cnt);

	request = *pRequest;
	pOldRequest = g_pRequest;
	g_pRequest = &request;
	pOldInfo = g_pCollideInfo;
	g_pCollideInfo = pInfo;

	pInfo->m_pStandingOn = NULL;
	VEC_INIT(pInfo->m_vForce);
	VEC_INIT(pInfo->m_VelOffset);
	pInfo->m_nHits = 0;

	// Do point collisions?
	if (pRequest->m_pObject->m_Flags & FLAG_POINTCOLLIDE)
	{
		DoPointCollision(pRequest, pInfo);
		g_pRequest = pOldRequest;
		g_pCollideInfo = pOldInfo;
		return;
	}

	g_nPushawayPlanes = 0;
	VEC_COPY(g_Pos[0], pRequest->m_OriginalPos);
	VEC_COPY(g_Pos[1], pRequest->m_NewPos);
	VEC_INIT(g_Offset);

	// Find the PBlock the start point is in.  (The block table stores the block size first, then
	// the table's origin: de_world_lt1.h's m_Min / m_BlockSize names are swapped -- OURS.)
	{
		int x, y, z;

		pWorld = g_pRequest->m_pWorld;
		pTable = &pWorld->m_PBlockTable;
		x = (int)((g_Pos[0].x - pTable->m_BlockSize.x) / pTable->m_Min.x);
		y = (int)((g_Pos[0].y - pTable->m_BlockSize.y) / pTable->m_Min.y);
		z = (int)((g_Pos[0].z - pTable->m_BlockSize.z) / pTable->m_Min.z);

		x = DCLAMP(x, 0, pTable->m_Size[0]-1);
		y = DCLAMP(y, 0, pTable->m_Size[1]-1);
		z = DCLAMP(z, 0, pTable->m_Size[2]-1);

	if (x < 0 || y < 0 || z < 0)
		{
			dsi_PrintToConsole("World %s doesn't have PBlocks!", pWorld->m_WorldName);
			g_pRequest = pOldRequest;
			g_pCollideInfo = pOldInfo;
			return;
		}

		g_pPBlock = &pTable->m_Blocks[x + y*pTable->m_Size[0] + z*pTable->m_XSizeTimesYSize];
	}

	// Stairstep
	if (pRequest->m_bStairStep)
	{
		float savedX, savedY, savedZ;

		// The bottom quarter of the box.
		g_Offset.y = -(pRequest->m_Dims.y * 0.75f);
		VEC_COPY(g_pRequest->m_Dims, pRequest->m_Dims);
		g_pRequest->m_Dims.y *= 0.25f;

		savedX = g_Pos[0].x;
		savedY = g_Pos[0].y;
		savedZ = g_Pos[0].z;
		DoStairStep(pInfo);
		g_Pos[0].x = savedX;
		g_Pos[0].y = savedY;
		g_Pos[0].z = savedZ;

		// The rest of the box above it.
		g_Offset.y = pRequest->m_Dims.y * 0.25f;
		VEC_COPY(g_pRequest->m_Dims, pRequest->m_Dims);
		g_pRequest->m_Dims.y *= 0.75f;
	}

	g_Radius = VEC_MAG(g_pRequest->m_Dims) + 0.01f;

		// Loop around, testing for collisions with anything.
	for (i=0; i < MAX_PHYSICS_ITERATIONS; i++)
		{
		nHits = pInfo->m_nHits;

				if (SetupBox())
			ClipBoxIntoTree2(g_pPBlock->m_Unknown06, pInfo, i > 0);

				if (nHits == pInfo->m_nHits)
					break;
			}

			if (i == MAX_PHYSICS_ITERATIONS)
			{
				// Got into a potentially recursive situation and kept hitting stuff.
				// Just put them back at their original position.
				if (g_DebugLevel > 0)
				{
			dsi_PrintToConsole("Error: physics recursed infinitely on a %s",
				g_pRequest->m_pAbstract->GetObjectClassName(pRequest->m_pObject));
				}

		VEC_COPY(g_Pos[1], g_Pos[0]);
			}

	VEC_COPY(pInfo->m_FinalPos, g_Pos[1]);

	g_pRequest = pOldRequest;
	g_pCollideInfo = pOldInfo;
}