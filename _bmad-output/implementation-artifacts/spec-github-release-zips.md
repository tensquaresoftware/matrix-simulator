---
title: 'Publish three-OS Release ZIPs on tagged GitHub Releases'
type: 'feature'
created: '2026-12-24'
status: 'done'
route: 'dispatch'
baseline_commit: 'dddba03589dfee2f39b162771ba70681e7be3b85'
review_loop_iteration: 1
context:
  - '{project-root}/.github/workflows/release.yml'
  - '{project-root}/CMakeLists.txt'
  - '{project-root}/CMakePresets.json'
  - '{project-root}/README.md'
  - '{project-root}/LICENSE'
---

<frozen-after-approval reason="human-owned intent — do not modify unless human renegotiates">

## Intent

**Problem:** Tagged CI can rebuild Release on three OS, but it does not zip or publish. There are still no downloadable GitHub Release assets.

**Approach:** Keep the `ci-success` gate and three-OS Release rebuild. Pack each OS into a ZIP, then create a public GitHub Release. Local Release presets remain the one-machine compile path; CI is the easy three-OS path.

## Boundaries & Constraints

**Always:**
- Stay a `juce_add_gui_app`. Version SSOT is `project(Matrix-Simulator VERSION …)`.
- Tags are `X.Y.Z` with no `v` prefix. Tag must equal the CMake version. Stable tags only.
- Trigger is tag-only. No `workflow_dispatch`. A matching tag on a green `main` commit publishes a public GitHub Release.
- Require green `ci-success` on the tagged commit before any Release rebuild.
- Rebuild public Release presets, replay CTest, then pack. Copies OFF. JUCE `9.0.7`.
- Ship three ZIPs: Windows, Linux, and one macOS Universal ZIP (`macos-release-universal`) that runs on Apple Silicon and Intel.
- Each ZIP contains the platform app, `LICENSE`, and a short `README.txt`.
- On macOS, ad-hoc reseal the `.app` with `codesign --sign -` (no Apple Developer certificate), then pack on the macOS runner with `ditto` or `zip -ry`.
- Stage under `_local/releases/<version>/`. Publish with `gh release create` only when every required ZIP exists. Attach `SHA256SUMS.txt`.
- No sibling-repo dependency. English in repo files. CHANGELOG Unreleased for the visible change.

**Never:**
- No MIDI/UI/protocol changes, plugin conversion, installers, notarization, or Apple Developer certificate.
- No manuals ZIP, plugin hygiene, or copied scripts from other repositories.
- Do not push a tag, create a GitHub Release, open a PR, or merge while implementing this spec.

## I/O & Edge-Case Matrix

| Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----------|--------------|---------------------------|----------------|
| Happy path | Tag `1.4.0` on green `ci-success`; CMake `1.4.0` | Universal macOS + Windows + Linux Release; GitHub Release with three ZIPs | N/A |
| Tag mismatch | Tag `1.5.0`, CMake `1.4.0` | No publish | Fail `validate-tag` |
| Red/missing `ci-success` | Tag without green `ci-success` | No rebuild, no publish | Fail `require-ci-success` |
| Missing artefact | Expected app absent after build | No ZIP; publish blocked | Fail pack |
| macOS pack off Darwin | `.app` pack requested on Linux/Windows | No archive | Clear error |
| One OS fails | Any Release leg not `success` | No GitHub Release | `publish` fails |

</frozen-after-approval>

## Code Map

- `.github/workflows/release.yml` — gate today: tag `*.*.*`, `ci-success`, Release rebuild + CTest, no zip/publish. Extend this file. Add a fail-closed check that `GITHUB_SHA` is an ancestor of `origin/main`. Paginate `check-runs`. After the Universal build, require `lipo -archs` to include `arm64` and `x86_64`.
- `.github/workflows/build-and-test.yml` — Debug CI + `ci-success`. Keep Debug. Run packer unit tests on Ubuntu and on the macOS Debug leg so Darwin pack/sign tests are not skipped on the merge path.
- `CMakeLists.txt` — version SSOT `1.4.0`. Artefacts: `Matrix-Simulator.app` / `.exe` / binary under `*_artefacts/Release/`.
- `CMakePresets.json` — release CI uses `macos-release-universal`, `windows-release`, `linux-release`. Keep the unused ARM/Intel presets for local builds.
- Paths: `Builds/macOS/Universal/Release/Matrix-Simulator_artefacts/Release/Matrix-Simulator.app`; `Builds/Windows/Matrix-Simulator_artefacts/Release/Matrix-Simulator.exe`; `Builds/Linux/Release/Matrix-Simulator_artefacts/Release/Matrix-Simulator`.
- `README.md` § Tagged release gate and `CHANGELOG.md` Unreleased still say ZIP is later work.
- `LICENSE` — copy into every ZIP. `.gitignore` already ignores `_local/`.
- No `Scripts/release/` yet. Quality gate will comment-lint new Python. Also run the packer unit tests from `Scripts/quality/run_quality_gate.sh` so local and CI gates match. Do not edit `Source/`.

## Tasks & Acceptance

**Execution:**
- [x] `Scripts/release/prepare_release.py` — validate-tag, pack, always refresh checksums, reject non-ZIP payloads, `gh release create`; pack must ad-hoc sign and verify the staged macOS `.app`
- [x] `Scripts/release/tests/test_prepare_release.py` — cover the I/O matrix; on Darwin pack without mocking codesign and assert verify; assert default artefact CLI paths, real SHA-256 lines, and full `gh release create` argv including `--verify-tag`
- [x] `.github/workflows/release.yml` — validate tag, require the commit on `origin/main`, paginate `ci-success`, rebuild Universal macOS plus Windows and Linux, `lipo`-check both Mac archs, ad-hoc sign, pack, publish only if every required job succeeded
- [x] `.github/workflows/build-and-test.yml` — run packer unit tests on Ubuntu and macOS
- [x] `Scripts/quality/run_quality_gate.sh` — run the packer unit tests locally
- [x] `README.md` — document tag → ZIP → GitHub Release, local Release presets, and first-open notes for macOS, Windows, and Linux
- [x] `CHANGELOG.md` — record tagged ZIP publishing

**Acceptance Criteria:**
- Given a matching tag and green `ci-success`, when Release finishes, then GitHub Release `X.Y.Z` has `Matrix-Simulator-X.Y.Z-macOS.zip`, `-Windows.zip`, `-Linux.zip`, and `SHA256SUMS.txt`.
- Given a mismatched tag, a commit that is not on `main`, or missing `ci-success`, when the workflow starts, then it fails before publishing.
- Given a Universal macOS Release build, when packing starts, then the app binary contains both `arm64` and `x86_64`.
- Given a packed ZIP, when listed, then it contains the app, `LICENSE`, and `README.txt`.
- Given this implementation session, when work stops, then no tag and no GitHub Release exist.

## Implementation Notes

- Packer, workflow, docs, and unit tests landed on `release-gate`. No tag and no GitHub Release were created.
- Local Universal Release `.app` is `x86_64` + `arm64`. After pack, the staged `.app` is ad-hoc signed with sealed resources; `codesign --verify --deep --strict` passed.
- Gatekeeper first-open after a quarantined download: Privacy & Security → Open Anyway. Documented in `README.txt` and `README.md`.
- `ditto -c -k --keepParent` packs the Universal `.app` without a `__MACOSX/` folder; AppleDouble `._*` sidecars remain, which is normal for `ditto`.
- Windows and Linux Release legs were not built on this Mac. The first real three-OS publish waits for a later explicit tag after merge to `main`.
- Loopback reimplementation requires the tagged commit on `origin/main`, paginates `ci-success`, `lipo`-checks Universal archs, and runs Darwin pack/sign tests on the macOS CI leg.
- Workflow contract tests lock the fail-closed `ci-success`, `origin/main`, and publish-leg checks. Unzip the macOS ZIP with Finder, Archive Utility, or `ditto -x -k` so the ad-hoc seal stays intact.

## Spec Change Log

- 2026-12-24 — Review found a tag could publish from a commit that is not on `main`, even though Always requires a green `main` commit. Also found missing Universal `lipo` proof, Darwin pack/sign verification gaps, stale checksum reuse, and local quality-gate drift. Amended Tasks, Code Map, Design Notes, and Verification. Known-bad avoided: public GitHub Release from an unmerged SHA; Apple-Silicon-only “Universal” ZIP; unsigned packed `.app`; checksums that do not match the ZIPs. KEEP: Python packer owns tag/ZIP/publish logic; ZIP names `Matrix-Simulator-X.Y.Z-{macOS,Windows,Linux}.zip`; Universal macOS + ad-hoc `codesign --sign -`; `ditto -c -k --keepParent`; each ZIP holds the app, `LICENSE`, and `README.txt`; tag-only trigger; `ci-success` gate; no tag or GitHub Release during implementation.

## Review Triage Log

- false — BH: CMake 1.4.0 vs dated CHANGELOG. No GitHub Release exists; the approved happy path names tag `1.4.0`. CHANGELOG dating is not a published binary identity.
- high — BH/EH: tagged commit is not required to be on `main`. `release.yml` never checks ancestry. PR CI can mark `ci-success` on a non-main SHA, so a tag there can publish. Spec Always requires a green `main` commit.
- medium — BH/VG: Universal ZIP is not proven. Release macOS job only `test -d` the `.app`; no `lipo` check for `arm64` and `x86_64`.
- low — BH: PR CI stays Debug-only. Rejected: everyday merge still compiles the same sources; adding a full Release PR matrix is not a direct correction. Tag rebuild remains the ship compile.
- medium — BH: local `run_quality_gate.sh` does not run the new Python tests that CI `quality-gate` now runs. Developers can skip packer tests locally.
- low — BH: repo README documents Gatekeeper but not SmartScreen, Linux `chmod +x`, or a `SHA256SUMS.txt` verify command. ZIP `README.txt` already has Windows/Linux notes.
- low — BH: `gh api .../check-runs` is unpaginated. Current `main` has 5 checks, under the default page size, but a later extra check could hide `ci-success`.
- false — BH: missing `actions: read` breaks same-run `download-artifact`. Same-run download does not need a cross-run token; sibling release workflows publish with `contents: write` only.
- medium — BH/EH: `publish_release` reuses an existing `SHA256SUMS.txt` without recomputing hashes.
- medium — BH/VG: Ubuntu CI skips the Darwin macOS pack test; the Darwin test also mocks `adhoc_sign_macos_app`.
- maybe-false — BH: Windows `python3` Store alias may break pack. Would need a Windows runner log. If true, Windows ZIP pack fails (`medium`, unverified).
- false — BH: stale spec Code Map. Rejected: the fix would edit this build's spec, and Code Map is planning context.
- low — BH: `ditto` leaves AppleDouble `._*` sidecars. Cosmetic for most users.
- low — BH: tag glob `*.*.*` still starts the workflow for `v1.4.0` / suffixes; `validate-tag` then fails closed.
- low — BH: ZIP README mentions commercial use and `See LICENSE`, but not redistribution limits.
- low — BH: `gh release create` has no retry path if the release already exists.
- false — BH: missing minimum OS versions. Repo README already lists macOS 13, Windows 10, and Ubuntu 22.04.
- low — EH: checksums accept a required filename that is not a ZIP archive.
- low — EH: a failed archive command can leave a partial ZIP that later looks present. Tag publish still fails if the pack job fails.
- medium — VG: ad-hoc codesign is never observed. Built Universal `.app` currently fails `codesign --verify --deep --strict` (`code object is not signed at all`); pack is supposed to reseal the staged copy.
- medium — VG: default artefact paths used by `pack` without `--app` are untested.
- medium — VG: checksum tests only look for ZIP filenames, not SHA-256 values.
- medium — VG: publish-command tests do not assert all three ZIP paths and `--verify-tag`.
- carried false — BH: CMake 1.4.0 vs dated CHANGELOG. Still no GitHub Release; happy path still names `1.4.0`.
- carried false — BH: missing `actions: read` for same-run download. Unchanged workflow permission pattern.
- carried false — BH: missing minimum OS versions in repo README. README still lists macOS 13, Windows 10, Ubuntu 22.04.
- carried false — BH: stale spec Code Map. Still a spec-edit finding.
- carried low — BH: PR CI stays Debug-only. Still rejected; tag rebuild remains the ship compile.
- carried low — BH: tag glob still starts then `validate-tag` fails closed.
- carried low — BH: `ditto` AppleDouble sidecars. Still cosmetic.
- carried maybe-false — BH: Windows `python3` Store alias. Still unverified on a Windows runner (`medium` if true).
- medium — BH/EH: `is_zip_file` accepts any `PK` magic. A truncated `PK\\x03\\x04` payload returned true while `zipfile.ZipFile` raised `BadZipFile`. An empty ZIP also passed. Publish can checksum and attach a payload that does not contain the app.
- medium — BH/EH: macOS `pack` does not `lipo`-check Universal archs. Tag CI does; a local or drifted pack can still name an ARM-only `.app` as the Universal ZIP.
- medium — BH: README/`README.txt` tell people to unzip, but `unzip` CLI broke the ad-hoc seal (`a sealed resource is missing or invalid`); `ditto -x -k` kept it.
- low — BH: `shasum -a 256 -c SHA256SUMS.txt` fails unless all three ZIPs are present; Windows has no documented hash command.
- low — BH: GitHub Release notes omit first-open steps and ZIP contents.
- low — BH: Linux/Windows first-open notes omit `cd` into the extracted `Matrix-Simulator-X.Y.Z-<OS>` folder.
- false — EH: default `check-runs` filter lets an unfinished rerun start rebuild. Latest non-success conclusion fails closed; rebuild does not start.
- low — EH: publish does not re-query `ci-success` after the Release rebuild. A later failed rerun during the rebuild window is unlikely in everyday tagging.
- low — EH: `checksums --version` is not validated as `X.Y.Z` before `stage_root`. Local CLI misuse only; CI `publish` validates the tag.
- low — EH: `run_quality_gate.sh --all` exits before packer tests. `--all` is diagnostic.
- medium — VG: default pack CLI paths and default publish directory are still untested by an executed pack/publish with omitted `--app`/`--dir`.
- medium — VG: `origin/main`, latest `ci-success` selection, and publish job-result gates are only YAML grepped. Source-text checks do not execute the guards.
- defer — VG: Universal `lipo` proof is only on the tag workflow, not on PR Debug CI. Proving both Mach-O slices needs a Universal Release build.

## Design Notes

Pack logic stays in Python so names and tag checks are unit-tested. YAML only orchestrates.

A tag is not enough: the tagged commit must be on `origin/main`. `ci-success` from a pull request on another SHA must not publish.

`publish` always rewrites `SHA256SUMS.txt` from the ZIP bytes before `gh release create`.

ZIP names for `1.4.0`: `Matrix-Simulator-1.4.0-macOS.zip` (Universal), `Matrix-Simulator-1.4.0-Windows.zip`, `Matrix-Simulator-1.4.0-Linux.zip`.

## Verification

**Commands:**
- `python3 -m unittest discover -s Scripts/release/tests -v` -- expected: pass, including Darwin pack/sign when run on macOS
- `bash Scripts/quality/run_quality_gate.sh` -- expected: Quality gate OK and packer unit tests run
- `cmake --preset macos-release-universal && cmake --build --preset macos-release-universal` -- expected: Universal Release `.app` exists
- `ctest --test-dir Builds/macOS/Universal/Release --output-on-failure` -- expected: pass

**Manual checks (if no CLI):**
- Do not tag during implementation. After a later explicit tag, confirm GitHub Release assets.
- Unzip the Universal macOS ZIP once and record the Gatekeeper first-open behaviour after ad-hoc signing for `README.txt`.
