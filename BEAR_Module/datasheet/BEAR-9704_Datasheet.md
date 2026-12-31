<p align="right"><img src="../assets/TelemetryStation.svg" width="112" alt="Telemetry Station" /></p>

# BEAR Module 9704 Datasheet

Use this reference to identify the proposed host interface and which limits still require qualification. This is not a released hardware specification.

**New to the product?** Read the [product brief](../docs/01_Product_Brief.md). **Connecting hardware?** Follow the [integration checklist](../docs/06_Integration_Guide.md), then use these tables to verify compatibility.

Document ID: BEAR-DS-9704 | Revision: P8 (2026-12-31) | Status: Preliminary (Rev B engineering candidate)

Rev A is a legacy design reference, not the Rev B specification. Rev B routing and safety review are ongoing. Test orders for both modem-free and modem-equipped builds are on hold. This draft does not authorize assembly, power-up, or modem operation.

The BEAR Module 9704 is designed as a host-independent satellite communications module for production-qualified deployment. It is currently in development and is not yet production-qualified. The TI MSP430F169 is the first SDK reference host, not a requirement for using the module.

## Features

- Iridium 9704 satellite modem for IoT messaging
- Power circuitry with boot and shutdown sequenced by the host/SDK
- Proposed supercapacitor storage for transmit bursts, charged from the host's nominal 5 V input through J1; no separate battery required by the candidate architecture
- UART interface, 230400 baud 8N1
- ENABLE and BOOTED handshake signals
- SMA antenna connector (50 Ω); Maxtena M1621HCT-P-SMA reference antenna
- Host logic thresholds, powered-off compatibility, and isolation requirements pending qualification
- Telemetry Station SDK in portable C99, with an MSP430F169 first reference port
- Host-independent interface: UART, ENABLE and BOOTED; no specific host MCU required

## Applications

Remote environmental monitoring, asset tracking, marine and polar buoys, agriculture, utilities, infrastructure.

## Block diagram

```mermaid
flowchart LR
  VIN --> PWR[Power management]
  PWR --> MODEM[Iridium 9704]
  MODEM --> RF[RF path] --> ANT
  HOST[Host MCU] -- ENABLE --> PWR
  PWR -. Proposed readiness indication .-> HOST
  MODEM -- BOOTED --> HOST
  HOST <-- "UART TXD/RXD" --> MODEM
```

## Signals

| Signal | Direction (module) | Description |
|---|---|---|
| VIN | In | Host-supplied nominal 5 V; SDK does not switch it |
| GND | Power | Ground |
| ENABLE | In | High starts the module. Low starts shutdown |
| BOOTED | Out | High when boot completes; not proof of network readiness. Low after shutdown |
| TXD | Out | Serial data to host |
| RXD | In | Serial data from host |
| TX_ACTIVE | Out | Optional transmit indicator |
| ANT | RF | Antenna connection |

Primary host connector J1: existing pinout retained in the Rev B candidate. Molex Micro-Fit 3.0 43045-1012 (2 × 5, 3.0 mm pitch, keyed). Mating housing 43025-1000 with 43030-0007 crimp terminals.

| J1 pin | Signal | J1 pin | Signal |
|---|---|---|---|
| 1 | VIN | 2 | VIN |
| 3 | GND | 4 | GND |
| 5 | ENABLE | 6 | BOOTED |
| 7 | TXD | 8 | RXD |
| 9 | TX_ACTIVE | 10 | Reserved (no connect) |

J1.10 remains no connect; J1 provides no energy-ready output. The candidate proposes a separate readiness indication for a board-specific monitor. See [03 Hardware interface](../docs/03_Hardware_Interface.md).

RF connector J2: SMA jack (Rev A reference: Amphenol 132134, vertical).

## Ratings and characteristics

| Parameter | Min | Typ | Max | Basis |
|---|---|---|---|---|
| Absolute maximum supply voltage | | | | Not established; complete input and fault-path qualification required |
| Preliminary source-voltage target (VIN) | | 5.0 V | | Nominal only; operating range pending qualification |
| Supply source capability | | | | Pending qualification; do not assume legacy Rev A 0.5 A source compatibility |
| Host input and output levels | | | | Pending electrical qualification; Rev A levels do not qualify the Rev B interface |
| Unpowered behavior | | | | Pending qualification; module outputs may back-power an unpowered host |
| Current, disabled (ENABLE low) | | | | Characterize at EVT; no Rev B limit established |
| Current, transmit | | | Characterize at EVT | Total input current and stored-energy margin require measurement |
| Operating temperature | −40 °C target | | +85 °C target | Confirm component limits and verify at DVT **[Pending decision]** |

## Timing

| Parameter | Description | Value |
|---|---|---|
| t_VIN | Supply applied to ENABLE allowed | Qualify VIN and stored energy before every start; neither elapsed time nor power-good is sufficient. Rev B timing pending qualification |
| t_BOOT | ENABLE high to BOOTED high | Not published by Iridium. Characterize at EVT; the SDK uses a timeout |
| t_DOWN | ENABLE low to BOOTED low | Not published by Iridium. Characterize at EVT |
| t_UART | BOOTED high to first serial command | Not published by Iridium. Characterize at EVT |

Use the UART only after BOOTED rises. Keep it serviced after ENABLE falls until BOOTED falls. For a normal shutdown, wait for `TS_EVENT_STOPPED` before removing VIN; stored energy may remain. See [04 Power management](../docs/04_Power_Management.md).

## RF, mechanical, environmental

| Parameter | Value |
|---|---|
| Frequency | Iridium L-band, 1616 to 1626.5 MHz |
| Antenna impedance | 50 Ω |
| Antenna | Maxtena M1621HCT-P-SMA (2.8 dBic) reference selection; approved gain limits and installation conditions **[Pending decision]** |
| Conducted transmit power (modem) | Publish permitted specifications and verify at EVT **[Pending decision]** |
| Dimensions and mounting | Rev B geometry is pending approval. The [legacy mechanical reference](../docs/08_Mechanical_and_Environmental.md) is not a Rev B fit drawing |
| Mass | Weigh at EVT **[Pending decision]** |
| Environmental | See [08](../docs/08_Mechanical_and_Environmental.md) |

## Regulatory

See [09 Compliance and quality](../docs/09_Compliance_and_Quality.md).

## Ordering

See [11 Ordering and support](../docs/11_Ordering_and_Support.md).

## Revision history

| Revision | Date | Change |
|---|---|---|
| P8 | 2026-12-31 | Separate Rev A reference values from the held Rev B candidate; update readiness and shutdown |
| P7 | 2026-12-28 | Clarify unverified source capability and input fault limits |
| P6 | 2026-12-22 | Correct combined component-tolerance charge-time calculation; physical qualification remains open |
| P5 | 2026-12-11 | Update preliminary interface and verification status |
| P4 | 2026-11-15 | Clarify integration steps, design-value status, BOOTED meaning and host-owned sequencing |
| P3 | 2026-11-15 | Correct supply qualification and unpowered-host limits; synchronize SDK lifecycle requirements |
| P2 | 2026-11-07 | Rev A design values: connector and pinout, supply, logic levels, protection, t_VIN, RF and mechanical. Unpublished modem currents and timing marked for EVT characterization |
| P1 | October 2026 | Preliminary release |

**Next:** [connect using the integration checklist](../docs/06_Integration_Guide.md); stop at the first unmet prerequisite.
