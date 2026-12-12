# Transport adapters and integration outlines

This open-source SDK helps a host application use a BEAR Module or a supported
modem, and points users to [Telemetry Station](https://telemetrystation.com)
for activation. It is not the Telemetry Station service or its resource
evaluation, provisioning, messaging infrastructure, or licensed technology.

## Status

| Integration | SDK status | Validation |
|---|---|---|
| BEAR Module 9704, Iridium Certus, MSP430F169 | Native driver, host port, optional transport adapter | Host simulation; physical validation pending |
| Third-party 9704 development kit | Separate [Arduino example](../../Iridium_Development_Kit_9704/README.md) | Host tests; physical validation pending |
| Iridium 9602 | Placeholder only | Not implemented or tested |
| Iridium 9603 | Placeholder only | Not implemented or tested |
| Proposed 9604 with LTE-M | Placeholder only | Model, interface, networks and capabilities require confirmation; not implemented or tested |

Telemetry Station currently offers activation paths for Iridium SBD and
Iridium Certus. Contact [Telemetry Station](https://telemetrystation.com/contact)
to confirm a modem, plan, network, coverage and destination before purchase.
An activation offering is not evidence that an SDK driver is implemented.
BEAR purchase is not a prerequisite for discussing standalone-modem activation.

## Using the interface

`ts_transport_t` in [`ts_transport.h`](../include/ts_transport.h) is a borrowed
interface. The application owns the adapter, driver, platform and transport
objects for their entire use. Construct the BEAR adapter with
[`ts_bear_transport_init`](../include/ts_transport_bear9704.h); it initializes
the native driver and installs its own event callback. Do not initialize the
same native driver separately, overwrite its callback, or call either API
concurrently. Existing applications can keep using the native API unchanged.
The existing F169 build and CCS project keep using the native API; to use the
optional wrapper in a custom target build, add
[`adapters/ts_transport_bear9704.c`](../adapters/ts_transport_bear9704.c)
and the transport headers, then remeasure target memory and timing.

After a successful initialization, inspect `capabilities`, call `ops->start`,
poll from the main loop, and check `ops->can_send` and the result of `ops->send`.
The 9704 adapter uses its configured topic; zero allows identification but
prevents sending. After activation, update the adapter's `topic` to the assigned
value while the adapter is idle. `ops->identity` returns a borrowed pointer,
or NULL until known. The identity and signal events indicate when native driver
information changes; signal values are available through the native 9704
accessor. On receive, call `ops->receive` outside the callback; the 9704-specific
received topic is available in `adapter.received_topic` after a successful read.
When receive is compiled out, the capability is false and receive returns
`TS_ERR_UNSUPPORTED`.

All callbacks run in the polling context; keep them short and do not call
mutating driver APIs from them. Accepted means modem acceptance; network
delivery does not prove service or application receipt. A failed or timed-out
send may have an unknown outcome. The adapter does not automatically retry.
For power and fault recovery, continue following the
[9704 lifecycle](DESIGN.md#state-machine); a generic stopped event means the
adapter's shutdown completed, not that every external supply is de-energized.
[`test_transport.c`](../tests/test_transport.c) demonstrates the simulated flow.

`ts_future_modem_bind` explicitly returns `TS_ERR_UNSUPPORTED` and clears the
interface for each planned modem. It never simulates success or sends data.
It is a placeholder for later model-specific configuration and driver work.

## Integration outlines — to be continued

### Networks

- **Current commercial activation:** Iridium SBD and Iridium Certus, subject
  to service eligibility and commercial terms.
- **Future:** LTE-M and other networks require separate provider, regional
  coverage, service, capability, and security verification.
- To complete: supported deployment regions, prerequisites and live-test evidence.

### Protocols

- The 9704 driver implements its modem protocol. Other protocols must use
  independently verified vendor documentation and appropriate distribution rights.
- To complete: message size, addressing, asynchronous events, receive behavior,
  failure semantics, confirmation boundaries and conformance tests for each.

### Hosts

- MSP430F169 is the existing engineering reference; POSIX is a skeleton.
- To complete: MCU/OS, compiler, timer, nonblocking serial and power adapter,
  memory budget, electrical compatibility and hardware test results.

### Devices and BEAR modules

- The BEAR Module 9704 is a development-stage hardware product, not a requirement
  for using Telemetry Station activation. Its
  [integration guide](../../BEAR_Module/docs/06_Integration_Guide.md) contains
  preliminary safety and interface constraints.
- To complete: supported device revisions, wiring, activation prerequisites,
  application data and end-to-end verification for each product.

### Modems

- 9602, 9603 and proposed 9604/LTE-M: no driver, commands, capability limits,
  power sequencing or certification claims are supplied here.
- To complete: verify exact model and interface, document provider permissions,
  implement a nonblocking adapter, test failures and unknown delivery outcomes,
  and validate on real hardware before advertising support.

### Peripherals

- Sensors, GNSS, power monitors and other peripherals belong to the customer
  application; the optional GNSS code is separately configured.
- To complete: electrical compatibility, data ownership, timing, power and
  sample-integration tests for each peripheral.

## Publication boundary

Publish only approved customer interfaces, synthetic examples and integration
code. Do not add service implementation, proprietary evaluation or provisioning
logic, customer data, credentials, or manufacturing design files. Review
contributions under the [public repository boundary](../../CONTRIBUTING.md).
This does not retract any material or license previously published.
