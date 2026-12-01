{
    HRESULT result;

    if (publicSession == 0)
        return 1;
    if (ours_directPlay3_117c == 0)
        return 1;
    if (m_pNetMgr == 0)
        return 1;

    OursDPlaySession *session = (OursDPlaySession *)publicSession;
    result = ours_directPlay3_117c->Open(&session->ours_desc10a0, DPOPEN_JOIN);
    if (result != DP_OK)
        return 1;

    ours_currentSession5c.RefreshNames(session);
    ours_state1158 = 1;
    ours_hostMode11b0 = FALSE;
    if (!AddServerPlayerConnection())
        return 1;

    DPNAME playerName;
    memset(&playerName, 0, sizeof(playerName));
    playerName.dwSize = 0x10;
    playerName.lpszShortNameA = m_pNetMgr->m_PlayerName;
    result = ours_directPlay3_117c->CreatePlayer(
            &ours_localPlayer11b4, &playerName, 0, 0, 0, 0);
    if (result != DP_OK)
        return 1;
    return 0;
}