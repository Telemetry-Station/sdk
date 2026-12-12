# Build and evidence review

Use this workflow to keep a build and test run together for review. It does
not program a device, approve a configuration or authorize shipment. The F169
example is bench firmware, not a production sensor application.

**Prerequisites:** Python 3, the TI MSP430 toolchain for a target build, an
order appropriate for the test, and a reviewed hardware procedure before
working on a device. For the computer-only sample, start with
[Getting started](GETTING_STARTED.md). For implementation details and limits,
see the [engineering reference](ENGINEERING.md).

Run commands below from `Telemetry_Station_SDK/`. Paths in uppercase are
placeholders: replace them with paths appropriate for your own environment.
Keep real orders, device identifiers, evidence, and output packages outside
the public repository. Do not publish a package without reviewing every file
for private data.

## 1. Build and review the memory budget

```sh
python3 tools/build_f169.py --order orders/bench.json --ccs-root CCS_DIRECTORY --output-parent BUILD_DIRECTORY
python3 tools/memory_budget.py BUILD_DIRECTORY/BUILD_NAME/build_manifest.json
```

The build prints its fresh output directory (`BUILD_NAME`). The budget report
shows RAM and flash capacity, used and free bytes, plus reserved stack, static
worst case and headroom. It requires the existing 64-byte static stack margin.
The map's RAM usage includes the reserved stack: do not add it again. The
stack figure is a conservative static estimate for this build, not a measured
high-water mark. A different application, compiler or feature set needs its
own build and target measurements. Neither tool flashes hardware.

The build manifest already identifies the frozen order, image and source
inputs. Compare the order and configuration with the intended device before
review. An order's name is just a label: `bench`, `draft`, or any other name
does not establish or prevent approval. The included orders are examples, not
approved production orders. A product needs its own explicit, reviewed
configuration and acceptance policy; this SDK does not produce a production
release or provide a production-order naming convention.

## 2. Package a candidate for review

Create a separate local JSON declaration, replacing the hash placeholders with
`order_sha256` and `image_sha256` from the generated build manifest. Replace
the reviewer and reference with your own review identifiers:

```json
{
  "disposition": "CANDIDATE",
  "reviewer": "REVIEWER",
  "reference": "REVIEW_REFERENCE",
  "order_sha256": "ORDER_SHA256",
  "image_sha256": "IMAGE_SHA256"
}
```

```sh
python3 tools/export_f169.py BUILD_DIRECTORY/BUILD_NAME REVIEW.json NEW_CANDIDATE_DIRECTORY
```

The destination's parent must exist, and the destination itself must not exist.
On success it contains the image, frozen order, build manifest, review
declaration and `candidate_manifest.json` with file hashes and a memory report.
The tool checks the image and order against the build manifest, checks that
the declaration identifies those exact bytes, and verifies the copied files.
Any mismatch or existing destination causes an error. If a write fails after the
directory is created, it may contain a partial package; inspect and remove only
that incomplete directory before retrying.

This declaration is an explicit handoff, **not an approval**: the tool cannot
authenticate the reviewer, prove the build manifest is genuine, determine
whether an order is production-ready, or verify flash read-back. The policy
owner must independently approve the intended image hash and test plan; never
populate an approved policy automatically from an unreviewed candidate.

## 3. Preserve each test run

Create a unit record with actual identity, image read-back identity, final state
and test results. Each result needs a unique `id`, a status such as `PASS` or
`FAIL`, and an `evidence` path relative to the source evidence directory.
Numeric results also need the actual `value` and `unit`. The [record checker
reference](ENGINEERING.md#evidence-and-production) describes the policy and
record fields. Do not mark an unperformed test as passing.

For example, the shape of one record is shown below. These placeholders are
not measurements or device identifiers; replace them with actual observations
before use. `verified_image_sha256` must come from a separately verified
read-back, not merely from the candidate manifest.

```json
{
  "board_serial": "UNIT_IDENTIFIER",
  "board_revision": "BOARD_REVISION",
  "station_id": "STATION_IDENTIFIER",
  "operator": "OPERATOR",
  "timestamp_utc": "UTC_TIMESTAMP",
  "verified_image_sha256": "READBACK_SHA256",
  "final_state": "off",
  "tests": [
    {"id": "example_voltage", "status": "PASS", "value": 1.5,
     "unit": "V", "evidence": "example-voltage.txt"}
  ]
}
```

```sh
python3 tools/package_evidence.py UNIT_RECORD.json --evidence-root ORIGINAL_EVIDENCE NEW_RUN_DIRECTORY
python3 tools/production_record.py APPROVED_POLICY.json NEW_RUN_DIRECTORY/record.json --evidence-root NEW_RUN_DIRECTORY
```

The first command copies each referenced file into a new directory and writes
the record with relative evidence paths and SHA-256 hashes. It preserves
results and does not change the original record or evidence. If an input
record already contains a hash, a mismatch stops packaging. Missing evidence,
paths outside the source root, duplicate test IDs and existing destinations
also stop it. A write failure can leave a partial directory; inspect and remove
only that incomplete directory before retrying.

The second command prints `RECORD_ACCEPTED` only when the required tests and
evidence match the independently approved policy; otherwise it prints `HOLD`
and exits nonzero. It cannot establish that the measurements are genuine.
Keep a separate package for each failed run and retest, alongside the
correction and reviewer decision. Do not overwrite or discard failed evidence.

## 4. Keep decisions separate

Computer tests show software behavior under the tested simulation. Design
qualification covers the actual hardware and configuration under approved
conditions. Per-unit tests cover the individual unit. A release owner must
review all applicable evidence and the final shipping state. None of these
steps is replaced by a build, a hash, or a terminal PASS.

**Next:** follow the [hardware validation procedure](../tests/hardware/README.md)
and record what was actually tested; BEAR hardware qualification remains
pending.
