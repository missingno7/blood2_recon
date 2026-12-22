// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (Jupiter/Engine/runtime/kernel/src/sys/win/input.cpp). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Microsoft 1997 All Rights Reserved
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: input.cpp; LT1 directory and complete native contents are unconfirmed.
// Seed: pinned AVP2-Reconstructed src/kernel/sys/win/input.cpp; back-evolved to LT1.
// Region recovery adds the absent binding, lifecycle, tracking and reading algorithms.
// Names: input_Init and input_IsInitted follow a Jupiter naming hypothesis; native symbols are not recovered.
// OURS: input_Init's int return type is inferred from the verified full-EAX return bytes; the original declaration type remains uncertain.
// OURS: callback identity follows seed ancestry and the target DirectInput EnumDevices pointer; native scope is uncertain.
// Client.exe: input_Init 0x2c940; input_IsInitted 0x2ca70.
#include "input_lt1.h"
#include "input_bindings.h"
#include <stdio.h>
#include <new.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "GoodLinkList.h"
#include "de_codes.h"
#include "lasm.h"
struct ActionDef {
    int m_ActionCode;
    char m_ActionName[32];
    ActionDef *m_pPrev;
    ActionDef *m_pNext;
    ActionDef() { m_pPrev = m_pNext = this; }
};
ActionDef g_ActionDefHead;
struct DeviceDef;
// OURS: AVP2/LT1 callback state view; names and global identity remain hypotheses.
static unsigned long g_nSpecialOffset;
static GUID g_SpecialGuid;


// OURS: measured 0x0c-byte console-variable node; the native class spelling is unknown.
struct TriggerAction;
// concommand.h owns DECommandVar_t. Importing it in this DirectInput unit
// exposes conflicting prerequisites and declarations from the console interface.
struct DECommandVar_t { char m_Buffer[16]; char *pVarName,*pStringVal; float floatVal; void *hElement; unsigned long m_VarFlags; };
DECommandVar_t *cc_FindConsoleVar(ConsoleState_t*,char*);
void cc_SetConsoleVariable(ConsoleState_t*,char*,char*);
void cc_HandleCommand(ConsoleState_t*,char*);
// Class, member and list names: LithTech Jupiter input.cpp (deleting destructor 0x2c8e0, list head 0x90670).
class CTriggerActionConsoleVar {
public:
    TriggerAction *m_pTriggerAction;
    DECommandVar_t *m_pCommandVar;
    CTriggerActionConsoleVar *m_pNext;
    ~CTriggerActionConsoleVar();
    CTriggerActionConsoleVar() { m_pTriggerAction=0; m_pCommandVar=0; }
    char *GetCommandName();
    void InitCommandVar();
    void SetFloat(float);
    float GetFloat();
};

// OURS: measured Blood II input-device view for the debug/device-list tail.
// DeviceDef: the recovered region supports the 0x300-byte LT1 layout below.
// Trigger state names are OURS; native
// spellings remain uncertain. State fields are constrained by Client oracle accesses.
struct DeviceObject;
enum InputType { Input_PushButton=0, Input_ToggleButton=1, Input_AbsAxis=2, Input_RelAxis=3, Input_Pov=4 };
#define INPUTNAME_LEN 100
#define LTNULL 0
#define MAX_OBJECT_BINDINGS 150
#define INPUT_BUFFER_SIZE 64
#define DIDEVTYPE_JOYSTICK 4
struct TriggerAction {
    float m_RangeLow, m_RangeHigh;
    char *m_pConsoleString;
    ActionDef *m_pAction;
    TriggerAction *m_pNext;
    CTriggerActionConsoleVar *m_pConsoleVar;
    TriggerAction() : m_pConsoleString(0), m_pAction(0), m_pNext(0), m_pConsoleVar(0) {}
    ~TriggerAction() { if(m_pConsoleString) delete m_pConsoleString;
      if(m_pConsoleVar) { delete m_pConsoleVar; m_pConsoleVar=0; } }
};
struct DeviceDef;
struct TriggerObject : CGLLNode {
    char m_TriggerName[INPUTNAME_LEN];
    char m_RealName[INPUTNAME_LEN];
    unsigned long m_diType;
    GUID m_diGuid;
    InputType m_InputType;
    unsigned long m_StateIndex;
    long m_State;
    int m_bJustWentDown, m_bRateInitialized;
    long m_LastSample;
    unsigned long m_LastSampleTime, m_AccumulatedTime;
    float m_Rate;
    float m_Scale;
    float m_fRangeScaleMin, m_fRangeScaleMax, m_fRangeScaleMultiplier, m_fRangeScaleOffset;
    float m_fRangeScaleMultiplierLo, m_fRangeScaleOffsetLo, m_fRangeScaleMultiplierHi, m_fRangeScaleOffsetHi;
    float m_fRangeScalePreCenterOffset, m_fRangeScalePreCenter;
    DeviceDef *m_pDevice;
    TriggerAction *m_pActionHead;
    float m_DataMin, m_DataMax;
    TriggerObject() { m_State=0; m_bJustWentDown=TRUE; }
    ~TriggerObject() {
        TriggerAction *pCur = m_pActionHead, *pNext;
        while (pCur) { pNext = pCur->m_pNext; delete pCur; pCur = pNext; }
    }
};
struct TrackObjectInfo { GUID guidType; unsigned long dwOfs,dwType; char tszName[MAX_PATH]; };
struct DeviceDef {
    LPDIRECTINPUTDEVICE2 m_pDevice;
    char *m_pSpecialName;
    unsigned long m_StateReadSize;
    char m_InstanceName[100];
    GUID m_InstanceGuid;
    unsigned long m_DeviceType;
    CGLinkedList<TriggerObject *> m_Triggers;
    TriggerObject *m_TriggerTable[MAX_OBJECT_BINDINGS];
    unsigned long m_bTracking;
    unsigned long m_bTrackingOnly;
    TrackObjectInfo *m_pTrackObjects;
    unsigned long m_nTrackObjects;
    unsigned long m_dwLastTime;
    unsigned long m_bSysMouse;
    DeviceDef *m_pNext;
    DeviceDef() { m_pDevice=0; m_bTrackingOnly=m_bTracking=FALSE;
      m_dwLastTime=GetTickCount(); m_bSysMouse=FALSE; m_pTrackObjects=0; m_nTrackObjects=0; }
    ~DeviceDef() { GPOS pos; for(pos=m_Triggers;pos;) delete m_Triggers.GetNext(pos); m_Triggers.RemoveAll(); }
    int IsEnabled() {return !!m_pDevice;}
    int IsJoystick() { return (unsigned char)m_DeviceType == DIDEVTYPE_JOYSTICK; }
};

void *dsi_GetInstanceHandle();
void *dsi_GetMainWindow();
static BOOL CALLBACK DeviceEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID);

// OURS: Jupiter-derived input_ListDevices body; callback declaration is a seed-guided
// binding hypothesis; its body is recovered below.
void dsi_PrintToConsole(char *format, ...);
static BOOL CALLBACK ListDevicesEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID);

// OURS: measured link-only object view; the next link is at +0xd0.
struct DeviceObject {
    unsigned long m_DeviceType; char m_DeviceName[128];
    unsigned long m_ObjectType; char m_ObjectName[64]; float m_RangeLow,m_RangeHigh;
    DeviceObject *m_pNext;
};

// OURS: Jupiter-derived name hypothesis; verified data offsets are limited to
// the list head, DeviceDef::m_InstanceName and DeviceDef::m_pNext.
void dsi_PrintToConsole(char *format, ...);

// OURS: name follows the Jupiter input API; the measured DeviceDef fields are
// m_pDevice +0, tracking flags +0x2e4/+0x2e8, track storage +0x2ec, and link +0x2fc.
static int input_SetupDeviceFormats(DeviceDef *pDevice);

// OURS: Jupiter/AVP2 family names and loop semantics; offsets and type-byte compare
// independently match the Blood II listing and device-tail bodies.
class CHelpers { public: static BOOL UpperStrcmp(const char *, const char *); };

// OURS: AVP2-derived LT1 trigger creation path; Blood II binary match remains the test.

// Released LT1 API records from basedefs_de.h, reproduced locally to retain the
// accepted OURS DeviceObject tag. Field spelling is released source; comments ours.
// basedefs_de.h defines GameAction_t and DeviceBinding_t. Using all the released
// input declarations changes three exact input functions.
typedef struct GameAction_t { int nActionCode; char strActionName[30]; float nRangeLow,nRangeHigh; struct GameAction_t* pNext; } GameAction;
typedef struct DeviceBinding_t { char strDeviceName[100],strTriggerName[100]; float nScale,nRangeScaleMin,nRangeScaleMax,nRangeScalePreCenterOffset; struct GameAction_t* pActionHead; struct DeviceBinding_t* pNext; } DeviceBinding;
typedef struct DeviceInput_t { unsigned long m_DeviceType; char m_DeviceName[128]; unsigned long m_ControlType; char m_ControlName[64]; unsigned long m_InputValue; } DeviceInput;
#define MAX_INPUT_BUFFER_SIZE 32
#define DEVICETYPE_KEYBOARD 1
#define DEVICETYPE_MOUSE 2
#define DEVICETYPE_JOYSTICK 4
#define DEVICETYPE_UNKNOWN 8
#define CONTROLTYPE_UNKNOWN 0
#define CONTROLTYPE_XAXIS 1
#define CONTROLTYPE_YAXIS 2
#define CONTROLTYPE_ZAXIS 3
#define CONTROLTYPE_RXAXIS 4
#define CONTROLTYPE_RYAXIS 5
#define CONTROLTYPE_RZAXIS 6
#define CONTROLTYPE_SLIDER 7
#define CONTROLTYPE_BUTTON 8
#define CONTROLTYPE_KEY 9
#define CONTROLTYPE_POV 10
#define MAX_ACTIONNAME_LEN 30
#define LTCLAMP(v,lo,hi) ((v)<(lo)?(lo):((v)>(hi)?(hi):(v)))
#define LTLERP(a,b,t) ((a)+((b)-(a))*(t))
#define SAFE_STRCPY(d,s) {strncpy(d,s,sizeof(d)-1); (d)[sizeof(d)-1]=0;}
extern int g_DebugLevel;
// CV names follow seed ancestry; InputRate DWORD identity at 0x90290 remains provisional.
extern long g_CV_InputRate,g_CV_JoystickDisable,g_CV_InputDebug;
struct CJoystickEffect { char m_EffectName[256]; LPDIRECTINPUTEFFECT m_pEffect; CJoystickEffect *m_pNext; };
static TriggerObject g_TriggerHead;
static unsigned long g_SpecialType = 0;
static BOOL g_bFoundObject = FALSE;
static BOOL g_bLookingForSpecial = FALSE;
static BOOL g_bSpecialGuid = FALSE;
static DIDEVICEOBJECTINSTANCE g_DeviceEnumFindings = {0};
static ConsoleState		*g_pInputConsoleState = 0;
static CTriggerActionConsoleVar *g_lstTriggerActionConsoleVariables = NULL;
static HWND g_InputHWND = NULL;
static LPDIRECTINPUT g_pDirectInput = NULL;
static DeviceDef *g_pDeviceHead = NULL;
static CJoystickEffect *g_pJoystickEffects = NULL;
static DeviceDef *g_pCurrentEnumDevice = NULL;
int input_EnableDevice(InputMgr_t*,char*);
static int input_ClearInput();
void input_Term(InputMgr_t*);
int input_ClearBindings(InputMgr_t*,char*,char*);
int input_AddBinding(InputMgr_t*,char*,char*,char*,float,float);
int input_ScaleTrigger(InputMgr_t*,char*,char*,float,float,float,float);
void input_ReadInput(InputMgr_t*,unsigned char*,float[3]);
static DeviceBinding *input_GetDeviceBindings(unsigned long);
static void input_FreeDeviceBindings(DeviceBinding*);
static int input_StartDeviceTrack(InputMgr_t*,unsigned long,unsigned long);
static int input_TrackDevice(DeviceInput*,unsigned long*);
static DeviceObject *input_GetDeviceObjects(unsigned long);
static int input_GetDeviceName(unsigned long,char*,unsigned long);
static int input_IsDeviceEnabled(char*);
static int input_ShowDeviceObjects(char*);

// OURS: AVP2/LT1 input functions back-evolved against Blood II Client.exe.
// Seed-derived names and algorithm family are hypotheses; the Blood II listings
// support the listed field accesses and control flow. DeviceDef, DeviceObject,
// TrackObjectInfo, DeviceBinding, GameAction and DeviceInput layouts are supplied
// by the input TU owner; see the handoff for measured offsets and remaining ABI notes.

BOOL input_EnableDevice(InputMgr_t *pMgr, char *pDeviceName);

// Reconstructed Blood II input-device bindings.
// Seed ancestry: AVP2-Reconstructed kernel/sys/win/input.cpp, adapted to the existing LT1 views.
// DirectInputDevice2 QueryInterface and Poll are supported by Client.exe oracle calls.


// OURS: ActionDef offsets, circular sentinel, 100-code limit and 30-byte name
// copy are measured from Client.exe; body follows the AVP2/Jupiter family.
static ActionDef *input_FindAction(const char *pActionName)
{
    ActionDef *pDef = g_ActionDefHead.m_pNext;
    while (pDef != &g_ActionDefHead) {
        if (CHelpers::UpperStrcmp(pActionName, pDef->m_ActionName))
            return pDef;
        pDef = pDef->m_pNext;
    }
    return 0;
}

static DeviceDef *input_FindDeviceByType(unsigned long nType)
{
    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        if ((unsigned char)pDevice->m_DeviceType == nType)
            return pDevice;
        pDevice = pDevice->m_pNext;
    }
    return 0;
}

// OURS: name is a Jupiter/AVP2 family hypothesis. The source body is supported by
// the target's type-byte test, skip counter, list-link reads, and return shape.
static DeviceDef *FindDeviceByTypeWithSkip(unsigned long nType, int nSkipNum)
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

static DeviceDef *input_FindDeviceByName(const char *pName)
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
            pDevice->m_pSpecialName = (char *)"##mouse";
        return pDevice;
    }
    if (stricmp(pName, "##keyboard") == 0) {
        pDevice = input_FindDeviceByType(3);
        if (pDevice)
            pDevice->m_pSpecialName = (char *)"##keyboard";
        return pDevice;
    }
    return 0;
}

// OURS: AVP2/LT1 trigger list lookup hypothesis.
static TriggerObject* input_FindTrigger(DeviceDef *pDef, const char *pName)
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

static TriggerObject* input_AddTrigger(DeviceDef *pDevice, const char *pTriggerName)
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
				g_SpecialType = (unsigned long)atoi(&pTriggerName[2]);
			}
		}
	}

	// Enumerate objects on this device.
	g_bFoundObject = FALSE;
	hResult = pDevice->m_pDevice->EnumObjects( DeviceObjectEnumCallback, (void*)pTriggerName, DIDFT_ALL );
	if( hResult != DI_OK || !g_bFoundObject )
		return LTNULL;

	// OURS: the shipping type dispatch and Jupiter descendant preserve -1 for unsupported objects.
	inputType = -1;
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
	if (inputType == -1)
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
// OURS: Blood II Client.exe setup path, back-evolved from the AVP2/LT1 body.
// The format/property prefix follows that seed. The state tail follows the
// target listings and corrected TriggerObject field map supplied by the lead.
// Client data constants: 0x47fa3c = 0.5f; 0x47fa08 = 0.0001f.
// OURS (Client.exe 0x2d9b0 native evidence, byte-exact): the rate-init stores follow the
// if/else join, the else branch stores LastSample before State, and the scale uses a
// float (not double) constant in both sample conversions.
static int input_SetupDeviceFormats(DeviceDef *pDevice)
{
    DIOBJECTDATAFORMAT objectFormats[MAX_OBJECT_BINDINGS];
    DIDATAFORMAT format;
    DIPROPDWORD prop;
    TriggerObject *pTrigger;
    int iTrigger;
    HRESULT hResult;
    unsigned long curOffset;
    unsigned long dwStates[MAX_OBJECT_BINDINGS];
    BOOL bDuplicate;
    TriggerObject *ptr;
    GPOS pos, pos2;

    pDevice->m_pDevice->Unacquire();
    memset(pDevice->m_TriggerTable, 0,
           sizeof(TriggerObject *) * MAX_OBJECT_BINDINGS);
    memset(objectFormats, 0,
           sizeof(DIOBJECTDATAFORMAT) * MAX_OBJECT_BINDINGS);

    iTrigger = 0;
    curOffset = 0;
    for (pos = pDevice->m_Triggers; pos; ) {
        pTrigger = pDevice->m_Triggers.GetNext(pos);
        if (iTrigger >= MAX_OBJECT_BINDINGS)
            break;

        bDuplicate = FALSE;
        for (pos2 = pDevice->m_Triggers; pos2; ) {
            ptr = pDevice->m_Triggers.GetNext(pos2);
            if (ptr == pTrigger)
                break;
            if (stricmp(ptr->m_TriggerName, pTrigger->m_TriggerName) == 0) {
                pTrigger->m_StateIndex = ptr->m_StateIndex;
                bDuplicate = TRUE;
                break;
            }
        }
        if (bDuplicate)
            continue;

        objectFormats[iTrigger].pguid = &pTrigger->m_diGuid;
        objectFormats[iTrigger].dwOfs = curOffset;
        objectFormats[iTrigger].dwType = pTrigger->m_diType;
        pTrigger->m_StateIndex = iTrigger;
        pDevice->m_TriggerTable[curOffset >> 2] = pTrigger;
        ++iTrigger;
        curOffset += 4;
    }

    memset(&format, 0, sizeof(format));
    format.dwSize = sizeof(DIDATAFORMAT);
    format.dwObjSize = sizeof(DIOBJECTDATAFORMAT);
    format.rgodf = objectFormats;
    format.dwNumObjs = iTrigger;
    format.dwFlags = pDevice->IsJoystick() ? DIDF_ABSAXIS : DIDF_RELAXIS;
    format.dwDataSize = curOffset;
    hResult = pDevice->m_pDevice->SetDataFormat(&format);
    if (hResult != DI_OK)
        return FALSE;

    pDevice->m_StateReadSize = curOffset;
    prop.diph.dwSize = sizeof(DIPROPDWORD);
    prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    prop.diph.dwObj = 0;
    prop.diph.dwHow = DIPH_DEVICE;
    prop.dwData = INPUT_BUFFER_SIZE;
    hResult = pDevice->m_pDevice->SetProperty(DIPROP_BUFFERSIZE, &prop.diph);
    hResult = pDevice->m_pDevice->GetProperty(DIPROP_BUFFERSIZE, &prop.diph);
    if (prop.dwData == 0)
        return FALSE;

    // Seed the fixed-point state and the rate sampler before Acquire.
    for (pos = pDevice->m_Triggers; pos; ) {
        pTrigger = pDevice->m_Triggers.GetNext(pos);
        if (pTrigger->m_InputType == Input_RelAxis ||
            pTrigger->m_InputType == Input_AbsAxis) {
            int nPreCenterOffset = (int)pTrigger->m_fRangeScalePreCenterOffset;
            int nInitialSample = (int)(((pTrigger->m_DataMax - pTrigger->m_DataMin) * 0.5f) +
                                       nPreCenterOffset);
            pTrigger->m_State = (int)((unsigned long)nInitialSample * 10000);
            pTrigger->m_LastSample = (int)((unsigned long)pTrigger->m_State * 0.0001f);
        } else {
            pTrigger->m_State = pTrigger->m_LastSample = 0;
        }
        pTrigger->m_bRateInitialized = FALSE;
        pTrigger->m_AccumulatedTime = 0;
    }

    hResult = pDevice->m_pDevice->Acquire();
    if (hResult != DI_OK) {
        if (hResult == DIERR_OTHERAPPHASPRIO)
            return TRUE;
        return FALSE;
    }

    hResult = pDevice->m_pDevice->GetDeviceState(pDevice->m_StateReadSize, dwStates);
    if (hResult == DI_OK) {
        for (pos = pDevice->m_Triggers; pos; ) {
            pTrigger = pDevice->m_Triggers.GetNext(pos);
            if (pTrigger->m_InputType == Input_RelAxis ||
                pTrigger->m_InputType == Input_AbsAxis) {
                pTrigger->m_State = (int)(dwStates[pTrigger->m_StateIndex] * 10000);
                pTrigger->m_LastSample =
                    (int)((unsigned long)pTrigger->m_State * 0.0001f);
            } else {
                pTrigger->m_State = (int)dwStates[pTrigger->m_StateIndex];
                pTrigger->m_LastSample = pTrigger->m_State;
            }
        }
    }
    return TRUE;
}

BOOL CALLBACK DeviceEnumCallback(LPCDIDEVICEINSTANCE pDevice, LPVOID pvRef)
{
	DeviceDef *pDef;

	pDef = new DeviceDef;
	memset(pDef, 0, sizeof(DeviceDef));
	strncpy(pDef->m_InstanceName, pDevice->tszInstanceName, INPUTNAME_LEN);
	memcpy(&pDef->m_InstanceGuid, &pDevice->guidInstance, sizeof(GUID));
	pDef->m_DeviceType = pDevice->dwDevType;
	

	pDef->m_pNext = g_pDeviceHead;
	g_pDeviceHead = pDef;

	return DIENUM_CONTINUE;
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

// Lifetime source: Jupiter input.cpp.
// Native ClearBindings and AddBinding inline this unlink before deallocating the CV node.
inline CTriggerActionConsoleVar::~CTriggerActionConsoleVar()
{
    m_pTriggerAction = 0;
    m_pCommandVar = 0;
    if (g_lstTriggerActionConsoleVariables == this) {
        g_lstTriggerActionConsoleVariables = m_pNext;
    } else {
        CTriggerActionConsoleVar *pLink = g_lstTriggerActionConsoleVariables;
        while (pLink != 0) {
            if (pLink->m_pNext == this) {
                pLink->m_pNext = m_pNext;
                pLink = 0;
            } else {
                pLink = pLink->m_pNext;
            }
        }
    }
}

// Accessors: Jupiter input.cpp.
inline char *CTriggerActionConsoleVar::GetCommandName() {
 if (m_pTriggerAction == LTNULL) return LTNULL;
 return m_pTriggerAction->m_pAction->m_ActionName;
}

inline void CTriggerActionConsoleVar::InitCommandVar() {m_pCommandVar=cc_FindConsoleVar((ConsoleState_t*)g_pInputConsoleState,GetCommandName());}

// OURS: null-first like GetCommandName; Client.exe 0x2cf10 inlines it with the null case as the fall-through
// (fldz, jmp) and the node load after it at all three console-variable sites of input_ReadInput.
inline float CTriggerActionConsoleVar::GetFloat() {
 if (m_pCommandVar == LTNULL) return 0.0f;
 return m_pCommandVar->floatVal;
}

inline void CTriggerActionConsoleVar::SetFloat(float val) {
 char text[100]; if(m_pTriggerAction) { _snprintf(text,sizeof(text),"%f",val); text[99]=0;
 cc_SetConsoleVariable((ConsoleState_t*)g_pInputConsoleState,GetCommandName(),text); }
}

// Source-guided LT1 recovery; donor algorithm constrained by this region oracle.
void input_Term(InputMgr_t *pMgr)
{
	DeviceDef		*pDef, *pNext;
	ActionDef		*pCurAction, *pNextAction;

	g_pInputConsoleState = LTNULL;

	// Clear the device defs.
	pDef = g_pDeviceHead;
	while( pDef )
	{
		pNext = pDef->m_pNext;

		if( pDef->m_pDevice )
		{
			pDef->m_pDevice->Unacquire();
			pDef->m_pDevice->Release();
		}

		delete pDef;

		pDef = pNext;
	}
	g_pDeviceHead = LTNULL;

	// clear the effects
	CJoystickEffect* pEffect = g_pJoystickEffects;
	CJoystickEffect* pPrev = LTNULL;
	while (pEffect)
	{
		if (pEffect->m_pEffect)
		{
			pEffect->m_pEffect->Unload();
			pEffect->m_pEffect->Release();
		}
		pEffect->m_pEffect = LTNULL;
		pPrev = pEffect;
		pEffect = pEffect->m_pNext;
		delete pPrev;
	}
	g_pJoystickEffects = LTNULL;


	// Free DirectInput stuff.
	if( g_pDirectInput )
	{
		g_pDirectInput->Release();
		g_pDirectInput = LTNULL;
	}


	// Free all action defs.
	pCurAction = g_ActionDefHead.m_pNext;
	while(pCurAction != &g_ActionDefHead)
	{
		pNextAction = pCurAction->m_pNext;
		delete pCurAction;
		pCurAction = pNextAction;
	}

	g_ActionDefHead.m_pPrev = g_ActionDefHead.m_pNext = &g_ActionDefHead;
}

int input_Init(InputMgr_t *pMgr, ConsoleState *pState)
{
	HRESULT hResult;
	g_InputHWND = (HWND)dsi_GetMainWindow();
	g_pInputConsoleState = pState;
    hResult = DirectInputCreate((HINSTANCE)dsi_GetInstanceHandle(), DIRECTINPUT_VERSION, &g_pDirectInput, 0);
    if (hResult != DI_OK) {
        hResult = DirectInputCreate((HINSTANCE)dsi_GetInstanceHandle(), 0x300, &g_pDirectInput, 0);
        if (hResult != DI_OK)
            return 0;
	}
    g_pDirectInput->EnumDevices(0, DeviceEnumCallback, 0, DIEDFL_ATTACHEDONLY);
    return 1;
}

BOOL input_IsInitted(InputMgr_t *pMgr)
{
	return g_pDirectInput != 0;
}

void input_ListDevices(InputMgr_t *pMgr)
{
    if (!g_pDirectInput)
        dsi_PrintToConsole("Input not initialized");
    dsi_PrintToConsole("------------ Input devices ------------");
    g_pDirectInput->EnumDevices(0, ListDevicesEnumCallback, 0, 0);
}

// OURS: recovered 24-slot interface at Client.exe 0x488430; names follow
// the AVP2 InputMgr table.
long input_PlayJoystickEffect(InputMgr_t *pMgr,char *name,float x,float y)
{
    return DI_OK; // Seed no-op; retail table points to folded return-zero code.
}

// OURS: input_EnableDevice follows the AVP2 seed control flow (GUID copy, mouse/keyboard
// special names, CreateDevice/QueryInterface/SetCooperativeLevel/SetDataFormat/Acquire); each
// failure is a separate inline return FALSE as in the Client.exe listing (no shared Failed label).
BOOL input_EnableDevice(InputMgr_t *pMgr, char *pDeviceName)
{
	DeviceDef *pDevice;
	HRESULT hResult;
	DIDATAFORMAT format;
	GUID theGuid;
	LPDIRECTINPUTDEVICE pDIDevice;

	if(!input_IsInitted(pMgr))
		return FALSE;

	pDevice = input_FindDeviceByName(pDeviceName);
	if(!pDevice)
		return FALSE;

	if(!pDevice->m_pDevice)
	{
		theGuid = pDevice->m_InstanceGuid;
		pDevice->m_bSysMouse = FALSE;
		if(stricmp(pDeviceName, "##mouse") == 0)
		{
			pDevice->m_bSysMouse = TRUE;
			theGuid = GUID_SysMouse;
		}
		else if(stricmp(pDeviceName, "##keyboard") == 0)
		{
			theGuid = GUID_SysKeyboard;
		}

		hResult = g_pDirectInput->CreateDevice(theGuid, &pDIDevice, LTNULL);
		if(hResult != DI_OK)
			return FALSE;

		hResult = pDIDevice->QueryInterface(IID_IDirectInputDevice2, (void**)&pDevice->m_pDevice);
		if(hResult != DI_OK)
		{
			pDIDevice->Release();
			return FALSE;
		}

		if(pDevice->IsJoystick())
			hResult = pDevice->m_pDevice->SetCooperativeLevel(g_InputHWND, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
		else
			hResult = pDevice->m_pDevice->SetCooperativeLevel(g_InputHWND, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);

		if(hResult != DI_OK)
		{
			pDevice->m_pDevice->Release();
			pDevice->m_pDevice = LTNULL;
			return FALSE;
		}

		memset(&format, 0, sizeof(format));
		format.dwSize = sizeof(DIDATAFORMAT);
		format.dwObjSize = sizeof(DIOBJECTDATAFORMAT);
		format.dwFlags = DIDF_RELAXIS;

		if(pDevice->IsJoystick())
			hResult = pDevice->m_pDevice->SetDataFormat(&c_dfDIJoystick);
		else
			hResult = pDevice->m_pDevice->SetDataFormat(&format);

		if(hResult != DI_OK)
		{
			pDevice->m_pDevice->Release();
			pDevice->m_pDevice = LTNULL;
			return FALSE;
		}

		// Client.exe ignores Acquire's result at this point.
		pDevice->m_pDevice->Acquire();
	}

	return TRUE;
}

// ReadInput recovery from Client.exe 0x2cf10.
// The target uses integer fixed-point state (scale 10000) and a per-trigger
// elapsed-time rate accumulator; the AVP2 three-sample float average is not used.
void input_ReadInput(InputMgr_t *pMgr, unsigned char *pActionsOn, float axisOffsets[3])
{
	DeviceDef *pDevice;
	TriggerObject *pTrigger;
	TriggerAction *pAction;
	DIDEVICEOBJECTDATA data[INPUT_BUFFER_SIZE];
	HRESULT hResult;
	unsigned long i;
	unsigned long nEvents;
	int actionCode;
	float addAmt;
	unsigned long dwTickCount;
	unsigned long dwFrameDelta;
	unsigned long nEventDelta;
	unsigned long nMinimumSampleInterval;
	unsigned long nAppliedTime;
	long nSample;
	long nSampleDelta;
	long nFixedDelta;
	GPOS pos;
	CTriggerActionConsoleVar *pTrigConVar;

	// OURS: chained assignment; the image stores [2], [1], [0] in that order.
	axisOffsets[0] = axisOffsets[1] = axisOffsets[2] = 0.0f;

	pTrigConVar = g_lstTriggerActionConsoleVariables;
	while (pTrigConVar != LTNULL) {
		pTrigConVar->SetFloat(0.0f);
		pTrigConVar->InitCommandVar();
		pTrigConVar = pTrigConVar->m_pNext;
	}

	dwTickCount = GetTickCount();
	pDevice = g_pDeviceHead;
	while (pDevice != LTNULL) {
		while (pDevice->m_pDevice != LTNULL) {
			// OURS: independent disable and polling checks follow the shipping device path.
			if (pDevice->IsJoystick() && g_CV_JoystickDisable)
				break;
			dwFrameDelta = dwTickCount - pDevice->m_dwLastTime;
			if (pDevice->IsJoystick())
				pDevice->m_pDevice->Poll();

			memset(data, 0, sizeof(data));
			if (pDevice->m_bSysMouse)
				nEvents = 1;
			else
				nEvents = INPUT_BUFFER_SIZE;

			hResult = pDevice->m_pDevice->GetDeviceData(
				sizeof(DIDEVICEOBJECTDATA), data, &nEvents, 0);
			if (hResult != DI_OK) {
				if (hResult == DI_BUFFEROVERFLOW) {
					dsi_PrintToConsole("Input buffer overflow on %s",
						pDevice->m_InstanceName);
				} else {
					pDevice->m_pDevice->Acquire();
					hResult = pDevice->m_pDevice->GetDeviceData(
						sizeof(DIDEVICEOBJECTDATA), data, &nEvents, 0);
				}
			}
			if (hResult != DI_OK && hResult != DI_BUFFEROVERFLOW)
				break;

			for (i = 0; i < nEvents; ++i) {
				if ((data[i].dwOfs >> 2) >= pDevice->m_Triggers.GetSize())
					continue;
				pTrigger = pDevice->m_TriggerTable[data[i].dwOfs >> 2];

				if (g_CV_InputDebug) {
					dsi_PrintToConsole("%s (%s) generated %d",
						pTrigger->m_TriggerName, pTrigger->m_RealName,
						data[i].dwData);
				}

				if (pTrigger->m_InputType == Input_PushButton) {
					if (data[i].dwData != 0) {
						if (!pTrigger->m_State)
							pTrigger->m_bJustWentDown = TRUE;
						pTrigger->m_State = (long)data[i].dwData;
					}
					continue;
				}

				if (pTrigger->m_InputType == Input_Pov) {
					pTrigger->m_State =
						(long)(data[i].dwData * (unsigned long)10000);
					continue;
				}

				if (!pTrigger->m_bRateInitialized) {
					pTrigger->m_bRateInitialized = TRUE;
					pTrigger->m_Rate = 0.0f;
					pTrigger->m_AccumulatedTime = 0;
					pTrigger->m_LastSampleTime = pDevice->m_dwLastTime;
				} else {
					// OURS: shipping +0x25c skips this rescale on the first sample.
					pTrigger->m_Rate =
						(float)pTrigger->m_AccumulatedTime * pTrigger->m_Rate;
				}

				// OURS: the image subtracts in each arm after the compare (not before it).
				if (pTrigger->m_AccumulatedTime < (dwFrameDelta + dwFrameDelta)) {
					nEventDelta = data[i].dwTimeStamp - pTrigger->m_LastSampleTime;
                    nMinimumSampleInterval = (unsigned long)g_CV_InputRate;
					if (nEventDelta <= nMinimumSampleInterval)
						nEventDelta = nMinimumSampleInterval;
					// OURS: shipping +0x2a4 continues with the clamped interval.
				} else {
					nEventDelta = data[i].dwTimeStamp - pTrigger->m_LastSampleTime;
				}
				pTrigger->m_AccumulatedTime += nEventDelta;
				pTrigger->m_LastSampleTime = data[i].dwTimeStamp;

				// OURS: the shipping relative and absolute paths each finish their rate calculation.
				if (pTrigger->m_InputType == Input_RelAxis) {
					nFixedDelta = (long)(data[i].dwData * (unsigned long)10000);
					pTrigger->m_Rate = (pTrigger->m_Rate + (float)nFixedDelta) /
						(float)pTrigger->m_AccumulatedTime;
				} else {
					nSample = (long)data[i].dwData;
					nSampleDelta = nSample - pTrigger->m_LastSample;
					pTrigger->m_LastSample = nSample;
					nFixedDelta = (long)((unsigned long)nSampleDelta * (unsigned long)10000);
					pTrigger->m_Rate = (pTrigger->m_Rate + (float)nFixedDelta) /
						(float)pTrigger->m_AccumulatedTime;
				}
			}

			for (pos = pDevice->m_Triggers; pos; ) {
				pTrigger = pDevice->m_Triggers.GetNext(pos);

				if (pTrigger->m_InputType == Input_PushButton) {
					addAmt = pTrigger->m_State * pTrigger->m_Scale;
				} else {
					if (pTrigger->m_InputType != Input_Pov &&
						pTrigger->m_bRateInitialized) {
						// OURS: minimum as ?: (image: dwFrameDelta preloaded, replaced when the accumulated time is smaller).
						nAppliedTime = (pTrigger->m_AccumulatedTime < dwFrameDelta) ? pTrigger->m_AccumulatedTime : dwFrameDelta;
						pTrigger->m_State += (long)
							(pTrigger->m_Rate * (float)nAppliedTime);

						// OURS: subtract arm first (image: jbe to the reset arm).
						if (pTrigger->m_AccumulatedTime > nAppliedTime) {
							pTrigger->m_AccumulatedTime -= nAppliedTime;
						} else {
							pTrigger->m_bRateInitialized = FALSE;
							pTrigger->m_LastSample = (long)
								((unsigned long)pTrigger->m_State * 0.0001f);
							pTrigger->m_Rate = 0.0f;
							pTrigger->m_AccumulatedTime = 0;
						}
					}

					// OURS: LTCLAMP (this file's macro) loads m_DataMin first as the image does; the image compares the
					// pre-centre offset with a double 0.0 (fcomp qword).
					float fCurTriggerState = (float)pTrigger->m_State;
					fCurTriggerState *= 0.0001f;
					addAmt = LTCLAMP(fCurTriggerState, pTrigger->m_DataMin, pTrigger->m_DataMax);

					if (pTrigger->m_fRangeScalePreCenterOffset != 0.0) {
						if (addAmt <= pTrigger->m_fRangeScalePreCenter) {
							addAmt = pTrigger->m_fRangeScaleOffsetLo +
								pTrigger->m_fRangeScaleMultiplierLo * addAmt;
						} else {
							addAmt = pTrigger->m_fRangeScaleOffsetHi +
								pTrigger->m_fRangeScaleMultiplierHi * addAmt;
						}
					} else {
						addAmt = pTrigger->m_fRangeScaleOffset +
							pTrigger->m_fRangeScaleMultiplier * addAmt;
					}
					addAmt *= pTrigger->m_Scale;
				}

				pAction = pTrigger->m_pActionHead;
				while (pAction != LTNULL) {
					if (pAction->m_pConsoleString &&
						pTrigger->m_bJustWentDown && g_pInputConsoleState) {
						cc_HandleCommand((ConsoleState_t *)g_pInputConsoleState,
							pAction->m_pConsoleString);
					} else if (pAction->m_pAction != LTNULL) {
						actionCode = pAction->m_pAction->m_ActionCode;
						if (pTrigger->m_InputType == Input_RelAxis &&
							actionCode < 0) {
							if (actionCode == -1)
								axisOffsets[0] += addAmt;
							else if (actionCode == -2)
								axisOffsets[1] += addAmt;
							else if (actionCode == -3)
								axisOffsets[2] += addAmt;
							else if (pAction->m_pConsoleVar != LTNULL) {
								pAction->m_pConsoleVar->SetFloat(
									pAction->m_pConsoleVar->GetFloat() + addAmt);
								if (g_CV_InputDebug)
									dsi_PrintToConsole("rel Trigger %s set console var %s to %22.12f",
										pTrigger->m_TriggerName,
										pAction->m_pConsoleVar->GetCommandName(),
										(double)pAction->m_pConsoleVar->GetFloat());
							}
						} else if (pTrigger->m_InputType == Input_AbsAxis) {
							if (actionCode < 0) {
								if (actionCode == -1)
									axisOffsets[0] += addAmt;
								else if (actionCode == -2)
									axisOffsets[1] += addAmt;
								else if (actionCode == -3)
									axisOffsets[2] += addAmt;
								else if (pAction->m_pConsoleVar != LTNULL) {
									pAction->m_pConsoleVar->SetFloat(
										pAction->m_pConsoleVar->GetFloat() + addAmt);
									if (g_CV_InputDebug)
										dsi_PrintToConsole("abs Trigger %s set console var %s to %22.12f",
											pTrigger->m_TriggerName,
											pAction->m_pConsoleVar->GetCommandName(),
											(double)pAction->m_pConsoleVar->GetFloat());
								}
							} else if (addAmt >= pAction->m_RangeLow &&
								addAmt <= pAction->m_RangeHigh) {
								pActionsOn[actionCode] |= 1;
							}
						} else if (pTrigger->m_InputType == Input_Pov &&
							pAction->m_pConsoleVar != LTNULL) {
							pAction->m_pConsoleVar->SetFloat(
								pAction->m_pConsoleVar->GetFloat() + addAmt);
						} else if (pTrigger->m_InputType == Input_Pov &&
							actionCode < 0 && addAmt != 65536.0f) {
							if (addAmt >= 4500.0f && addAmt <= 13500.0f)
								axisOffsets[0] += 30.0f;
							else if (addAmt >= 22500.0f && addAmt <= 31500.0f)
								axisOffsets[0] -= 30.0f;

							if ((addAmt >= 31500.0f && addAmt <= 36000.0f) ||
								(addAmt <= 4500.0f && addAmt >= 0.0f))
								axisOffsets[1] -= 30.0f;

							if (addAmt >= 13500.0f && addAmt <= 22500.0f)
								axisOffsets[1] += 30.0f;
						} else if (pAction->m_RangeLow != 0.0f ||
							pAction->m_RangeHigh != 0.0f) {
							if (addAmt >= pAction->m_RangeLow &&
								addAmt <= pAction->m_RangeHigh)
								pActionsOn[actionCode] |= 1;
						} else if (actionCode >= 0) {
							pActionsOn[actionCode] |= pTrigger->m_State != 0;
						}
					}
					pAction = pAction->m_pNext;
				}
				if (pTrigger->m_InputType == Input_RelAxis)
					pTrigger->m_State = 0;
				pTrigger->m_bJustWentDown = FALSE;
			}

			for (i = 0; i < nEvents; ++i) {
				if ((data[i].dwOfs >> 2) >= pDevice->m_Triggers.GetSize())
					continue;
				pTrigger = pDevice->m_TriggerTable[data[i].dwOfs >> 2];
				if (pTrigger->m_InputType == Input_PushButton &&
					data[i].dwData == 0) {
					pTrigger->m_State = (long)data[i].dwData;
				}
				// OURS: shipping +0x9bf..0x9c4 also clears the relative event state.
				if (pTrigger->m_InputType == Input_RelAxis)
					pTrigger->m_State = 0;
			}

			if (nEvents == 0 || !pDevice->m_bSysMouse)
				break;
		}

		pDevice->m_dwLastTime = dwTickCount;
		pDevice = pDevice->m_pNext;
	}
}

// OURS: AVP2-guided buffer flush; device +0 and next +0x2fc independently measured.
int input_FlushInputBuffers(InputMgr_t *pMgr)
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

// Source-guided LT1 recovery; donor algorithm constrained by this region oracle.
static int input_ClearInput()
{
	DeviceDef *pDevice;

	pDevice = g_pDeviceHead;
	while( pDevice )
	{
		if( pDevice->IsEnabled() )
		{
			input_SetupDeviceFormats(pDevice);
		}
		pDevice = pDevice->m_pNext;
	}
	return LT_OK;
}

void input_AddAction(InputMgr_t *pMgr, const char *pActionName, int code)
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

// Source-guided LT1 recovery; donor algorithm constrained by this region oracle.
int input_ClearBindings( InputMgr_t *pMgr, char *pDeviceName, char *pTriggerName )
{
	DeviceDef *pDef = input_FindDeviceByName(pDeviceName);
	// OURS: all native invalid-device/disabled-device/missing-trigger guards join the final failure path.
	if(pDef && pDef->IsEnabled())
	{
		TriggerObject *pTrigger = input_FindTrigger(pDef, pTriggerName);
		if(pTrigger)
		{
			pDef->m_Triggers.RemoveAt(pTrigger);
			delete pTrigger;

			if(g_DebugLevel > 10)
				dsi_PrintToConsole("Cleared bindings for %s (on %s)", pTriggerName, pDeviceName);

			return input_SetupDeviceFormats(pDef);
		}
	}
	return FALSE;
}

// Source-guided LT1 recovery; donor algorithm constrained by this region oracle.
int input_AddBinding(InputMgr_t *pMgr,
	char *pDeviceName, char *pTriggerName, char *pActionName,
	float rangeLow, float rangeHigh)
{
	TriggerObject				*pTrigger;
	TriggerAction				*pAction;
	CTriggerActionConsoleVar	*pConVar = LTNULL;
	ActionDef					*pActionDef;
	DeviceDef					*pDevice;
	float temp;


	if(rangeLow > rangeHigh)
	{
		temp = rangeLow;
		rangeLow = rangeHigh;
		rangeHigh = temp;
	}

	if (stricmp(pDeviceName, "Joystick 1") == 0)
	{
	}


	pDevice = input_FindDeviceByName(pDeviceName);
	if( !pDevice )
		return FALSE;

	if( !pDevice->IsEnabled() )
		return FALSE;

	pTrigger = input_FindTrigger(pDevice, pTriggerName);
	if(!pTrigger)
	{
		pTrigger = input_AddTrigger(pDevice, pTriggerName);
		if(!pTrigger)
			return FALSE;
	}

	if(strlen(pActionName) > 1 && pActionName[0] == '*')
	{
		pActionDef = LTNULL;
	}
	else
	{
		// find the action
		pActionDef = input_FindAction(pActionName);
		if( !pActionDef )
			return FALSE;

	    // If we are using a console variable to send input data to the game set it up
		if (pActionDef->m_ActionCode <= -10000)
		{
			// make a new console var
			pConVar = new CTriggerActionConsoleVar;

			// add to list of console vars for trigger actions
			pConVar->m_pNext = g_lstTriggerActionConsoleVariables;
			g_lstTriggerActionConsoleVariables = pConVar;
		}
	}

	// Add the action.
	pAction = new TriggerAction;
	pAction->m_pNext = pTrigger->m_pActionHead;
	pAction->m_RangeLow = rangeLow;
	pAction->m_RangeHigh = rangeHigh;
	pAction->m_pConsoleVar = pConVar;

    if (pConVar != LTNULL) pConVar->m_pTriggerAction = pAction;

	// If pActionDef is LTNULL then it's a console string.
	pAction->m_pAction = pActionDef;
	if(!pActionDef)
	{
		pAction->m_pConsoleString = new char[strlen(pActionName)];
		if(!pAction->m_pConsoleString)
		{
			delete pAction;
			return FALSE;
		}
		strcpy(pAction->m_pConsoleString, &pActionName[1]);
	}

	pTrigger->m_pActionHead = pAction;

	// Re-setup the device data formats / possibly acquire the device.
	if(!input_SetupDeviceFormats(pDevice))
	{
		// Get rid of the trigger we just tried to add.
		if(pTrigger->m_pActionHead == pAction)
		{
			pTrigger->m_pActionHead = pAction->m_pNext;
			delete pAction;
		}

		input_SetupDeviceFormats(pDevice);
		return FALSE;
	}

	if(g_DebugLevel > 10)
		dsi_PrintToConsole("Bound %s (on %s) to action %s", pTriggerName, pDeviceName, pActionName);

	return TRUE;
}

// Source-guided LT1 recovery; donor algorithm constrained by this region oracle.
int input_ScaleTrigger( InputMgr_t *pMgr, char *pDeviceName, char *pTriggerName, float scale, float fRangeScaleMin, float fRangeScaleMax, float fRangeScalePreCenterOffset )
{
	DeviceDef		*pDevice;
	TriggerObject	*pTrigger;

	scale = LTCLAMP(scale, -500.0f, 500.0f);

	pDevice = input_FindDeviceByName(pDeviceName);
	if( !pDevice )
		return FALSE;

	pTrigger = input_FindTrigger(pDevice, pTriggerName);
	if( !pTrigger )
		return FALSE;

	pTrigger->m_Scale = scale;

	if ((fRangeScaleMin != 0.0f) || (fRangeScaleMax != 0.0f))
	{
		pTrigger->m_fRangeScaleMin = fRangeScaleMin;
		pTrigger->m_fRangeScaleMax = fRangeScaleMax;

		float fDataMinMinusMax = pTrigger->m_DataMin - pTrigger->m_DataMax;
		if (fDataMinMinusMax != 0.0f) pTrigger->m_fRangeScaleMultiplier = (fRangeScaleMin - fRangeScaleMax) / fDataMinMinusMax;
		else pTrigger->m_fRangeScaleMultiplier = 1.0f;
		pTrigger->m_fRangeScaleOffset = fRangeScaleMin - (pTrigger->m_fRangeScaleMultiplier * pTrigger->m_DataMin);

		pTrigger->m_fRangeScalePreCenterOffset = fRangeScalePreCenterOffset;
		if (fRangeScalePreCenterOffset != 0.0f)
		{
			float fDataCenter = ((pTrigger->m_DataMax - pTrigger->m_DataMin) / 2.0f) + fRangeScalePreCenterOffset + pTrigger->m_DataMin;
			float fRangeScaleCenter = ((fRangeScaleMax - fRangeScaleMin) / 2.0f) + fRangeScaleMin;

			float fDataMinMinusMaxHi = (fDataCenter - pTrigger->m_DataMax);
			if (fDataMinMinusMaxHi != 0.0f) pTrigger->m_fRangeScaleMultiplierHi = (fRangeScaleCenter - fRangeScaleMax) / fDataMinMinusMaxHi;
			else pTrigger->m_fRangeScaleMultiplierHi = 1.0f;
			pTrigger->m_fRangeScaleOffsetHi = fRangeScaleCenter - (pTrigger->m_fRangeScaleMultiplierHi * fDataCenter);

			float fDataMinMinusMaxLo = (pTrigger->m_DataMin - fDataCenter);
			if (fDataMinMinusMaxLo != 0.0f) pTrigger->m_fRangeScaleMultiplierLo = (fRangeScaleMin - fRangeScaleCenter) / fDataMinMinusMaxLo;
			else pTrigger->m_fRangeScaleMultiplierLo = 1.0f;
			pTrigger->m_fRangeScaleOffsetLo = fRangeScaleMin - (pTrigger->m_fRangeScaleMultiplierLo * pTrigger->m_DataMin);

			pTrigger->m_fRangeScalePreCenter = fDataCenter;
		}
	}

	return TRUE;
}

// Source-guided LT1 recovery; donor algorithm constrained by this region oracle.
void input_SaveBindings( FILE *fp )
{
	DeviceDef *pDevice;
	TriggerObject *pTrigger;
	TriggerAction *pAction;
	ActionDef *pCurActionDef;
	char str[1024], str2[1024];
	char *pDeviceName;
	GPOS triggerPos;


	// Save all action defs.
	pCurActionDef = g_ActionDefHead.m_pNext;
	while(pCurActionDef != &g_ActionDefHead)
	{
		fprintf(fp, "AddAction %s %d\n", pCurActionDef->m_ActionName, pCurActionDef->m_ActionCode);
		pCurActionDef = pCurActionDef->m_pNext;
	}


	fprintf(fp, "\n");


	// Save all the active devices.
	pDevice = g_pDeviceHead;
	while( pDevice )
	{
		if(pDevice->IsEnabled() && pDevice->m_Triggers.GetSize() > 0)
		{
			pDeviceName = pDevice->m_pSpecialName ? pDevice->m_pSpecialName : pDevice->m_InstanceName;
			fprintf( fp, "enabledevice \"%s\"\n", pDeviceName );

			// Save all the triggers.
			for(triggerPos=pDevice->m_Triggers; triggerPos; )
			{
				pTrigger = pDevice->m_Triggers.GetNext(triggerPos);

				sprintf(str, "rangebind \"%s\" \"%s\" ", pDeviceName, pTrigger->m_RealName);

				pAction = pTrigger->m_pActionHead;
				while( pAction )
				{
					if(pAction->m_pAction)
						sprintf( str2, "%f %f \"%s\" ", pAction->m_RangeLow, pAction->m_RangeHigh, pAction->m_pAction->m_ActionName );
					else if(pAction->m_pConsoleString)
						sprintf( str2, "%f %f \"*%s\" ", pAction->m_RangeLow, pAction->m_RangeHigh, pAction->m_pConsoleString );
					else
						str2[0] = 0;

					strcat( str, str2 );
					pAction = pAction->m_pNext;
				}

				strcat( str, "\n" );
				fprintf( fp, str );

				if( (pTrigger->m_fRangeScaleMin != 0.0f) || (pTrigger->m_fRangeScaleMax != 0.0f)  || (pTrigger->m_fRangeScalePreCenterOffset != 0.0f))
					fprintf( fp, "rangescale \"%s\" \"%s\" %f %f %f %f\n", pDeviceName, pTrigger->m_RealName, pTrigger->m_Scale, pTrigger->m_fRangeScaleMin, pTrigger->m_fRangeScaleMax, pTrigger->m_fRangeScalePreCenterOffset );
				else if( pTrigger->m_Scale != 1.0f )
					fprintf( fp, "scale \"%s\" \"%s\" %f\n", pDeviceName, pTrigger->m_RealName, pTrigger->m_Scale );

			}
		}

		pDevice = pDevice->m_pNext;
	}
}

// FUNCTION: Client.exe 0x2ee70
static void input_FreeDeviceBindings(DeviceBinding *pBindings)
{
    DeviceBinding *pBinding = pBindings;
    while (pBinding) {
        GameAction *pAction = pBinding->pActionHead;
        while (pAction) {
            GameAction *pNext = pAction->pNext;
            delete pAction;
            pAction = pNext;
        }
        DeviceBinding *pNext = pBinding->pNext;
        delete pBinding;
        pBinding = pNext;
    }
}

// FUNCTION: Client.exe 0x2eeb0
// OURS: declaration and initialization order follow the AVP2 seed (pBindingsHead, then
// pDevice/pTrigger assignments); the Client.exe body copies only device and trigger names.
static DeviceBinding *input_GetDeviceBindings(unsigned long nDevice)
{
    DeviceDef *pDevice;
    DeviceBinding *pBindingsHead = LTNULL;
    TriggerObject *pTrigger;
    GPOS triggerPos;

    pDevice = LTNULL;
    pTrigger = LTNULL;

    if (nDevice == DEVICETYPE_KEYBOARD)
        pDevice = input_FindDeviceByType(DIDEVTYPE_KEYBOARD);
    else if (nDevice & DEVICETYPE_MOUSE)
        pDevice = input_FindDeviceByType(DIDEVTYPE_MOUSE);
    else if (nDevice & DEVICETYPE_JOYSTICK)
        pDevice = input_FindDeviceByType(DIDEVTYPE_JOYSTICK);
    else if (nDevice & DEVICETYPE_UNKNOWN)
        pDevice = input_FindDeviceByType(DIDEVTYPE_DEVICE);

    if (!pDevice)
        return LTNULL;

    for (triggerPos = pDevice->m_Triggers; triggerPos; ) {
        pTrigger = pDevice->m_Triggers.GetNext(triggerPos);

        DeviceBinding *pBinding = new DeviceBinding;
        if (!pBinding) {
            input_FreeDeviceBindings(pBindingsHead);
            return LTNULL;
        }
        memset(pBinding, 0, sizeof(DeviceBinding));

        strncpy(pBinding->strDeviceName, pDevice->m_InstanceName, sizeof(pBinding->strDeviceName) - 1);
        pBinding->strDeviceName[sizeof(pBinding->strDeviceName) - 1] = 0;
        strncpy(pBinding->strTriggerName, pTrigger->m_TriggerName, sizeof(pBinding->strTriggerName) - 1);
        pBinding->strTriggerName[sizeof(pBinding->strTriggerName) - 1] = 0;

        pBinding->nScale = pTrigger->m_Scale;
        pBinding->nRangeScaleMin = pTrigger->m_fRangeScaleMin;
        pBinding->nRangeScaleMax = pTrigger->m_fRangeScaleMax;
        pBinding->nRangeScalePreCenterOffset = pTrigger->m_fRangeScalePreCenterOffset;

        GameAction *pActionHead = LTNULL;
        TriggerAction *pTriggerAction = pTrigger->m_pActionHead;
        while (pTriggerAction) {
            if (pTriggerAction->m_pAction) {
                GameAction *pNewAction = new GameAction;
                if (!pNewAction) {
                    input_FreeDeviceBindings(pBindingsHead);
                    return LTNULL;
                }
                memset(pNewAction, 0, sizeof(GameAction));
                pNewAction->nActionCode = pTriggerAction->m_pAction->m_ActionCode;
                strncpy(pNewAction->strActionName,
                        pTriggerAction->m_pAction->m_ActionName, sizeof(pNewAction->strActionName) - 1);
                pNewAction->strActionName[sizeof(pNewAction->strActionName) - 1] = 0;
                pNewAction->nRangeLow = pTriggerAction->m_RangeLow;
                pNewAction->nRangeHigh = pTriggerAction->m_RangeHigh;
                pNewAction->pNext = pActionHead;
                pActionHead = pNewAction;
            }
            pTriggerAction = pTriggerAction->m_pNext;
        }

        // OURS: the AVP2 seed keeps this check after the list walk (always false: the loop ends on NULL). The
        // optimizer deletes the branch, but its extra reference to pTriggerAction decides the callee-saved
        // colouring (pTriggerAction before pBinding: ebp and ebx as in Client.exe 0x2eeb0).
        if (pTriggerAction) {
            input_FreeDeviceBindings(pBindingsHead);
            return LTNULL;
        }

        pBinding->pActionHead = pActionHead;
        pBinding->pNext = pBindingsHead;
        pBindingsHead = pBinding;
    }

    return pBindingsHead;
}

// FUNCTION: Client.exe 0x2f330
static BOOL CALLBACK DeviceObjectCountProc(LPCDIDEVICEOBJECTINSTANCE pObj, LPVOID pvRef)
{
    unsigned long *pCount = (unsigned long *)pvRef;
    ++(*pCount);
    return DIENUM_CONTINUE;
}

// FUNCTION: Client.exe 0x2f350
static BOOL CALLBACK EnumTrackObjectProc(LPCDIDEVICEOBJECTINSTANCE pObj, LPVOID pvRef)
{
    TrackObjectInfo **ppInfo = (TrackObjectInfo **)pvRef;
    memcpy(&(*ppInfo)->guidType, &pObj->guidType, sizeof(GUID));
    (*ppInfo)->dwType = pObj->dwType;
    strncpy((*ppInfo)->tszName, pObj->tszName, sizeof((*ppInfo)->tszName) - 1);
    (*ppInfo)->tszName[sizeof((*ppInfo)->tszName) - 1] = 0;
    ++(*ppInfo);
    return DIENUM_CONTINUE;
}

// FUNCTION: Client.exe 0x2f090
static BOOL input_StartDeviceTrack(InputMgr_t *pMgr, unsigned long nDevices, unsigned long nBufferSize)
{
    if (nBufferSize > MAX_INPUT_BUFFER_SIZE)
        return FALSE;

    int i;
    for (i = 0; i < 4; ++i) {
        DeviceDef *pDevice = LTNULL;
        HRESULT hResult = DI_OK;
        unsigned long nObjects = 0;
        TrackObjectInfo *pInfo = LTNULL;
        DIOBJECTDATAFORMAT *pObjectDataFormats = LTNULL;
        DIDATAFORMAT deviceDataFormat;
        DIPROPDWORD prop;

        if (i == 0) {
            if (nDevices & DEVICETYPE_KEYBOARD)
                pDevice = input_FindDeviceByType(DIDEVTYPE_KEYBOARD);
            else
                continue;
        } else if (i == 1) {
            if (nDevices & DEVICETYPE_MOUSE)
                pDevice = input_FindDeviceByType(DIDEVTYPE_MOUSE);
            else
                continue;
        } else if (i == 2) {
            if (nDevices & DEVICETYPE_JOYSTICK)
                pDevice = input_FindDeviceByType(DIDEVTYPE_JOYSTICK);
            else
                continue;
        } else if (i == 3) {
            if (nDevices & DEVICETYPE_UNKNOWN)
                pDevice = input_FindDeviceByType(DIDEVTYPE_DEVICE);
            else
                continue;
        }

        if (!pDevice)
            continue;

        if (!pDevice->IsEnabled()) {
            input_EnableDevice(pMgr, pDevice->m_InstanceName);
            if (!pDevice->IsEnabled())
                break;
            pDevice->m_bTrackingOnly = TRUE;
        }

        pDevice->m_pDevice->Unacquire();
        hResult = pDevice->m_pDevice->EnumObjects(
            DeviceObjectCountProc, &nObjects, DIDFT_ALL);
        if (hResult != DI_OK || nObjects == 0)
            break;

        pDevice->m_pTrackObjects = new TrackObjectInfo[nObjects];
        if (!pDevice->m_pTrackObjects)
            break;

        pInfo = pDevice->m_pTrackObjects;
        hResult = pDevice->m_pDevice->EnumObjects(
            EnumTrackObjectProc, &pInfo, DIDFT_ALL);
        if (hResult != DI_OK) {
            delete [] pDevice->m_pTrackObjects;
            pDevice->m_pTrackObjects = LTNULL;
            break;
        }

        pObjectDataFormats = new DIOBJECTDATAFORMAT[nObjects];
        if (!pObjectDataFormats) {
            delete [] pDevice->m_pTrackObjects;
            pDevice->m_pTrackObjects = LTNULL;
            break;
        }
        for (unsigned long objectIndex = 0; objectIndex < nObjects; ++objectIndex) {
            pObjectDataFormats[objectIndex].pguid = &pDevice->m_pTrackObjects[objectIndex].guidType;
            pObjectDataFormats[objectIndex].dwOfs = objectIndex << 2;
            pObjectDataFormats[objectIndex].dwType = pDevice->m_pTrackObjects[objectIndex].dwType;
            pObjectDataFormats[objectIndex].dwFlags = 0;
        }

        deviceDataFormat.dwSize = sizeof(DIDATAFORMAT);
        deviceDataFormat.dwObjSize = sizeof(DIOBJECTDATAFORMAT);
        deviceDataFormat.dwFlags = pDevice->IsJoystick() ? DIDF_ABSAXIS : DIDF_RELAXIS;
        deviceDataFormat.dwDataSize = nObjects << 2;
        deviceDataFormat.dwNumObjs = nObjects;
        deviceDataFormat.rgodf = pObjectDataFormats;
        hResult = pDevice->m_pDevice->SetDataFormat(&deviceDataFormat);

        delete [] pObjectDataFormats;
        if (hResult != DI_OK) {
            delete [] pDevice->m_pTrackObjects;
            pDevice->m_pTrackObjects = LTNULL;
            break;
        }

        prop.diph.dwSize = sizeof(DIPROPDWORD);
        prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        prop.diph.dwObj = 0;
        prop.diph.dwHow = DIPH_DEVICE;
        prop.dwData = 8;
        hResult = pDevice->m_pDevice->SetProperty(DIPROP_BUFFERSIZE, &prop.diph);

        pDevice->m_bTracking = TRUE;
        pDevice->m_nTrackObjects = nObjects;
        hResult = pDevice->m_pDevice->Acquire();
    }

    if (i < 4)
        return FALSE;
    return TRUE;
}

// FUNCTION: Client.exe 0x2f3b0
static BOOL input_TrackDevice(DeviceInput *pInputArray, unsigned long *pnInOut)
{
    HRESULT hResult;
    DIDEVICEOBJECTDATA data[MAX_INPUT_BUFFER_SIZE];
    unsigned long nEvents;
    unsigned long nArraySize = *pnInOut;
    *pnInOut = 0;

    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        if (pDevice->m_bTracking && pDevice->m_pTrackObjects) {
            if (pDevice->IsJoystick())
                hResult = pDevice->m_pDevice->Poll();

            memset(data, 0, sizeof(DIDEVICEOBJECTDATA) * MAX_INPUT_BUFFER_SIZE);
            nEvents = MAX_INPUT_BUFFER_SIZE;
            hResult = pDevice->m_pDevice->GetDeviceData(
                sizeof(DIDEVICEOBJECTDATA), data, &nEvents, 0);
            if (hResult != DI_OK) {
                if (hResult == DI_BUFFEROVERFLOW) {
                    dsi_PrintToConsole("Input buffer overflow on %s", pDevice->m_InstanceName);
                } else {
                    hResult = pDevice->m_pDevice->Acquire();
                    hResult = pDevice->m_pDevice->GetDeviceData(
                        sizeof(DIDEVICEOBJECTDATA), data, &nEvents, 0);
                }
            }

            if (hResult == DI_OK || hResult == DI_BUFFEROVERFLOW) {
                for (unsigned long i = 0; i < nEvents; ++i) {
                    if (*pnInOut == nArraySize)
                        return TRUE;

                    switch (GET_DIDEVICE_TYPE(pDevice->m_DeviceType)) {
                    case DIDEVTYPE_KEYBOARD:
                        pInputArray[*pnInOut].m_DeviceType = DEVICETYPE_KEYBOARD;
                        break;
                    case DIDEVTYPE_MOUSE:
                        pInputArray[*pnInOut].m_DeviceType = DEVICETYPE_MOUSE;
                        break;
                    case DIDEVTYPE_JOYSTICK:
                        pInputArray[*pnInOut].m_DeviceType = DEVICETYPE_JOYSTICK;
                        break;
                    case DIDEVTYPE_DEVICE:
                        pInputArray[*pnInOut].m_DeviceType = DEVICETYPE_UNKNOWN;
                        break;
                    }
                    strncpy(pInputArray[*pnInOut].m_DeviceName,
                            pDevice->m_InstanceName,
                            sizeof(pInputArray[*pnInOut].m_DeviceName) - 1);

                    unsigned long nOffset = data[i].dwOfs >> 2;
                    // OURS: no local pointer to the track object: the image re-reads pDevice->m_pTrackObjects[nOffset] at
                    // each GUID compare and again for tszName (byte offset kept, base reloaded after the stores).
                    if (nOffset < pDevice->m_nTrackObjects) {
                        if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_XAxis)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_XAXIS;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_YAxis)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_YAXIS;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_ZAxis)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_ZAXIS;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_RxAxis)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_RXAXIS;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_RyAxis)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_RYAXIS;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_RzAxis)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_RZAXIS;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_Slider)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_SLIDER;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_Button)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_BUTTON;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_Key)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_KEY;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_POV)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_POV;
                        else if (pDevice->m_pTrackObjects[nOffset].guidType == GUID_Unknown)
                            pInputArray[*pnInOut].m_ControlType = CONTROLTYPE_UNKNOWN;

                        strncpy(pInputArray[*pnInOut].m_ControlName,
                                pDevice->m_pTrackObjects[nOffset].tszName,
                                sizeof(pInputArray[*pnInOut].m_ControlName) - 1);
                        pInputArray[*pnInOut].m_InputValue = data[i].dwData;
                        ++(*pnInOut);
                    }
                }
            }
        }
        pDevice = pDevice->m_pNext;
    }
    return TRUE;
}

static int input_EndDeviceTrack()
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

// FUNCTION: Client.exe 0x2f9c0
static BOOL CALLBACK DeviceObjectListProc(LPCDIDEVICEOBJECTINSTANCE pObj, LPVOID pvRef)
{
    HRESULT hResult;
    DIPROPRANGE dipr;
    DeviceObject ***pppList = (DeviceObject ***)pvRef;

    **pppList = new DeviceObject;
    memset(**pppList, 0, sizeof(DeviceObject));

    if (pObj->guidType == GUID_XAxis)
        (**pppList)->m_ObjectType = CONTROLTYPE_XAXIS;
    else if (pObj->guidType == GUID_YAxis)
        (**pppList)->m_ObjectType = CONTROLTYPE_YAXIS;
    else if (pObj->guidType == GUID_ZAxis)
        (**pppList)->m_ObjectType = CONTROLTYPE_ZAXIS;
    else if (pObj->guidType == GUID_RxAxis)
        (**pppList)->m_ObjectType = CONTROLTYPE_RXAXIS;
    else if (pObj->guidType == GUID_RyAxis)
        (**pppList)->m_ObjectType = CONTROLTYPE_RYAXIS;
    else if (pObj->guidType == GUID_RzAxis)
        (**pppList)->m_ObjectType = CONTROLTYPE_RZAXIS;
    else if (pObj->guidType == GUID_Slider)
        (**pppList)->m_ObjectType = CONTROLTYPE_SLIDER;
    else if (pObj->guidType == GUID_Button)
        (**pppList)->m_ObjectType = CONTROLTYPE_BUTTON;
    else if (pObj->guidType == GUID_Key)
        (**pppList)->m_ObjectType = CONTROLTYPE_KEY;
    else if (pObj->guidType == GUID_POV)
        (**pppList)->m_ObjectType = CONTROLTYPE_POV;
    else
        (**pppList)->m_ObjectType = CONTROLTYPE_UNKNOWN;

    strncpy((**pppList)->m_ObjectName, pObj->tszName,
            sizeof((**pppList)->m_ObjectName) - 1);

    if (g_pCurrentEnumDevice) {
        dipr.diph.dwSize = sizeof(DIPROPRANGE);
        dipr.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        dipr.diph.dwObj = pObj->dwType;
        dipr.diph.dwHow = DIPH_BYID;
        hResult = g_pCurrentEnumDevice->m_pDevice->GetProperty(DIPROP_RANGE, &dipr.diph);
        if (hResult == DI_OK) {
            (**pppList)->m_RangeLow = (float)dipr.lMin;
            (**pppList)->m_RangeHigh = (float)dipr.lMax;
        }
    }

    *pppList = &((**pppList)->m_pNext);
    return DIENUM_CONTINUE;
}

// FUNCTION: Client.exe 0x2f890
static DeviceObject *input_GetDeviceObjects(unsigned long nDeviceFlags)
{
    HRESULT hResult = DI_OK;
    unsigned long nCurrentDeviceType = 0;
    DeviceDef *pDevice = LTNULL;
    DeviceObject *pList = LTNULL;
    DeviceObject *pListPtr = LTNULL;
    int nJoysticksFound = 0;

    for (;;) {
        pDevice = LTNULL;
        if (nDeviceFlags & DEVICETYPE_KEYBOARD) {
            nDeviceFlags &= ~DEVICETYPE_KEYBOARD;
            nCurrentDeviceType = DEVICETYPE_KEYBOARD;
            pDevice = input_FindDeviceByType(DIDEVTYPE_KEYBOARD);
        } else if (nDeviceFlags & DEVICETYPE_MOUSE) {
            nDeviceFlags &= ~DEVICETYPE_MOUSE;
            nCurrentDeviceType = DEVICETYPE_MOUSE;
            pDevice = input_FindDeviceByType(DIDEVTYPE_MOUSE);
        } else if (nDeviceFlags & DEVICETYPE_JOYSTICK) {
            nCurrentDeviceType = DEVICETYPE_JOYSTICK;
            pDevice = FindDeviceByTypeWithSkip(DIDEVTYPE_JOYSTICK, nJoysticksFound);
            if (pDevice != LTNULL)
                ++nJoysticksFound;
            else
                nDeviceFlags &= ~DEVICETYPE_JOYSTICK;
        } else if (nDeviceFlags & DEVICETYPE_UNKNOWN) {
            nDeviceFlags &= ~DEVICETYPE_UNKNOWN;
            nCurrentDeviceType = DEVICETYPE_UNKNOWN;
            pDevice = input_FindDeviceByType(DIDEVTYPE_DEVICE);
        }

        if (!pDevice)
            return pList;

        if (pDevice->m_pDevice) {
            g_pCurrentEnumDevice = pDevice;
            DeviceObject **ppList = &pList;
            hResult = pDevice->m_pDevice->EnumObjects(DeviceObjectListProc, &ppList, DIDFT_ALL);
            g_pCurrentEnumDevice = LTNULL;
        }

        pListPtr = pList;
        while (pListPtr) {
            if (pListPtr->m_DeviceType == 0) {
                pListPtr->m_DeviceType = nCurrentDeviceType;
                strncpy(pListPtr->m_DeviceName, pDevice->m_InstanceName,
                        sizeof(pListPtr->m_DeviceName) - 1);
            }
            pListPtr = pListPtr->m_pNext;
        }
    }
}

// OURS: Jupiter-derived body with the only observed member at +0xd0. The native
// DeviceObject declaration and the function's static/global linkage are uncertain.
static void input_FreeDeviceObjects(DeviceObject *pObjectList)
{
    DeviceObject *pObject = pObjectList;
    while (pObject) {
        DeviceObject *pNext = pObject->m_pNext;
        delete pObject;
        pObject = pNext;
    }
}

// FUNCTION: Client.exe 0x2fc10
static BOOL input_GetDeviceName(unsigned long nDeviceType, char *pStrBuffer, unsigned long nBufferSize)
{
    if (!pStrBuffer)
        return FALSE;

    DeviceDef *pDevice = LTNULL;
    if (nDeviceType == DEVICETYPE_KEYBOARD)
        pDevice = input_FindDeviceByType(DIDEVTYPE_KEYBOARD);
    else if (nDeviceType & DEVICETYPE_MOUSE)
        pDevice = input_FindDeviceByType(DIDEVTYPE_MOUSE);
    else if (nDeviceType & DEVICETYPE_JOYSTICK)
        pDevice = input_FindDeviceByType(DIDEVTYPE_JOYSTICK);
    else if (nDeviceType & DEVICETYPE_UNKNOWN)
        pDevice = input_FindDeviceByType(DIDEVTYPE_DEVICE);

    if (!pDevice)
        return FALSE;
    strncpy(pStrBuffer, pDevice->m_InstanceName, nBufferSize - 1);
    return TRUE;
}

// FUNCTION: Client.exe 0x2fc70
static BOOL input_IsDeviceEnabled(char *pDeviceName)
{
    DeviceDef *pDevice = input_FindDeviceByName(pDeviceName);
    if (!pDevice)
        return FALSE;
    return pDevice->IsEnabled();
}

// FUNCTION: Client.exe 0x2fc90
static BOOL input_ShowDeviceObjects(char *sDeviceName)
{
    HRESULT hResult = DI_OK;
    DeviceDef *pDevice = LTNULL;
    DeviceObject *pList = LTNULL;
    DeviceObject *pListPtr = LTNULL;

    if (sDeviceName == LTNULL)
        return FALSE;

    pDevice = input_FindDeviceByName(sDeviceName);
    if (pDevice == LTNULL)
        return FALSE;
    if (pDevice->m_pDevice == LTNULL)
        return FALSE;

    g_pCurrentEnumDevice = pDevice;
    DeviceObject **ppList = &pList;
    hResult = pDevice->m_pDevice->EnumObjects(DeviceObjectListProc, &ppList, DIDFT_ALL);
    if (hResult != DI_OK)
        return FALSE;
    g_pCurrentEnumDevice = LTNULL;

    pListPtr = pList;
    while (pListPtr) {
        dsi_PrintToConsole("Device = %s  Control = %s Type = %i",
                         pDevice->m_InstanceName, pListPtr->m_ObjectName,
                         (int)pListPtr->m_ObjectType);
        pListPtr = pListPtr->m_pNext;
    }

    DeviceObject *pObject = pList;
    while (pObject != LTNULL) {
        DeviceObject *pNext = pObject->m_pNext;
        delete pObject;
        pObject = pNext;
    }
    return TRUE;
}

static int input_ShowInputDevices()
{
    DeviceDef *pDevice = g_pDeviceHead;
    while (pDevice) {
        dsi_PrintToConsole("Device = %s", pDevice->m_InstanceName);
        pDevice = pDevice->m_pNext;
    }
    return true;
}

struct InputInterface {
    int (*Init)(InputMgr_t*,ConsoleState*);
    void (*Term)(InputMgr_t*);
    BOOL (*IsInitted)(InputMgr_t*);
    void (*ListDevices)(InputMgr_t*);
    long (*PlayJoystickEffect)(InputMgr_t*,char*,float,float);
    void (*ReadInput)(InputMgr_t*,unsigned char*,float*);
    int (*FlushInputBuffers)(InputMgr_t*);
    int (*ClearInput)();
    void (*AddAction)(InputMgr_t*,const char*,int);
    int (*EnableDevice)(InputMgr_t*,char*);
    int (*ClearBindings)(InputMgr_t*,char*,char*);
    int (*AddBinding)(InputMgr_t*,char*,char*,char*,float,float);
    int (*ScaleTrigger)(InputMgr_t*,char*,char*,float,float,float,float);
    DeviceBinding *(*GetDeviceBindings)(unsigned long);
    void (*FreeDeviceBindings)(DeviceBinding*);
    int (*StartDeviceTrack)(InputMgr_t*,unsigned long,unsigned long);
    int (*TrackDevice)(DeviceInput*,unsigned long*);
    int (*EndDeviceTrack)();
    DeviceObject *(*GetDeviceObjects)(unsigned long);
    void (*FreeDeviceObjects)(DeviceObject*);
    int (*GetDeviceName)(unsigned long,char*,unsigned long);
    int (*IsDeviceEnabled)(char*);
    int (*ShowDeviceObjects)(char*);
    int (*ShowInputDevices)();
};
InputInterface g_MainInputMgr = {
    input_Init,input_Term,input_IsInitted,input_ListDevices,input_PlayJoystickEffect,
    input_ReadInput,input_FlushInputBuffers,input_ClearInput,input_AddAction,
    input_EnableDevice,input_ClearBindings,input_AddBinding,input_ScaleTrigger,
    input_GetDeviceBindings,input_FreeDeviceBindings,input_StartDeviceTrack,
    input_TrackDevice,input_EndDeviceTrack,input_GetDeviceObjects,
    input_FreeDeviceObjects,input_GetDeviceName,input_IsDeviceEnabled,
    input_ShowDeviceObjects,input_ShowInputDevices
};
int input_GetManager(InputMgr_t **pMgr)
{
    *pMgr=(InputMgr_t*)&g_MainInputMgr;
    return LT_OK;
}

