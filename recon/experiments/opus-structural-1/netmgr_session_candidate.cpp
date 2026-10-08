// Candidate (not canonical): client-only CNetMgr bodies for recon/engine/DE/NewNet/NetMgr.cpp.
// Native: Client.exe GetSessionList 0x3ee20 (36 B), FreeSessionList 0x3ee50 (37 B), GetDriver 0x415d0 (81 B);
// absent from Server.dll. GetSessionList/FreeSessionList compile EXACT; GetDriver 70/92 bytes differ.
// Blocker (count context): making the three member declarations visible to NetMgr.cpp (netmgr_lt1.h guard)
// flips base/index order in the strict CNetMgr::CreateGroupPacket (Client 0x41320, 384 B) -- with the bodies or
// without them, at the current position or at the original member order (after SelectService). Forced-include
// padding N=0..5 recovers nothing. Needs the original declaration context of netmgr.h, not more padding.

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

// after SetAppGuid
#ifdef DE_CLIENT_COMPILE
CBaseDriver* CNetMgr::GetDriver(char *pDriverName)
{
	DDWORD i;

	for(i=0; i < m_Drivers; i++)
	{
		if(m_Drivers[i] && stricmp(m_Drivers[i]->m_Name, pDriverName) == 0)
			return m_Drivers[i];
	}
	return NULL;
}
#endif
