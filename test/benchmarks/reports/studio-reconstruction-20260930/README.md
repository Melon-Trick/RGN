# ARCH-001 — cycle de reconstruction Studio

Base `65d4a1d2`, Windows ARM64 Release. Composition de construction déplacée sous
`runner/preparation/build` ; cycle de vie des ressources sous `build_state`.
Le retrait/join du trafic précède leur libération. Les budgets retenus compatibles
et l'ordre de publication des erreurs, états et mesures restent conservés.

- `editor-build` : 6/6, 35,46 s au premier build.
- `editor-actors` : 6/6, 47,01 s ; 144 rapports fraîchement régénérés identiques
  hors champs de chronométrage explicitement exclus, dont corpus Recast déformé.
- `editor-architecture` final : **21/21**, GUI compilé, **81,75 s** au total ;
  édition, codecs, caméra/rendu, tâches, construction/admission, continuations
  asynchrones et gardes. Aucun second build Java pour ces changements Studio.
- Trois unités clang-tidy passent. Complexité cognitive de `rebuildPrepared` :
  **5** (ancienne mesure avant extraction de construction : 32). Aucun seuil relevé.

Le candidat de reprise reste publié par `Runner::rebuild` seulement après succès.
Les captures existantes appartiennent aux tranches de rendu ; aucune nouvelle
capture n'est revendiquée ici. L'audit global et les autres responsabilités de
session restent ouverts. Aucune amélioration de performance annoncée.
