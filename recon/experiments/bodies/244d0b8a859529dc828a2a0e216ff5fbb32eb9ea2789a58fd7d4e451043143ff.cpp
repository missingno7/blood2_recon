{
	PlaySoundInfo *pPlaySoundInfo;
	FileIDInfo *pFileIDInfo, fileIDInfoCurrent;
	D_WORD wFlags;
	DDWORD nOuter;
	BOOL bLocalOverride;
	DDWORD nInner;

	if(!pEvent || !pPacket || !pEvent->m_pUsedFile || !g_pServerMgr->m_pWorld)
		return;

	pPlaySoundInfo = &pEvent->m_PlaySoundInfo;
	wFlags = (D_WORD)pPlaySoundInfo->m_dwFlags;

	// Check if the sound is supposed to be played locally to a client object...
	bLocalOverride = FALSE;
	if(wFlags & PLAYSOUND_CLIENTLOCAL)
	{
		if((DObject*)pPlaySoundInfo->m_hObject == pClient->m_pObject)
		{
			bLocalOverride = TRUE;
		}
		else
		{
			wFlags &= ~PLAYSOUND_CLIENTLOCAL;
		}
	}

	// Check if sound is in range...
	if(wFlags & (PLAYSOUND_3D | PLAYSOUND_AMBIENT))
	{
		if(VEC_DISTSQR(pPlaySoundInfo->m_vPosition, pClient->m_pObject->m_Pos) >
			pPlaySoundInfo->m_fOuterRadius * pPlaySoundInfo->m_fOuterRadius * 4.0f)
			return;
	}

	// Signal the event subpacket.
	pPacket->WriteType((DBYTE)0);
	pPacket->WriteType((DBYTE)0);
	pPacket->WriteType((D_WORD)pEvent->m_pUsedFile->m_FileID);

	nOuter = (DDWORD)DMIN(pPlaySoundInfo->m_fOuterRadius, 65535.0f);
	nInner = DMIN((DDWORD)(pPlaySoundInfo->m_fInnerRadius * 255.0f / nOuter), 255);

	// Some of the info for sounds using the same file don't change from instance to instance, so
	// the server remembers what it sent to the client for a file and only sends the changed info...
	pFileIDInfo = sm_GetClientFileIDInfo(pClient, (D_WORD)pEvent->m_pUsedFile->m_FileID);
	if(!pFileIDInfo)
	{
		// Should never get here.
		fileIDInfoCurrent.m_nChangeFlags = 7;
		pFileIDInfo = &fileIDInfoCurrent;
	}
	else
	{
		// Compare the current values with the value we sent last time and create change flags...
		fileIDInfoCurrent.m_wSoundPlaySoundFlags = wFlags;
		fileIDInfoCurrent.m_nSoundPriority = pPlaySoundInfo->m_nPriority;
		fileIDInfoCurrent.m_nSoundOuterRadius = (D_WORD)nOuter;
		fileIDInfoCurrent.m_nSoundInnerRadius = (DBYTE)nInner;
		GetSoundFileIDInfoFlags(pFileIDInfo, &fileIDInfoCurrent);
	}

	// Write the change flags for the file dependent info...
	pPacket->WriteType(pFileIDInfo->m_nChangeFlags);

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPLAYSOUNDFLAGS)
	{
		pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_SOUNDPLAYSOUNDFLAGS;
		pPacket->WriteType(wFlags);
	}

	if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_SOUNDPRIORITY)
	{
		pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_SOUNDPRIORITY;
		pPacket->WriteType(pPlaySoundInfo->m_nPriority);
	}

	if(wFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D))
	{
		if(pFileIDInfo->m_nChangeFlags & FILEIDINFOF_RADIUS)
		{
			pFileIDInfo->m_nChangeFlags &= ~FILEIDINFOF_RADIUS;
			pPacket->WriteType((D_WORD)nOuter);
			pPacket->WriteType((DBYTE)nInner);
		}
	}

	if(wFlags & PLAYSOUND_CTRL_VOL)
		pPacket->WriteType(pPlaySoundInfo->m_nVolume);

	if(!bLocalOverride && (wFlags & (PLAYSOUND_AMBIENT | PLAYSOUND_3D)))
		ic_WriteCompressWorldPosition(pPacket, &pPlaySoundInfo->m_vPosition, g_pServerMgr->m_pWorld);
}