# Dépendances directes — 10 septembre 2026

Suite du commit `d5c71238` : les **28 diagnostics `misc-include-cleaner`** du
balayage précédent sont corrigés dans huit sources de production et quatre
sources de test. Les consommateurs incluent le header propriétaire de
`MemoryBudgetExceeded`, des types géométriques, des domaines, chemins et plans
qu'ils utilisent. Six directives devenues inutiles sont retirées ou remplacées.
Aucune instruction exécutée, assertion, règle clang-tidy ou baseline ne change.

## Vérifications

- Build complet Release Windows ARM64 réussi avec LLVM MinGW `20260826`,
  Clang 23.1.0 et libc++.
- **265 fichiers analysés par clang-tidy**, en 174,5 s : **222 propres, 43 en
  échec**, contre 212/53. Les diagnostics uniques passent de **261 à 233** ;
  aucun `misc-include-cleaner` ne reste. Les autres familles conservent les mêmes
  nombres et restent ouvertes dans LINT-002.
- **80/80 tests natifs** passent en 19,72 s, dont les trois corpus Recast et
  quatre images automatiques. Cette suite tournait avec le lint et Gradle.
- **21/21 contrats historiques** passent ensuite en série, sans build ni lint
  concurrent, en 9,30 s. Streaming : 250 000 triangles, 128 tuiles, 32 recherches
  en 205,443 ms ; 1 140 points et checksum 38 496 conservés, zéro reconstruction
  à chaud et une seule tuile après édition. Ce passage isolé ne démontre aucun
  gain lié au nettoyage des includes.
- **31/31 intégrations Minecraft** avec la DLL reconstruite : 17 navigation,
  14 replay ; architecture Gradle validée, aucun test ignoré.
- Vue 3D régénérée et inspectée : axes, légende, maillage et corridors lisibles.
  Les quatre images restent dans `build/Windows/native-dev/visual-evidence/Release`.
- Format des 504 fichiers et scan de dette des 790 sources réussis.

[includes-validation.json](includes-validation.json) conserve les 28 diagnostics
retirés, l'inventaire actuel des 233 restants, les 43 fichiers en échec, les
métriques et les empreintes des images/DLL. Journaux locaux : `build/lint-includes-*`.
Le lint global et la reprise Linux/WSL restent ouverts. Les intégrations Minecraft
emploient des observations simulées et ne constituent pas une exécution physique
en jeu. La frontière générique du noyau est précisée dans
[`docs/native_architecture.md`](../../../../docs/native_architecture.md).
