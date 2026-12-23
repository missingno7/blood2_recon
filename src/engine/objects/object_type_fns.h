// OURS: object factory callbacks. Original file name unknown.
#ifndef ENGINE_OBJECT_TYPE_FNS_H
#define ENGINE_OBJECT_TYPE_FNS_H

#include "basedefs_de.h"

class DObject;
struct ObjectMgr_t;

// Callback roles and order from the engine factory table and Shogo symbols.
typedef struct ObjectTypeFns_t {
 void (*m_InitFn)(ObjectMgr_t *, ObjectCreateStruct *, DObject *);
 void (*m_TermFn)(ObjectMgr_t *, DObject *);
 DVector *(*m_CenterFn)(DObject *); float (*m_RadiusFn)(DObject *);
} ObjectTypeFns;

#endif
