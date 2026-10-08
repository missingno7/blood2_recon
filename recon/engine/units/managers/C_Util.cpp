// C_Util.cpp -- client manager utilities (slice): error handling, command forwarding, object map.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, seed pass "managers"; NOT original source.
// Original file name: C_Util.cpp (Mac Shogo 2000-11 traceback TU name, SIBLING_SYMBOL); Blood II 2.1
//   Client.exe 0x1970..0x2970 (link order between bindmgr.cpp and classbind.cpp). Only this slice is
//   reconstructed; it keeps the original function order.
// Seeds: AVP2-Reconstructed src/client/cutil.cpp (LT2.2, byte-matched; primary), Jupiter
//   runtime/client/src/clientmgr.cpp / cutil.cpp (structure), Mac/Linux Shogo symbols (names, types).
// Back-evolution: cm_SetupError is a free function taking the CClientMgr* and does not store the code
//   (AVP2: CClientMgr::SetupError); C ClientShellDE interface (pShell first argument) instead of the
//   IClientShell C++ interface; DRecord instead of ObjectMapEntry; no ERROR_ masking change.
// Ours: comments, local names.

#define __CLIENTSHELL_METHODS__
#include "clientmgr_lt1.h"
#include "dsys_interface.h"


// 0x1970..0x1d20: GetSoundMgr?, cm_Update* (particles, animations, sprites, polygrids, lines),
//   UpdateObjects, cm_AddSurfaceEffect -- not reconstructed yet (Mac order).


DRESULT cm_SetupError(CClientMgr *pClientMgr, DRESULT theError, ...)
{
	va_list marker;
    DRESULT dResult;

	va_start(marker, theError);
    dResult = dsi_SetupMessage(pClientMgr->m_ErrorString, MAX_ERRORSTRING_LEN, theError, marker);
	va_end(marker);

	return dResult;
}


DRESULT cm_ProcessError(CClientMgr *pClientMgr, DRESULT theError)
{
    if(theError & ERROR_DISCONNECT)
	{
        if(pClientMgr->m_pClientShell)
		{
            pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell, LTEVENT_DISCONNECT, theError);
		}

        if(pClientMgr->m_pCurShell)
		{
			delete pClientMgr->m_pCurShell;
            pClientMgr->m_pCurShell = NULL;
		}

		dsi_DoErrorMessage(pClientMgr->m_ErrorString);

        return DE_OK;
	}
    else if(theError & ERROR_SHUTDOWN)
	{
        if(pClientMgr->m_pClientShell)
		{
            pClientMgr->m_pClientShell->OnEvent(pClientMgr->m_pClientShell, LTEVENT_DISCONNECT, theError & ~(ERROR_DISCONNECT | ERROR_SHUTDOWN));
		}

		r_TermRender(pClientMgr, 2);

		dsi_OnClientShutdown(pClientMgr->m_ErrorString);

        return DE_ERROR;
	}
	else
	{
        return DE_OK;
	}
}


void CClientMgr::ForwardMessagesToScript()
{
    int i;

    if(m_pClientShell)
    {
        for(i=0; i < dsi_NumKeyDowns(); i++)
        {
            m_pClientShell->OnKeyDown(m_pClientShell, dsi_GetKeyDown(i), dsi_GetKeyDownRep(i));
        }

        for(i=0; i < dsi_NumKeyUps(); i++)
        {
            m_pClientShell->OnKeyUp(m_pClientShell, dsi_GetKeyUp(i));
        }

        dsi_ClearKeyDowns();
        dsi_ClearKeyUps();
    }
}


void CClientMgr::ForwardCommandChanges(int *pChanges, int nChanges)
{
	int i;

    if(m_pClientShell)
	{
        for(i=0; i < nChanges; i++)
		{
            if(m_Commands[m_iCurInputSlot][pChanges[i]])
		{
                m_pClientShell->OnCommandOn(m_pClientShell, pChanges[i]);
			}
			else
			{
                m_pClientShell->OnCommandOff(m_pClientShell, pChanges[i]);
			}
		}
	}
}


// 0x1f60..0x2340: UpdateFrameRate, shared textures, texture tagging -- not reconstructed yet.


void cm_AddToObjectMap(CClientMgr *pClientMgr, WORD id)
{
    DRecord *newMap;
    DDWORD newSize;

	// Make sure the object map is large enough.
    if(pClientMgr->m_ObjectMapSize <= id)
	{
		newSize = id + 100;
        newMap = (DRecord*)dalloc(sizeof(DRecord) * newSize);
        memset(newMap, 0, sizeof(DRecord) * newSize);

        memcpy(newMap, pClientMgr->m_ObjectMap, sizeof(DRecord) * pClientMgr->m_ObjectMapSize);
		dfree(pClientMgr->m_ObjectMap);
		pClientMgr->m_ObjectMap = newMap;
		pClientMgr->m_ObjectMapSize = newSize;
	}
}


void cm_ClearObjectMapEntry(CClientMgr *pClientMgr, WORD id)
{
    if(id < pClientMgr->m_ObjectMapSize)
	{
		pClientMgr->m_ObjectMap[id].m_nRecordType = 0;
        pClientMgr->m_ObjectMap[id].m_pRecordData = NULL;
	}
}


DObject* cm_FindObject(CClientMgr *pClientMgr, WORD id)
{
    if(id < pClientMgr->m_ObjectMapSize && pClientMgr->m_ObjectMap[id].m_nRecordType == RECORDTYPE_LTOBJECT)
        return (DObject*)pClientMgr->m_ObjectMap[id].m_pRecordData;

    return NULL;
}


DRecord* cm_FindRecord(CClientMgr *pClientMgr, WORD id)
{
    if(id < pClientMgr->m_ObjectMapSize)
		return &pClientMgr->m_ObjectMap[id];

    return NULL;
}


// 0x24b0.. cm_ScaleObject, ShowBadRadius, cm_RelocateObject, cm_UpdateModelDims, cm_MoveObject,
//   cm_RotateObject, cm_MoveAndRotateObject -- not reconstructed yet.
