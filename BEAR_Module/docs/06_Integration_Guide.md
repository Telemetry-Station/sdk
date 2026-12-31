# 06 Integration Guide

Use this checklist to connect a BEAR engineering unit and prove that it starts, communicates and stops correctly. It is the wiring reference for the guided setup, not a promise that any development board works unchanged.

**Start here:** [check your host and tools](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md#3-pick-your-path). Continue below only with the engineering unit’s setup procedure and compatible hardware.

Document ID: BEAR-IG-9704 | Revision: P4 (2026-11-15) | Status: Preliminary (Rev A design values)

How to connect a BEAR Module 9704 to a microcontroller and bring it up with the Telemetry Station SDK. BEAR is host-independent. The TI MSP430F169 is the first SDK reference host and worked example; STM32, MSP430, Nordic, Microchip, ESP32 and other hosts are intended integration targets when their electrical characteristics meet the released module specification and a suitable SDK port is available.

**First-time users:** follow [Getting started](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md) first. This document is the engineering wiring reference; it assumes a qualified supply, compatible host and programming tools.

**Modem operation on Rev A is on hold.** Its supply, stored-energy readiness,
shutdown behavior and physical assembly have not been qualified. The steps
below describe a future engineering procedure, not authorization to fit,
enable or operate U1. A fixed delay, power-good signal or nominal supply rating
does not establish readiness; see [power management](04_Power_Management.md).

## What you need

| Item | Notes |
|---|---|
| BEAR Module 9704 | Evaluation-kit availability date **[Pending decision]**; see [ordering and support](11_Ordering_and_Support.md) |
| Power source | Preliminary 5.0 V ±5 % (4.75-5.25 V) design target; required source current and complete power path remain unqualified |
| Iridium antenna | SMA; reference: Maxtena M1621HCT-P-SMA. Needs a clear sky view. Approved gain limits and RF-exposure conditions **[Pending decision]**; engineering evaluation only |
| Host microcontroller | One UART at 230400 baud, two GPIO pins, a millisecond timer, 3.3 V-compatible logic and an SDK port |
| USB-serial adapter | Optional, for a debug console |
| Service account | For live activation and delivery; not needed for the computer demo or topic-zero module checkout |
| Host cable | Molex Micro-Fit 3.0 43025-1000 housing with 43030-0007 crimp terminals |

## Connections

| Host side | Module signal | J1 pin | Notes |
|---|---|---|---|
| Supply | VIN | 1, 2 | Preliminary 5.0 V target; current and transient requirements are not qualified |
| Ground | GND | 3, 4 | Common ground is required |
| GPIO output | ENABLE | 5 | Hold low until stored energy is qualified; see the charge policy below |
| GPIO input | BOOTED | 6 | Do not use the UART until this is high |
| UART RX | TXD | 7 | Your RX comes from the module's TXD |
| UART TX | RXD | 8 | Cross-over: your TX goes to the module's RXD |
| GPIO input (optional) | TX_ACTIVE | 9 | High while transmitting |

Keep UART wires short. Host I/O is 3.3 V CMOS: module inputs need ≥ 2.0 V high and ≤ 0.8 V low and tolerate up to 5.5 V; module outputs give ≥ 2.4 V high. A 5 V host needs a level translator on BOOTED, TXD and TX_ACTIVE unless its inputs accept 2.4 V as high. See the [hardware interface](03_Hardware_Interface.md).

### Worked example: MSP430F169 test bench

These pins match the SDK reference port ([`ports/msp430f169`](../../Telemetry_Station_SDK/ports/msp430f169)). They are test-bench defaults you can override at compile time.

| MSP430F169 pin | Function | BEAR Module signal |
|---|---|---|
| P1.0 | `TS_F169_ENABLE` output | ENABLE |
| P1.1 | `TS_F169_BOOTED` input | BOOTED |
| P3.6 (UTXD1) | USART1 transmit | RXD |
| P3.7 (URXD1) | USART1 receive | TXD |
| P3.4 / P3.5 (USART0) | Optional debug console, 115200 baud | USB-serial adapter |
| GND | Ground | GND |

The F169 reference port uses an external 8 MHz crystal on XT2 for the main clock. The internal oscillator is not accurate enough for 230400 baud.

## Bring-up checklist

Do not perform modem startup on Rev A until the hold above is resolved and an
approved, revision-specific test procedure and acceptance limits exist. Once
authorized, work through the applicable procedure and stop at the first failure.

1. **Bench supply first.** Use the approved supply and current limit for the specific engineering unit, with ENABLE low. Confirm that BOOTED is low. Independently qualify stored energy before enabling the modem; the provisional F169 wait is 60 s, not a guaranteed charge limit.
2. **Antenna.** Connect the antenna. Do not enable the module without an antenna or a matched load.
3. **Build the SDK tests.** Run the host tests in `Telemetry_Station_SDK` to confirm your toolchain and settings.
4. **Add your platform file.** Implement the `ts_platform_t` functions for your microcontroller, or start from the F169 port. See [07 Firmware interface](07_Firmware_Interface.md).
5. **Boot.** Call `ts_bear_start()`. Confirm ENABLE goes high and BOOTED follows. The SDK reports `TS_EVENT_READY` after the serial handshake.
6. **Read the IMEI.** The SDK reports `TS_EVENT_IMEI`. Print it with `ts_activation_text()`. A printed/scannable module IMEI label is a target **[Pending decision]**.
7. **Activate.** Use the printed links: size your plan in the calculator, then activate with the IMEI. Set the topic ID you receive as `TS_TOPIC_ID`.
8. **First message.** Move outdoors with a clear view of the sky. Send one message and wait for `TS_EVENT_MO_DELIVERED`.
9. **Shutdown.** Call `ts_bear_shutdown()`. Wait for `TS_EVENT_STOPPED` (BOOTED low) before removing power. The [simulated demo](../../Telemetry_Station_SDK/examples/host/simulated_demo.c) shows the expected sequence.

## From prototype to product

| Step | Action |
|---|---|
| Payload | Generate your final `payload.c` and `payload.h`, and set `TS_MAX_PAYLOAD` to your bytes per message |
| Duty cycle | Start the module, send, confirm delivery, shut down. See [04 Power management](04_Power_Management.md) |
| Watchdog | Add your own watchdog policy. The SDK never blocks, so it can be serviced in the main loop |
| Duplicates | Keep a sequence number in your payload. The SDK never retries a send automatically |
| Production test | Read and record the IMEI of every unit. See [09 Compliance and quality](09_Compliance_and_Quality.md) |
| Enclosure | Test the antenna with the final enclosure closed |

## Troubleshooting

| Symptom | Likely cause | Action |
|---|---|---|
| BOOTED never goes high | ENABLE not reaching the module, supply too low, or energy storage still charging | Check ENABLE level and VIN. Allow the charge time. The SDK reports a timeout |
| Garbled serial data | Baud rate error | Use a crystal-based clock. Verify 230400 baud 8N1 |
| Boot works, no IMEI | UART TX and RX swapped | Cross the lines |
| Message stays accepted, not delivered | No satellite view, or the topic is not activated | Move outdoors. Check the activation and `TS_TOPIC_ID` |
| Reset during transmit | Supply sag | Check the source and wiring. See [04 Power management](04_Power_Management.md) |
| Start fails right after a shutdown | Module still shutting down | Wait for `TS_EVENT_STOPPED` before starting again |

**Next:** [send and decode the included sample](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md#send-the-included-sample-before-adding-your-sensor) before changing the sensor payload.
