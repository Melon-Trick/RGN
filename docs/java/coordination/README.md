# Coordination et streaming régional

## Superposer les niveaux de coordination

| Besoin | API principale |
| --- | --- |
| Connaître les voisins dans une zone | `NeighborSnapshot`, `NeighborIndex` et `AvoidanceSnapshot` |
| Corriger une commande locale | `proposeAvoiding` et les réglages adaptés dans le profil |
| Position de groupe, flux et file | `SteeringTargets` et les [modes collectifs](../controle/modes.md#services-guidés-et-collectifs) |
| Départ, freinage ou phase coopérative | `GroupStart`, `GroupStop`, `PhaseCoordination`, `SeparationProof` et `PermitProtection` |
| Utilisation temporisée de routes déclarées | `CoordinationSchedule` et `CoordinationReplay` |
| Grandes cartes chargées par zones | `RegionalWorld`, `RegionalRoute`, `RegionalRefinement` et `RegionalStreaming` |

Le même planificateur peut servir plusieurs agents. Gardez des propriétaires de recherche et d'exécution séparés par demande et par corps. Partagez les captures de monde, la population et les profils selon leurs règles de durée de vie.

## Évitement local et séparation

1. Rassemblez des observations dans le même monde et la même version. Donnez forme/enveloppe, vitesse, état d'engagement et horizon. Pour une source hôte, lisez tous les voisins pertinents ou signalez une couverture incomplète.
2. Créez ou actualisez l'instantané sous les plafonds de voisins et de bytes. Lisez le statut avant de l'associer à une proposition.
3. À la frontière d'une phase, appelez `proposeAvoiding(observation, step, snapshot, selfIndex, selfHullCoversPhase)` si le profil et l'enveloppe portent ce contrat. La surcharge de plan fournit une contrainte de projection lorsqu'elle est nécessaire.
4. La correction de vitesse locale doit encore être réalisable par le modèle. Traitez les refus, l'arrêt requis et les receipts suivant le [protocole normal](../controle/README.md#exécution-observée).

Le calcul de type ORCA utilise des contraintes de vitesse relative dans un horizon borné. Renseignez la coopération des pairs ou leur mouvement engagé selon ce que l'hôte connaît. Pour un corps qui ne peut pas partager la responsabilité du changement de vitesse, modélisez ses contraintes et son évolution de façon conservatrice. Sur des agents sujets aux changements brusques, réduisez l'horizon utile selon les observations et vérifiez les enveloppes sur les phases réellement exécutées.

Des groupes peuvent publier une preuve ou un permis pour une phase et ses pairs. Utilisez `PermitProtection` pour lier le permis à l'état courant avant les effets. Une nouvelle observation ou un nouveau mouvement peut rendre l'ancien permis inutilisable. `proposeCoordinated(...)` prépare une proposition en tenant compte des références nécessaires. Un permis ne suffit pas à lui seul à établir que le corps a exécuté un mouvement.

## Calendrier et rejeu sur des routes

**Scénario.** Trois agents veulent franchir un pont étroit. Planifiez les routes séparément, attachez un mouvement de maintien validé près de chaque entrée et donnez ces itinéraires au calendrier. Le moteur cherche une progression des jambes déclarées avec les mouvements de groupe/maintien autorisés et un horizon fini.

- `CoordinationSchedule.open(...)` reçoit des routes, un monde qui valide les créneaux complets, une révision et des plafonds.
- `advance(maximumExpansions)` avance la recherche. `select()` publie une sélection, puis `slot(index)` relit ses créneaux. Lisez les statuts à chaque étape.
- `replay()` prépare le rejeu sous les contraintes de départ et de validité du créneau. Appliquez les mouvements via les autorités existantes.
- Une confirmation exige les reçus observés des membres requis. Un membre bloqué, un maintien refusé ou un effet incertain demande une décision explicite avant le créneau suivant.

Le calendrier n'explore que la progression des routes que vous lui avez confiées. Pour choisir de nouveaux itinéraires, construisez une nouvelle demande de planification. Pour un agent très proche d'un autre, commencez par raisonner sur l'enveloppe et le maintien sûr, avant de chercher à augmenter le nombre de sous-groupes ou de créneaux.

[Contrat de calendrier](../../../modules/rgn-java-bindings/src/test/java/rgn/JniCoordinationScheduleContract.java) ·
[Contrat de rejeu](../../../modules/rgn-java-bindings/src/test/java/rgn/JniCoordinationReplayContract.java).

## Navigation régionale

Décrivez le monde sous deux formes. `RegionalRoute.Topology` fournit le réseau d'ancres et ports. `RegionalGeometry` et `RegionalWorld` décrivent les données effectivement chargées pour les phases locales. Transmettez placement, révision, domaines et ports selon le contrat du fournisseur. Les régions peuvent combiner Ground et Volume via les liaisons déclarées.

Une séquence typique :

1. Ouvrir la recherche de route régionale au-dessus du graphe d'ancres.
2. Avancer avec un plafond explicite et sélectionner la route. Garder les causes de refus et la version de topologie.
3. Raffiner la première fenêtre au moyen de `RegionalRefinement` et des détails résidents requis. Respecter les bornes de géométrie et les transformations.
4. Avec `RegionalStreaming.open(limits, revisions, builder)`, fournir les contrôles de fraîcheur et un constructeur de géométrie. Appeler `advance(observations, frameLimits)` pour gérer les demandes de détail et les ressources au rythme de l'hôte.
5. Valider le successeur, puis appeler `execution.stageRegional(successor, permit, maximumRegionalBytes)`. En cas de succès, la fenêtre est transférée au propriétaire. Pour un passage coordonné, choisir le terminal de staging et le permis correspondants.
6. À la frontière, une version de permis devenue stale ou un écart observé peut nécessiter un renouvellement. Lire `regionalFrontier()`, traiter le reçu, renouveler le permis de continuation ou interrompre. Après arrêt, `regionalStop()` fournit la destination initiale et l'observation correspondante.

Un point d'ouverture régional peut être connu avant le détail. Donnez au code applicatif trois états distincts, route connue, détail disponible et phase admise. Une région absente n'établit pas l'impossibilité physique d'un passage. Les limites de résidence portent sur ce que le propriétaire détient à la fois, tandis que le chemin abstrait et les opérations par frame ont leurs plafonds propres.

[Streaming Java](../../../modules/rgn-java-bindings/src/test/java/rgn/RegionalStreamingContract.java) ·
[Navigation et reprise régionale](../../../modules/rgn-java-bindings/src/test/java/rgn/RegionalRestartContract.java).
