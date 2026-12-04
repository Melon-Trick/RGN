# DSL, profils, algorithmes et sessions

## Du prototype au profil partagé

| Votre situation | Entrée recommandée |
| --- | --- |
| Un agent Ground à configurer | `GroundProfile.profile()` et `GroundNavigation` |
| Un profil Ground nommé réutilisé | `GroundProfile.Builder.resolve(...)` et `GroundProfileHandle` |
| Plusieurs stratégies/domaines et profils | `NavigationProfile.profile(ProfileComposition.Settings)` |
| Plusieurs requêtes sur la même géométrie | `NavigationContext.ground(...)`, `volume(...)`, `composition(...)` ou `source(...)` |
| Un trajet brut sans mouvement physique | `SearchQuery.open(...)` ou votre `SearchRegistry` |

Commencez par l'[exemple Ground](../demarrage/exemples/GroundPlan.java). Le DSL assemble les entrées d'un même propriétaire JNI. Avancez par tranches avec `advance(maximumExpansions)`, puis lisez `report()` et les phases si le résultat est prêt. `close()` libère les ressources attachées au propriétaire. Quand un corps a déjà pris le mouvement, utilisez d'abord son protocole d'arrêt ou de libération.

### Composer un profil

`ProfileComposition.Settings` porte les révisions et plafonds de capture, de staging, de wire et de résolution du profil. Donnez les sections communes, la préparation, les limites et la sélection de mouvements. Les sous-chaînes spécialisent une section sans configuration en double. Fournissez une politique de remplacement quand une requête doit modifier une section, par exemple la préférence de corridor. Une révision de profil doit changer lorsqu'une telle règle change.

Extrait à insérer après la déclaration des réglages et des mouvements. Ici `builder` est un `NavigationProfile.Builder`, `searchLimits` est un `NavigationRequest.Search` et `repair` un `NavigationProfile.RepairSettings`.

```java
builder.routing()
    .search(SearchStrategy.A_STAR, searchLimits)
    .repair(repair)
    .preference(CorridorPreference.fastest())
    .end()
    .smoothing(smoothingParameters)
    .then(PlanSmoothing.Strategy.GROUND_FUNNEL)
    .end();
```

`smoothingParameters` est un `PlanSmoothing.Parameters` et la chaîne déclare l'ordre des passes. Appelez `resolve(catalogueRevision)` et gardez le profil dans un bloc `try`. Lorsque plusieurs paramètres héritent de la configuration commune, inspectez la résolution via les rapports de profil. Pour une dérivation autorisée, `forRequest` reçoit les données de demande et ses limites explicites. Une valeur par défaut du profil et une autorisation de la surcharger sont deux décisions distinctes.

### Ouvrir à partir d'un contexte

`NavigationContext` capture les entrées de géométrie/source et les registries à partager. Les différentes familles transmettent leurs paramètres de construction et leur propre callback hôte. Consultez les surcharges qui partagent un maillage ou volume déjà construit. La capture native conserve ses références selon le contrat de chaque partenaire.

```java
try (var request = context.agent(body, agentLimits)) {
    request.usingProfile(profile).in(currentWorld).from(initial).goal(destination);
    try (var plan = request.open(requestRevision, work)) {
        var report = plan.report();
        while (report.status() == Status.PLANNING) {
            report = plan.advance(64);
        }
        // Lire le rapport et les phases. L'admission constitue l'étape suivante.
    }
}
```

`currentWorld` est le monde de validation, `initial` et `destination` sont des `State`. Pour une source composée, renseignez le domaine dans les surcharges de `from` et `goal` lorsque nécessaire. `planning(snapshot)` appartient à l'ouverture d'une session. Un contexte commun peut rester ouvert pendant plusieurs demandes. Les requêtes, plans et sessions utilisent leurs propres plafonds et identités.

[Contrat complet de composition Java](../../../modules/rgn-java-bindings/src/test/java/rgn/ProfileCompositionContract.java).

## Choisir Volume ou Mixed dans le DSL

Sur une carte aérienne, le profil résolu sélectionne les déplacements de
Volume. Définissez `volumeWorld` comme `VolumeNavigation.World`, puis donnez
les variantes d'état et le validateur `VolumeHost`. La liste `variants`
déclare les variantes libres que cette tentative peut énumérer.

```java
try (var plan = new VolumeNavigation().agent(body)
         .usingProfile(profile)
         .in(volumeWorld)
         .variants(variants)
         .from(initial)
         .goal(goal)
         .open(revision, volumeHost, volumeLimits)) {
    // Avancer par tranches, puis inspecter et admettre la proposition.
}
```

Pour un trajet sol–air–sol avec un aller et un retour déclarés, utilisez
`MixedNavigation` et les branches `groundSource`, `groundMovements`,
`volumeMovements` et `through(outbound, inbound)`. Les deux ports désignent des
états et des modèles complets. La surcharge de `open` reçoit notamment l'hôte
Ground et le classificateur de Volume. Pour un nombre variable de transferts,
capturez `NavigationSourceComposition` dans un `NavigationContext` et utilisez
la requête à domaines d'extrémité explicites.

[Trajet mixte exercé par le binding](../../../modules/rgn-java-bindings/src/test/java/rgn/VolumeContract.java).


## Les stratégies disponibles

| Stratégie | Sélection Java | Comportement et bon usage |
| --- | --- | --- |
| Dijkstra | `SearchStrategy.DIJKSTRA` ou `rgn.dijkstra` | Développe le graphe selon le coût cumulé. Point de départ pour un graphe à coût arbitraire. |
| A* | `SearchStrategy.A_STAR` ou `rgn.astar` | Ajoute une borne restante admissible. Donnez une borne informative, ou zéro en l'absence de borne fiable. |
| Theta* | Clé `rgn.thetastar` via la sous-chaîne `routing().search(...)` | Tente des raccourcis entre états qui ne sont pas voisins directs. La source Volume doit offrir et valider ce protocole. |
| Lazy Theta* | Clé `rgn.lazythetastar` | Diffère une partie des vérifications de raccourcis. Utile à comparer lorsque les requêtes de visibilité/validation sont coûteuses. |
| LPA* | `IncrementalStrategy.LPA_STAR` | Répare les labels d'un même problème après un changement de coût ou de transition. |
| D* Lite | `IncrementalStrategy.D_STAR_LITE` | Réutilise les labels depuis la destination lorsque le départ progresse ou que la carte est découverte. |
| D* | `IncrementalStrategy.D_STAR` | Autre stratégie de propagation incrémentale, exposée via le même contrat de révision. |

Une clé inconnue, une capacité de source indisponible et un graphe sans chemin ont des significations distinctes. Le moteur utilise des coûts d'arête finis, non négatifs et comparés par somme exacte, puis des doubles arrondis dans les rapports. La priorité ne décrit pas une fonction de coût globale. Theta* peut réduire les détours de discrétisation. La quantité de checks, la qualité du chemin et la couverture dépendent de la source, du corps et des quotas.

[Exercices any-angle dans VolumeContract](../../../modules/rgn-java-bindings/src/test/java/rgn/VolumeContract.java) ·
[Recherche C++ et hypothèses](../../cpp/navigation/README.md#choisir-une-recherche-statique).

## Corridors et destinations

- `CorridorPreference.fastest()` minimise le temps des phases.
- `CorridorPreference.clearance(marge)` pénalise le manque de marge au-delà du corps. Une fois la cible atteinte, la pénalité de marge est nulle.
- `CorridorPreference.balanced(marge, poids)` additionne temps et déficit pondéré.
- `CorridorObjective` permet un score hôte stable et non négatif sur la phase préparée.

Pour les modes sensibles à la marge, fournissez le callback `CorridorClearance` approprié. Les contrôles physiques précèdent le choix de corridor. Le classement ne se substitue ni au corps ni à l'évitement dynamique. Gardez à disposition le score de recherche et le coût du mouvement publié.

`AgentPlanRequest.rank(...)` classe une liste de destinations depuis l'origine canonique. Ce terminal est exclusif avec `goal` et l'entrée de session. `DestinationTable` et `DestinationField` réutilisent des valeurs pour une cible ou table fixée, avec des limites de construction et de lecture. En multi-agent, un champ permet aux agents de lire un guide commun sans partager leurs autorités.

## Réparer ou repartir

Ouvrir une session demande une section de réparation valide et la source canonique associée. Pour un sol simple, consultez le [banc GroundSession](../../../modules/rgn-java-bindings/src/test/java/rgn/GroundSessionContract.java). Le DSL de contexte ouvre une session avec le snapshot de planification, le monde courant, les révisions du graphe et le grant. Les ouvertures Ground et Mixed spécialisées ont des surcharges propres.

1. Lisez la plage canonique si la source l'expose. Construisez les IDs modifiés, ou un surensemble conservateur si nécessaire.
2. Préparez `NavigationSession.Change` avec ancienne/nouvelle révision de graphe, identité de source, demande, monde et quotas.
3. Appelez `repair(...)` avec la nouvelle validation de snapshot et inspectez `Repair.disposition()` et `committed()`. Réparez uniquement si les IDs désignent toujours les mêmes états.
4. Pour `RESTART_REQUIRED`, créez un contexte/tentative pour la nouvelle source. Après un arrêt réel, utilisez la preuve d'arrêt et l'observation pour repartir.
5. Une autorité déjà engagée doit confirmer les reçus de son mouvement. Le résultat de recherche ne s'y substitue pas.

Le mode de `PartialRoutePolicy` peut être `DISABLED`, `DISCONNECTED`, `MISSING_DATA` ou `EITHER`. Un plan partiel prêt expose la cause, l'arrêt validé et le but original. Il ne valide pas l'atteinte du but. Exécutez la partie et son maintien, obtenez un arrêt observé puis demandez la continuation lorsque la couverture évolue.

## Extensions de recherche

Pour un graphe hôte, `SearchSpace` expose révision, évaluation, expansion et exhaustivité. `SearchQuery` produit des étapes, avec action absente à la racine. `SearchRegistry.create` et `IncrementalRegistry.create` ajoutent des stratégies en souscrivant les quotas respectifs. Le produit différencie la mémoire native, le wire, les stubs et la sortie. Ne retenez pas un sink ou un contexte de callback entre appels. Reliez le registre personnalisé au contexte pour que les profils sélectionnent leur stratégie via le DSL.

[Contrats Java de requête brute](../../../modules/rgn-java-bindings/src/test/java/rgn/JniRawQueryContract.java) ·
[Contrats Java des plugins de recherche](../../../modules/rgn-java-bindings/src/test/java/rgn/JniSearchFactoriesContract.java).
