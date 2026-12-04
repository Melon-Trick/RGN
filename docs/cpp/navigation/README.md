# Profils, DSL et planification

## Composer au bon niveau

Pour un seul essai, reliez la source et le monde à `NavigationBuilder` comme dans l'[exemple Volume](../demarrage/exemples/volume.cpp). Pour plusieurs agents, construisez un `NavigationProfile` par famille de capacités et capturez un `NavigationContext` qui possède ses registries et sources. Chaque requête dispose de sa propre tentative, de ses crédits et de sa propre autorité. Partagez les entrées immuables.

1. Déclarez une configuration commune complète avec `NavigationConfigurationBuilder`. Elle porte les paramètres obligatoires de recherche, préparation, séquence, exécution et sortie.
2. Composez un profil avec `NavigationProfileBuilder`. La configuration capturée et les sous-chaînes doivent occuper des sections distinctes. En mode composé, le builder est scellé lors de la première tentative de construction.
3. Choisissez les clés du catalogue et les sections dont le profil a besoin. Autorisez explicitement les sections que la requête pourra remplacer. Les valeurs sont résolues par section. Une section absente hérite, tandis qu'une valeur zéro garde sa sémantique normale.
4. Capturer un contexte demande des propriétaires partageables pour ses dépendances et des limites de capture. Utilisez ensuite `context.agent(body)`. `agent(body)` hors contexte est un assembleur à terminer avec un builder explicite.
5. Pour changer le profil actif, créez un nouveau snapshot. Inspectez la provenance et utilisez un arrêt ou une réadmission appropriée pour la trajectoire déjà engagée.

### Exemple de sous-chaînes

Les variables majuscules dans ce guide désignent des valeurs configurées par votre application. Ici `builder` est un `NavigationProfileBuilder` alimenté par l'entrée de configuration, `SEARCH_LIMITS` contient les trois plafonds de recherche, et `SMOOTHING_PARAMETERS` contient les plafonds de lissage sans chaîne préexistante.

```cpp
builder.routing()
    .domains(rgn::NavigationRoutingDomains::ground)
    .search(rgn::searchAlgorithms::aStar, SEARCH_LIMITS)
    .repair(rgn::searchAlgorithms::dStarLite, REPAIR_LIMITS, REPAIR_REVISION)
    .end()
    .smoothing(SMOOTHING_PARAMETERS)
    .then(rgn::smoothingAlgorithms::groundFunnel)
    .end();
auto profileBuild = builder.build(RESOLUTION_LIMITS, setupWork, memory);
```

Vérifiez `profileBuild.status` et sa valeur avant de publier le profil. Le [banc de composition C++](../../../modules/rgn-kernel/tests/profile_composition_tests.cpp) montre la capture, la résolution, les valeurs héritées et les politiques de remplacement.

Avec un contexte capturé, un plan seul ressemble à ceci.

```cpp
auto result = context.agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .from(initial)
    .goal(destination)
    .open(requestRevision, attemptWork, memory);
```

Vérifiez `result.problem` et `result.plan`. Si le plan existe, avancez par tranches, lisez `report()` et inspectez `prepared()` à l'état prêt. L'ouverture construit une tentative. Elle n'émet aucune commande de déplacement. Pour une session, ajoutez `.planning(planningSnapshot)`, appelez `openSession` avec `NavigationSessionRevisions` et gardez le monde courant distinct du snapshot de recherche.

## Préparer une composition Ground et Volume

Une `NavigationSourceComposition` décrit les deux domaines, les ports et les
transferts. Préparez une `NavigationGroundDomain` avec le maillage, la fabrique
de samplers et les clés autorisées au sol, puis une `NavigationVolumeDomain`
avec le volume, les variantes, les clés en Volume et son placement. Les
indices de `NavigationSourceTransfer` indexent la liste de ports. Chaque
transfert sélectionne un modèle et une durée autorisés par le profil.

Pour un trajet de la base au toit, déclarez un port Ground clair près du
départ, son pendant Volume, puis le couple inverse à l'arrivée. Construisez le
contexte avec `NavigationBuilder::composition`. Utilisez les surcharges
`from(NavigationSourceDomain::ground, état)` et
`goal(NavigationSourceDomain::ground, état)` quand les deux extrémités se
trouvent au sol. Le graphe peut utiliser les arêtes Volume et les transferts
déclarés même si les deux états terminaux appartiennent à Ground. Les ports
restent des frontières physiques et doivent être protégés du lissage.

[Entrées de composition](../../../modules/rgn-kernel/include/rgn/navigation/source_composition.h).


## Choisir une recherche statique

| Algorithme | Clé et calcul | Quand l'utiliser |
| --- | --- | --- |
| Dijkstra | `searchAlgorithms::dijkstra`. Explore par coût cumulé croissant. | Graphe à coût arbitraire, référence de comparaison ou heuristique inconnue. |
| A* | `searchAlgorithms::aStar`. Ajoute au coût cumulé une borne restante admissible. | Recherche vers une destination donnée avec une borne informative. Une borne nulle revient à explorer selon le coût cumulé. |
| Theta* | `searchAlgorithms::thetaStar`. Essaie un raccord direct au parent lorsque la source expose les raccourcis. Le raccord est contrôlé à la relaxation. | Volume avec des segments autorisés au-delà des arêtes entre cellules. |
| Lazy Theta* | `searchAlgorithms::lazyThetaStar`. Diffère l'essai optimiste d'un raccord jusqu'au traitement du nœud. Un raccord invalidé est traité selon le contrat du solveur. | Lorsque la validation des raccourcis coûte cher et que la source supporte ce protocole. |

Theta* et Lazy Theta* dépendent de la capacité déclarée par la source. Une recherche any-angle ne promet pas un optimum continu global. La vérification physique et les limites de génération gardent leurs propres règles. Sur un monde de déplacement complexe, comparez au couple A* suivi d'un lissage physique avec les mêmes quotas.

Les arêtes et heuristiques sont finies et non négatives. La somme binaire des coûts d'arête est comparée exactement dans le noyau, puis arrondie pour le rapport public. La priorité ordonne certaines égalités de file. Elle ne s'additionne pas comme un coût. Les callbacks `SearchSpace::evaluate` et `expand` restent complets sur la source déclarée. Respectez le `false` retourné par `SearchTransitionSink::offer`. L'échec de chargement d'une région et l'épuisement d'un quota sont des résultats distincts d'un graphe parcouru sans chemin.

## Réparer un plan après changement

| Algorithme | Ce qui est réutilisé | Situation |
| --- | --- | --- |
| LPA* | Cohérence des labels entre le départ et le but lors d'éditions locales. | La même requête doit être réparée après ouverture/fermeture de passages. |
| D* Lite | Calcul orienté depuis le but et capacité de déplacer l'origine sous le contrat du graphe. | Robot en progression qui découvre des obstacles. |
| D* | Famille de propagation distincte via le registre incrémental. | Choix explicite pour comparer l'autre stratégie sur le même contrat de graphe. |

`IncrementalSearchRegistry` et `RevisableSearchGraph` exigent des identifiants canoniques stables et les prédécesseurs/successeurs qu'attend la stratégie. Un `SearchChangeSetBuilder` fige une liste de changements associée aux deux révisions. Fournissez le surensemble nécessaire des états touchés, y compris les dépendances indirectes. Une révision manquante ou une refonte du graphe sans correspondance impose une réouverture au lieu de recycler les anciens IDs.

Une `NavigationSession` retient la recherche, la séquence préparée et au plus une autorité de mouvement. Lors d'un changement :

1. Publiez une nouvelle vue de graphe et un snapshot de planification cohérents.
2. Présentez la réparation avec les révisions d'origine et de destination ainsi que les changements.
3. Vérifiez le rapport et son état d'engagement. Un refus transactionnel conserve le précédent résultat selon le statut. Une réparation acceptée ne confirme aucun mouvement déjà engagé.
4. Reliez la prochaine admission à l'observation courante. Si l'état s'éloigne du plan, utilisez la [récupération](../controle/README.md#récupération).
5. Après un changement d'identité canonique, reconstruisez et rouvrez avec un grant explicite.

## Objectifs de corridor

Les modes de `MovementRoutePreference` évaluent des phases déjà préparées.

| Mode | Ce qui est minimisé | Usage |
| --- | --- | --- |
| `fastest` | La durée des phases. | Compromis prioritaire sur le temps du modèle. |
| `clearance` | Le déficit relatif de marge sous le seuil désiré, multiplié par la durée. | Éviter les couloirs serrés lorsque plusieurs trajets sont admis. |
| `balanced` | Durée plus déficit pondéré. | Privilégier la marge avec un compromis explicite de temps. |
| Objectif hôte | Le score retourné par `MovementRouteObjective`. | Règles de coût métier stables et non négatives. |

Les modes de marge demandent `MovementRouteClearanceProvider` sur le monde. Mesurez au-delà du corps déjà balayé. La préférence ne pousse pas automatiquement le corps sur la ligne médiane. Le noyau vérifie aussi la conservation des objectifs configurés lorsqu'une nouvelle proposition lissée remplace le trajet. Le score de recherche et le coût de la séquence physique ont des fonctions distinctes.

## Destination, champ et trajet partiel

- `AgentPlanRequest::rank` compare des destinations candidate avec un seul budget de requête. Utilisez `from` et des destinations qualifiées, sans appeler `goal` pour le même classement. Inspectez le rapport complet avant de sélectionner une destination.
- `destination_field.h` fournit des champs et tables pour des destinations récurrentes, avec des requêtes qualifiées par la version de géométrie et les coûts. Un champ partagé est utile pour orienter une population vers la même sortie.
- `NavigationPartialSettings` décrit si un arrêt partiel est admis pour déconnexion, manque de données ou les deux. Exigez des progrès réels et une phase de maintien physiquement valide. Publiez la cause et le but original. Reprenez après arrêt observé avec `resume` et un nouveau grant lorsque les données sont disponibles.
- Pour charger les détails d'une très grande carte, utilisez le [pipeline régional](../coordination/README.md) et ses limites de résidence.

## Quand accéder au niveau bas

Utilisez `SearchRegistry::create` et `SearchQuery` si vous possédez déjà un graphe abstrait et voulez un chemin d'identifiants sans autorité de mouvement. Une stratégie personnalisée s'enregistre sous sa clé dans le registre. Son propriétaire respecte quotas, révisions et valeur de retour de copie. Gardez cette intégration derrière le DSL si l'application doit ouvrir des plans physiques. Les requêtes brutes et intégrées ne doivent pas exécuter deux recherches concurrentes pour le même corps sans décision d'admission.

[Headers de navigation](../../../modules/rgn-kernel/include/rgn/navigation) ·
[Tests de recherche](../../../modules/rgn-kernel/tests/search_tests.cpp) ·
[Tests de Volume](../../../modules/rgn-kernel/tests/volume_search_tests.cpp).
