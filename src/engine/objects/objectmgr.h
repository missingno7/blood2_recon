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

// Checked conversions from an object to its own type. Monolith's debug build has them in this header, in this order.
inline DBOOL HasWorldModel(DObject *pObject)
{
	return pObject->HasWorldModel();
}

inline ModelInstance_t *ToModel(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_MODEL);
	return (ModelInstance_t*)pObject;
}

inline SpriteInstance_t *ToSprite(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_SPRITE);
	return (SpriteInstance_t*)pObject;
}

inline WorldModelInstance_t *ToWorldModel(DObject *pObject)
{
	ASSERT(HasWorldModel(pObject));
	return (WorldModelInstance_t*)pObject;
}

inline DynamicLight_t *ToDynamicLight(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_LIGHT);
	return (DynamicLight_t*)pObject;
}

inline CameraInstance_t *ToCamera(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_CAMERA);
	return (CameraInstance_t*)pObject;
}

inline ParticleSystem_t *ToParticleSystem(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_PARTICLESYSTEM);
	return (ParticleSystem_t*)pObject;
}

inline PolyGrid_t *ToPolyGrid(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_POLYGRID);
	return (PolyGrid_t*)pObject;
}

inline LineSystem_t *ToLineSystem(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_LINESYSTEM);
	return (LineSystem_t*)pObject;
}

inline ContainerInstance_t *ToContainer(DObject *pObject)
{
	ASSERT(pObject->m_ObjectType == OT_CONTAINER);
	return (ContainerInstance_t*)pObject;
}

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
