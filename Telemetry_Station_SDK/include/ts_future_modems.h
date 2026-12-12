/* SPDX-License-Identifier: MIT */
#ifndef TS_FUTURE_MODEMS_H
#define TS_FUTURE_MODEMS_H

#include "ts_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TS_FUTURE_IRIDIUM_9602,
    TS_FUTURE_IRIDIUM_9603,
    TS_FUTURE_9604_LTE_M
} ts_future_modem_t;

/* Scaffolding only. No driver is supplied. Clears out and returns an error. */
ts_result_t ts_future_modem_bind(ts_future_modem_t model, ts_transport_t *out);

#ifdef __cplusplus
}
#endif
#endif
