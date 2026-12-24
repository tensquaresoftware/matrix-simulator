---
id: 7
type: story
title: "Luthier-style cross-platform scaffold (GUI app)"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-luthier-cross-platform-scaffold
---

# Luthier-style cross-platform scaffold (GUI app)

## Description

Matrix-Simulator only has macOS Apple Silicon CMake presets and a thin CMakeLists, so Windows and Linux cannot be built the Luthier way. It was never Luthier-scaffolded (no `.luthier.json`).

Keep `juce_add_gui_app` and existing `Source/`. Graft Luthier multi-platform CMake, artefacts copy, sidecar, IDE helpers, and docs — adapted for a GUI app, not a plugin conversion.

This backlog story is the v7 record of the completed standalone v6 build `spec-luthier-cross-platform-scaffold`.

## Requirements

- **REQ-01:** Given clean macOS tree, when `macos-debug-arm64` configure+build, then app still builds.
- **REQ-02:** Given presets file, when listed on each OS, then that OS’s presets appear; file contains windows-* and linux-*.
- **REQ-03:** Given artefacts ON after build, when checking the maintainer artefacts path for OS/arch, then `Standalone/Matrix-Simulator` artefact exists.
- **REQ-04:** Given `.luthier.json`, when read, then JUCE-9 macOS and Win/Linux `…/JUCE` match Always.
- **REQ-05:** Given Source/, when compared to before, then no MIDI/UI rewrite and no `juce_add_plugin`.

## Verification

Verify: Given clean macOS tree, when `macos-debug-arm64` configure+build, then app still builds.

## References

- companion — _bmad-output/backlog/chore-luthier-cross-platform-scaffold-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-luthier-cross-platform-scaffold` on 2026-12-24. Original build record kept as the plan beside this story.
