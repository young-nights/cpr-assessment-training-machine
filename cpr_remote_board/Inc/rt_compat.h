/**
 * @file    rt_compat.h
 * @brief   Minimal RT-Thread API shims for bare-metal port of legacy app code
 */
#ifndef __RT_COMPAT_H__
#define __RT_COMPAT_H__

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "remote_sys.h"

typedef int32_t  rt_err_t;
typedef int32_t  rt_base_t;
typedef uint32_t rt_tick_t;
typedef uint8_t  rt_uint8_t;
typedef uint16_t rt_uint16_t;
typedef uint32_t rt_uint32_t;
typedef int32_t  rt_int32_t;
typedef size_t   rt_size_t;

#define RT_NULL   ((void *)0)
#define RT_EOK    0
#define RT_ERROR  (-1)

#define rt_kprintf  UART_Printf
#define rt_snprintf snprintf
#define rt_thread_mdelay(x)  Delay_ms(x)
#define rt_hw_interrupt_disable()  (0)
#define rt_hw_interrupt_enable(x)  ((void)(x))

#define RT_IPC_FLAG_FIFO  0
#define RT_IPC_FLAG_PRIO  1

typedef void *rt_event_t;
typedef void *rt_thread_t;
typedef void *rt_sem_t;
typedef void *rt_mutex_t;

/* RT-Thread init macros are no-ops on bare-metal */
#define INIT_APP_EXPORT(fn)
#define INIT_BOARD_EXPORT(fn)
#define INIT_ENV_EXPORT(fn)
#define INIT_PREV_EXPORT(fn)
#define INIT_EXPORT(fn, level)
#define FINSH_FUNCTION_EXPORT_ALIAS(fn, alias, desc)

static inline void *rt_malloc(rt_size_t sz) { (void)sz; return RT_NULL; }
static inline void rt_free(void *p) { (void)p; }

#endif /* __RT_COMPAT_H__ */
