/* SPDX-License-Identifier: MIT */
#ifndef TS_TRANSPORT_BEAR9704_H
#define TS_TRANSPORT_BEAR9704_H

#include "ts_bear9704.h"
#include "ts_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    ts_bear9704_t *bear;
    uint16_t topic;
    uint16_t received_topic;
    ts_transport_event_fn event_cb;
    void *event_user;
    ts_transport_capabilities_t capabilities;
} ts_bear_transport_t;

/* topic 0 permits identification and activation, but sends will be rejected.
 * The native driver's IMEI/signal queries remain available via bear.
 * On failure no transport is initialized; ignore its previous contents. */
ts_result_t ts_bear_transport_init(ts_bear_transport_t *adapter,
                                   ts_transport_t *transport,
                                   ts_bear9704_t *bear,
                                   const ts_platform_t *platform,
                                   uint16_t topic, ts_transport_event_fn cb,
                                   void *user);

#ifdef __cplusplus
}
#endif
#endif
