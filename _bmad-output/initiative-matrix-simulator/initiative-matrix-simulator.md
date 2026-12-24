---
type: initiative
title: "Matrix-Simulator keeps a MIDI Device Inquiry simulator that host editors can discover"
covers: []
okrs: []
sources: []
companions:
  - _bmad-output/initiative-matrix-simulator/deferred-work.md
after: []
status: done
risk: low
---

# Matrix-Simulator

## Description

This initiative holds the Matrix-Simulator work that v6 tracked as standalone build specs. There was no PRD and no `epics.md`. The nine completed builds now live as backlog stories with their original plans.

## Outcome

A developer can pair Matrix-Control or another host editor with Matrix-Simulator and exercise Device Inquiry, profiles, and the surrounding desktop app behavior already shipped.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | Completed standalone simulator builds migrated from v6 | backlog stories | |

## Invariants

- **INV-1 — Device Inquiry SSOT:** Protocol bytes stay in `Source/DeviceInquiry.h`.
- **INV-2 — Standalone GUI app:** Matrix-Simulator stays a `juce_add_gui_app`, not a plugin.

## Done when

- The nine migrated backlog stories remain `done` with their original acceptance criteria preserved in the plans.
- Deferred items from v6 stay listed for manual triage.

## Boundaries

- Non-goal: inventing a v6 epic breakdown that never existed.
- Non-goal: changing product behavior during this migration.

## References

- companion — _bmad-output/initiative-matrix-simulator/deferred-work.md

## Notes

- Decision: 2026-12-24 migration placed completed standalone specs in `backlog/` because they had no epic or story numbers.
- Parked: v6 `deferred-work.md` items remain for manual triage.
