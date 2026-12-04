# Coordination, évitement et grandes cartes

## Choisir une coordination

| Situation | Composant à utiliser |
| --- | --- |
| Agents qui circulent librement et obstacles mobiles | Instantané de voisins et évitement local avant préparation d'une phase |
| File, formation ou passage par un côté | Préférences de groupe, plus évitement et validation du corps |
| Deux corps qui s'engagent près l'un de l'autre | Admission coordonnée, preuves de séparation et permis de phase |
| Couloir à capacité unique, pont ou porte | Calendrier sur des routes déclarées, avec maintien et progression par créneaux |
| Carte beaucoup plus grande que la zone active | Topologie régionale, raffinement et gestion de la résidence |

Chaque agent garde sa propre autorité. Les instantanés de population, les guides et la géométrie peuvent être partagés. Une préférence de groupe ne possède aucun corps.

## Évitement réciproque

Construisez un `AvoidancePopulation` depuis des observations cohérentes. Définissez qui peut participer à l'évitement réciproque, quels corps gardent une trajectoire engagée et quels objets constituent des obstacles externes. Donnez des enveloppes conservatrices, vitesses, horizons et limites de voisinage. Le noyau peut employer son index ou un `NeighborSource` hôte sous le contrat des voisins. Si vous fournissez un index personnalisé, répondez exhaustivement dans la zone demandée ou rendez le manque de données explicite.

L'approche de type ORCA construit des contraintes de vitesse relative et choisit une vitesse admissible proche de la préférence. Elle suppose une enveloppe et une couverture de voisinage cohérentes pour l'horizon demandé. Pour des voisins qui ne coopèrent pas, la responsabilité d'évitement et les engagements doivent être modélisés en conséquence. Une solution en vitesse ne garantit pas la réalisation par le modèle, et l'admission physique peut refuser la correction. Activez cette étape sur un profil et fournissez le contexte `AvoidancePhaseInput` à la frontière de préparation, plutôt que de réécrire une phase active.

**Situation.** Deux agents arrivent à une porte. En espace ouvert, une déviation locale peut suffire. Devant un étranglement sans marge de croisement, utilisez une file et un site d'attente validé ou un calendrier. Donnez un vrai mouvement de maintien à celui qui attend. Faites repartir le suivant après observation de la libération.

## Coordination de phases

La séparation d'une phase s'appuie sur le corps, l'intervalle de validité, ses voisins engagés et les protections du monde courant. Configurez les limites du calcul. Les primitives `CoordinatedPhase`, `CoordinatedContinuation` et `CoordinatedTrace` décrivent ce que les preuves couvrent. Pour un groupe, faites admettre ensemble ses propositions de départ ou de freinage par le propriétaire existant. Un échec avant commit conserve les autorisations précédentes selon le rapport.

Protégez les permis `MovementPhasePermit` contre un changement de monde, de population ou d'engagement. Le hôte vérifie le permis au moment d'appliquer la commande. Lier le permis uniquement au plan original serait insuffisant après un changement de mouvement. Si le départ, le reçu ou la version de voisinage ne sont plus cohérents, suspendez l'admission de la nouvelle phase et résolvez les effets déjà en cours.

## Calendrier et rejeu

Le module `coordination_schedule.h` recherche sur la progression de **routes déjà déclarées**. Un créneau contient l'avancement d'un agent, d'un groupe autorisé, de tous les membres inachevés ou un maintien. Les versions et plafonds sont explicites, notamment la durée des créneaux, la fenêtre et la quantité de sous-groupes. Un `CoordinationScheduleWorld` doit valider les trajectoires et maintiens du créneau complet, les engagements existants et les obstacles externes couverts.

1. Préparez les routes et leurs candidats de maintien. Donnez à chaque membre une identité stable.
2. Cherchez par tranches, sélectionnez une solution et inspectez les créneaux.
3. Utilisez le propriétaire de [rejeu](../../../modules/rgn-kernel/include/rgn/navigation/coordination_replay.h). Vérifiez la correspondance des départs et transferts aux observations.
4. Appliquez via les autorités de mouvement et ne faites progresser le calendrier qu'après les reçus observés.
5. Pour une contention insoluble dans la fenêtre, ajustez la politique de maintien, les itinéraires d'entrée ou les horizons permis. Un refus par quota ne prouve pas l'absence de solution globale.

Ce périmètre couvre la coordination sur les itinéraires fournis et les échanges d'autorité explicites entre phases. Une adaptation du chemin global à toute la population relève d'un autre problème.

## Route régionale et streaming

La topologie régionale connaît les ancres, directions, transitions et coûts entre zones. Le détail contient le Ground ou Volume physiquement utilisable. Gardez ces deux responsabilités distinctes.

1. Choisissez des ancres stables et des ports réellement franchissables. La topologie associe leur identité à un placement et à une révision.
2. Lancez une recherche de route sur le résumé régional avec `RegionalRouteSearch`. Les coûts représentent le modèle de haut niveau choisi, sous le grant de route.
3. Pour chaque fenêtre nécessaire, hydratez les descriptions et géométries avec les fournisseurs régionaux. Utilisez `RegionalRouteRefinement` pour la proposition physique locale. Une route résumée ne valide pas ses phases en détail.
4. Pour une demande de détail asynchrone ou incrémentale, utilisez `RegionalGeometryStreaming` avec un exécuteur explicite, un plafond de résidents, des tâches et quotas de frame. Limitez les constructions et gardez seulement les régions nécessaires ou déjà protégées.
5. Stagez un successeur si le budget de résidence agrégé permet de conserver la fenêtre courante et la suivante. Vérifiez le port, l'observation courante, le permis régional et, selon la politique, le permis de coordination. Le transfert s'effectue à la frontière physique.
6. Si un détail manque ou change, préservez les engagements valides, arrêtez à un état connu quand nécessaire, puis utilisez la continuation régionale ou repartez d'une observation arrêtée. Un changement de version n'autorise aucune téléportation de l'état.

**Situation.** Une carte a 128 secteurs et un agent en parcourt plusieurs à la suite. Cherchez sur les ancres, chargez le départ et le prochain franchissement, puis préparez la fenêtre suivante à l'approche du port. Surveillez séparément le coût du résumé, le pic de résidents et les crédits d'exécution. Vous pouvez mesurer la croissance d'une route sans charger physiquement tout le monde.

[Contrats régionaux natifs](../../../modules/rgn-kernel/tests/native_regional_tests.cpp) ·
[Interface du calendrier](../../../modules/rgn-kernel/include/rgn/planning/coordination_schedule.h) ·
[Contrats d'autorité de groupe](../../../modules/rgn-kernel/tests/coordination_group_tests.cpp).
