# Provenance header audit

Report-only; this audit made no edits under recon/. Audited the working tree on 2026-10-07 (HEAD 45d0d77; owner work in progress may be present).

Scope: all C/C++ source and header files (.c, .cpp, .h, .hpp, .inl) under recon/ (86 files).
Seeded-unit JSON (recon/seeded/*/*.json) is excluded as requested. Binary objects, PDBs, manifests, patches,
and Markdown are not reconstructed source/header units and were not tested for C/C++ provenance headers.
The first 80 lines of each source/header file were checked for all three signals: a RECONSTRUCTED SOURCE
or RECONSTRUCTED HEADER marker; a // Seeds:, // Seed:, // Evidence:, or // Provenance: statement;
and an Ours: or // OURS label.

Result: 86 files checked; 58 lack one or more required header signals.

| file | missing signal(s) |
|---|---|
| recon/drivers/DE/Build/SoftSound/softsound.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/softsound.h | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/sound.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/sound.h | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/soundbuffer.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/soundbuffer.h | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/voicemgr.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/SoftSound/voicemgr.h | reconstruction marker; seed/evidence statement |
| recon/drivers/DE/Build/ima/JukeBox.h | reconstruction marker |
| recon/drivers/DE/Build/ima/ima.cpp | reconstruction marker |
| recon/drivers/DE/Build/ima/musicmgr.h | reconstruction marker |
| recon/drivers/DSndMgr/DSMStrm.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DSndMgr/DSMStrm.h | reconstruction marker; OURS label |
| recon/drivers/DSndMgr/DSMStrmThread.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DSndMgr/DSNDMGR.CPP | reconstruction marker; seed/evidence statement |
| recon/drivers/DSndMgr/dsnderr.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/DSndMgr/dsndmgr.h | reconstruction marker; seed/evidence statement |
| recon/drivers/ImaMgr/ImaMgr.cpp | reconstruction marker; seed/evidence statement |
| recon/drivers/ImaMgr/ImaMgr.h | reconstruction marker |
| recon/drivers/ImaMgr/Section.cpp | reconstruction marker; OURS label |
| recon/drivers/ImaMgr/ima_interfaces.h | reconstruction marker; seed/evidence statement |
| recon/engine/DE/MiniServ/ServerMgr.h | seed/evidence statement; OURS label |
| recon/engine/DE/MiniServ/lmessagehelper.h | seed/evidence statement; OURS label |
| recon/engine/DE/MiniServ/s_Object.h | OURS label |
| recon/engine/DE/MiniServ/server_extradata.h | seed/evidence statement; OURS label |
| recon/engine/DE/NewNet/netmgr.h | seed/evidence statement; OURS label |
| recon/engine/DE/Shared/Huffman.h | seed/evidence statement |
| recon/engine/DE/Shared/PacketCompress.h | seed/evidence statement; OURS label |
| recon/engine/DE/Shared/impl_common.h | seed/evidence statement; OURS label |
| recon/engine/DE/Shared/moveobject.h | seed/evidence statement |
| recon/engine/DE/win/bindmgr.h | OURS label |
| recon/engine/DE/win/de_file.h | seed/evidence statement |
| recon/engine/DE/win/streamsim.h | seed/evidence statement |
| recon/renderer/common/appheaders_inl.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/common/appheaders_inl_o1.cpp | reconstruction marker; seed/evidence statement; OURS label |
| recon/renderer/common/common_stuff.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/common/setupmodel.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_clippoly.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_drawqueues.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_drawstate.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_lightadd.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_objectqueues.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_particles.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/d3d/d3d_texture.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/include/bdefs.h | reconstruction marker; seed/evidence statement; OURS label |
| recon/renderer/include/r_common.h | reconstruction marker; seed/evidence statement |
| recon/renderer/include/r_slots.h | reconstruction marker; seed/evidence statement |
| recon/renderer/soft/soft_device.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/soft/soft_draw.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/soft/soft_objectqueues.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer/soft/soft_stubs.cpp | reconstruction marker; seed/evidence statement; OURS label |
| recon/renderer/soft/soft_texture.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer_pin/soft_slots.c | reconstruction marker; seed/evidence statement; OURS label |
| recon/seeded/clientde_impl/own/de_objects_lt1.h | seed/evidence statement |
| recon/seeded/clientde_impl/own/musicmgr.h | reconstruction marker |
| recon/seeded/renderer_jupiter/own/d3d_clip.cpp | seed/evidence statement |
| recon/seeded/renderer_jupiter/own/drawmodel.cpp | reconstruction marker; seed/evidence statement |
| recon/seeded/renderer_jupiter/own/drawsprite.cpp | reconstruction marker; seed/evidence statement |

No provenance-header repairs were made as part of this report-only audit.
