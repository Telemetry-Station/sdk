# Porting to a new microcontroller

A port is the small adapter between the SDK and your microcontroller’s pins, serial connection and clock. A new board needs this adapter implemented and tested before its application can send a reading.

**First check:** [does the reference setup match your board?](GETTING_STARTED.md#3-pick-your-path) If it does, use that setup. Otherwise this is a firmware-development task; the template alone cannot operate hardware.

The driver never touches hardware directly. It calls the functions in a `ts_platform_t` ([`include/ts_platform.h`](../include/ts_platform.h)). To support a new MCU, fill in that struct. Start from [`ports/template/ts_port_template.c`](../ports/template/ts_port_template.c), which compiles as-is and has a TODO at each step. The MSP430F169 version in [`ports/msp430f169/`](../ports/msp430f169/ts_f169_port.c) is a worked example.

## What you provide

| Function | What it does |
|---|---|
| `serial_read` | Return the number of bytes stored (the driver asks for one), `0` if none, negative on error (such as lost bytes). Returns `int16_t` and must never exceed the requested capacity. Never block. |
| `serial_write` | Accept up to `length` bytes and return how many were taken (`int16_t`). May take fewer, never more than requested. Never block. |
| `serial_abort_tx` | Optional nonblocking cancellation of software-buffered TX without disabling RX; hardware-loaded bytes may finish. |
| `millis` | Monotonic elapsed milliseconds that keep advancing while the SDK runs. Do not use a clock that jumps when calendar time is corrected. Wraparound is handled. |
| `power_start` / `power_stop` | Assert/deassert ENABLE only; never switch VIN here. |
| `supply_ready` | Nonblocking stored-energy qualification before ENABLE. Template fails closed until implemented. NULL means the application explicitly qualifies supply before every start. |
| `uart_enable` | Enable the UART, or disable it and make its pins inputs so the module is not back-powered. |
| `boot_ready` | True once the module reports it has booted. |

Use interrupts to fill a receive buffer. At 230400 baud a byte arrives about every 43 microseconds, so polling a one-byte register will lose data.

## Serial settings

The reference port is configured for 230400 baud, 8N1. The modem guide describes 230 kbaud, 8N1; confirm its exact rate and tolerance with the vendor. Check your MCU clock and full link tolerance. The MSP430F169 port uses an external 8 MHz crystal; target-level performance remains to be verified.

## What "power management" means

The modem has transient power demands that a microcontroller supply may not support. A power design must be qualified for the actual host, modem and operating conditions; this SDK does not establish that the module's power design handles those loads. Your adapter must qualify supply readiness, drive ENABLE, read BOOTED and manage the serial interface without blocking.

The modem needs a complete shutdown handshake: after `power_stop`, keep UART serviceable until `boot_ready` falls, then release the UART before reporting `TS_EVENT_STOPPED`. Keep polling even after a shutdown timeout; the faulted driver retains UART while BOOTED is high and blocks restart until the low state is observed and processed. `STOPPED` confirms only the ENABLE/BOOTED handshake, not removal of all power.

During shutdown the driver incrementally accepts `299 simStatus` notifications without replying. It answers `299 messageOriginateSegment` only when an accepted message's retained topic, ID and payload match the requested range. This uses the existing segment encoder, not a new application transaction, and generates no delivery event. A matching response acknowledgment is required; incomplete response/acknowledgment at BOOTED low faults without STOPPED. Other complete frames cause `TS_ERR_UNSUPPORTED`; malformed frames cause `TS_ERR_PROTOCOL`. The complete request set and target behavior still require vendor/modem validation. The optional `serial_abort_tx` callback cancels bytes still in a port's software TX queue before `power_stop` without disabling reception; a byte already loaded in UART hardware may still finish. The MSP430F169 port implements this software-queue cancellation. Ports without it need their own validated strategy to prevent stale queued traffic during shutdown, particularly after faults.

The segment wire response and non-response to shutdown `simStatus` are demonstrated by Iridium's public TIL v2.0.9, pinned commit `f22c58c48c4974cfeae9093659f9e53fb449d46f`, [`9704TransceiverJspr.c`](https://gitlab.com/iridium/9704_launch_pad/arduino_library/-/blob/f22c58c48c4974cfeae9093659f9e53fb449d46f/src/9704TransceiverLibrary/9704TransceiverJspr.c), lines 1483–1522 and 1704–1731. This is implementation evidence, not enumeration of all shutdown requests or hardware qualification.

The shutdown responder conservatively permits only one segment response until its matching acknowledgment arrives. Another segment request before that acknowledgment faults, even after UART transmission completes. Pipelining and duplicate-acknowledgment semantics are not established; no clean STOPPED is reported for the faulted cycle.

The new callback changes `ts_platform_t`'s binary layout. Rebuild all objects together and zero-initialize every platform struct before assigning callbacks.

Hardware details are in the [BEAR Module documentation](../../BEAR_Module/README.md). The exact pins and logic levels of the BEAR Module 9704 are published at Rev A. The pins in the F169 port are bench wiring. Confirm voltage levels on both sides before connecting.

## Checklist

1. Copy `ports/template/ts_port_template.c` and fill in the seven required callbacks and the supply_ready gate.
2. Add the `src/` files to your build (`ts_names.c` and `ts_activation.c` are optional) and `include/` to your include path.
3. Apply VIN, establish ENABLE low, configure the supply-ready gate, initialize the driver once and request startup once. Call only `ts_bear_poll()` every 1 ms in the main loop; check API results and validate worst-case service latency.
4. Size your UART receive buffer for your loop period: at 230400 baud a byte arrives every 43 microseconds.
5. Connect to the module and watch for `TS_EVENT_READY`, then `TS_EVENT_IMEI`.
6. Send a message only after you have activated the modem and set `TS_TOPIC_ID`.
7. Before deployment, add a hardware watchdog kicked once per main-loop pass, and decide what your product does after `TS_FAULT`. See [Design notes](DESIGN.md#watchdog).

Run the host tests (`ctest`) with your compiler's warnings enabled to confirm the portable code builds cleanly. They do not test your port. Inject a receive overflow/error and verify the existing fault/shutdown path. A callback claiming more bytes than requested is rejected as `TS_ERR_IO`; this detects a broken callback contract but cannot undo a buffer overwrite performed inside a port.

Build-time checks reject invalid feature flags and poll budgets outside 1–65535, keeping the loop counter representable on 16-bit hosts. The default remains 64 bytes. Passing this check does not establish that a large budget meets your target latency; measure the configured port.


## Rev A integration contract — 2026-11-15

- VIN is supplied by the application. `power_start`/`power_stop` control ENABLE only. `STOPPED` confirms ENABLE/BOOTED low; capacitor-backed rails can still be energized.
- `supply_ready` must represent qualified stored energy, not charger PG. `TS_CHARGING` keeps ENABLE low and waits without blocking. Charge timeout or pre-enable failure reports `TS_ERR_SUPPLY` without asserting ENABLE. Charge timeout defaults to 120 s; an initially uncharged board may need substantially longer. Configure `TS_CHARGE_TIMEOUT_MS` for the validated system or precharge before calling start, while still independently verifying readiness on every start. The timeout is checked before readiness at the deadline. Boot and shutdown each have independent 30 s defaults. These are software policies, not measured modem limits. Shutdown may cancel charging; once ENABLE rises, the complete boot/shutdown handshake remains required.
- The F169 port keeps ENABLE low by default. Supply a nonblocking, board-specific `bool (*)(void *)` readiness check to `ts_f169_platform_with_supply()`; the example accepts its function name as `TS_F169_SUPPLY_READY_FN`. The example passes a NULL context. Rev A J1 has no supply-ready pin. After hardware approval, use a qualified method to check VIN and stored energy on each start; neither elapsed time nor charger PG is sufficient. This gate does not monitor brownout during a session. VIN interruption requires controlled recovery and requalification.
- `TS_EVENT_READY` means protocol initialization completed. `ts_bear_is_ready()` can remain true during an IMEI/signal query. Use `ts_bear_can_send()` and check `ts_bear_send() == TS_OK` before retiring a pending payload. Call mutating APIs in the main loop, not callbacks. No automatic retransmission follows an unknown delivery result.
- Poll every 1 ms for the reference configuration. At 230400 8N1 the input rate is 23040 bytes/s: a 64-byte poll budget requires a sustained interval below 2.78 ms. A 128-slot ring has 127 usable bytes, about 5.51 ms burst capacity. Budget both drain throughput and worst-case interrupt/loop latency; validate on the target.
- Unpowered host inputs must tolerate driven module outputs or have isolation. Buffer Ioff only applies when the buffer supply itself is zero. A disabled host UART does not establish electrical isolation.
- Adding `supply_ready` changes the platform struct and CHARGING changes state values. Rebuild all objects together; use symbolic enums and zero-initialize platform structs. NULL supply gates remain supported only under the explicit external-qualification contract.

**Next:** [validate the completed adapter on hardware](../tests/hardware/README.md). Computer tests alone do not validate a new port.

## Checking hardware revisions against the SDK

After each board revision, export the **top-level** schematic from the local board checkout and check the J1 pin/net map before updating the SDK or building an image for that revision. Run from `Telemetry_Station_SDK`:

```sh
kicad-cli sch export netlist --format kicadxml --output /tmp/bear-interface.xml /path/to/board/top-level.kicad_sch
python3 tools/check_bear_connector.py /tmp/bear-interface.xml
```

Keep the netlist local; the SDK does not need a copy of the hardware design. A pin mismatch (including a newly connected reserved pin) fails the check. Review the schematic and the final PCB mapping before adjusting the SDK definitions, harness instructions, and tests together.

A matching J1 map does not mean the interface behavior is unchanged. For power-path revisions, separately review logic levels and polarities, what the host can measure before ENABLE, whether ENABLE can be delayed internally, when BOOTED asserts/deasserts, how long VIN must remain applied, and whether the UART is electrically isolated when either side is off. Revisit boot/shutdown timeouts and fault handling if the revised design changes these guarantees. A draft control block or a schematic-only pass does not replace the board's hardware approval or justify enabling the modem.
