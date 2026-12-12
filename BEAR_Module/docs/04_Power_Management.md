# 04 Power Management

BEAR includes power conditioning and stored energy for modem transmit bursts.
The host must qualify stored energy before startup and follow the shutdown
handshake. Stored energy may remain after VIN is removed.

Document ID: BEAR-PM-9704 | Revision: P5 (2026-12-11) | Status: Preliminary

## What power management means

The module conditions its input power and stores energy for transmit bursts.
The host remains responsible for the readiness and sequencing rules below.

## What it means for your design

- Supply regulated **5.0 V ±5% (4.75–5.25 V)**, with at least **0.5 A**
  source capability. These are preliminary design values; total input current
  and burst margin require engineering validation.
- Keep ENABLE low until VIN and stored energy are qualified. The Rev A host
  connector does not expose a qualified energy-ready output. Charger input
  power-good alone is not evidence that stored energy is ready.
- The F169 engineering port assumes VIN is continuously valid from
  initialization and uses a provisional 60-second wait. This is **not a
  validated worst-case startup limit**. Qualify stored energy using the
  engineering unit's supplied procedure before enabling it. A production
  integration needs measured limits and margin or qualified monitoring.
  Requalify after loss or interruption of VIN.
- Module outputs may remain driven with VIN removed or the host unpowered.
  Verify the host's powered-off input limits or add suitable isolation.
- Do not remove VIN while BOOTED is high. After requesting shutdown, wait for
  `TS_EVENT_STOPPED`, which confirms ENABLE and BOOTED low, not that stored
  energy is discharged. A boot timeout does not authorize interrupting boot;
  follow the [fault-hold procedure](../../Telemetry_Station_SDK/docs/DESIGN.md#state-machine).
- Brownout ride-through, current in each operating state, usable energy, and
  shutdown performance remain unmeasured. Do not rely on ride-through.

## Source and operating considerations

The recommended source range is not permission to exceed absolute ratings.
Reverse-polarity and transient protections do not eliminate the need for
appropriate supply protection. Confirm the preliminary ratings in the
[datasheet](../datasheet/BEAR-9704_Datasheet.md) and do not assume an
unqualified lower-current source is sufficient.

The SDK can start the module before a report and shut it down after a confirmed
send. Power use and delivery time depend on installation, coverage and actual
measurements; no battery-life guarantee is established.

**Next:** [validate power and sequencing](../../Telemetry_Station_SDK/tests/hardware/README.md)
on the actual engineering unit before relying on any startup delay.
