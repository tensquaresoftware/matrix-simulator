---
id: 1
type: story
title: "MIDI From/To local app referential"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-midi-local-from-to
---

# MIDI From/To local app referential

## Description

Matrix-Simulator labels **MIDI From** / **MIDI To** from the Matrix synth’s point of view (From = app output, To = app input). That matches Matrix-Control’s editor wording, so both apps need identical port picks — which feels like a wiring bug.

Redefine the two combos in the simulator’s own I/O frame: **MIDI From** = listen (MidiInput), **MIDI To** = send replies (MidiOutput). Update logs, README, and one-shot preference migration so existing saved port IDs keep working with the same host-editor settings after upgrade.

This backlog story is the v7 record of the completed standalone v6 build `spec-midi-local-from-to`.

## Requirements

- **REQ-01:** Given the Options window, when it is laid out, then **MIDI From** appears above **MIDI To**.
- **REQ-02:** Given a working host editor with synth-centric From=Port2 / To=Port1, when the simulator uses local From=Port1 / To=Port2, then Device Inquiry still receives and replies.
- **REQ-03:** Given pre-change saved prefs (From=output ID, To=input ID), when the app launches once after upgrade, then ports reopen correctly without manual re-pick and migration does not re-swap on later launches.
- **REQ-04:** Given README usage section, when a developer follows it, then they configure host Out→simulator From and host In←simulator To.

## Verification

Verify: Given the Options window, when it is laid out, then **MIDI From** appears above **MIDI To**.

## References

- companion — _bmad-output/backlog/feature-midi-local-from-to-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-midi-local-from-to` on 2026-12-24. Original build record kept as the plan beside this story.
