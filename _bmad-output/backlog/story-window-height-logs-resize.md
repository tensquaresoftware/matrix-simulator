---
id: 2
type: story
title: "Window height resize for Status logs"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-window-height-logs-resize
---

# Window height resize for Status logs

## Description

The main window was locked at 500×500, so the Status log could not grow when more MIDI activity needed to be visible.

Allow vertical resize only (fixed 500 px width, minimum height 500), with leftover height going to the existing Status log layout; drop the maximise button so fullscreen cannot break the width lock.

This backlog story is the v7 record of the completed standalone v6 build `spec-window-height-logs-resize`.

## Requirements

- **REQ-01:** WHEN the completed change is used, Matrix-Simulator shall keep the behavior recorded in the v6 build `window-height-logs-resize`.

## Verification

Verify: Allow vertical resize only (fixed 500 px width, minimum height 500), with leftover height going to the existing Status log layout; drop the maximise button so fullscreen cannot break the width lock.

## References

- companion — _bmad-output/backlog/feature-window-height-logs-resize-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-window-height-logs-resize` on 2026-12-24. Original build record kept as the plan beside this story.
