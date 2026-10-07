{
    DBYTE *pPrevCommands, *pCurCommands;
    float fRate;
    DDWORD nCommands;
    int nChanged;
    DBYTE changed[256];

    if(!pClient)
        return DE_OK;

    sm_DemoRecordPacket(pServerMgr, pClient, pPacket);

	// Swap the command buffers.
	pPrevCommands = pClient->m_Commands[pClient->m_iCurCommands];
	pCurCommands = pClient->m_Commands[!pClient->m_iCurCommands];
    memset(pCurCommands, 0, 255);
	pClient->m_iCurCommands = !pClient->m_iCurCommands;

    fRate = (float)pPacket->ReadType((DBYTE)0);
    if(fRate != pClient->m_Timer.GetUpdateRate())
    {
		pClient->m_Timer.SetUpdateRate(fRate);
	}

	// Read the commands that are on.
    nCommands = pPacket->ReadType((DBYTE)0);
    for(nCommands=nCommands; nCommands > 0; nCommands--)
    {
        pCurCommands[pPacket->ReadType((DBYTE)0)] = 1;
    }

    // Tell the server about the ones that changed.
    nChanged = 0;
    for(nCommands=0; nCommands < 255; nCommands++)
    {
        if(pPrevCommands[nCommands] != pCurCommands[nCommands])
            changed[nChanged++] = (DBYTE)nCommands;
    }

    pServerMgr->HandleCommandChanges(pClient, changed, nChanged);

    if(pPacket->NumBytesToRead() > 0)
	{
		return OnSoundUpdatePacket(pServerMgr, pPacket, pClient);
	}

    return DE_OK;
}