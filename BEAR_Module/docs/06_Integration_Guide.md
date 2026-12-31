# 06 Integration Guide

Use this checklist to connect a BEAR engineering unit and prove that it starts, communicates and stops correctly. It is the wiring reference for the guided setup, not a promise that any development board works unchanged.

**Start here:** [check your host and tools](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md#3-pick-your-path). Continue below only with the engineering unit’s setup procedure and compatible hardware.

Document ID: BEAR-IG-9704 | Revision: P5 (2026-12-31) | Status: Preliminary (Rev B engineering candidate)

How to connect a BEAR Module 9704 to a microcontroller and bring it up with the Telemetry Station SDK. BEAR is host-independent. The TI MSP430F169 is the first SDK reference host and worked example; STM32, MSP430, Nordic, Microchip, ESP32 and other hosts are intended integration targets when their electrical characteristics meet the released module specification and a suitable SDK port is available.

**First-time users:** follow [Getting started](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md) first. This document is the engineering wiring reference; it assumes a qualified supply, compatible host and programming tools.

**Both modem-free and modem-equipped test orders remain on hold.** Rev A is
a legacy reference, and Rev B routing and safety review are ongoing. The steps
below describe a future engineering procedure, not authorization to assemble,
power up, or operate the module. Use the computer demo while the hold remains.

## What you need

| Item | Notes |
|---|---|
| BEAR Module 9704 | Evaluation-kit availability date **[Pending decision]**; see [ordering and support](11_Ordering_and_Support.md) |
| Power source | Nominal 5 V via J1; approved range, current capability and transients pending qualification. Do not assume a legacy 0.5 A source is compatible |
| Iridium antenna | SMA; reference: Maxtena M1621HCT-P-SMA. Needs a clear sky view. Approved gain limits and RF-exposure conditions **[Pending decision]**; engineering evaluation only |
| Host microcontroller | One UART at 230400 baud (8N1), GPIO for ENABLE and BOOTED, a millisecond timer, an SDK port and a board-specific VIN/stored-energy monitor. Logic compatibility is pending qualification |
| USB-serial adapter | Optional, for a debug console |
| Service account | For live activation and delivery; not needed for the computer demo or topic-zero module checkout |
| Host cable | Molex Micro-Fit 3.0 43025-1000 housing with 43030-0007 crimp terminals |

## Connections

| Host side | Module signal | J1 pin | Notes |
|---|---|---|---|
| Supply | VIN | 1, 2 | Preliminary 5.0 V target; current and transient requirements are not qualified |
| Ground | GND | 3, 4 | Common ground is required |
| GPIO output | ENABLE | 5 | Hold low until VIN and stored energy qualify on each start |
| GPIO input | BOOTED | 6 | Enable UART only after high; keep it serviced after ENABLE falls until BOOTED is low |
| UART RX | TXD | 7 | Your RX comes from the module's TXD |
| UART TX | RXD | 8 | Cross-over: your TX goes to the module's RXD |
| GPIO input (optional) | TX_ACTIVE | 9 | High while transmitting |
| No connection | Reserved | 10 | Leave unconnected; not a readiness signal |

Keep UART wires short and use only revision-specific approved thresholds and isolation. Rev A values do not qualify the Rev B interface. A separate readiness indication is proposed; the board-specific monitor is not provided by the J1 pinout. See the [hardware interface](03_Hardware_Interface.md).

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

The F169 reference port uses an external 8 MHz crystal on XT2 for the main clock. Validate actual baud error and service latency on the target; exact modem baud tolerance has not been verified.

## Bring-up checklist

Do not perform hardware bring-up until the applicable hold is lifted and an
approved, revision-specific test procedure and acceptance limits exist. Once
authorized, work through the applicable procedure and stop at the first failure.

1. **Bench supply and readiness monitor first.** Use the approved supply and current limit for the specific engineering unit, with ENABLE low. Confirm BOOTED is low. Qualify VIN and stored energy before every start; requalify after VIN interruption. Neither a fixed delay nor power-good alone suffices. The F169 reference firmware requires a board-specific supply check and otherwise leaves ENABLE low.
2. **Antenna.** Connect the antenna. Do not enable the module without an antenna or a matched load.
3. **Build the SDK tests.** Run the host tests in `Telemetry_Station_SDK` to confirm your toolchain and settings.
4. **Add your platform file.** Implement the `ts_platform_t` functions for your microcontroller, or start from the F169 port. See [07 Firmware interface](07_Firmware_Interface.md).
5. **Boot.** Call `ts_bear_start()`. Confirm ENABLE goes high and BOOTED follows. The SDK reports `TS_EVENT_READY` after the serial handshake.
6. **Read the IMEI.** The SDK reports `TS_EVENT_IMEI`. Print it with `ts_activation_text()`. A printed/scannable module IMEI label is a target **[Pending decision]**.
7. **Activate.** Use the printed links: size your plan in the calculator, then activate with the IMEI. Set the topic ID you receive as `TS_TOPIC_ID`.
8. **First message.** Move outdoors with a clear view of the sky. Send one message and wait for `TS_EVENT_MO_DELIVERED`.
9. **Shutdown.** Call `ts_bear_shutdown()` and keep polling. The SDK lowers ENABLE without switching VIN and services the UART until BOOTED falls. Wait for `TS_EVENT_STOPPED` before planned VIN removal; a fault is not completion. The [simulated demo](../../Telemetry_Station_SDK/examples/host/simulated_demo.c) illustrates the software sequence, not hardware qualification.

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
| ENABLE stays low at startup | VIN or stored energy not qualified, or monitor not configured | Check the board-specific monitor and supply; do not bypass the gate or substitute a delay |
| BOOTED never goes high after ENABLE | Boot has not completed | Keep polling and follow the reviewed fault-hold procedure; do not interrupt boot by removing VIN |
| Garbled serial data | Baud rate error | Use a crystal-based clock. Verify 230400 baud 8N1 |
| Boot works, no IMEI | UART TX and RX swapped | Cross the lines |
| Message stays accepted, not delivered | No satellite view, or the topic is not activated | Move outdoors. Check the activation and `TS_TOPIC_ID` |
| Reset during transmit | Supply sag | Check the source and wiring. See [04 Power management](04_Power_Management.md) |
| Start fails right after a shutdown | Module still shutting down or in fault | Keep polling. A normal restart requires `TS_EVENT_STOPPED` and renewed supply qualification; use the approved recovery procedure after a fault |

**Next:** [send and decode the included sample](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md#send-the-included-sample-before-adding-your-sensor) before changing the sensor payload.
