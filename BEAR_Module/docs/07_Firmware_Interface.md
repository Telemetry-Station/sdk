# 07 Firmware Interface

The SDK turns “send this reading” into the modem’s startup, communication and shutdown steps. This page explains what your firmware must provide and what each result actually proves.

**Start here:** [run the included sample](../../Telemetry_Station_SDK/docs/GETTING_STARTED.md). Use the tables below when connecting your application to the driver.

Document ID: BEAR-FW-9704 | Revision: P6 (2026-12-31) | Status: Preliminary

The BEAR Module 9704 is controlled by the [Telemetry Station SDK](../../Telemetry_Station_SDK), a portable C99 library. This document maps the module's hardware signals to the SDK, so hardware and firmware engineers can work from one reference.

## Signal to SDK mapping

| Module signal | SDK platform function (`ts_platform_t`) | What the SDK does |
|---|---|---|
| VIN and stored energy | `supply_ready()` | Board-specific readiness gate before every ENABLE assertion; VIN remains host-controlled |
| ENABLE | `power_start()`, `power_stop()` | Drive ENABLE high to start and low to request shutdown; never use these callbacks to switch VIN |
| BOOTED | `boot_ready()` | Waits for high before enabling the UART, then for low before releasing the UART at shutdown |
| TXD, RXD | `serial_read()`, `serial_write()`, `uart_enable()` | Nonblocking UART service, 230400 baud 8N1; release the pins only after BOOTED falls during shutdown |
| (timing) | `millis()` | Drives all timeouts. Wrap-around is handled |
| TX_ACTIVE | Not used by the SDK today | Optional indicator on J1; not a readiness signal |

**Supply qualification (t_VIN).** `ts_bear_start()` enters `TS_CHARGING` when the platform's `supply_ready()` gate is false; ENABLE stays low and UART stays isolated. The gate must represent real VIN and stored-energy readiness before every ENABLE assertion, including repeated starts. Neither elapsed time nor power-good alone qualifies a start. The SDK faults if the gate does not pass by `TS_CHARGE_TIMEOUT_MS` (120 s default, not a hardware limit) with `TS_ERR_SUPPLY`; ENABLE stays low. A NULL gate in a custom platform delegates qualification to the application before every start; it is not suitable for an unmonitored hardware start. The F169 port never uses a NULL gate: without a board-specific check it always reports not ready. See [power management](04_Power_Management.md).

**Board charge timeout.** A qualified board configuration must choose a timeout from validated cold-start data, or apply VIN and wait for qualified readiness before calling `ts_bear_start()`. The 120 s default may expire before an uncharged board is ready, and passing a default-timeout test does not approve cold start. Define [`TS_CHARGE_TIMEOUT_MS`](../../Telemetry_Station_SDK/include/ts_config.h) in the compiler settings used to build the SDK. The timeout bounds the wait only: never use elapsed time in place of `supply_ready()`. Review the retry policy for a timed-out start.

## Driver states

| SDK state | Hardware condition |
|---|---|
| `TS_OFF` | Initial software state, or confirmed shutdown; use STOPPED to confirm hardware state |
| `TS_CHARGING` | ENABLE low, UART isolated, supply qualification pending |
| `TS_BOOTING` | ENABLE high, waiting for BOOTED high |
| `TS_API_QUERY` to `TS_MODE_SET` | UART handshake: API version, SIM selection, operational state |
| `TS_READY` | Protocol initialized; information query may be pending. Check `ts_bear_can_send()` |
| `TS_MO_START`, `TS_MO_ACTIVE` | A message is being handed to the modem |
| `TS_SHUTDOWN_WAIT` | Modem is being commanded inactive |
| `TS_POWERING_DOWN` | ENABLE low; UART remains enabled and serviced pending BOOTED low |
| `TS_FAULT` | Error, not proof of power-down. Follow the fault path below before attempting recovery |
| `TS_FAULT_HOLD` | ENABLE held while BOOTED is low; continue polling for late boot or use reviewed hardware recovery |

Read the state with `ts_bear_state()`. Use `TS_EVENT_STOPPED`, not a state value alone, to confirm that the SDK completed the stop sequence with ENABLE and BOOTED low. VIN and capacitor-backed rails may remain energized.

The shutdown poll checks BOOTED before checking the software deadline. If the poll sees BOOTED low when the deadline is due, it can complete normally if no fault has already been recorded and no message is incomplete. If it first detects a timeout with BOOTED still high, the SDK reports `TS_FAULT` and keeps servicing the UART. Continue polling: restart stays blocked until a poll observes BOOTED low and isolates the UART. That late low does not clear the fault or emit `TS_EVENT_STOPPED`.

While BOOTED is high after ENABLE falls, the SDK continues to read serial input within its poll budget, including messages split across polls. It accepts an unsolicited SIM status notification without replying. It answers a `messageOriginateSegment` request only for the retained, modem-accepted message, with a matching topic, message ID and valid data range, and then requires the modem's matching acknowledgement. Only one reply may be outstanding; another segment request before acknowledgement is a protocol error, even if transmission has completed. This starts no new application message and raises no delivery event. It answers no other shutdown requests. The following prevent `TS_EVENT_STOPPED` for that cycle:

| Shutdown input | Error `detail` |
|---|---|
| Any other complete protocol message, including a segment request with no accepted message retained | `TS_ERR_UNSUPPORTED` |
| Segment request with a mismatched message or invalid range, or a mismatched acknowledgement | `TS_ERR_PROTOCOL` |
| Another segment request before the pending reply is acknowledged, or acknowledgement before its transmission completes | `TS_ERR_PROTOCOL` |
| Segment reply still unsent or unacknowledged when BOOTED falls | `TS_ERR_PROTOCOL` |
| Segment request while an earlier reply is still being sent | `TS_ERR_BUSY` |
| Segment reply too large to build | `TS_ERR_CAPACITY` |
| Invalid or oversized message, or one still incomplete when BOOTED falls | `TS_ERR_PROTOCOL` |
| Serial read or write error | `TS_ERR_IO` |

Only the first of these errors is reported. Shutdown protocol compatibility remains unverified; verify any required shutdown-time exchanges before modem operation.

After a boot timeout in `TS_FAULT_HOLD`, keep polling without interrupting VIN: the SDK holds ENABLE high until a late BOOTED high, then enables UART service and begins shutdown. Follow the approved hardware recovery procedure if boot never completes.

## Events

| Event | Meaning | Hardware or workflow relevance |
|---|---|---|
| `TS_EVENT_READY` | Handshake complete | Protocol is initialized; does not establish network registration or delivery |
| `TS_EVENT_IMEI` | IMEI available via `ts_bear_imei()` | Print with `ts_activation_text()` to start activation |
| `TS_EVENT_SIGNAL` | Signal bars available | Commissioning and antenna checks |
| `TS_EVENT_MO_ACCEPTED` | Modem queued the message | Not delivery |
| `TS_EVENT_MO_DELIVERED` | Iridium confirmed receipt | Application may request orderly shutdown |
| `TS_EVENT_MO_FAILED` | Send failed. The outcome may be unknown | Application decides whether to resend |
| `TS_EVENT_MT_RECEIVED`, `TS_EVENT_MT_DROPPED` | Incoming message arrived or was rejected | Optional receive support |
| `TS_EVENT_STOPPED` | Normal SDK stop completed with ENABLE and BOOTED low | Permits planned VIN removal on qualified hardware; not proof of discharge |
| `TS_EVENT_ERROR` | Fault | Check `detail` for the cause |

## Typical duty-cycled application

A battery application can reduce idle consumption by starting the modem only for a report. Measure the resulting energy use on hardware. The reference application defaults to one checkout; a positive report interval enables repeated cycles in [`examples/msp430f169/main.c`](../../Telemetry_Station_SDK/examples/msp430f169/main.c):

```text
SLEEPING --(report due; start and qualify supply)--> WORKING
WORKING  --(delivery or send failure; request shutdown)--> FINISHING
FINISHING --(TS_EVENT_STOPPED)--> SLEEPING
```

```c
ts_bear_poll(&bear);                         /* every 1 ms; validate target service latency */
switch (ts_bear_state(&bear)) {
case TS_READY:  /* send once, then wait for TS_EVENT_MO_DELIVERED */ break;
case TS_OFF:    /* remove VIN only after TS_EVENT_STOPPED */            break;
case TS_FAULT:  /* inspect cause and BOOTED; no automatic retry */ break;
default:        break;
}
```

Run the same sequence with no hardware: [`simulated_demo`](../../Telemetry_Station_SDK/examples/host/simulated_demo.c).

## IMEI and activation

When the modem reaches `TS_READY` the SDK queries its IMEI (`TS_QUERY_IMEI_ON_READY`). `ts_activation_text()` formats it with the calculator and activation links. The IMEI is also planned to appear on the module label, so activation can start before your firmware is complete.

## Configuration

| SDK setting | Hardware relevance |
|---|---|
| `TS_TOPIC_ID` | Topic issued at activation |
| `TS_MAX_PAYLOAD` | Bytes per message from the Payload Optimizer. Sizes RAM buffers |
| `TS_CHARGE_TIMEOUT_MS` | Compile-time supply-qualification timeout; 120 s default. Set per qualified board, as below |
| `TS_BOOT_TIMEOUT_MS` | Software boot timeout after ENABLE, 30 s |
| `TS_SHUTDOWN_TIMEOUT_MS` | Software shutdown timeout after ENABLE low, 30 s |
| `TS_F169_SUPPLY_READY_FN` | F169 example only: name of a board-specific, nonblocking supply readiness callback; when unset ENABLE stays low |
| `TS_ENABLE_MT` | Receive support. Disable it to save RAM |
| `TS_LINE_CAP` | Serial line buffer size |
| `TS_F169_WATCHDOG` | F169 port only. Enables the hardware watchdog (needs a 32.768 kHz crystal) |

The MSP430F169 is the first reference host and has 2 KB of RAM; defaults and payload sizes must be selected for the actual host's RAM and stack budget. The driver's state is 808 bytes with the defaults, measured on a computer. See the [design notes](../../Telemetry_Station_SDK/docs/DESIGN.md).

## Porting

To use another microcontroller, copy [`ports/template`](../../Telemetry_Station_SDK/ports/template/ts_port_template.c) and implement the seven required callbacks and the supply_ready gate of `ts_platform_t`. The [porting guide](../../Telemetry_Station_SDK/docs/PORTING.md) lists the requirements. Reference ports:

| Port | Status |
|---|---|
| TI MSP430F169 | First reference port and current validation target |
| Linux and macOS with a USB-serial adapter | UART transport skeleton; current always-high BOOTED stub causes start to return BUSY. Requires lifecycle integration |
| STM32, Nordic, Microchip, ESP32 and other MCUs | Intended customer targets; porting and validation are tracked per MCU. Contributions welcome |

MCU compatibility depends on meeting the module's released electrical/timing limits and using a tested SDK port or equivalent driver.

## Validation status

| Item | Status |
|---|---|
| Driver shutdown behavior | With the limited segment reply, all 42 registered host tests passed with receive support enabled and disabled, and under address and undefined-behaviour sanitizers (2026-12-31). The line and branch coverage gate, with documented waivers, also passed with receive support enabled and disabled. This is software evidence only; physical shutdown and modem protocol compatibility remain open |
| Driver against BEAR Module EVT hardware | Planned at G2 after applicable test holds are lifted; schedule **[Pending decision]** |
| MSP430F169 port on target | UART accuracy, service latency, electrical compatibility and full startup/shutdown behavior remain unqualified |

**Next:** [implement or review your platform adapter](../../Telemetry_Station_SDK/docs/PORTING.md), then test it with the included sample.
