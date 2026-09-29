# Phases privées du Runner — 29 septembre 2026

Extraction sans changement de comportement : préparation des commandes,
certification de toute la frame, puis publication des positions. `stepFrame`
conserve trafic/réservations, avoidance, propositions de modèle, métriques,
audit et timeline dans leur ordre historique. Aucun état ni mode public ajouté.

Deux exécutions isolées complètes de `tools/editor/tests/report_tests.cpp`, avant
et après, passent contre les mêmes archives gelées (SHA-256 dans `libraries.json`).
Les 57 documents JSON produits sont identiques après retrait des seuls champs
chronométriques suffixés `_ms` et `_ns` ; les hashes figurent dans `comparison.json`.
Les états, coordonnées, temps simulés, événements et compteurs restent comparés.
Les 22 succès exigés du corpus Recast historique sont conservés, avec ses refus et
incomplets inchangés. `results.json` garde les deux sorties natives complètes.

Compilation stricte et clang-tidy du dépôt passent pour les trois unités finales.
Mesure AST informative : `stepFrame` 196→27 ; préparation 100, certification 30,
publication 41 (`complexity.json`). Aucun seuil n'est relevé. Le score 100 de la
préparation et le reset à 51 restent des responsabilités à examiner, pas une
architecture déclarée achevée.

Les phases ont été intégrées par le coordinateur. Le checkpoint commun
`build/plan-team/checkpoint-publication/20260929-120441-b1126931` passe
51/51 contrats et Java. Les détails avant/après ci-dessus restent les replays
isolés conservés, sans revendication de gain temporel. Sources,
exécutables, rapports complets et script local restent sous
`build/plan-team/architecture-review/runner-phases/`.

La préparation modifie contrôleurs/actions ; elle ne constitue pas une transaction
annulable ou une API de prime asynchrone. L'avoidance publie son propre pas certifié
avant la certification Studio. Un refus ultérieur arrête/reset le Runner : aucune
nouvelle atomicité intermodule n'est annoncée. ARCH-001 et PLAN-001 restent ouverts.
