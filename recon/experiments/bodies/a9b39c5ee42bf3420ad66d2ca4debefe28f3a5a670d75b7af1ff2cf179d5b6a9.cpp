{
    if (!pOutput)
        return FALSE;

    // OURS: debug 0x167c1 calls NetSession::Clear() (debug 0x19a80, inline member in basedefs_de.h)
    // first, then the max/current counts, then the GUID copies, then the strings.
    pOutput->Clear();
    pOutput->m_dwMaxPlayers = ours_desc10a0.dwMaxPlayers;
    pOutput->m_dwCurPlayers = ours_desc10a0.dwCurrentPlayers;

    memcpy(&pOutput->m_guidApp, &ours_desc10a0.guidApplication, sizeof(GUID));
    memcpy(&pOutput->m_guidInst, &ours_desc10a0.guidInstance, sizeof(GUID));

    if (ours_desc10a0.lpszSessionNameA) {
        strncpy(pOutput->m_sName, ours_desc10a0.lpszSessionNameA, 0xfff);
        pOutput->m_sName[0xfff] = 0;
    }
    if (ours_desc10a0.lpszPasswordA) {
        strncpy(pOutput->m_sPassword, ours_desc10a0.lpszPasswordA, 0x3f);
        pOutput->m_sPassword[0x3f] = 0;
    }

    return TRUE;
}