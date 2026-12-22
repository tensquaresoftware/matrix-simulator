# AGENTS.md — Matrix-Simulator

Réponds à Guillaume en français. Code, identifiants, chemins, commandes : anglais tels quels.

App JUCE 9 (`juce_add_gui_app`), C++20. Pas d’AU / VST3. Ce n’est pas un plugin `juce_add_plugin`. Le Standalone d’un plugin n’est pas ce profil.

Arbre plat sous `Source/` : `Main.cpp` lance la fenêtre ; `SimulatorMainComponent` porte l’UI ; `MidiSession` porte les ports et le callback MIDI ; `SimulatorSettings` porte les prefs ; `MidiPortSupportComponent` porte le filtre de ports. Protocole et identité : `DeviceInquiry.h`, `SynthProfile.h`, `MatrixMaster.h`, `MidiPortIdentity.h`, `SysExMatch.h`. Pas de `Source/Core/`, `Source/GUI/`, ni `Source/App/`. Chaque fichier produit tient sous ~400 lignes utiles.

Tests console déjà là : `Matrix-Simulator_Tests` (`Tests/TestMain.cpp`, `Tests/Unit/Matrix6LaunchBehaviorTests.cpp`, `Tests/Unit/MidiPortIdentityTests.cpp`).

`.luthier.json` est un sidecar Luthier, pas un overlay BMad.

BMad est déjà installé. Garder les règles BMad produit. Ne pas coller l’overlay BMad pack.

## Règles

Produit, à conserver :

- `.cursorrules` (anglais, court)
- `.cursor/rules/communication-fr.md`
- `.cursor/rules/process-clean-code.md`
- `.cursor/rules/cpp-juce-standards.mdc`
- `.cursor/rules/core-testing.mdc`
- `.cursor/rules/matrix-simulator-project.mdc`

BMad produit, à conserver :

- `.cursor/rules/bmad-agent-chat-titles.mdc`
- `.cursor/rules/code-review-communication.mdc`
- `.cursor/rules/quick-dev-communication.mdc`

Socle commun, `.cursor/rules/` :

- `commits-on-request.mdc`
- `chantier-on-branch.mdc`
- `repo-language.mdc`
- `comments.mdc`
- `clean-code-principles.mdc`
- `solid.mdc`

Pack C++, `.cursor/rules/` :

- `cpp-standards.mdc`
- `clean-code.mdc`
- `tests.mdc`
- `juce-layers.mdc`
- `cmake-clone.mdc`
- `realtime.mdc`
- `merge-ready.mdc`
- `branch-pr-flow.mdc`
- `quality-review.mdc`

Ne pas ajouter `communication-fr.mdc` pack : `communication-fr.md` produit reste la règle de chat.

Le métier reste dans le dépôt.

## Portes (fin de tâche de code)

Depuis la racine :

```bash
bash Scripts/quality/run_quality_gate.sh
```

Mêmes commandes qu’en CI. Seuils sur le **diff**, pas Boy Scout du fichier entier.

Si une porte échoue : corriger le finding. Ne pas assouplir les plafonds.

Fin de tâche : portes, puis revue courte `quality-review.mdc` (SOLID, DRY, KISS, temps réel).

Build du preset local, puis CTest. Apple Silicon Debug :

```bash
cmake --preset macos-debug-arm64 && cmake --build --preset macos-debug-arm64
ctest --test-dir Builds/macOS/ARM/Debug --output-on-failure
```

Autre plateforme : preset correspondant dans `CMakePresets.json`.

## Construction

- Presets publics : `CMakePresets.json`
- `CMakeUserPresets.json` hors Git
- Copies artefacts : opt-in, OFF par défaut
- Pas de chemin machine commité
- JUCE 9 : `JUCE_DIR` (env ou preset local), pin CI `9.0.7`
- Tests : `Matrix-Simulator_Tests` via CTest
- Voir `cmake-clone.mdc`

JUCE : `JUCE_DIR` (env ou cache). Arbres sous `Builds/`.

## Changelog

Un changement produit visible se date dans CHANGELOG.md sous Unreleased.

## Licence

La licence du dépôt est `LICENSE` (PolyForm Noncommercial 1.0.0, plus le grant des binaires officiels). Ne pas réintroduire MIT.

## Git

Un chantier se fait sur une branche (`chantier-on-branch.mdc`). Commit, push, PR, merge : seulement sur demande explicite.
