---
id: 8
type: story
title: "Matrix-6/6R realistic launch behavior"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-matrix-6-6r-launch-behavior
---

# Matrix-6/6R realistic launch behavior

## Description

Matrix-Simulator’s Matrix-6/6R profile always answers Universal Device Inquiry with provisional member `01 00`, but real Matrix-6 / 6R units often ignore Inquiry. Matrix-Control PR #37 now unlocks those synths via a Master-parameter dump after Inquiry timeout, so the simulator no longer matches the discovery path Control needs to exercise.

Make the simulator’s Matrix-6/6R behavior match that reality for discovery: stay silent on Device Inquiry for the realistic path, and answer a Master-parameters request with a Matrix-6/6R-length Master dump that Control’s discovery filter accepts. Keep a separate provisional Inquiry profile for Control’s `01 00` path. Keep Matrix-1000 and Unknown Device Inquiry paths unchanged.

This backlog story is the v7 record of the completed standalone v6 build `spec-matrix-6-6r-launch-behavior`.

## Requirements

- **REQ-01:** Given realistic Matrix-6/6R profile and Matrix-Control discovery, when Inquiry times out and Control requests Master, then the simulator returns a 478-byte accepted Master dump and Control detects the Matrix-6 family without a firmware version from Inquiry.
- **REQ-02:** Given provisional Matrix-6/6R Inquiry profile, when Control sends Inquiry, then the simulator replies with member `01 00` and Control can detect without Master fallback.
- **REQ-03:** Given Matrix-1000 profile, when Control sends Inquiry, then detection stays Inquiry-only as today (no 6/6R Master dump from the simulator).
- **REQ-04:** Given realistic Matrix-6/6R profile and a Device Inquiry request, when the request arrives, then the simulator sends no Identity Reply and logs the ignore.
- **REQ-05:** Given the README Usage/Protocol sections, when a developer pairs with Matrix-Control, then the documented 6/6R paths match Control PR #37 (Inquiry first, then Master for realistic).

## Verification

Verify: Given realistic Matrix-6/6R profile and Matrix-Control discovery, when Inquiry times out and Control requests Master, then the simulator returns a 478-byte accepted Master dump and Control detects the Matrix-6 family without a firmware version from Inquiry.

## References

- companion — _bmad-output/backlog/feature-matrix-6-6r-launch-behavior-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-matrix-6-6r-launch-behavior` on 2026-12-24. Original build record kept as the plan beside this story.
