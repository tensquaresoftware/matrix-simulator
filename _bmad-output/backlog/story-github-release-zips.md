---
id: 9
type: story
title: "Publish three-OS Release ZIPs on tagged GitHub Releases"
covers: []
after: []
refined: true
hitl: false
risk: low
v6_key: spec-github-release-zips
---

# Publish three-OS Release ZIPs on tagged GitHub Releases

## Description

Tagged CI can rebuild Release on three OS, but it does not zip or publish. There are still no downloadable GitHub Release assets.

Keep the `ci-success` gate and three-OS Release rebuild. Pack each OS into a ZIP, then create a public GitHub Release. Local Release presets remain the one-machine compile path; CI is the easy three-OS path.

This backlog story is the v7 record of the completed standalone v6 build `spec-github-release-zips`.

## Requirements

- **REQ-01:** Given a matching tag and green `ci-success`, when Release finishes, then GitHub Release `X.Y.Z` has `Matrix-Simulator-X.Y.Z-macOS.zip`, `-Windows.zip`, `-Linux.zip`, and `SHA256SUMS.txt`.
- **REQ-02:** Given a mismatched tag, a commit that is not on `main`, or missing `ci-success`, when the workflow starts, then it fails before publishing.
- **REQ-03:** Given a Universal macOS Release build, when packing starts, then the app binary contains both `arm64` and `x86_64`.
- **REQ-04:** Given a packed ZIP, when listed, then it contains the app, `LICENSE`, and `README.txt`.
- **REQ-05:** Given this implementation session, when work stops, then no tag and no GitHub Release exist.

## Verification

Verify: Given a matching tag and green `ci-success`, when Release finishes, then GitHub Release `X.Y.Z` has `Matrix-Simulator-X.Y.Z-macOS.zip`, `-Windows.zip`, `-Linux.zip`, and `SHA256SUMS.txt`.

## References

- companion — _bmad-output/backlog/feature-github-release-zips-plan.md

## Notes

- Decision: Migrated from v6 standalone spec `spec-github-release-zips` on 2026-12-24. Original build record kept as the plan beside this story. This spec arrived on `origin/main` after the first migration inventory.
