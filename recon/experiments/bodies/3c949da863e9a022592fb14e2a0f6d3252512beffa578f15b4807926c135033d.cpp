{
	D_WORD stack[PBLOCK_STACK_SIZE], *pStackPos;
	PBlockNode *pBN;
	Node *pRoot;
	DPlane *pPlane;
	DVector min, max, move;
	float dot, minDist;
	int i;

	pStackPos = stack;
	for (;;)
	{
		while (iRoot == PBLOCK_IN || iRoot == PBLOCK_OUT)
		{
			if (pStackPos == stack)
				return;

			--pStackPos;
			iRoot = *pStackPos;
						}

		pBN = &((PBlockNode*)g_pPBlock->m_pData)[iRoot];
		pRoot = &g_pRequest->m_pWorld->m_Nodes[pBN->m_iNode];
		pPlane = pRoot->m_pPlane;

		// Do the fast test on the whole movement area.
		if (DIST_TO_PLANE(g_WholeSphere.m_Center, *pPlane) > g_WholeSphere.m_Radius)
		{
			iRoot = pBN->m_Sides[FrontSide];
			continue;
		}
		else if (DIST_TO_PLANE(g_WholeSphere.m_Center, *pPlane) < -g_WholeSphere.m_Radius)
		{
			iRoot = pBN->m_Sides[BackSide];
			continue;
		}

		// A floor poly the object is moving into?
		if (pRoot->m_pPoly && pPlane->m_Normal.y > 0.3f &&
			(g_pCollideInfo->m_VelOffset.x + g_pRequest->m_pObject->m_Velocity.x) * pPlane->m_Normal.x +
			(g_pCollideInfo->m_VelOffset.y + g_pRequest->m_pObject->m_Velocity.y) * pPlane->m_Normal.y +
			(g_pCollideInfo->m_VelOffset.z + g_pRequest->m_pObject->m_Velocity.z) * pPlane->m_Normal.z <= 0.0f &&
			ClipPolyIntoBox(pRoot->m_pPoly))
						{
			pInfo->m_nHits++;
			minDist = 500.0f;

			VEC_COPY(g_pRequest->m_pCollisionInfo->m_Plane.m_Normal, pRoot->m_pPlane->m_Normal);
			g_pRequest->m_pCollisionInfo->m_Plane.m_Dist = pRoot->m_pPlane->m_Dist;
			g_pRequest->m_pCollisionInfo->m_hObject = REQUEST_WORLDOBJ(g_pRequest);
			g_pRequest->m_pCollisionInfo->m_hPoly = MAKE_HPOLY(pRoot);

			// How far is the bottom of the box into it?
			for (i=0; i < 4; i++)
			{
				dot = DIST_TO_PLANE(g_MovePoints[1][i], *pRoot->m_pPlane);
				if (dot < minDist)
					minDist = dot;
			}

			if (minDist < 0.0f)
			{
				if (pRoot->m_pPlane->m_Normal.y > 0.9f)
				{
					DoObjectCollisionResponse(g_pRequest->m_pCollisionInfo, pInfo, g_pRequest->m_pObject,
						REQUEST_WORLDOBJ(g_pRequest), pRoot);
				}

				// Move up onto it.
				VEC_MULSCALAR(move, pRoot->m_pPlane->m_Normal, -minDist);
				VEC_ADD(g_Pos[0], g_Pos[0], move);
				VEC_ADD(g_Pos[1], g_Pos[1], move);
				SetupAxisAlignedBox(min, max);

				g_pCollideInfo->m_pStandingOn = pRoot;
				}

				iRoot = pBN->m_Sides[FrontSide];
						}
						else
						{
				*pStackPos++ = pBN->m_Sides[BackSide];
			iRoot = pBN->m_Sides[FrontSide];
		}
	}
}