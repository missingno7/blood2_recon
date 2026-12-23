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
| src/drivers/audio/softsound/softsound.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/softsound.h | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/sound.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/sound.h | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/soundbuffer.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/soundbuffer.h | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/voicemgr.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/softsound/voicemgr.h | reconstruction marker; seed/evidence statement |
| src/drivers/music/ima/JukeBox.h | reconstruction marker |
| src/drivers/music/ima/ima.cpp | reconstruction marker |
| src/drivers/music/ima/musicmgr.h | reconstruction marker |
| src/drivers/audio/dsndmgr/DSMStrm.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/dsndmgr/DSMStrm.h | reconstruction marker; OURS label |
| src/drivers/audio/dsndmgr/DSMStrmThread.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/dsndmgr/DSNDMGR.CPP | reconstruction marker; seed/evidence statement |
| src/drivers/audio/dsndmgr/dsnderr.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/audio/dsndmgr/dsndmgr.h | reconstruction marker; seed/evidence statement |
| src/drivers/music/imamgr/ImaMgr.cpp | reconstruction marker; seed/evidence statement |
| src/drivers/music/imamgr/ImaMgr.h | reconstruction marker |
| src/drivers/music/imamgr/Section.cpp | reconstruction marker; OURS label |
| src/drivers/music/imamgr/ima_interfaces.h | reconstruction marker; seed/evidence statement |
| src/engine/server/ServerMgr.h | seed/evidence statement; OURS label |
| src/engine/networking/lmessagehelper.h | seed/evidence statement; OURS label |
| src/engine/server/s_Object.h | OURS label |
| src/engine/server/server_extradata.h | seed/evidence statement; OURS label |
| src/engine/networking/netmgr.h | seed/evidence statement; OURS label |
| src/engine/networking/Huffman.h | seed/evidence statement |
| src/engine/networking/PacketCompress.h | seed/evidence statement; OURS label |
| src/engine/core/impl_common.h | seed/evidence statement; OURS label |
| src/engine/physics/moveobject.h | seed/evidence statement |
| src/engine/modules/bindmgr.h | OURS label |
| src/engine/filesystem/de_file.h | seed/evidence statement |
| src/engine/filesystem/streamsim.h | seed/evidence statement |
| src/renderer/common/appheaders_inl.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/common/appheaders_inl_o1.cpp | reconstruction marker; seed/evidence statement; OURS label |
| src/renderer/common/common_stuff.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/common/setupmodel.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/drawpanningskypoly.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/d3d_drawqueues.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/d3d_draw.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/drawgouraudpoly.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/d3d_objectqueues.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/d3d_particles.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/d3d/d3d_texture.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/common/bdefs.h | reconstruction marker; seed/evidence statement; OURS label |
| src/renderer/common/r_common.h | reconstruction marker; seed/evidence statement |
| src/renderer/common/r_slots.h | reconstruction marker; seed/evidence statement |
| src/renderer/software/soft_device.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/software/soft_draw.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/software/soft_objectqueues.cpp | reconstruction marker; seed/evidence statement |
| src/renderer/software/soft_stubs.cpp | reconstruction marker; seed/evidence statement; OURS label |
| src/renderer/software/soft_texture.cpp | reconstruction marker; seed/evidence statement |
| recon/renderer_pin/soft_slots.c | reconstruction marker; seed/evidence statement; OURS label |
| recon/seeded/clientde_impl/own/de_objects_lt1.h | seed/evidence statement |
| recon/seeded/clientde_impl/own/musicmgr.h | reconstruction marker |
| recon/seeded/renderer_jupiter/own/d3d_clip.cpp | seed/evidence statement |
| recon/seeded/renderer_jupiter/own/drawmodel.cpp | reconstruction marker; seed/evidence statement |
| recon/seeded/renderer_jupiter/own/drawsprite.cpp | reconstruction marker; seed/evidence statement |

No provenance-header repairs were made as part of this report-only audit.
