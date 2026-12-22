# Link evidence for source repairs

Blood II 2.1 unless tagged NM. Addresses are original RVAs in hex. No PE bytes
were transplanted. A MAP owner identifies our contribution only. See
[link layout](link_layout.md) for controlled links.

## ima.dll

* After the split and `/YX`, ima.cpp emits the helpers 1000..10df
  including 1020 in their native run. But `CImaMgr::CImaMgr` (1a50)
  still comes before MusicDLLSetup (10e0), at 10e0 vs 1120 for Setup.
  Check the inline definition in ImaMgr.h. JukeBox.h's AddPlayList 1af0
  and SetSize 1c20 precede the CPlayList destructor 1c80 in the image.
  Here the destructor wins 1af0 and the other two move to 1bc0/1cf0.
  CSection's deleting destructor 2980 comes out at 22f0 in ImaMgr.obj.
  Two folded sink callback groups exchange 2b10/2b30. Sorting whole
  objects cannot disentangle these runs.
* .bss starts at 10590. At 1011 the original references g_ImaMgr 105a0
  vs 105b0. At 1051 it references g_JukeBox 10590 vs 10598. In the
  same ima.cpp unit g_pMusicMgr 106ec and g_bMusicPaused 106f0 link at
  10590/105a8. ImaMgr.cpp has g_hIMRTDLL, g_pAAEngine, g_pAASynth and
  g_hIMRTDLLCached at 106f4/106f8/106fc/10700 vs 10704/10708/10700/106fc.
  Total virtual size agrees. Check linkage and alignment before changing
  any types or declarations.
* b108 points at 2980. b110..b30f is a block of **32 GUIDs** before the
  notify sink vtable b310. src/drivers/music/imamgr/ima_interfaces.h accounts
  for just b130/b150/b170 (bce4cc43/44/45). 31 share the IMA suffix,
  b210 starts 56a86897. Recover the SDK header / GUID object. The missing
  29 x 16 account for the entire 1d0 virtual .rdata deficit.
* ImaGuids.cpp now owns the three known definitions. The block starts
  at b110, so the first known IID is 20 hex bytes early. At d264 the
  CRT pointer to b634 consequently resolves to b464. The CRT's folded
  init_dummy/init_collate body at 8660 lands at 96d0, with fclose at
  8660 instead of 8670. Preserve library and compiler evidence here.
* Resolved 2da0/2db0 operator delete/new ahead of trnsctrl at 2dc0
  and startup d004/d008 targeting 1000/1040. The IMA manager library's
  notification sink run 29b0..2b3f sits between manager and Section.
  All 20 transferred claims still verify at their recorded RVAs and sizes.
* Resolved 9a90 libcmt stricmp by using the legacy spelling in
  src/drivers/music/imamgr/ImaMgr.cpp at both lookups. The released
  Blood2Serv/CoolServ.cpp and ClientShellDLL/MenuJoystickAxis.cpp
  also use stricmp without a leading underscore.

## softsnd.dll

* 3b30/3ba0 are vsprintf and chkstk immediately before onexit 3bd0.
  Our first request for vsprintf is late in the lith dprintf.obj member.
  Look for a missing early formatted logging user or discarded inline.
  At 3cc0/3d30 free precedes malloc whereas the undefineds of
  src/drivers/audio/softsound/softsound.cpp are malloc then free.
* 10180 and 12360 are the last two C++ initializer targets after
  1000/1040/10b0/1100. They locate DSMStrmThread.obj then dprintf.obj.
  Our targets are f370/feb0. The first changed relocation 2427 vs
  24a7 is in sound.cpp. The original places si_UpdateAmbient at 2410 then the
  folded si_Check3D/si_CheckAmbient group at 2730. Our winner is
  at 2410, before si_UpdateAmbient at 2490. Both candidate bodies
  exist on opposite sides in source. Determine the ICF winner first.
* At 1011, softsound.cpp references g_DSoundMgr 18f18 vs 18f08.
  g_SoundBufferBank 18e90, g_VoiceMgr 18eb0, g_SoundStreamBank
  18ef8 have the same -10 hex shift. Check the preceding initialized
  data and bank alignment. The Effect vtable is ambiguous (13fe0 or
  13fe4) and the VolumeFade vtable remains unlocated.

## soft.ren and d3d.ren

* Repaired missing storage. soft common_init.cpp d3d_Init writes 4000/800
  to 3bb2c (operands 462a/46a2) and 16 to 3bb34 (463e/46b8/471d).
  D3D uses 52c8c/52c94. Shogo soft has four-byte g_SurfaceMemory and
  g_BitDepth. Kept our Windows name g_SurfaceMemoryCaps. Moved both from
  d3d_globals.cpp into common/common_stuff.cpp beside the shared dimensions.
  Exact TU ownership remains provisional.
* soft_extra.cpp spans two native runs. r_InternalTermExtra 141d0 and
  r_TermExtra 14210 precede soft_device, but r_PreInitializeDevice 240d0
  follows soft_draw and ends at world_visibility 246f0. Look for its
  original unit. Moving the whole object cannot put both runs in place.

* Restored common_init.cpp function order. Soft 3f30/4160 and D3D
  15a20/15c30 are d3d_IsNullRenderOn and d3d_GetSurfaceFormat, after
  FreeDeviceList and Term respectively. The former reads "nullrender"
  at 630e0/57350 before "BACKBUFFER" at 630f0/57370. The former
  declaration is redundant. The same definition is early in Jupiter's
  common_init.cpp at line 72. Both links now have this string order.
* Shogo soft/glx g_ObjectHandlers is 200 bytes. Original tables 379e0
  and 4e9a0 both follow g_ConVars 37184 and 4e194. Common drawobjects.cpp
  now owns the table with the two renderer-specific slots. MAP gives
  37990 and 4e9a0, after 37158 and 4e178. Check storage before the table
  in d3d_renderer_tables.cpp. Soft 1016 already refers to g_CV_LightModels
  at 37158 vs 37148. D3D 100f refers to d3d_model_core.cpp g_LodNum
  at 52410 vs 524a0.
* Software camera operands at 3e4d/3dd8/3dde target 630b0/630b8/630bc,
  much later than 5e018/5e01c/5e020 from 3d_ops.cpp. Investigate the
  reconstructed g_OURS_CameraReciprocal, g_OURS_CameraHalf and
  g_OURS_CameraHalfPi and Intel's literal pool. Original 63018 is zero.
  D3D 57054 is zero too (references 6d80/71e2/72de in the shadow
  geometry run), vs 1.0 at 56054 with no corresponding references there.
* Repeated Intel initializers fold to f180 vs 7490 (soft_sky.obj)
  and 5200 vs c220 (d3d_particle_driver.obj). The virtual .data
  shortfalls are 4be0 and ca0, larger than the initialized changes.
  Account for the uninitialized storage before attempting section flags.
* Four callbacks at a0b0..a0e0 precede soft_polyraster a0f0. Most of
  soft_triangles.cpp is a2d0..e29f. soft_objectqueues.cpp interleaves
  at 15e90 with its world models at 21a20..227af. D3D r_InitSkyPanInfo
  abc0 is apart from d3d_world_dispatch.cpp lightmaps 3da30..3e1cf.
  Recheck original project boundaries in all three cases.

* D3D 50e0 is the folded TLVertex array helper (mov eax,ecx then ret 4)
  between FarZClip and r_ProjectWithBias2 at 50f0. Our winner at 26c00
  is in d3d_model_debug_bounds.obj and projection starts at 50e0. Check
  TLVertex arrays in d3d_model_draw.cpp. In soft r_InitSkyClipperPolies
  at 7490 moves to 74a0 behind the empty initializer.
* The soft IAT puts counter.cpp QueryPerformanceCounter before the
  GetModuleHandleA/GetProcAddress pair in d3d_device_enumeration.cpp.
  Ours rotates those three despite the native order of the code runs.

## Server.dll and Client.exe

* Resolved the storage of opChars in src/engine/core/lasm.cpp.
  Shogo server IsValidNameChar reads opChars.432, ELF writable data
  of size nine with the exact bytes `[]+-/*^=.`. Windows operands at
  12998 and 32e97/32f8c target 48970 and 88820 respectively. Replaced
  the ten-byte read-only punctuation array. The native table of function
  pointers precedes the bytes, followed by the l-value diagnostic. Our
  writable array links at 488b0 / 88730 before a pointer table. Check
  whether g_Ops and the tokenizer originally shared a unit.
* The complete DX6 GUID block starts at 42ce8 / 80330. The same 379
  identifiers come 58 / 48 hex bytes early at 42c90 / 802e8. Check
  floats and vtables before tcpdriver.obj's TCPNetSession and the
  archive boundary. DX6.1 added c0 bytes and concealed this shortage.

* Both place the pointer g_ReturnErrString at .data+d0 and the format
  "DE ERROR: %s returned %s (%s)" at +d4 (470d4 / 850d4), before
  bindmgr.cpp's "SetInstanceHandle" at 470f4 / 85104. Our engine_vars.cpp
  contributes the pointers at 47bf0 / 876f8 and strings at 485bc / 880c4.
  The same unit's vector initializers belong much later at ae9e / 23180.
  Shogo server confirms four-byte g_ReturnErrString and g_DebugLevel,
  bdefs.h declares the pointer for RETURN_ERROR. Investigate a separate
  early definitions unit. Do not move all of engine_vars.cpp.
* Server animtracker.cpp's first memset call targets 2c3d0 vs 2c2a0.
  Investigate which object first requests sqrt 2c2b4 and fpinit 2c360.
  In de_file.cpp 592c begins GetLen in the original while two ErrorStatus
  bodies fold there in our link. The nine-byte shift reaches de_mainworld.cpp
  initializer 5b6f vs 5b78. The Leech run at 1a2c8 follows NetMgr.
* Client animtracker.cpp at 1201 refers to g_CV_ModelTransitionMS
  (200, four bytes per Shogo) at 87784 vs 876d0. Its first array helpers
  ??_H and ??_I occupy 1460 / 1490 before bm_BindModule 14d0. Here
  bindmgr.obj starts 1460 and clientde_impl.obj contributes ??_H at 5590.
  The first clientde_impl_sys.cpp initializer b020 links at afe0.
  CPacket::WriteType(unsigned long) 23f70 follows ftserv. LINK takes
  ftserv.obj's different copy at 23e10 over the matching s_client.obj
  copy. Check inline context before changing the project order.
* Client resource root +8 has version 4 vs 0. Check group cursor 30977
  in scripts/link/client_cursors.rc. The generated group fields differ
  even with the artwork present. Other 27 resource payloads agree.

## Game projects

* No function or pool repair indicated for CRes, CShell or Object in
  either edition. Both server executables first differ outside headers
  at 35908, the RTTI locator preceding the COleControlSite vtable.
  It points to 39848 vs 39920. Check MFC occsite.obj / olemsgf.obj RTTI
  order in NAFXCW.LIB. The first changed type names in .data are at
  402cb / 4031b. Leave CoolServ.cpp and its neighbors alone.
