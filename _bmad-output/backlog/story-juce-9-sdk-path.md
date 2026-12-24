---
id: 6
type: story
title: "Switch default macOS JUCE SDK to JUCE-9"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-juce-9-sdk-path
---

# Switch default macOS JUCE SDK to JUCE-9

## Description

Configure failed because the default macOS JUCE path pointed at a removed `…/SDKs/JUCE/` tree while the machine now has versioned folders `JUCE-8` and `JUCE-9`.

Point the macOS JUCE default at the versioned JUCE-9 SDK folder on the maintainer volume and update project agent notes from JUCE 8 to JUCE 9. Wipe the stale Debug build tree once so CMake is not pinned to the old JUCE-8 source path.

This backlog story is the v7 record of the completed standalone v6 build `spec-juce-9-sdk-path`.

## Requirements

- **REQ-01:** WHEN the completed change is used, Matrix-Simulator shall keep the behavior recorded in the v6 build `juce-9-sdk-path`.

## Verification

Verify: Point the macOS JUCE default at the versioned JUCE-9 SDK folder on the maintainer volume and update project agent notes from JUCE 8 to JUCE 9. Wipe the stale Debug build tree once so CMake is not pinned to the old JUCE-8 source path.

## References

- companion — _bmad-output/backlog/chore-juce-9-sdk-path-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-juce-9-sdk-path` on 2026-12-24. Original build record kept as the plan beside this story.
