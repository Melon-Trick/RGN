# ARCH-001 — Propriétaires des scènes et programmes

Windows ARM64 Release, 30 septembre 2026, référence `00f2473a`.

Document, édition et historique appartiennent à `scene` ; les six programmes
d’acteurs à `actors/behavior`. Les anciens includes sont retirés et tous leurs
consommateurs migrés. Seize comparaisons de fichiers confirment les corps identiques
après retrait des includes ; aucun ABI SDK ni algorithme de navigation modifié.
Le contrat de génération des programmes lie seulement `bts_editor_actors`.

`validation.zip` conserve, avec vérification SHA-256 :

- Compilation de tous les consommateurs Studio configurés via `bts_editor_owned` :
  97,11 s ; GUI, headless et tous les exécutables de test inclus.
- `editor-packages` : 14/14 tests, 5,76 s ; total 103,88 s.
- Onze unités clang-tidy passent, avec contrôle cognitif à 25 hérité des propriétaires.
- Gardes transitifs migrés avec leurs douze fixtures négatives.

Rejeu : `python tools/test/development.py --scope editor-packages`.
Les tests compilés hors de cette sélection n’ont pas tous été exécutés ici.
Les frontières découplées proviennent des lots précédents ; ce rangement physique
ne clôture pas les responsabilités restantes du Runner, du rendu ou d’Engine.
