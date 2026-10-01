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
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/beyond-the-stars.editor-report.exe build/crowd-matrix --unique-run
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

## Garde de régression et cas ouverts

```sh
python tools/test/development.py --scope editor-crowd-diverse
```

Ce garde couvre les six scènes dont les arrivées sont établies, chacune dans
les trois ordres (initial, inverse et mélange 19), les quatre ordres historiques
et l’oracle. **Ce n’est pas la campagne complète** : passage, trou et flux opposés
reproduisent encore des échecs PLAN-001. Ils restent dans le catalogue par défaut
de `crowd_matrix.py`, sans xfail ni verdict transformé en réussite. L’ellipse
est désormais protégée : une seule disposition et un seul ordre ne suffisent pas.
La campagne complète doit redevenir verte avant leur intégration au garde.

[Résultats du 1er octobre](../../../test/benchmarks/reports/crowd-matrix-20261001/README.md)
et [travail restant](../../../remaining.md).

[Correctif des détours et matrice 18/27](../../../test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
