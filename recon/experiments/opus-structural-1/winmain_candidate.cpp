// Candidate (not canonical): append to recon/engine/units/engine_jupiter/client.cpp.
// Result: _WinMain@16 bytes IDENTICAL to Client 0x3f30, but CODEGEN_EQUIVALENT: the hook at 0x6bdc0 (mov eax,1; ret)
// is a folded body shared with DummyPortalTest; engverify accepts shared folded bodies only for the empty `ret`,
// so the binding is not bijective and sm_UpdateClientInWorld (1852 B, references DummyPortalTest) also drops.

// Native Client.exe 0x3f30 (228 bytes; same body in B1.0, B2.0, the B2 demo and the Shogo demo).
// AVP2 kernel/sys/win/client.cpp ClientWinMain without the PlayDemoReps loop and the __try wrapper.
// The two hInstance hooks are folded trivial native bodies (0x6bdc0: return TRUE; 0x20b40: empty); their
// names and owning units are unknown (OURS names, deliberately left without invented bodies).
BOOL ours_StartupCheck(HINSTANCE hInstance);
void ours_StartupInit(HINSTANCE hInstance);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    CmdLineArgs args;
    int ret;

    args.m_Argv = NULL;
    args.m_Argc = 0;
    args.m_pArgBuffer = NULL;

    g_EngineStartMS = timeGetTime();

    if (!ours_StartupCheck(hInstance))
    {
        if (args.m_Argv)
            free(args.m_Argv);
        if (args.m_pArgBuffer)
            free(args.m_pArgBuffer);
        return 0;
    }

    ours_StartupInit(hInstance);

    // Setup our command line args.
    if (!SetupArgs(&args))
    {
        if (args.m_Argv)
            free(args.m_Argv);
        if (args.m_pArgBuffer)
            free(args.m_pArgBuffer);
        return -1;
    }

    ret = RunClientApp(hInstance, &args);

    if (args.m_Argv)
        free(args.m_Argv);
    if (args.m_pArgBuffer)
        free(args.m_pArgBuffer);

    return ret;
}
