/* SPDX-License-Identifier: MIT */
#ifndef TS_TRANSPORT_H
#define TS_TRANSPORT_H

#include "ts_result.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TS_TRANSPORT_READY,
    TS_TRANSPORT_ACCEPTED,
    TS_TRANSPORT_NETWORK_DELIVERED,
    TS_TRANSPORT_SEND_FAILED,
    TS_TRANSPORT_RECEIVED,
    TS_TRANSPORT_RECEIVE_DROPPED,
    TS_TRANSPORT_STOPPED,
    TS_TRANSPORT_ERROR,
    TS_TRANSPORT_IDENTITY,
    TS_TRANSPORT_SIGNAL
} ts_transport_event_t;

typedef void (*ts_transport_event_fn)(void *user, ts_transport_event_t event,
                                      int32_t detail);

typedef struct {
    const char *name;
    /* Maximum application bytes, excluding adapter framing; zero if unknown. */
    size_t max_payload;
    bool can_receive;
} ts_transport_capabilities_t;

typedef struct {
    ts_result_t (*start)(void *ctx);
    ts_result_t (*shutdown)(void *ctx);
    void (*poll)(void *ctx);
    bool (*can_send)(const void *ctx);
    /* Borrowed, adapter-specific identifier; NULL until known. */
    const char *(*identity)(const void *ctx);
    ts_result_t (*send)(void *ctx, const uint8_t *data, size_t length);
    ts_result_t (*receive)(void *ctx, uint8_t *out, size_t capacity,
                           size_t *length);
} ts_transport_ops_t;

/* The adapter and its configuration must outlive this borrowed interface.
 * A send completion is reported asynchronously by the adapter's callback.
 * An unsuccessful completion can have an unknown delivery outcome. Event
 * detail and identity format are adapter-specific. Operations are called
 * from the application loop, not from an event callback or interrupt. */
typedef struct {
    void *ctx;
    const ts_transport_ops_t *ops;
    const ts_transport_capabilities_t *capabilities;
} ts_transport_t;

#ifdef __cplusplus
}
#endif
#endif
