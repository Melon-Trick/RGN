# Retarget cache — 9 septembre 2026

Configuration : GCC 13, WSL Ubuntu ARM64 ; comparaisons appariées en Debug et
contrats de performance sous le preset Release `native-performance`. Les anciennes
baselines ne sont pas modifiées. Les chronomètres Debug ne sont pas comparés aux
mesures Release enregistrées dans les fichiers de baseline.

## Nouveau scénario, anciennes vérifications conservées

`trajectory-retarget` exerce 1 000 trackers frais et 10 000 observations : cible
acceptée, trois refus répétés, petits déplacements cumulés, réutilisation puis
changement externe de l'endpoint. Chaque observation vérifie son statut, son
endpoint effectivement retenu et la validité de la révision du volume.

| Compteur | Avant correction | Après correction |
|---|---:|---:|
| Retarget effectué | 2 000 | 3 000 |
| Replanification requise | 1 000 | 3 000 |
| Courbe courante | 7 000 | 4 000 |
| Observations incohérentes | 8 000 | 0 |

Le benchmark avant correction échoue réellement ; le journal est
`build/retarget-cache-benchmark-before.log`. Les régressions unitaires sont dans
le test historique `trajectory-shape`, avec et sans cible déjà acceptée. Elles
reproduisent aussi le défaut avant correction (`build/retarget-cache-repro.log`).

Le temps du nouveau workload ne sert pas à revendiquer un gain par rapport à
l'ancien comportement, qui omettait des recalculs nécessaires. Il mesure les
appels au tracker ; création initiale, édition directe et validation indépendante
sont hors chronométrage.

## Comparaison des benchmarks historiques

Les exécutables `trajectory` et `path-following` d'avant correction sont conservés
avant de modifier le tracker. Cinq paires avant/après sont exécutées en ordre
alterné sur la même machine, hors autres tests de ce lot. Les workloads historiques
et leurs sorties restent identiques. Le script vérifie les compteurs de validité
de chaque run, notamment 1 455 échantillons moyens, checksum 200 808, 20 plans Ground
certifiés, zéro allocation dans les deux phases du follower et checksum de distance
49 995 000. Les durées incluent les limites de bruit et de configuration ; aucun
résultat de physique Minecraft n'en est déduit.

Résultats des cinq paires, médiane et étendue min–max entre parenthèses :

| Mesure historique | Avant | Après |
|---|---:|---:|
| 100 constructions et échantillonnages (ms) | 15 054,7 (14 871,5–16 173,2) | 14 833,3 (14 740,8–15 396,5) |
| Construction Ground moyenne (ms) | 30,798 (29,897–33,138) | 30,905 (29,992–33,121) |
| Préparation du suivi moyenne (µs) | 602,424 (598,709–647,308) | 595,865 (591,926–604,299) |
| Mise à jour du suivi moyenne (µs) | 0,7667 (0,7558–0,8048) | 0,7617 (0,7498–0,7790) |

Les compteurs historiques restent identiques dans les vingt exécutions. Les
étendues se recouvrent ; ces mesures ne prouvent aucune accélération ni régression
stable. Ces deux benchmarks ne sollicitent pas directement la décision de cache
modifiée. Le gain démontré par ce lot porte sur les résultats corrects du nouveau
scénario. [Mesures brutes et agrégats](comparison.json).

## Reproduire les contrats

```sh
cmake --preset native-dev -DBEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS=ON
cmake --build build/native-dev --parallel 4
ctest --test-dir build/native-dev -E 'ground-corpus|benchmark-contract' --output-on-failure --parallel 4
cmake --preset native-performance
cmake --build --preset native-performance --parallel 4
ctest --preset native-performance --output-on-failure
```

Ces commandes conservent les anciens tests natifs et tous les contrats de benchmark,
et ajoutent le nouveau contrat. Le corpus Recast externe possède ses propres essais,
déjà exécutés sur les lots de géométrie ; il n'est pas revendiqué dans ce passage.

## Validation et échec historique conservé

- 77/77 tests natifs hors corpus passent, génération des quatre images incluse.
  Le passage combiné Debug donne 97/98 : seul `ground-streaming` dépasse son plafond
  de temps (3 924,55 ms pour 320 ms). Journal : `build/retarget-cache-native-benchmarks.log`.
- Les deux passages Release donnent 20/21 contrats chacun. Le même streaming
  mesure 352,832 puis 368,571 ms pour les 32 recherches prévues. Les autres contrats,
  y compris `trajectory`, `path-following` et `trajectory-retarget`, passent.
- Pour isoler la correction, l'ancien tracker de `e30abf88` est recompilé avec les
  mêmes options Release et substitué dans une copie de l'archive native. Relier
  le benchmark streaming avec cette archive donne un exécutable identique octet
  pour octet à celui du lot : SHA-256
  `32f476c1289e97c72e9fcf285f4b3edf3510f88a3d69c544b9cfef89c1bb0c43`.
  Son exécution mesure aussi 393,597 ms, avec 1 140 points et checksum 38 496.
  Le dépassement sur cette machine n'est donc pas causé par le tracker ; son
  optimisation reste ouverte, avec le plafond historique inchangé.
- Après l'ajout du cas par `MovementController`, les trois tests ciblés
  `trajectory-shape`, `spatial-runtime` et le nouveau contrat passent à nouveau.
  Memcheck final : 687 allocations/libérations, zéro erreur et zéro fuite.
- Clang-tidy est propre sur les trois fichiers C++ modifiés ; le test enrichi a
  été revérifié. Le scan des 790 sources de production passe.

Les résultats Release et la comparaison binaire sont conservés dans
[validation.json](validation.json). Cette campagne ne constitue pas une suite
entièrement verte : le dépassement streaming reste un échec visible.
