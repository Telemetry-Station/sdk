# 04 Power Management

BEAR includes power conditioning and stored energy for modem transmit bursts.
The host must qualify stored energy before startup and follow the shutdown
handshake. Stored energy may remain after VIN is removed.

**Design hold:** Rev A did not establish adequate power for modem transients and is a legacy reference. Rev B is an engineering candidate with routing and safety review ongoing. Test orders for both modem-free and modem-equipped builds are on hold; this page does not authorize assembly or power-up.

Document ID: BEAR-PM-9704 | Revision: P6 (2026-12-31) | Status: Preliminary (Rev B engineering candidate)

## What power management means

The Rev B candidate charges its supercapacitors from the host's nominal 5 V
supply through the primary 10-pin J1 connector. The architecture does not
require a separate battery. VIN is owned by the host; the SDK controls ENABLE,
not VIN.

## What it means for your design

- **5 V nominal** is not a qualified input range. Source capability, charging
  transients and burst margin require engineering validation. Do not assume a
  legacy 0.5 A source is compatible.
- Keep ENABLE low until VIN and stored energy are qualified. J1 does not expose
  an energy-ready output; J1.10 remains no connect. Rev B proposes a separate
  READY indication as an input to a board-specific monitor, not as a
  standalone supply-health guarantee. Neither READY alone nor charger
  power-good substitutes for qualifying VIN and stored energy.
- The F169 reference firmware holds ENABLE low without a board-specific
  supply readiness check. After hardware approval, qualify VIN and stored
  energy before each start using the unit's approved procedure and monitor.
  Requalify after loss or interruption of VIN. A timer does not demonstrate
  readiness.
- Module outputs may remain driven with VIN removed or the host unpowered.
  Verify the host's powered-off input limits or add suitable isolation.
- After ENABLE goes low, keep the UART enabled and service its receiver until
  BOOTED falls. For normal shutdown, wait for `TS_EVENT_STOPPED` before removing
  VIN. It confirms the SDK completed the stop sequence, not that stored energy
  is discharged. A timeout does not establish safe shutdown or authorize
  interrupting boot. See [firmware fault handling](07_Firmware_Interface.md#driver-states).
- Brownout ride-through, current in each operating state, usable energy, and
  shutdown performance remain unmeasured. Do not rely on ride-through.

## Charge timeout

A qualified board configuration must set a suitable charge timeout. The SDK
default of 120 s is not compatible with every board: a cold, uncharged board may
need much longer. Either set
[`TS_CHARGE_TIMEOUT_MS`](07_Firmware_Interface.md#configuration) from validated
board data, or keep VIN applied and wait for the readiness monitor to qualify
before starting the SDK.

The timeout only limits the wait. Its expiry, or any elapsed time, never shows
that the board is ready; real readiness is still required on every start. A test
of the default timeout does not approve a board for cold start.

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
on the actual engineering unit only after the applicable test hold is lifted.
