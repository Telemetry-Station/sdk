# 04 Power Management

BEAR stores energy so a small supply can support brief transmit bursts. That storage must charge before startup, and it can remain energized after the input supply is removed. The current design still needs a host that qualifies charging and follows the shutdown procedure.

**Your next decision:** check the regulated source and startup assumptions under [What it means for your design](#what-it-means-for-your-design), then follow the [connection guide](06_Integration_Guide.md).

Document ID: BEAR-PM-9704 | Revision: P4 (2026-11-15) | Status: Preliminary (Rev A design values; measurement pending at EVT)

## What power management means

A satellite modem is a demanding electrical load. Most of the time it draws little. When it transmits, it draws short bursts of much higher current. A supply sized only for a typical microcontroller can sag during a burst. The modem or the microcontroller can then reset, and messages fail in ways that are hard to diagnose.

The module reduces the supply design work, but source sizing and stored-energy qualification still require validation. In the BEAR Module, power management means four jobs:

| Job | What it does for you |
|---|---|
| **Protect** | Guards the input against reversed connections, over-voltage and transients from cables and batteries |
| **Regulate** | Converts your supply into the exact voltages the modem needs |
| **Store energy** | Holds energy locally so transmit bursts do not collapse your supply or require an oversized source |
| **Sequence** | Provides the ENABLE/BOOTED interface; the host and SDK perform the required startup and shutdown order |

## Power architecture

This is the Rev A design summary. Measured customer specifications will be published in the
[datasheet](../datasheet/BEAR-9704_Datasheet.md) after EVT.

```mermaid
flowchart LR
    VIN["VIN 5 V"] --> PROT["Input protection<br/>Q1 reverse P-FET, D1 6.0 V TVS"]
    PROT --> CHG["Charge control<br/>U2 [component redacted], 0.40 A"]
    CHG --> STORE["Energy storage<br/>C1 + C2, 2.5 F at 4.18 V"]
    STORE --> MODEM["Iridium 9704<br/>V_BAT_MAIN / V_BAT_PA"]
    STORE --> LDO["U8 [component redacted]<br/>3.3 V I/O rail"]
    LDO --> MODEM
    LDO --> LOGIC["Host buffers<br/>U3-U7 [component redacted]"]
    EN[ENABLE] --> LOGIC --> MODEM
    MODEM -->|boot status| LOGIC --> BOOTED[BOOTED]
```

| Block | Function | Rev A implementation |
|---|---|---|
| Input protection | Reverse-polarity and transient protection | Q1 [component redacted] high-side P-FET (reverse polarity: no current flows); D1 [component redacted] TVS (V_RWM 6.0 V, clamps transients); U2 over-voltage protection to 18 V |
| Current limiting and charge control | Limits inrush and source current | U2 [component redacted] supercapacitor charger. Charge current 0.36 / 0.40 / 0.44 A (min / typ / max), set by a 750 Ω R_ISET. This also limits inrush |
| Energy storage | Supplies transmit-burst current | Two 5 F / 2.7 V supercapacitors in series (2.5 F), charged to 4.18 V (4.14 to 4.23 V), with balancing resistors. Usable energy and burst margin require EVT measurement and confirmation against permitted modem limits **[Pending decision]** |
| Regulation | Produces modem and interface rails | The modem supply runs directly from the bank. U8 [component redacted] LDO makes the 3.3 V I/O and buffer rail. Modem supply limits are not published here pending publication clearance |
| Sequencing and supervision | Applies the ENABLE and BOOTED handshake | ENABLE is buffered to the modem with a 100 kΩ pull-down (off by default). No hardware supervisor in Rev A: the host qualifies stored energy before ENABLE |

## What it means for your design

- **Source sizing.** Use a regulated 5.0 V ±5 % (4.75 to 5.25 V) source rated for at least 0.5 A. The charger design range is 0.36–0.44 A, before resistor tolerance and quiescent current; verify total input current at EVT. The bank supplies bursts. R_ISET = 1.5 kΩ gives 0.18–0.22 A before tolerances and overhead, so it does not establish compatibility with a 0.2 A source; source capability and sustained-load recovery require requalification.
- **Charge qualification.** Component tolerance increases the calculated charge interval to about 38 s before thermal regulation and system load. There is no measured worst-case charge time. The F169 bench port waits 60 s from initialization, with VIN already valid and continuously applied. This is a provisional engineering policy, not a production guarantee. Verify stored-energy readiness using the engineering unit’s supplied test procedure before running it; a production port must use a validated delay or voltage/status qualification with margin and hysteresis. After VIN loss, requalify the bank; do not infer its charge from elapsed MCU uptime.
- **Status signals.** TP5 CHG_PG indicates valid charger input, not a charged bank. TP4 CHG_STAT indicates the charge threshold and also blinks on faults; it requires fault and startup qualification. Neither is on J1. See [TI [component redacted] datasheet](https://www.ti.com/lit/ds/symlink/[component redacted].pdf). Rev A has no energy-ready signal on J1; pin 10 remains NC.
- **Host power loss.** Module outputs can remain driven while the energy bank is charged. Ioff applies when the buffers' own V_CC is zero, not when the host loses power. Verify the host's powered-off input limits or add isolation. Removing VIN does not immediately discharge the bank. See [TI [component redacted] datasheet](https://www.ti.com/lit/ds/symlink/[component redacted].pdf).
- **Brown-out ride-through (target).** Energy storage is intended to support a clean shutdown after VIN is lost. Hold-up energy, duration and shutdown performance require EVT measurement **[Pending decision]**; do not assume guaranteed ride-through. The charger is designed to block reverse current.
- **Supply options.** Regulated DC only. Above 6 V the TVS conducts; reversed polarity is blocked.

## Power budget worksheet

Iridium does not publish the 9704's supply current, so module currents are measured at EVT through the Rev A 10 mΩ sense resistor. Until then, use the design envelope below.

| State | Module current | Duration | Per message |
|---|---|---|---|
| Off (ENABLE low, bank full) | Characterize at EVT; Rev A test limit < 5 mA | Most of the time | |
| Boot | Characterize at EVT | t_BOOT | |
| Idle, registered | Characterize at EVT; design assumption < 0.15 A | Until sent | |
| Transmit burst | From the bank: 2.0 A design envelope, not a modem specification. Burst timing and average current require EVT measurement **[Pending decision]**. Charger 0.36–0.44 A before resistor tolerance and overhead; verify total VIN current | Per message | |
| Shutdown | Characterize at EVT | t_DOWN | |

Energy per message depends on how long the modem needs to find a satellite. Sky view and antenna quality matter. See [05 Antenna and RF](05_Antenna_and_RF.md).

**Duty cycling.** For battery systems, evaluate energy use by keeping the module off between reports, starting it just before a send, and shutting it down after delivery is confirmed. The SDK supports this with `ts_bear_start()` and `ts_bear_shutdown()`.

## Operational recommendations

| Recommendation | Reason |
|---|---|
| Keep wiring between your supply and VIN short and heavy | Voltage drop during burst charging |
| Place the module near its source and keep its antenna cable short | Reduces losses and noise |
| Do not remove VIN while BOOTED is high | Allow a clean shutdown |
| Keep ENABLE low during your own power-up | Avoids starting the modem before your supply is stable |
| Use the SDK's `TS_EVENT_STOPPED` before cutting power | It confirms the shutdown handshake finished |

**Next:** [validate power and sequencing](../../Telemetry_Station_SDK/tests/hardware/README.md) on the actual unit before relying on a startup delay.
