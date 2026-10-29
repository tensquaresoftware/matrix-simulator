---
title: 'Matrix-6/6R realistic launch behavior'
type: 'feature'
created: '2026-10-29'
status: 'done'
route: 'dispatch'
review_loop_iteration: 0
baseline_commit: 13bf1d9d2881a0d38f6f98c219d70874e20f39a3
context: []
---

<frozen-after-approval reason="human-owned intent — do not modify unless human renegotiates">

## Intent

**Problem:** Matrix-Simulator’s Matrix-6/6R profile always answers Universal Device Inquiry with provisional member `01 00`, but real Matrix-6 / 6R units often ignore Inquiry. Matrix-Control PR #37 now unlocks those synths via a Master-parameter dump after Inquiry timeout, so the simulator no longer matches the discovery path Control needs to exercise.

**Approach:** Make the simulator’s Matrix-6/6R behavior match that reality for discovery: stay silent on Device Inquiry for the realistic path, and answer a Master-parameters request with a Matrix-6/6R-length Master dump that Control’s discovery filter accepts. Keep a separate provisional Inquiry profile for Control’s `01 00` path. Keep Matrix-1000 and Unknown Device Inquiry paths unchanged.

## Boundaries & Constraints

**Always:**
- Matrix-1000 and Unknown Device still answer Universal Device Inquiry as today (members `02 00` / `00 00`).
- Synth Profile offers **two** Matrix-6/6R entries: (1) realistic Matrix-6/6R — ignore Inquiry, answer Master; (2) “Matrix-6/6R (provisional inquiry)” — Identity Reply member `01 00` as today.
- Realistic Matrix-6/6R discovery path: ignore Inquiry; on Master request `F0 10 06 04 03 00 F7`, reply with Oberheim Master dump `F0 10 06 03 … F7` of fixed wire length **478**.
- Discovery dump must pass Matrix-Control’s filter predicates (manufacturer `10`, device/family `06`, opcode `03H`, EOX, length 478). Payload may be zeros; Control does not decode Master for discovery identity.
- Device Inquiry protocol bytes stay SSOT in `Source/DeviceInquiry.h`. Master request/dump constants live in a separate header (do not fold Master into Device Inquiry).
- Status log must show whether Inquiry was ignored vs Master dump was sent vs provisional Identity Reply.
- Update `README.md` Usage + Protocol (+ Out of scope) so Matrix-Control pairing instructions match the new 6/6R discovery story.
- Prefer English-only source; register any new `.cpp` in `CMakeLists.txt` `target_sources`.

**Never:**
- Invent a distinct Matrix-6R Device Inquiry member or separate `kMatrix6R` product type from Master alone (Control maps fallback to shared Matrix-6 family).
- Emulate full Master parameter semantics, patch dumps, Remote Parameter Edit, or MASTER EDIT / SPLIT.
- Change Matrix-1000 Inquiry reply shape or firmware packing.
- Depend on Matrix-Control sources at build time (copy needed constants locally; cite Control as reference only).
- Claim hardware-proven 6 vs 6R Inquiry differences beyond what Control documents as provisional.
- Offer a 479-length dump UI (fixed 478 only for this change).

**Decisions recorded:**
- Q1 = B — two combo profiles (realistic silent+Master + provisional Inquiry).
- Q2 = A — fixed Master dump wire length 478.

## I/O & Edge-Case Matrix

| Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----------|--------------|---------------------------|----------------|
| M-1000 Inquiry | Profile Matrix-1000; Inquiry request | Identity reply member `02 00` + firmware as today | Log if MIDI To closed |
| Unknown Inquiry | Profile Unknown; Inquiry request | Identity reply member `00 00` | Same |
| Realistic 6/6R Inquiry | Realistic Matrix-6/6R; Inquiry request | No SysEx reply; log Inquiry ignored | N/A |
| Realistic 6/6R Master | Realistic Matrix-6/6R; Master request `F0 10 06 04 03 00 F7` | Send 478-byte discovery Master dump; log dump sent | Log if MIDI To closed |
| Provisional 6 Inquiry | Provisional Inquiry profile; Inquiry request | Identity reply member `01 00` + firmware | Same as today |
| Provisional + Master | Provisional Inquiry profile; Master request | Do not send Master dump (ignore-or-log like other non-inquiry) | N/A |
| Non-matching SysEx | Any profile; other SysEx | Ignore; log size (today) | N/A |
| M-1000 Master request | Profile Matrix-1000; Master request | Do not send 6/6R dump (ignore-or-log) | N/A |

</frozen-after-approval>

## Code Map

- `Source/Main.cpp` — `DeviceProfile` enum (~22–29), combo/prefs (~238–243, ~392), `handleIncomingMidiMessage` (~651–725): today only Inquiry; add realistic vs provisional profiles; Master request → 478 dump only for realistic 6/6R; profile helpers/labels (~29–95). Migrate prefs if combo IDs shift.
- `Source/DeviceInquiry.h` — Inquiry SSOT only; keep `kMatrix6Member*` for provisional Inquiry profile; do not add Master dump helpers here.
- New `Source/MatrixMaster.h` (name may vary; header-only preferred) — Master request match (`F0 10 06 04 03 00 F7`), encode discovery dump length **478** with header `F0 10 06 03` + EOX (mirror Control filter/lengths without importing Control).
- `README.md` — Usage step 6 currently assumes Inquiry always replies; Protocol + Out of scope (“Full patch / master dump emulation”, “Distinct Matrix-6R inquiry pattern”) need alignment with discovery-grade Master dump in scope and two 6/6R profiles.
- Reference only (do not compile against): Matrix-Control `Matrix6MasterResponseFilter.h`, `SysExConstants.h` (478/479), `MidiManagerDeviceInquiryFallback.cpp`, spec `spec-gh-36-m6r-master-discovery-fallback.md`, PR https://github.com/tensquaresoftware/matrix-control/pull/37
- `Source/SynthProfile.h` — Profile enum, combo/prefs migration helpers, `planSysexResponse` (pure SysEx planner used by `Main.cpp` and unit tests).
- `Tests/TestMain.cpp` + `Tests/Unit/Matrix6LaunchBehaviorTests.cpp` + `CMakeLists.txt` `Matrix-Simulator_Tests` — Unit coverage for the I/O matrix (Inquiry/Master plans, member bytes, 478 dump shape).

## Tasks & Acceptance

**Execution:**
- [x] `Source/MatrixMaster.h` (or equivalent) — Add Master-request detector + 478-byte discovery dump encoder with local Oberheim opcode/length constants.
- [x] `Source/Main.cpp` — Add realistic + provisional Matrix-6/6R profiles; Inquiry silence vs reply by profile; Master request → dump for realistic only; Status logs; prefs migration if combo IDs change.
- [x] `README.md` — Document both 6/6R profiles and realistic discovery (Inquiry silence + Master); narrow Out of scope for discovery-grade Master.
- [x] `Source/SynthProfile.h` + `Tests/` + `CMakeLists.txt` — Extract planner; unit-test every I/O matrix row (build + run `Matrix-Simulator_Tests`).
- [x] Protocol contract vs Control filter — 478-byte dump matches Control discovery predicates (unit-tested); Matrix-Control IAC smoke remains a recommended human check (see Verification).

**Acceptance Criteria:**
- Given realistic Matrix-6/6R profile and Matrix-Control discovery, when Inquiry times out and Control requests Master, then the simulator returns a 478-byte accepted Master dump and Control detects the Matrix-6 family without a firmware version from Inquiry.
- Given provisional Matrix-6/6R Inquiry profile, when Control sends Inquiry, then the simulator replies with member `01 00` and Control can detect without Master fallback.
- Given Matrix-1000 profile, when Control sends Inquiry, then detection stays Inquiry-only as today (no 6/6R Master dump from the simulator).
- Given realistic Matrix-6/6R profile and a Device Inquiry request, when the request arrives, then the simulator sends no Identity Reply and logs the ignore.
- Given the README Usage/Protocol sections, when a developer pairs with Matrix-Control, then the documented 6/6R paths match Control PR #37 (Inquiry first, then Master for realistic).

## Implementation Notes

- 2026-10-29: Implemented dual 6/6R profiles, `MatrixMaster.h` discovery dump (478), prefs migration `synthProfileIdsV2`, README Protocol/Usage updates.
- 2026-10-29: Extracted `SynthProfile::planSysexResponse` for testable matrix coverage; added `Matrix-Simulator_Tests` console target. All matrix rows covered by unit tests (29 asserts, 0 failures). Matrix-Control IAC pairing not run in this session.
- 2026-10-29 review patches: closed-port Status logs on Inquiry/Master send race; combo migration + round-trip tests; zero-filled dump interior asserts; README + CTest for `Matrix-Simulator_Tests`. Deferred: unit-test of Main sendMessageNow path (see deferred-work.md).

## Spec Change Log

## Review Triage Log

- false — BH: Master ignore uses generic non-inquiry log — Intent only requires distinct logs for Inquiry-ignored, Master-sent, and Identity Reply; non-realistic Master ignore is correctly covered by kIgnoreOther.
- false — BH: profileMemberLow/High map realistic to 01 00 — Realistic path never answers Inquiry via planSysexResponse; unused member mapping does not produce a wire Identity Reply.
- false — BH: Matrix-Control IAC smoke not run — Verification gap recorded in Implementation Notes / Manual checks; not a code defect at cited location.
- false — BH: Docs/ knowledge untouched — Frozen Always requires README Protocol/Usage updates (done); Docs/ not required by intent.
- false — BH: Version still 1.2.0 — Intent does not require a version bump for this behavior change.
- false — EC: migrateLegacy when V2 cleared with post-v2 ids — V2 flag is the discriminator; normal upgrade sets it true on first load; corrupting the flag later is outside everyday use.
- false — BH: Spec Code Map stale — Finding fix is editing this build's spec; rejected per triage rules.
- low (rejected) — BH: Firmware field editable on realistic — Real mild confusion, but disabling/UI copy adds complexity beyond a direct correction.
- low (rejected) — BH: Opcode constants vs hard-coded request array — Cosmetic SSOT; everyday harm not shown.
- low (rejected) — BH: TestMain weak assertion surfacing — Unlikely everyday pain for this tiny suite; would add runner complexity.
- medium — BH/EC: midiOutput_ null re-check after kSendInquiryReply/kSendMasterDump returns with no Status log — Confirmed in Main.cpp send cases; silent drop on rare close race.
- medium — VG/BH: migrateLegacyProfileComboId untested — Confirmed; no-op migrator would mis-restore provisional as realistic while unit suite stays green.
- medium — VG: comboIdFromProfile / profileFromComboId untested — Confirmed; swapping case 2/3 would break UI binding while planner tests stay green.
- low — BH: discovery dump tests omit zero-payload assert — Real gap vs documented zero-filled stub; trivial assert.
- low — BH: README omits Tests target / ctest registration — Developer discoverability; direct README + enable_testing/add_test are small.
- defer — VG: Main handleIncomingMidiMessage send path not unit-tested — Pre-existing project stance (no MIDI/IAC in unit tests); human IAC check already listed.

## Design Notes

Matrix-Control discovery filter (reference) accepts any 478/479-byte frame with `F0 10 06 03 … F7` — it does not verify checksum or packed content. A zero-filled 478-byte discovery stub is enough for unlock testing and stays inside “discovery-grade Master,” not full Master emulation.

Master request wire form used by Control: `F0 10 06 04 03 00 F7`.

Suggested combo shape (implementation may adjust IDs with prefs migration): Matrix-1000; Matrix-6/6R (realistic / silent+Master); Matrix-6/6R (provisional inquiry); Unknown Device.

## Verification

**Commands:**
- `cmake --preset macos-debug-arm64 && cmake --build --preset macos-debug-arm64 --target Matrix-Simulator Matrix-Simulator_Tests` -- expected: build succeeds
- `./Builds/macOS/ARM/Debug/Matrix-Simulator_Tests_artefacts/Debug/Matrix-Simulator_Tests` -- expected: 0 failed

**Manual checks (if no CLI):**
- Pair Matrix-Simulator (realistic 6/6R) ↔ Matrix-Control over IAC: Inquiry silent → after ~2 s Master request → Control shows Matrix-6 detected, empty version, editor unlocked.
- Provisional Inquiry profile: Control detects Matrix-6 from member `01 00` without Master fallback.
- Matrix-1000 profile still detects via Inquiry only.
