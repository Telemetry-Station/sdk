/* SPDX-License-Identifier: MIT */
#include "ts_future_modems.h"

ts_result_t ts_future_modem_bind(ts_future_modem_t model, ts_transport_t *out)
{
    if (!out) return TS_ERR_ARGUMENT;
    out->ctx = NULL;
    out->ops = NULL;
    out->capabilities = NULL;
    switch (model) {
    case TS_FUTURE_IRIDIUM_9602:
    case TS_FUTURE_IRIDIUM_9603:
    case TS_FUTURE_9604_LTE_M:
        return TS_ERR_UNSUPPORTED;
    }
    return TS_ERR_ARGUMENT;
}
