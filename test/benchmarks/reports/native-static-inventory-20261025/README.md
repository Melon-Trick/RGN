# Inventaire statique natif courant

Sur `c42ccf5b`, le 25 octobre 2026, Clang-tidy 22.1.8 analyse **814 fichiers /
843 recettes** : **749 passent, 65 échouent, 206 diagnostics uniques**.
Zéro timeout et aucune source modifiée pendant les 1 162 secondes de lecture.
**LINT-002 reste ouvert.** Ce rapport conserve le relevé rouge complet et
remplace l'ancien compteur comme référence datée du périmètre configuré.

Quatre catégories sont vérifiées : couverture exacte du catalogue et de toutes
ses recettes ; empreintes des 1 779 entrées source et stabilité de la politique
et de la base ; conservation et analyse indépendante des journaux ; comparaison
par fichier avec le relevé antérieur, avec limites de portée explicites.
Un seul agent, six processus d'analyse, 240 secondes d'analyse maximales par
fichier ; aucun budget de navigation ni timeout de test n'est modifié.

## Comparaison conservée

L'[ancien relevé](../native-static-inventory-20261024/README.md) comptait
804 fichiers, 833 recettes et 126 fichiers en échec. Le même analyseur et la
même configuration racine sont employés. Les recettes et sources ont pu
évoluer ; leurs deux bases sont conservées.

| Sur les 800 fichiers communs | Nombre |
| --- | --- |
| Passage conservé | 675 |
| Ancien refus, maintenant non émis | 60 |
| Refus toujours émis | 64 |
| Passage antérieur, refus actuel | 1 |

Quatorze fichiers sont ajoutés et passent ; quatre fichiers sont retirés.
Deux des fichiers retirés étaient en échec auparavant. Le nouveau refus
concerne la dépendance directe de `packed_masks_tests.cpp` au propriétaire de
`RGN_GROUND_BUILD_SPAN_MAX_HEIGHT`. Une absence d'émission n'est pas, à elle
seule, une preuve de résolution sémantique de chaque ancien défaut. Les lots
de correction gardent leurs propres régressions et qualifications.

## Refus et suite concrète

Les 65 refus concernent **26 fichiers de production et 39 fixtures**.
**166 diagnostics sur 206 portent sur les dépendances directes.** Le premier
lot suivant doit corriger les imports propriétaires inutiles/manquants dans
les sources de production, puis vérifier les unités et les binaires avant
de regrouper d'autres corrections. Les includes du backend Vulkan désactivé
nécessitent aussi une revue de leur condition de compilation ; ne pas les
supprimer aveuglément pour la configuration active seulement.

Les changements de branche, de liaison interne, les calculs de fixtures et
leurs contrats de copie/déplacement doivent rester des lots distincts lorsque
leurs garanties diffèrent. Ne pas remplacer des entrées invalides ou des seeds
déterministes par d'autres données pour obtenir un passage.

Les tests `MovementPredictionMode` emploient volontairement des identités
inconnues sur une base fixe `std::int32_t`. Validité de la conversion et
acceptation par l'API sont distinctes : la [règle C++ des conversions d'enum](https://eel.is/c%2B%2Bdraft/expr.static.cast)
décrit ce cas, tandis que le [checker LLVM](https://clang.llvm.org/doxygen/EnumCastOutOfRangeChecker_8cpp_source.html)
compare avec les valeurs déclarées. Les tests de refus doivent être préservés ;
cela ne classe pas automatiquement tous les autres casts comme sûrs.

Les erreurs, commandes, règles et propriétaires figurent dans `findings.json`
et les journaux de l'archive. Aucune application automatique de `tidy --fix`,
aucune suppression de règle ou modification de comportement dans cet inventaire.

## Couverture et conservation

Le périmètre est celui des sources détenues de la base Linux Release actuelle,
incluant les adaptations ORCA à leur chemin courant. Les 49 sources classées
par le filtre historique de chemins sont explicites ; ce champ n'est pas une
preuve de politique identique. `recipe-policies.json` conserve pour chaque
source les exceptions `-Wno-error` et les chemins `-isystem` réellement présents.
Les headers système ne sont pas globalement qualifiés.

Les onze sources absentes de la base restent listées : consommateurs SDK
construits séparément et consommateurs Lab/benchmark optionnels. Windows,
GUI Studio et Java ne sont pas qualifiés statiquement par ce scan. La
réconciliation des 21 anciens constats conserve notamment deux lacunes de
toolchain Windows et deux lacunes de headers système ; elles ne sont pas
déclarées corrigées par absence d'émission Linux.

Les sorties vivent d'abord sous `/tmp`, puis sont copiées après fin des
processus. L'[archive](evidence.zip), publiée par le propriétaire existant
`tools/editor/campaign/evidence.py`, conserve 829 fichiers et 2 731 105 octets
décodés dans 369 726 octets compressés. Aucun SDK, binaire, nouveau build ou
clone de source n'est créé pour ce relevé. Les trois copies brutes terminées sont retirées après comparaison de tous
leurs fichiers :4 872 942 octets Windows logiques et2 141 837 octets Linux
logiques, sans SDK ni référence supprimé. [Reçu Windows](retirement-windows.json),
[reçu Linux](retirement-linux.json). Aucun gain alloué NTFS ni contraction du VHD
WSL n’est déduit de ces tailles. Archive et scripts sont conservés.

```text
python test/benchmarks/reports/native-static-inventory-20261025/verify.py
python test/benchmarks/reports/native-static-inventory-20261025/verify.py --check-source
```

Le second mode exige les sources et la base du relevé d'origine. Le vérificateur
contrôle aussi chaque diagnostic à partir de son journal et les transitions
avec l'ancien relevé. L'inventaire ne qualifie ni architecture globale,
navigation, mémoire ou performance. Aucun ticket ni case clos :
**120 validés / 102 ouverts, 11 tickets actifs**.

[Compteurs et limites](qualification.json).
