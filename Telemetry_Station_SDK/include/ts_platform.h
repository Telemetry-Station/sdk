/* SPDX-License-Identifier: MIT */
#ifndef TS_PLATFORM_H
#define TS_PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * The hardware abstraction layer. To run the SDK on a new microcontroller,
 * fill in this struct (see ports/ for examples). Nothing else in the SDK
 * touches registers or pins.
 *
 * All functions are called from the main loop, never from an interrupt.
 * Reads and writes must not block: return what you could do right now.
 */
typedef struct {
    void *user; /* Passed back to every function below. */

    /* Return bytes read or written, 0 if none, negative on error (a lost
     * byte counts as an error). Never return more than the supplied capacity or
     * length. The UART runs 8N1 at the modem's baud rate
     * (230400 for the 9704). */
    int16_t (*serial_read)(void *user, uint8_t *dst, size_t capacity);
    int16_t (*serial_write)(void *user, const uint8_t *src, size_t length);

    /* Monotonic elapsed milliseconds, independent of wall-clock corrections.
     * Wrapping around is fine; the clock must keep advancing while polled. */
    uint32_t (*millis)(void *user);

    /* power_start() asserts ENABLE, returning true on success; false must
     * leave ENABLE low. power_stop() deasserts ENABLE. Neither switches VIN.
     * uart_enable(false) releases the MCU TX pin. This does not protect an
     * unpowered host from the module's powered outputs. boot_ready()
     * reports the module's "booted" signal.
     *
     * The module needs a complete boot and shutdown cycle. The driver turns
     * it on, waits for boot_ready() to be true before enabling the UART, and
     * after power_stop() keeps the UART enabled and reads until boot_ready()
     * is false, then disables UART before reporting TS_EVENT_STOPPED. This
     * implementation does not know how to answer shutdown requests: input
     * during that interval is drained and causes a fault, not a clean stop.
     * A shutdown timeout reports a fault but keeps polling and UART enabled
     * while BOOTED is high. power_stop() must not remove main power. */
    bool (*power_start)(void *user);
    void (*power_stop)(void *user);
    void (*uart_enable)(void *user, bool enable);
    bool (*boot_ready)(void *user);

    /* Optional nonblocking pre-enable gate. true means VIN and stored energy
     * are qualified for boot. false keeps ENABLE low; the driver waits up to
     * TS_CHARGE_TIMEOUT_MS. NULL is an explicit externally-qualified supply
     * contract: the application MUST qualify power before every start.
     * Do not use charger PG alone: it indicates input power, not stored energy.
     * This gate is checked before boot, not a runtime brownout monitor. */
    bool (*supply_ready)(void *user);

    /* Optional nonblocking cancellation of software-buffered TX bytes before
     * ENABLE falls. Bytes already handed to UART hardware may still complete.
     * Must leave the receiver and UART enabled. Validate the port's buffering
     * semantics; this is especially important when shutdown follows a fault. */
    void (*serial_abort_tx)(void *user);
} ts_platform_t;

#endif
