# 03 Hardware Interface

This is the connection contract: which wire does what, which voltages are compatible, and when the module may start or stop. A wrong connection can interrupt communication or damage hardware.

**Before wiring:** [check the integration hold](06_Integration_Guide.md). The tables describe the proposed interface, not approved wiring or electrical limits.

Document ID: BEAR-HI-9704 | Revision: P7 (2026-12-31) | Status: Preliminary (Rev B engineering candidate)

Rev B retains the published J1 pinout from Rev A. Routing and safety review are ongoing, and both modem-free and modem-equipped test orders remain on hold. Rev A electrical values are legacy reference only and do not establish Rev B compatibility.

## Signals

Directions are relative to the module. These are preliminary design values, not verified hardware specifications.

| Signal | Direction | Type | Function | Required |
|---|---|---|---|---|
| VIN | Input | Power | Host-supplied nominal 5 V; charges module supercapacitors | Yes |
| GND | Reference | Ground | Power and signal return | Yes |
| ENABLE | Input | Logic | High requests startup, low requests orderly shutdown | Yes |
| BOOTED | Output | Logic | High when the modem has finished booting. Low after shutdown | Yes |
| TXD | Output | Logic | Serial data from the module (host receives) | Yes |
| RXD | Input | Logic | Serial data to the module (host transmits) | Yes |
| TX_ACTIVE | Output | Logic | High while the modem is transmitting | Optional |
| ANT | RF | RF | Antenna connection | Yes |

Treat TXD as invalid until BOOTED is high. J1.10 remains no connect. The Rev B candidate proposes a separate READY indication, not a signal on J1. It requires board-specific host integration; READY alone is not a qualified indication of supply health. The monitor interface and electrical limits are not released.

## Serial interface

| Parameter | Value |
|---|---|
| Format | 8 data bits, no parity, 1 stop bit (8N1) |
| Baud rate | 230400 (as used by the SDK reference port) |
| Flow control | None |
| Protocol | JSPR, the 9704's JSON-based command protocol, implemented by the SDK |
| Logic levels | Pending qualification. See [Host compatibility](#host-compatibility) |

At 230400 baud a byte arrives about every 43 microseconds. Use interrupt- or DMA-driven reception with buffering, and service that buffer regularly. Validate baud error, framing and service latency on the target; exact modem baud tolerance has not been verified. See [Integration guide](06_Integration_Guide.md).

## Power sequencing

The modem must complete a full start-up and shutdown cycle. The host is responsible for the order of events. The SDK implements the sequence below, but its behavior has not been qualified on this hardware.

### Start-up

```mermaid
sequenceDiagram
    participant H as Host MCU
    participant M as BEAR Module 9704
    H->>H: Set module-facing inputs to high impedance or low
    H->>M: Apply VIN
    H->>H: Qualify VIN and stored energy (SDK supply_ready gate)
    H->>M: ENABLE high
    M-->>H: BOOTED high (modem has booted)
    H->>H: Initialise UART pins and peripheral
    H->>M: Serial handshake (SDK)
    M-->>H: Ready
```

1. Before power is applied, ensure ENABLE is low and avoid driving the module UART input. Verify isolation and powered-off pin behavior for the intended host.
2. Apply VIN and qualify VIN and stored energy before asserting ENABLE on every start (see t_VIN below).
3. Drive ENABLE high.
4. Wait for BOOTED to go high. The SDK waits up to `TS_BOOT_TIMEOUT_MS`.
5. Only now initialise the UART pins and start communicating.

### Shutdown

```mermaid
sequenceDiagram
    participant H as Host MCU
    participant M as BEAR Module 9704
    H->>M: Command modem inactive (SDK)
    M-->>H: Acknowledged
    H->>M: ENABLE low
    H->>H: Keep the UART enabled and serviced
    M-->>H: BOOTED low (modem has shut down)
    H->>H: Set module-facing inputs to high impedance or low
    H->>M: Remove VIN (optional)
```

1. On the normal path the SDK requests that the modem go inactive. Do not send new application traffic.
2. Drive ENABLE low.
3. Keep the UART enabled and service its receiver until BOOTED goes low.
4. Set module-facing pins to high impedance or low.
5. On normal completion, wait for `TS_EVENT_STOPPED` before removing VIN. A timeout or error is not completion.

The SDK services shutdown-time input while BOOTED is high and answers only a limited message-data request for a message the modem has already accepted. Hardware behavior and any required shutdown-time exchanges must be verified before modem operation. See [firmware fault handling](07_Firmware_Interface.md#driver-states) for the timeout and input-error behavior.

### Rules

- After ENABLE goes high, wait for BOOTED high before driving ENABLE low again.
- After ENABLE goes low, wait for BOOTED low before driving ENABLE high again.
- Do not deliberately remove VIN before orderly shutdown completes. Unexpected supply loss is a fault; ride-through performance has not been measured. See [04 Power management](04_Power_Management.md).

The Iridium 9704 modem requires this handshake. Interrupting a boot or shutdown can damage it.

## Timing parameters

| Symbol | Parameter | Value |
|---|---|---|
| t_BOOT | ENABLE high to BOOTED high | Not established for this design. Characterize at EVT |
| t_DOWN | ENABLE low to BOOTED low | Not established for this design. Characterize at EVT |
| t_VIN | VIN valid to ENABLE allowed | Qualify VIN and stored energy. Rev A charge estimates are not Rev B limits; a delay or power-good alone does not establish readiness |
| t_UART | BOOTED high to first serial command accepted | Not established for this design. Characterize at EVT |

The SDK uses a provisional default boot timeout (30 s), configurable with `TS_BOOT_TIMEOUT_MS`; its suitability requires validation.

## Host compatibility

Rev B input thresholds, output levels, drive limits, and powered-off behavior remain unqualified. Do not assume compatibility with 3.3 V or 5 V hosts from Rev A design values. Module outputs can drive an unpowered host; verify both power domains and add isolation where needed before connection.

## Connector

| Item | Status |
|---|---|
| Host connector type and pitch | J1: Molex Micro-Fit 3.0 43045-1012, 2 × 5, 3.0 mm pitch, keyed and polarized |
| Host pin assignment | 1, 2 VIN · 3, 4 GND · 5 ENABLE · 6 BOOTED · 7 TXD · 8 RXD · 9 TX_ACTIVE · 10 reserved (no connect) |
| RF connector | J2: 50 Ω SMA jack (Rev A reference: Amphenol 132134, vertical) |
| Mating parts | Molex 43025-1000 housing with 43030-0007 crimp terminals; SMA plug antenna or cable |
| Evaluation adapter board | Define and publish with the evaluation-kit interface package **[Pending decision]** |

**Next:** [work through the integration checklist](06_Integration_Guide.md) with these limits at hand.
