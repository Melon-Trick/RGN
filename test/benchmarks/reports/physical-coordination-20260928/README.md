# Coordination physique — PLAN-001

28 septembre 2026 · Windows ARM64 · Release · ABI 1.115.

Ce lot raccorde les prédictions d’actions à l’état complet des modèles, ajoute
l’admission CBS des départs physiques et prépare des formations synchronisées.
Il ne clôt pas PLAN-001 : les limites ci-dessous restent des travaux actifs.

## Contrats livrés

- Engine prédit et exécute une action avec le même callback pur portant pose,
  vitesses linéaire/angulaire, accélération, commandes, rapport et support.
  C et Java conservent l’état et la durée de vie des callbacks pendant les workers.
  Les anciens préfixes C restent acceptés ; les extensions partielles sont refusées.
- CBS cherche des départs sans conflit sur les prévisions corporelles préparées.
  Les attentes exigent un agent capable d’attendre au repos. Les corps arrivés et
  les autres propriétaires restent occupés. Prévision et publication utilisent
  le même noyau, les mêmes quotas et la même frontière de transport C/Java.
- Les formations `rigid`/`adaptive` mesurent les passages avec les contraintes
  retenues de chaque membre. Une progression commune respecte leurs limites
  physiques et la séparation. L’élargissement attend le dégagement de la queue.
- Studio expose CBS et l’exécuteur explicite d’actions à réception inélastique.
  Une prévision de trajet refusée ne devient plus une admission trompeuse par
  simple prévision de freinage.

[Actions et modèles](../../../../docs/driven_motion.md) ·
[CBS physique](../../../../docs/physical_cbs.md) ·
[Formations mobiles](../../../../docs/moving_formations.md).

## Validation

- Campagne complète : **246/247**, en **422,20 s**, dont **49,79 s** de build.
  Les corpus Recast, éditions de monde, deux sens, contrats historiques,
  36 tests Studio et 21 contrats de benchmark passent. Le seul refus concerne
  un reformatage de macros dans le garde des valeurs numériques.
- Restauration de leur présentation, avec comparaison des tokens C inchangés :
  **30/30**, **63 tests Python**, Java FFM/check/Spotless/Javadoc et publication
  de vérification passent. Les échecs intermédiaires sont conservés.
- Après factorisation des transports : **30/30**, Python, Java et publication
  passent à nouveau. Le test de parité GUI/headless vérifie séparément que seul
  le temps mural `recovery_ms` est exclu, jamais les horaires ni les compteurs.
- Profil minimal : **11/11**. **46 unités clang-tidy** contrôlées ; les dernières
  corrections d’includes sont rejouées séparément. Duplication : les deux nouveaux
  clones sont factorisés ; les **trois** anciens clones d’imports Java restent
  identiques. Le seuil zéro brut demeure donc en échec.
- GUI/headless : mêmes rapports de comportement et arrivées pour les croisements
  Ground et Volume. Captures natives inspectées ; le graphe ci-dessous provient
  des positions réellement exécutées par Engine.
- Les cinq comparatifs `advanced-runtime`, `runtime-scalability`,
  `navigation-engine`, `registry-pipeline` et `multi-domain` passent contre
  `209a4af3`, avec huit alternances et contrôle référence, politique inchangée.
  Ce sous-ensemble ne vaut pas une comparaison de tous les benchmarks.

[Synthèse](summary.json) · [Empreintes](manifest.json) · [Preuves brutes](evidence.tar.xz).
Le headless retourne 3 après réussite de navigation : la certification physique
globale reste `unverified`, conformément à son contrat.

![Positions et vitesses des agents CBS](cbs-execution.png)

[Capture Ground](ground.png) · [Capture Volume](volume.png).

## Limites actives

Le CBS de ce lot choisit des départs sur des routes fixes ; les alternatives
géométriques, les grands groupes conflictuels et le corpus physique externe
restent à compléter. Son plafond mémoire couvre le solveur et l’admission des
sorties, pas toute la mémoire de la table ni les buffers des transports.

Les formations produisent des horaires et s’arrêtent encore aux changements
de direction non colinéaires. L’exécution commune dans Engine/Studio, les
virages continus, le transport du contrôle d’exécution et les grands corpus
restent ouverts. Le budget natif retient les principaux buffers et leurs copies.

L’échelle Studio s’exécute dans les deux sens avec récupération durant l’action.
Le véhicule refuse encore les approches obliques de `parkour-islands` : ce refus
explicite ne corrige pas le suivi. Interruption physique, récupération après
échec et réception conservant l’élan dans Studio restent à implémenter.
Les foules à destination occupée et le backend GPU ne sont pas livrés par ce lot.

## Rejeu

`python tools/test/development.py --scope coordination` pour les contrats courts,
`--scope full --publication` pour la campagne étendue. Les scènes CBS sont
produites par `editor-cbs-reservations`, les traces par `cbs-reservations`.
Le rendu commun est `tools/visualization/render_reservation_execution.py`.
Les scripts, rapports bruts, sources vérifiées et leurs empreintes sont conservés
dans l’archive de preuves de ce lot.
