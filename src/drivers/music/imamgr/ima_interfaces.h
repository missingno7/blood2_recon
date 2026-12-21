//------------------------------------------------------------------------------------------------
// ima_interfaces.h -- OURS: third-party interface declarations reconstructed from call sites.
//
// Microsoft Interactive Music Architecture 2.5 (IMUSIC25.DLL / IMRT25.DLL / MSYNTH25.DLL, the
// "AudioActive" engine) is third-party middleware and out of scope (docs/GOALS.md section 8): its
// SDK header (presumably aaapi.h) is not available. This file declares only what the Monolith glue
// in ima.dll uses, laid out so that the calls compile to the shipping code:
//   - vtable slots are fixed by the call sites in assets/b2.1/ima.dll (offset / 4 = slot number,
//     given per method); unused slots are placeholders (_SlotNN), NOT the real IMA methods;
//   - method / parameter NAMES are ours, chosen from observed use (provenance: BINARY_DECOMPILED,
//     names OURS); return types follow the code (HRESULT tested with jl/jge = signed, 16-bit results
//     sign-extended with movsx = short);
//   - the IIDs are the three GUIDs bce4cc43/44/45-2f1a-11cf-bf16-00aa00c08146 found in .rdata of
//     ima.dll (0xb130, 0xb150, 0xb170); which IMA interface each one names is our inference
//     (IID_IAANotifySink is certain: it is the one the notify sink answers in QueryInterface).
//   - exported function names are the real DLL export names (_LoadStyleFile@12 etc. in the import
//     table / IMRT25 GetProcAddress strings); parameter names ours.
//------------------------------------------------------------------------------------------------
#ifndef __IMA_INTERFACES_H__
#define __IMA_INTERFACES_H__

	#include <objbase.h>

	struct IAAEngine;
	struct IAALoader;
	struct IAASection;
	struct IAAStyle;
	struct IAAMotif;
	struct IAABand;
	struct IAASynth;
	struct IAARealTime;
	struct IAAClock;
	struct IAANotifySink;

	#define IMA_SLOT(n)	STDMETHOD(_Slot##n)() PURE;

	// The engine (IMUSIC25 AllocAAEngine2 / MusicEngineSimpleInit).
	DECLARE_INTERFACE_(IAAEngine, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08) IMA_SLOT(09)
		IMA_SLOT(10) IMA_SLOT(11) IMA_SLOT(12) IMA_SLOT(13) IMA_SLOT(14) IMA_SLOT(15) IMA_SLOT(16)
		IMA_SLOT(17) IMA_SLOT(18) IMA_SLOT(19)
		STDMETHOD(Slot20_Halt)() PURE;									// 0x50: debug ImaMgr::Stop (May 1998) only
		IMA_SLOT(21) IMA_SLOT(22)
		STDMETHOD_(IAALoader*, GetLoader)() PURE;						// 0x5c
		IMA_SLOT(24) IMA_SLOT(25) IMA_SLOT(26) IMA_SLOT(27) IMA_SLOT(28) IMA_SLOT(29) IMA_SLOT(30)
		IMA_SLOT(31)
		STDMETHOD_(WORD, GetMasterVolume)() PURE;						// 0x80
		IMA_SLOT(33) IMA_SLOT(34) IMA_SLOT(35) IMA_SLOT(36) IMA_SLOT(37) IMA_SLOT(38) IMA_SLOT(39)
		IMA_SLOT(40) IMA_SLOT(41) IMA_SLOT(42) IMA_SLOT(43)
		STDMETHOD(SetMIDIOut)(IUnknown *pMIDIOut) PURE;					// 0xb0
		STDMETHOD(SetLoader)(IAALoader *pLoader) PURE;					// 0xb4
		IMA_SLOT(46)
		STDMETHOD(AddNotifySink)(IAANotifySink *pSink) PURE;			// 0xbc
		IMA_SLOT(48)
		STDMETHOD(SetRealTime)(IAARealTime *pRealTime) PURE;			// 0xc4
		IMA_SLOT(50)
		STDMETHOD(SetMasterVolume)(WORD wVolume) PURE;					// 0xcc
		IMA_SLOT(52) IMA_SLOT(53)
		STDMETHOD(Stop)(DWORD dwFlags) PURE;							// 0xd8
	};

	// File loader returned by the engine (search directory for style / section / DLS files).
	DECLARE_INTERFACE_(IAALoader, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08) IMA_SLOT(09)
		IMA_SLOT(10) IMA_SLOT(11) IMA_SLOT(12)
		STDMETHOD(SetSearchDirectory)(char *pszDir, DWORD dwFlags) PURE;	// 0x34
	};

	// A section (= one song of the LithTech music interface; *.sec file).
	DECLARE_INTERFACE_(IAASection, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08) IMA_SLOT(09)
		IMA_SLOT(10) IMA_SLOT(11)
		STDMETHOD_(IAAStyle*, GetStyle)() PURE;							// 0x30
		IMA_SLOT(13) IMA_SLOT(14)
		STDMETHOD_(short, IsPlaying)() PURE;							// 0x3c
		IMA_SLOT(16)
		STDMETHOD(Play)(DWORD dwFlags, DWORD dwReserved) PURE;			// 0x44
		IMA_SLOT(18) IMA_SLOT(19) IMA_SLOT(20) IMA_SLOT(21) IMA_SLOT(22) IMA_SLOT(23) IMA_SLOT(24)
		IMA_SLOT(25) IMA_SLOT(26) IMA_SLOT(27) IMA_SLOT(28)
		STDMETHOD(Stop)(DWORD dwFlags) PURE;							// 0x74
	};

	// A style (*.sty): bands (instrument setups) and motifs.
	DECLARE_INTERFACE_(IAAStyle, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08)
		STDMETHOD_(IAAMotif*, FindMotif)(char *pszName) PURE;			// 0x24
		IMA_SLOT(10) IMA_SLOT(11) IMA_SLOT(12) IMA_SLOT(13) IMA_SLOT(14) IMA_SLOT(15) IMA_SLOT(16)
		IMA_SLOT(17) IMA_SLOT(18)
		STDMETHOD_(IAABand*, GetFirstBand)() PURE;						// 0x4c
		IMA_SLOT(20) IMA_SLOT(21) IMA_SLOT(22) IMA_SLOT(23)
		STDMETHOD_(IAABand*, GetNextBand)(IAABand *pBand) PURE;			// 0x60
	};

	// A motif (short phrase played over the current section).
	DECLARE_INTERFACE_(IAAMotif, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07)
		STDMETHOD_(char*, GetName)() PURE;								// 0x20
		STDMETHOD_(short, IsPlaying)() PURE;							// 0x24
		STDMETHOD(Play)(DWORD dwFlags, DWORD dwReserved) PURE;			// 0x28
		IMA_SLOT(11) IMA_SLOT(12) IMA_SLOT(13)
		STDMETHOD(Stop)(DWORD dwFlags) PURE;							// 0x38
	};

	// A band (instrument / patch setup of a style).
	DECLARE_INTERFACE_(IAABand, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08) IMA_SLOT(09)
		STDMETHOD(Play)(DWORD dwFlags) PURE;							// 0x28
		IMA_SLOT(11) IMA_SLOT(12) IMA_SLOT(13) IMA_SLOT(14) IMA_SLOT(15) IMA_SLOT(16) IMA_SLOT(17)
		IMA_SLOT(18) IMA_SLOT(19)
		STDMETHOD(Unload)() PURE;										// 0x50
	};

	// Software synthesizer created by MSYNTH25!SynthesizerSimpleInit (DLS instrument collections).
	DECLARE_INTERFACE_(IAASynth, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08) IMA_SLOT(09)
		IMA_SLOT(10) IMA_SLOT(11) IMA_SLOT(12) IMA_SLOT(13) IMA_SLOT(14) IMA_SLOT(15) IMA_SLOT(16)
		IMA_SLOT(17)
		STDMETHOD(LoadDLS)(char *pszFile, void **ppCollection) PURE;		// 0x48
		STDMETHOD(UnloadDLS)(void *pCollection) PURE;					// 0x4c
	};

	// Real-time (output timing) object from IMRT25!_AllocAARealTime@4.
	DECLARE_INTERFACE_(IAARealTime, IUnknown)
	{
		IMA_SLOT(03) IMA_SLOT(04) IMA_SLOT(05) IMA_SLOT(06) IMA_SLOT(07) IMA_SLOT(08) IMA_SLOT(09)
		IMA_SLOT(10) IMA_SLOT(11) IMA_SLOT(12) IMA_SLOT(13) IMA_SLOT(14) IMA_SLOT(15) IMA_SLOT(16)
		IMA_SLOT(17)
		STDMETHOD(SetClock)(IAAClock *pClock) PURE;						// 0x48
	};

	DECLARE_INTERFACE_(IAAClock, IUnknown)
	{
	};

	// Notification interface implemented by the client (ImaMgr's CImaNotifySink). 15 methods after
	// IUnknown; argument counts from the callee-pops sizes of the shipping stubs. Which ones are
	// "section ended", "section started" and "motif ended" is our reading of the handlers.
	DECLARE_INTERFACE_(IAANotifySink, IUnknown)
	{
		STDMETHOD(Notify03)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(Notify04)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(Notify05)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(OnMotifEnded)(DWORD mtTime, IAAMotif *pMotif, DWORD c) PURE;
		STDMETHOD(Notify07)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(Notify08)(DWORD a) PURE;
		STDMETHOD(OnSectionEnded)(DWORD mtTime, IAASection *pSection, DWORD c) PURE;
		STDMETHOD(Notify10)(DWORD a, DWORD b, DWORD c, DWORD d) PURE;
		STDMETHOD(Notify11)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(OnSectionStarted)(DWORD mtTime, IAASection *pSection, DWORD c) PURE;
		STDMETHOD(Notify13)(DWORD a, DWORD b, DWORD c, DWORD d) PURE;
		STDMETHOD(Notify14)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(Notify15)(DWORD a, DWORD b, DWORD c) PURE;
		STDMETHOD(Notify16)(DWORD a, DWORD b) PURE;
		STDMETHOD(Notify17)(DWORD a) PURE;
	};

	// IIDs (values from ima.dll .rdata; interface attribution ours except IID_IAANotifySink).
	extern "C" const IID IID_IAAMIDIOut;	// bce4cc43-2f1a-11cf-bf16-00aa00c08146 (QI'd on the real-time object)
	extern "C" const IID IID_IAARealTime2;	// bce4cc44-2f1a-11cf-bf16-00aa00c08146 (QI'd on the real-time object, released at once)
	extern "C" const IID IID_IAANotifySink;	// bce4cc45-2f1a-11cf-bf16-00aa00c08146

	// IMUSIC25.DLL / MSYNTH25.DLL exports (import table names).
	extern "C" __declspec(dllimport) HRESULT __stdcall AllocAAEngine2(IAAEngine **ppEngine, IAALoader *pLoader);
	extern "C" __declspec(dllimport) HRESULT __stdcall LoadStyleFile(IAAEngine *pEngine, char *pszFile, IAAStyle **ppStyle);
	extern "C" __declspec(dllimport) HRESULT __stdcall LoadSectionFile(IAAEngine *pEngine, char *pszFile, IAASection **ppSection);
	extern "C" __declspec(dllimport) HRESULT __stdcall SynthesizerSimpleInit(IAAEngine *pEngine, IAASynth **ppSynth, void *hWnd);	// callee pops (no add esp)

	// IMRT25.DLL exports, resolved with GetProcAddress.
	typedef HRESULT (__stdcall *AllocAARealTimeFn)(IAARealTime **ppRealTime);
	typedef HRESULT (__stdcall *AllocAAClockFn)(IAAClock **ppClock);
	typedef HRESULT (__stdcall *AllocAAMIDIOutFn)(IUnknown **ppMIDIOut);

#endif  // __IMA_INTERFACES_H__
