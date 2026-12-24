---
id: 4
type: story
title: "Firmware inquiry digits (no decimal)"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-firmware-inquiry-digits
---

# Firmware inquiry digits (no decimal)

## Description

The simulator copied the Firmware field as left-aligned ASCII (including a decimal point), so Matrix-Control showed `V1.20` while real Oberheim hardware sends right-justified digits without a point (`V120`).

Restrict the Firmware field to at most four digits, pack Device Inquiry `<rev0..3>` as right-justified ASCII with leading spaces, and document the wire format.

This backlog story is the v7 record of the completed standalone v6 build `spec-firmware-inquiry-digits`.

## Requirements

- **REQ-01:** WHEN the completed change is used, Matrix-Simulator shall keep the behavior recorded in the v6 build `firmware-inquiry-digits`.

## Verification

Verify: Restrict the Firmware field to at most four digits, pack Device Inquiry `<rev0..3>` as right-justified ASCII with leading spaces, and document the wire format.

## References

- companion — _bmad-output/backlog/bugfix-firmware-inquiry-digits-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-firmware-inquiry-digits` on 2026-12-24. Original build record kept as the plan beside this story.
