# 09 Compliance and Quality

BEAR Rev A is not certified or production-qualified. This page separates planned approvals and factory controls from evidence already available. A selected modem or antenna does not by itself approve your finished product.

**For a deployment decision:** [contact support](11_Ordering_and_Support.md) with your countries and installation, and check the [release status](../RD_CHECKLIST.md). The tables below are plans, not certificates.

Document ID: BEAR-CQ-9704 | Revision: P4 (2026-11-21) | Status: Preliminary

Customers integrating a radio module need to know which approvals exist, what is inherited from the modem, and what is left to them. This document lays out the plan. Listed regions are markets under assessment, not committed approvals. Certificates are published here as they are issued.

## Certification plan

| Area | Scope | Standards (target) | Status |
|---|---|---|---|
| Iridium approval | Network access for the module and its antenna configurations | Iridium requirements for integrated devices | Not started; planned at G4; scope **[Pending decision]** |
| United States | Radio and EMC | FCC 47 CFR Part 15, applicable Part 25 requirements | Under assessment; scope **[Pending decision]** |
| Canada | Radio and EMC | ISED RSS standards, ICES-003 | Under assessment; scope **[Pending decision]** |
| European Union | Radio and EMC, safety | RED 2014/53/EU with EN 301 441, EN 301 489, EN 62368-1 | Under assessment; scope **[Pending decision]** |
| United Kingdom | Radio and EMC | UKCA | Under assessment; scope **[Pending decision]** |
| Australia and New Zealand | EMC | RCM | Under assessment; scope **[Pending decision]** |
| Other regions | Scope assessed on demand | Applicable local radio and EMC requirements **[Pending decision]** | Scope **[Pending decision]** |

The exact standards list and test scope is confirmed with the accredited test laboratory at the certification gate (G4). Details are published with the certificates.

**Modem approvals.** Any reuse of modem approvals, required labeling and RF-exposure conditions must be confirmed with the accredited test laboratory. Approved customer integration guidance will be published with the certificates **[Pending decision]**.

**What BEAR still needs.** Modem approvals do not certify BEAR. BEAR Rev A is **not certified**: no EMC test, Iridium network approval or regional assessment has been started. Status is tracked in the [R&D and release checklist](../RD_CHECKLIST.md).

## Environmental and material compliance

| Requirement | Status |
|---|---|
| RoHS (EU 2011/65/EU) | Design requirement |
| REACH substances reporting | Design requirement |
| WEEE labeling | Planned |
| Conflict minerals reporting | Supplier declarations and applicable customer/regulatory reporting scope **[Pending decision]** |
| Country of origin | Publish with product and order documentation |

## Electromagnetic compatibility and safety (design)

| Test | Standard | Status |
|---|---|---|
| ESD immunity | IEC 61000-4-2 | Planned (DVT) |
| Radiated immunity | IEC 61000-4-3 | Planned (DVT) |
| Electrical fast transient | IEC 61000-4-4 | Planned (DVT) |
| Surge | IEC 61000-4-5 | Planned (DVT) |
| Conducted emissions and radiated emissions | CISPR 32 / FCC Part 15 | Planned (DVT) |

## Quality system

| Topic | Approach |
|---|---|
| Design process | Gated development (see [Roadmap](../ROADMAP.md)), design reviews at each gate, requirements traceability ([10](10_Requirements_and_Verification.md)) |
| Manufacturing quality | Contract manufacturing with IPC-A-610 Class 2 workmanship and IPC J-STD-001 soldering, targeting an ISO 9001 certified partner |
| PCB | Built to IPC-6012 |
| Testing | Production target: every unit must pass an automated functional test, including power sequencing and modem communication; not yet implemented and qualified |
| Traceability | Serial number, lot and date code, linked to the modem IMEI and test results |
| Configuration control | Hardware revision letters. Changes recorded in the revision history. See [11](11_Ordering_and_Support.md) |
| Non-conformance | Internal process for failure analysis and corrective action |

For planning a unit test workflow, the SDK's [record consistency checker](../../Telemetry_Station_SDK/docs/ENGINEERING.md#evidence-and-production) can check a separately approved policy against recorded results and evidence hashes. Keep failed runs and retests together for review. The checker does not establish that a test was performed, approve a policy or authorize shipment; BEAR production testing and release controls remain unqualified.

## Security and data integrity

| Topic | Position |
|---|---|
| Transport | Iridium network link to the Iridium gateway |
| Integrity check | The SDK appends a CRC16 to every message to detect corruption. It is not authentication |
| Authentication and encryption | Application-level options (for example, authenticated payloads) are documented with the SDK as they become available |
| Firmware updates | The module's host interface does not accept firmware. Host firmware is yours |
| Vulnerability reports | Use the repository's [security policy](../../SECURITY.md) |

## Export and legal

| Item | Status |
|---|---|
| Export classification (ECCN, HS code) | Classification to be determined and published with ordering information **[Pending decision]** |
| Warranty | None. Modules are sold as-is under the [Telemetry Station Terms](https://telemetrystation.com/terms#hardware-warranty) |
| Integration documentation | Use the [hardware interface](03_Hardware_Interface.md) and [mechanical guide](08_Mechanical_and_Environmental.md) for preliminary information |

**Next:** [check the release criteria](../RD_CHECKLIST.md) and request the evidence needed for your market.
