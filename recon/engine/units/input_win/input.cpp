// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: input.cpp; LT1 directory and complete native contents are unconfirmed.
// Seed licence: unclear; Jupiter text is stored only as copy ranges.
// Names: input_Init and input_IsInitted follow a Jupiter naming hypothesis; native symbols are not recovered.
// OURS: input_Init's int return type is inferred from the verified full-EAX return bytes; the original declaration type remains uncertain.
// OURS: DeviceEnumCallback is declaration-only. Its target binding is supported by the callback address passed to DirectInput EnumDevices; native name and scope are uncertain.
// Verification: Client.exe input_Init EXACT_MATCH at 0x2c940 and input_IsInitted EXACT_MATCH at 0x2ca70. Server.dll does not compile this TU.
#include "input_lt1.h"
#include <new.h>
#include <string.h>
struct ActionDef {
    int m_ActionCode;
    char m_ActionName[32];
    ActionDef *m_pPrev;
    ActionDef *m_pNext;
    ActionDef() { m_pPrev = m_pNext = this; }
};
ActionDef g_ActionDefHead;
static LPDIRECTINPUT g_pDirectInput;
struct DeviceDef;
static DeviceDef *g_pDeviceHead;
static ConsoleState		*g_pInputConsoleState;
static HWND g_InputHWND;
// OURS: measured prefix only (+0/+4 cleared, +8 list link); native class name and full allocation size are unknown.
struct InputMgr {
    void *field0;
    void *field4;
    InputMgr *next;
    InputMgr *Term(unsigned long flags);
};
// OURS: head label bound to Client RVA 0x90670; native variable name unknown.
static InputMgr *g_pInputMgrHead;

// OURS: measured Blood II input-device view for the debug/device-list tail.
// Only these offsets are supported by the inspected Client.exe bodies: device +0,
// instance name +0x0c, device type +0x80, and next link +0x2fc. The native class
// name, intervening members, and complete layout are unknown.
struct DeviceObject;
struct DeviceDef {
    void *m_pDevice;
    void *m_pSpecialName;
    unsigned long m_StateReadSize;
    char m_InstanceName[100];
    unsigned char m_InstanceGuid[16];
    unsigned long m_DeviceType;
    unsigned char unknown_84_2e3[0x2e4 - 0x84];
    unsigned long m_bTracking;
    unsigned long m_bTrackingOnly;
    void *m_pTrackObjects;
    unsigned char unknown_2f0_2fb[0x2fc - 0x2f0];
    DeviceDef *m_pNext;
};
// OURS: method name; unlink/delete behavior is binary-guided, resembling a deleting destructor.
// Verified: Client.exe 0x2c8e0 /96 B strict; operator delete binds to 0x17bf0.
InputMgr *InputMgr::Term(unsigned long flags)
{
    field0 = 0;
    field4 = 0;
    if (g_pInputMgrHead == this) {
        g_pInputMgrHead = next;
    } else {
        InputMgr *pLink = g_pInputMgrHead;
        while (pLink) {
            InputMgr *pNext = pLink->next;
            if (pNext == this) {
                pNext = next;
                pLink->next = pNext;
                pLink = 0;
            } else {
                pLink = pNext;
							}
						}
					}
    if (flags & 1)
        ::operator delete(this);
    return this;
					}
void *dsi_GetInstanceHandle();
void *dsi_GetMainWindow();
extern BOOL CALLBACK DeviceEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID);
int input_Init(InputMgr *pMgr, ConsoleState *pState)
{
	HRESULT hResult;
	g_InputHWND = (HWND)dsi_GetMainWindow();
	g_pInputConsoleState = pState;
    hResult = DirectInputCreate((HINSTANCE)dsi_GetInstanceHandle(), 0x500, &g_pDirectInput, 0);
    if (hResult != DI_OK) {
        hResult = DirectInputCreate((HINSTANCE)dsi_GetInstanceHandle(), 0x300, &g_pDirectInput, 0);
        if (hResult != DI_OK)
            return 0;
	}
    g_pDirectInput->EnumDevices(0, DeviceEnumCallback, 0, DIEDFL_ATTACHEDONLY);
    return 1;
}
bool input_IsInitted(InputMgr *pMgr)
{
	return g_pDirectInput != 0;
}

// OURS: Jupiter-derived input_ListDevices body; callback declaration is a seed-guided
// binding hypothesis and remains declaration-only.
void dsi_PrintToConsole(char *format, ...);
static BOOL CALLBACK ListDevicesEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID);
void input_ListDevices(InputMgr *pMgr)
{
    if (!g_pDirectInput)
        dsi_PrintToConsole("Input not initialized");
    dsi_PrintToConsole("------------ Input devices ------------");
    g_pDirectInput->EnumDevices(0, ListDevicesEnumCallback, 0, 0);
}

// OURS: measured link-only object view; the next link is at +0xd0.
struct DeviceObject {
    unsigned char unknown_0_cc[0xd0];
    DeviceObject *m_pNext;
};

// OURS: name is a Jupiter/AVP2 family hypothesis. The source body is supported by
// the target's type-byte test, skip counter, list-link reads, and return shape.
DeviceDef *FindDeviceByTypeWithSkip(unsigned long nType, int nSkipNum)
{
    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        if ((unsigned char)pDevice->m_DeviceType == nType) {
            if (nSkipNum <= 0)
                return pDevice;
            --nSkipNum;
        }
        pDevice = pDevice->m_pNext;
    }
    return 0;
}

// OURS: Jupiter-derived name hypothesis; verified data offsets are limited to
// the list head, DeviceDef::m_InstanceName and DeviceDef::m_pNext.
void dsi_PrintToConsole(char *format, ...);
int input_ShowInputDevices()
{
    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        dsi_PrintToConsole("Device = %s", pDevice->m_InstanceName);
        pDevice = pDevice->m_pNext;
    }
    return true;
}

// OURS: Jupiter-derived body with the only observed member at +0xd0. The native
// DeviceObject declaration and the function's static/global linkage are uncertain.
void input_FreeDeviceObjects(DeviceObject *pObjectList)
{
    DeviceObject *pObject = pObjectList;
    while (pObject) {
        DeviceObject *pNext = pObject->m_pNext;
        delete pObject;
        pObject = pNext;
    }
}


// OURS: name follows the Jupiter input API; the measured DeviceDef fields are
// m_pDevice +0, tracking flags +0x2e4/+0x2e8, track storage +0x2ec, and link +0x2fc.
int input_SetupDeviceFormats(DeviceDef *pDevice);
int input_EndDeviceTrack()
{
    DeviceDef *pDef = g_pDeviceHead;
    while (pDef) {
        if (pDef->m_pDevice) {
            pDef->m_bTracking = 0;
            if (pDef->m_bTrackingOnly) {
                if (pDef->m_pDevice) {
                    ((LPDIRECTINPUTDEVICE)pDef->m_pDevice)->Unacquire();
                    ((LPDIRECTINPUTDEVICE)pDef->m_pDevice)->Release();
                    pDef->m_pDevice = 0;
                }
                pDef->m_bTrackingOnly = 0;
                if (pDef->m_pTrackObjects) {
                    delete [] pDef->m_pTrackObjects;
                    pDef->m_pTrackObjects = 0;
                }
            } else {
                input_SetupDeviceFormats(pDef);
            }
        }
        pDef = pDef->m_pNext;
    }
    return 1;
}

static char *GetDeviceObjectTypeString(LPCDIDEVICEOBJECTINSTANCE pObj)
{
    if (pObj->guidType == GUID_XAxis) return "X axis";
    else if (pObj->guidType == GUID_YAxis) return "Y axis";
    else if (pObj->guidType == GUID_ZAxis) return "Z axis";
    else if (pObj->guidType == GUID_RxAxis) return "X axis rotation";
    else if (pObj->guidType == GUID_RyAxis) return "Y axis rotation";
    else if (pObj->guidType == GUID_RzAxis) return "Z axis rotation";
    else if (pObj->guidType == GUID_Slider) return "slider";
    else if (pObj->guidType == GUID_Button) return "button";
    else if (pObj->guidType == GUID_Key) return "key";
    else if (pObj->guidType == GUID_POV) return "POV hat";
    else return "unknown";
}
static BOOL CALLBACK ListDeviceObjectsEnumCallback(LPCDIDEVICEOBJECTINSTANCE pObj, LPVOID pvRef)
{
    dsi_PrintToConsole("-    Object %s (type: %s)", pObj->tszName, GetDeviceObjectTypeString(pObj));
    return DIENUM_CONTINUE;
}
static BOOL CALLBACK ListDevicesEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID pvRef)
{
    HRESULT hResult;
    LPDIRECTINPUTDEVICE pDIDevice;
    hResult = g_pDirectInput->CreateDevice(pDevice->guidInstance, &pDIDevice, 0);
    if (hResult == DI_OK) {
        dsi_PrintToConsole("- Device %s", pDevice->tszInstanceName);
        hResult = pDIDevice->EnumObjects(ListDeviceObjectsEnumCallback, 0, DIDFT_ALL);
        pDIDevice->Release();
    } else {
        dsi_PrintToConsole("- Device %s (unable to create)", pDevice->tszInstanceName);
    }
    return DIENUM_CONTINUE;
}



// OURS: AVP2-guided buffer flush; device +0 and next +0x2fc independently measured.
int input_FlushInputBuffers(InputMgr *pMgr)
{
    int bSuccess = 1;
    DeviceDef *pDef = g_pDeviceHead;
    while (pDef) {
        if (pDef->m_pDevice) {
            unsigned long dwItems = INFINITE;
            HRESULT hResult = ((LPDIRECTINPUTDEVICE)pDef->m_pDevice)->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), 0, &dwItems, 0);
            if (hResult != DI_OK && hResult != DI_BUFFEROVERFLOW)
                bSuccess = false;
        }
        pDef = pDef->m_pNext;
    }
    return bSuccess;
}

// OURS: Jupiter/AVP2 family names and loop semantics; offsets and type-byte compare
// independently match the Blood II listing and device-tail bodies.
class CHelpers { public: static BOOL UpperStrcmp(const char *, const char *); };

DeviceDef *input_FindDeviceByType(unsigned long nType)
{
    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        if ((unsigned char)pDevice->m_DeviceType == nType)
            return pDevice;
        pDevice = pDevice->m_pNext;
    }
    return 0;
}

DeviceDef *input_FindDeviceByName(const char *pName)
{
    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        if (CHelpers::UpperStrcmp(pName, pDevice->m_InstanceName))
            return pDevice;
        pDevice = pDevice->m_pNext;
    }
    if (stricmp(pName, "##mouse") == 0) {
        pDevice = input_FindDeviceByType(2);
        if (pDevice)
            pDevice->m_pSpecialName = (void *)"##mouse";
        return pDevice;
    }
    if (stricmp(pName, "##keyboard") == 0) {
        pDevice = input_FindDeviceByType(3);
        if (pDevice)
            pDevice->m_pSpecialName = (void *)"##keyboard";
        return pDevice;
    }
    return 0;
}

// OURS: ActionDef offsets, circular sentinel, 100-code limit and 30-byte name
// copy are measured from Client.exe; body follows the AVP2/Jupiter family.
ActionDef *input_FindAction(const char *pActionName)
{
    ActionDef *pDef = g_ActionDefHead.m_pNext;
    while (pDef != &g_ActionDefHead) {
        if (CHelpers::UpperStrcmp(pActionName, pDef->m_ActionName))
            return pDef;
        pDef = pDef->m_pNext;
    }
    return 0;
}

void input_AddAction(InputMgr *pMgr, const char *pActionName, int code)
{
    ActionDef *pDef;
    if (code >= 100)
        return;
    pDef = input_FindAction(pActionName);
    if (pDef) {
        pDef->m_ActionCode = code;
        return;
    }
    pDef = new ActionDef;
    pDef->m_pPrev = g_ActionDefHead.m_pPrev;
    pDef->m_pNext = &g_ActionDefHead;
    pDef->m_pPrev->m_pNext = pDef->m_pNext->m_pPrev = pDef;
    strncpy(pDef->m_ActionName, pActionName, 30);
    pDef->m_ActionCode = code;
}
