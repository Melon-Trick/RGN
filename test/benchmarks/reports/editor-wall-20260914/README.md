# Suivi du mur sculpté — EDIT-001 / KIN-001, 14–15 septembre 2026

Référence : `445435c5b9d899f0286cb7cfe70462cca2ef8729`, worktree détaché
`build/wall-reference`. Windows x64 MinGW et Linux x86_64/WSL GCC, Release.
Le rapport utilisateur original est conservé intégralement dans
[`wall-support-report.json`](../../../../tools/editor/tests/fixtures/wall-support-report.json).

## Diagnostic reproduit

Le rapport échoue au pas 649, à 10,816667 s, avec `support_exit`, et non une
collision corporelle : les 650 contrôles Jolt antérieurs ne détectent aucune
intersection. La capsule a un rayon de 0,4 m et une hauteur de 1,8 m ; le bake
Ground a déjà un rayon de 0,5 m et une hauteur de 2 m. Le gabarit arrive donc
bien à la navigation. Aucun rayon ni oracle de support n'est assoupli.

La cible de steering vérifiée est à 15,625 mm ; le pas réellement intégré
mesure 16,667 mm et la dépasse d'environ 1,042 mm. Le follower consommait un
coin par proximité avant que la branche suivante soit visible. Une cible
admise ne certifiait pas le déplacement après filtrage accélération/jerk.
Le même défaut est reproduit sans les pas de l'éditeur ni ORCA.

Côté éditeur, l'accélération observée du suivi ordinaire n'était pas transmise au contrôleur.
L'intégration au centre de la capsule puis la soustraction de l'offset
produisaient aussi un arrondi différent de l'intégration native aux pieds.
Ces différences sont corrigées ; le contrôle indépendant du pas après ORCA
et les balayages Jolt sont conservés.

## Correctif et contrat

- Un coin nécessaire est conservé. Un échantillon intermédiaire arrondi peut
  être dépassé uniquement si une cible suivante est réellement visible,
  dans les budgets de distance et de raffinements existants.
- Le fallback discret freine vers la cible retenue, utilise les limites de
  route avant filtrage et anticipe la diminution d'accélération sous la borne
  de jerk. Le suivi des courbes garde sa politique historique de vitesse.
- Le pas final `position + vitesse × dt` passe le même oracle. En cas de refus,
  une recherche bornée (216 candidats au maximum, sans allocation) projette
  vers la corde admise et examine les coordonnées flottantes adjacentes.
  Progression, vitesse, accélération/freinage et jerk restent contrôlés ;
  aucun candidat admissible signifie commande invalide, pas déplacement forcé.
- Les très petites approches adaptent leur checkpoint de progression.
  Changer l'indice du point visé ne prouve plus que le corps a avancé.
  Un blocage établi ne disparaît pas parce qu'un déplacement résiduel finit
  par franchir un ancien checkpoint : une progression fraîche suffisante
  est exigée. Les appels directs conservent par défaut leurs seuils fixes
  et l'interprétation de l'indice comme waypoint réellement franchi.

Les signatures/layouts C++ concernés imposent une recompilation des clients.
Pas de modification du layout C/Java, des seuils du corpus ni des baselines.
La borne historique de R+2 appels à l'oracle du lot `fallback-steering` est
étendue : chaque coin examiné peut sonder R+1 points suivants, puis le contrôle
du pas final ajoute un test et au plus 216 candidats en cas de réparation.
Le raffinement de cible garde son budget existant ; mémoire auxiliaire O(1),
sans nouvelle allocation dans le suivi.

## Rejeu

```sh
cmake --build build/Windows/editor --target beyond-the-stars.editor-wall-tests
build/Windows/editor/tools/editor/beyond-the-stars.editor-wall-tests.exe \
  tools/editor/tests/fixtures/wall-support-report.json build/wall-evidence
python3 tools/visualization/render_editor_wall.py \
  tools/editor/tests/fixtures/wall-support-report.json \
  build/wall-evidence/wall-0-0.json build/wall-evidence/wall-0-1.json \
  build/wall-evidence/comparison.png
```

Le contrat comprend le framework seul puis l'éditeur, scène originale puis
ajout/annulation d'un obstacle source hors route, chaque fois dans les deux
sens. Il exige l'arrivée, le support de chaque pas et l'absence de collision
Jolt ; les commandes natives avant arrivée vérifient aussi les limites de
vitesse, accélération, freinage et jerk. Les assertions du test historique
de foule ne sont pas relâchées.

## État des validations

- Windows : contrats éditeur, rapports (actions/admission initiale et 32 cas
  Recast), interactions, mur, path-following, movement-controller et
  ground-trajectory passent. Les fichiers `windows-*.log`, `*-green.log`
  et `windows-reports.tar.gz` conservent les résultats.
- Linux : 5/5 suites éditeur passent (`linux-ctest.log`, `linux-contracts.log`,
  `linux-reports.tar.gz`). Les huit arrivées du mur ont exactement les mêmes
  nombres de pas sous Windows et Linux.
- Natif Linux : 88/88 contrats passent sur les sources figées
  (`native-contracts.log`), dont le corpus Recast dans les deux sens et après
  édition. Les neuf unités modifiées analysées passent Clang-tidy 22 avec
  les règles du dépôt (`native-tidy.log`, `editor-tidy.log`) ; format vérifié
  et zéro marqueur de dette explicite dans les 800 sources de production.
- `follower-red.log` et `ground-red.log` proviennent des nouveaux contrats
  liés à la bibliothèque de référence : tous deux sortent avec le code 1.
  Le premier conserve le coin ; le second expose le pas accéléré non supporté.
- `comparison.png`, générée par `tools/visualization` puis inspectée, montre
  les positions réellement exécutées, avec axes identiques et légende explicite.

| Scène | Sens | Arrivée éditeur | Distance parcourue | Vitesse maximale |
| --- | --- | --- | --- | --- |
| Originale / éditée | Aller | 3 069 pas, 51,150 s | 23,251 m | 1,00024 m/s |
| Originale / éditée | Retour | 3 076 pas, 51,267 s | 23,324 m | 1,00023 m/s |

Les 32 cas Recast de l'éditeur conservent 28 plans exécutables et seulement
4 arrivées sans échec : les autres verdicts ne sont pas convertis en succès.
La campagne `native-all` reprise le 15 septembre est **acceptée** : 88/88 tests
par version, 21/21 contrats et comparatifs de benchmarks, 29 variantes streaming
strictement identiques et 20 scénarios des deux catalogues d'évitement.
Les contrôles temporels de référence passent, sans seuil assoupli ni
augmentation des compteurs de ressources surveillés. `regression.json` donne
le verdict global, `campaign.log` les étapes, `regression-evidence.tar.gz`
les sorties brutes, JUnit, échantillons, captures de routes et contrôles.
La campagne a été exécutée avant commit sur l'arbre modifié de ce lot : les
deux `source_commits` indiquent donc le HEAD de base `445435c5`, pas deux
sources identiques. Le correctif et ses tests sont retenus dans le présent commit.
Les images et sorties natives sont conservées dans `native-images.tar.gz` ;
les planches `motion-loop` et `obstacle-cycle` ont aussi été inspectées.

L'exécutable graphique et `editor-report` sont reconstruits sous Windows
(`editor-build.log`). Le CLI rejoue le rapport utilisateur en 3 069 pas
(`cli-after.json`, `cli-after.log`) : `navigation=succeeded`,
`physics=not_simulated`, code 3 conformément à son contrat ; ce code ne
transforme pas un parcours cinématique en certification physique.
La première invocation a été interrompue avant verdict : son journal s'arrête
à `benchmark-contracts` et la session ainsi que le rapport Linux temporaire
ont disparu (`interrupted-campaign.log`). Aucun résultat de performance n'en
est déduit. L'invocation distincte acceptée conserve la même référence/politique.

## Limites

Ce lot ne certifie pas tous les mouvements possibles ni la résolution des
contacts dynamiques. Le refus initial d'un corps en chevauchement demeure,
mais aucune recherche automatique universelle de pose libre n'est ajoutée.
L'arrêt terminal du runner, les actions, les gabarits non sphériques, les
mutations après publication et l'exécution Minecraft restent des périmètres
distincts. Les autres échecs physiques du corpus restent conservés ; une
suite de rapports verte n'implique pas l'arrivée de tous ses scénarios.

Le freinage près des coins est prudent : le confort et l'absence d'arrêts
superflus sur toute route restent ouverts dans `remaining.md`. Aucune
amélioration de performance n'est revendiquée.
