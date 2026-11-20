# Contrats de navigation approuvés — T05

Le 3 novembre 2026, l’utilisateur valide la proposition D01–D08 : « oui implemente
ce socle », avec une exigence supplémentaire : « à la fin on ait un projet assez
unifié ». Les parcours retenus sont marche/saut/dash entre plateformes et vol
avec obstacles 3D. La sélection des domaines ne crée pas deux moteurs.

Les décisions ci-dessous sont approuvées au niveau de leurs contrats ; leurs
implémentations physiques et performances produit restent à qualifier.
La [réalisation actuelle du kernel](kernel.md) porte géométrie, A* et Ground ;
les noms ne figent pas encore une ABI C/Java.

## Rappel du brainstorm — déclarations et builders

Le 4 novembre, l'utilisateur réaffirme le périmètre global du brainstorm et valide
« données + requêtes hôte ». Les builders C++ haut niveau décrivent corps,
géométrie/capacités, mouvements et choix des services ; RGN interprète et compose.
Les [exigences U19–U22](../cahier_des_charges.md) complètent et précisent D02/D06 :
un modèle programmé est une extension avancée, pas une implémentation exigée de
l'utilisateur pour chaque dash. Walk/jump/dash/vol ne sont pas des catégories
codées en dur du kernel. Studio doit devenir un consommateur de déclarations,
les primitives et services restant génériques. Les factories publiques nommées
du prototype sont [retirées par le premier builder déclaratif](kernel.md#declarative-movement).
La [préparation multi-phase](kernel.md#movement-phases) puis son
[autorité d'exécution commune](kernel.md#sequence-authority) sont qualifiées dans
leurs périmètres. Le [premier builder de navigation](kernel.md#navigation-composition)
compose les services existants jusqu'à l'autorité native ; les familles restantes
ne sont pas encore une surface haut niveau complète.

Recherche statique/incrémentale : Dijkstra, A*, LPA*, D* Lite et D* figurent
explicitement dans la cible. Une stratégie conserve ses hypothèses de coûts,
heuristiques, prédécesseurs, mises à jour et mémoire ; une requête A* fractionnée
n'est pas une réparation incrémentale. Les builders ne doivent pas afficher un
service non implémenté comme disponible ni sélectionner silencieusement un autre.
Exigence U05 précisée ; références S65/S66/S08/S67 et formulation d'état S40.
LPA* et D* Lite sont liés, pas deux validations indépendantes d'une implémentation.

Les mêmes services doivent fonctionner en 2D, 2,5D et 3D. Plans, surfaces avec
relief/niveaux et volumes libres déclarent repère et contraintes, sans confondre
dimension, topologie et locomotion. Les conversions et transitions de domaine
doivent être explicites. Exigence U21 ; séparation S03/S21/S36. Ces exigences
ne certifient aucun provider ou algorithme encore absent.

## Unité du produit

Partager géométrie, ressources, recherche et résultats ; les providers Ground et
Volume portent leurs différences de représentation et de physique. Navigation
compose ces services, Studio et les futurs bindings les consomment. Ne pas
multiplier les copies de types, budgets, solveurs ou pipelines par domaine.
Préférer les mécanismes standard et des propriétaires cohésifs à un framework
pour chaque étape. Cette précision applique l’accord utilisateur et les frontières
T02 ; fondements : S18/S21/S03, sans uniformiser des sémantiques incompatibles.

### Contexte et périmètre

Lors de l'accord T05, le [build](build.md) et le [shell Studio](studio.md) étaient
réalisés, avant la géométrie, A* et Ground documentés dans [le kernel](kernel.md).
Les mouvements et la scène 3D Ground sont désormais [qualifiés dans Studio](studio.md#scene-edits) ;
Le [vol éditable de Studio](studio.md#volume-studio) est ensuite qualifié dans son hôte déclaré. L'organisation approuvée
ne suffit pas à choisir les contrats publics. Définir une petite tranche concrète
avec l'utilisateur avant d'implémenter les propriétaires métier ou bindings.

### Contraintes et décisions autorisées

- Kernel générique ; Minecraft est un premier hôte, pas son modèle interne
  imposé. Mouvements fournis par l'hôte, avec validation géométrique/physique
  explicitée. L'hôte garde l'exécution physique.
- Séparer description, prédiction/validation, choix d'un parcours et application
  observée. Une suite d'endpoints ne garantit pas la validité entre ceux-ci.
  Fondements : S01/S02/S03.
- Registres par famille et configuration commune/profil/requête demandés ;
  ownership, précision, révisions et quotas à proposer sans restaurer l'ancienne
  ABI ni imposer l'ancien framework.
- Studio consomme ces contrats, sans solveur alternatif. Garder son propriétaire
  de fenêtre et sa frontière de vue. Fondements : S18/S21/S03.
- Démonstration complète et mesurée avant multiplication des modes. Multi-agent
  et très longue distance restent des exigences globales, sans imposer leur
  réalisation complète à ce premier incrément.

### Parcours décidés par l'utilisateur

**Sol :** mouvements basiques, dash, sauts de plateforme en plateforme.
**Vol :** rejoindre une destination en évitant des objets dans l'espace 3D.
Les [parcours Ground et Volume](studio.md#volume-studio) sont qualifiés dans leurs modèles de développement. Ils constituent la
première tranche ; le multi-agent et la très longue distance restent au backlog.

### Contrats approuvés — réalisation encore à qualifier

```text
Studio : géométrie éditable + profils + départ/but
  → world : vue cohérente, obstacles/corps, topologie Ground ou Volume
  → movement : possibilités → prédiction → validation du déplacement
  → planning : recherche commune sur les transitions autorisées
  → motion : préparation et suivi compatibles avec ces mouvements
  → navigation : commandes vers l'hôte → état réellement observé
  → Studio : chemin, mouvement actif, écarts, refus et ressources
```

Les noms ci-dessous désignent des responsabilités, pas six classes imposées
ni six frameworks supplémentaires. Le code reste dans les propriétaires T02.

**D01 — Deux représentations, des mécanismes partagés.** Proposer un maillage
de navigation tuilé de type Recast pour Ground et une occupation volumique sparse
de type SVO pour Volume. Reprendre localement les sources utiles après revue,
avec provenance/licences, sans dépendance distante ni plugin Unreal. Ground
fournit des supports/connexions ; Volume de l'espace libre. Le même kernel de
recherche consomme leurs transitions. Ne pas simuler le vol avec des navmeshes
empilées ni forcer les sauts sur une grille de vol. Alternatives : graphe annoté
manuellement, plus pauvre après édition ; grille dense, dont le volume résident
croît avec la résolution. Les adaptations Recast/SVO restent à qualifier et ne
prouvent pas une meilleure performance. Fondements : S21/S36/S03 ; Nav3D S13
est une référence d'implémentation, pas une preuve indépendante de Brewer.

**D02 — Un modèle de mouvement fournit plus qu'un lien.** Le registre identifie
une implémentation et ses capacités ; le profil sélectionne les modèles permis.
Le modèle énumère des possibilités sous quota, prédit durée/commandes/état final,
puis la validation vérifie le déplacement du corps contre le monde et les
contraintes physiques. Un lien explicite peut servir d'entrée, pas de preuve de
faisabilité. Génération géométrique et validation restent distinctes : savoir
valider un saut ne dit pas où chercher ses départs et arrivées. La génération
Ground explore les supports dans les limites physiques configurées ; le vol
utilise la topologie volumique. Aucun waypoint de réussite écrit pour une scène.
Les modèles du banc d'essai ne sont pas une physique Minecraft certifiée.
Alternative : exiger seulement deux endpoints ; rejetée car elle perd les
collisions intermédiaires et la dynamique. Fondements : S01/S02/S03 ; précisions
des interfaces existantes : S37/S38.

**D03 — État pertinent et recherche interchangeable.** Chaque domaine/modèle
définit son état et une identité de recherche incluant les variables qui
conditionnent ses transitions : support, vitesse, engagement ou cooldown s'ils
sont pertinents. Deux positions égales ne suffisent pas à fusionner ces états.
Ne pas stocker un objet virtuel alloué par nœud ; espace de travail compact et
borné, état propre au domaine, contrats d'identité/copie explicites. La forme C++
exacte doit rester proportionnée aux premiers modèles, sans sac de propriétés.
Proposer A* comme premier moteur derrière le registre de recherche ; le coût
est fini/non négatif et l'heuristique doit être une borne valide pour tous les
mouvements autorisés. Un dash bon marché peut invalider l'heuristique de marche.
La borne nulle est un choix explicite correct, pas un second solveur caché.
Ne revendiquer une qualité que sur le graphe réellement construit ; quantification,
représentation et budget limitent cette affirmation. Alternatives : recherche
différente par mouvement ou fusion par position, rejetées. Fondements de l'état :
S02/S03/S40 ; de la recherche : S07/S36/S40. S39 précise les opérations d'espace.
Une absence de solution exige l'épuisement de la recherche et une énumération
complète pour le modèle discret annoncé ; un générateur tronqué par son quota
rend une limite, pas une preuve d'impossibilité physique.

**D04 — Lecture cohérente et propriété limitée.** Le monde appartient à l'hôte
ou à son builder, jamais à chaque agent. Une étape emprunte une vue en lecture
seule portant identité/révision ; pas de modification concurrente pendant ses
callbacks. Une recherche fractionnée conserve ses états, identités et révision,
pas des pointeurs vers des triangles susceptibles d'être évincés. Révision
changée : résultat périmé explicite, avant publication. Région absente : besoin
de données distinct d'une absence de chemin. Pas de snapshot complet par requête
ni de versions conservées sans plafond. Registres stables pendant les requêtes ;
le propriétaire garantit la vie des implémentations empruntées. Les premiers
appels sont synchrones et non réentrants ; aucun thread caché. Alternatives :
monde mutable global non versionné ou copie intégrale par agent. S18/S12/S03.

**D05 — Configuration et ressources observables.** Résoudre commun → profil →
surcharges de requête autorisées avant le calcul, avec révision/provenance.
Une surcharge ne confère pas un mouvement absent des capacités. Le coût proposé
reste distinct de la validité obligatoire. Pour le premier moteur : coût scalaire
additif configurable ; une priorité départage à coût égal, sans priorité globale
implicite ni mélange d'unités. Valeurs effectives et bornes sont visibles.
Travail cumulé et mémoire temporaire/résidente ont des quotas distincts ; libérer
la mémoire ne rembourse pas le travail. Comptabiliser génération, collisions,
états/file et callbacks, pas seulement les expansions A*. Les callbacks doivent
coopérer : un quota ne préempte pas un appel hôte bloqué. Les limites numériques
de livraison restent à mesurer/discuter, pas à inventer dans ce document.
Alternatives : budget unique d'expansions ou override caché par domaine.
Fondements : S18/S07/S06 ; objectifs de coût S04 (même projet que S03).

**D06 — Même modèle, séparation entre prédiction et exécution.** Studio possède
un hôte de test qui applique les modèles marche/saut/dash/vol, sans solveur local
concurrent. La future intégration Minecraft fournit son adaptateur et ses
observations réelles. Le suivi ne téléporte pas sur le chemin. Le smoothing
revalide toute modification et préserve transitions et états de jonction ; il
n'arrondit pas arbitrairement un saut ou un dash engagé. Steering/évitement
proposent seulement des commandes permises par le modèle actif. Observer un
écart peut demander arrêt physique/replan, pas annoncer un succès prédit comme
observé. Les transitions typées appartiennent au propriétaire, sans bus global.
Alternative : animer les points calculés et appeler cela une validation physique.
Fondements : S01/S02/S03. L'évitement d'objets du premier vol ne qualifie pas ORCA
ou les conflits multi-agent, qui nécessitent leurs propres tests.

**D07 — Précision et passage au rendu.** Proposer positions/temps de navigation
en double dans un repère explicite, conversion en float seulement après passage
au repère local du rendu. Un repère différent exige une conversion déclarée.
Ne pas reconstruire les types publics depuis les anciens Vec3 float du Studio.
Cela ne qualifie pas le streaming ni des distances illimitées : portée et erreur
admise doivent être chiffrées, puis testées avant livraison longue distance.
Alternative : coordonnées absolues float partout. S41/S42/S43.

**D08 — Résultat utilisable et inspectable.** Une requête possède son espace de
travail et transfère un résultat borné (actions, trajectoires nécessaires,
provenance, qualité, métriques), indépendant de sa destruction. Ne pas recopier
la géométrie ni tous les échantillons par agent. Distinguer résultat complet,
travail en cours, manque de données, limite atteinte, source périmée, impossible
et capacité non prise en charge. Aucun chemin tronqué annoncé complet ; aucun
rapport disque implicite. Alternative : bool + liste de points sans contexte.
Fondements : S18/S07/S03. Pas de garantie O(1) pour une recherche globale.

Les sources et leurs limites sont dans [le catalogue](research/refoundation_sources.md).
Trois pages OMPL ou Detour ne comptent pas comme trois travaux indépendants.
Ce texte est une synthèse proposée, pas une garantie donnée par ses références.

### Accord T13 — catalogue et profils

Après revue des recommandations R1–R4 et de leurs sources, l'utilisateur demande
leur inscription et la reprise de l'objectif. La sélection explicite par profil,
les surcharges typées validées avant publication, la séparation coût/permission,
les instantanés immuables avec interruption observée et le partage sous quotas
sont approuvés pour réalisation. Réutiliser les builders, ressources et services
existants ; aucun module ou moteur parallèle. Les extensions opaques refusent
les modifications inconnues et les versions actives ne sont pas mutées.

Fondements : S69/S70/S18 pour la résolution ; S03/S11/S68 pour validité/coût ;
S18/S55/S03 pour versions et interruption ; S18/S72/S73 pour ownership et mémoire.
Alternatives et limites sont conservées dans les propriétaires
[kernel](kernel.md#movement-profile-resolution),
[Studio](studio.md#movement-profiles) et le catalogue des sources.
Cet accord autorise l'implémentation ; il ne qualifie pas le catalogue à lui seul.
L'utilisateur confirme aussi le contrat détaillé P01–P06 : « Oui, implémente ce
contrat ». Le [catalogue et la résolution native](kernel.md#movement-profile-resolution)
ont leur qualification ciblée ; la consommation Studio et le retrait du registre
terminent ensuite T13. Les autres familles gardent leurs qualifications propres.

### Cinq catégories proposées pour la réalisation

L'utilisateur approuve ensuite T15 P01–P08 dans [la tâche courante](../objectif.md) :
graphe révisable à identités stables, lots partagés immuables, sessions isolées
bornées, LPA* d'abord, coûts nuls conservés avec départage structurel par nombre
de transitions, et préparation physique commune. Réponse explicite :
« Oui, implémente ce contrat ». Le raccord et les garanties natives restent à
réaliser/qualifier ; les remeshes sans correspondance imposent un redémarrage.

1. **Possibilités et profils** : marche/dash/saut autorisés ou refusés selon le
   corps, les capacités et réglages ; vol en 3D. Refuser les états incomplets.
2. **Trajets physiques** : saut atteignable ou trop loin, plafond interceptant
   l'arc, obstacle pendant le dash, vol avec détour horizontal/vertical, passage
   trop étroit pour le corps. Examiner tout le déplacement, pas les endpoints.
3. **Transitions et exécution** : enchaînement des mouvements, arrivée,
   continuité des jonctions, interruption permise et écart d'observation ; le
   rendu montre mouvements prévus et réellement simulés distinctement.
4. **Monde modifié** : plateforme déplacée/supprimée, obstacle de vol ajouté,
   vue périmée et données absentes. Publication refusée avant réutilisation ;
   reprise seulement selon la politique explicite. Varier échelle/transform/sens.
5. **Ressources et régressions** : annulation/quotas/refus hôte, pic mémoire et
   allocations, CPU non instrumenté et profils FlameGraph optés. Rejouer les
   contrats directement affectés ; variantes de scène, aucun seuil relâché.

### Revue des matériaux Studio

Camera orbitale, primitives, cibles de rendu, picking et tests géométriques sont
des bases utiles. Les interfaces actuelles `ApplicationSceneView`/`ISceneView`
restantes dépendent encore des anciens Runner, réservations et inspections :
reprendre leurs calculs utiles, pas ces couplages. Les capacités/budgets cachés
du vieux renderer (un million de sommets, etc.) ne deviennent pas des défauts du
nouveau produit. Aucun ancien runner n'est une dépendance du build actif.


## Raccord incrémental haut niveau — accord T15 P09–P12

Le 5 novembre, l'utilisateur retient explicitement « Session conservant planning
+ autorité existante ». NavigationBuilder compose NavigationSession, les mêmes
sources Ground/Volume et le registre incrémental réel. La session conserve le
planning et au plus une MovementExecution existante ; elle délègue commandes,
reçus et interruption. Pas de contrôleur ou de moteur supplémentaire.

Monde courant et snapshot de planning ont des rôles distincts et des propriétaires
explicites. Réparation, préparation physique et admission restent trois étapes :
une réparation ne remplace pas l'autorité engagée ni ne renouvelle son grant.
Sources canoniques, révisions, ancrages et changements complets sont explicites.
LPA* garde ses ancrages fixes ; déplacer le départ demande un redémarrage, pas un
alias D* Lite. Les durées de vie transitives des données hôtes/PMR restent à respecter.

Les trois limites SearchLimits restent communes. Seuls scratch et états modifiés
forment une section incrémentale optionnelle dans le résolveur commun/profil/requête,
avec permission et provenance. Fondements et alternatives : S18/S03/S21 pour la
composition ; S18/S73/S74 pour les propriétaires ; S01/S03/S55 pour l'autorité ;
S18/S70/S79 pour la section typée et la présence explicite. Ces sources étayent les
choix, sans qualifier le code. La [configuration](kernel.md#incremental-configuration)
puis le [raccord effectif](kernel.md#navigation-session) ont leur qualification
ciblée ; départ mobile, remesh et autres algorithmes restent dans [T15](../objectif.md).

L'utilisateur demande ensuite de ne plus valider chaque étape d'architecture :
les décisions dans le périmètre produit sont déléguées, documentées et fortement
sourcées. Le [cycle de développement](developpement.md) décrit cette règle.

**Précision du coût commun — décision technique déléguée T15.** Les valeurs
binary64 finies non négatives des arcs sont additionnées exactement ; rapports et
préfixes publics sont arrondis une fois au plus proche/pair. Deux rapports doubles
égaux ne prouvent pas une égalité des coûts exacts. Ce choix remplace l'ancienne
accumulation arrondie à chaque arête et peut modifier ses chemins sensibles aux
arrondis ; il ne modifie ni les prix fournis ni la chronologie physique.
A*/Dijkstra/LPA* et préparation utilisent le même mécanisme privé. Ce n'est pas
une nouvelle exigence exprimée par l'utilisateur : alternatives, fondements
indépendants S75/S77/S80/S81, quotas et compromis mesurés sont dans
[le contrat numérique](kernel.md#additive-cost).

## Validation de la décision et suite

D* Lite est [réalisé dans le registre incrémental commun](kernel.md#dstar-lite).
Il conserve le but et accepte un autre ID de départ canonique, avec requête/grant
explicites, sans muter un ID ou produire un effet physique. LPA* garde ses ancrages
fixes. Le builder sélectionne réellement les deux stratégies ; le
[départ physique mobile](kernel.md#mobile-navigation) est raccordé dans la même
session, sans reconstruire source/monde ou remplacer une autorité engagée.
Le choix est l'ID canonique ; son état complet vient de la source, sous quotas.

[D* original](kernel.md#original-dstar) est réalisé séparément de D* Lite dans
le propriétaire incrémental commun, avec sa propre récurrence h/k et des records
adaptés. Les cinq stratégies et leurs raccords sont qualifiés dans
[le périmètre final T15](kernel.md#incremental-family) ; cet audit ne qualifie
ni remesh, Studio dynamique, coordination ou toutes les familles du produit.

Accord utilisateur explicite dans la conversation ; revue du périmètre, des
alternatives et sources, des frontières d’ownership et des cinq catégories
ci-dessus. Cette validation de conception n’est ni un test de navigation ni
une qualification physique. Réaliser et mesurer un composant commun à la fois,
puis raccorder les deux parcours. Bindings/génération et seuils chiffrés de
livraison restent ouverts. [Tâche courante](../objectif.md), [backlog](../remaining.md).


<a id="steering-composition"></a>
## Steering composable — T16a

Le catalogue utilisateur a été lu intégralement et recompté : **126 entrées,
IDs historiques 0–125**, sans import de son enum comme ABI. Le fichier utilisateur
reste inchangé. Classement exhaustif par responsabilité principale (des capacités
supplémentaires restent nécessaires pour certaines compositions) :

| Responsabilité | Entrées conservées | Contrat/capacités nécessaires |
| --- | --- | --- |
| Translation et régulation | `STOP`, `SEEK`, `ARRIVE`, `FLEE`, `MATCH_VELOCITY`, `MAINTAIN_RANGE`, `MAINTAIN_BAND`, `HOLD_RADIUS`, `AVOID_POINT`, `SEEK_REGION`, `DESCEND`, `ASCEND`, `MAINTAIN_ALTITUDE`, `MAINTAIN_DEPTH`, `MAINTAIN_PLANE`, `HOVER`, `BRAKE`, `COAST`, `ACCELERATE`, `MOVE_DIRECTION`, `MOVE_VELOCITY`, `MATCH_ACCELERATION`, `LIMIT_SPEED` | Primitives de translation ou contraintes ; altitude/profondeur/plan exigent un repère hôte. LIMIT_SPEED est un opérateur, pas une tactique. |
| Cibles prédites, offsets et relations | `PURSUE`, `EVADE`, `ORBIT`, `INTERCEPT`, `LEAD_TARGET`, `RENDEZVOUS`, `FOLLOW`, `FOLLOW_OFFSET`, `TRAIL`, `LEAD`, `ESCORT`, `GUARD`, `ANCHOR`, `LEASH`, `RETURN_HOME`, `ORBIT_POINT`, `ORBIT_TARGET`, `SPIRAL_IN`, `SPIRAL_OUT`, `ELLIPTIC_ORBIT`, `RELATIVE_ORBIT`, `MOVE_TO_OFFSET`, `MAINTAIN_RELATIVE_POSE`, `SPRING`, `ELASTIC_FOLLOW` | Composition de cibles/repères/primitives. Prévision bornée et observation hôte ; ressorts et trails nécessitent état isolé/borné. ESCORT/GUARD demandent aussi politique et perception. |
| Translation avec orientation | `STRAFE`, `CIRCLE_STRAFE`, `BACKPEDAL`, `APPROACH_FACING`, `RETREAT_FACING`, `SEEK_WHILE_AVOIDING`, `FOLLOW_WHILE_FACING`, `ORBIT_WHILE_FACING` | Composer axes de translation et orientation ; SEEK_WHILE_AVOIDING nécessite un service d’évitement réel. Aucune sécurité déduite de poids. |
| Orientation | `KEEP_FACING`, `ALIGN_ORIENTATION`, `FACE_TARGET`, `FACE_VELOCITY`, `LOOK_AHEAD`, `MATCH_ORIENTATION`, `MATCH_ANGULAR_VELOCITY` | Axe distinct ; orientation et vitesse angulaire ne sont pas encore des champs génériques du MovementState. Capacité/état hôte explicites avant support. |
| Chemins, régions, champs et exploration | `AVOID_REGION`, `WANDER`, `ROAM`, `PATROL`, `PING_PONG`, `RANDOM_POINT`, `LANE_FOLLOW`, `LANE_CENTER`, `KEEP_SIDE`, `PATH_FOLLOW`, `CORRIDOR_FOLLOW`, `FLOW_FIELD`, `VECTOR_FIELD`, `SURFACE_FLOW`, `CLIMB_DIRECTION`, `FOLLOW_SURFACE`, `TERRAIN_FOLLOW`, `RESUME_PATH` | Suivi de géométrie/source, générateurs de cibles ou champs. RNG/trail/cursor possédés et bornés si nécessaires ; support/climb fournis par l’hôte. |
| Voisinage et coordination | `SEPARATE`, `COHERE`, `ALIGN`, `FLOCK`, `QUEUE`, `SLOT_FOLLOW`, `FORMATION_CENTER`, `FORMATION_SLOT`, `YIELD`, `GIVE_WAY`, `PASS_LEFT`, `PASS_RIGHT`, `OVERTAKE`, `MERGE`, `SURROUND`, `ENCIRCLE`, `YIELD_UNTIL_CLEAR` | Primitives de voisinage puis compositions/coordination : agents observés, index partagé, règles de passage/formations/réservations. FLOCK réutilise séparation/cohésion/alignement. |
| Manœuvres hôtes | `DOCK`, `LAND`, `TAKEOFF` | DOCK/LAND/TAKEOFF sont des objectifs et transitions exécutables composés avec les mouvements fournis ; aucun mouvement métier universel dans le kernel. |
| Décisions tactiques et temporelles | `TAKE_COVER`, `PEEK`, `HIDE`, `BREAK_LINE_OF_SIGHT`, `GAIN_LINE_OF_SIGHT`, `MAINTAIN_LINE_OF_SIGHT`, `FLANK`, `BEHIND_TARGET`, `FRONT_TARGET`, `KITE`, `CHASE`, `DISENGAGE`, `PANIC`, `DODGE`, `SIDESTEP`, `JUKE`, `BLOCK`, `SCREEN`, `BODYGUARD`, `CUT_OFF`, `HERD`, `CORRAL`, `PUSH`, `RETREAT_TO`, `WAIT` | Perception/visibilité, cibles, ressources, décisions et transitions. KITE/CHASE/BODYGUARD etc. composent les primitives ; WAIT ne prouve ni freinage ni support. |

Ce classement est une décision d'organisation, **pas 126 algorithmes implémentés**.
Fondements : S01/Reynolds (hiérarchie et compositions), S06/RVO2
([préférence contre vitesse d'évitement](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/using.html))
et S82/Nav2 (observation et contraintes). Les trois projets sont indépendants.
Une tactique hôte peut sélectionner une composition à partir de ses propres
observations. Les capacités physiques exigées par l'orientation ou la
coordination sont précisées dans leurs contrats.

<a id="steering-role-compatibility"></a>

### Compatibilité des recettes par rôle

Le builder vérifie les clés et leurs rôles. L'évaluation résout les données
datées et les réglages du profil. L'admission vérifie ensuite le modèle,
l'actionneur et le corps sur la trajectoire. Une préférence et sa preuve
physique correspondent à deux résultats du même parcours.

| Combinaison | Règle et preuve |
| --- | --- |
| Mélange pondéré de translation | Les stratégies linéaires ou radiales compatibles partagent un vecteur final sous les plafonds d'accélération et de vitesse. Les poids nuls passent aussi la validation. [Préférences et ressources](kernel.md#steering-preferences). |
| Base linéaire, radiale ou entraînement | Une recette sélectionne au plus une base. Les corrections tangentielles ou normales peuvent compléter une base active ou constituer une translation seule. La tangente utilise la normale du plan fournie. [Composition des axes](kernel.md#steering-multi-axis). |
| Correction normale | La recette choisit entre correction de plan et vitesse normale signée. Le résultat remplace la composante selon la normale tout en gardant les autres composantes avant les plafonds communs. [Contrôle de plan](kernel.md#steering-plane). |
| Orientation | L'axe angulaire peut fonctionner seul ou accompagner la translation. Son époque et son repère doivent correspondre. Le modèle hôte et le balayage doivent prendre en charge la pose demandée. [Exécution orientée](kernel.md#steering-oriented-execution). |
| Roue libre | Un entraînement intrinsèquement passif refuse une correction de translation au builder et avant les callbacks d'une composition directe. L'orientation reste indépendante. Un plafond terminal et l'évitement servent de conditions d'admission de la trajectoire passive. [Dérive et limites physiques](kernel.md#steering-coast). |
| Programmes et gardes | La première garde vraie choisit une recette entière. Une garde peut utiliser une référence de distance datée. Après le choix, une seule recette acquiert ses données. L'hôte confirme la continuité et l'autorité par reçu. [Passage de la poursuite au suivi](kernel.md#steering-distance-guard). |

La [carte de couverture](steering_coverage.csv) lie les huit familles à
leurs mécanismes et à leurs limites. Les recettes relationnelles utilisent
une cible cohérente en position et en temps. Les compositions d'orientation
suivent le contrat de pose. Le déplacement guidé et les champs dépendent de
la couverture fournie. Une préférence collective dépend du voisinage observé
et sa préparation garde les règles d'admission. Les manœuvres et les choix
tactiques dépendent des mouvements et objectifs fournis par l'application.
[Pose relative](kernel.md#relative-pose-steering),
[guidage par section](kernel.md#steering-guide-sections),
[voisinage et cohésion](kernel.md#local-flock).

[D66](kernel.md#steering-multi-axis) ajoute les préférences natives de
tangente et de cap au même registre. Le builder compose distance,
tangente et rotation avec les limites de profil. Le catalogue suit
séparément les préférences disponibles et leur réalisation physique.
Le [builder d'exécution orientée D67](kernel.md#steering-oriented-execution)
prépare une phase locale avec un modèle sélectionné et une capacité hôte
de balayage orienté. La phase s'exécute sous la même autorité que les
autres mouvements, avec un départ lié à l'observation et la pose vérifiée
dans les reçus. [D68](kernel.md#steering-guide-junctions) permet à une
politique de phase d'admettre une pose ajustée aux jonctions ordinaires
du même modèle. L'état final et les événements du guide gardent leur
sens. Le [builder de suivi orienté D69](kernel.md#oriented-path-following)
compose ces axes avec les limites du profil et la cible observée à
chaque jonction éditable. La recette CIRCLE_STRAFE est qualifiée sur
un arc guidé, avec contrôle continu du corps par les hôtes d'essai.
[D70](kernel.md#owner-oriented-following) expose cette sélection dans
le profil et la même transaction `follow` de Plan et Session. Le
monde courant doit fournir la capacité orientée. Le snapshot de
planning ne fournit pas les observations d'exécution.
[FACE_VELOCITY](kernel.md#velocity-facing) est une alternative
angulaire de profil. La stratégie utilise la vitesse observée,
avec ou sans projection, et demande un freinage de rotation quand
la direction est nulle. L'admission continue reste celle de D68.
[LOOK_AHEAD](kernel.md#predicted-facing) utilise le déplacement
prévu du corps dans le même repère et à partir du même instant.
Le profil borne son horizon et la phase préparée reste soumise
au contrôle du corps entier.

[ORBIT_WHILE_FACING](kernel.md#independent-facing-orbit) sépare la
cible de regard du centre de l'orbite dans le même instantané hôte.
Le choix est résolu par profil. Les axes et l'admission orientée
restent communs au suivi d'un arc guidé.
[FOLLOW_WHILE_FACING](kernel.md#adaptive-independent-facing) ajoute
la cible de regard indépendante au suivi de chemin avec choix
de vitesse. Le corps et sa continuation sont vérifiés ensemble
avant la commande.
Le [suivi orienté avec évitement](kernel.md#oriented-following-avoidance)
réutilise ce raccord avec une attestation de sphère pour la phase
et les preuves de voisinage et de permis existantes.
[MOVE_TO_OFFSET](kernel.md#moving-frame-steering-target) transforme
un point local de la pose hôte en cible instantanée. La régulation
réutilise la vitesse de ce point et la préparation physique existante.
[MAINTAIN_RELATIVE_POSE](kernel.md#relative-pose-steering) compose
aussi l'attitude et la vitesse angulaire de la référence. La recette
demande au modèle hôte de réaliser les préférences linéaire et
angulaire, avec un balayage continu du corps avant admission.
[SEEK_WHILE_AVOIDING](kernel.md#direct-steering-avoidance) compose
une préférence directe et une projection d'évitement dans la
phase locale. Le résultat passe par la locomotion hôte, le contrôle
continu du voisinage et l'autorité existante.
L'[évitement dans le plan de locomotion](kernel.md#planar-avoidance)
contraint la vitesse terminale pour une phase locale ou guidée
quand l'hôte déclare un plan dans le repère de l'observation.
Les contraintes de voisinage et la validation continue restent
communes aux sélections planaire et spatiale.
La [sélection sous limite d'accélération](kernel.md#reachable-avoidance)
intersecte aussi la boule de variation calculée à partir de la vitesse
observée, de la durée de la phase et du profil effectif.
[L'enchaînement local](kernel.md#local-steering-continuation) réutilise
la préparation depuis une frontière confirmée et garde le même
propriétaire. L'hôte fournit le permis et le repli physique.

<a id="player-input-and-gaze"></a>

### Commandes joueur et regard anticipé — U23

L'utilisateur distingue le mob à locomotion avant et le joueur
au clavier. Pour un adaptateur joueur, la proposition est de
projeter la consigne de déplacement sur les axes avant et droite
du plan de contrôle de l'hôte, orientés par le yaw de la vue
effectivement appliquée. L'adaptateur sélectionne des actions
directionnelles avec les touches configurées. Le regard reste
une consigne distincte. Recalculer les actions quand la vue change
permet de conserver la direction monde lorsqu'elle reste réalisable
avec les touches disponibles. Le [banc Studio T27a](studio.md#player-directional-input)
qualifie les diagonales, la quantification, les refus et les reçus
du corps sur support horizontal.

Un profil peut donner la priorité aux repères d'appel et de
réception quand les marges géométriques ou temporelles deviennent
faibles. Sur un passage simple, le regard peut suivre un autre
intérêt. Les études de locomotion motivent cette anticipation
visuelle et la modulation par le terrain. Les seuils et les
transitions doivent être qualifiés pour le jeu. Verrouiller le
regard sur la vitesse en permanence supprimerait cette liberté.
Le simple `LOOK_AHEAD` du noyau fournit déjà une primitive de
direction, avec un rôle distinct de la politique de caméra.
[Studio T27b](studio.md#anticipatory-player-gaze) exerce l'appel et
la réception sur les jonctions du guide préparé, avec une consigne
angulaire séparée des commandes physiques.
[Microsoft, commandes move-look](https://learn.microsoft.com/en-us/windows/uwp/gaming/tutorial--adding-move-look-controls-to-your-directx-game) ·
[Matthis, Yates et Hayhoe, regard et placement du pied](https://pmc.ncbi.nlm.nih.gov/articles/PMC5937949/) ·
[Patla et Vickers, anticipation du placement du pied](https://doi.org/10.1007/s00221-002-1246-y)

Le banc Paper Ground observe et commande un ArmorStand. Pour un
joueur Minecraft, Paper expose l'observation des entrées reçues
et les associations de touches existent côté client. La qualification
des commandes joueur demande donc un adaptateur avec autorité sur
les entrées du client et des reçus de mouvement observé.
Le [contrat T27c/P02](build.md#minecraft-player-input-contract) exerce
l'application sur les classes clientes 26.1.2 et partage la conversion
native avec Studio. Le [joueur connecté](build.md#minecraft-player-native-jump)
confirme le regard avant l'appel et le repos sous autorité native.
Le [franchissement T27d](build.md#minecraft-player-native-gap)
vérifie la réception sur un autre appui et les refus avant commande.
[T27e](build.md#minecraft-player-native-height) exerce deux
réceptions à une autre hauteur et un choc latéral refusé.
[Paper, PlayerInputEvent](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html) ·
[Fabric, associations de touches](https://docs.fabricmc.net/develop/key-mappings)

### Première tranche de préférences

Le service appartient à `motion` ; `navigation` compose sa configuration et son
builder, sans héberger les algorithmes. `SteeringRegistry` est local à l'application, extensible par callbacks sérialisés,
sans registre global ni remplacement d'une clé. Les clés propriétaires
`steeringAlgorithms` annoncent uniquement `stop`, `seek` et `arrive`. Un terme
contient une clé, une position cible et un poids positif ou nul. STOP préfère une
vitesse nulle, SEEK une vitesse de croisière vers la cible, ARRIVE décroît
linéairement entre deux rayons publics puis préfère zéro. La cible superposée a
une préférence nulle ; aucune direction n'est inventée. Le poids nul n'efface pas
une clé/configuration invalide. Une liste vide ou sans poids positif est refusée.

Le service compose une **moyenne pondérée** des vitesses préférées, borne sa norme,
puis borne sa variation depuis la vitesse **observée** sur l'intervalle explicite.
Ces limites isotropes sont en unités de longueur/temps et longueur/temps² du monde.
Une observation en survitesse est ralentie sous la borne d’accélération ; le
résultat peut rester au-dessus de la vitesse de croisière pendant cet intervalle.
Le modèle physique conserve ses propres limites. NaN/infinis et débordements donnent
un refus numérique explicite. Les calculs sont en double, sans garantie d'arrondi
exact ou de réalisation physique de la préférence. Un STOP n'est donc pas un
arrêt instantané. Les poids ne représentent ni priorités, ni contraintes de
sécurité : des termes opposés peuvent s'annuler (limite documentée par Reynolds).

La section optionnelle `steering` de `NavigationSettings` suit le résolveur
commun/profil/requête existant : remplacement typé entier, permissions explicites,
validation de chaque couche même masquée, snapshot indépendant et provenance.
Absence = service non configuré ; zéro est une valeur/quota explicite, jamais un
défaut. `NavigationBuilder::steer` consomme ce snapshot sans lancer de recherche,
requête monde, actuation ou croissance implicite de budget. La provenance du
résultat désigne sa configuration ; aucune révision du monde n'est certifiée.

Le registre et ses closures sont de la configuration hôte hors quotas d'appel.
Chaque évaluation possède des crédits cumulatifs et du scratch borné, ne retient
ni état d'agent ni références aux termes ; le résultat contient seulement des
valeurs. Callbacks non réentrants/coopératifs, sans effets monde ; erreurs latched
observées même si une extension les ignore. Le quota ne préempte pas un callback
bloqué. Fondements : S18/Core Guidelines, S72/ROS temps réel et S73/Protobuf arènes.

La réalisation reste explicite : l'hôte fournit un endpoint complet et un modèle
compatible ; `MovementSequenceBuilder` prépare le corps/la dynamique puis
`MovementExecution` conserve l'unique autorité et ses reçus. Une préférence ne
modifie jamais un SearchState canonique, un coût/chemin recherché ou un mouvement
admis. Le premier lot n'ajoute aucun générateur de marche/saut/dash ni obligation
de prendre un modèle incompatible. S01, S03/OMPL et S83/Ruckig motivent cette
séparation ; Ruckig illustre des garanties dynamiques plus fortes que notre
préférence, sans être importé. Les raccords hôtes peuvent refuser la réalisation.

Le premier smoothing physique est désormais réalisé dans
[T16b–T16c](kernel.md#physical-shortcuts), puis raccordé au
[suivi et à Studio](studio.md#profil-du-pipeline-suivi-et-fin-de-t16d4).
Les autres familles restent à qualifier séparément : S03/OMPL
[PathSimplifier](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html),
S84/Detour et S83/Ruckig décrivent des approches distinctes. Une suppression de
jonctions doit conserver les contraintes nécessaires et revalider un candidat à
identité/coût propres ; aucune spline visuelle ou ligne de vue seule ne suffit.

### Audit après T16d.4 — périmètre réellement acquis

Cet audit confronte U05/U06/U07/U09 aux propriétaires et preuves actuels ; il
ne clôt pas T16 ou le produit depuis les deux démonstrations. Les validations
historiques restent rattachées à leurs sources/commits et limites physiques.

| Besoin | Réalisation et preuves | Limites restantes |
| --- | --- | --- |
| Préférences extensibles | motion/steering : stop.cpp, seek.cpp, arrive.cpp, registre et moyenne/régulation communs ; cinq catégories natives et configurations/profils, docs/kernel.md#steering-preferences | Trois primitives, pas les 126 intentions ; cible positionnelle seulement, pas encore observation cinématique cible/voisins ou orientation. |
| Courbe physiquement admissible | motion/smoothing/algorithms/greedy_shortcut.cpp et préparation partagée, permissions, événements/jonctions conservés, publication Plan/Session ; preuves T16b–c | Un simplificateur ; pas toutes les splines, corridors, surfaces ou transitions de domaine. |
| Réalisation du suivi | navigation/path_following.cpp compose préférences et revalidation, execution.cpp conserve l'autorité ; preuves natives T16d.1–3, sept parcours CPU Studio | Choix fini de vitesses ; une génération à la capacité exacte peut encore refuser, sans masquer cet échec. Pas de garantie universelle de convergence. |
| Consommateur unifié | SceneJourney Ground/Volume, huit scénarios desktop, gestes réels du formulaire au sol et deux profils complets ; preuves T16d.4 dans docs/studio.md | Hôte de développement, Ground coplanaire/Volume défini ; pas Minecraft, desktop Linux ou toutes dimensions. |
| Sobriété mesurable | Quotas natifs et profils, ressources testées ; mêmes compteurs sur les deux OS, pics PMR/temps/piles conservés, sorties bornées | PMR n'est pas RSS, registre/setup et allocations ordinaires ont leurs vies ; piles externes souvent tronquées, aucune comparaison de gain Release. |

Les cinq catégories de T16d.4 ont des preuves distinctes : activation et refus
(parseur/provenance), parcours/arrivées (CPU et desktop), autorité/interruption
(tests physiques/scénarios), éditions/epochs (tests et gestes), ressources et
inspection (quotas, captures et profils bornés). Fin de ce lot, pas qualification
de familles absentes. Les instructions de découpage et le formatter sont appliqués
aux algorithmes existants ; ils ne prouvent pas des fonctionnalités nouvelles.

Prochain besoin concret : compléter les primitives de translation et les
observations de cibles avant les compositions de poursuite ou de voisinage.
L'API actuelle SteeringInput/SteeringTerm transporte une position cible seulement ;
faire vivre une vitesse/époque cible dans une closure partagée violerait l'isolation
des agents. Définir ces données et les paramètres par stratégie dans les owners
actuels, avec sources/revue des alternatives dans objectif.md avant code.
Maintenir explicite la couverture native/composée/hôte/différée des 126 entrées,
sans créer 126 algorithmes indépendants. Orientation, évitement/ORCA, coordination,
autres smoothing, dimensions, longue distance et bindings restent au backlog.


<a id="physical-shortcuts"></a>
## Smoothing physique — premiers shortcuts T16b

**Choix et alternatives.** Le premier service retire des phases de traversée
intermédiaires au moyen du modèle hôte déjà sélectionné. S03/OMPL
[PathSimplifier](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html),
S84/Detour et S85/Kunz sont trois travaux indépendants confrontés : validité et
coût de raccourcissement, transitions particulières, puis trajectoire temporelle
sous capacités physiques. RGN n'assume ni métrique triangulaire ni connexion
valide par visibilité seule. Retiming et blends S85/S83, modification des vitesses
aux jonctions et paramétrage Catmull–Rom S86 restent des alternatives ; elles
ne sont pas annoncées implémentées. Ni code tiers ni garanties d'optimalité,
de jerk ou de courbure universelles ne sont repris.

### Entrée, permission et sémantique

`SmoothingRegistry` appartient à `motion`, avec la clé propriétaire réellement
implémentée `smoothingAlgorithms::greedyShortcut`. L'entrée est une
`MovementSequence` préparée, immuable, et le monde physique courant. Le host
fournit `SmoothingPermissions` : révision de permission, modèles explicitement
autorisés à supprimer leurs étapes intermédiaires, indices des jonctions à
conserver et révision EXACTE de la séquence d'entrée. Ce dernier lien est
obligatoire à la construction ; des indices d'un ancien chemin ne sont pas
réappliqués sur un chemin réparé (refus stale). S40/S18/S03 motivent identité,
propriété et validité, sans prouver la publication honnête de versions par l'hôte.

Une permission est une déclaration sémantique de l'hôte : les traversées de ce
modèle n'ont pas d'événement intermédiaire caché à garder. Une géométrie valide
ne permet pas au kernel de déduire cela. Les points imposés, arrêts nécessaires
ou autres exigences restent des jonctions obligatoires. Les indices strictement
croissants sont les frontières 1..P−1 de la séquence d'entrée, pas des SearchState.
Les modèles sont comparés par objet ; des clés/révisions égales ne rendent pas
deux instances interchangeables. Les données de permission sont empruntées
pendant l'appel ; elles ne deviennent pas une capacité ajoutée par une requête.
Les modèles d'un profil résolu peuvent être partagés dans ce catalogue de
permissions hôte, puis liés explicitement à chaque séquence.

Un intervalle fusionné conserve le même modèle, le contact, la priorité et
l'identité opaque de programme ; ses impulsions intérieures doivent être nulles.
Les impulsions extérieures et les états COMPLETS des deux extrémités sont
préservés. Un modèle non autorisé, une frontière obligatoire, un autre objet
modèle ou une transition impulsive empêchent de traverser cette frontière.
La nouvelle durée rejoint les mêmes bornes chronologiques représentables. Chaque
nouvelle trajectoire est préparée par prepareMovement avec corps, dynamique,
contacts et monde ; aucune branche walk/jump/dash/flight n'existe dans ce service.
Une capacité refusée peut simplement rendre cet essai de shortcut inutilisable.

Le prix binary64 du nouveau programme doit être inférieur ou égal à la somme
EXACTE des prix des phases remplacées, via BinaryCost déjà qualifié. Comparer
uniquement les coûts publics arrondis pourrait cacher une augmentation. La
sortie est ensuite entièrement préparée par MovementSequenceBuilder, même pour
les phases conservées ; prix, programmes, états, chronologie et epochs sont
recontrôlés avant publication. Le coût et la révision propres à cette nouvelle
proposition ne réécrivent jamais SearchReport, ses coûts ou ses IDs canoniques.
Un shortcut absent du graphe change l'espace des propositions physiques : ce
n'est pas une nouvelle preuve d'optimalité du graphe discret (S03/S40/S85/S80).

### Composition, registres et ressources

La stratégie greedy parcourt les runs admissibles, essaie d'abord l'extrémité
la plus éloignée sous maximumSpan, puis des extrémités plus proches. Les essais
sont comptés et limités par maximumAttempts. Une limite d'essais à zéro est
explicite : le rapport indique attemptLimited s'il reste des possibilités,
et une séquence ENTIÈRE est revalidée ; changed reste faux si aucune fusion
n'est obtenue. Atteindre un plafond d'essais ne signifie pas avoir tout optimisé.
L'épuisement des crédits/scratch ou une erreur ne publie aucune séquence.
Il n'y a ni retry/grant caché ni croissance automatique des capacités physiques.

Les extensions enregistrées choisissent les essais via un SmoothingPass borné ;
elles peuvent examiner les phases, demander un shortcut admissible ou conserver
la phase suivante. Elles passent toutes par le même compilateur/validateur,
ne fabriquent pas directement une séquence certifiée et doivent couvrir toute
l'entrée. Registre local, closures configurées immuables, appels sérialisés,
coopératifs et non réentrants ; aucun contexte ou buffer ne peut échapper à
l'appel. Erreurs ignorées, réentrance et mutation du registre sont latched.
Le quota ne préempte pas un callback qui ne coopère pas. S18, S72 et S73 fondent
responsabilités/ressources/vies, pas une garantie temps réel dur.

`NavigationSettings::smoothing` est une section optionnelle du résolveur existant,
remplacée entièrement aux niveaux commun/profil/requête, avec permission explicite,
provenance et copie des valeurs/clés. Les couches invalides restent refusées même
masquées. Les plafonds de modèles, jonctions, portée, essais, scratch et sortie
sont publics. maximumSpan doit permettre au moins deux phases ; les autres quotas
à zéro conservent leur sens littéral. Les clés sont bornées par le résolveur.

La source d'entrée reste à son propriétaire pendant l'opération. Le scratch
O(P+M) contient phases, epochs, runs admissibles et modèles triés ; pas de matrice
des paires ou de monde copié par agent. Pour M modèles, F jonctions fixes, P phases,
A essais de portée S, L mots de prix exact : O(M log(M+1) + P log(M+1) + P + F + A S L)
travail propre, plus préparation/callbacks/allocateurs. Tri/recherches/comparaisons
sont coopérativement chargés ; L est structurellement borné par BinaryCost.
Les fins de run précomputées rendent l'accès à chaque fenêtre O(1). Les données
de sortie ajoutées sont bornées par le minimum du plafond sequence et du plafond
smoothing explicite ; entrée déjà détenue, contrôles fixes, configuration,
registre et métadonnées d'allocateurs sont séparés. Les scratch de la préparation
finale et de la passe coexistent sous le même plafond, sans double budget caché.
Le résultat possède ses modèles/valeurs et emprunte seulement leurs éventuels
programmes hôtes/PMR selon les contrats existants. Il ne retient ni entrée,
registre, graphe ou géométrie. Si l'entrée dépend de MovementEndpointQueries,
leur owner/révision reste requis ; les endpoints résolus ne sont pas interrogés
de nouveau, et la séquence de sortie conserve cette dépendance d'exécution.

### Consommation haut niveau

Après le planning commun et avant admission :

```cpp
const auto* prepared = plan->prepared(); // ready, borrowed until mutation
if (!prepared) return;
auto result = plan->smooth(shortcuts,
    {permissionRevision, authorizedModels, requiredJunctions, prepared->revision()},
    proposalRevision, smoothingWork);
if (result.committed && result.problem.issue == NavigationIssue::none
    && plan->report().phase == NavigationPhase::ready) {
    auto execution = plan->execution(executionRevision);
    // Drive the existing observation/receipt protocol.
}
```

`NavigationSession::smooth` offre le même appel, puis `admit` utilise son unique
autorité existante. Configuration et monde viennent du propriétaire ; registre,
permissions et grant sont empruntés pendant l'appel seulement. Aucun effet hôte,
relancement de recherche, nouveau contrôleur ou renouvellement de grant implicite.
Le transfert statique conserve son grant d'exécution d'origine et ses vies
monde/PMR ; une session admet sous le grant d'exécution explicitement fourni.
Pour un stockage différé comme Studio, `plan.execution(destination, revision)`
construit cette même autorité dans un `optional<MovementExecution>` VIDE possédé
par le consommateur. Le refus laisse cible et proposition inchangées ; aucune
cible présente, même terminale, n'est écrasée implicitement. Ce raccord évite
de rendre l'autorité active déplaçable ou d'ajouter un contrôleur/wrapper heap.
Le retour optionnel par valeur reste utilisable à l'initialisation d'une variable
locale, par élision C++ ; MovementExecution demeure non copiable/non déplaçable.

`committed` indique l'adoption, même si un callback de retrait annule ensuite
le planning. `problem` et la phase courante décrivent cette issue. Un refus avant
publication garde l'ancien candidat et le dernier rapport publié ; des permissions
d'une autre entrée sont refusées sans invalider un monde encore cohérent. Une
annulation, une réentrance ou la perte des epochs du propriétaire invalide son
planning. Aucun de ces cas ne retire un reçu inconnu ou une commande déjà engagée.
La proposition conservée exige toujours les contrôles physiques d'admission.

Le report recherche et `copyPath` restent canoniques. `smoothing` est le dernier
snapshot de préparation PUBLIÉ, pas un certificat vivant ; la prochaine réparation
le remet à zéro. `sequence` décrit la nouvelle proposition. Le travail de l'appel
inclut deux scans de métadonnées réservés avant commit, distincts des crédits du
compilateur dans `report.statistics.work`.

Le service `NavigationBuilder::smooth` reste disponible pour les séquences
fournies directement par l'hôte, y compris leurs requêtes d'endpoints. Les owners
de planning préparent déjà leurs endpoints résolus sans ces requêtes.
[Studio consomme désormais ce flux](studio.md#studio-smoothing), avec permissions
de profil et inspection du candidat réellement exécuté. Le suivi piloté par
steering reste dans T16 ; aucun menu ne l'annonce avant consommation réelle.
Contexte/sources/qualification : [publication par les propriétaires](kernel.md#owner-smoothing).

### Réalisation d'une vitesse à l'admission de phase

`MovementExecution` peut retenir une `MovementPhasePolicy` liée à la révision
exacte du guide. À begin/transition seulement, elle reçoit l'observation réelle,
l'index et le guide immuable, puis propose un endpoint (vitesse seule modifiable)
et un plafond de coût fini. Le noyau garde position/support/hostState, durée/corps,
événements et endpoint final, et appelle sa préparation physique complète.
Le snapshot de policy ne prouve ni application ni validité future ; seuls les
reçus et observations font progresser l'autorité. Pas de repli après refus,
nouvel appel sous reçu inconnu, retarget d'une phase engagée ou ID canonique
inventé depuis la nouvelle vitesse. Les corrections d'impulsion d'une phase
fixe restent résolues depuis l'état réel sous les tolérances déjà admises.
Fondements et preuves : [raccord d'admission](kernel.md#phase-admission-policy).
Ce point d'extension est disponible ; le suivi natif configurable, ses builders
et sa consommation Studio restent dans T16d.

### Couverture par intention — T16e/D43

Le [catalogue documentaire](steering_coverage.csv) associe une disponibilité
explicite à chacun des 126 IDs historiques, sans modifier le fichier utilisateur
ou en faire un enum ABI. Colonnes possédées : id, intent, family, placement,
mechanism, limitations, proof. Les familles/exigences restent ici ; les statuts
par entrée sont dans ce seul CSV, pas dans un second backlog.

- native : préférence implémentée/testée ; pas certificat de mouvement physique.
- composee : recette avec des mécanismes existants, limites et preuve explicites.
- hote : tactique/objectif appartenant à l'application ; ne signifie pas que tous
  ses services nécessaires sont déjà disponibles.
- differee : capacité absente ou insuffisamment qualifiée, sans succès supposé.

L'inventaire initial D43 comptait **9 natives, 6 recettes composées,
28 responsabilités hôtes et 83 différées**. Le CSV porte l'état courant.
Les quatre nouvelles primitives ont leurs [preuves de calcul/builder](kernel.md#steering-kinematic-targets)
et leur [réalisation physique dédiée](kernel.md#steering-realization) sur l'hôte de
forces Ground/Volume. Les oscillations de poursuite restent explicites ; ni suivi
stable, ni évitement, ni Studio interactif qualifiés par ces traces. La
[régulation relative T16f](kernel.md#steering-relative-range) ajoute RANGE/BAND
et la recette FOLLOW, avec limites de pas/bande souple et qualification distincte.
Les recettes BRAKE/COAST/
LIMIT_SPEED réutilisent la régulation existante ; PATH_FOLLOW compose le service
de suivi et l'autorité ; RETURN_HOME exige un but home explicite de l'hôte et
la navigation vers ce but. Aucune factory/fichier alias pour chaque recette.
S01/S05–S06/S82 fondent la répartition des responsabilités. L'inventaire
compte les intentions et le [tableau des rôles](#steering-role-compatibility)
décrit leurs combinaisons. Les preuves de chaque entrée indiquent ce qui a
été réalisé pour l'orientation, l'évitement et les autres familles.

<a id="corridor-route-objectives"></a>

## Objectifs de corridor et extensions C++

`profile.routing().preference(...)` accepte une `MovementRouteSelection`.
Pour un mode intégré, passer une `MovementRoutePreference` avec les valeurs
de l'application. Pour un mode propre à l'application, passer un
`std::shared_ptr<const MovementRouteObjective>`. Le profil conserve cet
objectif après la destruction du builder. Chaque score doit être fini,
positif ou nul, et reproductible à révision identique. La recherche le
rejoue sur les phases préparées avant de publier la proposition.

| Mode intégré | Objectif à minimiser |
| --- | --- |
| `fastest` | Durée totale des phases |
| `clearance` | Déficit de dégagement relatif à la cible, pondéré par la durée |
| `balanced` | Durée totale plus déficit pondéré avec le coefficient du profil |

Chaque formule vit dans son propre `.cpp` sous `planning/movement/algorithms/`.
Les modes avec marge demandent à l'hôte une borne inférieure sur le
dégagement du corps balayé contre les obstacles pertinents. Les offres
physiquement refusées restent exclues pour tous les modes. Le score
additif mesure le parcours entier et sature à la marge cible. Le lissage
doit conserver ou améliorer ce score avant de remplacer une séquence.
Les coûts des modèles restent disponibles pour l'exécution.

Les registres C++ de recherche, de réparation, de lissage et de steering
continuent de recevoir des stratégies nommées par l'application. Le DSL
sélectionne la clé ou la recette qui les compose selon la famille.

En Java, `routing().preference(CorridorPreference.fastest())` sélectionne
le calcul natif de durée. Les modes intégrés sont aussi disponibles
dans les sections communes et dans les demandes qui disposent de la
permission `ROUTE_PREFERENCE`. La provenance de chaque sélection
est relue depuis le profil C++, y compris pour la configuration de
réparation. JNI 115 adapte la valeur pendant la résolution du profil
ou de la demande. Le classement des arcs reste dans le noyau.
JNI 116 permet à un hôte Java de fournir une mesure en implémentant
`MovementValidator.routeClearance()`. `GroundHost` et `VolumeHost` héritent
de ce contrat. Le monde de planning capture le fournisseur. Chaque appel
reçoit le candidat prêt et une `MovementTrajectory` empruntée sous le
crédit et la mémoire de l’appel natif. L’hôte peut borner des sous-intervalles
pour couvrir tout le corps et doit déclarer la couverture manquante.
Un monde dépourvu de fournisseur rend les modes de marge indisponibles.
Le mode rapide n’appelle pas le fournisseur de mesure.

Les contrats C++ de score personnalisé et de mesure empruntent désormais
la même trajectoire bornée que la préparation. Le noyau conserve le
classement et le contrôle du lissage. Le test Java Windows ouvre deux
itinéraires sol physiquement distincts selon le mode. Il exerce également
l’expiration de la vue, l’épuisement du crédit malgré un retour positif,
une mesure invalide, une couverture manquante et l’exception de l’hôte.
JNI 117 étend la sélection Java avec `new CorridorObjective(scorer)`.
`profile.routing().preference(...)` et `NavigationSections.builder()`
acceptent l'objectif et les modes intégrés. Les profils et les sessions
partagent le scorer capturé. La restitution du choix conserve l'identité
du descripteur Java, y compris pour la configuration de réparation. Le
plafond d'entrée borne les nouveaux contrôles de score séparément de la
conversion temporaire. Le rappel reçoit la même trajectoire empruntée et
les refus de requête précèdent la capture du scorer.

```java
profile.routing().preference(new CorridorObjective(
    (candidate, trajectory) -> new CorridorObjective.Score(
        MovementStatus.READY, candidate.phase().duration())));
```

Cet exemple reproduit l'objectif de durée. Un hôte peut consulter
`trajectory.bounds(begin, end)` et débiter ses requêtes avec `consume()`.
Le même candidat et les mêmes révisions doivent toujours produire le
même score. Le noyau refuse les scores négatifs ou non finis.

Quatre contrats Java ciblés passent sous Windows et sous Linux avec
`-Xcheck:jni`. Ils couvrent la composition avec trajets distincts, les
sections de demande, les profils de demande et la compatibilité de la
bibliothèque native. Le contrôle Linux utilise le JAR 117 et un build
local temporaire des bibliothèques et des deux sondes de compatibilité.
Le test d'objectif personnalisé ferme les profils avant le calcul,
contrôle l'identité dans la réparation et exerce les refus de budget,
de score négatif ou non fini et d'exception hôte.

[Studio](studio.md#studio-corridor-preferences) mesure le dégagement sur
ses scènes et sélectionne les mêmes objectifs natifs.

Les 13 tests natifs ciblés passent sous Windows et sous Linux. La
validation Linux recompile les unités modifiées avec les commandes
de l'arbre configuré et relie les tests à son archive existante. Elle
couvre le choix entre deux corridors, le score fourni dans le DSL,
les refus, le lissage et LPA*.

[OMPL, objectifs composables](https://ompl.kavrakilab.org/optimalPlanning.html) ·
[Nav2, coûts et marges](https://arxiv.org/abs/2401.13078) ·
[Detour, requêtes de marge](https://recastnav.com/classdtNavMeshQuery.html).

### Référence locale avant la projection du corridor

Le 17 novembre 2026, à la révision `a13c1a474` sur Windows x64
(Ryzen 7 7735HS, MinGW GCC 13.1, CMake Release), le pilote
`rgn.navigation-contracts profile 25` a
exécuté 20 séries séparées après un échauffement de cinq paires. La
préférence est désactivée. Chaque série effectue 25 paires sol/volume,
incluant la préparation des scènes, la planification et l'exécution
physique, pour 3 910 925 crédits de navigation, 46 075 crédits de
physique et 5 500 pas. Les compteurs sont identiques sur les 20 séries.

| Mesure par série | Valeur |
| --- | ---: |
| Minimum | 513,7 ms |
| Médiane | 559,1 ms |
| p95, rang empirique | 620,7 ms |
| Maximum | 636,3 ms |

La mesure inclut le lancement du processus et utilise `Stopwatch`
hors instrumentation. La commande `rgn.navigation-contracts resources`
mesure séparément l'allocation native sur une fixture de composition
courte. Elle rapporte 98 crédits, 10 allocations, un pic de 272 octets
pour l'assemblage et 592 octets retenus pour la séquence. La latence
de référence concerne le noyau et son hôte de test, avec un build
réutilisable dans `build/gradle/products/rgn-kernel/native/WindowsRelease`.

<a id="corridor-scale-benchmark"></a>

### Croissance du graphe physique de corridor

`rgn.navigation-contracts profile-corridor <model|fastest|clearance>
<sections> <répétitions>` relie les sections au sein d'une même recherche.
Chacune propose deux branches valides au moteur physique. Les durées
sont identiques en `model` et `fastest`. `clearance` choisit les branches
plus longues dont la marge atteint la cible. Le dégagement de la fixture
est fourni par arc à coût constant. La [mesure géométrique de Studio](studio.md#studio-corridor-preferences)
constitue un banc distinct.

Mesure Windows x64 Release, Ryzen 7 7735HS et MinGW GCC 13.1.
Un échauffement par variante précède 20 séries à ordre alterné. Chaque
série totalise 512 sections, avec 64, 8 ou 1 recherche selon la taille du
graphe. Le chronomètre natif couvre l'ouverture du plan, la recherche et
la préparation physique. Il commence après la construction de la source.
Les crédits et allocations incluent également cette construction.

| Sections par recherche | Coût du modèle, médiane / p95 | Durée, médiane / p95 | Dégagement, médiane / p95 |
| ---: | ---: | ---: | ---: |
| 8 | 8,10 / 9,30 ms | 8,30 / 9,22 ms | 8,19 / 9,36 ms |
| 64 | 8,71 / 11,51 ms | 8,59 / 9,58 ms | 8,82 / 11,45 ms |
| 512 | 8,26 / 11,07 ms | 8,28 / 10,00 ms | 8,22 / 9,44 ms |

Compteurs pour une recherche de 512 sections, soit 1 537 états déclarés
et 2 048 arcs. Les trois variantes retiennent 221 264 octets pour la source
et 524 368 octets au total une fois le plan prêt. Le pic des allocations
suivies atteint 696 432 octets dans les trois variantes, contre 10 992
octets à huit sections. Ces mesures excluent le RSS, la JVM et le stockage
temporaire des entrées du banc, détenu avant la capture de source.

| Mode | Crédits | États développés | Allocations suivies | Pic de recherche |
| --- | ---: | ---: | ---: | ---: |
| Coût du modèle | 70 155 | 1 536 | 1 556 | 142 024 o |
| Durée | 73 227 | 1 536 | 1 556 | 142 024 o |
| Dégagement | 62 987 | 1 024 | 1 565 | 252 392 o |

Choisir la durée ajoute six crédits de score par section avec la même
séquence et les mêmes tailles d'allocation. Le dégagement change à la
fois le parcours, les expansions et le pic propre à la recherche. Les
médianes proches concernent cette source à deux branches. Les sept
régressions de configuration, validité et corridor passent en Release.

[Google Benchmark, répétitions et ordre alterné](https://google.github.io/benchmark/user_guide.html#running-benchmarks) ·
[FlameGraph, attribution CPU](https://www.brendangregg.com/flamegraphs.html) ·
[Oracle, mesure séparée de la JVM](https://docs.oracle.com/en/java/javase/25/troubleshoot/diagnostic-tools.html#flight-recorder).

<a id="corridor-jni-callback-cost"></a>

### Coût du scorer Java à trajet identique

Le pilote `rgn.ProfileCompositionContract <bibliothèque> profile-corridor
96 20 12` compare le mode intégré de durée et `CorridorObjective` avec le
même score. Il contrôle l'égalité de toutes les phases, y compris la durée,
le coût physique et les états aux bornes. Le chronomètre et le compteur
d'allocations couvrent la préparation d'un plan ouvert. Le contrôle des
phases et la fermeture se font en dehors de cette fenêtre. Chaque série
de douze plans compte 1 068 scores Java et autant de crédits supplémentaires.

Le profil d'allocations JFR sur le JAR de référence place
`RequestWorld.metadata()` à 26,05 % du poids échantillonné. Le monde de
requête publie maintenant une paire immuable révision–gravité à sa création
et à chaque révision acceptée. Les lectures du thread propriétaire réutilisent
cette paire en O(1). Une lecture garde sa révision même si un nouvel objet
est publié ensuite. Un cache général de callbacks devrait aussi traiter les
mondes applicatifs évolutifs. Cette optimisation s'applique au seul monde
interne de requête, qui possède déjà la publication de ses révisions.

L'essai d'arène Java créée à la première allocation de scratch donne les
mêmes octets de tas en régime établi que la référence sur les trois JVM du
comparatif. Le lot retient la publication de métadonnées immuables.
La durée de vie de scratch continue d'être contrôlée par une arène confinée.

Le comparatif final utilise la même DLL Release (MinGW GCC 13.1) sur
Windows x64, Ryzen 7 7735HS, JDK 25.0.1 et G1 avec un tas fixé à 256 Mio.
Trois paires de JVM partent du JAR `712da591d` et du JAR avec les seules
métadonnées immuables. Chaque JVM échauffe 96 plans par mode, puis alterne
20 séries de douze plans. La première version du JAR exécutée alterne
aussi entre les paires.

| Objectif | Octets alloués par série avant → après | Plage des médianes avant → après | Plage des p95 avant → après |
| --- | ---: | ---: | ---: |
| Durée native | 1 352 544 → 754 368 | 118,3–125,7 → 83,6–123,9 ms | 139,0–146,2 → 97,0–139,7 ms |
| Durée fournie en Java | 1 924 992 → 1 326 816 | 131,9–144,0 → 93,5–143,1 ms | 152,0–165,6 → 149,5–166,7 ms |

Chaque plan alloue 49 848 octets de moins sur le thread Java propriétaire.
Changer uniquement le scorer ajoute 89 appels, 89 crédits et 47 704 octets
par plan, soit 536 octets de tas par appel. La série consomme 2 836 260
crédits en mode natif et 2 837 328 avec le scorer Java, avant comme après.
Les timings varient selon la JVM. La mesure de tas exclut la mémoire
native, la résidence du processus et les allocations d'autres threads.

Sous Windows, composition et demandes par sections, réparation Ground
avec LPA*, D* Lite et D*, trajectoires (bornes, ressources, consommateurs)
et propriété du lissage JNI passent avec `-Xcheck:jni`. La demande par
sections vérifie la publication des révisions du monde de requête. Les
catégories du noyau et la [mesure du modèle de frame Studio](studio.md#studio-corridor-preferences)
complètent la qualification de U29.

[JDK, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[JLS, valeurs des records](https://docs.oracle.com/javase/specs/jls/se25/html/jls-8.html#jls-8.10) ·
[C++ Core Guidelines, mesurer les gains](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-performance).

Le [compteur du JDK](https://docs.oracle.com/en/java/javase/25/docs/api/jdk.management/com/sun/management/ThreadMXBean.html#getCurrentThreadAllocatedBytes())
mesure le tas alloué. Les [séries alternées](https://google.github.io/benchmark/user_guide.html#random-interleaving)
atténuent les effets d'ordre et le [profil d'allocations](https://www.brendangregg.com/flamegraphs.html)
sert à attribuer le coût avant la comparaison hors instrumentation.

<a id="canonical-destination-ranking"></a>

## Classement de destinations canoniques

`rankDestinations` reçoit l'origine, une révision attendue et des candidats
identifiés sur un graphe canonique. L'application peut exclure un candidat ou
ajouter un coût terminal dans l'unité de l'objectif du graphe. Les cibles
accessibles sont classées selon la somme exacte du coût du trajet et du coût
terminal, puis selon l'identifiant. Les entrées exclues, absentes ou
inaccessibles suivent, classées par identifiant et sans coût publié.

Le noyau réutilise Dijkstra en sens direct. Il relève une distance lorsque
l'état est extrait de la file avec sa meilleure étiquette et s'arrête à la
dernière cible admissible atteinte. Une frontière épuisée classe les autres
cibles comme inaccessibles uniquement si le graphe déclare sa couverture
complète. Les arcs de `MovementSearchGraph` appliquent le modèle du corps
et la préférence de corridor. Le classement n'ouvre aucune exécution.
Un trajet vide correspond à l'état de départ fourni par l'appelant.

Le tampon appartient à l'appelant et reçoit le résultat complet après la
vérification des crédits et de la révision. Les dépassements, observations
mal formées et données manquantes laissent le tampon intact. Le quota PMR
couvre simultanément les candidats, la traversée et les coûts exacts qui
leur survivent. Le classement conserve O(C) entrées pour C candidats, plus
leurs coefficients exacts bornés. Le tri est en O(C log C) comparaisons
facturées et chaque extraction ajoute O(log C) comparaisons pour retrouver
les candidats du même état. Les callbacks physiques restent facturés
séparément avec le même budget.

Sur Windows Release, trois destinations distinctes par scène sont comparées
à trois recherches Dijkstra indépendantes, avec les mêmes objectifs de
durée et les mêmes coûts de trajet obtenus. Le pic PMR exclut la géométrie
et les tampons appelants. Le travail inclut la publication du classement.

| Scène | Expansions partagé / indépendant | Crédits partagé / indépendant | Pic PMR partagé / indépendant |
| --- | ---: | ---: | ---: |
| Ground | 2 / 3 | 398 / 546 | 664 / 400 o |
| Volume | 72 / 137 | 46 288 / 88 164 | 13 056 / 12 792 o |

Les quatre catégories ciblées couvrent l'ordre et les filtres, les sommes
exactes après arrondi, les refus atomiques et les parcours physiques.
Le test de graphe physique ferme aussi une destination avec un obstacle.
Les 17 contrôles ciblés passent sur Windows Release et sur Linux Debug.
La validation Linux relie les unités recompilées aux archives du build
existant. Les deux scènes y donnent les mêmes compteurs. Clang-tidy 22
analyse les six unités et tous les en-têtes modifiés, sans diagnostic.
Le coût mesuré du lot oppose moins d'expansions à la mémoire des candidats
présents simultanément.

[Dijkstra, distances définitives](https://doi.org/10.1007/BF01386390) ·
[Boost Graph, événement de sommet extrait](https://raw.githubusercontent.com/boostorg/graph/develop/include/boost/graph/dijkstra_shortest_paths.hpp) ·
[OMPL, objectifs additifs de mouvement](https://ompl.kavrakilab.org/optimalPlanning.html).

<a id="ranked-navigation-destinations"></a>

### Positions candidates dans le DSL C++

`context.agent(body).usingProfile(profile).in(world).from(start).rank(...)`
compare des `NavigationDestination` contenant un état complet, son domaine,
un identifiant, le filtre de l'application et son coût terminal. Les états
Ground utilisent le repère commun et les états Volume le repère local.
Le graphe utilise la composition et les mouvements sélectionnés du profil.
Il garde les candidats admissibles comme ancrages de l'itinéraire et
réutilise l'origine pour un candidat identique. Une position Volume en
dehors de la fenêtre ou dans une feuille connue bloquée est absente.
Un manque de couverture interrompt la requête.

`ranking.open(candidateId, revision)` ouvre un seul plan avec la source
classée, la stratégie statique du profil et le budget de travail d'origine.
Le plan reprend les ancrages intermédiaires du classement. Il utilise
l'assemblage, la préparation physique et l'admission ordinaires.
Les révisions du monde et du graphe sont vérifiées à la sélection.
Le plan possède la source après l'ouverture. Les lignes du classement
restent lisibles sur leur révision et la file de Dijkstra est déjà libérée.
Sans destination accessible, le résultat retient seulement ses lignes.

La préparation des C candidats ajoute O(C) entrées et visites de table
pour vérifier leur couverture. L'index des ancrages Volume est décrit
dans la section suivante. La composition
plafonne les nouveaux ancrages avec les ports déclarés. La table canonique,
la traversée de classement et la sortie partagent le plafond d'octets
de recherche. La génération garde ses propres plafonds, et l'ouverture
du plan conserve les budgets séparés de recherche et de préparation.
L'ouverture débite au plus une comparaison par candidat accessible pour
l'identifiant. Elle ne génère aucun second graphe. Les contrôles propriétaires
et la géométrie déjà partagée sont comptés séparément.

Un banc Ground atteint le candidat lointain en passant par l'autre candidat.
La même demande avec seulement le but lointain est inaccessible. Les bancs
Volume et mixtes vérifient la couverture, le coût choisi, les repères déplacés
et obliques, puis la conservation de la source après fermeture du contexte.
La matrice couvre aussi les quotas, le refus d'un but explicite et une
nouvelle révision du monde.
Les 21 contrôles ciblés passent sur Windows Release et sur Linux Debug,
où les unités concernées sont recompilées puis reliées aux archives
existantes. Le groupement des indicateurs rétablit le pic PMR du banc
canonique malgré la nouvelle information d'ancrage. Le pic reste de
664 octets au sol et 13 056 octets en volume pour trois destinations.

[Detour, parcours dans la topologie explorée](https://recastnav.com/classdtNavMeshQuery.html) ·
[OMPL, identités et propriété du graphe](https://ompl.kavrakilab.org/classompl_1_1base_1_1PlannerData.html) ·
[C++ Core Guidelines, propriété partagée](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptr).

<a id="volume-destination-ranking-scale"></a>

### Montée en charge des destinations Volume

La source multi-port localise chaque ancrage et confirme ses bornes auprès
du fournisseur de feuilles sous la même révision. Elle publie un tableau
trié par identifiant opaque de feuille et ordinal de port. Les doublons
conservent leurs identités. Une position sur une face commune est liée à
la feuille choisie par le fournisseur. L'incidence sortante, l'incidence
entrante et les identifiants d'action gardent leur ordre. Le coût des
modèles et la validation physique restent ceux du graphe d'origine.

Pour A ancrages et Q ancrages dans une feuille, la découverte passe d'un
balayage de A positions suivi de localisations à O(log A + Q). La
construction utilise O(A) mémoire retenue sous le quota de la source
et O(A × (L + C + log A)) travail, où L et C sont les coûts d'accès par
point et par identifiant. Une preuve d'ancrage exacte est réutilisable
pendant la révision. Les entrées et sorties d'une feuille très peuplée
peuvent toujours produire O(Q²) arcs au cours d'une traversée complète.
Le modèle peut attribuer à ces arcs des coûts et des faisabilités
distincts. Les supprimer changerait les résultats.

Un tableau proportionnel aux cellules supposerait des identifiants denses.
Une table de hachage ajouterait un stockage creux et une borne de
recherche dépendante de la distribution. Le tableau trié traite les
identifiants opaques avec une borne déterministe. La vue géométrique
bas niveau conserve son usage emprunté sans allocation d'index. La
source de mouvements multi-port prépare son index dans son propre quota.
[Kalojanov et al., regroupement trié par identifiant de cellule](https://javor.me/data/two_level_grids.pdf) ·
[CGAL, localisation dans une feuille d'Orthtree](https://doc.cgal.org/6.1.2/Orthtree/classCGAL_1_1Orthtree.html) ·
[Boost.Container, stockage ordonné contigu](https://www.boost.org/doc/libs/develop/doc/html/container/non_standard_containers.html).

Le pilote Release `rgn.movement-graph-contracts profile-volume-ranking
<clustered|spread> <8|32|64> 3` compare chaque coût à celui d'un Dijkstra
direct sur le même graphe. Le volume a des feuilles de tailles inégales.
Les mouvements, le corps, les états, les horizons et les quotas sont
identiques. Le jeu groupé place toutes les cibles dans une feuille. Le
jeu réparti les distribue dans le volume. La référence est `0bfb6d67a`,
avec les deux unités de Volume antérieures reliées au même pilote.

Sur Windows x64, Ryzen 7 7735HS et GCC 13.1 MinGW Release, quatre blocs
alternent l'ordre référence/index. Chaque bloc écarte un échauffement
puis mesure trois répétitions. Le temps de construction est mesuré
séparément. Chaque case donne médiane et p95 empirique du classement,
en microsecondes. Les quotas et les coûts obtenus sont identiques.

| Distribution | Cibles | Temps réf. | Temps index | Crédits réf. | Crédits index | Pic du classement |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Groupées | 8 | 226 / 279 | 210 / 516 | 2 341 | 2 035 | 3 848 o |
| Groupées | 32 | 2 714 / 3 104 | 2 442 / 3 830 | 32 260 | 28 034 | 14 968 o |
| Groupées | 64 | 10 090 / 12 922 | 9 495 / 11 403 | 130 927 | 114 349 | 29 848 o |
| Réparties | 8 | 866 / 1 393 | 839 / 918 | 14 542 | 14 129 | 7 816 o |
| Réparties | 32 | 1 506 / 2 137 | 1 456 / 1 858 | 23 523 | 20 753 | 12 392 o |
| Réparties | 64 | 2 226 / 2 731 | 2 009 / 2 458 | 34 615 | 27 015 | 19 992 o |

À 64 cibles, l'index ajoute 1 096 octets retenus à la source et sa
construction prend une médiane de 15 à 20 µs. Le pic de recherche et
le nombre d'allocations de recherche restent identiques pour chaque
entrée. Le p95 des petits lots groupés varie. Avec l'index, les 64
recherches indépendantes coûtent 3 669 824 crédits et 297,3 ms en
médiane pour le lot groupé, puis 976 620 crédits et 83,2 ms pour le lot
réparti. Le classement garde un pic de recherche plus élevé que leur
exécution en série, qui culmine à 24 216 et 14 360 octets respectivement.
Les allocations PMR du classement et des recherches indépendantes
valent respectivement 664 et 24 288 pour le lot groupé, puis 1 609 et
58 170 pour le lot réparti. Les chiffres excluent la géométrie commune,
le transport et les contrôles de taille fixe.

Les 29 contrôles natifs ciblés passent sous Windows Release. Les 26
contrôles Linux réemploient les archives de l'arbre Debug et relient
les unités recompilées. Les sept contrôles Studio Release exercent
la sélection Ground, Volume et mixte ainsi que les régressions
directes de ressources, de corridor et de couverture. Les cinq
contrôles Java sur le noyau Release relié passent avec `-Xcheck:jni`,
dont la sélection mixte, les quotas et la réentrance.

<a id="ranked-destinations-java"></a>

### Classement et choix en Java

Avec JNI 118, `AgentPlanRequest.rank(revision, candidates, maximumWork)`
transmet les états typés à l'implémentation C++. `DestinationRanking`
rend les lignes dans leur ordre natif, les coûts conditionnels, les
révisions et les compteurs. Les identifiants Java conservent leurs
64 bits. La liste est immuable et peut être lue après fermeture.
`ranking.open(id, revision)` conserve les règles du thread propriétaire.
Il transfère le plan natif, sa mémoire et son budget d'origine. Ce plan
peut préparer et admettre le mouvement après fermeture de la requête, du
contexte et du classement.

Le quota d'entrée couvre une révision et les descripteurs C++ des
candidats. Le binding contrôle la taille avant la copie Java et contrôle
de nouveau le tableau reçu. Pour C lignes, le décodage et la publication
utilisent O(C) travail et stockage, ainsi qu'un nombre constant de
références JNI vivantes en dehors du tableau. La liste Java enveloppe
le tableau de sortie sans recopier ses références. Le PMR agrégé du futur
plan couvre la conversion et le calcul. Le budget commun facture un
crédit d'entrée et un crédit de sortie par ligne, en plus du noyau et
des services hôtes. Les allocations JVM et les contrôles fixes sont hors
de la mesure PMR. Sans ligne accessible, le binding libère la mémoire
native de sélection.

Les quatre catégories ciblées couvrent le parcours mixte et l'ordre,
le transfert de propriétaire et les restrictions de thread, les limites
exactes de travail et de mémoire, puis les causes hôtes et la réentrance.
La publication de 1 024 lignes exerce les références locales sous
`-Xcheck:jni`. Une unité de crédit manquante au moment de la publication
refuse l'ensemble des lignes. Les tests de régression vérifient aussi
les repères du DSL, la durée de vie de la requête existante et le refus
des bibliothèques antérieures ou dépourvues de révision.
Les sept contrôles passent avec le JAR et `-Xcheck:jni` sous Windows
Release et Linux. La validation Linux recompile les unités dépendantes
dans un emplacement temporaire, réutilise les autres objets et vérifie
le lien sans symbole non résolu. Clang-tidy 22 analyse les trois unités
JNI et tous les en-têtes modifiés, sans diagnostic.

[Spécification JNI, références locales](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#global-and-local-references) ·
[Android NDK, transfert groupé à la frontière JNI](https://developer.android.com/ndk/guides/jni-tips#general-tips) ·
[C++ Core Guidelines, transfert de propriété unique](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-unique).

<a id="partial-static-navigation"></a>

## Trajet partiel avec maintien validé

Le profil C++ active cette option avec `routing().partialRoute(...)`.
La section prend un mode, un modèle hôte de maintien, sa durée et la
progression minimale vers le but. Le mode choisit la déconnexion
établie, la couverture incomplète à l'épuisement ou les deux. Le
profil et la requête autorisée peuvent remplacer la section entière.
Le mode `disabled` permet de désactiver une politique héritée.

Le plan privilégie la route complète. Après épuisement, A* et
Dijkstra peuvent sélectionner un état stationnaire atteint. Ils
comparent la distance restante, le coût exact de trajet puis
l'identifiant de l'état. Le candidat doit avancer par rapport au
départ. Le modèle de maintien doit être sélectionné pour la durée
choisie lorsqu'un profil utilise le catalogue. Le préparateur
physique vérifie le corps et les contacts sur toute la phase.
Une enveloppe réduite au point d'arrêt prouve la translation nulle
pendant le maintien. Les impulsions et les changements d'état aux
extrémités sont refusés.

`NavigationReport.partialRoute` expose le but demandé dans le repère
de planification, l'état d'arrêt, la cause et le coût du préfixe.
`search` conserve l'issue du but complet. La séquence préparée se
termine à l'arrêt et inclut le maintien. Son coût inclut cette phase.
Le mode ordinaire d'exécution valide et observe la séquence. Il
transmet l'arrivée du corps au terme de cette séquence. L'appelant
lit `partialRoute` pour distinguer ce terme du but demandé.

Pour N enregistrements atteints et L étapes retenues, la sélection
parcourt O(N) enregistrements avec O(1) stockage supplémentaire.
Le parcours du parent et la copie de L étapes réutilisent la table
et le tampon de chemin sous les quotas originaux. Les appels hôtes,
la préparation et le coût des tables de hachage sont comptés séparément.
La validation de maintien ne s'exécute que pour les arrêts qui peuvent
améliorer la sélection. Les ressources et les révisions restent
vérifiées avant publication.

Les 38 contrôles ciblés passent sous Windows Release. Les 18 contrôles
Linux recompilent les unités concernées et réemploient les archives
existantes. Le banc applique les forces jusqu'au maintien et à la
libération d'autorité. Il refuse aussi une excursion qui revient à une
position identique. Pour la route complète du banc, l'option active
conserve les mêmes crédits et le même pic mémoire de recherche.

### Couverture incomplète avant ou pendant la recherche

Sous option de données manquantes, A* et Dijkstra écartent tous les
arcs d'une expansion qui retourne `missingData`. Un nouveau successeur
sans état disponible n'entre pas dans la table des parents. La recherche
poursuit les branches couvertes sous le même crédit. Leur épuisement
conserve la cause de couverture manquante. Un trajet complet peut encore
atteindre le but. Son rapport signale alors `search.incompleteCoverage`,
et son coût porte sur le sous-graphe découvert.

Le fournisseur Volume contrôle le but avant la construction de la
source. Selon le mode demandé, un but hors fenêtre ou inconnu ouvre une
recherche sans ancrage terminal, avec la cause de couverture manquante.
Une feuille connue bloquée permet la cause de déconnexion. Le même
volume et les mêmes règles d'admission restent en vigueur. La composition
mixte transporte le but en conservant ses contrôles de précision, même
quand le fournisseur ne peut lui attribuer de sommet.

L'option utilise le tampon des voisins existant et un indicateur de
taille fixe. Le contrôle d'un but Volume inclut au plus une localisation
sous les quotas du fournisseur. La preuve conserve des arcs issus
d'expansions complètes et rejoue leur validation physique. Les erreurs
de révision et de ressources conservent leurs refus. Un départ
indisponible empêche la construction d'une preuve.

Les 50 contrôles ciblés passent sous Windows Release. Les 25 contrôles
Linux recompilent les unités concernées à partir de l'arbre configuré.
La sélection compare un but Volume hors fenêtre, une feuille inconnue
et une feuille bloquée. Les cas mixtes traversent une jonction et
vérifient le but dans les repères translaté, cardinal et oblique.
Les bancs A* et Dijkstra exercent aussi le rejet des arcs provisoires,
le contournement jusqu'au but et le refus d'un départ sans état.

Le préfixe utilise sa séquence exacte, avec refus explicite de lissage
et de suivi adaptable. `takeSequence()` refuse ce transfert sans les
métadonnées de reprise. `execution()` transfère la séquence et son but.

[Detour, fin partielle d'une recherche de topologie](https://recastnav.com/classdtNavMeshQuery.html) ·
[OMPL, distinction des résultats exacts et approchés](https://ompl.kavrakilab.org/structompl_1_1base_1_1PlannerStatus.html) ·
[Nav2, planification partielle optionnelle et dernier but atteint](https://docs.nav2.org/rolling/configuration_and_development/migration_guides/kilted/Kilted/#partial-paths-from-planner-server).

<a id="partial-navigation-resume"></a>

### Reprendre après l'arrêt observé en C++

`ExecutionPhase::completed` confirme que la séquence du préfixe et du
maintien a été appliquée. `arrival()` reste vide. Une fois le reçu final
validé, sans commande en attente ni propriétaire du corps, le noyau
expose la preuve via `NavigationPartialContinuation::capture(execution)`.
La vitesse observée doit être dans la tolérance d'arrêt de l'exécution.
Une preuve ne conserve ni le plan, ni le monde, ni l'ancien crédit.

`context.agent(body).resume(continuation, observation, connector)` prépare
la demande de reprise. Le DSL utilise `open()` avec le crédit fourni, puis
`execution()` avec une nouvelle identité d'autorité.
`from(domain, state)` peut spécifier l'ancrage canonique du départ. Il
est nécessaire pour reprendre depuis un domaine Volume composé. À
révision identique, l'observation doit confirmer le même état physique
sans propriétaire. Une révision plus récente du même monde exige un
nouvel échantillon et un connecteur préparé sous le nouveau crédit.
Le but conserve les coordonnées soumises dans son domaine d'origine.
Le noyau revérifie sa position et son état dans le repère
commun et refuse une projection qui changerait la destination.

Le plan retient un seul bloc de taille fixe quand la politique partielle
est active. Ce contrôle figure dans `NavigationReport::controlBytes`.
Il est libéré pour un résultat complet et partagé lors de la capture
d'une reprise. L'admission et l'application restent explicites.

Les tests ciblés passent sous Windows Release (41) et sous Linux (15).
Ils couvrent la reprise physique après publication de la nouvelle
couverture, les refus avant confirmation et la conservation du but dans
les repères translaté, cardinal et oblique.

[Nav2, distinction du dernier point d'un résultat partiel](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/bt_plugins/actions/ComputePathThroughPoses/) ·
[MoveIt, acquisition de l'état actuel et de la scène](https://moveit.picknik.ai/main/doc/concepts/planning_scene_monitor.html) ·
[ROS REP 105, continuité et conventions des repères](https://reps.openrobotics.org/rep-0105/).

<a id="partial-navigation-java"></a>

### Trajet partiel et reprise dans le DSL Java

JNI 119 expose `PartialRoutePolicy` dans `profile.routing().partialRoute()`
et `NavigationSections`. L'application fournit un modèle de maintien
capturé depuis son catalogue et choisit le mode, la durée et le progrès
minimal. Le modèle reste ouvert jusqu'à la résolution. Le profil partage
ensuite le modèle natif. Une requête doit disposer de `PARTIAL_ROUTE` pour
remplacer la politique. L'inspection indique l'origine et la révision du
modèle capturé.

`NavigationPlan.report().partialRoute()` copie le but initial, l'arrêt
proposé, la cause et le coût du préfixe en repère commun. Le rapport
projette aussi le diagnostic natif `incompleteCoverage()`. Après le reçu
final du maintien, `MovementExecution.partialStop(limits)` publie une
preuve fermable. La copie `info()` reste lisible après fermeture. Le
constructeur de ces faits n'ouvre aucune autorité.

`AgentPlanRequest.resume(proof, observation, connector, limits)` capture
la preuve pour le but initial. Le plan suivant consomme le crédit fourni
à `open()`. Le connecteur et les contrôles de fraîcheur empruntent le
même chemin que `afterStop()`. Le propriétaire JNI de preuve alloue un
contrôle de taille fixe et partage le but en O(1), hors copies JVM.
Le contrôle natif commun aux deux preuves occupe 176 octets dans le
banc Windows x64. Ce chiffre exclut le but partagé et les objets JVM.

Les requêtes brutes conservent les règles d'épuisement de leur
fournisseur Java. Les deux opérations C++ de préfixe et l'option d'expansion
incomplète sont classifiées par les générateurs comme des mécanismes du
planificateur natif. Les cinq manifestes de projection sont régénérés.

Les trois contrats U28 et leurs régressions passent sous `-Xcheck:jni`,
15 sous Windows Release et 10 sous Linux. Le trajet Volume atteint le
but initial après extension de la couverture et fermeture de l'ancien
plan. Les tests vérifient aussi la priorité de la politique, la propriété
du modèle, les limites de preuve et de reprise et la compatibilité JNI.
Le banc Linux relie les unités modifiées aux objets configurés réutilisables
dans un répertoire temporaire, avec les en-têtes javac 119 vérifiés.

<a id="partial-navigation-scale"></a>

### Coût d'un trajet partiel U28

Le banc Release Windows x64 `rgn.navigation-contracts profile-partial <disabled|exact|missing-data> <états> 21`
compare trois modes avec un échauffement par série. Les trois parcourent une
ligne de même taille et préparent le même nombre de phases. Dans le troisième
mode, une expansion signale la couverture manquante et la dernière phase de
déplacement est remplacée par le maintien. L'hôte confirme la pose terminale.
La construction du scénario est exclue du chronométrage. Les octets et
allocations du tableau proviennent de la ressource PMR du test. Le bloc de
contrôle fixe est compté séparément par le rapport natif.

| États | Mode | Planification médiane / p95 (µs) | Exécution médiane / p95 (µs) | Crédits de planification | Pic PMR (o) | Allocations PMR | PMR retenue (o) |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 16 | Désactivé | 62,2 / 91,6 | 218,4 / 374,7 | 670 | 6 992 | 24 | 4 440 |
| 16 | Complet, option active | 63,4 / 85,5 | 226,6 / 280,9 | 670 | 6 992 | 24 | 4 440 |
| 16 | Partiel | 65,8 / 73,5 | 217,4 / 225,1 | 703 | 6 960 | 23 | 4 440 |
| 64 | Désactivé | 266,9 / 294,2 | 952,4 / 1 237,3 | 2 782 | 29 264 | 74 | 18 648 |
| 64 | Complet, option active | 256,1 / 271,2 | 934,0 / 985,0 | 2 782 | 29 264 | 74 | 18 648 |
| 64 | Partiel | 261,1 / 293,7 | 921,4 / 1 035,1 | 2 911 | 29 232 | 73 | 18 648 |
| 256 | Désactivé | 1 280,2 / 1 810,3 | 4 568,1 / 7 281,1 | 11 230 | 118 352 | 267 | 75 480 |
| 256 | Complet, option active | 1 184,4 / 1 510,2 | 4 205,0 / 4 946,3 | 11 230 | 118 352 | 267 | 75 480 |
| 256 | Partiel | 1 124,9 / 1 262,0 | 3 797,4 / 4 248,5 | 11 743 | 118 320 | 266 | 75 480 |

Le trajet complet conserve des compteurs identiques avec ou sans option.
À 256 états, le partiel ajoute 513 crédits de planification (4,6 %) et
152 octets de contrôle rapportés (1 584 contre 1 432). Le pic de recherche
passe de 22 640 à 22 560 octets. Les trois modes exécutent 255 phases avec
28 039 crédits de navigation et 13 770 crédits physiques. La dispersion du
temps sur ce seul scénario limite les comparaisons de vitesse.

`PartialNavigationContract <bibliothèque JNI> profile-report 21` mesure
`NavigationPlan.report()` avec le même point terminal Volume. Ce relevé
utilise JNI 119 et le JDK 25, avec 4 096 lectures d'échauffement puis
21 lots de 256 lectures par mode.
La médiane / p95 par lot ramenée à une lecture est de 16,4 / 19,3 µs pour
le trajet complet et 22,3 / 27,7 µs pour le préfixe. Le compteur d'allocations
du thread relève respectivement 918 et 1 199 octets JVM par lecture. Cette
mesure inclut la projection native et la construction des objets Java.
Le banc isole la lecture du rapport de l'exécution physique. Le compteur
couvre uniquement les allocations JVM du thread appelant.

Une capture JFR séparée, limitée à 16 Mio, a relevé 49 événements
`jdk.ObjectAllocationSample` dans les piles du rapport JNI. Les objets
échantillonnés incluent les états et vecteurs de la séquence, les compteurs
de recherche et le snapshot interne. Le rapport public ne restitue qu'une
partie de ces données. Le compteur d'octets ci-dessus est mesuré hors JFR.
[Oracle, événements et analyse JFR](https://docs.oracle.com/en/java/javase/25/troubleshoot/diagnostic-tools.html).

`rgn.studio-journey profile-partial-frames <disabled|missing-data> 21`
compare le même déplacement Volume dans le même modèle Studio. Sous
Windows Release, les 840 frames de déplacement mesurées par mode donnent
une médiane de 1,20 µs et un p95 de 1,30 µs dans les deux cas. La mesure
inclut l'avancement CPU et la lecture du rapport. Elle exclut le maintien
final et le rendu. [Google Benchmark, statistiques de répétition](https://google.github.io/benchmark/user_guide.html#reporting-statistics) ·
[Oracle, compteur d'allocation par thread](https://docs.oracle.com/en/java/javase/25/docs/api/jdk.management/com/sun/management/ThreadMXBean.html) ·
[Brendan Gregg, interprétation des FlameGraphs](https://www.brendangregg.com/flamegraphs.html).

Sous WSL Debug, sept répétitions par mode à 256 états reproduisent les
crédits et compteurs mémoire du tableau. La capture CPU séparée utilise
`perf` 6.8.12 avec `cpu-clock:u`, 199 Hz, piles `dwarf,4096` et
`--max-size=16M`. Elle exécute `profile-partial missing-data 256 48`.
`perf script --no-inline` résout les symboles localement, puis les deux
scripts FlameGraph épinglés regroupent les piles. Le SVG d'environ 194 Kio
conserve les poids de période. Les 303 échantillons donnent environ 23,1 %
de poids inclusif à `MovementExecution::propose`, 26,4 % à
`ForceHost::submit`, 16,5 % à `prepareMovement` et 0,3 % à
`BestFirst::selectPrefix`. Les piles inclusives peuvent se recouvrir.
Ce profil localise les coûts de la fixture et s'interprète avec ses
compteurs. [FlameGraph CPU](evidence/u28-partial-route-cpu.svg).

<a id="java-plan-report-cost"></a>

### Lecture du rapport public Java

JNI 120 projette le rapport public en un appel au propriétaire du plan.
La projection partage les statuts et la conversion des trajets partiels
avec le diagnostic détaillé. Elle lit directement le nombre de phases,
le coût et la durée sur la séquence du propriétaire. Le binding conserve
ces trois valeurs scalaires pour la lecture après transfert. Le crédit,
le statut et la couverture sont lus à chaque appel. Le propriétaire
conserve ses contrôles de thread et propage les causes de callback.

Un cache de rapport entier risquerait de masquer un crédit partagé ou
une séquence modifiée. La projection spécialisée construit directement le
record public et garde un travail et une mémoire temporaire O(1) en taille
de chemin. Le diagnostic détaillé reste disponible aux opérations qui
l'exploitent. [JNI, références et exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[C++ Core Guidelines, mesure avant optimisation](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#per6-dont-make-claims-about-performance-without-measurements) ·
[Google Benchmark, variabilité des mesures](https://google.github.io/benchmark/user_guide.html#reducing-variance-in-benchmarks).

Le pilote `profile-report 64` a été exécuté dans trois JVM JDK 25 par
version sous Windows Release. Chaque série utilise 64 lots de 256
lectures par mode après 4 096 lectures d'échauffement. Le tableau donne
la médiane des trois valeurs relevées pour chaque métrique et chaque mode.
Le chronométrage est effectué hors JFR et `-Xcheck:jni`.

| Rapport | JNI 119 médiane / p95 (µs) | JNI 120 médiane / p95 (µs) | Octets JVM par lecture, 119 → 120 |
| --- | ---: | ---: | ---: |
| Complet | 16,29 / 24,12 | 1,75 / 2,34 | 876 → 60 |
| Partiel | 21,70 / 29,79 | 8,60 / 13,79 | 1 180 → 335 |

Les profils JFR séparés échantillonnent 49 allocations sur l'ancien
chemin et 8 sur le nouveau. JNI 120 échantillonne le rapport public et
les vecteurs et métadonnées du préfixe. Les événements d'échantillonnage
localisent les types alloués. Le compteur par thread fournit la comparaison
d'octets du tableau.

Les périmètres ciblés passent avec `-Xcheck:jni`, 17 contrats sous Windows
Release et 18 sous Linux. Ils exercent les plans complets et partiels,
les consommateurs Ground, Volume et régionaux, les faits conservés après
transfert, l'annulation, les refus d'accès et la compatibilité de la
bibliothèque. Le banc Linux relie les unités mises à jour avec les objets
configurés réutilisables. Les données du tableau proviennent du banc
Windows Release.

<a id="regional-streaming-plan"></a>

## Plan de streaming régional sous quotas

Le besoin exprimé le 20 novembre est de prolonger RGN sur les longs trajets et
les mondes dynamiques, avec un plan d'implémentation et des preuves mesurées.
Cette évolution applique U07–U11, U18, U25 et U31. Le
[backlog](../remaining.md) indique les lots qualifiés. Le noyau possède une
topologie régionale, le raffinement physique, les préfixes partiels, la
réparation et le rejeu coordonné.
Le fournisseur de régions est synchrone sur son thread propriétaire et distingue
`missingData` de `stale`. La topologie hôte porte des révisions et des ports
explicites. Elle ne certifie pas leur franchissement. Le pic physique du banc
est stable entre 12 et 128 fenêtres. Les chargements Ground à 128 fenêtres
comptent 70 840 530 crédits sur 85 739 840, une raison de mesurer ce poste
séparément du temps de recherche.
[Contrats régionaux](../modules/rgn-kernel/include/rgn/planning/regional_movement.h) ·
[Trajets partiels](#partial-navigation-resume) ·
[Banc et profilage existants](kernel.md#u07-performance-qualification).

### Lots de l'objectif Codex

| Lot | Travail et limite du lot | Critère de sortie |
| --- | --- | --- |
| 1. Référence et demande | Rejouer le fournisseur synchrone Ground/Volume avec un hôte déterministe. Vérifier où le raffinement connaît la région et la révision manquantes. Réutiliser les rapports si suffisants et compléter la demande observable au même point sinon. | Distinguer absence, donnée périmée et saturation. Aucune interrogation hôte supplémentaire sur un parcours déjà résident. Comparatif et scénarios rejouables. |
| 2. Résidence partagée | Ajouter un dépôt mémoire borné de résultats immuables derrière le fournisseur existant. Partager la géométrie indépendante du profil. Séparer les sources préparées si elles dépendent du corps, du modèle ou de la configuration. Garder le détail emprunté jusqu'à libération et n'évincer que les entrées libres. | Une seule construction pour une demande identique en cours. Révisions et profils incompatibles isolés. Dépôt, candidats en vol et détail retenu sous plafonds explicites, y compris si toutes les régions sont empruntées. |
| 3. Streaming automatique et budget par frame | L'hôte soumet les travaux via un exécuteur substituable. Prioriser la région attendue, précharger automatiquement le corridor annoncé et évincer le détail libre. Un passage du propriétaire applique les plafonds explicites de soumission, de publication et de travail partagés entre agents à chaque frame. | Acquisition du détail résident sans attente de worker. Les résultats en retard, annulés ou supplantés sont écartés. Sous pression, la spéculation cède devant la demande urgente. Vérifier la concurrence, les plafonds par frame, la saturation, le désabonnement et la fermeture. |
| 4. Révisions et exécution | Coalescer les régions sales sur une période configurée, avec barrière de révision sur les travaux en vol. Relier les mises à jour aux révisions et aux contrats de reprise existants. Garder la validation du monde courant et la même autorité d'exécution. | Fermeture puis réouverture à la frontière sans admission périmée. Le préfixe validé reste utilisable dans sa couverture. En cas de lacune persistante, l'autorité existante confirme l'attente ou l'arrêt au moyen de ses propres protections. |
| 5. Qualification et intégration | Exercer le même service sur Ground, Volume et leurs jonctions. Donner accès à la même composition par le DSL C++ et, si un nouveau contrat public est nécessaire, par une projection JNI groupée. Exposer les compteurs au banc et à l'inspection Studio. | Tests C++ et JNI ciblés, preuve A/B, périmètre et limites documentés. Si le binding change, remplacer `1.0.0` dans Maven Local après qualification des paquets qui l'alimentent. L'intégration applicative se fait côté RGN. |

Le chargement est une composition commune autour des services régionaux. Le
worker fabrique des valeurs ou des snapshots possédés dans une enveloppe propre.
Les `WorkBudget`, callbacks hôtes et sources mutables restent sur leur thread
propriétaire. La charge et le transfert de résidence passent par un propriétaire
explicite. La clé d'identité inclut le monde, la région, la révision et le contrat
qui influence le contenu. La publication revérifie la clé, l'intérêt courant et
la capacité réelle. Une entrée encore empruntée reste comptée même après retrait
du dépôt. Une demande spéculative ne renouvelle jamais le crédit du plan.
Un cache bloquant serait plus simple à exposer mais transférerait l'attente au
thread d'appel. Un cache par agent évite la synchronisation au prix du détail
dupliqué. Une publication directe du worker impose d'élargir les contrats de
threading et risque de mélanger deux révisions. Le plan retient un producteur
substituable et une publication ordonnée sur le propriétaire actuel. Les
structures de file et la politique d'éviction seront choisies après la référence,
avec leur complexité en temps, mémoire et contention documentée.
[LCM, préchargement et limites par frame](https://lcmnav3d.github.io/settings.html) ·
[Epic, streaming et génération locale](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[C++ Core Guidelines, transfert par valeur entre threads](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#cp31-pass-small-amounts-of-data-between-threads-by-value) ·
[Paper, instantané de chunk](https://jd.papermc.io/paper/26.1.2/org/bukkit/ChunkSnapshot.html) ·
[Koenig et Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf).

Le budget par frame demandé borne le travail admis par le passage du propriétaire.
Il est distinct du plafond de mémoire résidente et des crédits cumulatifs déjà
accordés au plan. L'hôte fournit l'instant du passage et les limites. Les travaux
restants demeurent sous les plafonds de file et de mémoire déjà réservés. Un
budget de travail coopératif permet de comparer et de rejouer les décisions.
Un plafond basé uniquement sur l'horloge dépendrait de la durée des callbacks.
Le temps réel du passage reste une mesure, avec la durée des appels hôtes
rapportée séparément. Le scénario de saturation mesure sur plusieurs frames la
priorité et le progrès des demandes urgentes.
[LCM, plafonds de génération et de requêtes par frame](https://lcmnav3d.github.io/settings.html) ·
[Epic, concurrence de génération](https://dev.epicgames.com/documentation/unreal-engine/navigation-mesh-settings-in-the-unreal-engine-project-settings) ·
[Detour, mises à jour incrémentales de tuiles](https://recastnav.com/classdtTileCache.html).

<a id="any-angle-search-plan"></a>

### Suite requise après le streaming — Theta* et Lazy Theta*

Mettre en œuvre U32 et qualifier les deux recherches any-angle, chacune dans son
fichier sous `planning/search/algorithms/` et chacune sélectionnable dans le
registre public puis dans le DSL. Partager les mécanismes de recherche utiles.
Commencer par une source Volume compatible. La source doit fournir un raccord
direct orienté, sous révision et quotas, avec une action exécutable et un coût
cohérent. Un test de visibilité ponctuel sert de filtre, puis le raccord est
préparé et vérifié pour le corps et le modèle. Theta* essaie le raccord parent
pendant la relaxation. Lazy Theta* diffère la vérification et corrige le parent
avant de s'appuyer sur un raccord refusé. Le raccordement d'une région à
l'autre exige une couverture continue issue des sources concernées. Les
états, les coûts et les crédits restent dans le contrat du solveur. Une
source arbitraire exige une capacité explicite pour fournir le raccord.
Comparer à A* suivi du lissage existant à géométrie et budgets égaux.
Les résultats publiés de Basic Theta* et Lazy Theta* portent sur des grilles.
Ils motivent les deux modes pour Volume. La qualité et le coût des raccords
avec un corps, une géométrie sparse et des coûts orientés seront mesurés dans
RGN. Pour l'utilisateur, le contrat porte sur les raccords exécutables et les
limites de travail, avec une qualité de trajet mesurée face à la référence.

Qualifier cinq catégories. Raccourci dégagé, obstacle qui oblige la correction
du parent différé, corps qui ne passe pas malgré la visibilité ponctuelle,
coûts orientés et profils, puis quota et révision pendant un contrôle. Relever
longueur, coût, requêtes de raccord, latence et pic mémoire. Décrire les
garanties dans les hypothèses retenues avant d'étendre les sources utilisables.
[Daniel et al., Theta*](https://arxiv.org/abs/1401.3843) ·
[Nash, Koenig et Tovey, Lazy Theta* en 3D](https://idm-lab.org/bib/abstracts/Koen10j.html) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[LCM, solveurs et lissage](https://lcmnav3d.github.io/core-concepts.html).

<a id="theta-star-volume"></a>

### Theta* sur le mouvement Volume

Le registre natif expose `searchAlgorithms::thetaStar` (`rgn.thetastar`).
La requête partage la file, les coûts exacts et les quotas best-first.
À chaque cible, elle compare le coût de l'arête ordinaire à celui du
raccord depuis le parent de l'état développé. Les étiquettes fermées
conservent leurs coûts et les actions de leurs enfants. La recherche
prend en compte les mouvements directionnels et les coûts du profil.
Une étiquette par état ne représente pas toutes les arrivées possibles
via des parents différents. Le résultat est un trajet exécutable dans
la révision de départ et sa qualité se mesure face à A* lissé.
[Basic Theta* et coûts non uniformes](https://s.aaai.org/Papers/JAIR/Vol39/JAIR-3912.pdf) ·
[Incremental Phi*, étiquettes et dépendances](https://ijcai.org/proceedings/2009/303) ·
[Comparaison des modes Volume chez LCM](https://lcmnav3d.github.io/core-concepts.html).

La source Volume encode les deux états canoniques et le choix de mouvement
dans une plage d'actions distincte, sous une borne d'identifiants annoncée
par le volume. Le codec utilise O(1) espace et opérations par action.
Un volume externe doit annoncer cette borne et le produit des capacités
doit tenir sur 64 bits pour offrir cette stratégie. Les alternatives auraient
été un cache de toutes les actions essayées, dont la taille dépend du nombre
de relaxations, ou une preuve renvoyée à la seule fin de recherche.

Le filtre du segment inspecte les feuilles de sa boîte englobante. Il
emploie des intervalles fermés élargis et écarte les cellules bloquées
ou inconnues qui peuvent toucher le segment. Un raccord encore possible
passe par la préparation commune du modèle, du corps et de l'objectif de
corridor. La construction finale relit et vérifie son action sous la même
révision. Le coût de la visibilité dépend des feuilles visitées. Une
traversée dont la boîte contient beaucoup de cellules latérales peut donc
demander plus de travail. Les sources dépourvues de raccord dirigé
retournent `unsupported` quand Theta* est sélectionné.
[Intersection d'une boîte](https://people.csail.mit.edu/amy/papers/box-jgt.pdf) ·
[Goldberg, inclusion et arrondis](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/core/stateValidation.html).

Windows x64 Release. Les 41 contrats ciblés incluent cinq nouveaux cas.
Le banc dégage un raccourci, force un détour, refuse le corps autour d'un
segment visible, compare des coûts orientés et vérifie les quotas et la
révision. Le DSL exécute une paire de parcours jusqu'au même but.
Les cinq régressions directes du streaming Volume et du parcours mixte
passent après réédition des liens. Le contrôle clang-tidy couvre les fichiers
C++ modifiés sans diagnostic de nommage.
Les cinq nouveaux cas passent aussi sur le noyau Linux x64.

| Détour Volume | Phases | Longueur des cordes | Coût physique préparé | Travail | Pic PMR (o) | Médiane / p95 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A* + lissage greedy | 3 | 27,109 | 22 | 107 914 | 23 472 | 5,960 / 7,962 |
| Theta* | 3 | 30,754 | 6 | 157 141 | 23 248 | 9,303 / 11,367 |

21 paires après échauffement. Le temps mesure l'ouverture et la préparation,
y compris le lissage du témoin. Le pic inclut la scène Volume de ce banc.
Le coût du modèle récompense ici les phases de courte durée. Theta* améliore
ce coût, avec davantage de travail et un détour géométriquement plus long.
Sur le cas dégagé `theta-actions`, la séquence passe de 4 à 1 action
et son coût de 8 à 2. Le travail de recherche et de relecture passe de
10 712 à 13 996 crédits pour un même pic de requête de 4 512 octets.
Theta* interroge 64 raccords et n'en retient qu'un dans cette séquence.
[Commandes et autres cas](../tools/test/DEVELOPMENT.md).

<a id="lazy-theta-star-volume-plan"></a>

### Lazy Theta* et raccords Volume à coût orienté

`rgn.lazythetastar` réutilise le best-first et le préparateur de raccords
de Theta*. Chaque étiquette conserve la meilleure arrivée déjà préparée
et au plus un parent provisoire issu d'un état développé. Le minorant du
coût supplémentaire est zéro, car le modèle hôte peut autoriser un
déplacement à coût nul. Le coût exact et la priorité de l'action restent
ceux renvoyés par le préparateur physique.

Au dépilement d'une hypothèse, le solveur prépare le raccord, retient
l'arrivée la moins coûteuse et réinsère l'état avec sa priorité confirmée.
Un refus de visibilité ou de mouvement conserve l'arrivée déjà validée.
Chaque insertion porte une identité qui écarte une entrée périmée même
quand son coût numérique est identique. L'expansion et la publication du
but ne consomment que des arrivées confirmées. Une vérification occupe un
créneau de la tranche de travail. Une révision périmée ou un refus de
ressources remonte par le contrat de recherche commun.

Une seule vérification de raccord par état borne le travail spéculatif.
Un candidat écarté peut avoir un meilleur coût réel. L'autre option,
conserver tous les parents rencontrés, ferait croître la mémoire avec
les relaxations. Pour V états atteints et Q entrées en file, le stockage
supplémentaire d'étiquettes est O(V) et chaque réinsertion coûte O(log Q)
opérations de tas, hors arithmétique exacte, croissance de la file et
préparation physique. A*, Dijkstra et Theta* conservent leurs étiquettes
compactes. Le choix exige une source à raccords orientés et préparés,
disponible sur les requêtes locales Volume qualifiées.
[Nash et al., validation différée et correction en 3D](https://idm-lab.org/bib/abstracts/papers/aaai10b.pdf) ·
[Daniel et al., coûts non uniformes](https://arxiv.org/abs/1401.3843) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[LCM, stratégie Volume](https://lcmnav3d.github.io/core-concepts.html).

Sur Windows x64 en Release, 21 mesures après un échauffement par scénario
utilisent les mêmes ancres, le même corps et les mêmes plafonds pour chaque
stratégie. Le pic désigne la mémoire comptabilisée par la recherche.

| Diagonale dégagée | Actions | Raccords vérifiés | Coût | Travail | Pic (o) | Médiane / p95 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A* | 4 | 0 | 8 | 10 712 | 4 512 | 1,253 / 1,373 |
| Theta* | 1 | 64 | 2 | 13 996 | 4 512 | 1,686 / 1,952 |
| Lazy Theta* | 1 | 28 | 2 | 11 230 | 5 952 | 1,238 / 1,348 |

| Navigation intégrée avec obstacle | Phases | Longueur | Coût | Travail | Pic (o) | Médiane / p95 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A* lissé | 3 | 27,109 | 22 | 107 914 | 23 472 | 5,939 / 7,662 |
| Theta* | 3 | 30,754 | 6 | 157 141 | 23 248 | 8,725 / 11,349 |
| Lazy Theta* | 3 | 30,754 | 6 | 124 522 | 32 272 | 7,279 / 8,655 |

Lazy Theta* réduit les validations et le travail par rapport à Theta*
sur ces bancs. Ses étiquettes et sa file occupent davantage de mémoire.
Sur la scène avec obstacle, A* lissé reste le plus rapide à calculer,
avec un trajet plus court et un coût de mouvement supérieur.

Les 46 contrats ciblés passent sous Windows et Linux x64. Les cinq nouveaux
cas couvrent la relecture d'une action, le rejet par l'enveloppe du corps,
la priorité corrigée et les anciennes entrées à coût égal, le budget
et la révision pendant la vérification, puis l'exécution avec le DSL.
Clang-format 22.1.8 est vérifié sur les sources modifiées. L'audit de nommage
analyse les six unités modifiées et leurs dépendances sans diagnostic.
Il couvre 79 fichiers et laisse 663 fichiers hors de ce périmètre.
[Périmètre reproductible](../tools/test/DEVELOPMENT.md).

<a id="adaptive-steering-plan"></a>

### Suivi adaptatif optionnel

Le profil active la politique via le builder C++.

```cpp
profile.following(parameters, maximumPolicyBytes)
    .linear(steeringAlgorithms::seek)
    .adaptive({minimumDistance, lookAheadTime, maximumLateralAcceleration})
    .weights(weights)
    .end();
```

Le mode fixe applique la distance du profil. Le mode adaptatif utilise
cette distance comme plafond et borne le produit de la vitesse observée
par l'horizon entre le plancher et ce plafond. Les deux distances sont
en unités du monde. L'horizon est dans l'unité de temps du modèle.
La mesure part de l'extrémité de la phase courante et suit les phases
préparées. Un réglage invalide échoue à la résolution du profil.

La vitesse souhaitée tient compte de deux cordes adjacentes à la première
jonction éditable. Le changement de tangente sur la corde la plus courte
est une estimation de courbure. La vitesse de préférence est plafonnée
par la racine carrée de l'accélération latérale fournie divisée par cette
courbure, et l'anticipation peut raccourcir. Le registre applique encore
les limites d'accélération sur la durée de la phase physique. La durée,
les évènements du mouvement, les barrières du guide et l'admission restent
portés par les phases préparées. Le passage à l'évitement utilise la
vitesse préférée et la validation couvre toujours le corps.

Le regard indépendant utilise le repère observé par l'hôte quand il en
fournit un. Autrement, le guide fournit la cible à une stratégie angulaire
comme `rgn.face-target`. Les recettes personnalisées peuvent lire la cible
du guide et conserver leurs propres observations. Une stratégie de
prédiction du déplacement garde son besoin d'une prévision fournie.

Les calculs ajoutés prennent O(1) temps et scratch pour deux cordes.
Ils réutilisent le balayage existant sous le plafond de phases.
Ils gardent trois scalaires de configuration et aucun historique de
suivi. La courbure estimée est locale et dépend de la résolution du guide.
La dérivée de la trajectoire physique donnerait une courbure plus précise
au coût d'une autre évaluation du mouvement. La politique choisit deux
cordes déjà disponibles. Le contrôle des trajectoires et des collisions
reste celui du modèle et de l'autorité de mouvement.
[Reynolds, suivi de trajet](https://www.red3d.com/cwr/steer/gdc99/) ·
[Macenski et al., anticipation et régulation en virage](https://arxiv.org/pdf/2305.20026) ·
[Sullivan, mesure discrète du changement de tangente](https://arxiv.org/pdf/math/0606007) ·
[Van den Berg et al., vitesse préférée et évitement](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).

| Virage avec deux parois au sol | Vitesse préférée | Essais au virage | Écart maximal | Changements de côté | Travail de décision | Pic de décision (o) | Travail d'exécution | Arrivée |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Fixe | 1,000 | 2 | 0,264 | 1 | 196 | 5 336 | 654 | 6 |
| Adaptatif | 0,420 | 1 | 0,122 | 1 | 58 | 5 336 | 485 | 6 |

Les deux modes atteignent le même but avec observation et restitution
de l'autorité. Le premier essai fixe est refusé par une paroi dans cette
scène et le poids suivant permet le passage. Les changements de côté
sont comptés par phase, hors de la tolérance de position. Le test en
ligne droite vérifie les bornes et la reproductibilité sur une
observation identique. Ces mesures sont identiques sous Windows
et Linux x64, où passent les 63 contrats C++ ciblés. L'audit ciblé
avec clang-tidy 22 couvre 103 fichiers sans diagnostic, avec 641
fichiers hors périmètre. Le format épinglé vérifie les sources modifiées.
Les autres catégories couvrent le regard hôte et l'ORCA avec un pair mobile
au sol et en Volume, ainsi que les paramètres invalides, les jonctions
verrouillées et les refus sous quota ou révision périmée. Les transitions
entre modèles et les vols avec contraintes de pilotage propres à l'hôte
demandent une qualification distincte.
[Périmètre reproductible](../tools/test/DEVELOPMENT.md).

### Extensions à évaluer après le socle

- **Topologie grossière persistante ou préparée hors ligne.** Garder un résumé
  borné des régions connues et tester son intérêt lorsque l'hôte n'a pas déjà
  une topologie suffisante. Comparer au graphe fourni par l'hôte avec acquisition
  à la demande. Une région inexplorée reste inconnue sans données explicites.
  Le résumé ne vaut pas preuve physique. Un format de fichier serait une option
  d'outillage explicite et nécessiterait schéma, contrôle de provenance et quotas.
  [Botea, Müller et Schaeffer, HPA*](https://webdocs.cs.ualberta.ca/~jonathan/PREVIOUS/Grad/Papers/jogd.pdf) ·
  [Mercuna, régions hiérarchiques et données tuilées](https://mercuna.com/documentation/unreal-user-guide/) ·
  [LCM, squelettes précalculé et en mémoire](https://lcmnav3d.github.io/settings.html).
- **Champs de destination partagés à l'échelle d'une foule.** Mesurer si les
  champs Ground/Volume actuels amortissent les requêtes indépendantes pour des
  objectifs réellement communs. Partager uniquement sous révision, objectif et
  profil compatibles. Conserver le chemin individuel pour les contraintes
  distinctes. Le guidage collectif garde l'évitement et l'admission actuels.
  [Champs RGN](build.md#jni-volume-destination-field) ·
  [LCM, foules à champ partagé](https://lcmnav3d.github.io/mass-entity-crowds.html) ·
  [Treuille, Cooper et Popović, Continuum Crowds](https://grail.cs.washington.edu/projects/crowd-flows/78-treuille.pdf) ·
  [Van den Berg et al., ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).
- **Coûts et exclusions spatiales par profil.** Évaluer une donnée spatiale
  commune qui compose les objectifs de corridor existants. Séparer exclusion
  physique ou réglementaire et préférence pondérée. Comparer au scorer hôte
  actuel. Les coûts restent non négatifs et les hypothèses d'heuristique sont
  vérifiées après modification de la règle.
  [LCM, zones et filtres](https://lcmnav3d.github.io/nav-links-and-areas.html) ·
  [Detour, filtre et coûts](https://recastnav.com/classdtQueryFilter.html) ·
  [OMPL, objectifs d'optimisation](https://ompl.kavrakilab.org/core/optimizationObjectivesTutorial.html).
- **Requêtes tactiques en 3D.** Étudier des scores composables de visibilité,
  d'exposition et de dégagement sur le classement de destinations existant.
  Comparer à un score entièrement fourni par l'hôte avec le même ensemble
  de candidats et le même quota. Les observations et la définition d'une
  menace restent fournies par l'application.
  [Classement RGN](#ranked-navigation-destinations) ·
  [LCM, EQS volumique](https://lcmnav3d.github.io/tactical-eqs.html) ·
  [Epic, Environment Query System](https://dev.epicgames.com/documentation/en-us/unreal-engine/environment-query-system-in-unreal-engine) ·
  [OMPL, objectifs composés](https://ompl.kavrakilab.org/core/optimizationObjectivesTutorial.html).
- **Sobriété et diagnostics Studio.** Exposer les raisons d'attente, les
  réservations et la résidence via les rapports existants. Tester ensuite un
  comparateur de réglages en mode développement qui rejoue les mêmes trajets
  sous plusieurs configurations et montre temps, mémoire et trajets refusés.
  Comparer à un banc CLI avant d'ajouter une interface de réglage. Les choix
  restent visibles dans la configuration de l'appelant.
  [LCM, diagnostic et auto-tuner](https://lcmnav3d.github.io/editor-tools.html) ·
  [Google Benchmark, maîtrise de la variance](https://google.github.io/benchmark/user_guide.html#reducing-variance-in-benchmarks) ·
  [Brendan Gregg, FlameGraph](https://www.brendangregg.com/flamegraphs.html).
- **Voxelisation accélérée.** Réexaminer CPU parallèle, précompilation et GPU
  seulement si la construction domine les profils après mutualisation et
  chargement asynchrone. Les critères comprennent parité de couverture,
  repli CPU, coût des transferts, mémoire et reproductibilité.
  [LCM, voxelisation et repli](https://lcmnav3d.github.io/core-concepts.html) ·
  [Recast, construction et tuiles](https://recastnav.com/md_Docs_2__2__BuildingAndIntegrating.html) ·
  [Laine et Karras, octrees clairsemés](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees).

Les intégrations Unreal, la réplication réseau et les locomotions spécifiques
illustrent le périmètre d'un plugin hôte. RGN garde la physique et les mouvements
fournis par l'application. La qualification multiplateforme U30 se poursuit
selon [sa matrice](build.md#native-platform-matrix).

### Protocole de qualification

Comparer les mêmes géométries, parcours, corps, révisions, limites et conditions
d'exécution. La référence est le chargement synchrone actuel. Mesurer à froid et
à chaud la médiane et le p95 du temps propriétaire, l'attente des agents et le
temps de service des workers. Compter les chargements uniques, les candidats
rejetés et les pics d'octets résidents, empruntés et réservés en vol. Distinguer
les octets sous quota du RSS. Publier le nombre de répétitions, les conditions
et la dispersion. Utiliser les crédits comme mesures de travail, avec des
chronométrages séparés. Fixer les seuils comparatifs après la référence et
avant d'ajuster la politique. Relever les piles CPU ou d'allocation uniquement
pour les coûts dominants. Garder les commandes et les résumés.
[Protocole RGN](kernel.md#u07-performance-qualification) ·
[Google Benchmark, répétitions](https://google.github.io/benchmark/user_guide.html) ·
[ISO C++, mesure avant optimisation](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#per6-dont-make-claims-about-performance-without-measurements).

Les cinq catégories ciblées sont les suivantes.

1. Détail déjà résident, délai contrôlé et arrivée tardive avec reprise.
2. Édition ou annulation pendant un chargement, réponse périmée et réouverture.
3. Plusieurs agents partagent la même demande, avec un cas de profil incompatible.
4. Plafonds de travail, de file et de mémoire, dont toutes les entrées empruntées.
5. Parcours Ground/Volume et mixte, avec continuité des protections d'exécution
   et parité C++/JNI dans le périmètre exposé.

Les tests injectent les fins de chargement et leurs révisions dans un ordre
rejouable. La qualification avec de vrais workers contrôle aussi les courses
et les durées de vie. L'ordre temporel des fins de travail de l'OS fait partie
des observations du banc.

<a id="regional-detail-observation"></a>

### Demande de détail du raffinement régional

Le `NavigationReport` conserve la cause de l'échec. Le fournisseur reçoit déjà
la région et sa révision sur le thread propriétaire, mais son diagnostic ne
remontait que le statut. `RegionalMovementBuild::missingRegion` conserve la
révision effectivement demandée quand le fournisseur répond `missingData`.
`RegionalRouteRefinement::missingRegion()` l'expose tant que les révisions
du raffinement concordent encore avec la vue de réparation. Les budgets sont
contrôlés avant de retenir cette demande. Un port abstrait inconnu ou une
lacune de couverture physique suivent leurs rapports existants.

Cette projection tient une valeur de taille fixe et ne fait aucune allocation
ni consultation supplémentaire du fournisseur. Sur une demande retenue, elle
relit la révision de la topologie et du monde courant. Ce coût hôte est distinct
du coût O(1) de conservation et de lecture du diagnostic. Une notification du
fournisseur pendant le chargement aurait exposé une demande avant les contrôles
de quota et de révision. La projection permet au futur chargeur de traiter le
besoin après le retour du planificateur. L'admission reste soumise aux contrôles
du monde courant.
[Fenêtre régionale](../modules/rgn-kernel/include/rgn/planning/regional_movement.h) ·
[Raffinement régional](../modules/rgn-kernel/include/rgn/navigation/regional_route.h) ·
[LCM, préchargement régional](https://lcmnav3d.github.io/settings.html) ·
[Epic, résidence par tuiles](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[Recast, référence du cache de tuiles](https://recastnav.com/classdtTileCache.html).

Le banc exerce l'absence du premier ou du second détail, une lacune de
topologie, la limite d'octets, l'épuisement des crédits et le changement de
révision. Après le préfixe confirmé, l'hôte injecte une disponibilité tardive
au terme d'un ou trois pas de simulation. L'agent attend à l'arrêt, le crédit
et le nombre de chargements restent identiques pendant l'attente, puis la
nouvelle observation permet la reprise vers la destination initiale.

### Référence synchrone mesurée

Windows x64 Release, 21 processus par cas après un passage d'échauffement
par cas, ordre tournant. Chaque requête part d'une résidence régionale vide.
Deux compteurs à temps monotone mesurent le cumul des appels au fournisseur
et le cumul de la préparation sur le thread propriétaire, qui inclut ces
appels. Le démarrage du processus, la recherche abstraite initiale et le rejeu
physique sont hors du chronométrage de préparation. Les compteurs restent
identiques d'une répétition à l'autre. Les pics PMR distinguent préparation
physique et résumé. Ils mesurent les allocations suivies, pas le RSS.

| Domaine | Fenêtres | Chargements | Crédits chargement / total | Pic PMR physique / résumé (o) | Fournisseur médiane / p95 [min–max] (ms) | Préparation propriétaire médiane / p95 [min–max] (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 12 | 23 | 6 389 538 / 7 744 224 | 93 896 / 1 696 | 43,540 / 49,705 [41,160–54,449] | 172,731 / 200,063 [165,809–217,739] |
| Volume | 12 | 23 | 12 190 / 378 691 | 11 960 / 1 696 | 0,267 / 0,337 [0,252–0,435] | 14,232 / 17,916 [13,685–22,828] |
| Ground | 128 | 255 | 70 840 530 / 85 739 840 | 93 896 / 16 640 | 487,721 / 585,666 [465,107–610,584] | 1 925,732 / 2 264,678 [1 836,588–2 265,892] |
| Volume | 128 | 255 | 135 150 / 4 067 607 | 11 960 / 16 640 | 2,705 / 3,058 [2,541–3,104] | 151,425 / 166,100 [146,885–166,183] |

Le rapport des médianes situe le chargement de Ground à environ 25 % du
temps de préparation à 128 fenêtres et celui de Volume à moins de 2 %.
Les crédits donnent une autre répartition. La résidence partagée devra
être comparée à froid et sur les régions réutilisées par les agents. Le banc
déterministe de reprise fixe l'attente à un ou trois pas, soit une ou trois
unités de temps simulé. La latence réelle de chargement reste une mesure du
lot asynchrone.

Les huit CTest régionaux du périmètre passent sur Windows x64 Release.
Rejouer le [scope ciblé](../tools/test/DEVELOPMENT.md) et utiliser
`python -B tools/test/regional_streaming_profile.py <exécutable> --repetitions 21 --windows 12 128`.
Le pilote imprime le résumé sur la sortie standard.
[ISO C++, horloge monotone](https://eel.is/c++draft/time.clock.steady) ·
[Google Benchmark, réduction de variance](https://google.github.io/benchmark/user_guide.html#reducing-variance-in-benchmarks) ·
[Brendan Gregg, profils de coûts](https://www.brendangregg.com/flamegraphs.html).

<a id="regional-geometry-residence"></a>

### Résidence de la géométrie régionale

`RegionalGeometryCache` vit derrière la composition du fournisseur. Il fixe
le nombre d'entrées et vérifie le plafond mémoire avant d'appeler le
constructeur. La clé couvre le monde, le domaine, la révision de région et
la provenance des paramètres de construction. Le résultat porte un bail
opaque sur un `GroundMesh` ou un `Volume` immuable. Les fabriques régionales
acceptent ce bail et conservent les mêmes préparateurs de mouvements que
leurs entrées à géométrie privée. Les préparations dépendent toujours des
ancrages, du corps et de la sélection propres au demandeur.

Un tableau fixe charge les cases et leurs blocs de contrôle au quota. Pour
N cases, la recherche et la pression coûtent O(N) inspections chargées,
la capacité de contrôle est O(N) et le scratch de décision est O(1). Un
hit rend directement un bail de taille fixe sur le détail déjà résident. Le
parcours circulaire prouve l'espace récupérable et les crédits nécessaires
avant de libérer un détail libre. Les cases empruntées demeurent résidentes.
Le dernier bail peut garder sa ressource après la disparition du tableau.
La représentation du bail garde le bloc de contrôle réutilisable privé.
Le modèle de thread est celui du propriétaire, y compris pour la libération.

La charge comprend le PMR réellement demandé et une réservation explicite
pour les descripteurs externes des constructeurs. La réservation externe
reste imputée à l'entrée jusqu'à son éviction. Le producteur doit respecter
ce plafond pour ses allocations hors PMR. Le pic inclut le scratch du
candidat et les autres détails retenus. Les ressources des plans restent
mesurées séparément. La politique faible du banc ne conserve le détail que
tant qu'une fenêtre l'emprunte. Le tableau fort permet aussi un passage chaud.
Un index associatif réduirait le nombre de comparaisons à capacité élevée,
avec un coût de métadonnées et de gestion supplémentaire. Le tableau fixe est
retenu pour les petites fenêtres de résidence exercées ici. La taille est
configurable et son coût reste explicite dans le crédit.
[ISO C++, alias et propriété partagée](https://eel.is/c++draft/util.smartptr.shared.const) ·
[Detour, limites du cache de tuiles](https://recastnav.com/classdtTileCache.html) ·
[Epic, tuiles résidentes](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[LCM, limites et préchargement](https://lcmnav3d.github.io/settings.html).

Les dix contrats ciblés passent sous Windows x64 Release. Ils couvrent
l'identité des détails, la pression en cases et en octets, la durée de vie
du dernier bail, les causes de refus et la parité des mouvements sur les
parcours intercalés Ground et Volume. Les deux corps gardent des sources et
des crédits privés. Le banc contrôle le même parcours, les mêmes arrivées,
les séparations observées et le même travail hors chargement.

La comparaison utilise deux agents, 12 fenêtres par agent et 16 cases de
géométrie sous un plafond de 2 Mio. Chaque processus exécute privé, cache
froid puis cache chaud. Le détail réside entre les deux passages avec cache.
Après un échauffement, 21 processus par domaine alternent Ground et Volume.
Le temps couvre le scénario intercalé entier hors démarrage du processus.
Les colonnes mémoire ont des propriétaires distincts. Le pic du cache est
cumulatif depuis sa construction et comprend le coût du premier passage.
Les compteurs sont stables sur toutes les répétitions.

| Domaine | Mode | Constructions / hits | Crédits chargement / total | Pic PMR privé (o) | Cache pic / final (o) | Médiane / p95 [min–max] (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Ground | Privé | 46 / 0 | 12 779 076 / 15 488 448 | 144 472 | 0 / 0 | 392,487 / 484,503 [351,385–507,986] |
| Ground | Froid | 13 / 33 | 3 628 106 / 6 337 478 | 112 416 | 91 496 / 36 744 | 314,153 / 391,891 [284,816–463,026] |
| Ground | Chaud | 0 / 46 | 22 868 / 2 732 240 | 112 416 | 91 496 / 36 744 | 280,493 / 346,870 [262,225–438,722] |
| Volume | Privé | 46 / 0 | 24 380 / 757 382 | 17 784 | 0 / 0 | 32,177 / 42,268 [28,840–44,623] |
| Volume | Froid | 13 / 33 | 7 447 / 740 449 | 14 328 | 22 032 / 21 560 | 33,142 / 39,842 [28,276–40,033] |
| Volume | Chaud | 0 / 46 | 466 / 733 468 | 14 328 | 22 032 / 21 560 | 31,173 / 43,557 [28,548–49,794] |

Le gain médian Ground à chaud est de 28,5 % sur ce corpus. Les mesures
Volume se recouvrent sur les trois modes. La résidence conserve un coût
persistant et reste une composition explicite du fournisseur. Le lot
asynchrone mesurera la latence du chargement en arrière-plan. Reproduire avec
`python -B tools/test/regional_streaming_profile.py <exécutable> --residence --repetitions 21`
et le [scope CTest](../tools/test/DEVELOPMENT.md).

<a id="regional-frame-streaming"></a>

### Streaming automatique et quotas par frame

`RegionalGeometryStreaming` compose le cache et un exécuteur hôte dédié.
L'hôte transmet les attentes et les corridors ordonnés à chaque frame. Une
attente peut venir du rapport de raffinement. Les attentes passent avant les
préchargements, dans l'ordre fourni. Une même clé de détail partage un
travail. Le nombre d'éléments considérés dans un corridor, les demandes,
les travaux en vol, les soumissions, les réceptions et les crédits du
propriétaire ont chacun une limite explicite. Le fournisseur du prototype
appelle `lookup` et peut immédiatement signaler un manque de couverture.

L'enveloppe d'un worker charge son descripteur, ses octets PMR maximaux et
son plafond externe avant la soumission. Le worker possède son quota et
un crédit distinct. La publication transfère le détail et son quota au
cache sans recopier la géométrie. La réservation devient une charge
résidente du détail et de son plafond externe. Sur retrait, le ticket
reste annulé et compté jusqu'au retour du worker ou à sa fermeture.
Une file pleine permet encore de reconnaître les tickets demandés. Un
parcours des observations interrompu par le crédit suspend la publication.
Un refus de l'exécuteur rend l'enveloppe au cache. La tentative suivante
demande un nouvel appel de l'hôte avec les observations à jour.

Avec H indices de régions examinés, R demandes retenues, F travaux en vol
et N cases de cache, la collecte coûte O(H(R + F) + F), plus la lecture
initiale des agents. Une réception charge O(F) pour chercher le ticket et
accède à sa case en O(1). Une admission examine O(N) cases au plus.
Les tables de contrôle imposent O(R + F + N) octets à tailles d'entrées
fixes et sont réservées avant la première frame. Le scratch de décision
est O(1). Le coût de l'exécuteur hôte et la destruction des détails évincés
ou écartés s'ajoutent à ces bornes de parcours. Le crédit borne les
opérations admises, les temps muraux restent mesurés séparément. La
spéculation utilise l'espace vacant. Une demande prioritaire peut évincer
du détail libre et garde le détail déjà résident des demandes prioritaires
précédentes pendant sa frame. La fermeture attend la fin de l'exécuteur.
Les solutions avec file par agent ou publication depuis les workers
auraient respectivement dupliqué les requêtes ou imposé une synchronisation
du cache et des baux. Un index fixe peut améliorer les grandes files si
les profils montrent que les comparaisons y dominent.
[LCM, chargement et limites](https://lcmnav3d.github.io/settings.html) ·
[Detour, mises à jour progressives](https://recastnav.com/classdtTileCache.html) ·
[C++ Core Guidelines, données transférées entre threads](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#cp31-pass-small-amounts-of-data-between-threads-by-value).

Quinze tests ciblés passent sous Windows x64 Release et Linux x64 Debug.
Quatre catégories
ciblent priorité, déduplication et réception hors ordre,
retrait et saturation de la file, pression et refus, puis construction
Ground et Volume sur un worker distinct. Les régressions couvrent les baux,
l'identité et la couverture partagée. Le banc froid vérifie les bornes du
détail, la révision et le même travail de construction avant de comparer.
Il exécute 21 paires par domaine sous Windows x64 Release, après échauffement.

| Domaine | Mode | Travail propriétaire / construction | Pic / retenu cache (o) | Passage propriétaire médiane / p95 (ms) | Attente après soumission médiane / p95 (ms) | Bout en bout médiane / p95 (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Ground | Synchrone | 277 809 / 277 316 | 57 768 / 3 016 | 2,182 / 2,402 | 0 / 0 | 2,182 / 2,402 |
| Ground | Worker | 518 / 277 316 | 1 050 224 / 3 224 | 0,045 / 0,070 | 2,360 / 2,669 | 2,367 / 2,676 |
| Volume | Synchrone | 533 / 527 | 2 320 / 1 848 | 0,015 / 0,023 | 0 / 0 | 0,015 / 0,023 |
| Volume | Worker | 31 / 527 | 1 050 224 / 2 056 | 0,011 / 0,015 | 0,275 / 0,344 | 0,275 / 0,345 |

Le passage propriétaire présente le plus long des trois appels worker de
chaque répétition, avec la préparation du fournisseur. L'attente suit
la soumission jusqu'au détail utilisable. Les deux modes construisent
une seule fois. Le pic worker est une enveloppe réservée, le pic
synchrone suit le scratch réellement utilisé. Les tableaux du
planificateur chargent 160 octets supplémentaires dans ce petit banc.
Ground libère du temps sur le thread propriétaire avec un léger coût de
latence de bout en bout. Le coût de création d'un thread par travail
pèse sur le très petit cas Volume. Les mesures sur pool persistant et en
monde ouvert, ainsi que l'autorité physique après modification d'une région,
restent à qualifier.

Rejouer le [scope CTest](../tools/test/DEVELOPMENT.md) et
`python -B tools/test/regional_streaming_profile.py <exécutable> --frames --repetitions 21`.

Rejeu lors de JNI122 sur la référence native Windows x64 Release.
Les 23 contrats ciblés passent. Les séries de 21 paires retrouvent les mêmes
compteurs de construction et de mémoire. Sur Ground, le passage propriétaire
médian va de 2,159 ms en synchrone à 0,050 ms en worker et l'attente après
soumission vaut 2,481 ms en médiane. Sur le petit cas Volume, ces valeurs
atteignent respectivement 0,017 ms, 0,013 ms et 0,365 ms. La réserve du
worker atteint 1 050 224 octets dans ce banc et le détail Ground conserve
3 224 octets après publication. Conserver les deux mesures pour évaluer le
dimensionnement des réservations et le coût d'un worker persistant dans Studio.
Le rejeu de résidence retrouve 46 constructions privées, 13 à froid avec cache
et aucune à chaud dans chaque domaine. Les références 12 et 128 fenêtres
gardent les mêmes pics physiques, et les délais scénarisés d'un et de trois pas
gardent le temps simulé correspondant.

<a id="regional-streaming-revisions"></a>

### Révisions régionales et reprise observée

Le cache dynamique emprunte un `RegionalGeometryRevisionView` de l'hôte.
Cette vue reste cohérente pendant chaque opération propriétaire. Elle
vérifie la clé complète du monde, du détail et de la construction. Le
cache refuse les nouvelles acquisitions d'une clé retirée, même si
ses octets restent résidents sous un bail. La collecte de frame vérifie
les clés avant réception des travaux. Une clé retirée ou inconnue ne
renouvelle pas l'intérêt d'un ancien ticket. Une collecte interrompue
suspend les publications. Les motifs restent distincts dans le rapport
de frame et dans le résultat d'acquisition.

L'hôte fournit la dernière frame d'édition du détail courant. Le
planificateur applique la fenêtre de stabilité configurée à ce seul
candidat. Chaque nouvelle édition repousse la construction. Le calcul
du délai est O(1) en temps et en scratch par clé, hors accès à la vue
facturé sur le crédit du propriétaire. La mémoire additionnelle du
planificateur se limite à ses compteurs et à la dernière frame. Un
journal de toutes les révisions dans le cache dupliquerait la vue de
l'hôte et croîtrait avec le monde. La construction immédiate reste
disponible avec une fenêtre nulle. En cas d'édition continue, l'hôte
observe la stabilisation et peut conserver l'attente physique.
[Detour, regroupement des mises à jour de tuiles](https://recastnav.com/classdtTileCache.html) ·
[Linux RCU, retrait distinct de la récupération mémoire](https://docs.kernel.org/RCU/whatisRCU.html) ·
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[Nav2, arrêt si les observations deviennent indisponibles](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/collision_monitor/configuring_collision_monitor_node/).

Sur Ground et Volume, le banc construit trois régions par le chemin
worker et atteint un préfixe sous le permis initial. Une révision retire
le détail de la région suivante, le permis est refusé à la frontière et
le mouvement freine sous son propriétaire initial. Le reçu observé
libère l'autorité et les fenêtres. Après deux pas d'attente, une nouvelle
topologie permet de rechercher le suffixe vers le même but. Tant que
le worker prépare la région rouverte, le raffinement retourne sa
révision manquante. Après publication, le départ observé reprend via
`RegionalStoppedDeparture` et le parcours atteint le but initial sous
une seule autorité à la fois. Les régressions rejouent aussi l'admission
après changement du monde physique et refusent l'observation périmée.

Le comparatif déterministe `rgn.native-regional-contracts streaming-edits`
modifie la même région de la frame 10 à la frame 13. Les modes publient
exactement une fois la dernière révision et gardent le même pic réservé.
Les crédits du worker et ceux du passage propriétaire sont distincts.

| Domaine | Fenêtre (frames) | Constructions / écartées | Crédits propriétaire / construction | Pic cache (o) | Frame de disponibilité |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ground | 0 | 4 / 3 | 90 / 1 109 264 | 1 050 016 | 14 |
| Ground | 2 | 1 / 0 | 52 / 277 316 | 1 050 016 | 16 |
| Volume | 0 | 4 / 3 | 90 / 2 108 | 1 050 016 | 14 |
| Volume | 2 | 1 / 0 | 52 / 527 | 1 050 016 | 16 |

Vingt-sept tests ciblés passent sous Windows x64 Release et Linux x64 Debug. Les cinq
nouveaux cas couvrent les éditions répétées, la publication tardive
avec des demandes périmées et un crédit insuffisant, la pression avec
un bail retiré et la reprise effective dans chacun des deux domaines.
La vue de révision et la révocation du permis relèvent de l'hôte.
Le contrôle de nommage clang-tidy 22 couvre les cinq fichiers C++
modifiés à partir de la base CMake Linux, sans diagnostic.
La suite qualifie la composition publique, le trajet mixte et la
projection JNI. [Périmètre et commandes](../tools/test/DEVELOPMENT.md).

<a id="regional-streaming-mixed"></a>

### Composition publique et trajet Ground–Volume–Ground

`RegionalGeometryMovementProvider` raccorde le cache aux terminaux
régionaux de `NavigationBuilder`. L'hôte décrit la clé, le repère, les
bornes et les entrées de préparation Ground ou Volume. Le fournisseur
vérifie le domaine et la révision, acquiert le bail puis réutilise le
préparateur natif correspondant. Le détail absent remonte sous la
révision du pas demandé. La géométrie reste partageable. Chaque source
de mouvement reste privée au corps, au profil et au budget de la
fenêtre. Les permis et observations passent par les mêmes propriétaires
physiques que pour le fournisseur synchrone.

Le fournisseur accepte les choix déclarés pour une demande sans
catalogue. Avec un profil, il emploie sa sélection résolue, avec un
sous-ensemble de clés explicite si l'hôte le fournit. La préparation
emprunte le sampler pendant l'appel courant. Le worker reçoit sa
géométrie de construction séparément. Conserver des sources déjà
préparées dans le cache imposerait une clé par corps et par sélection,
au prix de métadonnées et de résidence supplémentaires.

Le raccord possède un état fixe et un scratch temporaire au quota de
la fenêtre. Une sous-sélection de K clés ajoute O(K) vues temporaires.
Le lookup de clé et la détection de doublons réutilisent le résolveur
commun et débitent le crédit propriétaire. La recherche du bail
s'appuie sur le parcours O(N) du cache à N cases. Les coûts de
préparation des sources et de vérification physique s'ajoutent au
raccord. Le plan transporte le bail existant jusqu'au dernier reçu.
[ISO C++, alias de propriétaire partagé](https://eel.is/c++draft/util.smartptr.shared.const) ·
[Detour, séparation des tuiles et de leurs requêtes](https://recastnav.com/classdtTileCache.html) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/core/stateValidation.html).

Le banc `rgn.joined-movement-contracts regional-streamed` attend Ground
à froid, puis Volume pendant son préchargement. Les deux détails sont
publiés en deux intervalles entre frames. Le trajet exécuté atteint le
but en 8 unités de temps simulé. Si le permis d'atterrissage est
révoqué, il termine en vol stationnaire en 6 unités. Les issues et
états observés correspondent aux parcours synchrones de référence.

Les deux fenêtres partagent deux constructions. Le pic cache de
1 058 016 octets inclut les réservations et la résidence finale est
de 9 440 octets. Le pic conjoint des baux et des sources privées de
la fenêtre est de 5 792 octets. La référence à sources préconstruites
loue uniquement 160 octets de contrôle au même endroit. Le propriétaire
dépense 44 crédits dans le banc de frames et la chaîne de navigation
2 588 crédits à l'arrivée ou 2 429 au refus. Ces nombres délimitent le
travail et la mémoire des propriétaires. Les mesures de latence murale
du streaming restent celles du [banc Ground et Volume](#regional-frame-streaming).

Le cas `regional-streamed-profile` utilise les modèles du catalogue
capturé, retrouve les trois phases attendues et refuse les doublons et
les clés hors sélection. Vingt-trois tests natifs ciblés passent sous
Windows x64 Release et Linux x64 Debug.
[Périmètre et commandes](../tools/test/DEVELOPMENT.md).
