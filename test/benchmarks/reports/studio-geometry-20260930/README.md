# ARCH-001 — Géométrie autonome des objets et corps

Windows ARM64 Release, 30 septembre 2026, référence `2f68dfb5`.

Le contrat corporel existant, lié seulement à `bts_editor_actors`, échouait avec
les symboles `makeObject` et `objectGeometry` absents. Ce défaut de dépendance
était masqué par le lien de la scène complète. `baseline-link.log` le reproduit.

`bts_editor_geometry` possède maintenant les primitives et transformations.
La boîte du laboratoire est extraite dans son propriétaire géométrique, sans
dupliquer ses équations ni importer terrain procédural/JSON. Acteurs et scène
consomment cette cible ; les gardes refusent la dépendance inverse. Dix fichiers
Studio déplacés, 17 comparaisons de corps équivalentes, ABI SDK inchangé.

`validation.zip` conserve les preuves avec vérification SHA-256 :

- `editor-geometry` : 7/7, GUI compilé, 58,50 s ; onze fixtures du garde.
- Après nettoyage des includes : `editor-codecs` 8/8, 16,24 s.
- Sept unités clang-tidy passent ; diagnostics initiaux conservés.
- Géométrie des huit types : empreinte historique `8105901494783627825`.
  Les six cas corporels historiques sont exécutés une fois dans le test autonome.

Rejeu : `python tools/test/development.py --scope editor-geometry` puis
`--scope editor-codecs`. Aucun algorithme de navigation modifié. Le laboratoire
partage les sources compilées dans Studio ; son exécutable complet n’a pas été
reconstruit dans cette tranche. ARCH-001 reste ouvert pour les autres propriétaires,
responsabilités et dépendances de Studio/Engine.
