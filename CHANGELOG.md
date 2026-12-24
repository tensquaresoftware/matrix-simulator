# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog.

## Unreleased

- Gate tagged releases on green `ci-success`, then rebuild Release on macOS, Windows, and Linux.
- Publish tagged GitHub Releases with Universal macOS, Windows, and Linux ZIPs, plus `SHA256SUMS.txt`.
- Ship English and French user-manual PDFs in each release ZIP.
- Require each chantier to land on a dedicated branch; keep `main` for green PR merges.

## 1.4.0 - 2026-12-22

- Relicense the repository under the PolyForm Noncommercial License 1.0.0, with an additional end-user grant for official Matrix-Simulator binaries.
- Refactor quality: split MIDI ports, settings, and UI into named Source units; keep Inquiry / Master behaviour unchanged.

## 1.3.1 - 2026-12-20

- Restore MIDI From / MIDI To after Virtual MIDI / IAC reconnect when CoreMIDI changes the deviceUID prefix of JUCE port identifiers
- Keep remembered port ids when the combo briefly falls back to (none) during an offline gap, then reopen by endpoint token when devices return
