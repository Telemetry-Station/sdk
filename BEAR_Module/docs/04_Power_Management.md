# 04 Power Management

BEAR includes power conditioning and stored energy for modem transmit bursts.
The host must qualify stored energy before startup and follow the shutdown
handshake. Stored energy may remain after VIN is removed.

**Design hold:** the Rev A supply has not been shown adequate for modem transient loads. Do not fit or operate the modem on this design until the power path has been reviewed or redesigned and physically verified.

Document ID: BEAR-PM-9704 | Revision: P5 (2026-12-11) | Status: Preliminary

## What power management means

The module conditions its input power and stores energy for transmit bursts.
The host remains responsible for the readiness and sequencing rules below.

## What it means for your design

- The preliminary input target is **5.0 V ±5% (4.75–5.25 V)**. A 0.5 A
  source was an earlier design assumption, not a qualified minimum: total input
  current, transients and burst margin require engineering validation.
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

The preliminary source target is not a qualified operating range or an
absolute rating. Reverse-polarity and transient protection behavior has not
been qualified; appropriate source protection and complete fault-path review
remain necessary. See the [datasheet](../datasheet/BEAR-9704_Datasheet.md);
do not assume any source current capability is sufficient without validation.

The SDK can start the module before a report and shut it down after a confirmed
send. Power use and delivery time depend on installation, coverage and actual
measurements; no battery-life guarantee is established.

**Next:** [validate power and sequencing](../../Telemetry_Station_SDK/tests/hardware/README.md)
on the actual engineering unit before relying on any startup delay.
