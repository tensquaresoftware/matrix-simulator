---
description: Processus 3 phases, principes de design, plafonds d’atelier pack
alwaysApply: true
---

# Process & Clean Code

## Avant tout code — 3 phases obligatoires

1. **DESIGN** — SRP, duplication (DRY/WET), abstractions **YAGNI**, solution **KISS**, choix **ETC** (facile à modifier), noms explicites, dépendances, plafonds d’atelier ci-dessous.
2. **IMPLEMENTATION** — Suivre le design. Dépassement de limite → **STOP** et extraire.
3. **AUTO-REVIEW** — SOLID + principes ci-dessous + limites. Échec → retour phase 1.

**Exception :** prototype / POC / spike explicite → phase 1 skippable ; proposer refactor Clean + tests après validation.

## Principes de design (prioritaires)

| Principe | Consigne agent |
|---|---|
| **KISS** | Solution la plus simple qui fonctionne |
| **YAGNI** | Uniquement le besoin du story / FR en cours |
| **ETC** | Chaque choix facilite le prochain changement probable |
| **WET → DRY** | Dupliquer une fois OK ; factoriser quand duplication **stable** (≥ 2e occurrence confirmée) |
| **Boy Scout** | Limité au diff du ticket. Dette historique = chore séparée |
| **CQS** | Fonction = commande (mute) **ou** requête (lit) — pas les deux |

**En cas de conflit :** correctness & thread-safety > KISS/YAGNI > SOLID > DRY prématuré.

## Plafonds d’atelier (réglages projet, pas Martin)

Mêmes chiffres que `clean-code.mdc`. Ne pas revenir au régime 15 lignes / 3 paramètres / complexité < 5 / indent 2 / classe 200.

| Métrique | Plafond |
|---|---|
| Fonction Core / logique | ~40 lignes |
| Fonction GUI / colle | ~50 lignes |
| Paramètres (notre code) | 4 |
| Complexité cyclomatique | 10 (12 si GUI / colle justifiée) |
| Imbrication | 4 |
| Fichier `.cpp` / header utile | ~400 lignes |

200 lignes = cible de lecture. JUCE : ne pas réécrire les signatures framework pour le plafond de paramètres.

`Source/Main.cpp` (~950 lignes) dépasse déjà ~400. Ne pas le découper « tant qu’on y est ».

Fin de tâche de code : `bash Scripts/quality/run_quality_gate.sh`. Si la porte échoue : corriger le finding. Ne pas assouplir les plafonds.

## Signaux d'alarme

- « C'est un peu long mais ça va » → refactor
- Abstraction « pour le futur » sans besoin actuel → YAGNI, simplifier
- Nom de fonction introuvable → trop de responsabilités
- Commentaire « Part 1 / Part 2 » → chaque partie = fonction séparée

## Règle d'or

Une limite ou un principe ci-dessus échoue → ne pas présenter le code ; refactorer d'abord.

Idéaux Martin : `clean-code-principles.mdc`. SOLID : `solid.mdc`.
