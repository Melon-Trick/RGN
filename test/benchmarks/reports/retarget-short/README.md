# Raccourcissement d'une trajectoire suivie — 10 septembre 2026

## Défaut reproduit

Le contrôleur a consommé 5 m d'une trajectoire droite de 6 m. Un retarget remplace
sa longueur par 1 m ou 4,5 m. Avant correction, le curseur conserve environ 5 m :
la fenêtre de projection peut s'inverser et le freinage considère la distance
restante nulle alors que l'agent est encore éloigné du nouvel endpoint.

Sur GCC 13 / WSL Ubuntu ARM64, le test ordinaire termine avec 144 échecs de reprise
et 3 408 observations de retour sans commande de vitesse. Le sanitizer dédié
`float-cast-overflow`, appliqué au contrôleur, arrête le premier cas sur la
conversion de `-24` en `long unsigned int`. Un blocage n'a pas été observé sur
cette machine ; la conversion hors plage est néanmoins un comportement indéfini
en C++.

## Correctif et régression

Le curseur est borné à la longueur actuelle avant projection. La distance de
freinage est le maximum de l'arc restant et de la distance à l'endpoint. Les
tolérances d'arrivée et les contrôles de support/visibilité ne sont pas assouplis.

`trajectory-shape::shortenedTrajectory` conserve l'ancien test et ajoute une
matrice de 48 cas : trois axes × deux sens × deux translations × deux nouvelles
longueurs × retarget direct/maintenance de cible. Chaque cas effectue 41
observations ordonnées avant retarget, trois attentes stationnaires après
retarget, puis 100 observations de retour vers l'arrivée. Soit 6 912 commandes
vérifiées. La reprise doit demander une vitesse vers le nouvel endpoint, rester
active hors tolérance et finir à l'arrivée. CTest borne ce test à 30 secondes.

Les 48 cas et le sanitizer passent après correction. Les déplacements sont des
observations imposées au contrôleur ; ce n'est pas une simulation physique de
Minecraft. La correspondance générale entre deux courbes déformées et les
croisements restent ouverts. Aucun gain CPU n'est revendiqué.

## Reproduction

```sh
cmake --build build/native-dev --parallel 4
ctest --test-dir build/native-dev -R trajectory-shape --output-on-failure
ctest --test-dir build/native-dev -E 'ground-corpus|benchmark-contract' --output-on-failure --parallel 4
cmake --build --preset native-performance --parallel 2
ctest --preset native-performance --output-on-failure
```

Les baselines historiques restent inchangées. Les résultats définitifs de cette
campagne sont conservés dans [validation.json](validation.json). Les journaux
locaux se trouvent sous `build/retarget-short-*` : reproduction, sanitizer avant
et après, tests natifs, contrats Release, clang-tidy et Memcheck.

## Résultats de la campagne

- 77/77 tests natifs hors corpus passent en 27,84 s, dont les boucles ordonnées,
  les actions et la génération automatique des quatre images existantes.
- 31/31 intégrations Minecraft passent avec la bibliothèque native reconstruite :
  14 replay et 17 navigation, zéro échec ou test ignoré ; architecture vérifiée.
- 20/21 contrats Release passent, dont les trois historiques `trajectory`,
  `path-following` et `trajectory-retarget`. Le dépassement `ground-streaming`
  suivi dans PERF-001 reste présent. Son exécutable a toujours le même SHA-256
  `32f476c1289e97c72e9fcf285f4b3edf3510f88a3d69c544b9cfef89c1bb0c43`
  que l'exécutable conservé avant les corrections Motion : ce lot ne le modifie pas.
- Memcheck sur le test enrichi : 3 073 allocations/libérations, zéro erreur,
  zéro octet retenu. Les 11 842 987 octets alloués cumulés ne sont pas un pic mémoire.
- Clang-tidy sur le contrôleur et le test, format de 504 fichiers, scan des
  790 sources de production et sanitizer ciblé passent.

Le corpus Recast externe et une session Minecraft interactive n'ont pas été
rejoués dans ce lot. Le dépassement de performance historique n'est pas masqué
par les tests fonctionnels réussis.
