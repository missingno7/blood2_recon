// Defines the main motion prediction routines.
//
// Reconstructed source, not original Monolith source.
// Original header name unknown. Based on Jupiter predict.h.
// Shogo Mac names the pd_* routines.

#ifndef __PREDICT_H__
#define __PREDICT_H__

#include "basetypes_de.h"

class CClientShell;
class DObject;


// Called the first time we get a server update packet.
void pd_InitialServerUpdate(CClientShell *pShell, float gameTime);

// Called when an object's position comes in an update packet.
void pd_OnObjectMove(CClientShell *pShell, DObject *pObject, DVector *pNewPos, int bNew, int bTeleport);

// Called when an object's rotation comes in an update packet.
void pd_OnObjectRotate(CClientShell *pShell, DObject *pObject, DRotation *pNewRot, int bNew, int bSnap);

// Called every frame after reading network input.
void pd_Update(CClientShell *pShell);


#endif  // __PREDICT_H__
