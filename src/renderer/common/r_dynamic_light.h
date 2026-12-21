#ifndef R_DYNAMIC_LIGHT_H
#define R_DYNAMIC_LIGHT_H

#include "r_common.h"

struct LTObject
{
	BYTE			m_Unknown00[0x28];
	DDWORD			m_Flags;			// +0x28
	DDWORD			m_Unknown2c;
	BYTE			m_ColorR, m_ColorG, m_ColorB, m_ColorA;	// +0x30
	void			*m_pAttachments;	// +0x34
	DVector			m_Pos;				// +0x38
};

struct DynamicLight : public LTObject
{
	BYTE			m_Unknown44[0x128 - 0x44];
	float			m_Radius;		// +0x128
};

#endif
