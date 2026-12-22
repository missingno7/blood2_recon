// Miles Sound System (MSS32.DLL) declarations used by the Blood II 2.1 client sound code.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT the RAD Game Tools mss.h and NOT original
// Monolith source. Third-party API (Miles is out of scope as source: docs/GOALS.md section 8); only the
// declarations the LT1 sound manager calls are listed.
// Seed: AVP2-Reconstructed include/mss.h (the Talon subset of the Miles 6 mss.h).
// Blood II evidence: the Client.exe import table (mss32.dll, decorated __stdcall names such as
//   _AIL_waveOutOpen@16, _AIL_set_3D_provider_preference@12) fixes every parameter-block size below;
//   preference numbers are the values the image passes to AIL_set_preference / AIL_get_preference.
// LT1-vs-seed: no MSS_auto_cleanup (Blood II calls AIL_startup directly); AIL_set_3D_provider_preference,
//   AIL_set_3D_sample_offset and the streaming-buffer calls are Blood II imports; the Talon filter / stream
//   API is not imported by Blood II.
#ifndef __MSS_H__
#define __MSS_H__

#include <windows.h>
#include <mmsystem.h>

typedef signed char		S8;
typedef unsigned char	U8;
typedef short			S16;
typedef unsigned short	U16;
typedef long			S32;
typedef unsigned long	U32;
typedef float			F32;

#define AILCALL		__stdcall
#define DXDEC		extern "C" __declspec(dllimport)

typedef void *	HSAMPLE;
typedef void *	H3DSAMPLE;
typedef void *	H3DPOBJECT;
typedef void *	HDIGDRIVER;
typedef U32		HPROVIDER;
typedef U32		HPROENUM;

#define HPROENUM_FIRST		0

// AIL_set_preference
#define DIG_MIXER_CHANNELS			1
#define DIG_USE_WAVEOUT				15
#define AIL_LOCK_PROTECTION			18
#define AIL_ENABLE_MMX_SUPPORT		27
#define DIG_PREFERENCE_33			33		// OURS: name unknown (Blood II sets it to 1 in SetPreferences)
#define DIG_REVERB_BUFFER_SIZE		40

#define M3D_NOERR			0

// Sample formats (AIL_set_sample_type)
#define DIG_F_MONO_8		0
#define DIG_F_MONO_16		1
#define DIG_F_STEREO_8		2
#define DIG_F_STEREO_16		3

typedef struct
{
	S32		format;
	void const *data_ptr;
	U32		data_len;
	U32		rate;
	S32		bits;
	S32		channels;
	U32		samples;
	U32		block_size;
	void const *initial_ptr;
} AILSOUNDINFO;

// System
DXDEC S32		AILCALL AIL_startup(void);
DXDEC void		AILCALL AIL_shutdown(void);
DXDEC void		AILCALL AIL_lock(void);
DXDEC void		AILCALL AIL_unlock(void);
DXDEC S32		AILCALL AIL_set_preference(U32 number, S32 value);
DXDEC S32		AILCALL AIL_get_preference(U32 number);
DXDEC U32		AILCALL AIL_ms_count(void);

// Digital driver
DXDEC S32		AILCALL AIL_waveOutOpen(HDIGDRIVER *drvr, LPHWAVEOUT *lphWaveOut, S32 wDeviceID, LPWAVEFORMAT lpFormat);
DXDEC void		AILCALL AIL_waveOutClose(HDIGDRIVER drvr);
DXDEC S32		AILCALL AIL_digital_handle_release(HDIGDRIVER drvr);
DXDEC S32		AILCALL AIL_digital_handle_reacquire(HDIGDRIVER drvr);
DXDEC void		AILCALL AIL_set_digital_master_volume(HDIGDRIVER dig, S32 master_volume);
DXDEC S32		AILCALL AIL_digital_master_volume(HDIGDRIVER dig);

// 2D samples
DXDEC HSAMPLE	AILCALL AIL_allocate_sample_handle(HDIGDRIVER dig);
DXDEC void		AILCALL AIL_release_sample_handle(HSAMPLE S);
DXDEC void		AILCALL AIL_init_sample(HSAMPLE S);
DXDEC void		AILCALL AIL_set_sample_address(HSAMPLE S, void const *start, U32 len);
DXDEC void		AILCALL AIL_set_sample_type(HSAMPLE S, S32 format, U32 flags);
DXDEC void		AILCALL AIL_set_sample_playback_rate(HSAMPLE S, S32 playback_rate);
DXDEC void		AILCALL AIL_set_sample_volume(HSAMPLE S, S32 volume);
DXDEC void		AILCALL AIL_set_sample_pan(HSAMPLE S, S32 pan);
DXDEC S32		AILCALL AIL_sample_volume(HSAMPLE S);
DXDEC S32		AILCALL AIL_sample_pan(HSAMPLE S);
DXDEC void		AILCALL AIL_set_sample_user_data(HSAMPLE S, U32 index, S32 value);
DXDEC S32		AILCALL AIL_sample_user_data(HSAMPLE S, U32 index);
DXDEC void		AILCALL AIL_end_sample(HSAMPLE S);
DXDEC void		AILCALL AIL_resume_sample(HSAMPLE S);
DXDEC void		AILCALL AIL_set_sample_loop_count(HSAMPLE S, S32 loop_count);
DXDEC void		AILCALL AIL_set_sample_ms_position(HSAMPLE S, S32 milliseconds);
DXDEC void		AILCALL AIL_set_sample_reverb(HSAMPLE S, F32 reverb_level, F32 reverb_reflect_time, F32 reverb_decay_time);
DXDEC S32		AILCALL AIL_minimum_sample_buffer_size(HDIGDRIVER dig, S32 playback_rate, S32 format);
DXDEC S32		AILCALL AIL_sample_buffer_ready(HSAMPLE S);
DXDEC void		AILCALL AIL_load_sample_buffer(HSAMPLE S, U32 buff_num, void const *buffer, U32 len);
DXDEC void *	AILCALL AIL_register_EOS_callback(HSAMPLE S, void *EOS);

// 3D providers
DXDEC S32		AILCALL AIL_enumerate_3D_providers(HPROENUM *next, HPROVIDER *dest, char **name);
DXDEC S32		AILCALL AIL_open_3D_provider(HPROVIDER lib);
DXDEC void		AILCALL AIL_close_3D_provider(HPROVIDER lib);
DXDEC void		AILCALL AIL_3D_provider_attribute(HPROVIDER lib, char const *name, void *val);
DXDEC void		AILCALL AIL_set_3D_provider_preference(HPROVIDER lib, char const *name, void const *val);
DXDEC H3DPOBJECT AILCALL AIL_open_3D_listener(HPROVIDER lib);
DXDEC void		AILCALL AIL_close_3D_listener(H3DPOBJECT listener);

// 3D objects
DXDEC void		AILCALL AIL_set_3D_position(H3DPOBJECT obj, F32 X, F32 Y, F32 Z);
DXDEC void		AILCALL AIL_set_3D_velocity_vector(H3DPOBJECT obj, F32 dX_per_ms, F32 dY_per_ms, F32 dZ_per_ms);
DXDEC void		AILCALL AIL_set_3D_orientation(H3DPOBJECT obj, F32 X_face, F32 Y_face, F32 Z_face, F32 X_up, F32 Y_up, F32 Z_up);
DXDEC void		AILCALL AIL_3D_position(H3DPOBJECT obj, F32 *X, F32 *Y, F32 *Z);
DXDEC void		AILCALL AIL_3D_velocity(H3DPOBJECT obj, F32 *dX_per_ms, F32 *dY_per_ms, F32 *dZ_per_ms);
DXDEC void		AILCALL AIL_3D_orientation(H3DPOBJECT obj, F32 *X_face, F32 *Y_face, F32 *Z_face, F32 *X_up, F32 *Y_up, F32 *Z_up);
DXDEC void		AILCALL AIL_set_3D_user_data(H3DPOBJECT obj, U32 index, S32 value);
DXDEC S32		AILCALL AIL_3D_user_data(H3DPOBJECT obj, U32 index);

// 3D samples
DXDEC H3DSAMPLE	AILCALL AIL_allocate_3D_sample_handle(HPROVIDER lib);
DXDEC void		AILCALL AIL_release_3D_sample_handle(H3DSAMPLE S);
DXDEC void		AILCALL AIL_resume_3D_sample(H3DSAMPLE S);
DXDEC void		AILCALL AIL_end_3D_sample(H3DSAMPLE S);
DXDEC S32		AILCALL AIL_set_3D_sample_info(H3DSAMPLE S, AILSOUNDINFO const *info);
DXDEC void		AILCALL AIL_set_3D_sample_volume(H3DSAMPLE S, S32 volume);
DXDEC void		AILCALL AIL_set_3D_sample_offset(H3DSAMPLE S, U32 offset);
DXDEC void		AILCALL AIL_set_3D_sample_loop_count(H3DSAMPLE S, U32 loops);
// The Miles version of 1998 takes whole distances; later versions changed them to F32 (CSoundInstance::Set3DSample converts to integers).
extern "C" __declspec(dllimport) void	AILCALL AIL_set_3D_sample_distances(H3DSAMPLE S, U32 max_front_dist, U32 min_front_dist, U32 max_back_dist, U32 min_back_dist);
DXDEC void		AILCALL AIL_set_3D_sample_preference(H3DSAMPLE S, char const *name, void const *val);

#endif  // __MSS_H__
