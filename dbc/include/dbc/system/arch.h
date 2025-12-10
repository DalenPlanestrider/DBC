#ifndef DBC_ARCH_H
#define DBC_ARCH_H

#include "dbc/core/core.h"

#if DBC_UNHOSTED

#else
#include <setjmp.h>
typedef jmp_buf DBCJmpBuf;
#define dbc_setjmp(buf) setjmp(buf)
#define dbc_longjmp(buf, code) longjmp(buf, code)
#endif

#endif //DBC_ARCH_H
