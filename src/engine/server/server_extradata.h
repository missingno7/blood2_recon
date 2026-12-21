// Evidence: Shogo Linux symbols and Blood II Server.dll 0x2039c layout.
// Original header: server_extradata.h (descendant filename); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// server_extradata.h -- per-object-type extra data of server objects (server_extradata.cpp).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: server_extradata.cpp is a Blood II 2.1 translation unit (Server.dll 0x1feec..0x20485, link order
//   S_Object < (demo TU) < server_extradata < server_filemgr < server_interface); header name: AVP2 /
//   Jupiter. ExtraDataBackup: LT1 layout from BackupExtraData (Server.dll 0x2039c: the 0x44-byte tracker,
//   then the file and skin); names (A). Function names and parameter types: Shogo Linux symbols.

#ifndef __SERVER_EXTRADATA_H__
#define __SERVER_EXTRADATA_H__

class ExtraDataBackup
{
public:
	AnimTracker		m_AnimTracker;	// 0x00
	UsedFile		*m_pFile;		// 0x44
	UsedFile		*m_pSkin;		// 0x48
};

DRESULT	sm_InitExtraData(CServerMgr *pServerMgr, DObject *pObject, ObjectCreateStruct *pStruct);	// 0x20357
DRESULT	sm_TermExtraData(CServerMgr *pServerMgr, DObject *pObject);							// 0x2037c
DRESULT	BackupExtraData(DObject *pObject, ExtraDataBackup *pBackup);							// 0x2039c
DRESULT	RestoreExtraData(DObject *pObject, ExtraDataBackup *pBackup);							// 0x20411

#endif  // __SERVER_EXTRADATA_H__
