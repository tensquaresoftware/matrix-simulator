# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog.

## Unreleased

- Relicense the repository under the PolyForm Noncommercial License 1.0.0, with an additional end-user grant for official Matrix-Simulator binaries. No version bump.

## 1.3.1 - 2026-12-20

- Restore MIDI From / MIDI To after Virtual MIDI / IAC reconnect when CoreMIDI changes the deviceUID prefix of JUCE port identifiers
- Keep remembered port ids when the combo briefly falls back to (none) during an offline gap, then reopen by endpoint token when devices return
