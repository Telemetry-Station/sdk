<p align="left"><img src="assets/TelemetryStation.svg" width="112" alt="Telemetry Station" /></p>

# BEAR Module 9704 R&D and Release Checklist

This checklist defines when BEAR can be called ready. Checked boxes describe completed work at the stated scope; they do not turn a preliminary design into a validated product.

**Buying decision:** start with [the evaluation guide](../docs/EVALUATION.md). **Setup quality:** use the [beginner acceptance criteria](#beginner-setup-acceptance-criteria) below.

Document ID: BEAR-RD-9704 | Revision: P7 (2026-12-28) | Status: Preliminary

Updated: 2026-12-28 | Current stage: **G1 - Design** (Rev A design review required)

## Availability

**Target sales availability: April 1, 2027 (2027-04-01).**

This date is tentative, not a confirmed release date. BEAR Module 9704 is in development and is not yet production-qualified. Availability depends on hardware validation, applicable regulatory and Iridium approvals, and production readiness. Dates for the remaining milestones and BEAR evaluation kits are not yet confirmed.

## Development status

Checked items are documented or available as described. Unchecked items are remaining release deliverables. A defined interface or requirement does not mean that hardware testing is complete. Proposed specifications remain **[Pending decision]** until finalized and verified.

| Stage | Status | Customer milestone |
|---|---|---|
| G0 - Concept | Complete | Product scope and architecture defined |
| G1 - Design | In progress: Rev A KiCad design under review, not production or PCBA ready | Detailed hardware design and interface specifications |
| G2 - Engineering validation (EVT) | Planned | BEAR engineering units demonstrated with the SDK |
| G3 - Design validation (DVT) | Planned | Electrical, RF, environmental, and host compatibility verified |
| G4 - Certification | Planned | Applicable approvals for supported regions and configurations |
| G5 - Production validation (PVT) | Planned | Production build, unit testing, and traceability validated |
| G6 - General availability | Tentative target: 2027-04-01 | Orderable products, released documentation, and customer support |

See the [roadmap](ROADMAP.md) for milestone details and the [requirements and verification plan](docs/10_Requirements_and_Verification.md) for individual requirements.

## Product definition

- [x] Iridium 9704-based module and intended remote sensing/OEM applications described in the [product brief](docs/01_Product_Brief.md).
- [x] Host-independent architecture with an external customer MCU described in the [system architecture](docs/02_System_Architecture.md).
- [x] Signal functions, 230400 baud/8N1 UART, and ENABLE/BOOTED handshake defined in the [hardware interface](docs/03_Hardware_Interface.md). Rev A electrical limits and connector pin assignments are preliminary; verification is pending at EVT.
- [x] Input protection, regulation, burst-energy storage, and sequencing functions described in [power management](docs/04_Power_Management.md). The Rev A power design needs transient-current review or redesign before modem assembly; measured performance is pending EVT.
- [x] [Preliminary datasheet](datasheet/BEAR-9704_Datasheet.md) and [requirements with verification methods](docs/10_Requirements_and_Verification.md) available.
- [x] Portable C99 alpha [SDK](../Telemetry_Station_SDK/README.md), simulated-modem tests, and first MSP430F169 reference port available. Validation on BEAR hardware is pending.
- [x] Customer-facing integration and quality summaries are available in the [hardware interface](docs/03_Hardware_Interface.md) and [quality plan](docs/09_Compliance_and_Quality.md).
- [ ] Launch configurations, supported regions, and evaluation-kit contents finalized.

## Detailed design

- [x] A preliminary input-voltage target (5.0 V ±5 %) is documented in [power management](docs/04_Power_Management.md); required source current and burst margin are not established.
- [x] Host connector (Molex Micro-Fit 3.0 43045-1012), mating parts, pin assignments, 3.3 V logic thresholds, absolute ratings, and unpowered-host behavior specified in the [hardware interface](docs/03_Hardware_Interface.md).
- [x] Antenna/RF configuration (SMA, 50 Ω; Maxtena M1621HCT-P-SMA reference antenna), connection requirements, and integration constraints specified in [antenna and RF](docs/05_Antenna_and_RF.md).
- [x] Dimensions (80 × 60 mm), mounting (4 × M3), and connector positions specified in [mechanical and environmental](docs/08_Mechanical_and_Environmental.md). Environmental limits require DVT validation; approved customer mechanical drawings remain pending.
- [x] Rev A schematic, routed four-layer PCB, populated BOM and fabrication outputs completed for design review.
- [x] Preliminary datasheet available with Rev A design values.
- [ ] Rev A design review closed, including confirmation of the modem land pattern.
- [ ] Deferred: design and qualify a removable modem socket if physical modem interchange is needed later.
- [x] Supply protection added to the engineering design (untested).
- [ ] Verify supply protection on hardware, complete energy-ready sequencing, and confirm assembly mappings and placement.
- [ ] Modem supply current and t_BOOT / t_DOWN / t_UART timing characterized and compared with applicable manufacturer requirements.

## SDK and engineering reference

- [x] Optional transport interface and BEAR 9704 adapter implemented; the existing MSP430F169 firmware and native driver remain available. Host tests cover the adapter and a synthetic alternative; see [integration outlines](../Telemetry_Station_SDK/docs/EXTENDING.md).
- [x] Future 9602, 9603, and proposed 9604/LTE-M integration scaffolding returns unsupported rather than claiming a working driver. Model and capability validation remain outstanding.
- [x] Computer-only first-reading simulation and local sample decoder available; no live service or hardware validation is implied.
- [x] Build-candidate, memory-budget, and evidence-record review workflow documented and host-tested. These tools do not establish production approval or prove physical measurements; see [build and evidence review](../Telemetry_Station_SDK/docs/BUILD_AND_EVIDENCE.md).

## Engineering validation (EVT)

- [ ] BEAR engineering units built and brought up.
- [ ] Power rails, inrush, transmit-burst behavior, thermal performance, and power-loss/shutdown behavior tested.
- [ ] ENABLE/BOOTED sequencing, UART communication, IMEI readout, timing, disabled-state current, and unpowered-host behavior tested on BEAR units.
- [ ] SDK send/receive, delivery reporting, fault handling, restart, and safe shutdown demonstrated with the MSP430F169 reference host on BEAR hardware.
- [ ] Antenna/link operation and end-to-end activation, payload delivery, and decoding demonstrated.

## Design validation (DVT)

- [ ] Electrical ratings, operating-state current/energy, timing, and thermal derating characterized across supported conditions.
- [ ] RF performance verified for each supported antenna configuration.
- [ ] Temperature, humidity, shock/vibration, and reliability testing completed for the specified operating environment.
- [ ] Applicable EMC, ESD, immunity, and safety pre-compliance testing completed.
- [ ] Advertised host/SDK compatibility verified, with tested platform and toolchain versions identified.
- [ ] Requirements verification and representative field trials completed; release-critical defects resolved.

## Certification and compliance

- [ ] Applicable standards and approval scope confirmed for each supported market and configuration.
- [ ] Applicable regulatory and Iridium approvals completed, with certificate identifiers, approved antennas, and integration conditions available.
- [ ] Applicable material compliance, labeling, country-of-origin, and export/customs information available.
- [ ] Customer documentation identifies module approvals and any remaining end-product certification obligations. See [compliance and quality](docs/09_Compliance_and_Quality.md).

## Production readiness

- [ ] Production-intent pilot build completed with validated assembly quality, yield, and test coverage.
- [ ] Automated per-unit functional testing validated, including power sequencing, modem communication, and IMEI readout.
- [ ] Serial/lot traceability linked to IMEI, hardware revision, and unit test results.
- [ ] Production configuration consistent with the qualified design and applicable approvals.
- [ ] ESD-protective packaging, labeling, production supply, and fulfillment ready.
- [ ] Manufacturing release approved and customer interface/mechanical documentation available through [support](docs/11_Ordering_and_Support.md).

## Customer release

- [ ] Rev A datasheet PDF available with verified ratings, timing, pinout, mechanical data, approved configurations, and revision history.
- [ ] Tested Arduino, STM32, and Raspberry Pi quickstarts, sample payload decoders, and matching test vectors available.
- [ ] SDK release baseline, compatibility, known limitations, and release notes available in the [changelog](../CHANGELOG.md).
- [ ] Orderable part numbers, kit contents, pricing, lead times, and confirmed evaluation-kit dates available in [ordering and support](docs/11_Ordering_and_Support.md).
- [ ] Sales terms (sold as-is, no hardware warranty), support, lifecycle, and product-change notification terms available before sales.
- [ ] Product/service status page and approved service-level terms available.
- [ ] Required validation, approvals, and production readiness completed; customer sales availability confirmed.

## Beginner setup acceptance criteria

These are proposed release gates, not claims about the current engineering prototype. The beginner path must work with the supplied hardware instructions and a ready-to-use platform adapter.

- [ ] Select one exact supported host board and ship a tested adapter board or keyed, labeled harness, compatible supply, antenna and programming/USB connection. No soldering, connector crimping or voltage measurements in normal customer setup.
- [ ] Publish a complete kit contents list, connector-orientation photos, exact supported tool versions and installation steps for each supported operating system.
- [ ] Provide a ready-to-load sample and a short setup flow. First obtain the real module ID without sending paid messages; then activate and set the topic in one clearly identified place.
- [ ] Make the first live sample a deliberate single-send action. Explain that it is sample data, show delivery and shutdown, and provide an exact route to view the decoded result. Repeated sending must be an explicit choice.
- [ ] Report progress in ordinary language: charging, starting, connecting, sending, delivered and safe to disconnect. Every error should identify the next action; charge waits must not look like frozen boot timers.
- [ ] Handle supply qualification and normal reset/shutdown behavior in the released kit. Customers must not estimate capacitor charge time or understand modem sequencing to use it.
- [ ] Test the published instructions with at least five first-time users who did not develop the product. Target at least four completing connection, loading and module-ID readout within 15 minutes without verbal coaching; record tool-installation time separately.
- [ ] Measure activation and live delivery separately under documented sky and service conditions; do not promise a satellite delivery deadline based on setup time. Confirm all participants can distinguish queued, delivered and received by their application.
- [ ] Test first-run mistakes: wrong serial port, disconnected cable, inactive service, no sky view and interrupted setup. Record assistance required and resolve blockers before describing the kit as beginner-ready.

## Revision history

| Date | Revision | Summary |
|---|---|---|
| 2026-12-28 | P7 | Record the planned soldered removable socket and open protection and assembly work |
| 2026-12-22 | P6 | Clarify that power, integration and manufacturing qualification remain open and Rev A is not released for PCBA production |
| 2026-12-11 | P5 | Record completed SDK and engineering-reference work and narrow public hardware details; physical validation and release gates remain open |
| 2026-11-15 | P4 | Clarify readiness and first-use path; single-checkout firmware and local decoder available; full kit and live validation remain pending |
| 2026-11-07 | P3 | Rev A KiCad design complete (design review required). Detailed-design inputs filled from Rev A; Altium replaced by KiCad. |
| 2026-11-03 | P2 | Progress update: design in progress, SDK bench checkout available; no production gate advanced. |
| 2026-10-29 | P1 | Initial product-readiness checklist. Current status: design in progress. Tentative sales target: April 1, 2027. |

## Progress update — 2026-12-28

G1 (design) remains **in progress** at **DESIGN REVIEW REQUIRED**. The Rev A KiCad design is available for review; the removable socket is deferred, and power, integration and manufacturing qualification remain open.
Customer interface drawings are planned.
Boards are not ordered until the modem land pattern is confirmed.
No hardware has been built. Validation on BEAR hardware is **NOT YET RUN**. The April 1, 2027 availability target
remains tentative.
