# Arrêt et reprise des routes composites — 26 septembre 2026

ABI **1.110**, **505 fonctions C**, 46 configurations, dispatch de 4 072 octets.
Engine C++/C/Java et Studio conservent le curseur lors du freinage. Avant un lien,
le contrôleur arrête l’approche sans déclencher l’action. Une action engagée
termine son exécution et sa réception avant de freiner sur le segment suivant.
Il ne s’agit pas d’un arrêt arbitraire en plein saut.

`setBraking` / Java `agent.braking(true)` refuse les agents réservés. Leur groupe
passe par la récupération atomique et sa configuration chaînée `brake(true)` ;
`false` reprend depuis les observations réelles. Les prévisions ne mutent pas
l’exécuteur vivant. L’arbitrage de trafic ne peut pas reprendre un agent freiné.
Les contrôles Chronologie existants de Studio partagent le runner headless.

## Validation conservée

- Windows complet **229/229**, **62 tests Python**, Java FFM/check et publication :
  **405,59 s**, dont compilation **55,17 s**, CTest **331,93 s**.
- La revue suivante corrige aussi la prévision d’occupation d’une session déjà
  arrivée. Le contrôle final recompilé passe **38/38** tests (dont 33 Studio),
  **59,51 s**. Cette vérification ciblée complète la campagne globale précédente.
- **24 variantes Studio** : échelle et parkour, aller/retour, groupes et formations,
  avec ou sans freinage. Arrêt maintenu huit pas, reprise et arrivée sans échec.
  Les 12 variantes historiques gardent leurs 32 remplacements de trafic.
- Quatre replays Volume : un/deux transferts, aller/retour, arrêt en approche et
  après action, maintien huit pas et reprise. **Écart prévu/exécuté : 0 m** à chaque
  pas, y compris les reprises ; aucune réception ni vitesse n’est fabriquée.
- Refus de prédicteur en action, absence de quota pour le second arrêt, horloge,
  curseurs et occupations conservés. Java couvre chaîne directe, refus du setter
  réservé et prévision avec callback d’action.
- Trois contre-épreuves échouent avant correction : prévision native composite,
  prévision Studio avec freinage, occupation Studio après arrivée. Les premières
  erreurs de compilation du test (promotions flottantes) sont également conservées.
- Profil minimal **2/2**, **0,48 s** ; **15 unités clang-tidy propres**. Le contrôle
  de duplication retrouve seulement les trois blocs d’imports Java historiques :
  son seuil global zéro reste refusé, sans nouveau clone ni seuil assoupli.
- Comparatifs isolés `navigation-engine` et `registry-pipeline` contre **209a4af3** :
  huit paires alternées avec contrôles, acceptées selon la politique inchangée.
  Ils ne remplacent pas une campagne temporelle complète ; REG-002 reste ouvert.

![Vitesse et phases des replays natifs](braking-speeds.png)

Les transferts de cette fixture utilisent un prédicteur hôte à vitesse constante,
avec contact inélastique déclaré. Les plages grises représentent la demande d’arrêt,
les plages violettes l’action réellement engagée. Ce graphe ne certifie pas une
physique universelle ni la conservation d’élan de tous les modèles hôtes.

![Scènes Studio natives avec arrêt et reprise](catalog.png)

Durées simulées ; triangles, corridors et traces proviennent des rapports natifs.
GUI et headless compilent ; aucune session interactive GUI n’est revendiquée.

## Reproduction et suites

Campagne : `tools/test/development.py --scope full --publication`.
Contrats directs : `playback-schedule`, `editor-action-reservations`,
`reserved-traffic`, bindings Java et tests ABI. L’archive contient scripts,
logs, rapports, CSV, contre-épreuves et empreintes des sources finales.

Restent les interruptions physiques personnalisées d’actions, leur composition
avec les modèles dynamiques, la récupération après échec et l’arbitrage individuel
composite ; puis graphes fins incrémentaux/flow fields, formations mobiles/CBS
physiques et GPU après profilage. **PLAN-001 reste ouvert.**
