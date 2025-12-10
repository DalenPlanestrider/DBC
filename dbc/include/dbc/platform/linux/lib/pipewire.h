#ifndef DBC_LIB_PIPEWIRE_H
#define DBC_LIB_PIPEWIRE_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_PIPEWIRE_PRESENT
//block 0
#include <pipewire/pipewire.h>
#include <spa/utils/result.h>

#if !DBC_LIBRARY_PIPEWIRE_STATIC
typedef void (*PFN_pw_init)(int* argc, char*** argv);
typedef struct pw_main_loop* (*PFN_pw_main_loop_new)(const struct spa_dict* props);
typedef struct pw_context* (*PFN_pw_context_new)(struct pw_loop* main_loop, struct pw_properties* props, size_t user_data_size);
typedef struct pw_loop* (*PFN_pw_main_loop_get_loop)(struct pw_main_loop* loop);
typedef struct pw_core* (*PFN_pw_context_connect)(struct pw_context* context, struct pw_properties* properties, size_t user_data_size);
typedef int (*PFN_pw_main_loop_run)(struct pw_main_loop* loop);
typedef int (*PFN_pw_main_loop_quit)(struct pw_main_loop* loop);

extern PFN_pw_init __dbc_pw_init;
extern PFN_pw_main_loop_new __dbc_pw_main_loop_new;
extern PFN_pw_context_new __dbc_pw_context_new;
extern PFN_pw_main_loop_get_loop __dbc_pw_main_loop_get_loop;
extern PFN_pw_context_connect __dbc_pw_context_connect;
extern PFN_pw_main_loop_run __dbc_pw_main_loop_run;
extern PFN_pw_main_loop_quit __dbc_pw_main_loop_quit;

#define pw_init(argc, argv) __dbc_pw_init(argc, argv)
#define pw_main_loop_new(props) __dbc_pw_main_loop_new(props)
#define pw_context_new(main_loop, props, user_data_size) __dbc_pw_context_new(main_loop, props, user_data_size)
#define pw_main_loop_get_loop(loop) __dbc_pw_main_loop_get_loop(loop)
#define pw_context_connect(context, properties, user_data_size) __dbc_pw_context_connect(context, properties, user_data_size)
#define pw_main_loop_run(loop) __dbc_pw_main_loop_run(loop)
#define pw_main_loop_quit(loop) __dbc_pw_main_loop_quit(loop)

#endif //DBC_LIBRARY_PIPEWIRE_STATIC
//end block 0

#endif //DBC_LIBRARY_PIPEWIRE_PRESENT

ErrorCode dbc_libLoadPipewire(void);
void dbc_libUnloadPipewire(void);
bool dbc_libIsLoadedPipewire(void);
bool dbc_libIsAvailablePipewire(void);
DBCLibrary* dbc_libGetRawPipewire(void);

#endif //DBC_LIBRARY_PIPEWIRE_H