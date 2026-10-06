# Sound / music driver reconstruction log

Targets: `assets/b2.1/softsnd.dll` (LithTech 1.0 DirectSound driver, 1998-10-30, byte-identical in Blood II
1.0 / 2.0 / 2.1) and `assets/b2.1/ima.dll` (music driver around Microsoft Interactive Music Architecture,
identical in 2.0 / 2.1 / LithTech SDK 24.2a / Shogo 2.x). Build and strict verification:
`python scripts/build_drivers.py [--module softsnd.dll|ima.dll] [--tu NAME] [--verbose]`
(manifests `recon/drivers/manifest*.json`, results `analysis/drivers_recon_status.json`, generated).

## Tooling (scripts/build_drivers.py)
- Same manifest schema as `recon/engine/manifest.json` (scripts/build_engine.py): modules (image, toolchain,
  DirectX SDK `dx`, cflags, include_dirs), libraries (separately built first-party libraries: cflags,
  include_dirs, EH `funclet_window` per module + `link_order`), translation units (source or seeded unit,
  expected RVAs keyed by decorated symbol, `not_linked`, `ignore`, `defines`). Fragments `manifest*.json`
  are merged (ima.dll has its own fragment).
- Seeded units are materialised into `build/drivers/seeded/<unit>` (not `build/seeded`, which belongs to the
  engine build), with the same hash checks as scripts/materialize_seeded.py.
- Strict verification is scripts/engverify.py `verify` + `check_vtables` unchanged. Additions around it:
  `crt_objects` / `crt_functions` verify authentic LIBCMT members alongside (ORIGINAL_BINARY_LIBRARY) so that
  identical-code folding of a first-party function with a CRT one can be proven (softsnd.dll: operator
  delete at 0x3ea0 is also the folded body of the StdLith `dfree` wrapper); `__purecall` is located by its
  bytes for vtables with pure slots; an inventory library name is dropped where the manifest places a
  first-party function (softsnd.dll 0x19a0 is labelled `__getmbcp` by the inventory's library matcher but
  is an 18-byte getter that SoundDLLSetup exports through the interface table); a coverage line against
  `analysis/engine_functions.json` (first-party bytes strictly covered / unresolved).
- Git Bash note: arguments starting with "/" (compiler flags) are rewritten by MSYS path conversion; set
  `MSYS_NO_PATHCONV=1` when passing flag strings to scripts from bash.

## Toolchain (pinned by measurement)
- **[EVIDENCE]** softsnd.dll: PE linker 5.10, Rich header = Blood II's toolchain; first-party code shows
  only MSVC idioms (ecx this-calls, `sub esp,N`, 16-byte nop-padded functions). The 8 `add esp,-N` sites
  (0x3e73 ...) are all inside LIBCMT assembly helpers (`__ftol`, `_CIpow` & co.), not first-party code: the
  drivers are **not** Intel-compiled (unlike d3d.ren / soft.ren).
- **[EVIDENCE]** DirectSoundMgr library (C:\proj\DSndMgr): **VC5 SP3 `cl` 11.00.7303, `/MT /W3 /GX /O2`**
  (`/D WIN32 /D NDEBUG /D _WINDOWS`), DirectX 6 SDK headers. Ranking over the whole library (bytes of
  inventory first-party code strictly reproduced): /GX /O2 8,040 = /GX /O2 /G5 = /GX /O2 /D _MBCS;
  /O2 without /GX 6,671 (every constructor/destructor with an EH frame lost); /GX /O2 /Ob2 4,797;
  /GX /O1 139; /GX /Ox 137; /Ot /Oi /Oy /Ob1 0. `/G5` and `_MBCS` are not distinguishable by this code.
- **[EVIDENCE]** Two functions of DSNDMGR.CPP (PercentToDB, DBToPercent) are compiled without global
  optimisation (frame pointer, no register allocation, `_CIpow`/`_CIlog` kept): reproduced by
  `#pragma optimize("g", off)` around them (hypothesis for the original mechanism: the source carried such
  a pragma; VC5's /Og had known floating-point problems). In that mode VC5's stack slot assignment of
  locals depends on the variable *names* (hash order): DBToPercent reproduces with `dDB, dPercent` (and
  other pairs) but not with e.g. `d, dPercent` or `a, b` -- a measured TU-context-like effect.
- **[EVIDENCE]** StdLith struct_bank.cpp and the Lith baselist.cpp / dprintf.cpp linked into softsnd.dll are
  byte-identical to the engine's copies (seeded units `stdlith`, `rezmgr`; `/GX /O2`), i.e. the same
  library builds as in Server.dll / Client.exe.
- Main project (softsound.cpp, sound.cpp, soundbuffer.cpp, voicemgr.cpp): see the section below.
- ima.dll: see the section below.

## softsnd.dll: link layout
| range | content |
|---|---|
| 0x1000-0x3b28 | driver project: softsound.cpp (static initialisers, dalloc, SoundDLLSetup and the interface functions), sound.cpp, soundbuffer.cpp, voicemgr.cpp |
| 0x3b30-0xea0b | LIBCMT (with first-party COMDATs folded into it: operator delete 0x3ea0 = dfree, empty bodies 0x3e20) |
| 0xea10-0xeb3d | StdLith struct_bank.cpp |
| 0xeb40-0x108f0+ | DSndMgr library: DSNDMGR.CPP, DSMStrmThread.cpp, DSMStrm.cpp, dsnderr.cpp |
| 0x10c40-0x122c0 | LIBCMT (math) |
| 0x122d0-0x12790 | Lith baselist.cpp, dprintf.cpp |
| 0x129a0-0x12a95 | EH funclets (.text$x): driver project 0x129a0, DSndMgr 0x129c0-0x12a95 |

## Translation units (softsnd.dll)
Status from `build_drivers.py`; bytes are object COMDAT sizes.

| TU (recon/drivers/...) | original | linked: status | not linked (reconstructed from the debug build only) |
|---|---|---|---|
| DSndMgr/DSNDMGR.CPP | C:\proj\DSndMgr\DSNDMGR.CPP | 64 functions / 5,905 B EXACT (incl. 6 EH funclets, 4 scalar deleting destructors, folded empty list destructors) | 29 functions / 2,903 B (volume fade effects, buffer reload, file loading, cooperative level, compact, ...) |
| DSndMgr/DSMStrmThread.cpp | D:\proj\DSndMgr\DSMStrmThread.cpp | 11 / 832 B EXACT (incl. the guarded static-member destructor thunks) | - |
| DSndMgr/DSMStrm.cpp | D:\proj\DSndMgr\DSMStrm.cpp | 11 / 1,104 B EXACT (Close folded into the empty body at 0x3e20) | - |
| DSndMgr/dsnderr.cpp | D:\proj\DSndMgr\dsnderr.cpp | 1 / 832 B EXACT | DSoundMgrSetErrorOutput (48 B) |
| seeded stdlith: struct_bank.cpp | D:\proj\StdLith\struct_bank.cpp | 4 EXACT; sb_Term2 CODEGEN_EQUIVALENT until `dfree` (softsound.cpp) is proven at 0x3ea0 | sb_FreeAll, sb_IsObjectAllocated |
| seeded rezmgr: baselist.cpp | D:\proj\Shared\BASELIST.CPP (debug), Lith | InsertFirst, InsertLast, Delete EXACT | InsertAfter, InsertBefore |
| seeded rezmgr: dprintf.cpp | Lith dprintf.cpp | 11 EXACT (dprintf(char*,...) is used by DSMStrmThread; dprintfdoprint is the empty body folded at 0x3e20) | 10 |
| LIBCMT delete.obj, new.obj | VS97 SP3 LIBCMT.LIB | operator delete 0x3ea0, operator new 0x3eb0 EXACT (ORIGINAL_BINARY_LIBRARY) | - |

## DirectSoundMgr: recovered structure (all names ours unless in assert texts / strings)
- `CDirectSoundMgrBuffer : CBaseListItem` (0x44): vtable {scalar deleting dtor}; +4 list link (manager's buffer
  list), +0xC `m_pDsb`, +0x10 `m_pSndMgr`, +0x14 play flags (DSBPLAY_LOOPING), +0x18 original frequency,
  +0x1C pan, +0x20 volume, +0x24 frequency, +0x28 play time of the buffer (ms), +0x2C size, +0x30/+0x34
  restore callback + user data, +0x38/+0x3C original / current bytes per second, +0x40 DSBCAPS.dwFlags.
- `CDirectSoundMgrInstance : CDirectSoundMgrBuffer` (0x58): +0x44 list node {next, prev, `m_pInst`}, +0x50
  auto-free flag, +0x54 `m_pParentBuf`. `CDirectSoundMgrInstBuffer : CDirectSoundMgrInstance` (0x60): the
  loaded sound (itself the first instance) + +0x58 instance list (duplicates via DuplicateSoundBuffer).
- `CDirectSoundMgr` (0x94): +4 buffer list, +0xC effect list, +0x14 `m_pDirSnd`, +0x18 DSCAPS (0x60), +0x78
  `m_bInitialized` (IsInitialized()), +0x7C last effect update, +0x80 restore-all callback, +0x84
  `m_pPrimaryDsb`, +0x88 cooperative level, +0x8C primary buffer flags, +0x90 force-8-bit flag.
- Effects: `CDirectSoundMgrEffect : CBaseListItem` (0x18, two pure virtuals Update/Finish, non-virtual
  user-declared destructor -- proven by the vtable store before `operator delete` in RemoveEffects),
  `CDirectSoundMgrVolumeFade` (0x28). Not used by softsnd.dll (only RemoveEffects is linked, through
  DestroyBuffer).
- Streaming: `CDirectSoundMgrStream` (0x2C: vtable {ReadData (pure), Open, Close}, ring buffer of
  m_nBufSize bytes, refilled when >= m_nMinReadSize bytes were played, silence byte 0 / 0x80, stops after a
  whole buffer of silence), `CDirectSoundMgrStreamThread : CDirectSoundMgrStream` (0x38) with static thread
  state (list, thread id/handle, critical section, quit flag, wait count, sleep time, init flag). The class
  name and InitThreading / TermThreading / Init / Term are original (dprintf strings).
- Line numbers: `__LINE__` immediates of the release error reports and the debug asserts are original line
  numbers (DSNDMGR.CPP has ~1,720 lines); the sources keep them with `#line`, and
  `#line 17 "C:\\proj\\DSndMgr\\DSNDMGR.CPP"` reproduces the release's `__FILE__` literal.

## DirectSoundMgr: semantics (relevant to a future SDL3 backend)
- Volume and pan are percent based: a 101-entry table maps percent to hundredths of a dB with
  `-(100 * log2((100/p)^10))` (100 % -> 0, 0 % -> -10000, i.e. -10 dB per halving); pan >= 0 attenuates
  the left side by table[100 - pan], pan < 0 the right side by table[100 + pan]. Frequency percent is
  relative to the buffer's original rate: f = f0 + f0 * p / 100, clamped to 101..99,999 Hz, and the bytes per
  second (hence the play time) scale with it.
- A loaded sound is a DirectSound buffer plus a pool of duplicates; `GetFreeInstance` reuses the first
  auto-free instance that is not playing (copying the parent's volume/pan/frequency), else duplicates a new
  one, and moves it to the end of the list (LRU order).
- 16-bit PCM is converted to 8-bit on load when the manager's force-8-bit flag (driver init info) or the
  load option bit 0 is set: `(sample + 0x8000) >> 8`.
- Streaming buffers are filled by a single worker thread (sleep 50 ms, stack 10 KB, priority
  THREAD_PRIORITY_HIGHEST, 60,000 x 1 ms shutdown wait as configured by softsound.cpp); updates are skipped
  unless 100 ms passed.
- Error reporting is compiled into the release (file, line, DSERR name, message) but all four outputs
  (debug string, message box, beep, break) are off and their setter is not linked: in the shipping driver
  every DirectSound error is silent.
- Original bugs kept: `hr = Call() != DS_OK` stores 0/1 instead of the HRESULT (error reports print code 1;
  the DSERR_BUFFERLOST restore-and-retry paths in Play/Lock can never run); FillFromMemory's 16->8 bit
  conversion of the second lock region starts at a byte offset instead of a sample offset;
  RemoveEffects never advances past an effect of another type; CDirectSoundMgrStreamThread::Init leaves a
  critical section it did not enter when the stream fails to initialise.

## Residues / open
- sb_Term2 (StdLith) is CODEGEN_EQUIVALENT only because `dfree` is not yet a proven symbol (it is the CRT
  operator delete body by folding; it closes with softsound.cpp).
- `CDirectSoundMgrEffect`'s vtable (two `__purecall` slots) cannot be placed uniquely (0x13fe0 or 0x13fe4:
  the next vtable also starts with `__purecall`): content-equivalent, not strict.
- The NOT LINKED functions (2.9 KB of DSNDMGR.CPP) have no release oracle; they follow the debug build and
  compile, but are unproven by construction (DEBUG_BUILD_GUIDED only).

## softsnd.dll main project (DE\Build\SoftSound): softsound.cpp, sound.cpp, soundbuffer.cpp, voicemgr.cpp

Sources: `recon/drivers/DE/Build/SoftSound/{softsound,sound,soundbuffer,voicemgr}.cpp` and the headers
`softsound.h` (engine interface), `sound.h`, `soundbuffer.h`, `voicemgr.h` (header names and split are
ours). Manifest: library key `softsound` + four translation units in `recon/drivers/manifest.json`.
Class: DEBUG_BUILD_GUIDED (debug SoftSnd.dll 1998-10-16, Shogo SMPR alpha patch, /Od, every function with
statement order, locals, asserts and line numbers) -> strictly verified against the release softsnd.dll
(1998-10-30, identical in Blood II 1.0 / 2.0 / 2.1 / Nightmare Levels).

**Result: every linked function of the four TUs is EXACT_MATCH** (74 functions incl. 16 static
initialisers, the EH funclet of CVoiceMgr::Init and two inline COMDATs; release 0x1000-0x3b2f plus dfree
at 0x3ea0 and the funclet at 0x129a0). With these TUs the whole module verifies strictly:
`python scripts/build_drivers.py --module softsnd.dll` -> 182 EXACT_MATCH, 0 other (inventory first-party:
19936 of 20446 B strictly reconstructed; the 510 B left are 19 tiny CRT-area functions the inventory labels
first-party, 0x3eb0..0x10f30, not part of this project). `sb_Term2` is now EXACT as well: dfree is
compiled here and its COMDAT is placed at 0x3ea0 (identical-code-folded with the CRT operator delete).
One COMDAT is NOT_LINKED (`??_ECVoiceSlot@@QAEPAXI@Z`, vector deleting destructor: the release build
inlines `delete [] m_pSlots` as eh-vector-destructor-iterator + operator delete).

### Toolchain and flags (evidence)
- VC5 SP3 (`msvc5_sp3`), `/nologo /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS` (same as DSndMgr).
- Measured on sound.cpp (5 functions incl. si_Update3D) and voicemgr.cpp (Init, Update, PlayLocal):
  `/GX /O2` 5/5 3/3; `/O2` without /GX 5/5 2/3 (CVoiceMgr::Init has the EH frame of `new CVoiceSlot[n]`
  and its delete funclet 0x129a0); `/Ox`, `/G5`, `/D _MBCS`, `/Gy` identical (indistinguishable);
  `/O1` 0/5 0/3, `/Ob2` 2/5 1/3, `/Od` 0/5 0/3; earlier tests: `/G6` and `/Op` differ.
- Function-level COMDATs + /OPT:ICF in the link: `dfree` folded into CRT `operator delete` (0x3ea0);
  si_CheckAmbient and si_Check3D (identical code) folded into 0x2730 (both table entries point there).
- Headers: the LithTech **1.0** AppHeaders of the dev pack os_ltdev (1998-05,
  `build/engine_evidence/os_ltdev/image/appheaders`): C struct `DVector`, `DLink {m_pNext, m_pPrev,
  m_pData}`, VEC_/DMIN/DCLAMP macros. The release list code needs this DLink order (tie-off stores
  m_pPrev first at +4, iteration via +0); the debug build of two weeks earlier was compiled against
  the later `class DLink {m_pPrev, m_pNext}` (Blood II 2.x AppHeaders). `DStream` comes from the Blood II
  AppHeaders `dstream.h` (os_ltdev has none; vtable: Release +4, Read +8, SeekTo +0x14, GetPos +0x18,
  GetLen +0x1c). StdLith `struct_bank.h` / `object_bank.h` from `build/src/b2_21/Misc` (debug assert path
  `d:\proj\incs\../StdLith/struct_bank.h` -> include dir \proj\incs). Include order in the manifest is
  significant (os_ltdev before the b2_21 AppHeaders).

### Function table (release RVA, size incl. padding, status)
softsound.cpp (all static except dalloc/dfree/SoundDLLSetup, see below)

| RVA | size | function (ours unless noted) | status |
|---|---:|---|---|
| 0x1000-0x1140 | 16x16 | `$E` static initialisers/atexit/dtor thunks of g_DSoundMgr, g_VoiceMgr, g_SoundBufferBank (ObjectBank(10,16), T 0x18), g_SoundStreamBank (ObjectBank(8,8), T 0x6c) | EXACT |
| 0x1150 | 16 | dalloc (StdLith hook, `malloc`) | EXACT |
| 0x3ea0 | 16 | dfree (StdLith hook, `free`; ICF with operator delete) | EXACT |
| 0x1160 | 128 | SoundDLLSetup (export, name original) | EXACT |
| 0x11e0 | 32 | SoundTerm | EXACT |
| 0x1200 | 320 | SoundInit | EXACT |
| 0x1340 / 0x1370 | 48/48 | SoundGetVolume / SoundSetVolume | EXACT |
| 0x13a0 | 608 | SoundCreateBuffer | EXACT |
| 0x1600 | 448 | ParseWave | EXACT |
| 0x17c0 | 160 | SoundDestroyBuffer | EXACT |
| 0x1860/0x1890/0x18c0 | 48 each | SoundPlayLocal / SoundPlayAmbient / SoundPlay3D | EXACT |
| 0x18f0 | 48 | SoundUpdateListener | EXACT |
| 0x1920 | 32 | SoundKillSound | EXACT |
| 0x1940/0x1960/0x1980 | 32 each | SoundKillAllSounds / SoundPauseSounds / SoundResumeSounds | EXACT |
| 0x19a0 | 32 | SoundGetNumSounds (inventory mislabel `__getmbcp` overridden) | EXACT |
| 0x19c0 | 32 | SoundGetNumPlaying | EXACT |
| 0x19e0 | 64 | SoundGetDuration | EXACT |
| 0x1a20 / 0x1a40 | 32/16 | CSoundStream ctor / dtor (inline COMDATs) | EXACT |

sound.cpp: 0x1a50 si_Init 224, 0x1b30 si_Term 112, 0x1ba0 si_Pause 48, 0x1bd0 si_Resume 48,
0x1c00 si_Release 80, 0x1c50 si_Stop 112, 0x1cc0 si_GetDuration 48, 0x1cf0 si_GetVoice 352,
0x1e50 si_CalcTimeLeft 336, 0x1fa0 si_UpdateTime 288, 0x20c0 si_CheckLocal 16, 0x20d0 si_UpdateLocal 832,
0x2410 si_UpdateAmbient 800, 0x2730 si_CheckAmbient = si_Check3D 128 (ICF), 0x27b0 si_Update3D 2032,
0x2fa0 si_CalcStreamBufSize 80 -- all EXACT.
soundbuffer.cpp: 0x2ff0 CSoundStream::ReadFromFile 96, 0x3050 ReadLooped 96, 0x30b0 ReadData 64 (virtual,
vtable 0x13150 = [ReadData, CDirectSoundMgrStream::Open, ::Close] verified) -- all EXACT.
voicemgr.cpp: 0x30f0 CVoiceMgr::Init 496 (+ funclet 0x129a0, 21), 0x32e0 Term 112 (also the inlined
destructor's target of the atexit thunk 0x10a0), 0x3350/0x3450/0x3550 PlayLocal/PlayAmbient/Play3D 256
each (AddSound inlined), 0x3650 KillSound 32, 0x3670 RemoveSound 80, 0x36c0 KillAll 48, 0x36f0 PauseAll 48,
0x3720 ResumeAll 48, 0x3750 FindSound 48, 0x3780 Update 912, 0x3b10/0x3b20 CVoiceSlot ctor/dtor
(COMDATs used by the eh vector iterators) -- all EXACT.

Debug-only code not reconstructed (no release oracle, unreferenced): debug 0x1530 (QueryPerformanceFrequency
low dword), 0x1547 (QueryPerformanceCounter wrapper), 0x155f (64-bit counter delta), 0x15a0 (printf to a
10000-byte buffer + OutputDebugString). They precede the static initialisers in the debug object, i.e. come
from a header or the top of softsound.cpp; origin unknown.

### Recovered layouts (offsets proven by the verified code; names ours unless in an assert)
- `SSoundMgr` (engine's block, filled by SoundDLLSetup): +0x00..+0x40 17 function pointers (Init, Term,
  GetVolume, SetVolume, CreateBuffer, DestroyBuffer, PlayLocal, PlayAmbient, Play3D, UpdateListener,
  KillSound, KillAllSounds, PauseSounds, ResumeSounds, GetNumSounds, GetNumPlaying, GetDuration);
  +0x48 u16 initialized (set by Init), +0x4a s16 enabled (updates are skipped while 0), +0x4c HWND m_hWnd
  (assert text); +0x50.. InitSoundInfo copy (order and defaults match the SDK's InitSoundInfo): u16 static
  voices, u16 dynamic voices, u8* static voice types, u8 number of voice types, u8* voice type priorities,
  u16 tolerance, float distance factor, float rolloff factor, float doppler factor, u16 channels, u16
  sample rate, u16 bits, u8 8-bit-only, float min stream time (+0x78). +0x44 unused by the driver.
- Engine per-sound blocks: common head `SSoundInfo` (0x18): u8 voice type, u8 priority, +4 SoundBuffer*
  handle, +8 CDirectSoundMgrInstance* voice (written by the driver), +0xc u8 loop, +0xd u8 playing (written),
  +0x10 long start time (ms already played), +0x14 flags (1 stream, 4 ctrl pan, 8 ctrl freq).
  Local (+0x18 float freq scale, +0x1c u16 volume %, +0x20 long pan %), Ambient (+0x18 inner radius,
  +0x1c outer radius, +0x20 DVector pos, +0x2c u16 volume), 3D (as ambient + +0x2e u16 outside-cone
  volume, +0x30 u32 inner cone angle (360 = no cone), +0x34 u32 outer cone angle, +0x38 orientation,
  +0x44 velocity). `SListener`: pos, velocity, forward (+0x18), right (+0x24).
- `SoundBuffer` (0x18, ObjectBank<..>(10,16)): flags, DList of instances (+4), +0x14 union
  CDirectSoundMgrInstBuffer* / CSoundStream* (`m_pSoundStream`, assert text).
- `CSoundStream` (0x6c, ObjectBank<..>(8,8)) : CDirectSoundMgrStreamThread (0x38) + WAVEFORMATEX (+0x38),
  DStream* m_pFileStream (+0x4c, assert text), data start, data size, duration ms, read position,
  last read position (+0x60, set at each ReadData), DSBCAPS flags (+0x64), DBOOL loop (+0x68).
- `SoundInstance` (0xb0, StructBank in the voice manager, cache 20): DLink list link (+0), DLink buffer
  link (+0xc), playing, in range, paused, float dist² (+0x24), a **byte copy of the buffer's CSoundStream**
  (+0x28, memcpy incl. vtable; every instance streams through its own copy), u8 flags (+0x94, bit 0 = not
  yet voiced), retry count (+0x98), SSoundInfo* (+0x9c), type 0/1/2 (+0xa0), time left ms (+0xa4),
  CVoiceSlot* (+0xa8), paused time left (+0xac).
- `CVoiceMgr` (0x48 @0x18eb0): DList of sounds, CVoiceSlot* slots (new[]), static/dynamic/total counts,
  u8* type priorities, u8 type count, u16 playing count (+0x26), float master volume (+0x28), StructBank.
  `CVoiceSlot` (8): voice type, SoundInstance*. MAX_VOICES = 64 (assert text).
- Globals: g_SoundBufferBank 0x18e90, g_VoiceMgr 0x18eb0, g_SoundStreamBank 0x18ef8, g_DSoundMgr 0x18f18
  (its m_bForce8Bit = 0x18fa8), g_pSoundMgr 0x18fac. Check/update function tables are static arrays of a
  header: three copies in .data (0x15050/60 softsound.obj, 0x15070/80 sound.obj, 0x15090/a0 voicemgr.obj).

### Matching findings (VC5) -- recorded so the sources are not "cleaned up"
1. Static functions: VC5 defers unreferenced statics and emits them after their first referencing
   function; with the softsound.cpp functions static the object order is the binary order (SoundDLLSetup,
   line 454, first; ParseWave, line 128, after the create function, line 195). Non-static: source order.
2. Explicit parentheses and casts change VC5 float code: `((float)n * 1000.0f) / (float)avg + 0.5f`
   (otherwise the constant is negated), `((1.0 - t / time) * (float)GetBufSize())` (fimul instead of a
   qword conversion), `fDuration - (((float)n / size) * fDuration) + 0.5f`. Debug code cannot show
   parentheses; the release build decides.
3. 343.0f, 99900.0f, 57.29578f are `const float` variables (no reciprocal folding of the 99900 divide; the
   three precede all literal constants in .rdata of both builds).
4. Comparison forms: range check `dist <= r*r ? TRUE : FALSE`, doppler dead zone `-0.001 < v && v < 0.001`,
   cone `fAngle < innerAngle`.
5. TU context: soundbuffer.cpp must include softsound.h (else the two operands of one addition load in the
   other order); sound.cpp's si_Update3D x87 operand order depends on the compiler's symbol heap -- the
   local declaration order of si_Update3D was found by search (1 of ~30 random orders matches) and even the
   redundant `#define ASSERT assert` of sound.cpp is load-bearing. Marked FRAGILE in the file header.
6. The listener position copy in CVoiceMgr::Update is a local class with an inline
   `BOOL Init(float, float, float)` (debug: ctor + Init call returning 1; release: fld/fstp argument copy).

### Debug (1998-10-16) vs release (1998-10-30) deltas
- si_CalcStreamBufSize: release clamps the stream buffer to at least 0x2800 bytes.
- CVoiceMgr::Update slot stealing: release steals only on a strictly higher voice type priority (dynamic)
  or sound priority (static slots); debug also allowed equal priority when the new sound had never played.
- DLink field order (header generation, see above); range check `<=` vs debug `!(r*r < d)` (same meaning).
- Debug-only: the four helpers listed above.

### Original bugs kept
- CVoiceMgr::Update, static-slot search: a better victim is assigned to pLowSlot instead of pTypeSlot (both
  builds), so the first slot of the sound's voice type is always the one considered.
- SoundDestroyBuffer only unlinks the instances from the buffer; instances still playing keep pointers to
  the freed buffer (the engine is expected to kill its sounds first).
- ParseWave does not skip the data chunk: if 'data' precedes 'fmt ' the scan continues inside the samples.
- Ambient/3D: the rolloff factor scales the volume only inside the falloff band (not inside the inner
  radius, where the scale is 1).

### Semantics for a future SDL3 audio backend (what the engine asks of the driver)
- **Setup/Init/Term**: SoundDLLSetup fills the table. Init needs a window, starts the stream thread
  (sleep 50 ms, stack 0x2800, wait 60000, THREAD_PRIORITY_HIGHEST), the voice manager (static+dynamic
  voices <= 64, static slot voice types, voice type priority table; no table -> one type, priority 0),
  DirectSound in DSSCL_EXCLUSIVE, optional force-8-bit, primary format PCM channels/rate/bits from the
  settings, plays the primary buffer. Returns 1/0 (short). Term: kill all sounds, release DirectSound,
  stop the thread.
- **Master volume**: 0..100 -> scale (>=100 -> 1.0, else n/100); GetVolume = scale*100 rounded.
- **Loading** (CreateBuffer(DStream*, &size, bufType, flags)): bufType 0 -> buffers with volume+pan+
  frequency control, 1 -> volume only (both software, GETCURRENTPOSITION2). Static: whole RIFF WAVE read
  into memory and converted by DSndMgr (16->8 bit if forced); *size = buffer bytes. Streamed (flags & 1):
  only the header is parsed; duration = data bytes * 1000 / avg bytes per second (rounded); *size =
  stream ring buffer = min(avgBytes * MinStreamTime, data size), at least 10240 bytes; refills when 1/8 of
  the ring has played; looping streams wrap to the data start; the stream thread updates all streams.
  GetDuration(handle) returns the play time in ms. DestroyBuffer frees it (see bug above).
- **Starting**: Play{Local,Ambient,3D}(info) -> rejected if voice type >= type count; the sound gets a
  time-left = duration - info start time (looping: wrapped). Nothing is audible until the next
  UpdateListener. KillSound(info) by the info pointer, KillAll, Pause (stops voices, keeps time left),
  Resume. GetNumSounds = started sounds, GetNumPlaying = voices playing after the last update.
- **UpdateListener(listener, frame ms)** each frame:
  1. Range: local always; ambient/3D in range if distance² <= outer radius² (distance² kept). Out of range
     -> voice released.
  2. Voice allocation for in-range sounds without a voice (in list order): a free static slot of its
     voice type; else a free dynamic slot; else steal the dynamic slot whose voice type has the lowest
     priority (ties: farther sound) if the new sound's voice type priority is higher; else steal the
     static slot of its voice type if the new sound's priority is higher.
  3. Every voiced sound is updated by type; voices that play are counted.
  4. Every sound's time advances by the frame time (from the voice's play cursor when it has a voice;
     looping sounds wrap); finished non-looping sounds are released and removed (the engine sees
     info->m_bPlaying = 0, info->m_pInstance = NULL).
- **Voice start**: a static sound is not started while another instance of the same loaded sound is
  audibly (>20 %) playing with less than 5 ms difference in time left (anti-phasing; retry counted).
  Static buffers start at byte bufsize*(1 - timeLeft/time) (late joiners start mid-sound); streams seek to
  the block-aligned byte of the elapsed time and restart.
- **Controls** are re-applied only when they drift more than the tolerance (percent): volume
  |delta| > tol; pan |delta|/2 > tol; local frequency |delta Hz|*100/99900 > tol; 3D: tol * master scale.
- **Local**: volume = vol% * master; pan % (if flag 4); frequency scale (if flag 8): DSndMgr
  SetFrequencyPercent(scale*100 - 100) and the time left divided by the scale.
- **Ambient**: dir/dist from the listener; scale 1 inside the inner radius, 0 beyond the outer, else
  (1 - (d - rin)/(rout - rin)) * rolloff; volume = vol * scale * master, max 100. No pan.
- **3D**: distance scale as ambient; cone if the inner angle < 360: angle = 2*acos(dot(dir, orientation))
  degrees, c = 0 below the inner angle, 1 from the outer angle, linear between; volume = inside*(1-c) +
  outside*c; rear: dot(forward, dir) >= 0 -> *(1 - 0.25*dot) (dir = normalised listener - source, so
  sounds behind the listener lose up to 25 %); total = volume * distance scale * rear * master, max 100.
  Pan = clamp(-dot(right, dir) * 100, -50, 50). Doppler (factor != 0): vs = dot(dir, source velocity),
  vl = -dot(dir, listener velocity); both |v| < 0.001 -> original frequency; else c = 343 * doppler /
  distance factor, f = orig * (c + vl)/(c - vs) clamped to 101..99999 Hz; applied when the relative change
  (|r| capped at 2) exceeds 0.001 and r*100 > tolerance, scaling the time left by (1 + r) within the
  buffer time.


## ima.dll reconstruction log (LithTech 1.0 IMA music driver)

Target `assets/b2.1/ima.dll` (63,488 B, link 5.10, export `MusicDLLSetup` 0x10e0). Byte-identical
copies: Blood II 2.0, LithTech SDK 24.2a (`build/engine_evidence/ltsdk242/data/core/ima.dll`), Shogo
2.x. Verification: `python scripts/build_drivers.py --module ima.dll` (manifest fragment
`recon/drivers/manifest_ima.json`, strict = bytes modulo relocations + every relocation target proven).

## Result

| | functions | bytes (COMDAT incl. padding) |
|---|---|---|
| before | 0 strict | 0 |
| EXACT_MATCH | 90 (86 first-party + 4 EH funclet sections; + 2 LIBCMT `new`/`delete` checked as `crt_objects`) | 7,055 |
| UNPROVEN (residue) | 3 | 576 |
| NOT_LINKED (confirmed absent) | 1 (`CImaMgr::IsMotifPlaying`, debug-only) | 64 |

Inventory view (build_drivers): first-party 7,215 B in 98 inventory functions; strictly reconstructed
6,261 B / 80 functions; the "unresolved" remainder is the 3 residues (~0x230 B) plus LIBCMT pieces the
inventory had left UNKNOWN (0x2e00, 0x35b0, 0x35c0, 0x53d0, 0x6380.., 0x79d0, 0x8650, 0x8660, 0xa0c0:
`_lock`/`_unlock` wrappers etc., not first-party) and the EH handler stubs inside the verified
`.text$x` sections (0xa1cb, 0xa1ee, 0xa20b).
Vtables: `??_7CSection@@6B@` (0xb108) and `??_7CImaNotifySink@@6B@` (0xb310, 18 slots) fully verified.

## Translation units (original paths from the May-1998 DEBUG ima.dll)

| file (recon/drivers/...) | original | functions |
|---|---|---|
| DE/Build/ima/ima.cpp | `C:\proj\de\build\ima\ima.cpp` (ASSERT `__FILE__`) | 0x1000-0x1d4f: static init, MusicDLLSetup, 22 `ima_*` slots, 2 callbacks, inline COMDATs of ImaMgr.h / JukeBox.h / DynArray.h |
| DE/Build/ima/JukeBox.h | `C:\proj\de\build\ima\JukeBox.h` | CJukeBox / CPlayList (inline) |
| DE/Build/ima/musicmgr.h | unknown (descendant name) | SMusicMgr_t |
| ImaMgr/ImaMgr.cpp | `C:\proj\imamgr\ImaMgr.cpp` (separate project, linked after ima.obj) | 0x1d50-0x2b3f |
| ImaMgr/ImaMgr.h | `C:\proj\imamgr\ImaMgr.h` | CImaMgr, CSection, CMotif, CImaNotifySink |
| ImaMgr/Section.cpp | `C:\proj\imamgr\Section.cpp` | 0x2b40-0x2cab |
| ImaMgr/ima_interfaces.h | OURS (IMA SDK header not available) | IAA* interface slot layouts |

Released headers used directly (ORIGINAL_RELEASED_SOURCE, include dirs, not copied):
`assets/blood2src/AppHeaders` (basetypes_de.h, dlink.h, client_de.h MUSIC_* constants) and
`build/src/b2_21/Misc` (DynArray.h with the shipping-form Insert / unconditional delete,
GoodLinkList.h). The May-1998 debug DynArray.h already had the 0002 "shipping" Insert form.

## Toolchain (measured)
- VC5 (`msvc5_sp3`), `/nologo /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS` for all three TUs.
- Idioms: `sub esp,N`, ecx this-calls, 16-byte `nop` padding, EH frames (`fs:[0]`, `__ehhandler`
  funclets in `.text$x`) -> MSVC with `/GX`; no Intel idioms in first-party code.
- Ranking (ima.cpp / ImaMgr.cpp / Section.cpp, EXACT functions): `/GX /O2` 42 / 40 / 4 (best);
  `/G5` identical (indistinguishable, not added); `/G6` 28 / 19 / 3; `/Ob2` 29 / 32 / 2;
  `/O1` 8 / 15 / 0; `/Oa` or `/Ow` 36; without `/GX` ImaMgr loses the EH functions (37), ima.cpp 26.
  `_MBCS`, `/Op`, `/Zi`, `/GB` neutral.
- Compiler builds: SP3, SP2, NT5 1592 and 1691 back ends give identical objects for ima.cpp (the
  residues do not move with the back end available to us); RTM / VC6 also reproduce the AddPlayList
  scheduling residue.
- Import names: IMUSIC25 exports *decorated* names (`_AllocAAEngine2@8`, `_LoadStyleFile@12`,
  `_LoadSectionFile@12`); the functions are declared `extern "C" __declspec(dllimport) __stdcall`.
  scripts/build_drivers.py (caller's change) accepts an IAT name equal to the full decorated symbol
  after `__imp_`; confirmed: MusicEngineSimpleInitNT, CImaMgr::InitInstruments, CSection::Load EXACT.
- COMDAT order differs from the image (our VC5 emits non-inlined inline functions right after their
  first user, the image has them at the end of each object); irrelevant for strict verification.

## Function table (RVA, name [ours unless stated], status)

ima.obj: 0x1000 `_$E4` / 0x1010 `_$E1` (g_ImaMgr ctor) / 0x1020 `_$E3` / 0x1030 `_$E2` (atexit dtor),
0x1040 `_$E9` / 0x1050 `_$E6` (g_JukeBox ctor, inline) / 0x1070 `_$E8` / 0x1080 `_$E7` (dtor = Term):
EXACT. 0x10e0 MusicDLLSetup (ORIGINAL export) EXACT. Slots: 0x1180 ima_Term, 0x1200 ima_Init,
0x1280 ima_SetDataDirectory, 0x12a0 ima_InitInstruments, 0x12f0 ima_CreateSong, 0x1340 ima_GetSong,
0x1370 ima_DestroySong (empty; ICF-folded with the empty motif callback ima_OnMotifEnded), 0x1380
ima_PlayBreak, 0x13d0 ima_ConvertBoundaryFlags (static helper), 0x1410 ima_CreatePlayList, **0x1440
ima_GetPlayList UNPROVEN**, 0x14c0 ima_AddSongToList, 0x15f0 ima_GetSongFromList, 0x1600
ima_RemoveList, 0x1640 ima_PlayList, 0x1730 ima_Stop, 0x1780 ima_Pause, 0x17c0 ima_Resume, 0x1800
ima_PlayMotif, 0x1890 ima_StopMotif, 0x18c0 ima_DestroyAllSongs, 0x1960 ima_GetVolume, 0x1990
ima_SetVolume, **0x19c0 ima_OnSectionEnded (playlist sequencer callback) UNPROVEN**: all others EXACT.
Inline COMDATs: 0x1a50 CImaMgr::CImaMgr, 0x1a90 ~CImaMgr, 0x1ae0 ~CGLinkedList<> (both
instantiations folded), **0x1af0 CJukeBox::AddPlayList UNPROVEN**, 0x1c20 CMoArray<void*>::SetSize,
0x1c80 CPlayList::~CPlayList, 0x1d20 ~CMoArray<void*>: EXACT; funclets 0xa1a0 / 0xa1c0 / 0xa1e0 EXACT.

ImaMgr.obj (all EXACT): 0x1d50 MusicEngineSimpleInitNT (stdcall), 0x1ef0 CImaMgr::Init, 0x2000
SetDataDirectory, 0x20d0 Term, 0x2170 DestroyAllSections, 0x21d0 DestroyAllMotifs, 0x2230
LoadSection, 0x22f0 AddSection, 0x2390 GetSection, 0x2420 PlaySection, 0x2460 Stop, 0x24b0
InitInstruments, 0x2640 OnSectionEnded, 0x26c0 OnSectionStarted (`return TRUE`), 0x26d0 OnMotifEnded,
0x2750 GetVolume, 0x2760 SetVolume, 0x2780 LoadMotif, 0x28d0 PlayMotif, 0x2940 StopMotif, 0x2980
`??_GCSection`, sink 0x29b0 QueryInterface / 0x2a00 AddRef / 0x2a10 Release / 0x2a40 ctor / 0x2a60
dtor / 0x2a70 OnSectionEnded / 0x2aa0 OnSectionStarted / 0x2ad0 OnMotifEnded, ICF-folded stubs 0x2b00
(2 args) 0x2b10 (3 args, 7 methods) 0x2b20 (4 args, 2) 0x2b30 (1 arg, 2); funclet 0xa200.
Section.obj (all EXACT): 0x2b40 CSection::Load, 0x2bb0 Term, 0x2be0 Play, 0x2c50 Stop.

Names: ORIGINAL = MusicDLLSetup, SMusicMgr_t, CJukeBox, CPlayList and their methods Init / Term /
AddPlayList / GetPlayList / RemovePlayList / SetCurPlayList / GetName / AddSong / GetSong /
GetNumSongs / GetCurSong / SetCurSong / SetLooping (sibling LT1 driver cdaudio.dll symbols:
build/candidates/shogo_linux/symbols/cdaudio.dll.nm.txt, shogo_mac demangled lists; same JukeBox.h),
file names. `ima_*` follows the sibling's `cdaudio_*` pattern (ours). Everything in ImaMgr is ours.

## Recovered layouts
- SMusicMgr_t: 22 function pointers 0x00..0x54 in the descendant order (Init, Term, SetDataDirectory,
  InitInstruments, CreateSong, GetSong, DestroySong, PlayBreak, CreatePlayList, GetPlayList,
  AddSongToList, GetSongFromList, RemoveList, PlayList, PlayMotif, StopMotif, DestroyAllSongs, Stop,
  Pause, Resume, GetVolume, SetVolume), ConsolePrint +0x58, DBOOL m_bValid +0x5c, DBOOL m_bEnabled
  +0x5d, m_hWnd +0x60, m_hInstance +0x64, m_ulCaps +0x68 (ima sets 7).
- Globals: g_JukeBox 0x10010590 (DLink m_Head + m_pCurPlayList +0xc), g_ImaMgr 0x100105a0 (0x14c),
  g_pMusicMgr 0x100106ec, g_bMusicPaused 0x100106f0 (DBOOL), g_hIMRTDLL 0x100106f4, g_pAAEngine
  0x100106f8, g_pAASynth 0x100106fc, g_hIMRTDLLCached 0x10010700; IIDs bce4cc43/44/45-2f1a-11cf-bf16-
  00aa00c08146 at 0xb130/0xb150/0xb170.
- CPlayList (0x124): DLink m_Link (m_pData = this), char m_szName[256] +0xc, CMoArray<void*> m_Songs
  +0x10c (cache 5), m_dwCurSong +0x118 (ctor -1, Init 0), m_bLooping +0x11c, unused dword +0x120.
- CImaMgr (0x14c): CGLinkedList<CSection*> m_Sections +0, m_pCurSection +8, CGLinkedList<CMotif*>
  m_Motifs +0xc, m_pCurMotif +0x14, m_hWnd +0x18, DLS collection +0x1c, CImaNotifySink* +0x20, char
  m_szDataDir[256] +0x24, IAABand *m_pBands[8] +0x124, section-ended callback +0x144, motif-ended
  callback +0x148.
- CSection (0x11c): vfptr (virtual dtor only), CGLLNode +4, IAASection* +0xc, char m_szName[MAX_PATH]
  +0x10 (full path), m_bLooping +0x114, unused +0x118. CMotif (0x10): CGLLNode, IAAMotif* +8,
  m_bLooping +0xc (never set). CImaNotifySink (0xc): vfptr, m_cRef, CImaMgr*.
- IMA vtable slots used (ima_interfaces.h): engine 0x5c GetLoader, 0x80/0xcc master volume get/set,
  0xb0/0xb4/0xbc/0xc4 set MIDI-out / loader / add notify sink / set real-time, 0xd8 Stop(flags);
  section 0x30 GetStyle, 0x3c IsPlaying (short), 0x44 Play(flags,0), 0x74 Stop(flags); style 0x24
  FindMotif, 0x4c/0x60 first/next band; motif 0x20 GetName, 0x28 Play, 0x38 Stop; band 0x28 Play(0),
  0x50 unload; synth 0x48 LoadDLS(path,&coll), 0x4c UnloadDLS; real-time 0x48 SetClock.

## Version deltas
- **Blood II 1.0** (`assets/b1.0/ima.dll`, dated 30 Oct 1998, 122 differing bytes): the same sources
  compiled against a `dlink.h` with the link fields in the old order `{m_pNext, m_pPrev, m_pData}`
  (the May-1998 debug build's order). Proven: our ima.cpp with that one change verifies against the
  1.0 image with exactly the same 42 EXACT + same 3 residues as 2.1 (the 2.1 build uses the released
  AppHeaders order `{m_pPrev, m_pNext, m_pData}`). ImaMgr/Section code identical.
- **May-1998 debug build** -> Oct-1998 release:
  - ImaMgr dropped MFC: CString data dir / section names -> char arrays, CPtrList member removed,
    CGLinkedList (StdLith GoodLinkList.h) lists; CImaMgr ctor/dtor stay inline (ImaMgr.h), the bands
    array is cleared in the ctor too.
  - `_MusicEngineSimpleInitNT@12` import replaced by a local copy (IMRT25 real-time + clock, MIDI-out
    pointer fetched but unused); `SetAADebug(5)` removed; SynthesizerSimpleInit failure ignored.
  - CImaMgr::Stop stops the whole engine (flag 4 for NEXTSONG else 3) instead of the section.
  - LoadSection looks up by bare name (GetSection prefixes the data dir).
  - Pause support: `g_bMusicPaused` now also blocks PlayList start and PlayMotif; ima_Stop stops
    the engine before clearing the current play list / section.
  - ima_PlayMotif rewritten as one combined condition (only form that reproduces the shared epilogue).
  - OnSectionStarted's trace loop is debug-only (release body `return TRUE`).
  - CSection::Stop stores the HRESULT in a local before testing (register allocation proof).

## Residues (closest version kept; diagnosis)
1. CJukeBox::AddPlayList 0x1af0, 14 of 272 bytes: in the inlined `CMoArray()` ctor the image
   schedules `push 0; mov ecx,esi` (SetSize call setup) before the `_InitArray(5)` stores, ours after;
   same instructions, same size. Not moved by DynArray.h variants, TU context (windows.h/afx.h), or any
   available back end (SP2/SP3/NT5/RTM/VC6). Diagnosis: back-end instruction scheduling
   (pre-release c2, docs/toolchain.md) - COMPILER_VARIANT residue.
2. ima_GetPlayList 0x1440, 4 bytes: image loads `m_Head.m_pNext` into eax then `mov edi,eax`; ours
   loads edi directly (same size). Loop-form / declaration-order / caller-form variants and TU
   context do not move it. Diagnosis: register allocation (back end).
3. ima_OnSectionEnded 0x19c0, 88 of 108 bytes (0x8d vs 0x82 bytes): same control flow and block
   order; our VC5 keeps constant 0 in edx (`cmp mem,dl`, `push edx`), the image instead CSEs
   `&pList->m_dwCurSong` in edx and uses `test`/`push 0`. 15 source variants (combined conditions,
   if/else nesting, temporaries, types, no local) leave it unchanged. Diagnosis: register allocation;
   source structure from the debug build is believed right.

## Interface semantics (for a future SDL3 music backend)
- Init(pMusicMgr): requires `m_hWnd`; Term()s first; creates the IMA engine (IMUSIC25
  AllocAAEngine2 + IMRT25 real-time/clock), the MSYNTH25 software synth bound to the window, and a
  notification sink. Sets m_ulCaps = 7 (volume, instrument set, motifs), m_bValid = m_bEnabled = 1,
  clears paused. Failure prints `IMA:  Unable to initialize.`
- SetDataDirectory(dir): "" -> `.\`; appends `\` if missing; also the IMA loader's search
  directory. Every song / DLS / style name is `sprintf("%s%s", dir, name)`.
- InitInstruments(dls, style): unloads the previous bands (max 8) and DLS; loads `<dir><dls>` into the
  synth and `<dir><style>`; activates the style's bands (first..next, max 8). FALSE + `IMA:  Invalid
  instrument files.` on failure. (Blood II: DLS instrument set + style supplying bands/motifs.)
- Songs = IMA sections (`*.sec`): CreateSong loads (cached by full path, case-insensitive; the first
  loaded becomes current) and prints `IMA:  Could not load song, %s` on failure; GetSong = lookup;
  DestroySong is a no-op (freed by DestroyAllSongs / Term).
- Boundaries (dwPlayBoundaryFlags, client_de.h): MUSIC_IMMEDIATE -> IMA play flag 3,
  MUSIC_NEXTMEASURE -> 0, MUSIC_NEXTSONG -> 4, MUSIC_QUEUE -> 5 (unknown values -> 3). Stop/Pause:
  NEXTSONG -> 4, everything else -> 3 (immediate); the section-level stop table is 0->3, 1->0, 2->4.
- PlayBreak(song, b): when disabled returns TRUE without playing; else makes it current and plays it
  once (no loop) at boundary b.
- Play lists: CreatePlayList inserts at the head (GetPlayList, case-sensitive strcmp, finds the newest
  of equal names); AddSongToList appends; GetSongFromList ALWAYS returns NULL (by-value bug);
  RemoveList deletes the list but does not clear the current-list pointer (dangling if it was
  playing). PlayList(list, transition, bLoop, b): needs >= 1 song; sets index 0, loop flag, current
  list; with a transition it plays the transition section and sets the index to the LAST song, so
  after the transition a looping list restarts at song 0 and a non-looping list stops; without one it
  plays song 0. Playback only starts when enabled and not paused (the state is set regardless).
- Sequencing: IMA "section ended" -> a section with its own loop flag replays (boundary 4); otherwise
  ima_OnSectionEnded: if a list is current and not paused: next index; past the end -> looping lists
  restart via PlayList(list, NULL, TRUE, MUSIC_QUEUE), others clear the current list; else the next
  song plays with boundary QUEUE (5) if enabled. Sections are always started with bLoop = FALSE by
  the driver, so looping is play-list level.
- Stop(b): engine stop, clears current list / section / paused. Pause(b): paused = TRUE + engine stop;
  Resume(): only if enabled and a section is current: paused = FALSE, replays the current SECTION
  from its start (immediate) - no position resume.
- Motifs: PlayMotif(name, bLoop) only while the current section plays and not paused (TRUE when
  disabled); found by name (case-insensitive) among loaded motifs or fetched from the current
  section's style; played with flags 1; bLoop ignored (motif looping never happens). Failure prints
  `IMA:  Could not play motif, %s`. LoadMotif returns an uninitialised pointer when nothing is loaded
  yet and the style lacks the motif (original bug). StopMotif(name) stops it (flags 0).
- Volume: GetVolume / SetVolume pass the unsigned short straight to the engine master volume (no
  scaling in the driver; the descendant header documents 0..100).
- DestroyAllSongs: Stop(immediate), clear all play lists, destroy motifs and sections.
- Threading: no locking anywhere; ima_OnSectionEnded runs from the IMA notification sink (engine
  context) and mutates the same state as the API calls. An SDL3 backend should marshal "song ended"
  to the music thread / main loop.
