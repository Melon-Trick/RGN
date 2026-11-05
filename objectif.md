# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T17a : observations voisines pour l'évitement multi-agent

### Contexte et exigences

U02/U03/U05/U07 demandent navigation multi-agent, mouvements hôtes composables
et mémoire bornée. Le [steering relatif](docs/kernel.md#steering-relative-range)
fournit des préférences et une réalisation sur l'hôte déclaré ; il ne constitue
pas un évitement. Passer au socle commun des observations voisines avant de
calculer ORCA ou de publier une option d'évitement sans service réel.

L'audit initial constate : MovementObservation possède déjà body/source/version,
time/state/owner ; MovementState porte position/vitesse/support/hostState.
MovementBody est une identité, pas une géométrie. MovementWorld::validate vérifie
un corps sur une trajectoire complète, sans API de voisinage ou d'enveloppe
multi-corps. SteeringTargetMotion est une observation ciblée empruntée, pas une
population d'acteurs. Ne pas recopier ces propriétaires dans un simulateur parallèle.
Owner d'exécution ne signifie pas coopération à ORCA.

### Autorité et invariants

- Choix techniques délégués : raisons, alternatives, limites et trois sources
  indépendantes avant code, sans approbation répétée. Seul sur main, commits/push
  cohérents, steering utilisateur/Foxglove/licences/FlameGraph préservés.
- Un kernel et les propriétaires/builders existants ; la physique et les modèles
  de mouvement appartiennent à l'hôte. Aucun mode walk/jump/dash/flight natif,
  ancien CBS, moteur par provider ou simulation de navigation dupliquée.
- Configurations communes/profils, unités, horizons, rayons et quotas publics ;
  aucun nombre de voisins, tolérance ou budget caché. État isolé, partages immuables
  bornés, emprunts/durées de vie/concurrence explicites. Pas de snapshots copiés
  pour chaque agent si une vue cohérente commune convient.
- Donnée incomplète, périmée, repère incompatible ou budget épuisé n'est pas un
  voisinage sûr. Ne pas transformer une troncature en absence d'obstacle.
- Une préférence/vitesse admissible dans un modèle cinématique ne certifie pas
  la rampe physique, un saut/dash engagé ou la réaction d'un acteur inconnu.
  L'autorité engagée n'est jamais retargetée silencieusement ; arrêt et refus
  suivent le protocole observé existant.
- Runtime indépendant du Studio/profilage, sans I/O ou dépendance distante ;
  réutiliser arbres/SDK et borner les sorties de développement optées. Tests du
  composant et régressions directes déclarés avant exécution, pas de campagne entière.

### Sources relues et premières conclusions — D48

Trois groupes indépendants, pas plusieurs pages comptées comme travaux nouveaux :

1. S01/[Reynolds](https://www.red3d.com/cwr/steer/gdc99/) : perception locale,
   combinaisons et séparation steering/locomotion ; pas certificat physique.
2. Famille S05/[ORCA](https://gamma-web.iacs.umd.edu/ORCA/),
   S06/[paramètres RVO2](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/params.html)
   et S102/[AVO, papier ICRA 2011](https://gamma-web.iacs.umd.edu/AVO/AVO.pdf) :
   réciprocité, voisinage/horizons et importance des limites d'accélération.
   Conservativement un groupe pour ces travaux liés. Les formules AVO supposent
   une convergence exponentielle de vitesse avec un paramètre partagé ; notre
   rampe constante par phase n'est pas ce modèle. Aucun code importé.
3. S103/[Nav2 Collision Monitor](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/collision_monitor/configuring_collision_monitor_node/) :
   sources datées, repères, validité et arrêt en cas de données expirées.
   Motive un refus explicite des données absentes/périmées ; n'est pas ORCA,
   une preuve de nos capteurs ou une autorisation de téléporter le corps à l'arrêt.

**D48 — Direction retenue, contrat détaillé à consigner avant réalisation.**
Une population observée cohérente et réutilisable, identités/enveloppes hôtes et
requêtes locales bornées, en réutilisant état/versions/ressources existants.
Commencer par ce service réel commun aux futurs consommateurs 2D/2,5D/3D,
ni flag d'évitement factice ni historique d'agents dans un registre partagé.
La complétude d'une requête sur le jeu d'entrée n'est pas une garantie que tous
les obstacles du monde sont perçus ou qu'un horizon futur est couvert.

Alternatives à comparer : requêtes fournies par l'hôte, parcours borné de snapshot,
index partagé (grille, kd-tree ou BVH). Mesurer construction, mémoire conservée,
requêtes clairsemées/denses et cas dégénérés avant de choisir ; aucun O(log N)
universel supposé. Pas d'index ni liste de voisins recopié par agent sans raison.
Le format des enveloppes, couverture spatiale/temporelle, modifications/révisions,
limites de requête et propriété du stockage restent à décider explicitement.

### Réalisation et critères de fin

**D49 — Étude d'index avant choix natif.** Relire trois sources indépendantes :
[PBRT 4, BVH](https://pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies),
[CGAL AABB Tree](https://doc.cgal.org/latest/AABB_tree/index.html),
[Boost.Geometry Index](https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/spatial_indexes/introduction.html).
PBRT motive stockage unique des primitives et aplatissement, mais avertit de la
qualité moindre du partitionnement égal ; CGAL sépare ID, enveloppe et requête,
sans promettre de résoudre tous les couples ; Boost décrit le compromis
construction/recouvrement/requêtes et les alternatives R-tree. Aucun code importé.
Avant de choisir : prototype de développement sur les mêmes AABB, oracle linéaire,
BVH à feuilles groupées, kd-tree de centres dilaté conservativement pour les
tailles, grille avec grands corps explicitement séparés. Mesurer tests de boîtes,
références stockées et résultats exacts ; le temps Python n'est pas du CPU C++.
Tailles/feuilles/cellules sont des fixtures explicites, pas défauts du produit.

**D49 — Résultat structurel et choix.** Prototype borné, 256/2048/8192 corps,
32 requêtes par corpus sparse/dense/tailles mixtes ; ensembles exacts contre
oracle complet pour les quatre approches. À 8192 corps mixtes : BVH 2330 tests
de nœuds +1712 de corps ; kd dilaté 7822+20896 ; grille 109 cellules +4106 corps,
11553 références conservées contre 8192 identités et 2047 nœuds BVH. Sur sparse,
la grille teste moins de corps (10 contre 200 BVH) ; sur dense, 122475 contre
50776. Pas de vainqueur universel ni conclusion CPU C++ depuis Python.
Retenir BVH aplati à partitions médianes, maxLeafActors public : mémoire linéaire
prévisible, pas de duplication des grands corps et aucune taille de cellule
comportementale. Qualité SAH non revendiquée ; fournisseur hôte substituable.
Le cas feuille >=N sert de parcours linéaire comparable dans le même noyau,
sans maintenir une deuxième implémentation de production. Sources PBRT/CGAL/Boost
ci-dessus ; limites explicites des médianes et du recouvrement dense.

**D50 — Contrat retenu avant code.** Déplacer MovementObservation inchangé dans
movement/movement.h, déjà propriétaire du corps/état/source ; execution.h le
consomme transitivement. Aucun second type ni header par petit record, aucun
changement de layout. Évite une dépendance motion → propriétaire d'exécution.
Les trois sources D48 motivent état/locomotion/perception distincts ; D49 motive
le contrat de requête d'enveloppes/IDs et son stockage. Tout reste un kernel.

- NeighborObservation réutilise MovementObservation et ajoute une AABB hôte
  conservative à l'instant observé, connaissance positionOnly/linearVelocity et
  éventuelle révision de politique réciproque. PositionOnly ne transforme jamais
  le champ velocity en une vitesse connue nulle ; coopération absente par défaut,
  jamais déduite d'owner. Politique réciproque sans vitesse connue refusée.
- Description de population : frame/revision non nuls, sampledAt/validUntil
  finis ordonnés, couverture AABB complète déclarée facultative. Observations
  alignées exactement sur sampledAt par l'hôte, IDs uniques non nuls, versions
  et sources valides, état fini ; aucune extrapolation cachée ou tolérance.
  Enveloppes éventuellement hors couverture restent conservées. Couverture
  absente ou requête dépassant sa boîte : refus missingCoverage, pas liste vide.
- Source immuable polymorphe, observables et requête AABB, implémentation native
  BVH sous motion/avoidance. Builder copie une fois les entrées de setup ; tous
  les agents partagent la source. Source hôte externe possible sous le même
  contrat de cohérence/quotas/lifetime, pas une nouvelle simulation.
- Requête : révision attendue, frame, temps de fraîcheur, boîte et corps à exclure
  facultatif ; sortie dans un span d'indices fourni par le consommateur, sans
  allocation par requête. Indices propres à la révision, IDs de corps stables
  hôtes. Aucun ordre de proximité promis. Le résultat décrit les enveloppes à
  sampledAt, pas une couverture physique de maintenant ou d'un horizon futur.
- Deux parcours : compter et vérifier les crédits/capacité, puis réserver le
  travail exact de l'émission avant toute écriture. Échec : count=0, buffer
  intact ; outputLimit publie seulement le nombre requis complet. Pas de
  résultats partiels, callback pendant l'émission ou seconde liste temporaire.
  Source immutable et buffer/WorkBudget propres à l'appel permettent lectures
  concurrentes ; aucun état mutable/bus de requête global.
- maximumActors, maximumLeafActors, maximumRetainedBytes explicites. Un corps
  n'apparaît que dans une feuille, nœuds préordonnés avec échappement pour requête
  sans pile. Budget cumulatif pendant validation/tri/construction/requête ; refus
  explicite sous allocation/bytes/travail, ancien snapshot partagé intact.
  Réutiliser QuotaResource/SharedResourceAllocator ; ressource amont empruntée
  doit survivre aux fortes/faibles références comme les autres snapshots natifs.
  Coûts bootstrap quota/contrôle, vecteurs, pile de build et sortie séparés.
- AABB fermées et dégénérées admises : même service 3D pour plans/couches/volume,
  sans moteur 2D séparé. Pas de métrique projetée, sphère d'ORCA, évitement,
  certification de corps ou adaptation de physique déduite de ce voisinage.
  Ce lot n'ajoute pas une section avoidance inactive au résolveur ; le builder
  de population expose seulement construction et requête réellement disponibles.

1. Compléter l'audit des corps/repères/observations et consommateurs. Définir dans
   ce fichier le contrat minimum : identités stables, géométrie conservative
   fournie par l'hôte, source/temps/validité, couverture et coopération explicites.
   Une vitesse manquante n'est pas implicitement nulle ; un acteur inconnu n'est
   pas réciproque par défaut. Pas de duplication des observations existantes.
2. Choisir, sourcer et réaliser une population/vue et requête de voisinage réelle,
   partageable et bornée. Distinguer mémoire des entrées/index/sorties/scratch,
   setup et coût par agent. Révisions immuables ; pas de cache global caché,
   budget renouvelé ou résultats partiels présentés comme complets.
3. Déclarer le scope ciblé dans tools/test/DEVELOPMENT.md. Cinq catégories :
   données/repères, géométrie/couverture, propriété/mises à jour, composition/
   refus et ressources. Oracles indépendants sur population complète, cas denses,
   corps de tailles différentes, limites, doublons, données absentes et périmées.
4. Consommateur natif commun utilisant les observations hôtes existantes et un
   même snapshot pour plusieurs corps ; mesurer mémoire/travail sur plusieurs
   échelles sans affirmer un évitement non implémenté. Comparer les alternatives
   d'index sur les mêmes entrées ; profils/FlameGraph si boucle dominante pertinente.
5. Compiler/qualifier sur Windows/Linux et instrumentation ciblée. Exposer
   seulement le service réalisé aux builders/consommateurs ; aucune clé ORCA
   disponible avant son algorithme et son raccord physique effectivement qualifiés.
6. Documenter le résultat/contexte dans docs/, mettre remaining à jour sans
   cocher la coordination, commit/push puis remplacer entièrement ce bloc par
   la prochaine tâche (calcul d'évitement et domaine physique). Pas de journal ici.

### Prochaine action

**D51 — Diagnostic avant optimisation.** Le consommateur de test expose un
mode profile dense : taille de feuille, nombre de requêtes et crédits obligatoires.
L'oracle est vérifié avant la boucle native, sans tri/oracle par itération.
La collecte Debug est [conservée](docs/kernel.md#observed-neighbors), avec ses
limites. Après l'audit de nommage terminé dans docs/developpement.md, poursuivre
par RelWithDebInfo ; aucune modification du runtime sur la seule mesure Debug.

Comparer Debug et RelWithDebInfo Linux dans le même arbre configuré, puis
restaurer Debug et reconstruire le consommateur avant fin du lot. Ne pas
déduire d'un overhead Debug une réorganisation des données de production.
Sources primaires indépendantes relues : [GCC Optimize Options](https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html),
[CMake CMAKE_BUILD_TYPE](https://cmake.org/cmake/help/latest/variable/CMAKE_BUILD_TYPE.html),
[S99/Google Benchmark](https://google.github.io/benchmark/user_guide.html).
Elles motivent configurations explicites, répétitions et setup séparé ; aucune
latence Release de produit n'est prouvée par leurs exemples. S98/perf et le
FlameGraph épinglé restent les outils de collecte, aucune dépendance nouvelle.
Si l'optimisé ne montre pas de défaut justifiant un changement générique,
conserver le compromis public de feuilles et clore T17a avec ses limites.

Le [service natif D49/D50](docs/kernel.md#observed-neighbors) est implémenté et
qualifié dans ses cinq catégories, sur les deux OS et sous instrumentation ;
régressions sequence/package et consommateurs installés passent. Étude sur
trois tailles/corpus et lectures concurrentes conservées. Le corpus niveaux a
été séparé réellement du volume puis geometry seul revalidé. T17a reste ouverte :
le BVH médian est parfois plus lent que la feuille unique en dense malgré moins
de crédits. Prochaine action : profilage CPU ciblé du calcul de requête dense,
séparé de l'oracle/tri du pilote, et décision sourcée sur ce compromis avant
clôture ; aucune adaptation cachée ou gain Release supposé.

L'objectif complet demeure actif : évitement/ORCA et coordination,
orientation, autres smoothing, dimensions, longue distance et bindings restent
au backlog. Aucun blocage externe identifié.
