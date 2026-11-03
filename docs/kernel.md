# Kernel commun — géométrie et recherche

## Contexte et réalisation

L'utilisateur a approuvé [les contrats de navigation](navigation.md), puis demandé
un produit unifié. Le premier composant commun est la géométrie : un seul header
public `rgn/world/geometry.h` et son implémentation sous `src/world`.
`RGN::Kernel` est désormais une bibliothèque statique C++20 réelle, partagée par
ses consommateurs ; aucune bibliothèque par helper ou copie dans Studio.

T06 livre les **valeurs et enveloppes**, T07 ajoute ci-dessous la recherche
partagée sur transitions. Collision continue, builders Ground/SVO, mouvements,
steering et coordination restent à raccorder : aucun parcours physique Studio
n'est encore qualifié.

## Contrats des valeurs

- `Vec3` utilise trois doubles. Le contexte propriétaire déclare repère et unités,
  sans ajouter une identité à chaque sommet. Les opérations ordinaires gardent
  leurs limites numériques ; elles ne clampent pas les dépassements.
- `finite()` détecte les entrées non finies. `length()` utilise `std::hypot` ;
  une longueur non représentable reste infinie. `unit()` refuse zéro/NaN/inf,
  puis met à l'échelle avant normalisation : une direction peut être représentable
  même quand la norme initiale ne l'est pas. Aucun epsilon comportemental.
- `Aabb::fromCorners` refuse bornes non finies ou inversées. La classe préserve
  ses invariants, sans setters permettant de les contourner. Les enveloppes
  ponctuelles/plates restent permises ; cela ne valide pas un volume physique.
- Inclusion et intersection incluent les frontières. La classification distingue
  point extérieur et point invalide. Fusion et centre gardent des bornes valides ;
  `std::midpoint` évite de déborder en calculant le centre de grandes boîtes.
- `fromTriangle` donne une enveloppe des trois sommets finis. Ce n'est ni un test
  d'aire, ni une admission de maillage, ni une preuve de collision. La dégénérescence
  d'un triangle reste à traiter par le builder ou la requête qui l'utilise.

Les opérations portent sur trois coordonnées : temps et mémoire auxiliaire O(1),
sans allocation, callback ou état retenu dynamique. Le coût interne de la libm
n'est pas mesuré ici. Il n'y a pas d'optimisation asymptotique revendiquée.
Ces choix reprennent les contrats T05 : S18/S21/S03 pour la propriété commune,
S41/S42/S43 pour la précision ; S44 précise le milieu arithmétique.
Voir [les sources et limites](research/refoundation_sources.md).

## Validation ciblée

[Archive des preuves](evidence/kernel-geometry.zip) :

| Catégorie | Vérifications |
| --- | --- |
| Vecteurs | Arithmétique, produits, norme, direction, refus du vecteur nul |
| Admission | Chaque axe inversé, bornes plates/ponctuelles, NaN et inf sur les axes |
| Enveloppes | Milieu, contact fermé, inclusion, point invalide, fusion sans perte |
| Triangles | Translation/rotation/échelle, sommets inclus, dégénérescence, non-finis |
| Numérique | Grandes traductions, normes très petites/grandes, dépassement visible, centre sans somme débordante |

Six CTests (cinq catégories et contrat de package) passent sous Windows/GCC 13.1
et Linux/GCC 13.3. Le package est installé puis consommé par le projet CMake
autonome sur les deux OS, sans Gradle dans le consommateur. Le test appelle de
vraies fonctions compilées et reçoit le standard C++20 par `RGN::Kernel`.
Studio est reconstruit contre ce target, et son aide exécutée ; aucun rejeu de
ses scénarios graphiques ni d'un ancien benchmark pour une modification de valeurs.

Le refus Windows initial est conservé : les cinq tests utilisant le runtime C++
échouaient au chargement (`0xc0000135`), alors que le même binaire passait avec
le chemin compilateur explicitement transmis. L'adaptateur Gradle pouvait ajouter
`PATH` à un environnement contenant `Path`. Il conserve désormais une seule
entrée, avec le compilateur en tête. Les six tests passent via le même cache,
sans ajouter de copie de DLL dans le kernel. Le déploiement des runtimes auprès
du Studio reste nécessaire à son lancement hors environnement de build.

## Portée et stockage

Les arbres configurés et préfixes de validation existants sont réutilisés ; aucun
nouveau SDK par essai. Logs/identités sont compressés, pas les binaires. Ces tests
ne qualifient pas un monde physique ni des distances arbitraires. La donnée en
double doit encore être raccordée aux builders, au modèle de mouvement et au
rendu local avant de mesurer le produit final.

## Recherche et ressources communes (T07)

### Contrats et responsabilités

Le registre propriétaire `SearchRegistry` sélectionne une factory par clé ;
`rgn.astar` désigne l'implémentation native, pas une branche recopiée dans chaque
consommateur. Les extensions sont retenues, les doublons refusés, les erreurs de
factory explicites. Le registre n'est pas global. Une query peut lui survivre ;
sa source, son budget et sa ressource amont doivent lui survivre.

`SearchSpace` expose métadonnées de révision, évaluation d'état et énumération
complète des transitions du modèle annoncé. Les identités d'état/action sont
distinctes des coordonnées. Elles gardent leur signification sous la révision
déclarée par la source, comprenant monde/profil/but/modèles/coûts pertinents.
Le provider conserve ses propres données et doit changer sa révision s'il change
la sémantique. Le registre ne peut pas démontrer la justesse d'un provider arbitraire.

Les callbacks d'évaluation/expansion sont synchrones et non imbriquées. L'expansion
alimente un scratch borné avant inspection des successeurs. Épuisement, manque de
données, source périmée, capacité absente, exception ou données numériques
invalides restent des refus typés ; aucun redémarrage implicite. `advance` limite
les expansions d'un appel, sans prétendre borner le temps d'un callback ou
réparer un monde modifié comme D* Lite.

### Algorithme et qualité

A* accepte coûts et heuristiques finis/non négatifs, avec h=0 au but. La source
garantit l'admissibilité pour tous ses mouvements ; la borne nulle est explicite.
Les états améliorés peuvent être rouverts, y compris sous heuristique inconsistante.
Les anciennes entrées du tas sont reconnues par leur coût courant et comptent
jusqu'à leur retrait dans les quotas de file/mémoire. Les priorités départagent
la frontière à f égal ; ce n'est pas un optimum global de priorité. À coût égal
pour le même état, le premier parent reste retenu.

La qualité concerne le modèle discret et l'arithmétique double, pas un optimum
physique universel ou une politique d'approximation cachée. Un provider qui
tronque une génération doit signaler le refus, pas une énumération complète.
Fondements : S02/S03/S40 pour les états, S07/S36/S40 pour la recherche, S18/S07/S06
pour les ressources ; S45 précise le contrat standard PMR. Voir le
[catalogue de sources](research/refoundation_sources.md).

### Ressources, résultat et coûts

`WorkBudget` appartient à l'appelant : credits cumulés pour relaxation, appels
de source, émissions, retraits de file, contrôle de chaîne et copie. Les
callbacks consomment aussi leurs crédits internes. Deux queries peuvent partager
le même budget sur le thread propriétaire. Aucune remise à zéro/remboursement,
aucun défaut de budget caché. Les opérations de protocole O(1) et le coût réel des
conteneurs/librairies ne sont pas une mesure en cycles CPU. Un hôte non coopératif
ne devient pas préemptable grâce à ce compteur.

Les limites explicites couvrent états, entrées de file et octets dynamiques
demandés vivants, y compris croissance transitoire et scratch PMR des callbacks.
Le contrôle fixe de query est mesuré séparément. Catalogue/factories, géométrie,
données retenues du provider et métadonnées/surcoûts de l'allocateur amont sont
hors de ce quota ; leurs propriétaires doivent les borner. Ce n'est pas un plafond
de RSS du processus. Une allocation refusée reste latente même si un callback
attrape l'exception et prétend réussir.

`copyPath` réserve les crédits de toute la copie et exige un buffer suffisant,
avant écriture. Le consommateur possède ensuite ses valeurs d'états/actions,
avec provenance ; la durée de signification des IDs appartient toujours à la
source. Ce n'est pas encore la route physique matérialisée. Une recherche
trouvée peut avoir une copie refusée sous budget : le résultat de copie doit
être traité avant publication. Pas de rapport disque implicite.

Pour N états retenus, Q entrées de file et degré D : mémoire O(N+Q+D), sans
géométrie par query. Ajustement du tas O(log Q), insertions vectorielles amorties,
mais une croissance peut copier O(Q) éléments. Recherche de record moyenne O(1),
pire O(N). La reconstruction d'un chemin de L étapes utilise O(1) de scratch et
O(L) recherches moyennes, pire O(L*N). Les commentaires d'implémentation précisent
ces hypothèses et coûts exclus ; aucun gain mesuré face à un autre moteur annoncé.

### Validation T07 et limites

[Preuves ciblées](evidence/kernel-search.zip), cinq catégories de recherche :

| Catégorie | Couverture retenue |
| --- | --- |
| Chemins | Réouverture, cycles/coûts nuls, entrées périmées, but initial, absence de chemin ; 32 graphes contre Bellman-Ford, parcours reconstruits vérifiés et ordre des voisins inversé |
| Identités | États distincts au même emplacement conceptuel, actions, provenance, priorité de frontière, buffer de sortie intact en cas de refus |
| Ressources | Frontières/zéro de quotas, deux queries sous un grant, étapes fractionnées, crédits de sortie, pic et libération, échec amont, callback masquant un quota |
| Invalidation | Révision avant/pendant/après, données manquantes, capacités, annulation/réentrance, exceptions, coûts/heuristiques invalides et dépassement numérique |
| Composition | Deux sources natives distinctes, registre/factories, durée de vie indépendante du registre, copie indépendante de la query |

Ces cinq CTests et le consommateur de package passent sous Windows/GCC 13.1 et
Linux/GCC 13.3, avec sélection explicite. Les cinq catégories géométriques T06
ne sont pas rejouées pour ce lot. Installation et consommateur CMake autonome
vérifiés sur les deux OS ; Studio relinké et son aide vérifiée, sans campagne GPU.
Le nouveau filtre Gradle refuse une sélection vide plutôt qu'un faux succès.

Sur le seul petit graphe de ressources à trois états : 368 octets dynamiques
au pic, 384 octets de contrôle, six allocations PMR et 16 crédits de recherche,
sur les deux plateformes testées. Ces chiffres excluent source/catalogue/système
et ne se transposent pas à une carte ou à un nombre d'agents. Pas de mesure
comparative CPU, ni de flamme représentative d'un monde : profilage conservé
pour les providers et scénarios suivants. Les arbres et préfixes existants sont
réutilisés ; seuls logs/identités sont archivés.

## Backend Ground privé (T08 en cours)

### Intégration locale et propriété

Le kernel compile sept sources de génération Recast v1.6.0 sélectionnées,
adaptées et épinglées localement. Aucun Detour, téléchargement, hook global
d'allocateur ou second pathfinder. Les sources sont intégrées sous
`src/world/ground/recast`, à la demande de l'utilisateur, avec leur manifeste et
leur licence ; pas de dossier vendor kernel ni de seconde bibliothèque de navigation
à distribuer. [Provenance et changements](../third_party.md#backend-ground-local).
Le SDK installe la notice zlib, pas les headers privés Recast.
Le [rejeu du déplacement](evidence/ground-source-integration.zip) vérifie les
empreintes inchangées des sources et les cinq catégories backend sous Windows
et Linux. Les anciens chemins restent uniquement dans les preuves historiques.

`RecastMemory` reçoit explicitement budget, quota d'octets et ressource PMR.
La ressource de quota est partagée avec A*, sans déplacer les algorithmes dans
le support. Un scope TLS privé route les fonctions upstream sans userdata ;
il ne contient aucun monde, choix de navigation ou autorité de publication.
L'imbrication refuse, deux threads possèdent des scopes indépendants. Le budget
et l'amont doivent survivre au propriétaire, qui n'est pas utilisé simultanément.

Chaque allocation garde sa provenance ; libérer avec un autre scope actif
ne change pas son attribution. Le quota inclut les headers de blocs et la
croissance transitoire, hors métadonnées de l'amont/RSS. Le propriétaire récupère
les blocs bruts orphelins après déroulement des objets automatiques ; aucun
remboursement de travail. Les ressources natives sélectionnées ne portent pas
d'autres handles à fermer dans ces blocs. Comptabilité O(1) par bloc, O(A)
headers retenus et O(A) nettoyage pour A blocs ; coût de l'amont exclu.

Les 282 conditions de boucle des `.cpp` consomment des crédits, ainsi que les
octets alloués. Destruction/libération restent inconditionnelles. Les helpers
inline et opérations de bibliothèque ne sont pas des cycles CPU comptés ; ce
n'est pas une garantie de délai temps réel. Fondements S21/S18/S03 et S18/S07/S03
pour les ressources, détails normatifs S45/S46 et API relue S47, dans
[le catalogue](research/refoundation_sources.md).

### Validation privée et limites

[Preuves retenues](evidence/ground-backend.zip) : cinq catégories backend
(génération, propriété, interruptions, isolation, contrats), plus les cinq
régressions A* et le contrat de package passent sous Windows/GCC 13.1 et
Linux/GCC 13.3 : onze tests ciblés par OS. Les cinq catégories backend passent
aussi sous ASan/UBSan Linux, avec détection de fuites. L'isolation concurrente
qualifie les scopes/allocations ; ce n'est pas un stress de builds complets.
Les consommateurs CMake installés passent sur les deux OS ; Studio est relinké
et son aide exécutée, sans campagne graphique.

L'injection à chacune des 161 allocations du pipeline a révélé un vrai défaut :
un contour devenait visible au destructeur avant initialisation de ses pointeurs.
L'adaptation initialise l'entrée avant d'incrémenter son compteur. Les premiers
crashes Windows/Linux et la trace UBSan restent avec les passages finaux, sans
hausse de quotas ni suppression du cas. Les limites de travail et de mémoire,
allocation amont refusée, hors scope, débordement de taille et cleanup sont vérifiés.

Sur le seul sol synthétique de ce pipeline privé : neuf polygones, seize sommets,
73 804 octets au pic demandé et 425 237 crédits par build, sur les deux OS.
Ce n'est ni un benchmark comparatif ni un budget produit recommandé. Les objets
du mesh sont encore détruits dans le test : **pas encore de builder/résultat
Ground public, d'adaptateur Ground vers A*, de mouvement ou de parcours Studio**.
La conformité géométrique externe, le repère double/local, les paramètres publics
et leurs cinq catégories T08 restent à réaliser ; T08 reste ouvert.

Les arbres/SDK existants sont réutilisés. L'instrumentation est une cible optée
du même arbre Linux, hors build produit. L'audit amont sélectionné est conservé
comme entrée de comparaison T08 ; l'archive contient logs et identités, pas de
SDK, binaire ou clone complet.
