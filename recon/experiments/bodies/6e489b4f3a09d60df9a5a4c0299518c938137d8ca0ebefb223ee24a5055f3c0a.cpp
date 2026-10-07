{
	DVector pts[NUM_BOX_POINTS], move;
	int i, j, nIterations;
	float minDist, dist, pushDist;
	DPlane *pPlane;

	DVector pos;

	pos = g_Offset;
	pos += g_Pos[1];
	pts[0].Init(pos.x + g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[1].Init(pos.x - g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[2].Init(pos.x - g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);
	pts[3].Init(pos.x + g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);
	pts[4].Init(pos.x + g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[5].Init(pos.x - g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[6].Init(pos.x - g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);
	pts[7].Init(pos.x + g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);

	i = 0;
	nIterations = 0;
	for (; i < g_nPushawayPlanes && nIterations < MAX_PUSHAWAY_ITERATIONS; i++)
	{
		pPlane = &g_PushawayPlanes[i].m_Plane;

		minDist = (float)MAX_CREAL;
		for (j=0; j < NUM_BOX_POINTS; j++)
{
			dist = DIST_TO_PLANE(pts[j], *pPlane);
			if (dist < minDist)
				minDist = dist;
}

		if (minDist < 0.09f)
		{
			// Push it out and start over.
			pushDist = 0.1f - minDist;
			VEC_MULSCALAR(move, pPlane->m_Normal, pushDist);
			g_Pos[1] += move;
			for (j=0; j < NUM_BOX_POINTS; j++)
				pts[j] += move;

			i = -1;
			nIterations++;
			}
		}
	}