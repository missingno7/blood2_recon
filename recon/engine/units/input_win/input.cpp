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
#include <ctype.h>
#include <stdlib.h>
#include "GoodLinkList.h"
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
// OURS: AVP2/LT1 callback state view; names and global identity remain hypotheses.
static BOOL g_bLookingForSpecial;
static unsigned long g_SpecialType;
static unsigned long g_nSpecialOffset;
static GUID g_SpecialGuid;
static BOOL g_bSpecialGuid;
static BOOL g_bFoundObject;
static DIDEVICEOBJECTINSTANCE g_DeviceEnumFindings;

static BOOL CALLBACK DeviceObjectEnumCallback( LPCDIDEVICEOBJECTINSTANCE pObj, LPVOID pvRef )
{
	if( g_bLookingForSpecial )
	{
		if( g_bSpecialGuid )
		{
			if( pObj->guidType == g_SpecialGuid )
			{
				// Make sure we have the right offset.
				if( g_nSpecialOffset != 0xFFFFFFFF)
				{
					if(pObj->dwOfs != g_nSpecialOffset )
					{
						return DIENUM_CONTINUE;
					}
				}

				g_bFoundObject = TRUE;
				memcpy( &g_DeviceEnumFindings, pObj, sizeof(DIDEVICEOBJECTINSTANCE) );
				return DIENUM_STOP;
			}
		}
		else if( g_SpecialType != 0xFFFFFFFF)
		{
			if(DIDFT_GETINSTANCE(pObj->dwType) == g_SpecialType )
			{
				g_bFoundObject = TRUE;
				memcpy( &g_DeviceEnumFindings, pObj, sizeof(DIDEVICEOBJECTINSTANCE) );
				return DIENUM_STOP;
			}
		}
		else if( g_nSpecialOffset != 0xFFFFFFFF)
		{
			if( pObj->dwOfs == g_nSpecialOffset )
			{
				g_bFoundObject = TRUE;
				memcpy( &g_DeviceEnumFindings, pObj, sizeof(DIDEVICEOBJECTINSTANCE) );
				return DIENUM_STOP;
			}
		}
	}
	else
	{
		if(stricmp( pObj->tszName, (const char*)pvRef ) == 0)
		{
			g_bFoundObject = TRUE;
			memcpy( &g_DeviceEnumFindings, pObj, sizeof(DIDEVICEOBJECTINSTANCE) );
			return DIENUM_STOP;
		}
	}

	return DIENUM_CONTINUE;
}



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
enum InputType { Input_PushButton=0, Input_ToggleButton=1, Input_AbsAxis=2, Input_RelAxis=3, Input_Pov=4 };
#define INPUTNAME_LEN 100
#define LTNULL 0
typedef unsigned long uint32;
#define MAX_OBJECT_BINDINGS 150
#define INPUT_BUFFER_SIZE 64
#define DIDEVTYPE_JOYSTICK 4
typedef int LTBOOL;
class CTriggerActionConsoleVar;
struct TriggerAction {
    float m_RangeLow, m_RangeHigh;
    char *m_pConsoleString;
    ActionDef *m_pAction;
    TriggerAction *m_pNext;
    CTriggerActionConsoleVar *m_pConsoleVar;
    TriggerAction() : m_pConsoleString(0), m_pAction(0), m_pNext(0), m_pConsoleVar(0) {}
};
struct DeviceDef;
struct TriggerObject : CGLLNode {
    char m_TriggerName[INPUTNAME_LEN];
    char m_RealName[INPUTNAME_LEN];
    unsigned long m_diType;
    GUID m_diGuid;
    InputType m_InputType;
    unsigned long m_StateIndex;
    float m_State, m_PrevState, m_BaseState;
    unsigned long m_dwUpdateTime, m_dwPrevUpdateTime, m_dwBaseUpdateTime;
    int m_bJustWentDown;
    float m_Scale;
    float m_fRangeScaleMin, m_fRangeScaleMax, m_fRangeScaleMultiplier, m_fRangeScaleOffset;
    float m_fRangeScaleMultiplierLo, m_fRangeScaleOffsetLo, m_fRangeScaleMultiplierHi, m_fRangeScaleOffsetHi;
    float m_fRangeScalePreCenterOffset, m_fRangeScalePreCenter;
    DeviceDef *m_pDevice;
    TriggerAction *m_pActionHead;
    float m_DataMin, m_DataMax;
    TriggerObject() {
        m_State = m_PrevState = m_BaseState = 0.0f;
        m_bJustWentDown = TRUE;
        m_dwUpdateTime = m_dwPrevUpdateTime = m_dwBaseUpdateTime = 0;
        m_Scale = 1.0f;
    }
    ~TriggerObject() {
        TriggerAction *pCur = m_pActionHead, *pNext;
        while (pCur) { pNext = pCur->m_pNext; delete pCur; pCur = pNext; }
    }
};
struct DeviceDef {
    LPDIRECTINPUTDEVICE m_pDevice;
    void *m_pSpecialName;
    unsigned long m_StateReadSize;
    char m_InstanceName[100];
    GUID m_InstanceGuid;
    unsigned long m_DeviceType;
    CGLinkedList<TriggerObject *> m_Triggers;
    TriggerObject *m_TriggerTable[MAX_OBJECT_BINDINGS];
    unsigned long m_bTracking;
    unsigned long m_bTrackingOnly;
    void *m_pTrackObjects;
    unsigned long m_nTrackObjects;
    unsigned long m_dwLastTime;
    unsigned long m_bSysMouse;
    DeviceDef *m_pNext;
    int IsJoystick() { return (unsigned char)m_DeviceType == DIDEVTYPE_JOYSTICK; }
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

// OURS: AVP2-derived LT1 trigger creation path; Blood II binary match remains the test.

TriggerObject* input_AddTrigger(DeviceDef *pDevice, const char *pTriggerName)
{
	HRESULT hResult;
	TriggerObject *pTrigger;
	int inputType;
	DIPROPRANGE dipr;
	LPDIRECTINPUTDEVICE pDIDevice;


	g_bLookingForSpecial = FALSE;

	// Setup for special types..
	if(pTriggerName[0] != 0 && pTriggerName[1] != 0)
	{
		if(pTriggerName[0] == '#' && pTriggerName[1] == '#')
		{
			g_bLookingForSpecial = TRUE;
			g_SpecialType = g_nSpecialOffset = 0xFFFFFFFF;
			g_bSpecialGuid = FALSE;

			if(stricmp(&pTriggerName[2], "x-axis") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_XAxis;
			}
			else if(stricmp(&pTriggerName[2], "y-axis") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_YAxis;
			}
			else if(stricmp(&pTriggerName[2], "z-axis") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_ZAxis;
			}
			else if(stricmp(&pTriggerName[2], "Button 0") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_Button;
				g_nSpecialOffset = DIMOFS_BUTTON0;
			}
			else if(stricmp(&pTriggerName[2], "Button 1") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_Button;
				g_nSpecialOffset = DIMOFS_BUTTON1;
			}
			else if(stricmp(&pTriggerName[2], "Button 2") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_Button;
				g_nSpecialOffset = DIMOFS_BUTTON2;
			}
			else if(stricmp(&pTriggerName[2], "Slider 0") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_Slider;
				g_nSpecialOffset = DIJOFS_SLIDER(0);
			}
			else if(stricmp(&pTriggerName[2], "Slider 1") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_Slider;
				g_nSpecialOffset = DIJOFS_SLIDER(1);
			}
			else if(stricmp(&pTriggerName[2], "POV 0") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_POV;
				g_nSpecialOffset = DIJOFS_POV(0);
			}
			else if(stricmp(&pTriggerName[2], "POV 1") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_POV;
				g_nSpecialOffset = DIJOFS_POV(1);
			}
			else if(stricmp(&pTriggerName[2], "POV 2") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_POV;
				g_nSpecialOffset = DIJOFS_POV(2);
			}
			else if(stricmp(&pTriggerName[2], "POV 3") == 0)
			{
				g_bSpecialGuid = TRUE;
				g_SpecialGuid = GUID_POV;
				g_nSpecialOffset = DIJOFS_POV(3);
			}
			else if(isalnum(pTriggerName[2]))
			{
				g_SpecialType = (uint32)atoi(&pTriggerName[2]);
			}
		}
	}

	// Enumerate objects on this device.
	g_bFoundObject = FALSE;
	hResult = pDevice->m_pDevice->EnumObjects( DeviceObjectEnumCallback, (void*)pTriggerName, DIDFT_ALL );
	if( hResult != DI_OK || !g_bFoundObject )
		return LTNULL;

	// Found an object with that name.  Make sure DirectEngine supports its type of input.
	if( g_DeviceEnumFindings.dwType & DIDFT_PSHBUTTON )
		inputType = Input_PushButton;
	else if( g_DeviceEnumFindings.dwType & DIDFT_TGLBUTTON )
		inputType = Input_ToggleButton;
	else if( g_DeviceEnumFindings.dwType & DIDFT_RELAXIS )
		inputType = Input_RelAxis;
	else if( g_DeviceEnumFindings.dwType & DIDFT_ABSAXIS )
		inputType = Input_AbsAxis;
	else if( g_DeviceEnumFindings.dwType & DIDFT_POV )
		inputType = Input_Pov;
	else
		return LTNULL;

	// Setup a TriggerObject for it.
	pTrigger = new TriggerObject;
	memset( pTrigger, 0, sizeof(TriggerObject) );

	pDevice->m_Triggers.AddHead(pTrigger);

	strncpy(pTrigger->m_RealName, pTriggerName, INPUTNAME_LEN);
	strncpy(pTrigger->m_TriggerName, g_DeviceEnumFindings.tszName, INPUTNAME_LEN);

	pTrigger->m_InputType = (InputType)inputType;
	memcpy( &pTrigger->m_diGuid, &g_DeviceEnumFindings.guidType, sizeof(GUID) );

	pTrigger->m_diType = g_DeviceEnumFindings.dwType;

	pTrigger->m_pDevice = pDevice;
	pTrigger->m_Scale = 1.0f;
	pTrigger->m_fRangeScaleMin = 0.0f;
	pTrigger->m_fRangeScaleMax = 0.0f;
	pTrigger->m_fRangeScaleMultiplier = 1.0f;
	pTrigger->m_fRangeScaleOffset = 0.0f;
	pTrigger->m_fRangeScaleMultiplierHi = 1.0f;
	pTrigger->m_fRangeScaleOffsetHi = 0.0f;
	pTrigger->m_fRangeScaleMultiplierLo = 1.0f;
	pTrigger->m_fRangeScaleOffsetLo = 0.0f;
	pTrigger->m_fRangeScalePreCenterOffset = 0.0f;
	pTrigger->m_fRangeScalePreCenter = 0.0f;

	// Get the trigger max range.
	pTrigger->m_DataMin = ( float )DIPROPRANGE_NOMIN;
	pTrigger->m_DataMax = ( float )DIPROPRANGE_NOMAX;
	pDIDevice = pDevice->m_pDevice;
	if (pDIDevice && ( inputType == Input_AbsAxis || inputType == Input_Pov ))
	{
		dipr.diph.dwSize = sizeof( DIPROPRANGE );
		dipr.diph.dwHeaderSize = sizeof( DIPROPHEADER );
		dipr.diph.dwObj = g_DeviceEnumFindings.dwType;
		dipr.diph.dwHow = DIPH_BYID;
		hResult = pDIDevice->GetProperty( DIPROP_RANGE, &dipr.diph );
		if( hResult == DI_OK )
		{
			pTrigger->m_DataMin = ( float )dipr.lMin;
			pTrigger->m_DataMax = ( float )dipr.lMax;
		}
	}

	return pTrigger;
}

// OURS: AVP2/LT1 SetupDeviceFormats hypothesis; field view is measured, body is under test.
int input_SetupDeviceFormats( DeviceDef *pDevice )
{
	DIOBJECTDATAFORMAT objectFormats[MAX_OBJECT_BINDINGS];
	DIDATAFORMAT format;
	DIPROPDWORD prop;
	TriggerObject *pTrigger;
	int iTrigger;
	HRESULT hResult;
	uint32 curOffset;
	uint32 dwStates[MAX_OBJECT_BINDINGS];
	LTBOOL bDuplicate;
	TriggerObject *ptr;
	GPOS pos, pos2;


	// Unacquire it.
	pDevice->m_pDevice->Unacquire();

	// Reset the TriggerTable
	memset( pDevice->m_TriggerTable, 0, sizeof(TriggerObject*) * MAX_OBJECT_BINDINGS );

	// Setup the object formats.
	memset( objectFormats, 0, sizeof(DIOBJECTDATAFORMAT)*MAX_OBJECT_BINDINGS );

	iTrigger = 0;
	curOffset = 0;

	for(pos=pDevice->m_Triggers; pos; )
	{
		pTrigger = pDevice->m_Triggers.GetNext(pos);

		if( iTrigger >= MAX_OBJECT_BINDINGS )
			break;

		// make sure we haven't already created on object data instance for this object
		bDuplicate = FALSE;
		for(pos2=pDevice->m_Triggers; pos2; )
		{
			ptr = pDevice->m_Triggers.GetNext(pos2);

			if( ptr == pTrigger )
				break;

			if(stricmp(ptr->m_TriggerName, pTrigger->m_TriggerName) == 0)
			{
				pTrigger->m_StateIndex = ptr->m_StateIndex;
				bDuplicate = TRUE;
				break;
			}
		}

		if( bDuplicate )
		{
			continue;
		}

		// create the object data instance
		objectFormats[iTrigger].pguid = &pTrigger->m_diGuid;
		objectFormats[iTrigger].dwOfs = curOffset;
		objectFormats[iTrigger].dwType = pTrigger->m_diType;
		pTrigger->m_StateIndex = iTrigger;

		// put the pointer to this trigger in the TriggerTable
		pDevice->m_TriggerTable[curOffset >> 2] = pTrigger;

		++iTrigger;
		curOffset += 4;
	}


	// Set format.
	memset( &format, 0, sizeof(format) );
	format.dwSize = sizeof(DIDATAFORMAT);
	format.dwObjSize = sizeof(DIOBJECTDATAFORMAT);
	format.rgodf = objectFormats;
	format.dwNumObjs = iTrigger;
	format.dwFlags = pDevice->IsJoystick() ? DIDF_ABSAXIS : DIDF_RELAXIS;
	format.dwDataSize = curOffset;

	hResult = pDevice->m_pDevice->SetDataFormat( &format );
	if( hResult != DI_OK )
		return FALSE;

	pDevice->m_StateReadSize = curOffset;

	// Set the device properties
	prop.diph.dwSize = sizeof (DIPROPDWORD);
	prop.diph.dwHeaderSize = sizeof (DIPROPHEADER);
	prop.diph.dwObj = 0;
	prop.diph.dwHow = DIPH_DEVICE;
	prop.dwData = INPUT_BUFFER_SIZE;

	hResult = pDevice->m_pDevice->SetProperty (DIPROP_BUFFERSIZE, &prop.diph);
	hResult = pDevice->m_pDevice->GetProperty (DIPROP_BUFFERSIZE, &prop.diph);
	if( prop.dwData == 0 )
	{
		return FALSE;
	}


	// Init some data in case we can't read the current state.
	for(pos=pDevice->m_Triggers; pos; )
	{
		pTrigger = pDevice->m_Triggers.GetNext(pos);

		if ((pTrigger->m_InputType == Input_RelAxis) || (pTrigger->m_InputType == Input_AbsAxis))
		{
			pTrigger->m_State = ((pTrigger->m_DataMax - pTrigger->m_DataMin) / 2.0f) + pTrigger->m_fRangeScalePreCenterOffset;
			pTrigger->m_PrevState = pTrigger->m_State;
			pTrigger->m_BaseState = pTrigger->m_PrevState;
		}
		else
		{
			pTrigger->m_State = 0.0f;
			pTrigger->m_PrevState = 0.0f;
			pTrigger->m_BaseState = 0.0f;
		}
	}


	// Re-acquire it.
	hResult = pDevice->m_pDevice->Acquire();
	if(hResult != DI_OK)
	{
		if(hResult == DIERR_OTHERAPPHASPRIO)
		{
			// Not a big deal, we just don't have focus.
			return TRUE;
		}
		else
		{
			// Some bad error..
			return FALSE;
		}
	}

	// Init the states of all the triggers for this device
	hResult = pDevice->m_pDevice->GetDeviceState( pDevice->m_StateReadSize, dwStates );
	if( hResult == DI_OK )
	{
		for(pos=pDevice->m_Triggers; pos; )
		{
			pTrigger = pDevice->m_Triggers.GetNext(pos);
			if ((pTrigger->m_InputType == Input_RelAxis) || (pTrigger->m_InputType == Input_AbsAxis))
			{
				pTrigger->m_State = (float)dwStates[pTrigger->m_StateIndex];
				pTrigger->m_PrevState = pTrigger->m_State;
				pTrigger->m_BaseState = pTrigger->m_State;
			}
			else
			{
				pTrigger->m_State = (float)dwStates[pTrigger->m_StateIndex];
				pTrigger->m_PrevState = pTrigger->m_State;
				pTrigger->m_BaseState = pTrigger->m_State;
			}
		}
	}

	return TRUE;
}

// OURS: AVP2/LT1 trigger list lookup hypothesis.
TriggerObject* input_FindTrigger(DeviceDef *pDef, const char *pName)
{
	TriggerObject *pCur;
	GPOS pos;

	// Look for it the normal way..
	for(pos=pDef->m_Triggers; pos; )
	{
		pCur = pDef->m_Triggers.GetNext(pos);

		if(stricmp(pCur->m_TriggerName, pName)==0 || stricmp(pCur->m_RealName, pName)==0)
			return pCur;
	}

	return LTNULL;
}
