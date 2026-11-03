# Campagne de foule Studio

Neuf scènes distinctes, 64 à 128 acteurs, régions d'arrivée et capacités
explicites : cercle, ellipse, corps/vitesses mixtes, cible décentrée, deux
destinations, passage de 6 m, contournement d'un trou, flux opposés et vol à
altitudes variées. Ce sont des scénarios synthétiques complémentaires aux
corpus Recast historiques. Le même runner natif sert au GUI et au headless.

Créer les fichiers importables dans Studio, sans lancer de simulation :

```sh
python modules/rgn-studio/tests/crowd_scenarios.py build/crowd-scenes
```

Les fichiers existants ne sont pas écrasés. Dans Studio, importer le JSON
choisi et lancer la timeline. Les `scene.json` de chaque campagne sont aussi
directement importables, avec l'ordre des agents réellement exécuté.

Depuis la racine du dépôt, avec l'exécutable déjà compilé :

```sh
python modules/rgn-studio/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/crowd-matrix --unique-run
```

Adapter le chemin de l'exécutable sur Linux/macOS. `--case ellipse128` cible
une scène ; `--order reverse` ou `--order shuffle-19` modifie seulement l'ordre
des acteurs. Aucun timeout de blocage ni budget de calcul n'est augmenté.
`--agents 4 --agents 8` échantillonne deux populations de la disposition originale,
sans changer corps, buts, dynamiques ou budgets. `--traffic` active explicitement
la collecte et le routage de chaque acteur ; le verdict vérifie leur exercice
quand la simulation atteint l'intervalle de contrôle configuré. Les nombres
d'acteurs supérieurs à la population originale sont refusés.
`--separate-targets` crée explicitement des buts distincts dans les régions
originales, avec la précision de waypoint comme rayon final ; les régions
originales sont conservées dans `original-regions.json` et vérifiées après la
simulation. Cette option écrit des requêtes de test, pas un allocateur natif
de stationnement. Le placement est calculé avant permutations et transformations.
Les options `--order` et `--transform` peuvent être répétées pour leur produit
cartésien.
Chaque simulation utilise 1 800 pas maximum et une échéance de processus de
120 secondes. Un échec n'interrompt pas les autres cas ; le programme termine
avec le code **1** si l'un d'eux échoue. Ne pas interpréter le simple fait que
les rapports existent comme une campagne réussie.

Pour diagnostiquer une scène refusée pour stagnation, le runner natif accepte
`--observe-stalls` avec un budget explicite de pas. Cette observation conserve
la scène et son échec, contrôle toujours les corps et s'arrête sur tout autre
refus. Elle permet de mesurer une éventuelle terminaison ultérieure au repos ;
elle ne transforme pas le résultat de la campagne ci-dessus en réussite.
Voir les [options et champs du rapport](../README.md).

Les résumés utilisent `campaign.outcomes.summarize_outcomes` : `arrived` conserve
le nombre historique d'événements `arrival_s`, `observed_terminals` compte les
états finaux `terminal_observed`, `terminal_without_arrival` leurs observations
sans événement et `nonterminal` les acteurs non terminés. Une arrivée après
alerte peut donc être observée sans événement enregistré. Les verdicts et
premières alertes restent conservés ; aucune date d'arrivée n'est inventée.
Si un ancien rapport omet les observations terminales, les trois compteurs
d'état valent `null`, sans déduire l'état depuis les événements. Un champ présent
doit être un booléen natif. Le scope `crowd-outcomes` vérifie ces contrats.

`campaign.outcomes.assess_outcome_progress` compare deux cohortes dont le caller
a vérifié l'identité, la configuration et l'horizon d'observation. Il refuse une
baisse des événements ou des fins observées ; un gain dans l'un ne compense pas
une perte dans l'autre. Cohortes vides, tailles différentes et observations
terminales manquantes sont refusées. Ce résultat ne remplace ni l'audit de
sécurité ni les verdicts natifs : il permet aussi de détecter une régression de
progression entre deux exécutions déjà en échec. Les entrées restent intactes.

Le CLI vérifie configuration, cohorte complète et même horizon observé. Il
préserve aussi chaque participant de référence : l'indice configuré, indépendant
du nom et de l'ordre des lignes, doit conserver son événement et son état final
observé. Des totaux égaux ou supérieurs ne compensent pas une perte individuelle.
`lost_arrivals` et `lost_terminals` donnent les indices perdus dans l'ordre de la
scène ; `regressions` nomme les observables concernés, même à total inchangé.
Le helper agrégé reste destiné aux seuls compteurs ; il ne certifie pas les
réussites individuelles.

```sh
python modules/rgn-studio/compare_crowd_progress.py reference.json candidate.json --output progress.json
```

Code 0 : réussites individuelles conservées ; code 1 : perte de progression ; code 2 :
comparaison refusée. Un code 0 ne prouve pas la sécurité ou l'arrivée de tous.

`tools/visualization/render_crowd_arrival_region.py --terminal-observations`
affiche explicitement les états au repos, tout en gardant les alertes en rouge.
Cette option refuse les anciens rapports sans observation ; le rendu ordinaire
continue de compter les événements enregistrés et de les nommer ainsi.

Le profil `tools/test/development.py --scope editor-crowd-smoothing` conserve
le garde historique à quatre participants et ajoute trois familles explicites,
36variantes chacune :8/16participants,trois dynamiques,deux transformations,
trois ordres. `crowd_arrival_region.py --smoothing-mode 2` choisit Hermite avec
optimisation ;3 choisit Catmull–Rom centripète et9 la spline naturelle. Cette
option de campagne positive exige une courbe exécutable par acteur ;le mode
ordinaire garde le comportement historique de chemin discret. Les seuils de
progression et le budget1800pas restent identiques. Les erreurs de lancement
restent des lignes d'échec ;elles ne suppriment pas les variantes suivantes.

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
python modules/rgn-studio/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/crowd-rotated --unique-run --transform quarter-turn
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
préfixe. Le contrat `editor-crowd-route-rejoin` protège dix-huit variantes à
huit agents, trois dynamiques, deux transformations et trois ordres ; le scope
compte treize CTests, dont les dix-huit variantes à quatre agents et buts
distincts (`editor-crowd-targets`), avec les petits groupes Ground : passage, trou et flux opposés
à quatre et huit agents, avec et sans congestion active. **Ce n’est pas la campagne complète** : passage, trou et flux opposés
reproduisent encore des échecs PLAN-001. Ils restent dans le catalogue par défaut
de `crowd_matrix.py`, sans xfail ni verdict transformé en réussite. L’ellipse
est désormais protégée : une seule disposition et un seul ordre ne suffisent pas.
La campagne complète doit redevenir verte avant leur intégration au garde.

[Qualification actuelle du 14 octobre](../../../test/benchmarks/reports/ground-discrete-rejoin-20261014/README.md) :
les matrices originale et transformée restent18/27 chacune,54/54 audits continus.
Le raccord partagé au segment actif fait passer la campagne sphérique de17/36
à29/36 et les neuf réussites antérieures des capsules verticales restent conservées, sans réussite antérieure perdue.
Les neuf blocages historiques, sept variantes sphériques à seize et neuf
capsules à huit restent ouverts ; leurs rapports négatifs sont conservés.
Les capsules sont auditées uniquement sous preuve de recouvrement vertical,
aucune qualification des boîtes, corps inclinés ou dimensions mixtes.
[Résultats historiques du 1er octobre](../../../test/benchmarks/reports/crowd-matrix-20261001/README.md)
et [travail restant](../../../remaining.md).

[Correctif des détours et matrice 18/27](../../../test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
