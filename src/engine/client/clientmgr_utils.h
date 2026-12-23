// Reconstructed source, not original Monolith source.
// OURS client manager utility declarations. Original header name unknown.
// A and S mark names from AVP2 and Shogo.
#ifndef ENGINE_CLIENTMGR_UTILS_H
#define ENGINE_CLIENTMGR_UTILS_H


#include "basedefs_de.h"

class CClientMgr;
class DObject;
struct DRecord_t;
struct FileRef_t;
struct ModelInstance_t;
struct SharedTexture;

SharedTexture *cm_AddSharedTexture(CClientMgr *pMgr,FileRef_t *pRef);  // 0x1f90 (S; LT1 has two arguments)
void cm_MoveAndRotateObject(CClientMgr *pMgr,DObject *o,DVector *pos,DRotation *rotation);  // 0x28c0 (A)
void cm_MoveObject(CClientMgr *pMgr,DObject *o,DVector *pos,BOOL force);  // 0x26b0 (A,S)
void cm_RotateObject(CClientMgr *pMgr,DObject *o,DRotation *rotation);  // 0x2860 (A,S)
void cm_ScaleObject(CClientMgr *pMgr,DObject *o,DVector *scale);  // 0x24b0 (S)
void cm_UntagAllTextures(CClientMgr *pMgr);  // 0x2160 (S)

#endif
