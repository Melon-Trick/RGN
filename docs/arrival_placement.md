# Placement de groupes à l’arrivée

`prepareNavigationArrivalPlacement` prépare les sous-régions d’un groupe complet.
Les observations sont immuables et empruntées ; le résultat conserve leur ordre.
La géométrie et l’affectation sont natives, partagées par C++, C et Java.

| Mode | Comportement |
| --- | --- |
| `tangentGrid` / `tangent_grid` | Conserve les affectations géométriques de la grille historique |
| `minimumCostPerimeter` / `minimum_cost_perimeter` | Construit un périmètre régulier puis minimise la somme des distances d’approche au carré entre agents et places du même but/axe |

Le périmètre ne possède pas de place intérieure. Son pas provient des sphères
occupées, de la marge demandée et des tolérances de waypoint. Pour un groupe de
`n > 1`, le rayon géométrique est le pas divisé par `2 sin(pi/n)` ; un agent
isolé conserve son but. La base tangente et la validation des observations
sont communes à la grille. L’affectation utilise le kernel primal-dual du
framework, également consommé par les formations ; aucune matrice quadratique
de coûts n’est conservée. Les ordres géométriques des lignes et des colonnes
rendent les égalités de coût indépendantes de l’ordre d’entrée pour les
départs géométriquement distincts qualifiés. Les observations ne portent pas
d’identité d’agent : des départs indiscernables ne constituent pas une
affectation physique distincte certifiée.

Le coût est géométrique, évalué en double ; ce n’est pas un certificat rationnel
d’optimalité hors du contrat numérique qualifié. Le calcul ne consulte ni
terrain, ni modèle dynamique.
Un résultat `success` décrit des sous-régions contenues ; le propriétaire doit
encore valider les requêtes fines, les projections, les corps, les trajectoires
et leur publication. Il ne s’agit pas d’une garantie de progression ou d’un
solveur complet de packing. Le périmètre demande davantage d’espace quand la
population augmente ; une région trop petite reste refusée.

## Contrats et ressources

Le nouveau service de groupe admet son stockage temporaire au ledger fourni.
Le contrôle d’exécution compose annulation, échéance et ledger partagé optionnel.
Les deux ledgers sont chargés quand ils sont distincts. Le matching emploie
O(n) de stockage, avec un coût de calcul au pire cubique ; les propositions
inspectent le groupe sans allocation propre. Le port historique
`proposeNavigationArrivalRegion` conserve son contrat sans allocation.

Les entrées doivent rester lisibles et immuables pendant l’appel. Le writer
emprunté doit accepter les écritures, ne pas lancer d’exception et ne pas
réentrer. Toute la préparation précède le dernier contrôle d’exécution puis
les écritures. Un refus laisse tous les éléments de sortie inchangés et libère
le scratch. Le propriétaire synchronise l’accès au buffer pendant l’appel.

- `invalidRequest` : identité non prise en charge, observations/contrôles
  invalides ou refus numérique ; un but commun exige une verticale commune.
- `noPath` : cette proposition finie ou son affectation est indisponible.
- `budgetExceeded` : admission ou allocation du scratch refusée.
- `cancelled` / `timedOut` : interruption coopérative ; aucune sortie partielle.

Le pic mesure les payloads admis observés lors des allocations. C++ inclut les
propriétaires déjà présents dans le ledger fourni. C et Java utilisent un ledger
local borné par `maximum_bytes` / `maximumBytes`, en plus du ledger d’exécution
optionnel. Les tableaux d’entrée/sortie du caller, les métadonnées d’allocateur,
la pile et le RSS ne sont pas cette mesure. Les contrôles de transport et les
checks coopératifs ne constituent pas une échéance temps réel dure.

Les enregistrements C restent extensibles à stride explicite en entrée. Les
sorties sont des `RgnArrivalLayoutResult` contigus initialisés ; la capacité
couvre tout le groupe. `RgnArrivalPlacementInfo.status` utilise `RGN_PATH_*` ;
les erreurs de transport restent dans le statut retourné. L’opération est
ajoutée à la table ABI 1.128. Java renvoie une liste immuable vide au refus,
sans conserver de callback natif ni recopier l’algorithme.

## Consommateur Studio

Le choix reste explicite, désactivé par défaut. Les omissions utilisent le
schéma partagé ; aucun défaut numérique n’est augmenté.

```json
"arrival_placement": {
  "enabled": true,
  "algorithm": "minimum_cost_perimeter"
}
```

La [transaction réactive](reactive_arrival_placement.md) fournit les observations,
admet les sous-régions et le scratch au quota de préparation, puis requête les
routes avec les services existants. Chaque projection doit rester dans les
régions originales ; la fabrique Motion commune applique la précision de waypoint
au contrôleur d’exécution. Les buts/rayons demandés restent conservés dans le
document, les snapshots et les rapports. Le codec, les contrôles, les rapports
et le rendu consomment le même catalogue de modes.

Les capacités restent celles du consommateur : Ground continu, repère fixe,
trajet simple, sans exécuteur d’action/modèle, formation, trafic ni réservations.
Les limites d’acteurs, de préparation, de requête et de mouvement restent choisies
par l’utilisateur. Les ports C/Java du service géométrique et d’affectation ne
qualifient pas à eux seuls une orchestration physique hôte ; cette parité reste
suivie sous ARCH-001.
