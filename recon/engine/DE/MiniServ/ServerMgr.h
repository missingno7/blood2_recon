// Evidence: AVP2-backed managers seeded layouts; this file is our include shim.
// Original header: ServerMgr.h (debug-path evidence); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// ServerMgr.h -- CServerMgr, the server (C:\proj\DE\MiniServ\ServerMgr.h by the debug build's paths).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// The CServerMgr / CNetMgr / Client / DObject layouts live in the "managers" seeded unit
// (recon/seeded/managers: servermgr_lt1.h, netmgr_lt1.h; materialized into build/seeded/managers), which
// carries every field's evidence; engine TUs that include this shim name the seeded units "managers" and
// "packet" in their manifest seeded_includes. The engine strand's earlier provisional layout (ClassMgr at
// +0x344, ServerDE* at +0x464, file manager +0x770, console state +0x7b4, app handler +0x81c, the
// CNetHandler vtable) was merged into it.

#ifndef __SERVERMGR_H__
#define __SERVERMGR_H__

#include "servermgr_lt1.h"

#endif  // __SERVERMGR_H__
