// B2.1 DirectDraw device-list population, RVA 0x35fc0..0x361ee.
// OURS: binary-decompiled control flow and field semantics. The D3DDeviceNode tag/layout is copied exactly from
// common_init.cpp (0xec bytes); g_DeviceList and d3d_FreeDeviceList remain owned by common_init.cpp. SDK 24.2a has
// a call-linked enumerator/callback cluster with the same observed record and fallback roles at different RVAs.
#include "r_slots.h"
#include <string.h>
#include <stddef.h>

// Same nominal record used by common_init.cpp and d3d_init.cpp; its node is allocated as 0xec bytes by the native
// callback. The embedded DLink stores the record pointer in m_pData.
struct D3DDeviceNode
{
    DLink   m_Link;
    int     m_bHardware;
    GUID    m_Guid;
    GUID    *m_pGuid;
    char    m_Name[100];
    char    m_Description[100];
};
typedef char D3DDeviceNode_size_is_0xec[(sizeof(D3DDeviceNode) == 0xec) ? 1 : -1];

typedef char OursDeviceGuidOffset[(offsetof(D3DDeviceNode,m_Guid)==0x10)?1:-1];
typedef char OursDeviceGuidPointerOffset[(offsetof(D3DDeviceNode,m_pGuid)==0x20)?1:-1];
typedef char OursDeviceNameOffset[(offsetof(D3DDeviceNode,m_Name)==0x24)?1:-1];
typedef char OursDeviceDescriptionOffset[(offsetof(D3DDeviceNode,m_Description)==0x88)?1:-1];
typedef char OursDeviceCapsSize[(sizeof(DDCAPS)==0x17c)?1:-1];

extern DLink g_DeviceList;                       // canonical provider: common_init.cpp
extern void d3d_FreeDeviceList();                // canonical provider: common_init.cpp

// DirectDrawEnumerateA callback. Native control returns DDENUMRET_OK even when creation, caps query or allocation
// fails, so one bad device does not stop enumeration.
static BOOL CALLBACK ours_DDDeviceCallbackA(GUID *pGuid, LPSTR pDescription, LPSTR pName, LPVOID pContext)
{
    LPDIRECTDRAW pDirectDraw;
    DDCAPS halCaps, helCaps;
    D3DDeviceNode *pDevice;
    DLink *pHead;

    (void)pContext;
    if(DirectDrawCreate(pGuid, &pDirectDraw, 0) != DD_OK)
        return DDENUMRET_OK;

    memset(&halCaps, 0, sizeof(halCaps));
    memset(&helCaps, 0, sizeof(helCaps));
    halCaps.dwSize = sizeof(halCaps);
    helCaps.dwSize = sizeof(helCaps);
    if(pDirectDraw->GetCaps(&halCaps, &helCaps) != DD_OK)
    {
        pDirectDraw->Release();
        return DDENUMRET_OK;
    }

    pDevice = (D3DDeviceNode*)dalloc(0xec);
    if(pDevice)
    {
        pDevice->m_Link.m_pData = pDevice;
        pDevice->m_bHardware = (halCaps.dwCaps & 1) != 0;
        if(pGuid)
        {
            pDevice->m_Guid = *pGuid;
            pDevice->m_pGuid = &pDevice->m_Guid;
        }
        else
        {
            pDevice->m_pGuid = 0;
        }
        strncpy(pDevice->m_Name, pName, sizeof(pDevice->m_Name));
        strncpy(pDevice->m_Description, pDescription, sizeof(pDevice->m_Description));

        pHead = &g_DeviceList;
        pDevice->m_Link.m_pPrev = pHead;
        pDevice->m_Link.m_pNext = pHead->m_pNext;
        pHead->m_pNext->m_pPrev = &pDevice->m_Link;
        pHead->m_pNext = &pDevice->m_Link;
    }

    pDirectDraw->Release();
    return DDENUMRET_OK;
}

typedef BOOL (CALLBACK *OURS_DDENUMCALLBACKEXA)(GUID *pGuid, LPSTR pDescription, LPSTR pName,
                                                LPVOID pContext, HMONITOR hMonitor);
typedef HRESULT (WINAPI *OURS_DDENUMERATEEXA)(OURS_DDENUMCALLBACKEXA pCallback, LPVOID pContext, DWORD flags);

// DirectDrawEnumerateExA has one additional HMONITOR argument. Native adapter 0x36130 drops it and forwards the
// first four arguments to the common callback; no monitor data affects the device node.
static BOOL CALLBACK ours_DDDeviceCallbackExA(GUID *pGuid, LPSTR pDescription, LPSTR pName,
                                               LPVOID pContext, HMONITOR hMonitor)
{
    (void)hMonitor;
    return ours_DDDeviceCallbackA(pGuid, pDescription, pName, pContext);
}

int d3d_EnumerateDevices()
{
    HMODULE hDdraw;
    OURS_DDENUMERATEEXA pEnumerateEx;
    HRESULT result;

    d3d_FreeDeviceList();
    hDdraw = GetModuleHandleA("DDRAW.DLL");
    if(hDdraw)
    {
        pEnumerateEx = (OURS_DDENUMERATEEXA)GetProcAddress(hDdraw, "DirectDrawEnumerateExA");
        if(pEnumerateEx)
        {
            result = pEnumerateEx(ours_DDDeviceCallbackExA, 0, 7);
            if(result == DD_OK)
                return 1;
            AddDebugMessage(1, "DirectDrawEnumerateExA failed, using DirectDrawEnumerate");
        }
        else
        {
            AddDebugMessage(1, "Unable to get DirectDrawEnumerateExA proc address, using DirectDrawEnumerate");
        }
    }
    else
    {
        AddDebugMessage(1, "Unable to get ddraw.dll module handle");
    }

    d3d_FreeDeviceList();
    result = DirectDrawEnumerateA(ours_DDDeviceCallbackA, 0);
    return result == DD_OK;
}
