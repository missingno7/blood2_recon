// SPDX-License-Identifier: GPL-2.0-or-later
// Backs up and restores type-specific data for server objects.
// Original file name unknown. Jupiter and AVP2-Reconstructed use server_extradata.h.
// Shogo Linux supplies the function names and parameter types.
// Reconstructed source, not original Monolith source.

#ifndef __SERVER_EXTRADATA_H__
#define __SERVER_EXTRADATA_H__

class ExtraDataBackup
{
public:
	AnimTracker		m_AnimTracker;
	UsedFile		*m_pFile;
	UsedFile		*m_pSkin;
};

DRESULT	sm_InitExtraData(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct);	// Server.dll 0x20357.
DRESULT	sm_TermExtraData(CServerMgr *pServerMgr, DObject *pObject);							// Server.dll 0x2037c.
DRESULT	se_GetModel(CServerMgr *pServerMgr, char *pFilename, Model **ppModel);  // Server.dll 0x20010.
DRESULT	BackupExtraData(DObject *pObject, ExtraDataBackup *pBackup);							// Server.dll 0x2039c.
DRESULT	RestoreExtraData(DObject *pObject, ExtraDataBackup *pBackup);							// Server.dll 0x20411.

#endif  // __SERVER_EXTRADATA_H__
