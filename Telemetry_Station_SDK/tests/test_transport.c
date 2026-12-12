/* SPDX-License-Identifier: MIT */
#undef NDEBUG
#include <assert.h>
#include <string.h>

#include "sim_modem.h"
#include "ts_future_modems.h"
#include "ts_transport_bear9704.h"

typedef struct {
    unsigned seen[10];
    int32_t detail;
} event_log_t;

static void record(void *user, ts_transport_event_t event, int32_t detail)
{
    event_log_t *log = user;
    assert((unsigned)event < 10u);
    ++log->seen[event];
    log->detail = detail;
}

static void tick(ts_transport_t *transport, sim_modem_t *sim, unsigned count)
{
    while (count--) {
        ++sim->now;
        transport->ops->poll(transport->ctx);
    }
}

typedef struct {
    bool started;
    size_t sent;
} alternate_t;

static ts_result_t alternate_start(void *ctx)
{
    ((alternate_t *)ctx)->started = true;
    return TS_OK;
}

static ts_result_t alternate_stop(void *ctx)
{
    ((alternate_t *)ctx)->started = false;
    return TS_OK;
}

static void alternate_poll(void *ctx) { (void)ctx; }
static bool alternate_can_send(const void *ctx) { return ((const alternate_t *)ctx)->started; }
static const char *alternate_identity(const void *ctx) { (void)ctx; return "synthetic-device"; }
static ts_result_t alternate_send(void *ctx, const uint8_t *data, size_t length)
{
    alternate_t *alternate = ctx;
    if (!alternate->started) return TS_ERR_NOT_READY;
    if (!data || !length) return TS_ERR_ARGUMENT;
    alternate->sent = length;
    return TS_OK;
}
static ts_result_t alternate_receive(void *ctx, uint8_t *out, size_t cap, size_t *length)
{
    (void)ctx; (void)out; (void)cap; (void)length;
    return TS_ERR_UNSUPPORTED;
}

static void test_alternate_transport(void)
{
    static const ts_transport_ops_t ops = {
        alternate_start, alternate_stop, alternate_poll, alternate_can_send,
        alternate_identity, alternate_send, alternate_receive
    };
    static const ts_transport_capabilities_t capabilities = {"synthetic", 5u, false};
    alternate_t alternate = {false, 0u};
    ts_transport_t transport = {&alternate, &ops, &capabilities};
    const uint8_t payload[] = {7};

    assert(!transport.ops->can_send(transport.ctx));
    assert(transport.ops->send(transport.ctx, payload, sizeof payload) == TS_ERR_NOT_READY);
    assert(transport.ops->start(transport.ctx) == TS_OK);
    transport.ops->poll(transport.ctx);
    assert(transport.ops->can_send(transport.ctx));
    assert(!strcmp(transport.ops->identity(transport.ctx), "synthetic-device"));
    assert(transport.ops->send(transport.ctx, payload, sizeof payload) == TS_OK);
    assert(alternate.sent == sizeof payload);
    assert(transport.ops->receive(transport.ctx, NULL, 0u, NULL) == TS_ERR_UNSUPPORTED);
    assert(transport.ops->shutdown(transport.ctx) == TS_OK);
}

int main(void)
{
    sim_modem_t sim;
    ts_platform_t platform;
    ts_bear9704_t bear;
    ts_bear_transport_t adapter;
    ts_transport_t transport = {0};
    event_log_t log = {{0}, 0};
    const uint8_t data[] = {1, 2, 3};
    uint8_t received[8];
    size_t length = 0;
    int i;
    const ts_event_t native[] = {
        TS_EVENT_READY, TS_EVENT_MO_ACCEPTED, TS_EVENT_MO_DELIVERED,
        TS_EVENT_MO_FAILED, TS_EVENT_MT_RECEIVED, TS_EVENT_MT_DROPPED,
        TS_EVENT_STOPPED, TS_EVENT_ERROR, TS_EVENT_IMEI, TS_EVENT_SIGNAL
    };

    test_alternate_transport();
    sim_init(&sim);
    platform = sim_platform(&sim);
    assert(ts_bear_transport_init(NULL, &transport, &bear, &platform, 1234u, record, &log) == TS_ERR_ARGUMENT);
    assert(ts_bear_transport_init(&adapter, NULL, &bear, &platform, 1234u, record, &log) == TS_ERR_ARGUMENT);
    assert(ts_bear_transport_init(&adapter, &transport, NULL, &platform, 1234u, record, &log) == TS_ERR_ARGUMENT);
    assert(ts_bear_transport_init(&adapter, &transport, &bear, NULL, 1234u, record, &log) == TS_ERR_ARGUMENT);
    assert(ts_bear_transport_init(&adapter, &transport, &bear, &platform, 1234u, record, &log) == TS_OK);
    assert(!strcmp(transport.capabilities->name, "BEAR Module 9704"));
    assert(transport.capabilities->max_payload == TS_MAX_PAYLOAD);
    assert(transport.capabilities->can_receive == (TS_ENABLE_MT != 0));
    for (i = 0; i < 10; ++i) {
        bear.event_cb(bear.event_user, native[i], 42);
        assert(log.seen[i] == 1u && log.detail == 42);
    }
    bear.event_cb(bear.event_user, (ts_event_t)99, 0);
    adapter.event_cb = NULL;
    bear.event_cb(bear.event_user, TS_EVENT_READY, 0);
    adapter.event_cb = record;

    assert(!transport.ops->can_send(transport.ctx));
    assert(transport.ops->start(transport.ctx) == TS_OK);
    sim.booted = true;
    tick(&transport, &sim, 3000u);
#if !TS_QUERY_IMEI_ON_READY
    assert(ts_bear_request_imei(&bear) == TS_OK);
    tick(&transport, &sim, 100u);
#endif
    assert(transport.ops->can_send(transport.ctx));
    assert(!strcmp(transport.ops->identity(transport.ctx), SIM_IMEI));
    adapter.topic = 0u;
    assert(!transport.ops->can_send(transport.ctx));
    assert(transport.ops->send(transport.ctx, data, sizeof data) == TS_ERR_CAPACITY);
    adapter.topic = 1234u;
    assert(transport.ops->send(transport.ctx, data, sizeof data) == TS_OK);
    tick(&transport, &sim, 500u);
    assert(log.seen[TS_TRANSPORT_ACCEPTED] > 1u);
    assert(log.seen[TS_TRANSPORT_NETWORK_DELIVERED] > 1u);
#if TS_ENABLE_MT
    assert(transport.ops->receive(transport.ctx, received, sizeof received, &length) == TS_ERR_NOT_READY);
    memcpy(bear.mt, data, sizeof data);
    bear.mt_length = sizeof data;
    bear.mt_topic = 456u;
    bear.mt_available = true;
    assert(transport.ops->receive(transport.ctx, received, sizeof received, &length) == TS_OK);
    assert(length == sizeof data && !memcmp(data, received, length));
    assert(adapter.received_topic == 456u);
#else
    assert(transport.ops->receive(transport.ctx, received, sizeof received, &length) == TS_ERR_UNSUPPORTED);
#endif
    assert(transport.ops->shutdown(transport.ctx) == TS_OK);
    tick(&transport, &sim, 100u);
    assert(log.seen[TS_TRANSPORT_STOPPED] > 1u);

    assert(ts_future_modem_bind(TS_FUTURE_IRIDIUM_9602, NULL) == TS_ERR_ARGUMENT);
    for (i = TS_FUTURE_IRIDIUM_9602; i <= TS_FUTURE_9604_LTE_M; ++i) {
        assert(ts_future_modem_bind((ts_future_modem_t)i, &transport) == TS_ERR_UNSUPPORTED);
        assert(!transport.ops && !transport.ctx && !transport.capabilities);
    }
    assert(ts_future_modem_bind((ts_future_modem_t)99, &transport) == TS_ERR_ARGUMENT);
    assert(!strcmp(ts_result_name(TS_ERR_UNSUPPORTED), "TS_ERR_UNSUPPORTED"));
    return 0;
}
