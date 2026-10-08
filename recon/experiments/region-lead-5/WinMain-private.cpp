// OURS boundary names: native WinMain calls these out-of-unit hooks with hInstance.
// Their original names and semantic roles remain unknown. No hook bodies are invented.
extern BOOL client_EntryCheck(HINSTANCE);
extern void client_EntryNotify(HINSTANCE);

// _WinMainCRTStartup directly calls native RVA 0x3f30. The descendant's separate
// ClientWinMain, demo-repeat loop, and SEH wrapper do not occur in this target.
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR commandLine, int show)
{
    CmdLineArgs args;
    int result;

    args.m_Argv = NULL;
    args.m_Argc = 0;
    args.m_pArgBuffer = NULL;
    g_EngineStartMS = timeGetTime();

    if (!client_EntryCheck(hInstance))
    {
        if (args.m_Argv)
            free(args.m_Argv);
        if (args.m_pArgBuffer)
            free(args.m_pArgBuffer);
        return 0;
    }

    client_EntryNotify(hInstance);
    if (!SetupArgs(&args))
    {
        if (args.m_Argv)
            free(args.m_Argv);
        if (args.m_pArgBuffer)
            free(args.m_pArgBuffer);
        return -1;
    }

    result = RunClientApp(hInstance, &args);
    if (args.m_Argv)
        free(args.m_Argv);
    if (args.m_pArgBuffer)
        free(args.m_pArgBuffer);
    return result;
}
