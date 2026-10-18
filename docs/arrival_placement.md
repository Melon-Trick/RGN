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
trajet simple, sans exécuteur d’action/modèle, formation ni trafic.
Le placement au démarrage peut précéder les réservations explicitement activées :
le propriétaire de groupe prépare les places, puis le service de réservations
prévoit et admet ces contrôleurs avant tout mouvement. Il conserve les marges,
fenêtres de départ, stratégies et quotas choisis ; aucun mode CBS n’est activé
implicitement. Le catalogue conserve la place et sa précision dans ses requêtes
privées ; chaque alternative repasse par le confinement natif de cette région.
Un refus d’horaire arrête le démarrage sans mouvement.
Les permissions `allow_rested_retarget` et `allow_stationary_guidance` restent
incompatibles avec les réservations : remplacer un contrôleur en cours demanderait
une transaction distincte couvrant aussi ses horaires. Le recalage déjà autorisé
par les réservations reste distinct : les membres arrivés gardent leur position,
les autres sont préparés dans leurs régions actives et tous les horaires repassent
par la publication native du groupe.
Les limites d’acteurs, de préparation, de requête et de mouvement restent choisies
par l’utilisateur. Les ports C/Java du service géométrique et d’affectation ne
qualifient pas à eux seuls une orchestration physique hôte ; cette parité reste
suivie sous ARCH-001.

## Fin de cohorte au repos

Le contrat natif `proposeNavigationRestedArrivals`, son port C
`rgn_navigation_rested_arrivals_propose` et Java `RGN.proposeRestedArrivals`
transforment un snapshot complet en propositions géométriques. Ils sont distincts
des stratégies de placement : aucun packing, détour ou déplacement de voisin
n'est calculé. Le propriétaire fournit tous les membres de la requête couplée,
y compris ceux déjà terminés, les régions originales et la précision d'exécution.

Chaque membre doit être exactement au repos, dans sa région originale. Pour
chaque membre en attente, la boule d'exécution entière, centrée sur sa position
observée avec sa tolérance inchangée, doit tenir dans cette région. Un membre déjà
terminé doit seulement avoir sa position dans sa région ; on ne lui impose pas
une nouvelle enveloppe. La vérification est tridimensionnelle en double précision,
sans epsilon supplémentaire. Une cohorte partiellement éligible est refusée :
figer un membre trop tôt peut gêner ceux encore en transit.

Le grant `allowRetarget` est une décision explicite du propriétaire pour remplacer
un endpoint **généré**. La proximité seule ne donne aucune autorité ; un trajet
ou une action obligatoire doit rester refusé par son propriétaire. Le contrat
ne modifie pas la consommation ordonnée des routes ordinaires. Il n'autorise
aucun déplacement d'un autre agent et ne déclare aucun événement d'arrivée.

Les observations sont lues une seule fois dans un buffer PMR admis. Le quota
obligatoire `maximumParticipants`, le ledger et le contrôle d'exécution sont
fournis par le propriétaire. Le scratch est chargé aux deux ledgers s'ils sont
distincts. Temps O(n), stockage O(n), hors coûts des callbacks/allocateurs ; le
commentaire local détaille la réservation unique et les coûts de destruction.
Les callbacks et ledgers sont empruntés pour l'appel, immuables et vivants jusqu'au
retour. Après la dernière vérification coopérative, seuls les indices en attente
sont écrits ; aucun refus ne publie de préfixe. Java rend une map immutable des
indices concernés. Aucun stockage natif n'est retenu. La métrique de pic inclut
les charges préexistantes du ledger, pas les buffers de transport ni le RSS.

Le propriétaire doit encore vérifier les révisions et le snapshot, préparer les
plans sous budget, certifier support, dynamique et séparation, puis installer
atomiquement le groupe et exécuter un véritable pas du contrôleur. La réussite
géométrique n'est pas une preuve de fin physique ni de progrès universel. Cette
orchestration dépend du propriétaire : les trois compositions diagnostiques ne
constituent pas une qualification GUI.

Studio propose une autorisation séparée, `arrival_placement.allow_rested_retarget`,
désactivée par défaut et valide uniquement avec le placement initial activé.
Elle utilise le contrat privé `IRestedArrivalRetarget` dans
`coordination/arrival` ; la composition Runner le sélectionne et l'appelle hors
publication asynchrone d'intentions, après réussite de la transaction de placement
initial. Ses contrôles de capacité de scène sont une précondition du propriétaire ;
ils ne deviennent pas un second dispatch. Toute révision exige de reconstruire
cette scène préparée. Les scènes anciennes n'accordent jamais
cette permission implicitement. La configuration publique conserve les régions,
les vitesses et la précision d'exécution ; aucun défaut numérique n'est augmenté.

Le propriétaire capture les routes et les contraintes partagées une fois. Il
vérifie la capacité Ground fixe, trajet simple sans actions, modèles, réservations,
trafic, programme obligatoire ni politique de requête personnalisée. Lorsque tous
les membres sont dans leurs régions, une prévision de freinage native partage le
quota de pas de prévision du groupe. Elle conserve uniquement l'état terminal,
en utilisant le même kernel que les plannings complets : aucune nouvelle physique
ni table de pas n'est recopiée dans Studio. Les échéances, annulations et ledgers
distincts du groupe et de l'agent restent actifs. La prévision ne certifie pas la
séparation entre agents ; les vrais pas suivants passent par l'admission physique
habituelle. Le repos exact réel reste obligatoire avant toute proposition.

Les plans individuels sont construits à la position observée et validés sous le
quota utilisateur de préparation. Le ledger charge staging, identifiants copiés
et construction native ; les alias de supports préexistants, métadonnées
allocateur et RSS ne sont pas un plafond mémoire total. La capture initiale coûte
O(n+P), pour n emplacements d'acteurs inspectés (y compris les désactivés) et
P points des routes capturées ; les contrôles suivants coûtent O(n)
sans rescanner les P points. Pour p remplacements, la publication coûte O(p)
échanges non levants, après vérification finale des révisions, stamps, sources,
contrôles et observations. Le retrait des anciens contrôleurs/prévisualisations
intervient ensuite. L'alias qui possède le support conserve encore le plan source
et sa courbe ; ce payload préexistant reste retenu jusqu'au dernier alias et n'est
pas compté comme une nouvelle construction. Une extraction indépendante de
l'ownership du support reste à qualifier sous ARCH-001/PUB-001. Les commentaires du code détaillent les coûts propres aux
oracles, copies, prévisions et allocations.

Un refus ne publie aucun préfixe et restaure uniquement les demandes de freinage
encore possédées sur les mêmes plans. Les voisins déjà garés restent immobiles.
Les nouveaux plans sont ponctuels : ils peuvent ne pas posséder de courbe ajustée ;
le contrôleur discret natif doit encore exécuter un vrai pas pour constater leur
fin. Aucun bit d'arrivée ni position n'est forcé par cette transaction. Le rapport
conserve la route de requête originale à titre diagnostique, expose la nouvelle
sous-région et `rested_retargeted`, ainsi que l'état de transaction `rested_retarget`.
L'absence de mouvement ne prouve pas un progrès universel ; les alertes et verdicts
historiques restent inchangés. L'orchestration physique C/Java et les hôtes externes
restent distincts de la proposition géométrique publique.
