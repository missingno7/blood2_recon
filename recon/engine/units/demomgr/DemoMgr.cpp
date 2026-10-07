// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// AVP2 demomgr.cpp back-evolution, Shogo sibling names, measured LT1 fields.
// Eleven methods strict in private probe; All eleven emitted methods require strict verification.
// OURS candidate: DemoMgr::StartPlayback, guided by AVP2-Reconstructed CDemoMgr::PlayDemo.
#define __CLIENTSHELL_METHODS__
#include "clientmgr_lt1.h"
#include "streamsim.h"
#include "dstream.h"
#include <stdlib.h>
#include <string.h>
#include "dsys_interface.h"

#define DEMO_VERSION 0xF0F0AABC
#define LT_OK 0
#define LT_ERROR 1
#define LT_INVALIDVERSION 0x45

extern void dsi_PrintToConsole(char *pMsg, ...);
extern float time_GetTime();

// OURS source spelling StopDemo retains the existing engine interface; Shogo Term is a sibling-name hypothesis.
DemoMgr::DemoMgr()
{
    m_pClientMgr = NULL;
    m_pStream = NULL;
    m_State = 0;
    m_TimeOffset = 0.0f;
    m_pSaveStream = NULL;
}

DemoMgr::~DemoMgr()
{
    StopDemo();
}

BOOL DemoMgr::IsConsoleUp()
{
    if(m_State == 1 || m_State == 2)
        return FALSE;

    return dsi_IsConsoleUp();
}

void DemoMgr::SRand()
{
    srand(123);
    if(m_pClientMgr && m_pClientMgr->m_pClientShell)
        m_pClientMgr->m_pClientShell->SRand(m_pClientMgr->m_pClientShell);
}

void DemoMgr::DemoSerialize(DStream *pStream, BOOL bLoad)
{
    if(m_pClientMgr && m_pClientMgr->m_pClientShell)
        m_pClientMgr->m_pClientShell->DemoSerialize(m_pClientMgr->m_pClientShell, pStream, bLoad);
}

DRESULT DemoMgr::StartRecord(char *pWorldName, char *pFilename)
{
    int i;

    StopDemo();

    m_pStream = streamsim_Open(pFilename, "wb");
    if(m_pStream)
    {
        (*m_pStream) << (DDWORD)DEMO_VERSION;
        for(i=0; i < 16; i++)
            (*m_pStream) << (DDWORD)0;

        m_pStream->WriteString(pWorldName);

        m_pClientMgr->m_LastTime = m_pClientMgr->m_CurTime;
        m_pStream->Write(&m_pClientMgr->m_CurTime, 4);
        m_pStream->Write(&m_pClientMgr->m_LastTime, 4);
        m_pClientMgr->m_FrameTime = 0.0f;
        m_pClientMgr->m_TimeSinceUpdate = 0.0f;

        m_State = 1;
        DemoSerialize(m_pStream, FALSE);
        SRand();
        return LT_OK;
    }

    return LT_ERROR;
}

DRESULT DemoMgr::StartPlayback(char *pFilename, char *pWorldName, DDWORD maxWorldNameLen)
{
    DDWORD version, dummy;
    int i;

    StopDemo();

    m_pStream = streamsim_MemStreamFromFile(pFilename);
    if(!m_pStream)
        return LT_ERROR;

    m_pStream->Read(&version, 4);
    if(version != DEMO_VERSION)
    {
        dsi_PrintToConsole("Invalid version (%d, wanted %d)", version, DEMO_VERSION);
        return LT_INVALIDVERSION;
    }

    for(i=0; i < 16; i++)
        m_pStream->Read(&dummy, 4);

    if(m_pStream->ReadString(pWorldName, maxWorldNameLen) != LT_OK)
    {
        m_pStream->Release();
        return LT_ERROR;
    }

    m_pStream->Read(&m_pClientMgr->m_CurTime, 4);
    m_pStream->Read(&m_pClientMgr->m_LastTime, 4);
    m_pClientMgr->m_FrameTime = 0.0f;
    m_pClientMgr->m_iCurInputSlot = 0;
    memset(m_pClientMgr->m_Commands[0], 0, sizeof(m_pClientMgr->m_Commands[0]));

    m_State = 2;
    m_StartTime = -1.0f;
    m_nFramesDrawn = 0;
    m_pClientMgr->m_TimeSinceUpdate = 0.0f;

    m_pSaveStream = streamsim_OpenMemStream();
    if(!m_pSaveStream)
    {
        StopDemo();
        return LT_ERROR;
    }

    DemoSerialize(m_pSaveStream, FALSE);
    DemoSerialize(m_pStream, TRUE);
    SRand();
    return LT_OK;
}

void DemoMgr::StopDemo()
{
    if(m_pStream)
    {
        if(m_State == 1)
        {
            (*m_pStream) << (DBYTE)2;
        }
        else if(m_State == 2 && m_pSaveStream)
        {
            m_pSaveStream->SeekTo(0);
            DemoSerialize(m_pSaveStream, TRUE);
        }

        m_pStream->Release();
        m_pStream = NULL;
    }

    if(m_pSaveStream)
    {
        m_pSaveStream->Release();
        m_pSaveStream = NULL;
    }

    m_State = 0;
}

DRESULT DemoMgr::GatherInput(int *pChanges, int &nChanges, int *pOn, int &nOn, BOOL bClear)
{
    int i;
    DRESULT dResult;
    DBYTE nDemoChanges, change;
    BYTE *pOldCommands, *pNewCommands;

    nChanges = 0;
    nOn = 0;

    if(m_State == 2)
    {
        dResult = HandleDone(1);
        if(dResult != 2)
        {
            if(dResult != LT_OK)
                return dResult;

            for(i=0; i < 3; i++)
                m_pStream->Read(&m_pClientMgr->m_AxisOffsets[i], 4);

            m_pStream->Read(&nDemoChanges, 1);
            if(nDemoChanges >= 255)
            {
                dsi_PrintToConsole("DemoMgr: Invalid number of changes");
                return LT_ERROR;
            }

            for(i=0; i < nDemoChanges; i++)
            {
                m_pStream->Read(&change, 1);
                if(change >= 255)
                {
                    dsi_PrintToConsole("DemoMgr: Invalid change");
                    return LT_ERROR;
                }

                pChanges[i] = change;
            }

            nChanges = nDemoChanges;
            for(i=0; i < nChanges; i++)
                m_pClientMgr->m_Commands[0][pChanges[i]] = !m_pClientMgr->m_Commands[0][pChanges[i]];

            for(i=0; i < 255; i++)
            {
                if(m_pClientMgr->m_Commands[0][i])
                {
                    pOn[nOn] = i;
                    ++nOn;
                }
            }

            return LT_OK;
        }
    }

    pOldCommands = m_pClientMgr->m_Commands[m_pClientMgr->m_iCurInputSlot];
    pNewCommands = m_pClientMgr->m_Commands[!m_pClientMgr->m_iCurInputSlot];
    memset(pNewCommands, 0, 255);

    if(!m_pClientMgr->m_bTrackingInputDevices)
        m_pClientMgr->m_InputMgr->ReadInput(m_pClientMgr->m_InputMgr, pNewCommands, m_pClientMgr->m_AxisOffsets);

    if(!m_pClientMgr->m_bInputState || bClear)
    {
        memset(pNewCommands, 0, 255);
        memset(m_pClientMgr->m_AxisOffsets, 0, sizeof(m_pClientMgr->m_AxisOffsets));
    }

    for(i=0; i < 255; i++)
    {
        if(pNewCommands[i])
        {
            pOn[nOn] = i;
            ++nOn;
        }

        if(pNewCommands[i] != pOldCommands[i])
        {
            pChanges[nChanges] = i;
            ++nChanges;
        }
    }

    m_pClientMgr->m_iCurInputSlot = !m_pClientMgr->m_iCurInputSlot;

    if(m_State == 1)
    {
        (*m_pStream) << (DBYTE)1;
        for(i=0; i < 3; i++)
            (*m_pStream) << m_pClientMgr->m_AxisOffsets[i];

        (*m_pStream) << (DBYTE)nChanges;
        for(i=0; i < nChanges; i++)
            (*m_pStream) << (DBYTE)pChanges[i];
    }

    return LT_OK;
}

DRESULT DemoMgr::UpdateFrameTime()
{
    if(m_State == 2)
    {
        if(m_StartTime == -1.0f && m_pClientMgr->m_pCurShell && m_pClientMgr->m_pCurShell->m_pWorld)
            m_StartTime = time_GetTime();

        DRESULT dResult = HandleDone(0);
        if(dResult != LT_OK)
            return dResult;

        m_pStream->Read(&m_pClientMgr->m_CurTime, 4);
    }
    else
    {
        m_pClientMgr->m_CurTime = time_GetTime() + m_TimeOffset;
        if(m_State == 1)
        {
            (*m_pStream) << (DBYTE)0;
            m_pStream->Write(&m_pClientMgr->m_CurTime, 4);
        }
    }

    m_pClientMgr->m_FrameTime = m_pClientMgr->m_CurTime - m_pClientMgr->m_LastTime;
    m_pClientMgr->m_LastTime = m_pClientMgr->m_CurTime;
    m_pClientMgr->UpdateFrameRate();
    return LT_OK;
}

DRESULT DemoMgr::HandleDone(DDWORD expected)
{
    DBYTE syncByte;
    float timeTaken;

    if(m_pStream && m_State == 2)
    {
        m_pStream->Read(&syncByte, 1);
        if(syncByte == 2)
        {
            timeTaken = time_GetTime() - m_StartTime;
            dsi_PrintToConsole("Demo played in %.3f seconds", timeTaken);
            dsi_PrintToConsole("%d frames drawn, average %.3f fps", m_nFramesDrawn,
                (float)m_nFramesDrawn / timeTaken);
            dsi_SetConsoleUp(TRUE);
            StopDemo();
            m_TimeOffset = m_pClientMgr->m_CurTime - time_GetTime();
            return 2;
        }
        else if(syncByte != expected)
        {
            dsi_PrintToConsole("DemoMgr: Sync byte wrong (wanted %d, got %d)", expected, syncByte);
            StopDemo();
            return 2;
        }
    }

    return LT_OK;
}
