---
type: migration
title: Move v6 planning and implementation artifacts into the v7 initiative layout
status: done
created: 2026-12-24
---

# Migration plan — Matrix-Simulator v6 to v7

Guillaume approved this plan on 2026-12-24. The ticket tree below is now in place. After rebase onto `origin/main`, `spec-github-release-zips.md` was migrated the same way as the other done standalone builds.

## Answers

| Question | Answer | Reason |
|---|---|---|
| Planning content is `_bmad-output/planning-artifacts/` (empty) and implementation content is `_bmad-output/implementation-artifacts/` (8 done standalone specs + `deferred-work.md`). Anything elsewhere? | Yes, that is all; none elsewhere | Confirmed 2026-12-24 |
| Will this work touch other repositories, or should planning files keep their own git history apart from the code? (`workspace`) | No | Confirmed 2026-12-24; setup answer `repo_topology = monorepo` |
| Finish in-progress v6 stories first? | Not applicable | Every spec is `done`; none in progress or in review |
| Fold unstarted story files into entries? | Not applicable | No unstarted stories |

## Backup

- `.v6-v7-migration-backup-20261224-2232/`
- Contains `_bmad/` as it stood at v6 cleanup, plus a full copy of `_bmad-output/` (9 files).
- The backup folder ignores itself (`*` in its `.gitignore`) and must not be committed.

## Detect signals

Matched:

- Story files in the implementation folder named `spec-<slug>.md` whose frontmatter has `status:` (and `route:` on most files). These are standalone v6 build records, not numbered epic stories.

Not matched:

- No `epics.md`, no `sprint-status.yaml`
- Empty planning folder: no dated PRD, brief, UX, or architecture folders
- No `specs/spec-<slug>/SPEC.md`
- No 6.13 pre-release spec folders
- No `active_initiative` and no `initiative-*/` folder yet

## Inventory

Source folders, read from the backup because setup removed the v6 path keys:

- Planning: `_bmad-output/planning-artifacts/` — empty
- Implementation: `_bmad-output/implementation-artifacts/`

| File | Kind | Status | Type | Baseline |
|---|---|---|---|---|
| `spec-midi-local-from-to.md` | standalone build | done | feature | `0f2babc058941ca09f56c141d44ba32729ef276c` |
| `spec-window-height-logs-resize.md` | standalone build | done | feature | missing |
| `spec-unknown-device-synth-profile.md` | standalone build | done | feature | missing |
| `spec-firmware-inquiry-digits.md` | standalone build | done | bugfix | missing |
| `spec-app-version-label.md` | standalone build | done | feature | missing |
| `spec-juce-9-sdk-path.md` | standalone build | done | chore | missing |
| `spec-luthier-cross-platform-scaffold.md` | standalone build | done | chore | `11f04ec8bccd32cf3a800cfe202df0ff872c5764` |
| `spec-matrix-6-6r-launch-behavior.md` | standalone build | done | feature | `13bf1d9d2881a0d38f6f98c219d70874e20f39a3` |
| `spec-github-release-zips.md` | standalone build | done | feature | `dddba03589dfee2f39b162771ba70681e7be3b85` |
| `deferred-work.md` | legacy deferred list | n/a | n/a | n/a |

No `party-mode/`, `project-context.md`, `brainstorming/`, `specs/`, or `forge/`.

## Target tree

```text
_bmad-output/
  initiative-matrix-simulator/
    initiative-matrix-simulator.md
    deferred-work.md
    tickets/
      tickets.toml
    archive-v6/
  backlog/
    story-midi-local-from-to.md
    feature-midi-local-from-to-plan.md
    story-window-height-logs-resize.md
    feature-window-height-logs-resize-plan.md
    story-unknown-device-synth-profile.md
    feature-unknown-device-synth-profile-plan.md
    story-firmware-inquiry-digits.md
    bugfix-firmware-inquiry-digits-plan.md
    story-app-version-label.md
    feature-app-version-label-plan.md
    story-juce-9-sdk-path.md
    chore-juce-9-sdk-path-plan.md
    story-luthier-cross-platform-scaffold.md
    chore-luthier-cross-platform-scaffold-plan.md
    story-matrix-6-6r-launch-behavior.md
    feature-matrix-6-6r-launch-behavior-plan.md
    story-github-release-zips.md
    feature-github-release-zips-plan.md
  archive/
  migration-v6-v7/
    migration-v6-v7.md
```

Empty `planning-artifacts/` is renamed to `initiative-matrix-simulator/`. Empty `implementation-artifacts/` is removed after the moves. `initiative-matrix-simulator/`, `backlog/`, and `archive/` each get a `.gitkeep` if otherwise empty. `tickets/tickets.toml` is created with no `[[epic]]` rows, because v6 never wrote `epics.md`.

## Initiative

- Folder: `initiative-matrix-simulator/`
- Title from `core.project_name`: Matrix-Simulator
- No PRD: Description and Outcome stay short and factual; Requirements stay empty rather than invented
- `deferred-work.md` moves unchanged into the initiative folder for manual triage
- After the moves, rewrite each `source_spec:` path in `deferred-work.md` from `_bmad-output/implementation-artifacts/spec-<slug>.md` to `_bmad-output/backlog/<type>-<slug>-plan.md`

## Backlog stories

Each standalone spec becomes a backlog story plus a done plan. Original intent and acceptance criteria stay in the plan (and in the story description when the spec has ACs). Status stays `done`. Build `type` is taken from the spec. `baseline_revision` is kept only when the spec already records `baseline_commit`. Missing baselines are listed, not inferred from HEAD.

| v6 spec | Story | Plan | Status | Type |
|---|---|---|---|---|
| `spec-midi-local-from-to.md` | `story-midi-local-from-to.md` | `feature-midi-local-from-to-plan.md` | done | feature |
| `spec-window-height-logs-resize.md` | `story-window-height-logs-resize.md` | `feature-window-height-logs-resize-plan.md` | done | feature |
| `spec-unknown-device-synth-profile.md` | `story-unknown-device-synth-profile.md` | `feature-unknown-device-synth-profile-plan.md` | done | feature |
| `spec-firmware-inquiry-digits.md` | `story-firmware-inquiry-digits.md` | `bugfix-firmware-inquiry-digits-plan.md` | done | bugfix |
| `spec-app-version-label.md` | `story-app-version-label.md` | `feature-app-version-label-plan.md` | done | feature |
| `spec-juce-9-sdk-path.md` | `story-juce-9-sdk-path.md` | `chore-juce-9-sdk-path-plan.md` | done | chore |
| `spec-luthier-cross-platform-scaffold.md` | `story-luthier-cross-platform-scaffold.md` | `chore-luthier-cross-platform-scaffold-plan.md` | done | chore |
| `spec-matrix-6-6r-launch-behavior.md` | `story-matrix-6-6r-launch-behavior.md` | `feature-matrix-6-6r-launch-behavior-plan.md` | done | feature |
| `spec-github-release-zips.md` | `story-github-release-zips.md` | `feature-github-release-zips-plan.md` | done | feature |

`v6_key` for each backlog plan is the original spec stem.

## Left in place

- `.v6-v7-migration-backup-20261224-2232/` — backup, never committed
- This plan file, until the checklist is recorded

## Configuration and repository

- Set `core.active_initiative = "initiative-matrix-simulator"` in `_bmad/custom/config.user.toml`
- Do not change `output_folder`
- Do not create a separate store repository
- Tracked files move with `git mv` so history follows them
- Guillaume asked for no commit unless he requests one later, so the migration guide’s per-step commits are withheld
- Never push

## External references

Search outside the store found:

- `.cursor/rules/matrix-simulator-project.mdc` mentions `_bmad-output/` as the versioned artifacts folder. That folder name does not change.
- No CI, CMake, or source file reads the v6 implementation paths.

Inside the store, `deferred-work.md` is the live reader of the old spec paths and will be rewritten after the moves.

## Checklist

- Every v6 source file is under `initiative-matrix-simulator/`, `backlog/`, or listed as left in place: pass.
- `initiative-matrix-simulator/`, `backlog/`, and `archive/` exist; empty `archive/` and `archive-v6/` have `.gitkeep`: pass.
- No dated document versions to reconcile: pass.
- `tickets.py status` exits 0 for the initiative and for `backlog/`; 9 backlog stories, all `done`: pass.
- Each of the 9 standalone specs is one backlog story plus one plan; plan bodies match the original specs: pass.
- Each plan keeps original acceptance criteria / review order from the v6 spec: pass.
- No epics: pass.
- Every plan has a build type and `done` status; missing baselines disclosed: pass.
- No PRD coverage map: not applicable.
- No 6.13 pre-release spec folders: pass.
- Live `deferred-work.md` paths rewritten to backlog plans: pass.
- No external code/CI reader of the old implementation paths: pass.
- `core.active_initiative` is `initiative-matrix-simulator`; `output_folder` is `_bmad-output`: pass.
- No module path moved with a renamed planning folder: pass.
- Store stays in this repo: pass.
- Backup holds the original v6 output files from the first inventory and is gitignored: pass. The later `spec-github-release-zips.md` came from `origin/main` and was not in that backup.
- Questions, answers, backup path, and checklist recorded here: pass.

## Report

Migration complete. Backup: `.v6-v7-migration-backup-20261224-2232/`. Missing baselines: `window-height-logs-resize`, `unknown-device-synth-profile`, `firmware-inquiry-digits`, `app-version-label`, `juce-9-sdk-path`. `spec-github-release-zips` kept baseline `dddba03589dfee2f39b162771ba70681e7be3b85`. Next: Amelia (`bmad-agent-dev`) on later work; Sofia (`bmad-agent-po`) for ticket planning.
