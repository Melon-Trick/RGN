# Campagne de foule Studio

Neuf scènes distinctes, 64 à 128 acteurs, régions d'arrivée et capacités
explicites : cercle, ellipse, corps/vitesses mixtes, cible décentrée, deux
destinations, passage de 6 m, contournement d'un trou, flux opposés et vol à
altitudes variées. Ce sont des scénarios synthétiques complémentaires aux
corpus Recast historiques. Le même runner natif sert au GUI et au headless.

Créer les fichiers importables dans Studio, sans lancer de simulation :

```sh
python tools/editor/tests/crowd_scenarios.py build/crowd-scenes
```

Les fichiers existants ne sont pas écrasés. Dans Studio, importer le JSON
choisi et lancer la timeline. Les `scene.json` de chaque campagne sont aussi
directement importables, avec l'ordre des agents réellement exécuté.

Depuis la racine du dépôt, avec l'exécutable déjà compilé :

```sh
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/crowd-matrix --unique-run
```

Adapter le chemin de l'exécutable sur Linux/macOS. `--case ellipse128` cible
une scène ; `--order reverse` ou `--order shuffle-19` modifie seulement l'ordre
des acteurs. Aucun timeout de blocage ni budget de calcul n'est augmenté.
Chaque simulation utilise 1 800 pas maximum et une échéance de processus de
120 secondes. Un échec n'interrompt pas les autres cas ; le programme termine
avec le code **1** si l'un d'eux échoue. Ne pas interpréter le simple fait que
les rapports existent comme une campagne réussie.

Chaque répertoire conserve scène, hash SHA-256, rapport natif, sortie du
processus et verdict JSON. `crowd_audit.py` est partagé avec l'ancien cercle
128 : paires balayées en continu entre observations, rayons individuels,
complétude des frames, checks de corps et limites cinématiques rapportées.
L'oracle indépendant de paires exige des capsules de hauteur égale au diamètre
(sphères). Il refuse les autres formes. Les contrôles négatifs incluent une
collision entre deux frames, des rayons différents, une pénétration initiale,
des observations manquantes et des valeurs non finies.

Le verdict `physics=not_simulated` reste explicite : cette campagne ne remplace
pas une simulation physique hôte externe. Les temps de construction et du
dernier pas sont des mesures ponctuelles, pas un benchmark contrôlé.

## Généralité des corrections

`--transform quarter-turn` tourne de 90° le terrain triangulé, les acteurs et
leurs directions, puis translate l'ensemble de `(48, -24, 0)` mètres. Les bornes
de capture suivent la géométrie ; dimensions des corps, profils, budgets et
tolérances restent identiques. Ce transformateur est limité aux fixtures de
foule sans objets ni formation active. Les contrôles vérifient l'absence de
mutation, la composition inverse et les distances initiales entre corps.

```sh
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/crowd-rotated --unique-run --transform quarter-turn
python tools/test/development.py --scope editor-crowd-generality
```

Le profil automatisé conserve l'ellipse transformée dans les trois ordres,
les quatre ordres du cercle historique de 128 agents et l'oracle indépendant.
La campagne complète transformée conserve aussi les cas bloqués avec un verdict
d'échec. Au 2 octobre, les deux matrices restent à **18/27** chacune : la rotation
change le nombre d'arrivées dans le passage, sans résoudre le blocage.
[Résultats et nouveau refus de formation à 28](../../../test/benchmarks/reports/generality-20261002/README.md).
Le [correctif ultérieur du retour Volume 28](../../../test/benchmarks/reports/formation-budget-20261002/README.md)
ne résout pas les blocages locaux de cette matrice de foule.

## Garde de régression et cas ouverts

```sh
python tools/test/development.py --scope editor-crowd-diverse
```

Ce garde couvre les six scènes dont les arrivées sont établies, chacune dans
les trois ordres (initial, inverse et mélange 19), les quatre ordres historiques
et l’oracle. Le contrat `editor-crowd-arrival-region` ajoute douze variantes d'un
groupe de quatre autour du trou : deux dynamiques, rotation/translation et trois
ordres ; il protège l'arrivée discrète dans le rayon final après consommation du
préfixe. **Ce n’est pas la campagne complète** : passage, trou et flux opposés
reproduisent encore des échecs PLAN-001. Ils restent dans le catalogue par défaut
de `crowd_matrix.py`, sans xfail ni verdict transformé en réussite. L’ellipse
est désormais protégée : une seule disposition et un seul ordre ne suffisent pas.
La campagne complète doit redevenir verte avant leur intégration au garde.

[Requalification et correction du 14 octobre](../../../test/benchmarks/reports/ground-arrival-region-20261014/README.md) :
les matrices originale et transformée Linux sont rejouées à 18/27 chacune,
avec 54/54 audits continus passants. Passage 20–21/64 dans l'original et
18/23/21 après transformation, trou et flux opposés 0/64 : les neuf blocages
restent ouverts. Le groupe à quatre passe de 3/4 à 4/4 ; les douze variantes
sphériques sont désormais protégées. Le garde historique ciblé 8/8 du
[diagnostic précédent](../../../test/benchmarks/reports/ground-congestion-diagnosis-20261014/README.md)
précède l'ajout de ce neuvième contrat CTest.
[Résultats historiques du 1er octobre](../../../test/benchmarks/reports/crowd-matrix-20261001/README.md)
et [travail restant](../../../remaining.md).

[Correctif des détours et matrice 18/27](../../../test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
