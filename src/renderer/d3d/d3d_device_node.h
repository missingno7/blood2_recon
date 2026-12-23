#ifndef D3D_DEVICE_NODE_H
#define D3D_DEVICE_NODE_H

#include "r_common.h"

// One enumerated DirectDraw device (dalloc(0xec) by the enumeration callback, d3d.ren 0x35fcc): linked into
// g_DeviceList through its own DLink (m_Link.m_pData points to the node).
struct D3DDeviceNode
{
	DLink		m_Link;					// +0x00
	int			m_bHardware;			// +0x0c (caps bit 0 of the HAL caps)
	GUID		m_Guid;					// +0x10
	GUID		*m_pGuid;				// +0x20 &m_Guid, or NULL for the primary display driver
	char		m_Name[100];			// +0x24
	char		m_Description[100];		// +0x88
};

#endif
