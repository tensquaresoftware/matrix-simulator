# AGENTS.md — Matrix-Simulator

Réponds à Guillaume en français. Code, identifiants, chemins, commandes : anglais tels quels.

App JUCE 9 (`juce_add_gui_app`), C++20. Pas d’AU / VST3. Ce n’est pas un plugin `juce_add_plugin`. Le Standalone d’un plugin n’est pas ce profil.

Arbre plat : `Source/Main.cpp`, `Source/DeviceInquiry.h`, `Source/SynthProfile.h`, `Source/MatrixMaster.h`. Pas de `Source/Core/`, `Source/GUI/`, ni `Source/App/`. `Main.cpp` mélange fenêtre, MIDI et GUI, et dépasse ~400 lignes (~950). Ne pas le découper dans ce lot.

Tests console déjà là : `Matrix-Simulator_Tests` (`Tests/TestMain.cpp`, `Tests/Unit/Matrix6LaunchBehaviorTests.cpp`).

`.luthier.json` est un sidecar Luthier, pas un overlay BMad.

BMad est déjà installé. Garder les règles BMad produit. Ne pas coller l’overlay BMad pack dans ce lot.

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

Ne pas ajouter `communication-fr.mdc` pack : `communication-fr.md` produit reste la règle de chat.

Le métier reste dans le dépôt.

## Fin de tâche de code

Ce lot n’ajoute pas de porte. Pas de `Scripts/quality/run_quality_gate.sh`. Pas de CI GitHub.

Build du preset local, puis tests console. Apple Silicon Debug :

```bash
cmake --preset macos-debug-arm64
cmake --build --preset macos-debug-arm64
cmake --build --preset macos-debug-arm64 --target Matrix-Simulator_Tests
./Builds/macOS/ARM/Debug/Matrix-Simulator_Tests_artefacts/Debug/Matrix-Simulator_Tests
```

Autre plateforme : preset correspondant dans `CMakeUserPresets.json`. Ne pas inventer une porte.

## Construction

Cible pack : presets publics, `CMakeUserPresets.json` hors Git, copies opt-in OFF, pas de chemin machine. Voir `cmake-clone.mdc`.

État réel : `CMakeUserPresets.json` versionné, chemins machine commités, copies artefacts ON, Windows JUCE encore `…/JUCE`. Ce lot ne remodèle pas CMake.

JUCE : `JUCE_DIR` (env ou preset local). Arbres sous `Builds/`.

## Git

Commit, push, PR, merge : seulement sur demande explicite.
