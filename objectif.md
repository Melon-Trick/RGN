# Objectif RGN

## Tâche courante — Révisions régionales et reprise observée

U07, U08, U11, U18, U25 et U31. Le [plan](docs/navigation.md#regional-streaming-plan)
demande de regrouper les modifications régionales, leur appliquer une
barrière de révision et relier la disponibilité du détail à la reprise physique.
Le [streaming](docs/navigation.md#regional-frame-streaming) regroupe déjà
les demandes par clé dans la frame et retire les travaux qui ne sont plus
demandés. Une édition du monde doit aussi retirer le détail concerné lorsque
plusieurs consommateurs gardent un ancien corridor.

### Choix à implémenter

- Appliquer l'invalidation avant la publication des résultats et regrouper
  le travail de reconstruction des régions sales par identité. Seule la
  construction attend la période de consolidation configurable. Une région
  qui change à nouveau remplace le candidat à construire, avec un stockage
  borné et une saturation observable. Les révisions viennent de l'hôte.
  Reconstruire immédiatement chaque changement dupliquerait le calcul en
  rafale. Différer l'invalidation ouvrirait une fenêtre de publication
  périmée.
- Retirer la disponibilité de l'ancienne révision tout en conservant les
  octets et baux existants jusqu'à leur libération. Un retour de worker
  passe par la même barrière même si un consommateur redemande l'ancien
  détail. Distinguer le retrait explicite du délai de construction et de
  la pression mémoire. La mutation en place du détail exposerait ses
  lecteurs à un changement pendant une validation.
- Composer avec `RegionalRouteRepair`, `RegionalStoppedDeparture` et
  `MovementExecution`. Le détail publié rend le raffinement possible.
  Le transfert continue à exiger la couverture, le permis, l'observation
  et la validation du monde courant. La reprise adopte les révisions sous
  le même propriétaire de mouvement. Un permis périmé conduit aux protections
  de maintien ou d'arrêt existantes, selon l'observation.

[Detour, consolidation des tuiles modifiées](https://recastnav.com/classdtTileCache.html) ·
[Linux RCU, retrait et récupération séparés](https://docs.kernel.org/RCU/whatisRCU.html) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[Nav2, arrêt en absence d'observation actuelle](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/collision_monitor/configuring_collision_monitor_node/).

### Validation et prochaine action

La référence Windows x64 Release passe `repair-revisions`, `moving-revoked`,
`renew-revoked` et `restart-refusals`. `refreshTopology` conserve le
crédit cumulatif et requiert le même monde. Après édition du monde, le
raffinement repart de l'arrêt observé via `RegionalStoppedDeparture`,
avec un connecteur validé dans le nouveau monde.

Prochaine action. Fixer le lot borné de révisions à appliquer avant la
réception des travaux et son raccord au fournisseur. Tester cinq catégories.
Éditions rapprochées sous fenêtre configurée, résultat tardif d'une
révision retirée, saturation avec baux en cours, attente ou arrêt confirmé
à la frontière fermée, puis réouverture et reprise sur observation fraîche.
Comparer le nombre de constructions et les pics réservés avec et sans
regroupement sur des éditions répétées. La qualification mixte et JNI
reste au lot suivant. Les extensions any-angle et steering adaptatif
sont suivies dans [remaining.md](remaining.md).
