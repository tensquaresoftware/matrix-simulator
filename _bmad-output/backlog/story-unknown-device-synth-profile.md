---
id: 3
type: story
title: "Unknown Device synth profile"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-unknown-device-synth-profile
---

# Unknown Device synth profile

## Description

Synth Profile only offered Matrix-1000 and Matrix-6/6R, so there was no way to exercise Matrix-Control’s path for a device that answers Universal Device Inquiry but is neither known Matrix model.

Add an **Unknown Device** profile that replies with the same Oberheim manufacturer/family as the Matrix profiles, but member bytes `00 00`, and document those bytes in the README Protocol section.

This backlog story is the v7 record of the completed standalone v6 build `spec-unknown-device-synth-profile`.

## Requirements

- **REQ-01:** WHEN the completed change is used, Matrix-Simulator shall keep the behavior recorded in the v6 build `unknown-device-synth-profile`.

## Verification

Verify: Add an **Unknown Device** profile that replies with the same Oberheim manufacturer/family as the Matrix profiles, but member bytes `00 00`, and document those bytes in the README Protocol section.

## References

- companion — _bmad-output/backlog/feature-unknown-device-synth-profile-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-unknown-device-synth-profile` on 2026-12-24. Original build record kept as the plan beside this story.
