{
    if (!pSource)
        return FALSE;

    memcpy(&ours_desc10a0, pSource, 0x50);
    ours_desc10a0.dwSize = 0x50;
    ours_desc10a0.lpszSessionNameA = 0;
    ours_desc10a0.lpszPasswordA = 0;

    // OURS: debug 0x16587 tests strlen(...) > 0 (unsigned compare) and allocates strlen+8
    // directly in new-expression form, with no bytes local (Shogo /Od statement form).
    if (pSource->lpszSessionNameA && strlen(pSource->lpszSessionNameA) > 0) {
        ours_desc10a0.lpszSessionNameA = new char[strlen(pSource->lpszSessionNameA) + 8];
        strcpy(ours_desc10a0.lpszSessionNameA, pSource->lpszSessionNameA);
    }

    if (pSource->lpszPasswordA && strlen(pSource->lpszPasswordA) > 0) {
        ours_desc10a0.lpszPasswordA = new char[strlen(pSource->lpszPasswordA) + 8];
        strcpy(ours_desc10a0.lpszPasswordA, pSource->lpszPasswordA);
    }

    return TRUE;
}