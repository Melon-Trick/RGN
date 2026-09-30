# ARCH-001 — Scène et codecs indépendants de la simulation

Windows ARM64 Release, 30 septembre 2026 ; référence `544cf3fa`.

`bts_editor_scene` possède édition, géométrie, historique et persistance sans
Runner ni Jolt. Le chargement de fichier compose huit étapes de décodage sur un
document non publié ; les exceptions détruisent ce candidat. Encodage, ordre des
lectures et valeurs par défaut restent identiques (dix comparaisons de corps).

Complexité AST clang-tidy : chargeur 127 avant les deux extractions, 70 après le
codec d’acteurs, **9 maintenant**. Orchestration du décodage : 3 ; étapes : 2 à 20.
Le contrôle standard à 25 est activé dans `src/scene` et `src/actors`.

Validation dans `validation.zip`, vérifiée par SHA-256 :

- `editor-architecture` : 10/10 tests de la sélection d’alors, GUI compilé,
  109,65 s. Gardes transitifs et dix fixtures négatives inclus.
- Après séparation du test d’édition : `editor-codecs` 7/7, 22,39 s.
  Les contrats d’édition existants sont exécutés une seule fois, via la scène seule.
- Cinq unités clang-tidy passent ; compilation graphique finale incrémentale réussie.
- Le diagnostic initial des 22 includes corrigés reste conservé.

Rejeu : `python tools/test/development.py --scope editor-codecs` puis
`--scope editor-architecture` pour les interactions et replays synchrones/différés.
Les autres responsabilités Studio, Engine et la revue globale ARCH-001 restent
ouvertes. Aucun algorithme de navigation ni ABI modifié ; pas de nouvelle mesure
de performances de navigation ni de capture graphique dans ce lot.
