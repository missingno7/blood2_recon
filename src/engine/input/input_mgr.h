// OURS: reconstructed declarations.
#ifndef ENGINE_INPUT_MGR_H
#define ENGINE_INPUT_MGR_H

#include <windows.h>
#include "basedefs_de.h"

struct InputMgr                     // (J,A) name: LT1 input driver interface (C function table); slot
{                                   //   offsets = AVP2 include/input.h, verified by clientde_impl users
    BOOL            (*Init)(InputMgr *pMgr, struct ConsoleState_t *pState);                         // 0x00 (A)
    void            (*Term)(InputMgr *pMgr);                                                        // 0x04 (A)
    BOOL            (*IsInitted)(InputMgr *pMgr);                                                   // 0x08 (A)
    void            (*ListDevices)(InputMgr *pMgr);                                                 // 0x0c (A)
    void            (*PlayJoystickEffect)(InputMgr *pMgr, char *pEffectName, float x, float y);     // 0x10 [clientde_impl]
    void            (*ReadInput)(InputMgr *pMgr, BYTE *pActionsOn, float axisOffsets[3]);           // 0x14 (A)
    BOOL            (*FlushInputBuffers)(InputMgr *pMgr);                                           // 0x18 (A)
    DRESULT         (*ClearInput)();                                                                // 0x1c (A)
    void            (*AddAction)(InputMgr *pMgr, char *pActionName, int actionCode);                // 0x20 (A)
    BOOL            (*EnableDevice)(InputMgr *pMgr, char *pDeviceName);                             // 0x24 [clientde_impl]
    BOOL            (*ClearBindings)(InputMgr *pMgr, char *pDeviceName, char *pTriggerName);        // 0x28 (A)
    BOOL            (*AddBinding)(InputMgr *pMgr, char *pDeviceName, char *pTriggerName,
                        char *pActionName, float rangeLow, float rangeHigh);                        // 0x2c (A)
    BOOL            (*ScaleTrigger)(InputMgr *pMgr, char *pDeviceName, char *pTriggerName, float scale);  // 0x30 (A; LT1 args unknown)
    DeviceBinding*  (*GetDeviceBindings)(DDWORD nDevice);                                           // 0x34 [clientde_impl]
    void            (*FreeDeviceBindings)(DeviceBinding *pBindings);                                // 0x38 [clientde_impl]
    BOOL            (*StartDeviceTrack)(InputMgr *pMgr, DDWORD nDevices, DDWORD nBufferSize);       // 0x3c [clientde_impl]
    BOOL            (*TrackDevice)(DeviceInput *pInputArray, DDWORD *pnInOut);                      // 0x40 [clientde_impl]
    BOOL            (*EndDeviceTrack)();                                                            // 0x44 [clientde_impl]
    DeviceObject*   (*GetDeviceObjects)(DDWORD nDeviceFlags);                                       // 0x48 [clientde_impl]
    void            (*FreeDeviceObjects)(DeviceObject *pList);                                      // 0x4c [clientde_impl]
    BOOL            (*GetDeviceName)(DDWORD nDeviceType, char *pStrBuffer, DDWORD nBufferSize);     // 0x50 [clientde_impl]
    BOOL            (*IsDeviceEnabled)(char *pDeviceName);                                          // 0x54 [clientde_impl]
};

#endif
