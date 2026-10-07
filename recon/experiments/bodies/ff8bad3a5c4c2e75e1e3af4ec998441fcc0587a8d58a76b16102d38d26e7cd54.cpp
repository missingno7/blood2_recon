{
	FileIDInfo *pFileIDInfo, fileIDInfoCurrent;
	D_WORD wFlags;
	DDWORD nOuter, nInner, dwOffsetTime;

	if(!pPacket || !g_pServerMgr->m_pWorld)
		return;

	wFlags = (D_WORD)pSoundTrack->m_dwFlags;

	// If the sound is attached to this client's object, then we can assume certain things about the
	// position and orientation and not have to send a message for position changes...
	if(wFlags & (PLAYSOUND_ATTACHED | PLAYSOUND_CLIENTLOCAL))
	{
		#ifdef DE_SERVER_COMPILE
		if(pSoundTrack->GetObject() == pClient->m_pObject)
#else
		DObject *pSoundObject = NULL;
		if(pSoundTrack->m_dwFlags & PLAYSOUND_ATTACHED)
		{
			if(pSoundTrack->m_pInterLink)
				pSoundObject = pSoundTrack->m_pInterLink->m_pOwner;
		}
		else if(pSoundTrack->m_dwFlags & PLAYSOUND_CLIENTLOCAL)
		{
			pSoundObject = pSoundTrack->m_pClientLocalObject;
		}

		if(pSoundObject == pClient->m_pObject)
#endif
		{
			wFlags |= PLAYSOUND_CLIENTLOCAL;
			pInfo->m_ChangeFlags &= ~CF_POSITION;
		}
		else
		{
			wFlags &= ~PLAYSOUND_CLIENTLOCAL;
		}
	}

	pPacket->WriteType((DBYTE)0);
	pPacket->WriteType((DBYTE)1);

	// Send the change flags and the id for this sound.
	pPacket->WriteType((DBYTE)pInfo->m_ChangeFlags);
	pPacket->WriteType((D_WORD)GetLinkID(pSoundTrack->m_pIDLink));

	// Handle the new sound info...
	if(pInfo->m_ChangeFlags & CF_NEWOBJECT)
	{
		pSoundTrack->AddRef();
		pPacket->WriteType((D_WORD)pSoundTrack->m_pFile->m_FileID);

		nOuter = (DDWORD)DMIN(pSoundTrack->m_fOuterRadius, 65535.0f);
		nInner = DMIN((DBYTE)(pSoundTrack->m_fInnerRadius * 255.0f / nOuter), 255);

		// Some of the info for sounds using the same file don't change from instance to instance,
		// so the server remembers what it sent to the client for a file and only sends the changed info.
		pFileIDInfo = sm_GetClientFileIDInfo(pClient, (D_WORD)pSoundTrack->m_pFile->m_FileID);
		if(!pFileIDInfo)
		{
			// Should never get here.
			fileIDInfoCurrent.m_nChangeFlags = 7;
			pFileIDInfo = &fileIDInfoCurrent;
		}
		else
		{
			fileIDInfoCurrent.m_wSoundPlaySoundFlags = wFlags;
			fileIDInfoCurrent.m_nSoundPriority = pSoundTrack->m_nPriority;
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
			pPacket->WriteType(pSoundTrack->m_nPriority);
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
			pPacket->WriteType(pSoundTrack->m_nVolume);

		if(wFlags & PLAYSOUND_TIMESYNC)
		{
			dwOffsetTime = (DDWORD)((1000.0 * (pServerMgr->m_GameTime - pSoundTrack->GetStartTime())) + 0.5);
			if(dwOffsetTime < 255)
			{
				pPacket->WriteType((DBYTE)dwOffsetTime);
			}
			else
			{
				pPacket->WriteType((DBYTE)0xFF);
				pPacket->WriteType((DDWORD)dwOffsetTime);
			}
			}
		}

	// Position info.
	if(pInfo->m_ChangeFlags & CF_POSITION)
		ic_WriteCompressWorldPosition(pPacket, &pSoundTrack->m_vPosition, pServerMgr->m_pWorld);
}