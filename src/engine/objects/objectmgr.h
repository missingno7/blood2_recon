// Object manager: lists, creation and attachments of objects.
// Contents: assertions of Shogo 2.2 and the released Jupiter objectmgr.h. Reconstructed, not original Monolith source.
#ifndef __OBJECTMGR_H__
#define __OBJECTMGR_H__

#include "basedefs_de.h"
#include "bdefs.h"
#include "dobject_lt1.h"
#include "object_type_fns.h"

struct ObjectMgr_t;
struct ObjectCreateStruct_t;
struct Attachment_t;
struct ModelInstance_t;
struct SpriteInstance_t;
struct WorldModelInstance_t;
struct DynamicLight_t;
struct CameraInstance_t;
struct ParticleSystem_t;
struct PolyGrid_t;
struct LineSystem_t;
struct ContainerInstance_t;

extern ObjectTypeFns g_ObjectInfos[NUM_OBJECTTYPES];

DRESULT		om_Init(ObjectMgr_t *pMgr, BOOL bClient);
DRESULT		om_Term(ObjectMgr_t *pMgr);

DRESULT		om_CreateObject(ObjectMgr_t *pMgr, ObjectCreateStruct_t *pStruct, DObject **ppObject);
DRESULT		om_DestroyObject(ObjectMgr_t *pMgr, DObject *pObject);

DDWORD		om_GetNumHiddenNodes(ModelInstance_t *pInstance);
BOOL		om_IsModelNodeHidden(ModelInstance_t *pInstance, DDWORD iNode, DDWORD *pIndex);

// Create and remove attachments.
DRESULT		om_CreateAttachment(ObjectMgr_t *pMgr, DObject *pParent, D_WORD nChildID, int iSocket,
				DVector *pOffset, DRotation *pRotationOffset, Attachment_t **ppAttachment);
DRESULT		om_RemoveAttachment(ObjectMgr_t *pMgr, DObject *pParent, Attachment_t *pAttachment);

D_WORD		om_IncFrameCode(ObjectMgr_t *pMgr);

// Sets m_SerializeID to INVALID_SERIALIZEID for all objects.
void		om_ClearSerializeIDs(ObjectMgr_t *pMgr);

#endif
