#ifndef _XC_HEAD_H_
#define _XC_HEAD_H_

#ifdef __cplusplus
extern "C" {
#endif


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#define XC_SUCCESS 0

#define WEAK __attribute__ ((weak))
#define FUNC_IN_RAM __attribute__((section("ram_code")))


typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;

#include "xc_debug.h"
#include "xc_sys.h"
#include "xc_task.h"
#include "xc_flash.h"
#include "xc_config.h"
#include "xc_uart.h"
#include "xc_atcmd.h"
#include "xc_ble.h"
#include "xc_timer.h"


#define SDK_VER "0.1.0"
#define SDK_LVER "(2025-12-29 13:00 2M)"


#ifdef __cplusplus
}
#endif

#endif/* _XC_HEAD_H_ */

