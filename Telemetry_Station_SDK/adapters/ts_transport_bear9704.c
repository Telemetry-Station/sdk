/* SPDX-License-Identifier: MIT */
#include "ts_transport_bear9704.h"

static void on_event(void *user, ts_event_t event, int32_t detail)
{
    ts_bear_transport_t *adapter = user;
    ts_transport_event_t translated;
    switch (event) {
    case TS_EVENT_READY: translated = TS_TRANSPORT_READY; break;
    case TS_EVENT_MO_ACCEPTED: translated = TS_TRANSPORT_ACCEPTED; break;
    case TS_EVENT_MO_DELIVERED: translated = TS_TRANSPORT_NETWORK_DELIVERED; break;
    case TS_EVENT_MO_FAILED: translated = TS_TRANSPORT_SEND_FAILED; break;
    case TS_EVENT_MT_RECEIVED: translated = TS_TRANSPORT_RECEIVED; break;
    case TS_EVENT_MT_DROPPED: translated = TS_TRANSPORT_RECEIVE_DROPPED; break;
    case TS_EVENT_STOPPED: translated = TS_TRANSPORT_STOPPED; break;
    case TS_EVENT_ERROR: translated = TS_TRANSPORT_ERROR; break;
    case TS_EVENT_IMEI: translated = TS_TRANSPORT_IDENTITY; break;
    case TS_EVENT_SIGNAL: translated = TS_TRANSPORT_SIGNAL; break;
    default: return;
    }
    if (adapter->event_cb) adapter->event_cb(adapter->event_user, translated, detail);
}

static ts_result_t start(void *ctx)
{
    return ts_bear_start(((ts_bear_transport_t *)ctx)->bear);
}

static ts_result_t shutdown_adapter(void *ctx)
{
    return ts_bear_shutdown(((ts_bear_transport_t *)ctx)->bear);
}

static void poll(void *ctx)
{
    ts_bear_poll(((ts_bear_transport_t *)ctx)->bear);
}

static bool can_send(const void *ctx)
{
    const ts_bear_transport_t *adapter = ctx;
    return adapter->topic >= TS_MIN_TOPIC_ID && ts_bear_can_send(adapter->bear);
}

static const char *identity(const void *ctx)
{
    return ts_bear_imei(((const ts_bear_transport_t *)ctx)->bear);
}

static ts_result_t send(void *ctx, const uint8_t *data, size_t length)
{
    ts_bear_transport_t *adapter = ctx;
    return ts_bear_send(adapter->bear, adapter->topic, data, length);
}

static ts_result_t receive(void *ctx, uint8_t *out, size_t capacity, size_t *length)
{
    ts_bear_transport_t *adapter = ctx;
#if !TS_ENABLE_MT
    (void)adapter; (void)out; (void)capacity; (void)length;
    return TS_ERR_UNSUPPORTED;
#else
    return ts_bear_take_mt(adapter->bear, out, capacity, length,
                           &adapter->received_topic);
#endif
}

static const ts_transport_ops_t ops = {
    start, shutdown_adapter, poll, can_send, identity, send, receive
};

ts_result_t ts_bear_transport_init(ts_bear_transport_t *adapter,
                                   ts_transport_t *transport,
                                   ts_bear9704_t *bear,
                                   const ts_platform_t *platform,
                                   uint16_t topic, ts_transport_event_fn cb,
                                   void *user)
{
    ts_result_t result;
    if (!adapter || !transport || !bear) return TS_ERR_ARGUMENT;
    result = ts_bear_init(bear, platform, on_event, adapter);
    if (result != TS_OK) return result;
    adapter->bear = bear;
    adapter->topic = topic;
    adapter->received_topic = 0u;
    adapter->event_cb = cb;
    adapter->event_user = user;
    adapter->capabilities.name = "BEAR Module 9704";
    adapter->capabilities.max_payload = TS_MAX_PAYLOAD;
    adapter->capabilities.can_receive = TS_ENABLE_MT != 0;
    transport->ctx = adapter;
    transport->ops = &ops;
    transport->capabilities = &adapter->capabilities;
    return TS_OK;
}
