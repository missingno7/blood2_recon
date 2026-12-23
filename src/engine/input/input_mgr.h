// Reconstructed source, not original Monolith source.
// Input driver function table. Original header name unknown.
// Jupiter and AVP2 name InputMgr_t. Slot names marked A are from AVP2.
#ifndef ENGINE_INPUT_MGR_H
#define ENGINE_INPUT_MGR_H

#include <windows.h>
#include "basedefs_de.h"

struct InputMgr_t                     
{                                   
    BOOL            (*Init)(InputMgr_t *pMgr, struct ConsoleState_t *pState);                         // 0x00 (A)
    void            (*Term)(InputMgr_t *pMgr);                                                        // 0x04 (A)
    BOOL            (*IsInitted)(InputMgr_t *pMgr);                                                   // 0x08 (A)
    void            (*ListDevices)(InputMgr_t *pMgr);                                                 // 0x0c (A)
    void            (*PlayJoystickEffect)(InputMgr_t *pMgr, char *pEffectName, float x, float y);     // 0x10 [clientde_impl]
    void            (*ReadInput)(InputMgr_t *pMgr, BYTE *pActionsOn, float axisOffsets[3]);           // 0x14 (A)
    BOOL            (*FlushInputBuffers)(InputMgr_t *pMgr);                                           // 0x18 (A)
    DRESULT         (*ClearInput)();                                                                // 0x1c (A)
    void            (*AddAction)(InputMgr_t *pMgr, char *pActionName, int actionCode);                // 0x20 (A)
    BOOL            (*EnableDevice)(InputMgr_t *pMgr, char *pDeviceName);                             // 0x24 [clientde_impl]
    BOOL            (*ClearBindings)(InputMgr_t *pMgr, char *pDeviceName, char *pTriggerName);        // 0x28 (A)
    BOOL            (*AddBinding)(InputMgr_t *pMgr, char *pDeviceName, char *pTriggerName,
                        char *pActionName, float rangeLow, float rangeHigh);                        // 0x2c (A)
    BOOL            (*ScaleTrigger)(InputMgr_t *pMgr, char *pDeviceName, char *pTriggerName, float scale);
                                    // 0x30. input_ScaleTrigger takes three more floats. Written here, they change cm_MoveObject.
    DeviceBinding*  (*GetDeviceBindings)(DDWORD nDevice);                                           // 0x34 [clientde_impl]
    void            (*FreeDeviceBindings)(DeviceBinding *pBindings);                                // 0x38 [clientde_impl]
    BOOL            (*StartDeviceTrack)(InputMgr_t *pMgr, DDWORD nDevices, DDWORD nBufferSize);       // 0x3c [clientde_impl]
    BOOL            (*TrackDevice)(DeviceInput *pInputArray, DDWORD *pnInOut);                      // 0x40 [clientde_impl]
    BOOL            (*EndDeviceTrack)();                                                            // 0x44 [clientde_impl]
    DeviceObject*   (*GetDeviceObjects)(DDWORD nDeviceFlags);                                       // 0x48 [clientde_impl]
    void            (*FreeDeviceObjects)(DeviceObject *pList);                                      // 0x4c [clientde_impl]
    BOOL            (*GetDeviceName)(DDWORD nDeviceType, char *pStrBuffer, DDWORD nBufferSize);     // 0x50 [clientde_impl]
    BOOL            (*IsDeviceEnabled)(char *pDeviceName);                                          // 0x54 [clientde_impl]
};

#endif
