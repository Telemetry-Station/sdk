# 10 Requirements and Verification

This is the evidence checklist behind product claims. Each row says what must work, how it will be checked and whether that check is complete. A documented design is not the same as a tested module.

**For a quick decision:** [review product readiness](../RD_CHECKLIST.md). Use the requirement IDs below when asking for evidence or reporting a failed check.

Document ID: BEAR-RV-9704 | Revision: P6 (2026-12-31) | Status: Preliminary (Rev B engineering candidate)

Each requirement has an ID, a verification method (**T**est, **I**nspection, **A**nalysis, **D**emonstration) and a status. Rev A is a legacy design reference, not evidence for Rev B. Host simulation is software evidence only. Rev B routing and safety reviews are ongoing, and both modem-free and modem-equipped test orders remain on hold. Qualified, approved limits will be published in the [datasheet](../datasheet/BEAR-9704_Datasheet.md).

## Functional

| ID | Requirement | Method | Status |
|---|---|---|---|
| BEAR-REQ-001 | The module shall provide Iridium 9704 connectivity for sending and receiving messages | D | Defined |
| BEAR-REQ-002 | The module shall expose a serial interface at 230400 baud, 8N1 | T | Interface defined; exact modem baud tolerance and target operation are unverified |
| BEAR-REQ-003 | The module shall report boot completion on BOOTED; this does not establish protocol or network readiness | T | Defined |
| BEAR-REQ-004 | The IMEI shall be readable over the serial interface | D | Defined |
| BEAR-REQ-005 | The IMEI shall be printed on the module label | I | Target |
| BEAR-REQ-006 | The module shall not require a specific host MCU or vendor-specific host bus | I/T | Defined |

## Interface and power

| ID | Requirement | Method | Status |
|---|---|---|---|
| BEAR-REQ-010 | The module shall start only when ENABLE is asserted | T | Defined |
| BEAR-REQ-011 | The module shall complete the boot and shutdown handshake using ENABLE and BOOTED | T | Defined; verify physical sequencing and full shutdown protocol before modem operation |
| BEAR-REQ-012 | The host interface shall support documented powered-off and high-impedance host conditions | T | Rev B limits pending; verify both power domains, back-power behavior and any required isolation at EVT |
| BEAR-REQ-013 | The module shall accept the published regulated DC input range | T | Nominal 5 V via J1; approved range, source capability, inrush and fault behavior remain unqualified |
| BEAR-REQ-014 | The module shall support transmit bursts without host supply collapse | T/A | **Not demonstrated:** confirm energy margin, source response and transient behavior on hardware before authorizing operation |
| BEAR-REQ-015 | Disabled-state quiescent current shall be characterized and specified | T | No qualified Rev B limit; characterize at EVT |
| BEAR-REQ-016 | The host shall qualify VIN and stored energy before every ENABLE assertion; neither power-good nor elapsed time alone shall authorize startup | T/A | SDK gate exercised in host models; F169 defaults to not ready without board-specific monitoring. Monitor thresholds, hysteresis, interruption/requalification behavior and timing require hardware evidence |

## RF

| ID | Requirement | Method | Status |
|---|---|---|---|
| BEAR-REQ-020 | The RF path shall support the Iridium L-band | T | 50 Ω SMA interface proposed; test at EVT |
| BEAR-REQ-021 | The antenna configuration shall meet Iridium requirements | T | Maxtena M1621HCT-P-SMA reference selection; approved limits and regulatory review **[Pending decision]**; test planned |
| BEAR-REQ-022 | RF performance shall be documented for each supported antenna configuration | T | Configuration: SMA plus Maxtena reference antenna. Test limits **[Pending decision]** |

## Mechanical and environmental

| ID | Requirement | Method | Status |
|---|---|---|---|
| BEAR-REQ-030 | Operating temperature range shall suit outdoor remote sensing | T | Proposed target −40 °C to +85 °C **[Pending decision]**; confirm component limits and verify at DVT |
| BEAR-REQ-031 | The module shall pass vibration and shock tests (IEC 60068) | T | Planned |
| BEAR-REQ-032 | Mounting holes and connector positions shall match the approved mechanical drawing | I | Rev B geometry and customer drawing pending; Rev A dimensions are a legacy reference only |

## Firmware

| ID | Requirement | Method | Status |
|---|---|---|---|
| BEAR-REQ-040 | The SDK shall operate the module with no blocking calls | T | Defined (simulated modem) |
| BEAR-REQ-041 | After deasserting ENABLE on a booted module, the SDK shall maintain UART receive service and block restart until a poll observes BOOTED low and releases the UART. A reported timeout or shutdown error shall not authorize VIN removal | T | An unsolicited SIM status notification is accepted without reply. Only a segment request for a retained, accepted message is answered; other shutdown requests are reported as errors. Registered host tests passed with receive support enabled and disabled, sanitizer runs passed, and the line and branch coverage gate passed with documented waivers. Full request set, physical shutdown and protocol compatibility remain unverified |
| BEAR-REQ-042 | The SDK shall not resend a message automatically | T | Defined (simulated modem) |
| BEAR-REQ-043 | The SDK shall provide a reference host port, initially the TI MSP430F169 | T | In development |
| BEAR-REQ-044 | The portable SDK core shall support additional host ports through the documented platform interface without requiring changes to the core | T | Defined (simulated modem) |
| BEAR-REQ-045 | Applications shall distinguish protocol initialization, send acceptance, modem acceptance and delivery | T | `ts_bear_can_send()` plus checked submission; automatic-query contention tested on host |
| BEAR-REQ-046 | Charging shall be nonblocking, cancellable, and bounded independently of boot and shutdown | T | Charge gate, deadline wrap, timeout, cancellation and late boot tested on host. Each qualified board needs a validated charge timeout (or readiness before SDK start), verified from cold; the 120 s default does not approve cold start. Physical timing remains unverified |
| BEAR-REQ-047 | The reference port shall sustain the UART rate without overflow under its documented service schedule | T/A | 1 ms polling target; baud error, framing, worst-case latency and overflow require target evidence |

The MSP430F169 is the first reference host, not a product-use requirement. STM32, Nordic, Microchip, ESP32 and other MCU families are intended customer targets; each SDK port and its electrical compatibility must be validated independently. See the [firmware interface](07_Firmware_Interface.md).

## Compliance and quality

| ID | Requirement | Method | Status |
|---|---|---|---|
| BEAR-REQ-050 | The module shall meet the approvals in [09](09_Compliance_and_Quality.md) | T | Planned |
| BEAR-REQ-051 | Every unit shall pass an automated functional test | T | Planned |
| BEAR-REQ-052 | Every unit shall be traceable by serial number | I | Planned |

## Verification phases

| Phase | Activity |
|---|---|
| EVT | After applicable holds are lifted: bench bring-up, interface and power verification, SDK on target |
| DVT | Environmental, EMC pre-scan, RF performance, full requirements pass |
| Certification | Accredited laboratory testing |
| PVT and production | Process validation, functional test at every unit |

**Next:** [review the hardware validation plan](../../Telemetry_Station_SDK/tests/hardware/README.md). Run and record physical checks only under an approved, revision-specific procedure after the applicable hold is lifted.
