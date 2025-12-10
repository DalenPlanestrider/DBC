#ifndef DBC_LIB_ALSA_H
#define DBC_LIB_ALSA_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_ALSA_PRESENT
//block 0
#include <alsa/asoundlib.h>

#if !DBC_LIBRARY_ALSA_STATIC
typedef int (*PFN_snd_pcm_open)(snd_pcm_t** pcm, const char* name, snd_pcm_stream_t stream, int mode);
typedef int (*PFN_snd_pcm_set_params)(snd_pcm_t* pcm, snd_pcm_format_t format, snd_pcm_access_t access, unsigned int channels, unsigned int rate, int soft_resample, unsigned int latency);
typedef int (*PFN_snd_pcm_close)(snd_pcm_t* pcm);
typedef snd_pcm_sframes_t (*PFN_snd_pcm_writei)(snd_pcm_t* pcm, const void* buffer, snd_pcm_uframes_t size);
typedef int (*PFN_snd_card_next)(int* card);
typedef int (*PFN_snd_ctl_open)(snd_ctl_t** ctl, const char* name, int mode);
typedef int (*PFN_snd_ctl_card_info)(snd_ctl_t* ctl, snd_ctl_card_info_t* info);
typedef void (*PFN_snd_pcm_info_set_device)(snd_pcm_info_t* obj, unsigned int val);
typedef void (*PFN_snd_pcm_info_set_subdevice)(snd_pcm_info_t* obj, unsigned int val);
typedef void (*PFN_snd_pcm_info_set_stream)(snd_pcm_info_t* obj, snd_pcm_stream_t val);
typedef size_t (*PFN_snd_ctl_card_info_sizeof)();
typedef size_t (*PFN_snd_pcm_info_sizeof)();
typedef int (*PFN_snd_ctl_close)(snd_ctl_t* ctl);
typedef const char* (*PFN_snd_strerror)(int errnum);
typedef int (*PFN_snd_ctl_pcm_next_device)(snd_ctl_t* ctl, int* device);
typedef const char* (*PFN_snd_ctl_card_info_get_id)(const snd_ctl_card_info_t* obj);
typedef const char* (*PFN_snd_ctl_card_info_get_name)(const snd_ctl_card_info_t* obj);
typedef const char* (*PFN_snd_pcm_info_get_id)(const snd_pcm_info_t* obj);
typedef const char* (*PFN_snd_pcm_info_get_name)(const snd_pcm_info_t* obj);
typedef int (*PFN_snd_ctl_pcm_info)(snd_ctl_t* ctl, snd_pcm_info_t* info);
typedef int (*PFN_snd_pcm_hw_params_any)(snd_pcm_t* pcm, snd_pcm_hw_params_t* params);
typedef int (*PFN_snd_pcm_hw_params_get_rate)(const snd_pcm_hw_params_t* params, unsigned int* val, int* dir);
typedef int (*PFN_snd_pcm_hw_params_get_channels)(const snd_pcm_hw_params_t* params, unsigned int* val);
typedef int (*PFN_snd_pcm_hw_params_set_rate_near)(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, unsigned int* val, int* dir);
typedef int (*PFN_snd_pcm_hw_params_set_channels_near)(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, unsigned int* val);
typedef size_t (*PFN_snd_pcm_hw_params_sizeof)();

extern PFN_snd_pcm_open __dbc_snd_pcm_open;
extern PFN_snd_pcm_set_params __dbc_snd_pcm_set_params;
extern PFN_snd_pcm_close __dbc_snd_pcm_close;
extern PFN_snd_pcm_writei __dbc_snd_pcm_writei;
extern PFN_snd_card_next __dbc_snd_card_next;
extern PFN_snd_ctl_open __dbc_snd_ctl_open;
extern PFN_snd_ctl_card_info __dbc_snd_ctl_card_info;
extern PFN_snd_pcm_info_set_device __dbc_snd_pcm_info_set_device;
extern PFN_snd_pcm_info_set_subdevice __dbc_snd_pcm_info_set_subdevice;
extern PFN_snd_pcm_info_set_stream __dbc_snd_pcm_info_set_stream;
extern PFN_snd_ctl_card_info_sizeof __dbc_snd_ctl_card_info_sizeof;
extern PFN_snd_pcm_info_sizeof __dbc_snd_pcm_info_sizeof;
extern PFN_snd_ctl_close __dbc_snd_ctl_close;
extern PFN_snd_strerror __dbc_snd_strerror;
extern PFN_snd_ctl_pcm_next_device __dbc_snd_ctl_pcm_next_device;
extern PFN_snd_ctl_card_info_get_id __dbc_snd_ctl_card_info_get_id;
extern PFN_snd_ctl_card_info_get_name __dbc_snd_ctl_card_info_get_name;
extern PFN_snd_pcm_info_get_id __dbc_snd_pcm_info_get_id;
extern PFN_snd_pcm_info_get_name __dbc_snd_pcm_info_get_name;
extern PFN_snd_ctl_pcm_info __dbc_snd_ctl_pcm_info;
extern PFN_snd_pcm_hw_params_any __dbc_snd_pcm_hw_params_any;
extern PFN_snd_pcm_hw_params_get_rate __dbc_snd_pcm_hw_params_get_rate;
extern PFN_snd_pcm_hw_params_get_channels __dbc_snd_pcm_hw_params_get_channels;
extern PFN_snd_pcm_hw_params_set_rate_near __dbc_snd_pcm_hw_params_set_rate_near;
extern PFN_snd_pcm_hw_params_set_channels_near __dbc_snd_pcm_hw_params_set_channels_near;
extern PFN_snd_pcm_hw_params_sizeof __dbc_snd_pcm_hw_params_sizeof;

#define snd_pcm_open(pcm, name, stream, mode) __dbc_snd_pcm_open(pcm, name, stream, mode)
#define snd_pcm_set_params(pcm, format, access, channels, rate, soft_resample, latency) __dbc_snd_pcm_set_params(pcm, format, access, channels, rate, soft_resample, latency)
#define snd_pcm_close(pcm) __dbc_snd_pcm_close(pcm)
#define snd_pcm_writei(pcm, buffer, size) __dbc_snd_pcm_writei(pcm, buffer, size)
#define snd_card_next(card) __dbc_snd_card_next(card)
#define snd_ctl_open(ctl, name, mode) __dbc_snd_ctl_open(ctl, name, mode)
#define snd_ctl_card_info(ctl, info) __dbc_snd_ctl_card_info(ctl, info)
#define snd_pcm_info_set_device(obj, val) __dbc_snd_pcm_info_set_device(obj, val)
#define snd_pcm_info_set_subdevice(obj, val) __dbc_snd_pcm_info_set_subdevice(obj, val)
#define snd_pcm_info_set_stream(obj, val) __dbc_snd_pcm_info_set_stream(obj, val)
#define snd_ctl_card_info_sizeof() __dbc_snd_ctl_card_info_sizeof()
#define snd_pcm_info_sizeof() __dbc_snd_pcm_info_sizeof()
#define snd_ctl_close(ctl) __dbc_snd_ctl_close(ctl)
#define snd_strerror(errnum) __dbc_snd_strerror(errnum)
#define snd_ctl_pcm_next_device(ctl, device) __dbc_snd_ctl_pcm_next_device(ctl, device)
#define snd_ctl_card_info_get_id(obj) __dbc_snd_ctl_card_info_get_id(obj)
#define snd_ctl_card_info_get_name(obj) __dbc_snd_ctl_card_info_get_name(obj)
#define snd_pcm_info_get_id(obj) __dbc_snd_pcm_info_get_id(obj)
#define snd_pcm_info_get_name(obj) __dbc_snd_pcm_info_get_name(obj)
#define snd_ctl_pcm_info(ctl, info) __dbc_snd_ctl_pcm_info(ctl, info)
#define snd_pcm_hw_params_any(pcm, params) __dbc_snd_pcm_hw_params_any(pcm, params)
#define snd_pcm_hw_params_get_rate(params, val, dir) __dbc_snd_pcm_hw_params_get_rate(params, val, dir)
#define snd_pcm_hw_params_get_channels(params, val) __dbc_snd_pcm_hw_params_get_channels(params, val)
#define snd_pcm_hw_params_set_rate_near(pcm, params, val, dir) __dbc_snd_pcm_hw_params_set_rate_near(pcm, params, val, dir)
#define snd_pcm_hw_params_set_channels_near(pcm, params, val) __dbc_snd_pcm_hw_params_set_channels_near(pcm, params, val)
#define snd_pcm_hw_params_sizeof() __dbc_snd_pcm_hw_params_sizeof()

#endif //DBC_LIBRARY_ALSA_STATIC
//end block 0

#endif //DBC_LIBRARY_ALSA_PRESENT

ErrorCode dbc_libLoadAlsa(void);
void dbc_libUnloadAlsa(void);
bool dbc_libIsLoadedAlsa(void);
bool dbc_libIsAvailableAlsa(void);
DBCLibrary* dbc_libGetRawAlsa(void);

#endif //DBC_LIBRARY_ALSA_H