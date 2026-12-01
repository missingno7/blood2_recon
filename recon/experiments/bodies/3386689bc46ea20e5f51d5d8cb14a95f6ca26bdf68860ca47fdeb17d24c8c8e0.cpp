{
    if (ours_directPlay3_117c == 0)
        return 0;
    if (m_pNetMgr == 0)
        return 0;

    DeleteAndClearArray(ours_sessions50);   // Dynarray.h template; native Server out-of-line copy 0xa78e
    DPSESSIONDESC2 filter;
    memset(&filter, 0, sizeof(filter));
    filter.dwSize = 0x50;
    filter.guidApplication = ours_guid118c;
    HRESULT result = ours_directPlay3_117c->EnumSessions(
        &filter, 0, ours_DPlay_EnumerateSession_1f9e0, this, 0);
    if (result == DP_OK)
        return ours_sessions50.GetSize();
    return 0;
}