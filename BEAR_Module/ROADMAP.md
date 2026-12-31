<p align="right"><img src="assets/TelemetryStation.svg" width="112" alt="Telemetry Station" /></p>

# Roadmap

This page answers “what must happen before I can deploy it?” The project is in design review; hardware testing, approvals and production preparation remain ahead.

**Next:** use the [release checklist](RD_CHECKLIST.md) for completion evidence, or [request evaluation availability](docs/11_Ordering_and_Support.md).

Document ID: BEAR-RM-001 | Revision: P6 (2026-12-28) | 2026-12-28

BEAR Module products move through standard hardware development gates toward a host-independent, production-qualified satellite communications module. Each gate has defined exit criteria, so you can see exactly what a given status means. Dates are published with each gate as it is scheduled. Qualification is not complete while the product is in G1.

The [R&D and release checklist](RD_CHECKLIST.md) summarizes completed and remaining product milestones. Target sales availability is **April 1, 2027**, subject to validation, approvals, and production readiness; this is not a confirmed release date. Intermediate milestone dates and evaluation-kit availability remain **[Pending decision]**.

| Gate | Name | What it means | Exit criteria | Status |
|---|---|---|---|---|
| G0 | Concept | Product definition, target users, interface and architecture | Product brief and system architecture approved | Complete |
| G1 | Design | Detailed electrical, mechanical and firmware design | Modem interface designed; protected supply, assembly and integration assumptions resolved; design reviewed | In progress: Rev A engineering design under review; **not production or PCBA ready** |
| G2 | EVT (engineering validation) | First hardware built and brought up on the bench | Power sequencing, UART link and IMEI readout demonstrated with the SDK | Planned; schedule **[Pending decision]** |
| G3 | DVT (design validation) | Full characterization and pre-compliance testing | All requirements in the [verification plan](docs/10_Requirements_and_Verification.md) verified or dispositioned | Planned; schedule **[Pending decision]** |
| G4 | Certification | Regulatory and Iridium approvals | Certificates issued for the target regions | Planned; scope and schedule **[Pending decision]** |
| G5 | PVT (production validation) | Pilot build on the production line | Yield and test coverage targets met | Planned; schedule **[Pending decision]** |
| G6 | General availability | Orders accepted and shipped | Rev A datasheet PDF, support channel, public status page and SLA, customer quickstarts and decoder examples, published evaluation-kit dates, changelog, and public customer interface/mechanical documentation available | Tentative target **2027-04-01**; not committed; see [release checklist](RD_CHECKLIST.md) |

## Firmware and tools

| Item | Status |
|---|---|
| Telemetry Station SDK: driver, MSP430F169 reference port, host test suite | Alpha |
| SDK hardware validation on BEAR Module EVT units | Planned at G2; date **[Pending decision]** |
| Payload Optimizer export for the SDK | See telemetrystation.com/payload-optimizer |
| Host MCU compatibility | Designed to be host-independent; STM32, MSP430, Nordic, Microchip, ESP32 and other MCU ports are intended and validated individually |
| Customer quickstarts | Arduino, STM32 and Raspberry Pi guides planned; exact supported versions and validation status tracked per guide |
| Sample decoders | Local sample decoder and golden vectors available; guided live destination setup remains planned |
| Changelog | Public repository [changelog](../CHANGELOG.md) |
| Public service status and SLA | Public status page and service-level terms planned; URL, availability objectives and response targets **[Pending decision]** |
| Evaluation-kit availability | Firm public dates are a launch-readiness deliverable; date **[Pending decision]** until build and supply readiness are confirmed |

The MSP430F169 is the first reference host. SDK validation on BEAR engineering units is planned at G2.

## Beginner setup

The intended first-use flow is a labeled connection, a ready-to-load sample, activation, one deliberate send and a visible decoded result. The current engineering reference does not yet provide that complete experience. Hardware kit readiness, supported-board packages and first-time-user testing are tracked in the [beginner setup acceptance criteria](RD_CHECKLIST.md#beginner-setup-acceptance-criteria).

## The BEAR Module family

The BEAR Module 9704 is the first product. Further family members will share the same host interface conventions, SDK and Telemetry Station workflow. They will be announced as they reach design gate G1.

## Progress update — 2026-12-28

G1 (design) remains **in progress**, at status **DESIGN REVIEW REQUIRED**. The Rev A KiCad design is available for
review, including an 80 × 60 mm four-layer PCB. It is not released for production or PCBA. Customer interface drawings are planned.

The removable modem socket is deferred; the existing Rev A design uses a
solder-down modem footprint and does not implement a socket. Energy-ready
sequencing, power margins and host integration remain open. Supply protection has
been added to the design but has not been built or tested; assembly mappings need
confirmation at first build.
The historical assumed current envelope is not adequate to qualify the power
design; review or redesign is required before modem assembly. The available
first-stage assembly files are drafts, not an orderable modem assembly.
No hardware has been built, so no later gate has been advanced.

The [SDK](../Telemetry_Station_SDK/README.md) is ready for bench use, with 100% line and branch test coverage and a
single-checkout MSP430F169 reference application that reports each step on the serial console. Validation on BEAR hardware is
**NOT YET RUN**. The April 1, 2027 availability target remains tentative.
