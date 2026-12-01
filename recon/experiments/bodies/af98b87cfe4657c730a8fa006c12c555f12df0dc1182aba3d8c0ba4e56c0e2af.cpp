{
    DWORD dataSize = 0x400;
    while (1)
    {
        DPID toPlayer = ours_localPlayer11b4;
        DPID fromPlayer = ours_serverPlayer11b8;
        // OURS: debug 0x17f72 lays out the DPID_SYSMSG branch first and the player branch second.
        HRESULT result = ours_directPlay3_117c->Receive(&fromPlayer,
                                                        &toPlayer,
                                                        DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER,
                                                        (DBYTE *)pPacket->m_Data.GetArray(),
                                                        &dataSize);
        if(result != DP_OK)
            return FALSE;

        if(fromPlayer == DPID_SYSMSG)
        {
            DPMSG_GENERIC *pMessage = (DPMSG_GENERIC *)pPacket->m_Data.GetArray();
            DebugOut("DPSYS_DESTROYPLAYERORGROUP\n");

            if(pMessage->dwType == DPSYS_DESTROYPLAYERORGROUP)
            {
                DPMSG_DESTROYPLAYERORGROUP *pDestroyed =
                    (DPMSG_DESTROYPLAYERORGROUP *)pPacket->m_Data.GetArray();
                if(pDestroyed->dpId != ours_localPlayer11b4)
                {
                    unsigned long connectionIndex;
                    OursDPlayConn *pConnection =
                        FindConnection(pDestroyed->dpId, &connectionIndex);
                    if(pConnection)
                    {
                        m_pNetMgr->DisconnectNotify(pConnection);
                        delete pConnection;
                        ours_connections1168.Remove(connectionIndex);
                    }
                }
            }
        }
        else
        {
            OursDPlayConn *pConnection = FindConnection(fromPlayer, NULL);
            if(pConnection)
            {
                pPacket->m_DataLen = (D_WORD)dataSize;
                pPacket->m_pSender = pConnection;
                return TRUE;
            }
        }
    }
}