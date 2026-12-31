/* SPDX-License-Identifier: MIT */
#ifndef TS_F169_PORT_H
#define TS_F169_PORT_H

#include "ts_platform.h"
#include "ts_config.h"

/*
 * Platform adapter for the TI MSP430F169.
 *
 * Hardware used:
 *   - XT2 crystal at 8 MHz as MCLK and SMCLK. The 9704 UART runs at 230400
 *     baud, which the internal DCO is not accurate enough to hold.
 *   - USART1 as the modem UART: P3.6 = TXD1, P3.7 = RXD1.
 *   - Timer_A for a 1 ms tick.
 *   - Two GPIO pins for BEAR Module power control (below).
 *
 * BEAR Rev A J1 is a 3.3 V logic interface. USART1 TX (P3.6) goes to
 * J1.8 (module RXD), and RX (P3.7) goes to J1.7 (module TXD).
 * J1.1/2 take external 5 V VIN and J1.3/4 are ground. J1.9 TX_ACTIVE
 * is not needed by this port; J1.10 is reserved. The MCU does not switch VIN.
 */

#define TS_F169_BEAR_J1_ENABLE 5
#define TS_F169_BEAR_J1_BOOTED 6
#define TS_F169_BEAR_J1_TXD 7
#define TS_F169_BEAR_J1_RXD 8

/* Output that enables the modem (high = on). */
#ifndef TS_F169_ENABLE_OUT
#define TS_F169_ENABLE_OUT P1OUT
#define TS_F169_ENABLE_DIR P1DIR
#define TS_F169_ENABLE_BIT BIT0
#define TS_F169_ENABLE_PIN_TEXT "P1.0"
#else
#define TS_F169_ENABLE_PIN_TEXT "custom GPIO"
#endif

/* Modem BOOTED input (high = booted). */
#ifndef TS_F169_BOOTED_IN
#define TS_F169_BOOTED_IN  P1IN
#define TS_F169_BOOTED_DIR P1DIR
#define TS_F169_BOOTED_BIT BIT1
#define TS_F169_BOOTED_PIN_TEXT "P1.1"
#else
#define TS_F169_BOOTED_PIN_TEXT "custom GPIO"
#endif

#define TS_F169_MODEM_TX_BIT BIT6
#define TS_F169_MODEM_RX_BIT BIT7

/* Size of the UART buffers filled by interrupts. Power of two, 256 or less. */
#ifndef TS_F169_RING_SIZE
#define TS_F169_RING_SIZE 128u
#endif

/* Hardware watchdog. Off by default so the bench port works on any board.
 * Turn it on before deployment (-DTS_F169_WATCHDOG=1). It resets the MCU if
 * ts_f169_watchdog_kick() is not called for about one second, and it runs from
 * ACLK, so the board needs a 32.768 kHz watch crystal. Kick it from exactly
 * one place: the main loop, after ts_bear_poll(). */
#ifndef TS_F169_WATCHDOG
#define TS_F169_WATCHDOG 0
#endif

/* Configures clocks, the 1 ms timer and the power pins. Call once at start,
 * then enable interrupts. */
bool ts_f169_init(void); /* false: XT2 failed; leave interface inactive. */

ts_platform_t ts_f169_platform(void);

/* Optional board-specific, nonblocking check of VIN and stored energy before
 * each enable. A NULL check (including ts_f169_platform()) keeps ENABLE low.
 * Neither elapsed time nor charger power-good is an energy-ready indication. */
ts_platform_t ts_f169_platform_with_supply(bool (*supply_ready)(void *user));

/* Restarts the watchdog timeout. Does nothing if the watchdog is off. */
void ts_f169_watchdog_kick(void);

#endif
