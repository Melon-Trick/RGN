# PLAN-001 — commandes couplées : contre-test et prototype rejeté

1er octobre 2026, Windows ARM64 Release, base `57af64a7`.
Cette expérience vérifie une limite de la sélection gloutonne identifiée dans
la [comparaison aux publications](../../../../docs/crowd_navigation_research.md).
**Aucune stratégie supplémentaire livrée par ce dossier.**

## Contre-test

Deux agents holonomes voisins veulent avancer dans la même direction.
Les deux mouvements et leurs freinages complets sont certifiés ensemble par
les primitives natives existantes. L'ancien propriétaire retient pourtant la
commande de l'agent arrière dans **18/36** variantes (trois axes, deux sens,
trois échelles, deux ordres). Il compare d'abord ce mouvement au freinage du
voisin avant d'accepter celui de ce dernier. Le cas ne prouve pas un blocage
permanent : il montre une dépendance à l'ordre de sélection au pas courant.

Le prototype réessaie les commandes ordinaires bloquées en groupe, après le
passage individuel, en partageant les mêmes budgets. Il conserve la solution
précédente jusqu'à la certification de toutes les paires. Les 36 variantes
acceptent alors les deux commandes, y compris via l'admission complète et sa
validation de capacités. Aucun saut de certificat ni accélération instantanée.

## Pourquoi le prototype est rejeté

| Cas, ordre initial | Base | Prototype |
| --- | --- | --- |
| Ellipse | 128/128 | 128/128 |
| Passage | 23/64, bloqué | **20/64, bloqué** |
| Vide | 0/64, bloqué | 0/64, commande refusée au pas 187 |
| Flux opposés | 0/64, bloqué | 0/64, bloqué |

Les quatre sorties passent l'oracle indépendant de corps balayés. Les 32
contrats de coordination et Java, ainsi que les 24 scènes Studio, passent aussi.
Cela ne suffit pas : les cas cibles ne sont pas corrigés et l'un régresse.
Le prototype a été retiré, ses sources archivées ; après restauration,
le catalogue **24/24** repasse. La version livrée reste celle de `57af64a7`.

La coordination instantanée seule reste insuffisante. Il faut traiter les
dépendances dans le temps, les positions de dégagement et le raccord à la route.
Ce test ne démontre ni la complétude d'un planificateur ni une garantie d'arrivée.

## Reproduction et preuves

`prototype.zip` conserve le probe, les deux sorties de 36 variantes, les cinq
fichiers du prototype et leurs empreintes. `greedy-control.cpp` est l'ancien
propriétaire extrait de `57af64a7`, avec son seul symbole public renommé
`forecastGreedyControl` pour comparer les deux avec les mêmes primitives.
Il s'agit d'un contrôle expérimental, pas d'une copie dans le moteur.

Après restauration des fichiers du prototype dans un checkout d'expérimentation,
construire avec `tools/test/development.py --scope coordination`, puis compiler :

```sh
clang++ -std=c++20 -O3 -DNDEBUG -DNOMINMAX \
  -Inative/include -Inative/internal -Inative/tests/include \
  coupled-probe.cpp greedy-control.cpp \
  build/Windows/native-dev/native/libbeyond_the_stars_native.a \
  -static -static-libgcc -static-libstdc++ -lpthread -o coupled-probe.exe
./coupled-probe.exe control
./coupled-probe.exe
```

Le compilateur original est le Clang ARM64 embarqué sous
`build/toolchains/llvm-mingw-20260826-ucrt-aarch64/bin/`.
Les replays utilisent `crowd_matrix.py` avec `--case ellipse128 --case doorway64
--case island64 --case counterflow64`, limites inchangées.

`matrix.json` conserve les verdicts, positions d'échec et empreintes des rapports.
Les rapports complets locaux sont sous `build/crowd-maneuvers-20261001/cohort-matrix`.
`coordination.json`, `editor-campaign.json` et `restored-campaign.json` conservent
les validations ciblées. Pas de campagne de performance : le prototype est rejeté
sur son comportement avant cette étape.
