# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T15 : contrat de réparation et composition multi-agent

### Contexte et résultat attendu

U05 demande encore LPA*, D* Lite et D*, après les
[recherches statiques A*/Dijkstra qualifiées](docs/kernel.md#dijkstra).
SearchQuery.advance fractionne une recherche mais ne répare pas un monde modifié.
Le service courant invalide la requête sur changement de révision. Les providers
Ground/Volume, mouvements et séquences ont leurs propres identités et durées de
vie ; ils ne deviennent pas un graphe dynamique stable par une simple interface.

L'utilisateur réaffirme la priorité à un terrain rendant le multi-agent facile.
U02/U07/U18/U19 demandent que cette réparation reste un service de planning
composable : données communes partagées, état de session isolé, résultats et
ressources observables. Une coordination supérieure doit pouvoir demander,
comparer, annuler et faire admettre des propositions sans entrer dans le solveur,
ni transférer arbitrairement l'autorité physique. Aucun multi-agent déjà qualifié
n'est déduit des tests de deux requêtes intercalées de T14.

Réaliser les contrats P01–P12 explicitement approuvés : session LPA* bornée puis
raccord physique commun et composition haut niveau. LPA*, D* Lite et D* ne sont pas trois noms d'un même
algorithme. Leurs capacités et qualifications restent séparées. La session
de graphe et son raccord sont décrits dans docs/kernel.md ; T15 reste ouverte
pour le départ mobile, les limites numériques et les familles suivantes.

### Autorité et décisions de travail

- **D01 — Besoins et contrat approuvés.** Ne pas redemander si le produit
  doit être multi-agent ou offrir ces trois algorithmes : c'est demandé.
  P01–P08 ont reçu « Oui, implémente ce contrat ». Respecter ces limites et
  le cadre d'organisation déjà approuvé ; aucun nouveau
  module ou moteur, ancienne ABI/session/CBS ou faux réglage de builder.
- **D02 — Audit avant API.** Examiner SearchSpace/SearchQuery/SearchRegistry,
  les sources Ground/Volume et MovementSource, identités/actions, révisions,
  construction/destruction et préparation de séquences. Relever précisément ce
  qui est stable entre deux versions et ce qui ne l'est pas. Ne pas prétendre
  réparer des IDs régénérés sans correspondance explicite. Localiser les coûts
  de prédécesseurs/successeurs, filtres et revalidation physique. Sources à
  confronter : S66/S08 (famille LPA*), S67 (D*), S03 (validité hôte) et S18
  (ownership), sans compter deux travaux liés comme deux preuves indépendantes.
- **D03 — Mise à jour explicite, sans reconstruire en cachette.** Comparer
  deltas complets révisionnés, source fournissant les changements et remise à
  zéro explicite. Définir suppressions/ajouts/coûts, déplacement départ/but,
  changement de profil/mouvement et données absentes. Échec/refus conserve une
  signification observable ; ni plan périmé publié, ni rebuild/retry implicite
  sous un nouveau grant. Les sources algorithmiques établissent des hypothèses
  différentes : documenter les alternatives, ne pas les fusionner par slogan.
- **D04 — Préparer réellement le multi-agent.** Données monde/profils partagées,
  état de recherche/réparation possédé par demande/session, quotas individuels et
  amont partagé explicitement. Résultat exploitable indépendamment du solveur,
  avec provenance, actions/états complets et sens temporel explicite. La future
  coordination consomme ces faits, pas un accès mutable aux tables internes.
  L'exécution engagée garde une seule autorité par corps ; changer une session
  ne remplace pas une interruption physique observée. S18/S03/S01 ; S05 précise
  que l'évitement local réciproque a ses propres hypothèses et ne remplace pas
  la validité physique ou l'admission de mouvements arbitraires.
- **D05 — Sobriété et preuves.** Pas d'interface par helper, dispatcher global,
  copie du monde par agent ou choix présenté comme performant sans mesure.
  Chiffrer mémoire retenue/scratch, coûts de mise à jour/parents/file et vie des
  versions. Comparer à des recherches statiques depuis zéro sur les mêmes
  changements/résultats seulement lorsque pertinent. Garder FlameGraph pour un
  vrai workload, avec capture optée/bornée. Sources ressources S18/S72/S73 ;
  algorithmes S66/S67/S75, avec limites à expliciter par décision concrète.

### Sources et alternatives retenues pour l'analyse

S66 LPA* et S08 D* Lite relus : réutilisation d'informations et réparations,
mais même famille de travaux, sans les compter deux fois pour fabriquer une
validation indépendante. S67 Stentz décrit un autre algorithme D*, S75 une
référence de recherche statique, S03 la validité spécifique à l'intégration,
S18 les ressources et interfaces, S01 la séparation choix/steering/locomotion,
S05 ORCA les hypothèses d'évitement réciproque. Références dans
[le catalogue](docs/research/refoundation_sources.md). Chaque choix garde au
moins trois sources pertinentes indépendantes avec ses limites ; S76 complète
le tas, S77 les arrondis. Deux pages Boost ne comptent pas deux fois.

Alternatives comparées : session dédiée par famille contre
mécanismes communs limités, prédécesseurs calculés contre index conservé,
deltas complets contre remplacement explicite de source, invalidation totale
contre réparation effectivement possible. La réutilisation d'anciens résultats
et le partage de mémoire n'autorisent aucune révision ou validation inventée.

### Cinq catégories de qualification

1. **Réparation et coût** : hausses/baisses, ajout/suppression, obstacle découvert,
   séries de changements comparées à un oracle statique indépendant.
2. **Identités et mises à jour** : états/actions conservés ou retirés, départ/but,
   révisions/deltas incomplets, profils et capacités ; refus explicites.
3. **Ressources et vies** : état retenu borné, scratch/allocation/refus, chaque
   étape sous grant explicite, nettoyage sans chaîne de versions illimitée.
4. **Composition future multi-agent** : deux sessions intercalées sur données
   communes, profils différents, arrêt/replan sans contaminer l'autre demande.
   Déclarer si l'essai ne porte que sur le planning ; pas de fausse coordination.
5. **Raccord réel** : builders/package et providers effectivement supportés,
   résultat complet revalidé avant exécution ; statique conservé comme alternative
   explicite, pas un fallback caché présenté comme réparation.

La revue documentaire ne qualifie aucun algorithme. Les scopes ciblés sont
dans tools/test/DEVELOPMENT.md ; conserver les arbres,
SDK, licences et preuves bornées. Aucun test complet du produit par défaut.
Ne pas modifier le steering utilisateur ou Foxglove.

### Audit initial T15 — faits ayant motivé le contrat, pas garanties nouvelles

| Propriétaire à l'entrée de T15 | Disponible | Limite pour réparation / multi-agent |
| --- | --- | --- |
| `planning/search.h` | Source séparée de la query, révisions et erreurs explicites, budgets, copie complète | `expand` sortant seulement ; aucun prédécesseur, présence/suppression ou delta. La révision englobe aussi le problème/but. |
| `planning/ground_search.h` / `ground_space.cpp` | Vue sans copie de géométrie | État = index de polygone, action = index de corner ; pas de correspondance entre deux remeshes. |
| `planning/volume_search.h` / `volume_space.cpp` | Repère local et ancrages exacts, voisins calculés | 0/1 appartiennent aux ancrages du problème ; autres IDs = 2 + ID opaque de cellule. Pas un namespace stable après reconstruction. |
| `world/volume/sparse_volume.cpp` | Représentation immutable sparse, IDs bornés | L'ID dépend de l'index du descriptor parent ; ajouter une branche peut changer ces index. Une cellule similaire n'est pas une preuve d'identité. |
| `planning/movement/ground_source.cpp` | États canoniques et options partagés, arêtes implicites | Ordre des ancrages puis des samples = IDs ; action `(from*N+target)*C+option`. Changer N/C/ordre peut changer sa signification. |
| `planning/movement/volume_source.cpp` | Voisins triés et variantes distinctes, pas de matrice d'arêtes | Action = source×stride + ordinal des propositions retenues. Changer voisinage/horizons/variantes peut réaffecter l'ordinal. Stable seulement dans la vue déclarée. |
| `planning/movement/space.cpp` | Préparation/validation physique de chaque proposition ; refus transmis | Capture source/monde/révision de tentative ; interdit la réutilisation après changement. Un prédécesseur ne peut pas être validé comme un mouvement inversé. |
| `navigation/navigation.cpp` | Assemblage du chemin, contrôles des jonctions et résultat préparé | Plan d'une tentative : retire query/source après résultat. Ne pas y loger une session persistante ni recopier son assemblage dans un autre moteur. |
| `movement/movement_sequence.h` | Actions physiques complètes, versions et temps locaux begin/end | Aucun calendrier global, voisin mobile, réservation ou admission coordonnée. Une durée n'est pas un certificat multi-agent. |
| Catalogue/profils T13 | Tables/modèles immuables partageables ; choix par profil | Le partage ne rend pas les callbacks concurrents, et un autre profil peut changer le graphe réalisable. |
| WorkBudget / QuotaResource | Crédit cumulatif, refus latents, PMR bornée | Pas de reset/refund ; une session doit distinguer ses épisodes et les grants explicitement fournis. Les fautes latentes ne se remettent pas à zéro en cachette. |

À l'entrée de T15, aucun adaptateur automatique ne rendait ces sources
réparables. Les vues physiques natives documentées ci-dessous sont maintenant
disponibles sous une source canonique fixe ; elles ne rendent pas les remeshes
interchangeables. Le couple identité/révision ne prouve ni correspondance des IDs ni
exhaustivité des changements. Les vues inchangées peuvent rester partagées ;
les remeshes sans correspondance demandent un redémarrage explicite.

### Point de conception vérifié — cycles de coût nul

RGN autorise des coûts nuls. S66, section 2, suppose des coûts strictement
positifs ; S67 les suppose également. Garder un coût nul sans adaptation peut
laisser une composante localement cohérente après suppression de son seul accès.
L'expérience de développement reproduit ce défaut sur quatre sommets : le
LPA* scalaire garde coût 2 alors que l'oracle conclut absence de chemin.

Comparer une distance interne `(coût original, nombre de transitions)` donne
alors le résultat correct, sans epsilon, poids caché ou changement du coût
publié. Chaque arête ajoute une transition ; l'ordre est strictement croissant
même quand son coût est nul ou que l'addition double laisse le coût inchangé.
L'infini interne reste distinct d'un coût fini maximal. Dépassement de coût ou
de compteur = refus explicite. À coût scalaire égal, préférer moins de
transitions est la politique approuvée dans P07.
La priorité de frontière reste un départage après la clé algorithmique.

**Preuve disponible et limite.** Pilote indépendant du kernel : 64 graphes de
3 à 8 sommets, chacun suivi de 128 lots dirigés d'insertion/suppression/variation,
coûts 0/1/2/3, h=0. 8 256 comparaisons exactes à Bellman-Ford reconstruit depuis
zéro passent ; maximum observé 12 traitements de sommet dans un lot. Ce n'est
ni une preuve générale, ni une mesure de performance, ni une implémentation
native qualifiée. Heuristiques, arrondis extrêmes, présence des sommets et
callbacks/quotas restent à qualifier nativement après accord.
[Pilote, sorties et empreintes de l'audit](docs/evidence/incremental-design.zip) :
4 631 octets, aucune copie de SDK/binaire, aucun runtime écrit par ce lot.

Fondements de la proposition : S66 (invariants et hypothèse stricte), S67
(distances dynamiques et hypothèses), S75 (ordre/addition/zéro explicités dans
un contrat générique). Ils motivent l'analyse mais ne prouvent pas cette
adaptation précise de LPA*. Le raisonnement et l'expérience RGN sont identifiés
comme tels. S08 et S66 comptent ensemble comme une seule famille de sources.
Alternative refusée dans la recommandation : ajouter epsilon change l'objectif ;
interdire tous les coûts nuls réduirait les capacités existantes du produit.

### Contrat P01–P08 — approuvé pour implémentation

L'utilisateur répond explicitement à la revue : **« Oui, implémente ce contrat »**.
Réaliser P01–P08 sans redemander l'accord. Le contrat ci-dessous remplace le statut
de proposition ; les preuves de conception ne deviennent pas des tests natifs.

**P01 — Une capacité de graphe révisable, dans planning.** Ajouter un contrat
`RevisableSearchGraph` : vue immuable versionnée, présence d'un état, arêtes
entrantes/sortantes et borne entre deux états. Une arête expose explicitement
from/target/action/coût/priorité ; sens entrant ne signifie jamais inversion
de sa physique. Les mêmes états/actions et statuts de refus sont réutilisés.
La borne est finie/non négative/cohérente ; zéro est une borne mathématique
valide pour les modèles sans minorant plus informatif, jamais un remplacement
silencieux d'une borne fournie invalide. Appels sur le thread propriétaire.
Les sources statiques avancées restent valides dans leur contrat actuel.
Fondements S66/S67/S75 ; S03 pour validité physique. Alternative : forcer des
prédécesseurs et des garanties de stabilité sur toute source statique existante.

**P02 — Identités sémantiques, pas coordonnées rapprochées.** L'identité de vue
définit un domaine stable : même ID garde la même signification d'état/action
entre versions compatibles. Une suppression est une absence explicite, pas une
réutilisation d'ID. Un état dont position/vitesse/support/ressources change
reçoit un autre ID ; pas de hash tronqué, rapprochement avec tolérance ou
matching de polygones implicite. Repère, unités, profil physique, options de
génération et sémantique de borne incompatibles changent de domaine et exigent
un redémarrage. Le fournisseur promet les correspondances ; une égalité de
révision n'en est pas la preuve. Fondements S18/S03/S75 et exigences U03/U21.

**P03 — Lot de changements complet, immuable et partageable.** Construire un
lot possédé sous quotas, `from → to`, contenant tous les états dont présence
ou arêtes incidentes ont changé, y compris les deux endpoints d'une arête
supprimée. Il ne contient pas une copie du graphe. Une même donnée de changement
peut servir à plusieurs sessions : liste O(K) partagée, référence/cursor O(1)
par session, sans O(A×K) copies pour A agents. Aucun historique parent illimité.
Le propriétaire produit la liste complète ; le kernel vérifie versions,
identités et données accessibles mais ne peut pas prouver une omission sans
relire tout le graphe. Un fournisseur incapable de livrer ce lot doit annoncer
la nécessité d'une nouvelle recherche, pas prétendre réparer. Fondements
S66/S67/S18 ; versions et publication S70 (complément, pas preuve du graphe).
`from` doit égaler la vue acceptée, `to` la nouvelle ; même domaine, version
avancée sans wrap ni saut de changements omis. Une requête effective reçoit
aussi une révision composite explicite incluant graphe/ancrages/profil ; pas
d'identifiant fabriqué par hash. Un lot coalescé peut couvrir plusieurs versions
si ses changements restent complets. Le changement de départ sur le même graphe
restera un cas de requête distinct, accepté seulement par une stratégie capable.

**P04 — Une session possédée, un registre de famille.** Introduire la famille
`IncrementalSearchRegistry` / `IncrementalSearchSession` dans planning, sans
module ou orchestrateur supplémentaire. Première stratégie réellement livrée :
LPA*, départ/but fixes. D* Lite et D* viendront comme stratégies distinctes,
seulement après implémentation ; aucun alias ou réglage factice. Leurs différences
de déplacement du départ/but seront déclarées et testées. La session possède
g/rhs, parents et file ; les vues communes et changements sont des owners
immutables partagés. Aucun état d'agent dans le registre ou le monde. S66/S67/S18,
S08 précise D* Lite sans compter comme une quatrième preuve indépendante.
Alternative : transformer NavigationPlan, propriétaire d'une seule tentative,
en cache persistant ou ajouter une branche par algorithme dans navigation.

**P05 — Épisodes et refus explicites.** Création puis advance sous un grant
fourni par l'appelant. Après found/noPath seulement, update lie une nouvelle
vue/lot/requête et un nouveau grant explicite. Un lot ne renouvelle jamais le
travail de l'exécution physique. Mise à jour pendant une réparation = busy ;
pas de queue cachée. Changement d'ancrage non supporté = requiresRestart avant
mutation ; une reprise identique n'achète pas de nouveaux crédits. Annulation
et échec d'un calcul rendent la session terminale, sans retry automatique.
Prévalidation/staging refusés : ancien stockage conservé, travail déjà consommé
non remboursé ; l'ancien chemin ne redevient pas valide dans le nouveau monde.
Après acceptation, l'ancien résultat cesse d'être publiable ; une faute pendant
la réparation donne un échec terminal, pas une prétendue restauration de V1.
Résultat : provenance graphe/requête/épisode, coût et copie complète, sans accès
mutable aux tables. S18/S03/S70 pour propriété/validité/groupes ; algorithmes S66/S67.

**P06 — Mémoire de session bornée sans tas de versions périmées.** Préférer un
tas indexé : au plus une entrée par état incohérent, ajustement/retrait O(log N),
table de positions incluse dans la résidence. Bornes publiques distinctes sur
états, file, octets retenus, scratch et taille du lot. Les scratchs/stagings
sont possédés séparément, pour qu'un refus préalable ne réinitialise pas les
fautes latentes d'un ancien propriétaire. Mesurer contrôle, transitoires,
table/file et owners partagés ; un amont borné couvre plusieurs sessions et
versions. Avec N états retenus, Q entrées et D scratch : O(N+Q+D) par session,
plus géométrie/profils/lots partagés ; pas de promesse O(1) par agent. Les coûts
entrants/sortants/physique/allocateurs s'ajoutent. S66/S67/S18 pour file/ownership,
S75 pour index et opérations de graphe. Alternative : tas lazy à entrées cumulées,
qui exigerait ses propres limites et compactages explicitement budgétés.

**P07 — Coûts nuls conservés, adaptation à qualifier.** Adopter le couple
coût/nombre de transitions décrit ci-dessus, interne à la stratégie. Les prix
d'arcs restent inchangés, sans epsilon ; D08 remplace l'ancienne accumulation
arrondie par la somme exacte et précise l'arrondi des rapports. Borne cohérente et stabilité des estimations
sous le même domaine ; vérifier les arêtes rencontrées et documenter ce qui
reste une garantie du fournisseur. Les gains du papier LPA* ne sont pas
transposés automatiquement à cette adaptation. Avant qualification : preuve
des invariants utilisés, oracle indépendant, cycles nuls déconnectés puis
reconnectés, arrondis/overflow et bornes non nulles. S66/S67/S75 + expérience RGN.

**P08 — Pipeline réellement raccordé.** Préparer un chemin réparé par le même
assemblage/validateur de mouvements que NavigationPlan, à factoriser sans le
copier. Une réparation ne publie pas une autorité et ne revalide pas un monde
par sa seule provenance. Pour Ground/Volume, commencer avec des graphes
canoniques stables et changements effectivement décrits ; le native fournit
les adaptateurs, l'hôte ne réécrit pas LPA* ni la génération de navigation.
Ne pas exposer d'option de builder sans raccord fonctionnel. Remesh/ordinal
sans correspondance = requiresRestart, jamais réaffectation des anciennes
valeurs. Qualifier recherche puis préparation/exécution réelles sur les deux
domaines supportés ; annoncer les limites exactes de ces adaptateurs. La future
coordination consomme faits/actions et temps locaux ; calendrier global,
évitement, réservations et admission multi-agent restent leurs propres contrats.
S01/S03/S18 pour pipeline/validité/ownership ; S05 pour les limites d'ORCA.

### Forme C++ approuvée — session de graphe disponible

```cpp
// Aperçu des types publics de search_graph.h / incremental_search.h.
struct SearchArc { SearchState from, target; SearchAction action; double cost; int priority; };
enum class SearchAdjacency { outgoing, incoming };
// RevisableSearchGraph : revision(), presence(state, context),
// arcs(state, direction, sink, context), estimate(from, to, context),
// exhaustionStatus(). Les refus utilisent SearchSourceStatus.
// Le constructeur de lots possède/copie/valide leurs entrées une seule fois
// sous quotas ; session et vue gardent leurs owners, pas des spans temporaires.

auto created = incrementalRegistry.create(
    searchAlgorithms::lpaStar, graphV1, requestV1,
    limits.incremental, initialWork, memory);
if (!created.session) return host.report(created.status);
auto report = created.session->advance(expansionsPerSlice);
// À poursuivre uniquement pendant inProgress, sous le même initialWork.
// found/noPath : copie/résultat avant toute décision d'exécution.

auto next = created.session->update(graphV2, completeChangeSet, requestV2, repairWork);
if (!next.accepted()) return host.report(next.problem); // pas de fallback caché
report = created.session->advance(expansionsPerSlice);
// Le chemin réparé reste une proposition : préparation commune du corps,
// jonctions et monde courant, puis une seule autorité physique par corps.
```

LPA* refuse un départ/but changé avec requiresRestart ; la forme de requête
permettra de déclarer les capacités réelles des autres stratégies, sans les
enregistrer avant leur réalisation. Une vue possède ses données requises ;
le partage standard ne rend pas les callbacks thread-safe. Les ressources amont
et données hôtes avancées doivent rester vivantes selon leur contrat explicite.

### Qualification courante et limites

P01–P08 sont désormais approuvés. Les réaliser dans leurs propriétaires, sans
nouveau moteur ni option factice. L'utilisateur demande aussi une vérification
attentive des sources de bonnes pratiques ; relecture des hypothèses, conteneurs
et durées de vie avant les choix d'implémentation.
Les cinq catégories ci-dessus restent la cible, enrichies du contre-exemple
scalaire, partage des lots, échec avant/après acceptation et raccord réel.
La [session native](docs/kernel.md#lpa-session) possède ses oracles et limites
numériques. Les [vues physiques natives](docs/kernel.md#movement-graph) réutilisent
désormais les vrais providers Ground/Volume : blocage/réouverture sous grants
explicites, comparaison Dijkstra fraîche, assemblage commun et arrivée du corps
appliquée/observée. Quinze tests ciblés par OS, cinq catégories instrumentées
Linux et consommateurs installés passent ; la garde finale des entrées invalides
rejoue validity et les consommateurs. Les limites de remesh, de composition
haut niveau et de changements pendant l'action restent ouvertes, ainsi que
la famille incrémentale complète et le multi-agent.

### Décisions de réalisation conservées pour la suite

N records par indexes stables ; tas indexé avec au plus Q≤N entrées. Un
changement de clé répare immédiatement ses positions (S66/S67/S75/S76).
Les lots partagent leurs K IDs ; owner/cursor O(1) par session. Tables/file
O(N+Q), scratch d'adjacences distinct, sans cache inverse par agent. Les records
retirés restent comptés dans le plafond de session. Réallocations/rehash peuvent
coûter O(N), hors coûts des sources/allocateurs ; ne pas promettre O(1) CPU.
Arêtes collectées avant contrôles des voisins : pas de callback imbriqué.
Alternative : cache entrant par agent ou tas lazy, plus de résidence et des
compactages à budgéter ; non retenus. Les coûts sont commentés sur place.

Propriété S18/S73/S74 : staging séparé, refus conserve les données anciennes,
aucun refund ; une acceptation ne restaure jamais une ancienne validité physique.
La libération du dernier snapshot hôte se fait après cohérence des métadonnées,
encore sous garde de réentrance, puis contrôle des fautes latentes. Une annulation
de destructeur ne peut être effacée par l'initialisation du nouvel épisode.
Réutiliser les mécanismes PMR existants, pas un framework de transactions.

Numérique S66/S67/S75/S77 : l'argument du couple positif/cohérence demande une
addition compatible avec l'ordre. D08 établit le
[domaine exact commun](docs/kernel.md#additive-cost) pour les algorithmes et la
préparation. Les anciens témoins et gardes d'accumulation arrondie restent dans
les preuves historiques, pas dans le code courant. Les oracles flottants testent
désormais coût exact de la chaîne et transitions, sans confondre égalité des
rapports doubles et égalité exacte. Aucune preuve universelle du produit déduite.

### Raccord haut niveau — P09–P12 approuvés le 5 novembre

**Autorité.** L'utilisateur choisit « Session conservant planning + autorité
existante ». Cet accord autorise P09–P12, y compris propriété des inputs natifs
et configuration des quotas supplémentaires. Il délègue ensuite les décisions
d'architecture dans le périmètre convenu : les documenter et les sourcer
rigoureusement, sans validation répétée. L'implémentation reste à qualifier.
L'audit relève deux mondes de rôles différents : snapshots stables nécessaires
aux réparations, et requêtes/observations actuelles nécessaires à l'exécution.
Une unique instance hôte mutable ne peut fournir rétroactivement V1 après sa
mutation en V2. MovementSearchGraph possède ses source/world, mais les inputs
mesh/Volume/sampler/PMR/programmes de ces objets conservent leurs emprunts.

**P09 — Une composition dans NavigationBuilder.** Réaliser buildSession à côté
du build d'une tentative ; surcharge search prenant le registre incrémental
réel, même configuration résolue et mêmes générateurs Ground/Volume. Le produit
NavigationSession conserve la session de planning et prépare son résultat par
path_preparation, sans nouveau moteur ni copie des algorithmes. La stratégie
choisie doit appartenir au registre fourni, sans fallback ou alias D*.
Les IDs de source canonique/graphe/requête sont fournis explicitement : ni hash
fabriqué ni réaffectation après remesh. Ancrages fixes dans la première tranche.
Alternative : laisser le consommateur reconstruire générations/IDs/phases ;
écartée pour U19. S18/S03/S21 pour composition/propriété/validité ; les capacités
de réparation restent celles de S66/S67/S75 et de l'adaptation qualifiée RGN.

**P10 — Propriété des inputs et deux rôles du monde.** Réaliser des surcharges
possédées shared_ptr pour monde courant, snapshot de planning et inputs natifs
retenus (Ground mesh/sampler, Volume). Le builder reste une configuration
empruntée jusqu'au build ; la session conserve les owners nécessaires, pas le
builder ou le registre. Le générateur copie les variantes/options utiles une
seule fois et partage les modèles/canoniques ; aucun monde copié par agent.
Mesh, sampler et politique de génération restent fixes sous la même source.
Chaque update reçoit le nouveau snapshot immuable, le lot complet et les
révisions/grants explicites. Une vue qui partage un hôte mutable déjà modifié
reste stale ; ne pas affaiblir ce refus. Les callbacks de programmes avancés,
l'amont PMR et le grant de l'épisode conservent leurs durées de vie explicites ;
un shared_ptr ne prouve pas leur propriété transitive. Les anciens emprunts de
NavigationPlan restent valides, sans les présenter comme des owners.
Alternatives : clone polymorphe implicite impossible en général ; doubles
géométries par session coûteuses ; emprunts partout plus faciles à mal composer.
S18/S73/S74 ; validité physique S03. Aucun partage ne rend les callbacks concurrents.

**P11 — Une autorité existante, admission explicite.** L'accord retient que la
NavigationSession conserve au plus un MovementExecution existant en place.
Elle expose ses propositions/reçus/interruption en délégation, avec rapports
de planning et d'exécution distincts ; aucun nouveau contrôleur. Après found,
préparation physique commune dans le monde courant de même révision vérifiée,
puis création explicite de l'autorité avec son identité et son grant propres.
La première commande begin doit toujours être admise par l'hôte sur son état
observé exact. Une réparation ne renouvelle pas l'exécution et ne remplace pas
une action engagée. Un résultat nouveau peut être calculé, mais ne peut être
engagé tant que l'autorité précédente ou un reçu inconnu n'est pas résolu et
que le corps n'a pas l'état initial requis. Déplacement du départ LPA* = restart
explicite ; ce raccord ne le transforme pas en D* Lite.
Annuler le planning et demander l'interruption restent deux actes explicites.
Destruction/annulation ne sont jamais une preuve de freinage ou de libération
du corps ; l'hôte doit conserver et conduire l'autorité jusqu'au résultat observé.
Alternative écartée par l'accord : session exclusivement planning, transfert explicite
du plan/owners vers une autorité extérieure. Plus découplée pour la coordination,
mais nécessite de définir aussi le propriétaire complet du transfert et expose
plus de montage à l'hôte. S01/S03/S55 et ownership S18 ; ROS n'est compté qu'une
fois. L'accord de propriété ne dispense pas de vérifier l'autorité observée.

**P12 — Quotas dans la configuration existante.** Réutiliser les trois limites
SearchLimits communes pour états/file/octets retenus. Ajouter une section typée
optionnelle pour maximumScratchBytes et maximumChangedStates incrémentaux,
résolue par les mêmes couches commun/profil/requête, autorisations et provenance.
Absente pour une session incrémentale = configuration manquante, jamais défaut
ou conversion cachée. Pas de second configurateur ou de plafonds contradictoires.
Chaque opération utilise le grant explicite de son propriétaire ; mémoire du
graphe/inputs/profils, workspace du solveur, chemin, préparation et autorité sont
rapportés séparément. Alternatives : paramètres hors profil ou duplication des
cinq quotas complets ; rejetées pour cohérence U04 et absence d'ambiguïté.
S18/S70/S73 pour interfaces/validation/vies ; ni quota automatique ni temps réel
dur déduits des sources. Aucun nouveau budget implicite de physique hôte.

**D06 — Première unité P12 : résolution des deux ressources supplémentaires.**
Ajouter NavigationIncrementalResources (octets scratch, nombre d'états modifiés)
en section optionnelle, sans doublonner SearchLimits. Absence dans les settings
= pas de configuration incrémentale ; absence d'override = héritage, présence
avec zéro = quota zéro explicite. Comme les autres sections, remplacement atomique
et permission de requête distincte, provenance optionnelle absente si aucune
couche ne fournit la section. Une base peut restreindre, jamais élargir cette
permission. Pas d'opérateur de suppression ou de double optional : l'absence
d'override a déjà un sens, et retirer des données ne sélectionne pas une stratégie.
Les trois quotas SearchLimits et les deux ressources seront raccordés au solveur
par buildSession ; ajouter les données ne livre pas encore ce service.
Coût supplémentaire constant en temps/stockage, sans allocation dynamique de la
section ; résolution globale inchangée O(K) pour la clé, hors mouvements.
Alternatives rejetées : cinq quotas dupliqués, sentinelle zéro = défaut, paramètres
hors profils. Sources relues : S18 I.4/I.5 (contrat typé), S70 (groupes atomiques,
validation et vies), S79 (présence distincte de valeur par défaut). Trois origines
indépendantes ; Protobuf/ROS ne sont pas intégrés, leurs formats et politiques de
merge ne sont pas importés. Qualification ciblée définie avant codage dans
tools/test/DEVELOPMENT.md : résolution, permissions et snapshots, avec régressions
directes du résolveur, profils, sélection statique et package.

Usage du raccord (détails publics et limites dans docs/kernel.md) :

**D07 — Réalisation du propriétaire haut niveau.** Conserver une session de
solveur et un seul MovementExecution en place ; exposer séparément rapports de
planning et d'exécution. Admission explicite uniquement avec un résultat préparé
de la révision courante, une identité d'exécution et son grant distinct. Refuser
le remplacement tant qu'un reçu est en attente, que l'autorité est owned/unknown
ou que l'ancien exécuteur n'est pas terminal. Annuler le planning ne touche pas
l'exécution ; demande d'interruption et reçus restent délégués même après refus
ou annulation du planning. Aucun reset implicite du départ ni réemploi immédiat
d'identité d'exécution. Ces restrictions rendent l'admission observable plutôt
que de laisser la destruction de l'ancien propriétaire masquer ses effets.
Alternatives : second contrôleur ou remplacement sur found ; rejetées car elles
dupliquent l'autorité ou perdent les effets physiques. S01/S03/S55, propriété S18.

Les surcharges possédées du builder pincent aussi leurs dépendances pour un
plan statique. La source générée retenue par une session est un alias standard
d'un propriétaire contenant mesh/sampler ou Volume et source, détruits dans cet
ordre inverse. Pas de forwarding polymorphe, clone du monde ou graphe inverse.
Les variantes/durées sont copiées une fois par les générateurs existants ; les
inputs communs restent partagés. Les emprunts PMR/programmes/grants sont explicites.
Refuser un shared_ptr non nul dont le groupe propriétaire est vide ; cela ne
prouve pas la propriété transitive d'un alias ou d'un callback. S18/S73/S74.

buildSession reçoit les trois révisions source/graphe/requête explicitement ;
update reçoit snapshot, lot complet et nouvelle requête. Les ancrages natifs et
la source restent fixes. Les cinq limites proviennent uniquement de la config
résolue. Préparation commune après found dans le monde courant de même révision ;
un refus de préparation ne rend pas le monde valide, mais une réparation explicite
ultérieure peut rester possible si le solveur est encore found/noPath.
Pas de hash d'identité ni de mapping inventé. S66/S03/S18, comparaison statique S75.
Les tests précèdent toute revendication de livraison du raccord.

```text
NavigationBuilder : corps + monde courant possédé + snapshot V1
  + configuration résolue + registre incrémental + inputs Ground/Volume possédés
  → buildSession(ancrages, identités explicites, grant initial, PMR)
session.advance : même grant → found/noPath/refus
session.update(snapshot V2, lot complet, révisions, grant réparation)
session.advance → chemin réparé → préparation physique commune
admission explicite sous grant exécution → MovementExecution existant
propose → application/reçu hôte → acknowledge → arrivée ou arrêt observé
```

**Qualification du raccord.** Génération/réparation Ground et Volume ; profils et
choix de stratégie ; ownership/quotas/refus ; révisions avant admission et pendant
action/reçu inconnu ; deux sessions sur inputs communs sans coordination prétendue.
Les [cinq catégories de frontières](docs/kernel.md#snapshot-authority) passent
désormais sur Windows/Linux et sous ASan/UBSan Linux : admission périmée,
interruption, reçus, isolation et vies. Elles caractérisent le socle existant,
pas le propriétaire haut niveau. Celui-ci a maintenant sa
[preuve ciblée propre](docs/kernel.md#navigation-session) : cinq catégories,
dix-sept CTests par OS, dix catégories instrumentées et deux consommateurs installés.

### Décision D08 applicable à la suite

**D08 — Domaine additif commun avant D* Lite.** Le témoin Python/Fraction conservé
dans [la preuve du domaine](docs/evidence/additive-cost.zip) montre un renversement strict
d'ordre de deux suffixes selon le préfixe : quatre demi-ULP sont plus chers
qu'une ULP depuis zéro, mais deviennent moins chers après 1 avec l'accumulation
arrondie à chaque étape. Une unique distance scalaire vers le but ne représente
donc pas cette métrique. Ce problème est structurel, pas un cas à corriger par
une autre garde de terminaison ou un budget supérieur.

Retenir la somme EXACTE des valeurs binary64 non négatives fournies par les
arcs ; arrondir une seule fois les valeurs publiques/prefixes, au plus proche
avec départage pair. Le domaine de sortie reste fini : somme exacte supérieure
au plus grand double fini = numericRange explicite. Pas de quantum, epsilon,
poids changé ou restriction aux entiers. Cette décision technique déléguée
remplace l'ancien choix d'accumulation arrondie en sens départ→but ; des chemins
différant seulement sous ces arrondis peuvent changer. Coûts de phases/chemins
et recherches doivent utiliser la même arithmétique, pas deux engines métriques.
Le temps physique d'exécution conserve son contrat chronologique distinct.

Représentation privée : significande entier normalisé + exposant ; cas usuel
64 bits en place, extension immuable partagée sous la PMR de son propriétaire
seulement si nécessaire. Aucune chaîne de préfixes ou copie de monde. Compter
la mémoire étendue dans les quotas existants et documenter le scratch de taille
structurelle fixe. Supprimer les gardes/scans imposés uniquement par la métrique
arrondie, une fois les mêmes contrats validés. Mesurer les nouveaux contrôles et
coûts ; ne pas prétendre à un gain de mémoire par rapport à un simple double.

Alternatives : long double/Kahan déplacent ou réduisent l'erreur sans fournir
l'associativité exacte ; quantification impose un nouveau choix utilisateur et
perd des valeurs ; accumulateur maximal dans chaque label gaspille la résidence ;
conserver deux métriques masquerait des divergences entre stratégies. Fondements
indépendants relus : S77 (arrondis/non-associativité), S75 (monoïde/ordre), S80
(sommation exacte puis arrondi), S81 (adaptation du coût de précision). Le code
RGN est original, pas une reprise de ces bibliothèques/implémentations. Les
performances de ces travaux ne sont pas celles de RGN. Oracle distinct bitset/
Bellman-Ford et témoin Fraction ; périmètre ciblé avant codage dans DEVELOPMENT.md.

Contexte, qualification, compromis mémoire/CPU et retrait des gardes sont maintenant
dans [docs/kernel.md](docs/kernel.md#additive-cost). Cette base est disponible ;
ne pas reprendre son implémentation ou sa campagne pour différer le départ mobile.

### Prochaine action

**Priorité — poursuivre la famille incrémentale avec départ mobile.** P09–P12
est désormais [réalisé et qualifié dans son périmètre natif](docs/kernel.md#navigation-session).
La session conserve planning et unique exécuteur existant ; annulation et grant
de planning sont retirables sans effacer une autorité engagée. Ne pas recréer
ce raccord ou ouvrir une nouvelle revue d'architecture.

La prochaine unité T15 doit préciser puis réaliser D* Lite, distinct de D*,
dans le registre et les propriétaires existants. Relire S08 (D* Lite), S67
(D* original) et S75 (contrat statique de comparaison), avec S66 pour la parenté
LPA* ; S08/S66 ne constituent pas deux validations indépendantes. Documenter
le traitement réel d'un départ mobile : sélection d'un autre ID canonique,
état physique complet, révisions, clé/km, mémoire et grants. Distinguer un départ
qui rejoint un état canonique existant d'un nouvel ancrage arbitraire imposant
de nouvelles données. Ne pas déplacer l'état d'un ID sous une ancienne source
pour donner l'apparence d'une réparation. Pas d'alias LPA*/D* Lite/D*.

Utiliser D08 pour les distances, clés et km de D* Lite, sans restaurer les scans
ou l'ancienne accumulation arrondie. Confronter cycles nuls, bornes et départ
mobile à S77/S75 et aux hypothèses S08/S66. Le suffixe exact reste indépendant
du préfixe ; les rapports doubles servent à inspecter, pas à comparer les labels.
Définir hypothèses/refus et assertions avant codage, avec oracle
statique, trois à cinq catégories et seulement leurs régressions directes.
La coordination future consomme des données inspectables, jamais les tables
internes du solveur ou une autorité engagée remplacée silencieusement.

Conserver le profil réel borné du raccord comme référence, sans prétexter une
optimisation périphérique pour différer l'algorithme demandé. D* Lite/D*, remesh,
navigation dynamique Studio et garanties numériques générales restent ouverts
dans leurs périmètres propres. Les décisions sont déléguées, expliquées et
fortement sourcées ; pas de validation répétée. Documenter les unités dans docs/,
commit/push ; T15 et l'objectif global restent actifs.
