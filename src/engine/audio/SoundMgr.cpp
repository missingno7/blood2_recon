// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/sound/soundmgr.cpp). See docs/licensing.md.
// SoundMgr.cpp -- the client sound manager (CSoundMgr), Blood II 2.1 Client.exe.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, engine; NOT original Monolith source.
// Original file name: SoundMgr.cpp (Shogo Mac traceback TU name, atlas); link order between SoundInstance.cpp
//   and SoundTrack.cpp: Client.exe 0x60760 (ctor) .. 0x636a1 (CLocalSoundInstance ctor COMDAT). Client only.
// Seed: AVP2-Reconstructed src/sound/soundmgr.cpp (LT2.2 Talon, byte-matched VC6 decompilation; Talon drives
//   Miles directly as Blood II does). Jupiter runtime/sound/src/soundmgr.cpp is the same lineage behind the
//   ILTSoundSys abstraction and is not used here.
// Names: Shogo Mac (PEF, 2000-11) symbols (see soundmgr.h); the streaming thread routine has no symbol (ours).
// LT1-vs-seed (Blood II evidence): no g_CV_ForceNoSound / MSS_auto_cleanup / per-type volumes / filters /
//   instance-per-buffer limit; a streaming thread (CreateThread in Init, stopped in Term, critical section
//   around instance list changes); streaming sound buffers come from their own bank (CreateBuffer flags);
//   sample acquisition through GetFree(3D)Sample + Set(3D)Sample; no SW mixer channel reservation; reverb via
//   AIL_set_3D_provider_preference ("EAX environment selection", "EAX effect volume", "EAX decay time");
//   GetVolume returns 0 when sound is not initialised; return codes are LT1 DE_* values.
// Ours: comments, the thread routine's name, member names marked OURS in soundmgr.h.

// OURS: Shogo Mac CSoundMgr::Update calls CPacket::WriteWord. Use the same typed
// packet API as s_client.cpp. LT1 header order inferred from the system interface
// and the client manager embedding CSoundMgr (GetSoundMgr at Client 0xdfb0).
#define __PACKET_ACCESSORS__
#define __LMESSAGE_PACKET_ACCESSORS__
#include "bdefs.h"
#include "dsys.h"
#include "servermgr_lt1.h"
#include "soundmgr.h"
#define __CLIENTMGR_IMPL__
#include "clientmgr_lt1.h"
#include "quat_lt1.h"

// The streaming thread routine (OURS: name).
static DWORD WINAPI StreamingThreadProc(void *pParam);


// OURS: Client construction and teardown both install the RefObj table at RVA
// 0x7fbd8. Its deleting destructor shares RVA 0x3f340 with the Packet.cpp copy.
CSoundMgr::CSoundMgr()
{
	m_hDigDriver = DNULL;

	memset(&m_InitSoundInfo, 0, sizeof(InitSoundInfo));

	m_p3DProviderList = DNULL;

	memset(&m_3DProvider, 0, sizeof(CProvider));
	m_nNum3DSamples = 0;
	m_nMax3DSamples = 0;
	m_p3DSampleList = DNULL;
	dl_InitList(&m_3DFreeSampleList);

	m_nNumSWSamples = 0;
	m_nMaxSWSamples = 0;
	m_pSWSampleList = DNULL;
	dl_InitList(&m_SWFreeSampleList);

	dl_InitList(&m_SoundBufferList);
	m_SoundBufferBank.Term();
	m_StreamingSoundBufferBank.Term();
	m_LocalSoundInstanceBank.Term();
	m_AmbientSoundInstanceBank.Term();
	m_3DSoundInstanceBank.Term();

	m_h3DListener = DNULL;
	VEC_INIT(m_vListenerPosition);
	VEC_INIT(m_vLastListenerPosition);
	VEC_INIT(m_vListenerVelocity);
	VEC_SET(m_vListenerForward, 0.0f, 0.0f, 1.0f);
	VEC_SET(m_vListenerRight, 1.0f, 0.0f, 0.0f);
	VEC_SET(m_vListenerUp, 0.0f, 1.0f, 0.0f);

	m_bListenerInClient = TRUE;

	m_nNumSoundsHeard = 0;

	memset(m_SoundInstanceList, 0, SOUNDMGR_MAXSOUNDINSTANCES * sizeof(CSoundInstance *));
	m_dwNumSoundInstances = 0;

	m_hThread = DNULL;
	m_bStopThread = FALSE;
	m_dwThreadSleepTime = 0;
	m_dwThreadExitTimeout = 0;
	m_dwThreadID = 0;

	m_bConvert16to8 = FALSE;

	m_fMinStreamTime = 0.5f;
	m_fDistanceFactor = 1.0f;

	m_bSWReverb = FALSE;
	m_b3DReverb = FALSE;
	m_fReverbVolume = 0.0f;

	m_dwReverbAcoustics = REVERB_ACOUSTICS_GENERIC;

	m_fReverbReflectTime = 0.0f;
	m_fReverbDecayTime = 0.1f;
	m_fReverbDamping = 1.0f;

	m_bDigitalHandleReleased = FALSE;
	m_bReacquireDigitalHandle = FALSE;

	m_dwCurTime = 0;
	m_dwCommitTime = 0;
	m_bCommitChanges = DFALSE;

	m_bValid = FALSE;
	m_bEnabled = FALSE;
}

CSoundMgr::~CSoundMgr()
{
	Term();
	ReleaseProviderList(m_p3DProviderList);
	m_p3DProviderList = DNULL;
}

void CSoundMgr::SetPreferences()
{
	AIL_lock();
	AIL_set_preference(AIL_ENABLE_MMX_SUPPORT, TRUE);
	AIL_set_preference(DIG_USE_WAVEOUT, FALSE);
	AIL_set_preference(DIG_PREFERENCE_33, TRUE);
	AIL_set_preference(DIG_REVERB_BUFFER_SIZE, 0x40000);
	AIL_set_preference(AIL_LOCK_PROTECTION, FALSE);
	AIL_unlock();
}

DRESULT CSoundMgr::Init(InitSoundInfo &soundInit)
{
	DDWORD nSamples, dwIndex;
	S32 nRoomType;
	BOOL bRemoveSounds;
	CSoundInstance *pSoundInstance;
	CSoundBuffer *pSoundBuffer;
	DLink *pCur;
	WAVEFORMATEX waveFormat;
	ReverbProperties reverbProperties;

	// Copy the init structure in case we have to do an auto term/init later.
	m_InitSoundInfo = soundInit;
	soundInit.m_dwResults = 0;

	bRemoveSounds = (soundInit.m_dwFlags & INITSOUNDINFOFLAG_RELOADSOUNDS) ? FALSE : TRUE;
	if (!m_dwNumSoundInstances)
		bRemoveSounds = TRUE;

	// Unload the sounds temporarily if we need to keep them around
	if (!bRemoveSounds)
	{
		if (m_bValid)
			LockThread();

		for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
		{
			pSoundInstance = m_SoundInstanceList[dwIndex];
			if (!pSoundInstance)
				continue;

			if (pSoundInstance->Unload() != DE_OK)
			{
				RemoveInstance(*pSoundInstance);
				dwIndex--;
			}
		}

		pCur = m_SoundBufferList.m_Head.m_pNext;
		while (pCur != &m_SoundBufferList.m_Head)
		{
			pSoundBuffer = (CSoundBuffer *)pCur->m_pData;
			pCur = pCur->m_pNext;
			if (!pSoundBuffer)
				continue;

			if (pSoundBuffer->Unload() != DE_OK)
			{
				RemoveBuffer(*pSoundBuffer);
			}
		}

		if (m_bValid)
			UnlockThread();
	}

	// Start fresh
	Term(bRemoveSounds);

	m_bValid = TRUE;
	m_bEnabled = TRUE;

	// Initialize MSS
	AIL_startup();
	SetPreferences();

	// Set the maximum number of sw channels
	soundInit.m_nNumSWVoices = DMIN(soundInit.m_nNumSWVoices, SOUNDMGR_MAXSOUNDINSTANCES);
	AIL_lock();
	AIL_set_preference(DIG_MIXER_CHANNELS, soundInit.m_nNumSWVoices);
	AIL_unlock();

	// Set the output format
	memset(&waveFormat, 0, sizeof(waveFormat));
	waveFormat.wFormatTag = WAVE_FORMAT_PCM;
	waveFormat.nChannels = 2;
	waveFormat.nSamplesPerSec = soundInit.m_nSampleRate;
	waveFormat.wBitsPerSample = soundInit.m_nBitsPerSample;
	waveFormat.nBlockAlign = (waveFormat.nChannels * waveFormat.wBitsPerSample) >> 3;
	waveFormat.nAvgBytesPerSec = soundInit.m_nSampleRate * waveFormat.nBlockAlign;

	m_bConvert16to8 = soundInit.m_dwFlags & INITSOUNDINFOFLAG_CONVERT16TO8;

	// Open the wave device
	AIL_lock();
	if (AIL_waveOutOpen(&m_hDigDriver, 0, WAVE_MAPPER, (LPWAVEFORMAT)&waveFormat))
	{
		AIL_unlock();
		Term();
		return DE_UNABLETOINITSOUND;
	}
	AIL_unlock();

	m_bDigitalHandleReleased = FALSE;
	m_bReacquireDigitalHandle = FALSE;

	Get3DProviderLists(m_p3DProviderList, FALSE);

	// Choose hw and 3d providers.
	if (soundInit.m_sz3DProvider[0] && Set3DProvider(soundInit.m_sz3DProvider) != DE_OK)
	{
		Term();
		return LT_NO3DSOUNDPROVIDER;
	}

	// Set the maximum number of samples for 3d
	if (m_3DProvider.m_hProvider)
	{
		AIL_lock();
		AIL_3D_provider_attribute(m_3DProvider.m_hProvider, "Maximum supported samples", &nSamples);
		AIL_unlock();

		nSamples = DMIN(nSamples, 255);
		m_nMax3DSamples = DMIN((DBYTE)nSamples, SOUNDMGR_MAXSOUNDINSTANCES);
		m_nMax3DSamples = DMIN(m_nMax3DSamples, soundInit.m_nNum3DVoices);
	}

	// Set the maximum number of samples for sw
	AIL_lock();
	nSamples = AIL_get_preference(DIG_MIXER_CHANNELS);
	AIL_unlock();
	m_nMaxSWSamples = (DBYTE)DMIN(soundInit.m_nNumSWVoices, nSamples);
	m_nMaxSWSamples = (DBYTE)DMIN(m_nMaxSWSamples, SOUNDMGR_MAXSOUNDINSTANCES - m_nMax3DSamples);

	// Precreate all the samples
	Create3DSamples();
	CreateSWSamples();

	// Create the 3d listener
	if (m_3DProvider.m_hProvider)
	{
		AIL_lock();
		m_h3DListener = AIL_open_3D_listener(m_3DProvider.m_hProvider);
		AIL_unlock();

		if (!m_h3DListener)
		{
			Term();
			return LT_NO3DSOUNDPROVIDER;
		}

		AIL_lock();
		AIL_set_3D_position(m_h3DListener, 0.0f, 0.0f, 0.0f);
		AIL_set_3D_velocity_vector(m_h3DListener, 0.0f, 0.0f, 0.0f);
		AIL_set_3D_orientation(m_h3DListener, m_vListenerForward.x, m_vListenerForward.y, m_vListenerForward.z,
			m_vListenerUp.x, m_vListenerUp.y, m_vListenerUp.z);
		AIL_unlock();

		// Check for eax support
		AIL_lock();
		AIL_3D_provider_attribute(m_3DProvider.m_hProvider, "EAX environment selection", &nRoomType);
		AIL_unlock();
		if (nRoomType != -1)
		{
			soundInit.m_dwResults |= INITSOUNDINFORESULTS_REVERB;
			m_b3DReverb = TRUE;
		}
	}

	if (bRemoveSounds)
	{
		// Initialize the lists and banks
		m_SoundBufferBank.Init(32, 32);
		m_StreamingSoundBufferBank.Init(8, 8);
		dl_InitList(&m_SoundBufferList);
		m_LocalSoundInstanceBank.Init(16, 16);
		m_AmbientSoundInstanceBank.Init(16, 16);
		m_3DSoundInstanceBank.Init(32, 32);

		memset(m_SoundInstanceList, 0, SOUNDMGR_MAXSOUNDINSTANCES * sizeof(CSoundInstance *));
		m_dwNumSoundInstances = 0;
	}
	// Reload the sounds
	else
	{
		pCur = m_SoundBufferList.m_Head.m_pNext;
		while (pCur != &m_SoundBufferList.m_Head)
		{
			pSoundBuffer = (CSoundBuffer *)pCur->m_pData;
			pCur = pCur->m_pNext;
			if (!pSoundBuffer)
				continue;

			if (pSoundBuffer->Reload() != DE_OK)
				RemoveBuffer(*pSoundBuffer);
		}

		for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
		{
			pSoundInstance = m_SoundInstanceList[dwIndex];
			if (!pSoundInstance)
				continue;

			if (pSoundInstance->Reload() != DE_OK)
			{
				RemoveInstance(*pSoundInstance);
				dwIndex--;
			}
		}
	}

	// Start the streaming thread
	m_dwThreadSleepTime = 50;
	m_bStopThread = FALSE;
	m_dwThreadExitTimeout = 60000;
	InitializeCriticalSection(&m_CriticalSection);
	m_hThread = CreateThread(DNULL, 0x2800, StreamingThreadProc, DNULL, 0, &m_dwThreadID);
	if (!m_hThread)
	{
		DeleteCriticalSection(&m_CriticalSection);
		Term();
		return DE_UNABLETOINITSOUND;
	}
	SetThreadPriority(m_hThread, THREAD_PRIORITY_HIGHEST);

	m_nNumSoundsHeard = 0;

	m_fMinStreamTime = soundInit.m_fMinStreamTime;

	if (soundInit.m_fDistanceFactor > 0.0f)
		m_fDistanceFactor = soundInit.m_fDistanceFactor;

	soundInit.m_nVolume = DMIN(soundInit.m_nVolume, 100);
	SetVolume((DBYTE)soundInit.m_nVolume);

	// Set up the reverb
	if (m_bSWReverb || m_b3DReverb)
	{
		reverbProperties.m_dwParams = REVERBPARAM_ALL;
		reverbProperties.m_fVolume = 0.0f;
		reverbProperties.m_dwAcoustics = REVERB_ACOUSTICS_GENERIC;
		reverbProperties.m_fReflectTime = 0.0f;
		reverbProperties.m_fDecayTime = 0.1f;
		reverbProperties.m_fDamping = 0.99f;
		SetReverbProperties(&reverbProperties);
	}

	m_SoundUpdatePacket.Init(MAX_PACKET_LEN, MAX_PACKET_LEN);

	AIL_lock();
	m_dwCurTime = AIL_ms_count();
	AIL_unlock();

	m_dwCommitTime = 0;
	m_bCommitChanges = DFALSE;

	return DE_OK;
}

// Streams the playing streaming sounds while the sound manager runs (OURS: name).
static DWORD WINAPI StreamingThreadProc(void *pParam)
{
	GetSoundMgr()->LockThread();

	// OURS local name: the native entry and locked loop backedge sample this stop state.
	BOOL bStopThread = GetSoundMgr()->m_bStopThread;
	while (bStopThread != TRUE)
	{
		GetSoundMgr()->UpdateStreamingSounds();

		GetSoundMgr()->UnlockThread();
		Sleep(GetSoundMgr()->GetThreadSleepTime());
		GetSoundMgr()->LockThread();
		bStopThread = GetSoundMgr()->m_bStopThread;
	}

	GetSoundMgr()->UnlockThread();

	return 0;
}

void CSoundMgr::Term(BOOL bRemoveSounds)
{
	CSoundBuffer *pSoundBuffer;
	CSoundInstance *pSoundInstance;
	DLink *pCur, *pNext;
	DDWORD dwIndex;
	DWORD dwExitCode;

	// Stop the streaming thread
	if (m_hThread)
	{
		LockThread();
		m_bStopThread = TRUE;
		UnlockThread();

		while (m_dwThreadExitTimeout > 0)
		{
			GetExitCodeThread(m_hThread, &dwExitCode);
			if (dwExitCode != STILL_ACTIVE)
				break;

			Sleep(1);
			m_dwThreadExitTimeout--;
		}

		CloseHandle(m_hThread);
		m_hThread = DNULL;
		DeleteCriticalSection(&m_CriticalSection);
	}

	if (bRemoveSounds)
	{
		// Remove all the sound instances
		for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
		{
			pSoundInstance = m_SoundInstanceList[dwIndex];
			if (pSoundInstance)
			{
				if (pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_GETHANDLE)
				{
					if (g_DebugLevel >= 2)
					{
						pSoundBuffer = pSoundInstance->GetSoundBuffer();
						if (pSoundBuffer)
							dsi_PrintToConsole("Unfreed sound handle %s", pSoundBuffer->GetFileIdent()->m_Filename);
						else
							dsi_PrintToConsole("Unfreed sound handle 0x%x", pSoundInstance);
					}
				}

				RemoveInstance(*pSoundInstance);
				dwIndex--;
			}
		}
		m_dwNumSoundInstances = 0;

		m_LocalSoundInstanceBank.Term();
		m_AmbientSoundInstanceBank.Term();
		m_3DSoundInstanceBank.Term();

		// Remove all the sound buffers
		pCur = m_SoundBufferList.m_Head.m_pNext;
		while (pCur != &m_SoundBufferList.m_Head)
		{
			pSoundBuffer = (CSoundBuffer *)pCur->m_pData;
			pNext = pCur->m_pNext;
			if (!pSoundBuffer)
				continue;

			RemoveBuffer(*pSoundBuffer);

			pCur = pNext;
		}
		dl_InitList(&m_SoundBufferList);
		m_SoundBufferBank.Term();
		m_StreamingSoundBufferBank.Term();
	}

	// Remove the samples
	Remove3DSamples();
	RemoveSWSamples();

	// Release the 3d listener
	if (m_h3DListener)
	{
		AIL_lock();
		AIL_close_3D_listener(m_h3DListener);
		AIL_unlock();
		m_h3DListener = DNULL;
	}

	// Release the providers
	if (m_3DProvider.m_hProvider)
	{
		AIL_lock();
		AIL_close_3D_provider(m_3DProvider.m_hProvider);
		AIL_unlock();
		m_3DProvider.m_hProvider = DNULL;
	}

	// Release the waveout device
	if (m_hDigDriver)
	{
		AIL_lock();
		AIL_waveOutClose(m_hDigDriver);
		AIL_unlock();
		m_hDigDriver = DNULL;
		m_bDigitalHandleReleased = FALSE;
		m_bReacquireDigitalHandle = FALSE;
	}

	AIL_shutdown();

	m_bValid = FALSE;
	m_bEnabled = FALSE;
}

void CSoundMgr::ReleaseProviderList(CProvider *pProvider)
{
	CProvider *pNextProvider;

	while (pProvider)
	{
		pNextProvider = pProvider->m_pNextProvider;
		delete pProvider;
		pProvider = pNextProvider;
	}
}

DRESULT CSoundMgr::Get3DProviderLists(CProvider *&p3DProviderList, BOOL bVerifyOpens)
{
	HPROENUM next;
	HPROVIDER hProvider;
	HDIGDRIVER hDigDriver;
	char *szName;
	CProvider *pProvider;
	DDWORD dwCaps, dwProviderID;
	S32 dwResult;

	// Check if we don't already have the lists
	if (!m_p3DProviderList)
	{
		// This could be called before sound is initialized
		if (!m_bValid)
		{
			AIL_startup();
			SetPreferences();

			AIL_lock();
			if (AIL_waveOutOpen(&hDigDriver, 0, WAVE_MAPPER, DNULL))
			{
				AIL_unlock();
				AIL_shutdown();
				return DE_ERROR;
			}
			AIL_unlock();
		}

		next = HPROENUM_FIRST;
		AIL_lock();
		while (AIL_enumerate_3D_providers(&next, &hProvider, &szName))
		{
			dwCaps = 0;

			if (strcmp(szName, "Microsoft DirectSound3D with Creative Labs EAX(TM)") == 0)
				dwProviderID = SOUND3DPROVIDERID_DS3D_HARDWARE_EAX;
			else if (strcmp(szName, "Aureal A3D Interactive(TM)") == 0)
				dwProviderID = SOUND3DPROVIDERID_A3D;
			else if (strcmp(szName, "Microsoft DirectSound3D hardware support") == 0)
				dwProviderID = SOUND3DPROVIDERID_DS3D_HARDWARE;
			else if (strcmp(szName, "Microsoft DirectSound3D software emulation") == 0)
				dwProviderID = SOUND3DPROVIDERID_DS3D_SOFTWARE;
			else if (strcmp(szName, "Intel Realistic Sound Experience(TM)") == 0)
				dwProviderID = SOUND3DPROVIDERID_INTEL_RSX;
			else if (strcmp(szName, "Miles 2D Stereo Positional Audio") == 0)
				dwProviderID = SOUND3DPROVIDERID_MILES3D;
			else
				dwProviderID = SOUND3DPROVIDERID_UNKNOWN;

			if (bVerifyOpens)
			{
				// Make sure the provider works
				if (AIL_open_3D_provider(hProvider) != M3D_NOERR)
					continue;

				// Check for eax support
				AIL_3D_provider_attribute(hProvider, "EAX environment selection", &dwResult);
				if (dwResult != -1)
					dwCaps = SOUND3DPROVIDER_CAPS_REVERB;

				AIL_close_3D_provider(hProvider);
			}

			pProvider = new CProvider;
			pProvider->m_pNextProvider = m_p3DProviderList;
			m_p3DProviderList = pProvider;
			m_p3DProviderList->m_dwCaps = dwCaps;
			m_p3DProviderList->m_dwProviderID = dwProviderID;
			pProvider->m_hProvider = hProvider;
			strncpy(pProvider->m_szProviderName, szName, _MAX_PATH);
			pProvider->m_szProviderName[_MAX_PATH] = 0;
		}
		AIL_unlock();

		if (!m_bValid)
		{
			AIL_lock();
			AIL_waveOutClose(hDigDriver);
			AIL_unlock();
			AIL_shutdown();
		}
	}

	p3DProviderList = m_p3DProviderList;

	return DE_OK;
}

DRESULT CSoundMgr::Set3DProvider(char *psz3DProviderName)
{
	CProvider *pProvider;

	if (!m_bValid)
		return DE_ERROR;

	m_3DProvider.m_hProvider = DNULL;
	pProvider = m_p3DProviderList;
	while (pProvider)
	{
		// Check if found provider
		if (strcmp(pProvider->m_szProviderName, psz3DProviderName) == 0)
		{
			m_3DProvider = *pProvider;
			break;
		}

		pProvider = pProvider->m_pNextProvider;
	}

	if (!m_3DProvider.m_hProvider)
		return DE_ERROR;

	AIL_lock();
	if (AIL_open_3D_provider(m_3DProvider.m_hProvider) != M3D_NOERR)
	{
		AIL_unlock();
		m_3DProvider.m_hProvider = DNULL;
		return DE_ERROR;
	}
	AIL_unlock();

	return DE_OK;
}

DRESULT CSoundMgr::Create3DSamples()
{
	DBYTE nSample;

	if (!m_bValid)
		return DE_ERROR;

	dl_InitList(&m_3DFreeSampleList);

	// Check if 3d is available
	if (!m_3DProvider.m_hProvider)
		return DE_ERROR;

	if (m_p3DSampleList)
	{
		Remove3DSamples();
		m_p3DSampleList = DNULL;
	}

	// Create an array of the 3D samples
	if (m_nMax3DSamples > 0)
	{
		m_p3DSampleList = new CSample[m_nMax3DSamples];

		AIL_lock();
		for (nSample = 0; nSample < m_nMax3DSamples; nSample++)
		{
			m_p3DSampleList[nSample].m_h3DSample = AIL_allocate_3D_sample_handle(m_3DProvider.m_hProvider);
			if (!m_p3DSampleList[nSample].m_h3DSample)
				break;
			AIL_set_3D_user_data(m_p3DSampleList[nSample].m_h3DSample, SAMPLE_TYPE, SAMPLETYPE_3D);
			AIL_set_3D_user_data(m_p3DSampleList[nSample].m_h3DSample, SAMPLE_LISTITEM, (S32)&m_p3DSampleList[nSample]);
			dl_AddHead(&m_3DFreeSampleList, &m_p3DSampleList[nSample].m_Link, &m_p3DSampleList[nSample]);
		}
		AIL_unlock();

		m_nNum3DSamples = nSample;
	}

	return DE_OK;
}

DRESULT CSoundMgr::Remove3DSamples()
{
	CSoundInstance *pSoundInstance;
	DBYTE nSample;

	// Check if 3d is available
	if (!m_3DProvider.m_hProvider)
		return DE_ERROR;

	// Remove the array of samples
	if (m_p3DSampleList && m_nNum3DSamples)
	{
		nSample = m_nNum3DSamples;
		while (nSample-- > 0)
		{
			// Get rid of any instance using this sample
			pSoundInstance = GetLink3DSampleSoundInstance(m_p3DSampleList[nSample].m_h3DSample);
			if (pSoundInstance)
			{
			pSoundInstance->Silence();
			}

			AIL_lock();
			AIL_release_3D_sample_handle(m_p3DSampleList[nSample].m_h3DSample);
			AIL_unlock();
		}

		delete[] m_p3DSampleList;
		m_p3DSampleList = DNULL;
		m_nNum3DSamples = 0;
	}

	return DE_OK;
}

DRESULT CSoundMgr::CreateSWSamples()
{
	DBYTE nSample;

	if (!m_bValid)
		return DE_ERROR;

	dl_InitList(&m_SWFreeSampleList);

	// Check if SW is available
	if (!m_hDigDriver)
		return DE_ERROR;

	if (m_pSWSampleList)
	{
		RemoveSWSamples();
		m_pSWSampleList = DNULL;
	}

	// Create an array of the SW samples
	if (m_nMaxSWSamples > 0)
	{
		m_pSWSampleList = new CSample[m_nMaxSWSamples];

		AIL_lock();
		for (nSample = 0; nSample < m_nMaxSWSamples; nSample++)
		{
			m_pSWSampleList[nSample].m_hSample = AIL_allocate_sample_handle(m_hDigDriver);
			if (!m_pSWSampleList[nSample].m_hSample)
				break;
			AIL_set_sample_user_data(m_pSWSampleList[nSample].m_hSample, SAMPLE_TYPE, SAMPLETYPE_SW);
			AIL_set_sample_user_data(m_pSWSampleList[nSample].m_hSample, SAMPLE_LISTITEM, (S32)&m_pSWSampleList[nSample]);
			dl_AddHead(&m_SWFreeSampleList, &m_pSWSampleList[nSample].m_Link, &m_pSWSampleList[nSample]);
		}
		AIL_unlock();

		m_nNumSWSamples = nSample;
	}

	return DE_OK;
}

DRESULT CSoundMgr::RemoveSWSamples()
{
	CSoundInstance *pSoundInstance;
	DBYTE nSample;

	// Check if SW is available
	if (!m_hDigDriver)
		return DE_ERROR;

	// Remove the array of samples
	if (m_pSWSampleList && m_nNumSWSamples)
	{
		nSample = m_nNumSWSamples;
		while (nSample-- > 0)
		{
			// Get rid of any instance using this sample
			pSoundInstance = GetLinkSampleSoundInstance(m_pSWSampleList[nSample].m_hSample);
			if (pSoundInstance)
			{
			pSoundInstance->Silence();
			}

			AIL_lock();
			AIL_release_sample_handle(m_pSWSampleList[nSample].m_hSample);
			AIL_unlock();
		}

		delete[] m_pSWSampleList;
		m_pSWSampleList = DNULL;
		m_nNumSWSamples = 0;
	}

	return DE_OK;
}

CSoundBuffer *CSoundMgr::CreateBuffer(FileIdentifier_t &fileIdent, DDWORD dwFlags)
{
	CSoundBuffer *pSoundBuffer;

	if (!m_bValid)
	{
		return DNULL;
	}

	// Check if buffer already exists
	if (fileIdent.m_pData)
	{
		// Make sure it's a sound
		if (fileIdent.m_TypeCode == TYPECODE_SOUND)
		{
			pSoundBuffer = (CSoundBuffer *)fileIdent.m_pData;
			pSoundBuffer->SetSoundBufferFlags(pSoundBuffer->GetSoundBufferFlags() | SOUNDBUFFERFLAG_TOUCHED);
			return pSoundBuffer;
		}
		else
		{
			return DNULL;
		}
	}

	// Create a new sound buffer
	if (dwFlags & SOUNDBUFFERFLAG_STREAM)
		pSoundBuffer = m_StreamingSoundBufferBank.Allocate();
	else
	pSoundBuffer = m_SoundBufferBank.Allocate();
	if (!pSoundBuffer)
	{
		return DNULL;
	}

	if (pSoundBuffer->Init(fileIdent, dwFlags) != DE_OK)
	{
		if (dwFlags & SOUNDBUFFERFLAG_STREAM)
			m_StreamingSoundBufferBank.Free((CStreamingSoundBuffer *)pSoundBuffer);
		else
		m_SoundBufferBank.Free(pSoundBuffer);
		return DNULL;
	}

	dl_AddTail(&m_SoundBufferList, pSoundBuffer->GetLink(), pSoundBuffer);

	return pSoundBuffer;
}

DRESULT CSoundMgr::RemoveBuffer(CSoundBuffer &soundBuffer)
{
	DLink *pCur;
	CSample *pSample;

	dl_RemoveAt(&m_SoundBufferList, soundBuffer.GetLink());

	if (soundBuffer.GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM)
	{
		soundBuffer.Term();
		m_StreamingSoundBufferBank.Free((CStreamingSoundBuffer *)&soundBuffer);
		return DE_OK;
	}

		// Remove any sample-buffer links
		pCur = m_3DFreeSampleList.m_Head.m_pNext;
		while (pCur != &m_3DFreeSampleList.m_Head)
		{
			pSample = (CSample *)pCur->m_pData;
			pCur = pCur->m_pNext;

			if (!pSample || !pSample->m_h3DSample)
				continue;

			if ((CSoundBuffer *)AIL_3D_user_data(pSample->m_h3DSample, SAMPLE_BUFFER) == &soundBuffer)
				AIL_set_3D_user_data(pSample->m_h3DSample, SAMPLE_BUFFER, 0);
		}

	soundBuffer.Term();
	m_SoundBufferBank.Free(&soundBuffer);

	return DE_OK;
	}

DRESULT CSoundMgr::RemoveInstance(CSoundInstance &soundInstance)
{
	DDWORD dwIndex;
	SoundType eSoundType;

	eSoundType = soundInstance.GetType();

	LockThread();

	dwIndex = soundInstance.GetListIndex();
	if (m_dwNumSoundInstances > 1 && dwIndex < m_dwNumSoundInstances - 1)
	{
		m_SoundInstanceList[dwIndex] = m_SoundInstanceList[m_dwNumSoundInstances-1];
		m_SoundInstanceList[dwIndex]->SetListIndex(dwIndex);
	}
	if (m_dwNumSoundInstances)
	{
		m_SoundInstanceList[m_dwNumSoundInstances-1] = DNULL;
		m_dwNumSoundInstances--;
	}
	soundInstance.Term();

	if (eSoundType == SOUNDTYPE_LOCAL)
	{
		m_LocalSoundInstanceBank.Free((CLocalSoundInstance *)&soundInstance);
	}
	else if (eSoundType == SOUNDTYPE_AMBIENT)
	{
		m_AmbientSoundInstanceBank.Free((CAmbientSoundInstance *)&soundInstance);
	}
	else if (eSoundType == SOUNDTYPE_3D)
	{
		m_3DSoundInstanceBank.Free((C3DSoundInstance *)&soundInstance);
	}

	UnlockThread();

	return DE_OK;
}

DRESULT CSoundMgr::StopAllSounds()
{
	DDWORD nIndex;
	CSoundInstance *pSoundInstance;

	for (nIndex = 0; nIndex < m_dwNumSoundInstances; nIndex++)
	{
		pSoundInstance = m_SoundInstanceList[nIndex];
		if (!pSoundInstance)
			continue;

		pSoundInstance->Stop();
	}

	return DE_OK;
}

CSoundInstance *CSoundMgr::FindSoundInstance(HSOUNDDE hSound, BOOL bClientSound)
{
	CSoundInstance *pSoundInstance;
	DDWORD dwIndex;

	if (!hSound)
		return DNULL;

	if (bClientSound)
	{
		pSoundInstance = (CSoundInstance *)hSound;
		if (pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_CLIENT)
			return pSoundInstance;
	}
	else
	{
		// Look for sound handle in sound instance list
		for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
		{
			pSoundInstance = m_SoundInstanceList[dwIndex];
			if (!pSoundInstance)
				continue;

			if (pSoundInstance->GetHSoundDE() == hSound)
				if (!(pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_CLIENT))
					return pSoundInstance;
		}
	}

	// Didn't find it
	return DNULL;
}

DRESULT CSoundMgr::Update()
{
	DDWORD dwIndex, dwSearchIndex;
	CSoundInstance *pSoundInstance, *pSearchSoundInstance;
	HSAMPLE hSample;
	H3DSAMPLE h3DSample;
	DObject *pClientObject = DNULL;
	DDWORD dwFrameTime, dwCurTime;
	DVector vTemp, vTemp2;

	if (!m_bValid || !m_bEnabled)
	{
		return DE_ERROR;
	}

	// Sometimes it takes a while to get the digital handle back
	if (m_bDigitalHandleReleased && m_bReacquireDigitalHandle)
		ReacquireDigitalHandle();

	// Clear the sound update packet so we start fresh.
	m_SoundUpdatePacket.ResetWrite();

	// Update the timer
	AIL_lock();
	dwCurTime = AIL_ms_count();
	AIL_unlock();

	dwFrameTime = dwCurTime - m_dwCurTime;

	// See if it's time to commit all the sound changes
	if (dwCurTime > m_dwCommitTime)
	{
		m_bCommitChanges = DTRUE;
		m_dwCommitTime = dwCurTime + COMMITTIME;
	}

	// If the listener is inside the client, then use the client object's position and orientation...
	if (m_bListenerInClient)
	{
		if (g_pClientMgr->m_pCurShell)
			pClientObject = g_pClientMgr->m_pCurShell->m_pFrameClientObject;
		if (pClientObject)
		{
			VEC_COPY(m_vListenerPosition, pClientObject->m_Pos);
			quat_GetVectors((float *)&pClientObject->m_Rotation,
				(float*)&m_vListenerRight, (float*)&m_vListenerUp, (float*)&m_vListenerForward);
		}
		else
		{
			VEC_INIT(m_vListenerPosition);
			VEC_SET(m_vListenerRight, 1.0f, 0.0f, 0.0f);
			VEC_SET(m_vListenerUp, 0.0f, 1.0f, 0.0f);
			VEC_SET(m_vListenerForward, 0.0f, 0.0f, 1.0f);
		}
	}

	// Update listener position and velocity
	if (dwFrameTime > 0)
	{
		VEC_SUB(m_vListenerVelocity, m_vListenerPosition, m_vLastListenerPosition);
		VEC_MULSCALAR(m_vListenerVelocity, m_vListenerVelocity, m_fDistanceFactor / (float)dwFrameTime);
	}
	else
	{
		VEC_INIT(m_vListenerVelocity);
	}
	VEC_COPY(m_vLastListenerPosition, m_vListenerPosition);

	// Set the listener orientation
	if (m_h3DListener && m_bCommitChanges)
	{
		AIL_lock();
		AIL_3D_orientation(m_h3DListener, &vTemp.x, &vTemp.y, &vTemp.z, &vTemp2.x, &vTemp2.y, &vTemp2.z);
		if (VEC_DISTSQR(vTemp, m_vListenerForward) > 0.001f || VEC_DISTSQR(vTemp2, m_vListenerUp) > 0.001f)
			AIL_set_3D_orientation(m_h3DListener, m_vListenerForward.x, m_vListenerForward.y, m_vListenerForward.z,
				m_vListenerUp.x, m_vListenerUp.y, m_vListenerUp.z);
		AIL_unlock();
	}

	// Start off with no sounds heard
	m_nNumSoundsHeard = 0;
	// Check if no sounds are waiting
	if (!m_dwNumSoundInstances)
		return DE_OK;

	// Preupdate the sounds
	for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
	{
		pSoundInstance = m_SoundInstanceList[dwIndex];
		if (!pSoundInstance)
			continue;

		if (pSoundInstance->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_DONE)
			continue;

		pSoundInstance->Preupdate(m_vListenerPosition);
		// Check if sound is within ear shot...
		if (!(pSoundInstance->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_EARSHOT))
		{
			pSoundInstance->Silence();
		}
	}

	if (m_dwNumSoundInstances > 1)
	{
		LockThread();

		qsort(m_SoundInstanceList, m_dwNumSoundInstances, sizeof(CSoundInstance *), CompareSoundInstances);

		// Reset the indices
		for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
		{
			pSoundInstance = m_SoundInstanceList[dwIndex];
			if (!pSoundInstance)
			{
				m_dwNumSoundInstances = dwIndex;
				break;
			}

			// The sort messes up the indices, so this needs to happen
			pSoundInstance->SetListIndex(dwIndex);
		}

		UnlockThread();
	}

	// Give sounds channel samples based on priority
	for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
	{
		pSoundInstance = m_SoundInstanceList[dwIndex];

		if (pSoundInstance->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_DONE)
			continue;

		if (!(pSoundInstance->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_EARSHOT))
			continue;

		// Check if sound already has a sample channel
		if (pSoundInstance->GetSample() || pSoundInstance->Get3DSample())
			continue;

		if (!pSoundInstance->CanPlay())
			continue;

		// Check if sample needs reverb or is 3d.
		if (!(pSoundInstance->GetSoundBuffer()->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM) &&
			(pSoundInstance->GetType() == SOUNDTYPE_3D || (m_b3DReverb && (pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_REVERB))))
		{
			// Try to get a free 3d sample
			h3DSample = GetFree3DSample();
			if (h3DSample && pSoundInstance->Set3DSample(h3DSample) == DE_OK)
			continue;
		}

		// Try to get a free sw sample
		hSample = GetFreeSWSample();
		if (hSample && pSoundInstance->SetSample(hSample) == DE_OK)
			continue;

		// Find the lowest priority sound with a sample and snag it
		for (dwSearchIndex = m_dwNumSoundInstances - 1; dwSearchIndex > dwIndex; dwSearchIndex--)
		{
			pSearchSoundInstance = m_SoundInstanceList[dwSearchIndex];

			// Check if it has a regular sample
			if (pSearchSoundInstance->GetSample())
					{
						pSearchSoundInstance->Silence();
				hSample = GetFreeSWSample();
				if (hSample)
					pSoundInstance->SetSample(hSample);
						break;
					}

			// Check if it has a 3d sample and the new sound is a non-streaming 3d sound
			if (pSearchSoundInstance->Get3DSample() && pSoundInstance->GetType() == SOUNDTYPE_3D &&
				!(pSoundInstance->GetSoundBuffer()->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM))
			{
				pSearchSoundInstance->Silence();
				h3DSample = GetFree3DSample();
				if (h3DSample)
					pSoundInstance->Set3DSample(h3DSample);
				break;
			}
		}
	}

	// Update the instances
	for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
	{
		pSoundInstance = m_SoundInstanceList[dwIndex];

		// Only update the output on sounds with channel samples
		if (pSoundInstance->Get3DSample() || pSoundInstance->GetSample())
		{
			m_nNumSoundsHeard++;
			pSoundInstance->UpdateOutput(dwFrameTime);
		}

		// If the sound has finished playing, it can be removed if it doesn't have a handle...
		if (!pSoundInstance->UpdateTimer(dwFrameTime))
		{
			pSoundInstance->Stop();

			// If the sound doesn't have a handle, or isn't being controlled by the server, then we can remove it.
			// Otherwise, the user will remove it, or the server will.
			if (!(pSoundInstance->GetPlaySoundFlags() & (PLAYSOUND_GETHANDLE | PLAYSOUND_TIME | PLAYSOUND_TIMESYNC | PLAYSOUND_ATTACHED | PLAYSOUND_LOOP)))
			{
				RemoveInstance(*pSoundInstance);
				dwIndex--;
			}
			// If the server needs to know when this sound is done, then tell it, but keep the instance around
			else if (!(pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_CLIENT) &&
				(pSoundInstance->GetPlaySoundFlags() & (PLAYSOUND_TIME | PLAYSOUND_TIMESYNC | PLAYSOUND_ATTACHED)) &&
				!(pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_LOOP))
			{
				m_SoundUpdatePacket.WriteWord((D_WORD)pSoundInstance->GetHSoundDE());
			}
		}
	}

	// Stream the streaming sounds
	LockThread();
	UpdateStreamingSounds();
	UnlockThread();

	// Update the timer
	m_dwCurTime = dwCurTime;
	m_bCommitChanges = DFALSE;

	return DE_OK;
}

void CSoundMgr::SetVolume(DBYTE nVolume)
{
	if (!m_bValid || !m_hDigDriver)
		return;

	nVolume = DMIN(100, nVolume);

	AIL_lock();
	AIL_set_digital_master_volume(m_hDigDriver, (DBYTE)((float)nVolume * 1.27f));
	AIL_unlock();
}

int CSoundMgr::CompareSoundInstances(const void *pElem1, const void *pElem2)
{
	CSoundInstance *pSoundInstance1, *pSoundInstance2;
	int nTimePlaying1, nTimePlaying2;

	pSoundInstance1 = *(CSoundInstance **)pElem1;
	pSoundInstance2 = *(CSoundInstance **)pElem2;

	// Null pointers are considered low order
	if (pSoundInstance1)
	{
		if (!pSoundInstance2)
			return -1;
	}
	else if (pSoundInstance2)
		return 1;
	else
		return 0;

	// Local sounds have highest priority of all, and go before all non-local sounds in list
	if (pSoundInstance1->GetType() == SOUNDTYPE_LOCAL)
	{
		if (pSoundInstance2->GetType() != SOUNDTYPE_LOCAL)
			return -1;
	}
	else if (pSoundInstance2->GetType() == SOUNDTYPE_LOCAL)
		return 1;

	// If sound has higher priority, then insert it before the test sound
	if (pSoundInstance1->GetModifiedPriority() > pSoundInstance2->GetModifiedPriority())
		return -1;

	// Check if sounds have equal priority
	if (pSoundInstance1->GetModifiedPriority() == pSoundInstance2->GetModifiedPriority())
	{
		// Playing sounds have a slightly higher priority than non-playing
		if (pSoundInstance1->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_PLAYING)
		{
			if (!(pSoundInstance2->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_PLAYING))
				return -1;
		}
		else if (pSoundInstance2->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_PLAYING)
			return 1;

		if (!pSoundInstance1->GetSoundBuffer() || !pSoundInstance2->GetSoundBuffer())
			return 0;

		// Get the amount of time the sound has been alive.  If there is a pre-delay, then it has low priority
		nTimePlaying1 = pSoundInstance1->GetSoundBuffer()->GetDuration() - pSoundInstance1->GetTimer();
		if (nTimePlaying1 < 0)
			return 1;

		// Get the amount of time the sound has been alive.  If there is a pre-delay, then it has low priority
		nTimePlaying2 = pSoundInstance2->GetSoundBuffer()->GetDuration() - pSoundInstance2->GetTimer();
		if (nTimePlaying2 < 0)
			return -1;

		// Neither sound is playing.  Give priority to newest sound.
		if (nTimePlaying1 < nTimePlaying2)
			return -1;
		else if (nTimePlaying1 > nTimePlaying2)
			return 1;
		else
			return 0;
	}

	return 1;
}

DBYTE CSoundMgr::GetVolume()
{
	DDWORD nVolume;

	if (!m_bValid || !m_hDigDriver)
		return 0;

	AIL_lock();
	nVolume = AIL_digital_master_volume(m_hDigDriver);
	AIL_unlock();

	nVolume = (DBYTE)((float)nVolume * (100.0f / 127.0f));
	return (DBYTE)nVolume;
}

DRESULT CSoundMgr::PlaySound(PlaySoundInfo &playSoundInfo, FileIdentifier_t &fileIdent, DDWORD dwOffsetTime)
{
	CSoundBuffer *pSoundBuffer;
	CSoundInstance *pSoundInstance;
	SoundType eType;
	DRESULT nError;
	DDWORD dwBufferFlags;

	// If client side sound, then initialize the handle just in case it fails
	if (playSoundInfo.m_dwFlags & PLAYSOUND_CLIENT)
		playSoundInfo.m_hSound = DNULL;

	// Make sure it was initialized
	if (!m_bValid)
	{
		return DE_ERROR;
	}

	// Check if turned off
	if (!m_bEnabled)
	{
		return DE_OK;
	}

	// Get the sound buffer for this file
	dwBufferFlags = 0;
	if (playSoundInfo.m_dwFlags & PLAYSOUND_FILESTREAM)
		dwBufferFlags = SOUNDBUFFERFLAG_STREAM;
	pSoundBuffer = CreateBuffer(fileIdent, dwBufferFlags);
	if (!pSoundBuffer)
	{
		return DE_ERROR;
	}

	// Play sound in the player's head, if global local sound, or client local sound and listener is in client...
	if (((playSoundInfo.m_dwFlags & PLAYSOUND_CLIENTLOCAL) && m_bListenerInClient) ||
		(!(playSoundInfo.m_dwFlags & PLAYSOUND_AMBIENT) && !(playSoundInfo.m_dwFlags & PLAYSOUND_3D)))
	{
		pSoundInstance = m_LocalSoundInstanceBank.Allocate();
	}
	else if (playSoundInfo.m_dwFlags & PLAYSOUND_AMBIENT)
	{
		pSoundInstance = m_AmbientSoundInstanceBank.Allocate();
	}
	else
	{
		pSoundInstance = m_3DSoundInstanceBank.Allocate();
	}

	if (!pSoundInstance)
	{
		return DE_ERROR;
	}

	LockThread();

	// Initialize the sound
	nError = pSoundInstance->Init(*pSoundBuffer, playSoundInfo, dwOffsetTime);

	if (nError == DE_OK)
	{
		// Make sure there is room
		if (m_dwNumSoundInstances < SOUNDMGR_MAXSOUNDINSTANCES)
		{
			m_SoundInstanceList[m_dwNumSoundInstances] = pSoundInstance;
			pSoundInstance->SetListIndex(m_dwNumSoundInstances);
			m_dwNumSoundInstances++;
		}
		else
			nError = DE_ERROR;
	}

	UnlockThread();

	if (nError != DE_OK)
	{
		eType = pSoundInstance->GetType();
		pSoundInstance->Term();
		if (eType == SOUNDTYPE_LOCAL)
			m_LocalSoundInstanceBank.Free((CLocalSoundInstance *)pSoundInstance);
		if (eType == SOUNDTYPE_AMBIENT)
			m_AmbientSoundInstanceBank.Free((CAmbientSoundInstance *)pSoundInstance);
		if (eType == SOUNDTYPE_3D)
			m_3DSoundInstanceBank.Free((C3DSoundInstance *)pSoundInstance);
	}

	return nError;
}

DRESULT CSoundMgr::LinkSampleSoundInstance(HSAMPLE hSample, CSoundInstance *pSoundInstance)
{
	if (!hSample)
		return DE_ERROR;

	AIL_lock();
	AIL_set_sample_user_data(hSample, SAMPLE_INSTANCE, (S32)pSoundInstance);
	AIL_unlock();

	return DE_OK;
}

CSoundInstance *CSoundMgr::GetLinkSampleSoundInstance(HSAMPLE hSample)
{
	CSoundInstance *pSoundInstance;

	if (!hSample)
		return DNULL;

	AIL_lock();
	pSoundInstance = (CSoundInstance *)AIL_sample_user_data(hSample, SAMPLE_INSTANCE);
	AIL_unlock();

	return pSoundInstance;
}

DRESULT CSoundMgr::Link3DSampleSoundInstance(H3DSAMPLE h3DSample, CSoundInstance *pSoundInstance)
{
	if (!h3DSample)
		return DE_ERROR;

	AIL_lock();
	AIL_set_3D_user_data(h3DSample, SAMPLE_INSTANCE, (S32)pSoundInstance);
	AIL_unlock();

	return DE_OK;
}

CSoundInstance *CSoundMgr::GetLink3DSampleSoundInstance(H3DSAMPLE h3DSample)
{
	CSoundInstance *pSoundInstance;

	if (!h3DSample)
		return DNULL;

	AIL_lock();
	pSoundInstance = (CSoundInstance *)AIL_3D_user_data(h3DSample, SAMPLE_INSTANCE);
	AIL_unlock();

	return pSoundInstance;
}

HSAMPLE CSoundMgr::GetFreeSWSample()
{
	DLink *pLink;
	CSample *pSample;

	if (m_SWFreeSampleList.m_nElements > 0)
	{
		pLink = m_SWFreeSampleList.m_Head.m_pNext;
		dl_RemoveAt(&m_SWFreeSampleList, pLink);
		dl_TieOff(pLink);
		pSample = (CSample *)pLink->m_pData;

		return pSample->m_hSample;
	}

	return DNULL;
}

H3DSAMPLE CSoundMgr::GetFree3DSample()
{
	DLink *pLink;
	CSample *pSample;

	if (m_3DFreeSampleList.m_nElements > 0)
	{
		pLink = m_3DFreeSampleList.m_Head.m_pNext;
		dl_RemoveAt(&m_3DFreeSampleList, pLink);
		dl_TieOff(pLink);
		pSample = (CSample *)pLink->m_pData;

		return pSample->m_h3DSample;
			}

	return DNULL;
		}

void CSoundMgr::ReleaseSWSample(HSAMPLE hSample)
{
	CSample *pSample;

	LinkSampleSoundInstance(hSample, DNULL);

	AIL_lock();
	pSample = (CSample *)AIL_sample_user_data(hSample, SAMPLE_LISTITEM);
	AIL_unlock();

	if (pSample)
		dl_AddTail(&m_SWFreeSampleList, &pSample->m_Link, pSample);
}

void CSoundMgr::Release3DSample(H3DSAMPLE h3DSample)
{
	CSample *pSample;

	Link3DSampleSoundInstance(h3DSample, DNULL);

	AIL_lock();
	pSample = (CSample *)AIL_3D_user_data(h3DSample, SAMPLE_LISTITEM);
	AIL_unlock();

	if (pSample)
		dl_AddTail(&m_3DFreeSampleList, &pSample->m_Link, pSample);
}

void CSoundMgr::UpdateStreamingSounds()
{
	DDWORD dwIndex;
	CSoundInstance *pSoundInstance;

	if (!m_bValid || !m_bEnabled)
		return;

		for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
		{
			pSoundInstance = m_SoundInstanceList[dwIndex];
			if (!pSoundInstance)
				continue;

		if (!pSoundInstance->GetSoundBuffer())
			continue;

		if (!(pSoundInstance->GetSoundBuffer()->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM))
			continue;

		if (!(pSoundInstance->GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_PLAYING))
			continue;

	if (!pSoundInstance->GetSample())
			continue;

		pSoundInstance->UpdateStreamingOutput();
	}
}

DRESULT CSoundMgr::UntagAllSoundBuffers()
{
	DLink *pCur, *pNext;
	CSoundBuffer *pSoundBuffer;

	if (!m_bValid)
		return DE_ERROR;

	// Untag the sounds...
	pCur = m_SoundBufferList.m_Head.m_pNext;
	while (pCur != &m_SoundBufferList.m_Head)
	{
		pNext = pCur->m_pNext;
			pSoundBuffer = (CSoundBuffer *)pCur->m_pData;
		pSoundBuffer->SetSoundBufferFlags(pSoundBuffer->GetSoundBufferFlags() & ~SOUNDBUFFERFLAG_TOUCHED);
		pCur = pNext;
	}

	return DE_OK;
}

DRESULT CSoundMgr::RemoveAllUntaggedSoundBuffers()
{
	CSoundBuffer *pSoundBuffer;
	CSoundInstance *pSoundInstance;
	DLink *pCurSound;
	int nIndex;

	if (!m_bValid)
		return DE_ERROR;

	// Remove all sounds except client sounds with handles
	for (nIndex = 0; nIndex < (int)m_dwNumSoundInstances; nIndex++)
	{
		pSoundInstance = m_SoundInstanceList[nIndex];
		if (!pSoundInstance)
			continue;

		if ((pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_GETHANDLE) && (pSoundInstance->GetPlaySoundFlags() & PLAYSOUND_CLIENT))
			continue;

		RemoveInstance(*pSoundInstance);
		nIndex--;
	}

	// Remove unused sound buffers
	pCurSound = m_SoundBufferList.m_Head.m_pNext;
	while (pCurSound != &m_SoundBufferList.m_Head)
	{
		pSoundBuffer = (CSoundBuffer *)pCurSound->m_pData;
		pCurSound = pCurSound->m_pNext;

		if (!pSoundBuffer)
			continue;

		// Check if not tagged
		if (!(pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_TOUCHED))
		{
			// Check if there are any sound instances using the buffer
			if (pSoundBuffer->GetInstanceList()->m_nElements == 0)
			{
				RemoveBuffer(*pSoundBuffer);
			}
		}
	}

	return DE_OK;
}

DRESULT CSoundMgr::SetListener(BOOL bListenerInClient, DVector *pvListenerPos, DVector *pvListenerForward, DVector *pvListenerRight, BOOL bTeleport)
{
	m_bListenerInClient = bListenerInClient;

	if (!m_bValid || !m_bEnabled)
		return DE_ERROR;

	if (!m_bListenerInClient)
	{
		if (pvListenerPos)
		{
			// Update listener position and velocity
			VEC_COPY(m_vListenerPosition, *pvListenerPos);
			if (bTeleport)
			{
				VEC_COPY(m_vLastListenerPosition, *pvListenerPos);
			}
		}

		if (pvListenerForward)
		{
			VEC_COPY(m_vListenerForward, *pvListenerForward);
		}
		if (pvListenerRight)
		{
			VEC_COPY(m_vListenerRight, *pvListenerRight);
		}
		if (pvListenerForward && pvListenerRight)
		{
			VEC_CROSS(m_vListenerUp, *pvListenerForward, *pvListenerRight);
		}
	}
	return DE_OK;
}

DRESULT CSoundMgr::ReleaseDigitalHandle()
{
	if (!m_hDigDriver)
		return DE_ERROR;

	if (!m_3DProvider.m_hProvider)
	{
		if (!m_bDigitalHandleReleased)
		{
			AIL_lock();
			if (!AIL_digital_handle_release(m_hDigDriver))
			{
				AIL_unlock();
				return DE_ERROR;
			}
			AIL_unlock();

			m_bDigitalHandleReleased = TRUE;
			m_bReacquireDigitalHandle = FALSE;
		}
	}
	else
	{
		Pause();
	}

	return DE_OK;
}

DRESULT CSoundMgr::ReacquireDigitalHandle()
{
	if (!m_3DProvider.m_hProvider)
	{
		if (m_bDigitalHandleReleased)
		{
			if (!m_hDigDriver)
				return DE_ERROR;

			AIL_lock();
			if (!AIL_digital_handle_reacquire(m_hDigDriver))
			{
				AIL_unlock();
				m_bReacquireDigitalHandle = TRUE;
				return DE_ERROR;
			}
			AIL_unlock();

			m_bDigitalHandleReleased = FALSE;
		}
	}
	else
	{
		Resume();
	}

	return DE_OK;
}

DRESULT CSoundMgr::Pause()
{
	DDWORD dwIndex;
	CSoundInstance *pSoundInstance;

	if (!m_bValid)
		return DE_OK;

	for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
	{
		pSoundInstance = m_SoundInstanceList[dwIndex];
		if (!pSoundInstance)
			continue;

		pSoundInstance->Pause();
	}

	return DE_OK;
}

DRESULT CSoundMgr::Resume()
{
	DDWORD dwIndex;
	CSoundInstance *pSoundInstance;

	if (!m_bValid)
		return DE_OK;

	for (dwIndex = 0; dwIndex < m_dwNumSoundInstances; dwIndex++)
	{
		pSoundInstance = m_SoundInstanceList[dwIndex];
		if (!pSoundInstance)
			continue;

		pSoundInstance->Resume();
	}

	return DE_OK;
}

DRESULT CSoundMgr::SetReverbProperties(ReverbProperties *pReverbProperties)
{
	BOOL bChange;

	if (!m_bValid || (!m_bSWReverb && !m_b3DReverb))
		return DE_ERROR;

	bChange = FALSE;
	if (pReverbProperties->m_dwParams & REVERBPARAM_ACOUSTICS)
	{
		// Get new values and make sure they are in range
		if (pReverbProperties->m_dwAcoustics >= REVERB_ACOUSTICS_COUNT)
			pReverbProperties->m_dwAcoustics = REVERB_ACOUSTICS_GENERIC;

		if (m_dwReverbAcoustics != pReverbProperties->m_dwAcoustics)
		{
			bChange = TRUE;
			m_dwReverbAcoustics = pReverbProperties->m_dwAcoustics;
		}
	}

	if (pReverbProperties->m_dwParams & REVERBPARAM_VOLUME)
	{
		pReverbProperties->m_fVolume = DCLAMP(pReverbProperties->m_fVolume, 0.0f, 1.0f);

		if (m_fReverbVolume != pReverbProperties->m_fVolume)
		{
			bChange = TRUE;
			m_fReverbVolume = pReverbProperties->m_fVolume;
		}
	}

	if (pReverbProperties->m_dwParams & REVERBPARAM_REFLECTTIME)
		m_fReverbReflectTime = DCLAMP(pReverbProperties->m_fReflectTime, 0.0f, 5.0f);
	if (pReverbProperties->m_dwParams & REVERBPARAM_DECAYTIME)
	{
		pReverbProperties->m_fDecayTime = DCLAMP(pReverbProperties->m_fDecayTime, 0.001f, 20.0f);

		if (m_fReverbDecayTime != pReverbProperties->m_fDecayTime)
		{
			bChange = TRUE;
			m_fReverbDecayTime = pReverbProperties->m_fDecayTime;
		}
	}
	if (pReverbProperties->m_dwParams & REVERBPARAM_DAMPING)
	{
		pReverbProperties->m_fDamping = DCLAMP(pReverbProperties->m_fDamping, 0.0f, 2.0f);
		if (m_fReverbDamping != pReverbProperties->m_fDamping)
		{
			bChange = TRUE;
			m_fReverbDamping = pReverbProperties->m_fDamping;
		}
	}

	if (m_b3DReverb && bChange)
	{
		AIL_lock();
		AIL_set_3D_provider_preference(m_3DProvider.m_hProvider, "EAX environment selection", &m_dwReverbAcoustics);
		AIL_set_3D_provider_preference(m_3DProvider.m_hProvider, "EAX effect volume", &m_fReverbVolume);
		AIL_set_3D_provider_preference(m_3DProvider.m_hProvider, "EAX decay time", &m_fReverbDecayTime);
		AIL_unlock();
	}

	return DE_OK;
}

DRESULT CSoundMgr::GetReverbProperties(ReverbProperties *pReverbProperties)
{
	if (!m_bValid || (!m_bSWReverb && !m_b3DReverb))
		return DE_ERROR;

	if (pReverbProperties->m_dwParams & REVERBPARAM_ACOUSTICS)
		pReverbProperties->m_dwAcoustics = m_dwReverbAcoustics;
	if (pReverbProperties->m_dwParams & REVERBPARAM_VOLUME)
		pReverbProperties->m_fVolume = m_fReverbVolume;
	if (pReverbProperties->m_dwParams & REVERBPARAM_REFLECTTIME)
		pReverbProperties->m_fReflectTime = m_fReverbReflectTime;
	if (pReverbProperties->m_dwParams & REVERBPARAM_DECAYTIME)
		pReverbProperties->m_fDecayTime = m_fReverbDecayTime;
	if (pReverbProperties->m_dwParams & REVERBPARAM_DECAYTIME)
		pReverbProperties->m_fDamping = m_fReverbDamping;

	return DE_OK;
}
