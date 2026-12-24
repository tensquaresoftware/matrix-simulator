---
id: 5
type: story
title: "Show app version label on button row"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-app-version-label
---

# Show app version label on button row

## Description

The UI did not show the shipped app version, so users could not tell which build they were running while configuring MIDI ports.

Bump the CMake project version to 1.1.0 (SSOT), expose it via JUCE application version macros, and show a right-aligned `(App v…)` label on the same row as Refresh Ports and Clear Logs.

This backlog story is the v7 record of the completed standalone v6 build `spec-app-version-label`.

## Requirements

- **REQ-01:** WHEN the completed change is used, Matrix-Simulator shall keep the behavior recorded in the v6 build `app-version-label`.

## Verification

Verify: Bump the CMake project version to 1.1.0 (SSOT), expose it via JUCE application version macros, and show a right-aligned `(App v…)` label on the same row as Refresh Ports and Clear Logs.

## References

- companion — _bmad-output/backlog/feature-app-version-label-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-app-version-label` on 2026-12-24. Original build record kept as the plan beside this story.
