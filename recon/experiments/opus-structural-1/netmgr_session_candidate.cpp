// Candidate (not canonical): client-only CNetMgr bodies for recon/engine/DE/NewNet/NetMgr.cpp.
// Native: Client.exe GetSessionList 0x3ee20 (36 B), FreeSessionList 0x3ee50 (37 B), GetDriver 0x415d0 (81 B);
// absent from Server.dll. All three compile EXACT (2026-10-08: GetDriver in the original Jupiter form).
// Blocker (count context): making the three member declarations visible to NetMgr.cpp (netmgr_lt1.h guard)
// flips base/index order in the strict CNetMgr::CreateGroupPacket (Client 0x41320, 384 B) -- with the bodies or
// without them, at the current position or at the original member order (after SelectService). Forced-include
// padding: N=436..441 (of 0..511) restores CreateGroupPacket but loses the protected NetMgr WriteType(BYTE)
// COMDAT copy (0x1820); Jupiter declaration order (sessions after SelectService, GetDriver after AddDriver)
// and parameter names (sDriver/pDriverName) do not move it. Needs the original netmgr.h context.

#ifdef DE_CLIENT_COMPILE
DRESULT CNetMgr::GetSessionList(NetSession* &pListHead, char *pInfo)
{
	if(!m_pMainDriver)
		return LT_NOTINITIALIZED;

	return m_pMainDriver->GetSessionList(pListHead, pInfo);
}


DRESULT CNetMgr::FreeSessionList(NetSession *pListHead)
{
	NetSession *pCur, *pNext;

	for(pCur=pListHead; pCur; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		delete pCur;
	}
	return DE_OK;
}
#endif

// after SetAppGuid -- original Jupiter CNetMgr::GetDriver form (pDriver local, sDriver parameter): exact.
#ifdef DE_CLIENT_COMPILE
CBaseDriver* CNetMgr::GetDriver(char* sDriver)
{
	for (DDWORD i = 0; i < m_Drivers.GetSize(); i++)
	{
		CBaseDriver* pDriver = m_Drivers[i];
		if (pDriver)
		{
			if (stricmp(pDriver->m_Name, sDriver) == 0)
			{
				return pDriver;
			}
		}
	}

	return NULL;
}
#endif
