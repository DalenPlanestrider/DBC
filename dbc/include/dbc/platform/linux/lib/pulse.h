#ifndef DBC_LIB_PULSE_H
#define DBC_LIB_PULSE_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_PULSE_PRESENT
//block 0
#include <pulse/pulseaudio.h>

#if !DBC_LIBRARY_PULSE_STATIC
typedef pa_context_state_t (*PFN_pa_context_get_state)(const pa_context* context);
typedef void (*PFN_pa_operation_unref)(pa_operation* op);
typedef void (*PFN_pa_mainloop_quit)(pa_mainloop* mainloop, int retval);
typedef pa_mainloop* (*PFN_pa_mainloop_new)();
typedef pa_context* (*PFN_pa_context_new)(pa_mainloop_api* mainloop, const char* name);
typedef pa_mainloop_api* (*PFN_pa_mainloop_get_api)(pa_mainloop* mainloop);
typedef void (*PFN_pa_context_set_state_callback)(pa_context* context, pa_context_notify_cb_t callback, void* userdata);
typedef int (*PFN_pa_context_connect)(pa_context* context, const char* server, pa_context_flags_t flags, const pa_spawn_api* api);
typedef int (*PFN_pa_mainloop_run)(pa_mainloop* mainloop, int* retval);
typedef void (*PFN_pa_mainloop_free)(pa_mainloop* mainloop);
typedef const char* (*PFN_pa_strerror)(int error);
typedef int (*PFN_pa_context_errno)(const pa_context* context);
typedef pa_operation* (*PFN_pa_context_get_sink_input_info_list)(pa_context* context, pa_sink_info_cb_t callback, void* userdata);
typedef pa_operation* (*PFN_pa_context_get_sink_info_list)(pa_context* context, pa_sink_info_cb_t callback, void* userdata);
typedef pa_operation* (*PFN_pa_context_get_source_info_list)(pa_context* context, pa_source_info_cb_t callback, void* userdata);
typedef void (*PFN_pa_context_unref)(pa_context* context);
typedef void (*PFN_pa_threaded_mainloop_signal)(pa_threaded_mainloop* m, int wait_for_accept);
typedef pa_threaded_mainloop* (*PFN_pa_threaded_mainloop_new)();
typedef pa_mainloop_api* (*PFN_pa_threaded_mainloop_get_api)(pa_threaded_mainloop* m);
typedef void (*PFN_pa_threaded_mainloop_free)(pa_threaded_mainloop* m);
typedef void (*PFN_pa_threaded_mainloop_lock)(pa_threaded_mainloop* m);
typedef int (*PFN_pa_threaded_mainloop_start)(pa_threaded_mainloop* m);
typedef void (*PFN_pa_threaded_mainloop_unlock)(pa_threaded_mainloop* m);
typedef void (*PFN_pa_threaded_mainloop_stop)(pa_threaded_mainloop* m);
typedef void (*PFN_pa_threaded_mainloop_wait)(pa_threaded_mainloop* m);
typedef void (*PFN_pa_context_disconnect)(pa_context* c);
typedef pa_operation_state_t (*PFN_pa_operation_get_state)(const pa_operation* o);
typedef int (*PFN_pa_stream_begin_write)(pa_stream* p, void** data, size_t* nbytes);
typedef int (*PFN_pa_stream_cancel_write)(pa_stream* p);
typedef int (*PFN_pa_stream_write)(pa_stream* p, const void* data, size_t nbytes, pa_free_cb_t free_cb, int64_t offset, pa_seek_mode_t seek);
typedef pa_sample_spec* (*PFN_pa_sample_spec_init)(pa_sample_spec* spec);
typedef pa_stream* (*PFN_pa_stream_new)(pa_context* c, const char* name, const pa_sample_spec* ss, const pa_channel_map* map);
typedef void (*PFN_pa_stream_unref)(pa_stream* s);
typedef void (*PFN_pa_stream_set_state_callback)(pa_stream* s, pa_stream_notify_cb_t cb, void* userdata);
typedef void (*PFN_pa_stream_set_write_callback)(pa_stream* p, pa_stream_request_cb_t cb, void* userdata);
typedef void (*PFN_pa_stream_set_underflow_callback)(pa_stream* p, pa_stream_notify_cb_t cb, void* userdata);
typedef int (*PFN_pa_stream_connect_playback)(pa_stream* s, const char* dev, const pa_buffer_attr* attr, pa_stream_flags_t flags, const pa_cvolume* volume, pa_stream* sync_stream);
typedef int (*PFN_pa_stream_disconnect)(pa_stream* stream);

extern PFN_pa_context_get_state __dbc_pa_context_get_state;
extern PFN_pa_operation_unref __dbc_pa_operation_unref;
extern PFN_pa_mainloop_quit __dbc_pa_mainloop_quit;
extern PFN_pa_mainloop_new __dbc_pa_mainloop_new;
extern PFN_pa_context_new __dbc_pa_context_new;
extern PFN_pa_mainloop_get_api __dbc_pa_mainloop_get_api;
extern PFN_pa_context_set_state_callback __dbc_pa_context_set_state_callback;
extern PFN_pa_context_connect __dbc_pa_context_connect;
extern PFN_pa_mainloop_run __dbc_pa_mainloop_run;
extern PFN_pa_mainloop_free __dbc_pa_mainloop_free;
extern PFN_pa_strerror __dbc_pa_strerror;
extern PFN_pa_context_errno __dbc_pa_context_errno;
extern PFN_pa_context_get_sink_input_info_list __dbc_pa_context_get_sink_input_info_list;
extern PFN_pa_context_get_sink_info_list __dbc_pa_context_get_sink_info_list;
extern PFN_pa_context_get_source_info_list __dbc_pa_context_get_source_info_list;
extern PFN_pa_context_unref __dbc_pa_context_unref;
extern PFN_pa_threaded_mainloop_signal __dbc_pa_threaded_mainloop_signal;
extern PFN_pa_threaded_mainloop_new __dbc_pa_threaded_mainloop_new;
extern PFN_pa_threaded_mainloop_get_api __dbc_pa_threaded_mainloop_get_api;
extern PFN_pa_threaded_mainloop_free __dbc_pa_threaded_mainloop_free;
extern PFN_pa_threaded_mainloop_lock __dbc_pa_threaded_mainloop_lock;
extern PFN_pa_threaded_mainloop_start __dbc_pa_threaded_mainloop_start;
extern PFN_pa_threaded_mainloop_unlock __dbc_pa_threaded_mainloop_unlock;
extern PFN_pa_threaded_mainloop_stop __dbc_pa_threaded_mainloop_stop;
extern PFN_pa_threaded_mainloop_wait __dbc_pa_threaded_mainloop_wait;
extern PFN_pa_context_disconnect __dbc_pa_context_disconnect;
extern PFN_pa_operation_get_state __dbc_pa_operation_get_state;
extern PFN_pa_stream_begin_write __dbc_pa_stream_begin_write;
extern PFN_pa_stream_cancel_write __dbc_pa_stream_cancel_write;
extern PFN_pa_stream_write __dbc_pa_stream_write;
extern PFN_pa_sample_spec_init __dbc_pa_sample_spec_init;
extern PFN_pa_stream_new __dbc_pa_stream_new;
extern PFN_pa_stream_unref __dbc_pa_stream_unref;
extern PFN_pa_stream_set_state_callback __dbc_pa_stream_set_state_callback;
extern PFN_pa_stream_set_write_callback __dbc_pa_stream_set_write_callback;
extern PFN_pa_stream_set_underflow_callback __dbc_pa_stream_set_underflow_callback;
extern PFN_pa_stream_connect_playback __dbc_pa_stream_connect_playback;
extern PFN_pa_stream_disconnect __dbc_pa_stream_disconnect;

#define pa_context_get_state(context) __dbc_pa_context_get_state(context)
#define pa_operation_unref(op) __dbc_pa_operation_unref(op)
#define pa_mainloop_quit(mainloop, retval) __dbc_pa_mainloop_quit(mainloop, retval)
#define pa_mainloop_new() __dbc_pa_mainloop_new()
#define pa_context_new(mainloop, name) __dbc_pa_context_new(mainloop, name)
#define pa_mainloop_get_api(mainloop) __dbc_pa_mainloop_get_api(mainloop)
#define pa_context_set_state_callback(context, callback, userdata) __dbc_pa_context_set_state_callback(context, callback, userdata)
#define pa_context_connect(context, server, flags, api) __dbc_pa_context_connect(context, server, flags, api)
#define pa_mainloop_run(mainloop, retval) __dbc_pa_mainloop_run(mainloop, retval)
#define pa_mainloop_free(mainloop) __dbc_pa_mainloop_free(mainloop)
#define pa_strerror(error) __dbc_pa_strerror(error)
#define pa_context_errno(context) __dbc_pa_context_errno(context)
#define pa_context_get_sink_input_info_list(context, callback, userdata) __dbc_pa_context_get_sink_input_info_list(context, callback, userdata)
#define pa_context_get_sink_info_list(context, callback, userdata) __dbc_pa_context_get_sink_info_list(context, callback, userdata)
#define pa_context_get_source_info_list(context, callback, userdata) __dbc_pa_context_get_source_info_list(context, callback, userdata)
#define pa_context_unref(context) __dbc_pa_context_unref(context)
#define pa_threaded_mainloop_signal(m, wait_for_accept) __dbc_pa_threaded_mainloop_signal(m, wait_for_accept)
#define pa_threaded_mainloop_new() __dbc_pa_threaded_mainloop_new()
#define pa_threaded_mainloop_get_api(m) __dbc_pa_threaded_mainloop_get_api(m)
#define pa_threaded_mainloop_free(m) __dbc_pa_threaded_mainloop_free(m)
#define pa_threaded_mainloop_lock(m) __dbc_pa_threaded_mainloop_lock(m)
#define pa_threaded_mainloop_start(m) __dbc_pa_threaded_mainloop_start(m)
#define pa_threaded_mainloop_unlock(m) __dbc_pa_threaded_mainloop_unlock(m)
#define pa_threaded_mainloop_stop(m) __dbc_pa_threaded_mainloop_stop(m)
#define pa_threaded_mainloop_wait(m) __dbc_pa_threaded_mainloop_wait(m)
#define pa_context_disconnect(c) __dbc_pa_context_disconnect(c)
#define pa_operation_get_state(o) __dbc_pa_operation_get_state(o)
#define pa_stream_begin_write(p, data, nbytes) __dbc_pa_stream_begin_write(p, data, nbytes)
#define pa_stream_cancel_write(p) __dbc_pa_stream_cancel_write(p)
#define pa_stream_write(p, data, nbytes, free_cb, offset, seek) __dbc_pa_stream_write(p, data, nbytes, free_cb, offset, seek)
#define pa_sample_spec_init(spec) __dbc_pa_sample_spec_init(spec)
#define pa_stream_new(c, name, ss, map) __dbc_pa_stream_new(c, name, ss, map)
#define pa_stream_unref(s) __dbc_pa_stream_unref(s)
#define pa_stream_set_state_callback(s, cb, userdata) __dbc_pa_stream_set_state_callback(s, cb, userdata)
#define pa_stream_set_write_callback(p, cb, userdata) __dbc_pa_stream_set_write_callback(p, cb, userdata)
#define pa_stream_set_underflow_callback(p, cb, userdata) __dbc_pa_stream_set_underflow_callback(p, cb, userdata)
#define pa_stream_connect_playback(s, dev, attr, flags, volume, sync_stream) __dbc_pa_stream_connect_playback(s, dev, attr, flags, volume, sync_stream)
#define pa_stream_disconnect(stream) __dbc_pa_stream_disconnect(stream)

#endif //DBC_LIBRARY_PULSE_STATIC
//end block 0

#endif //DBC_LIBRARY_PULSE_PRESENT

ErrorCode dbc_libLoadPulse(void);
void dbc_libUnloadPulse(void);
bool dbc_libIsLoadedPulse(void);
bool dbc_libIsAvailablePulse(void);
DBCLibrary* dbc_libGetRawPulse(void);

#endif //DBC_LIBRARY_PULSE_H