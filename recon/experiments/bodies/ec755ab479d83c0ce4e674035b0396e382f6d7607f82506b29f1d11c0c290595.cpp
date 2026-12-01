{
    if (!address) return 0;
    // Native Client81ae0 is the all-zero GUID, not DPSPGUID_TCPIP87240.
    // The address blob identifies the transport during InitializeConnection.
    // OURS: memcpy (Server /O1 calls it, push 0x10 + call; Client /O2 expands it inline).
    GUID provider;
    memcpy(&provider, &GUID_NULL, sizeof(GUID));
    if (DirectPlayCreate(&provider, &ours_directPlay1174, 0) != DP_OK || !ours_directPlay1174)
        return 0;
    if (ours_directPlay1174->QueryInterface(IID_IDirectPlay3A,
        (void **)&ours_directPlay3_117c) != DP_OK || !ours_directPlay3_117c)
        return 0;
    if (ours_directPlay3_117c->InitializeConnection(address, 0) != DP_OK) return 0;
    if ((long)EnumerateSessions() <= 0 || !ours_sessions50[0]) return 0;
    return JoinSession(ours_sessions50[0]);
}