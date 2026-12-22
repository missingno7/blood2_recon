#ifndef R_DYNAMIC_LIGHT_H
#define R_DYNAMIC_LIGHT_H

#include "r_object.h"

struct DynamicLight_t : public DObject
{
	float			m_LightRadius;	// +0x128
};

#endif
