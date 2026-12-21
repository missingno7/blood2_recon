// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/drawobjects.h). See docs/licensing.md.
#ifndef R_OBJECT_TYPES_H
#define R_OBJECT_TYPES_H

#include "r_common.h"

struct LTObject;

struct ObjectLink
{
	DLink		m_Link;					// m_pData = the link itself
	LTObject	*m_pObject;				// +0x0c
};

#define NUM_OBJECTTYPES 10

struct ObjectHandler // existing renderer table layout; names from released GLX/Jupiter evidence.
{
    void (*m_ModuleInit)();
    void (*m_ModuleTerm)();
    int m_bModuleInitted;
    void (*m_PreFrameFn)();
    void (*m_ProcessObjectFn)(LTObject *);
};

extern ObjectHandler g_ObjectHandlers[NUM_OBJECTTYPES]; // d3d.ren 2.1 RVA 0x4e9a0.

#endif
