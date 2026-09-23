# D* Lite, captures de congestion et recherche CBS — 23 septembre 2026

Lot PLAN-001/ARCH-001 sur Windows ARM64 Release. Le suivi reste ouvert : ce lot
ne raccorde pas les horaires et graphes fins à l'exécution Engine/Studio et
n'ajoute pas de backend GPU.

## Changements et preuves ciblées

- D* Lite à source mobile partage `g/rhs`, le tas indexé, les budgets et les
  générations avec LPA* inverse. Choix chaîné C++/Java, ABI C 1.77 ; anciens
  préfixes C de 32 octets acceptés en LPA*, structures partielles refusées.
  Les deux stratégies passent chacune 5 760 comparaisons à une recherche complète,
  des changements de source, éditions, liens gratuits et changements d'échelle.
- Sur la grille ciblée 40 × 40, la première requête explore 40 états avec D* Lite
  contre 781 avec LPA*, à coût égal. Ce n'est pas un gain universel : les replays
  Recast avec champs complets explorent respectivement 7 345 contre 7 027 états
  dans dungeon et 41 300 contre 36 476 dans undulating. Le coût et les refus
  d'inaccessibilité correspondent à l'oracle dans les deux stratégies.
- Les captures de congestion inchangées sont réutilisées. Les captures simples
  survivent entre appels ; celles composées avec un callback hôte restent faibles
  pour éviter les cycles de propriétaires. Horloge, pression et génération
  invalident la capture sans modifier les snapshots déjà retenus. Cela économise
  des copies ; le cache de chemins Engine reste désactivé pour les politiques
  personnalisées. Les 16 refus sous congestion restent ouverts.
- CBS utilise découpage disjoint, contraintes d'occupation finale et bypass de
  même coût. **37/40 horaires Recast**, contre **30/40** avant le lot, à horizon
  32 ticks et plafond 512 nœuds inchangés. Sept anciens plafonds sont résolus ;
  dungeon avant édition, cas 11, dépasse encore le plafond. Undulating après
  édition, cas 3 et 8, reste `NO_PATH` dans cet horizon. Aucun refus ne publie
  de route. Chaque succès est revérifié par les réservations continues.
- L'oracle indépendant de recherche jointe vérifie le coût optimal de 63 cas
  à deux agents et neuf cas à trois agents, avec occupation persistante du but.
  Les nouvelles attentes externes échouent sur l'ancien CBS (`cbs-red.log`).

Les CSV et figures proviennent des exécutables natifs. La visualisation ne
recalcule pas les routes. Les deux images ont été inspectées.

![Flow field D* Lite](dstar-flow.png)
![Ancien plafond CBS résolu](cbs-undulating-case3.png)

## Validation

Les commandes ciblées figurent dans `targeted-final.log`, `minimal-tests.log`
et `java-final.log`. Huit tests natifs/C ciblés passent, ainsi que 26 contrôles
du profil minimal et la suite Java 25 complète. Clang-tidy examine les huit
unités C/C++ modifiées ; le seul diagnostic final était un include `<tuple>`
inutilisé dans le test CBS, retiré puis revérifié.

L'audit Tree-sitter couvre 1 332 fichiers et 7 854 corps. Aucun clone substantiel
exact ne touche les fichiers du lot. Quatre groupes normalisés sont des candidats
revus : comparateurs lexicographiques, constructeurs de services distincts,
copie de réglages typés et lecteurs de résultats. Pas de factorisation artificielle.
Le parseur signale 152 fichiers avec erreurs de grammaire/macros ; cet inventaire
ne prouve donc pas une absence absolue de duplication. jscpd refuse le seuil zéro
sur trois blocs d'import Java inchangés (0,04 %) ; voir `jscpd.log`.

Campagne globale **acceptée** : 144/144 tests de référence, 171/171 tests candidat,
21 contrats de benchmark et 21 comparatifs temporels/ressources acceptés sur
huit rondes alternées avec contrôles de référence. Le profil
`tools/test/regression/profiles/native-common.json` et ses seuils sont inchangés.
Voir `regression.json` et `regression-logs.zip`. Ce profil Windows ne remplace pas
les campagnes Linux, les variantes streaming et les catalogues supplémentaires
du profil `native-all`. Spotless et clang-format passent aussi.

## Essais refusés conservés

La première campagne globale a échoué sur la parité Java pendant une modification
de l'ABI et sur une attente erronée d'activation du cache de chemins Engine.
Cette attente a été corrigée d'après le contrat réel du cache. Les résultats de
ce lancement concurrent aux éditions ne servent pas de preuve finale.

La campagne suivante passe 170/171 contrôles ; seul le garde des valeurs numériques
refuse le nouveau littéral zéro de `BTS_INCREMENTAL_SETTINGS_INIT`. Il initialise
le champ ABI `reserved` et n'est pas un réglage de navigation. La référence
numérique a reçu exactement cette entrée après revue ; le choix d'algorithme
reste issu du schéma. `regression-unclassified.json.gz` conserve ce refus.

CBS : bypass seul, découpage disjoint, départages et contraintes de but ont été
mesurés séparément. Un essai diagnostique à 8 192 nœuds trouve une solution au
dernier cas dungeon. Il ne satisfait pas le plafond de 512. Un réemploi involontaire
de ce binaire, dû à la restauration du timestamp du fichier de test, avait affiché
38/40 ; la reconstruction complète avec les nouvelles assertions a révélé l'écart.
Le résultat retenu est exclusivement **37/40** sur les sources et binaires finaux.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev -R '^beyond-the-stars.(mapf|incremental|coordination|c-api)(\.|$)' -V
python tools/test/run_native_regression.py --policy tools/test/regression/profiles/native-common.json --reference-build build/Windows/congestion-reference --candidate-build build/Windows/native-dev --output build/coordination-replay --cmake build/toolchains/editor-build-tools/cmake/data/bin/cmake.exe --ctest build/toolchains/editor-build-tools/cmake/data/bin/ctest.exe --jobs 4
```

La référence globale conservée est `441c3faa4078ad1d3e95e114dcd9fd730608aebd`.
La comparaison CBS avant/après et le test rouge utilisent le solveur du début
de lot, `af0579a3b1ee83e694a3315a97af1e3725f28e58`. Les commits de code sont
`348e52ce` (captures), `47b7ba3e` (D* Lite) et `623cfafb` (CBS).
Les manifests identifient les sources du lot ; les résultats historiques négatifs
ne sont pas remplacés par les résultats de cette campagne.
