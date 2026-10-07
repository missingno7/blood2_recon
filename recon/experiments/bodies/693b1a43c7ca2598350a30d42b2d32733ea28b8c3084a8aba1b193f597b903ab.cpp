// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: input.cpp; LT1 directory and complete native contents are unconfirmed.
// Seed licence: unclear; Jupiter text is stored only as copy ranges.
// Names: input_Init and input_IsInitted follow a Jupiter naming hypothesis; native symbols are not recovered.
// OURS: input_Init's int return type is inferred from the verified full-EAX return bytes; the original declaration type remains uncertain.
// OURS: DeviceEnumCallback is declaration-only. Its target binding is supported by the callback address passed to DirectInput EnumDevices; native name and scope are uncertain.
// Verification: Client.exe input_Init EXACT_MATCH at 0x2c940 and input_IsInitted EXACT_MATCH at 0x2ca70. Server.dll does not compile this TU.
#include "input_lt1.h"
#include <new.h>
static LPDIRECTINPUT g_pDirectInput;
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


// OURS: AVP2 identifies this Blood II body as input_ListDevices; target strings and call shape agree.
// Callback signature/name remain a Jupiter/AVP2 hypothesis; callback body is not reconstructed here.
void dsi_PrintToConsole(char *format, ...);
BOOL CALLBACK ListDevicesEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID);
void input_ListDevices(InputMgr *pMgr)
{
    if (!g_pDirectInput)
        dsi_PrintToConsole("Input not initialized");
    dsi_PrintToConsole("------------ Input devices ------------");
    g_pDirectInput->EnumDevices(0, ListDevicesEnumCallback, 0, 0);
}


// OURS: AVP2-guided object-list display callbacks; names follow the sibling source hypothesis.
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


// OURS: prefix members are not reconstructed; measured members are DirectInput device at +0 and link at +0x2fc.
struct DeviceDef {
    LPDIRECTINPUTDEVICE m_pDevice;
    char unknown_004_2fb[0x2f8];
    DeviceDef *m_pNext;
    bool IsEnabled() { return m_pDevice != 0; }
};
static DeviceDef *g_pDeviceHead;
bool input_FlushInputBuffers(InputMgr *pMgr)
{
    bool bSuccess = true;
    DeviceDef *pDef = g_pDeviceHead;
    while (pDef) {
        if (pDef->IsEnabled()) {
            unsigned long dwItems = INFINITE;
            HRESULT hResult = pDef->m_pDevice->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), 0, &dwItems, 0);
            if (hResult != DI_OK && hResult != DI_BUFFEROVERFLOW)
                bSuccess = false;
        }
        pDef = pDef->m_pNext;
    }
    return bSuccess;
}
