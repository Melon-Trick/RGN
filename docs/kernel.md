# Kernel commun — géométrie et recherche

## Contexte et réalisation

L'utilisateur a approuvé [les contrats de navigation](navigation.md), puis demandé
un produit unifié. Le premier composant commun est la géométrie : un seul header
public `rgn/world/geometry.h` et son implémentation sous `src/world`.
`RGN::Kernel` est désormais une bibliothèque statique C++20 réelle, partagée par
ses consommateurs ; aucune bibliothèque par helper ou copie dans Studio.

T06 livre les **valeurs et enveloppes**, T07 ajoute la recherche partagée,
T08 Ground et T09 les mouvements/parcours observés décrits ci-dessous.
La [tranche Ground de Studio](studio.md#scene-edits) est qualifiée dans son hôte
coplanaire. T11 ajoute le [provider Volume](#volume-provider) ; sa recherche et
le vol restent à raccorder. Collision/physique génériques, steering, coordination
et longue distance ne sont pas déclarés qualifiés par ces tranches.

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

<a id="ground-backend"></a>

## Backend Ground privé — première unité T08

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

Les 279 conditions de boucle des `.cpp` consomment des crédits, ainsi que les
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
Ce n'est ni un benchmark comparatif ni un budget produit recommandé. Cette
première unité privée détruisait encore son mesh dans le test. La façade et
les cinq catégories publiques sont réalisées ci-dessous ; les mouvements et
parcours physiques Studio restent ouverts.

Les arbres/SDK existants sont réutilisés. L'instrumentation est une cible optée
du même arbre Linux, hors build produit. L'audit amont sélectionné est conservé
comme entrée de comparaison T08 ; l'archive contient logs et identités, pas de
SDK, binaire ou clone complet.

<a id="ground-compact-span-count"></a>

### Comptage des spans dans le filtre de hauteur — T133

Le dernier filtre Recast compte les spans praticables au moment où il
connaît leur état final. Il vérifie l'index compact sur 24 bits et le
plafond de 63 spans praticables par colonne. Le constructeur du champ
compact reçoit ce compte avant d'allouer ses tableaux. La validation
séparée et le recomptage étaient deux lectures du même champ filtré.
La fusion enlève ces deux lectures O(C+S), pour C colonnes et S spans
bruts, avec O(1) état temporaire et sans allocation ajoutée. La
compaction conserve son remplissage et son calcul des connexions.
Le filtre est régénéré depuis les sources Recast épinglées et son
changement figure au manifeste de l'adaptation.
[Recast, contrat du champ compact](https://recastnav.com/group__recast.html) ·
[Kalibera et Jones, comparaison de mesures](https://kar.kent.ac.uk/33611/) ·
[Gregg, attribution des coûts CPU](https://www.brendangregg.com/flamegraphs.html).

La sonde temporaire mesure le détail Ground du banc T131. Le temps
CPU est celui du processus Linux WSL Debug dans chaque étape, hors
recherche et simulation. Les crédits d'allocation sont les octets
demandés et facturés par le backend Recast. Les temps d'une
capture servent à attribuer le coût.

| Étape de référence | Crédits à 8 passages | Allocation comprise | CPU (ms) | Crédits à 32 passages | Allocation comprise | CPU (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Découpe Studio | 9 | 0 | 0,104 | 33 | 0 | 0,317 |
| Préparation Recast | 5 409 | 5 292 | 0,449 | 19 833 | 19 404 | 1,367 |
| Raster | 2 192 517 | 1 081 368 | 14,704 | 8 039 229 | 3 965 016 | 44,766 |
| Filtres, contrôle et compaction | 1 526 760 | 294 156 | 13,805 | 5 598 120 | 1 078 572 | 45,355 |
| Érosion, distances et régions | 2 608 461 | 1 166 760 | 23,697 | 9 564 357 | 4 278 120 | 72,595 |
| Contours, mesh et export | 2 169 099 | 410 679 | 22,354 | 7 953 363 | 1 505 823 | 64,644 |
| Table d'offres Ground | 15 453 | 0 | 3,508 | 56 661 | 0 | 10,656 |

Le lot filtres et compaction économise 168 237 crédits à huit passages
et 616 869 à 32, soit 18 693 par tuile. Les deux scans supprimés
coûtaient C+S et 2C+S+1 crédits. Le banc utilise C = 2 720 et S = 5 266.
Le relief natif économise 12 228 crédits sur quatre compactions et
retrouve la rampe, la marche et leurs refus de capacité. Les crédits
d'allocation de la compaction sont identiques. Le temps CPU observé
pour les filtres et la compaction passe de 45,355 à 38,948 ms sur
32 passages, avec une seule capture par version. Le relief passe de
0,674 à 0,691 ms. Ces relevés localisent les étapes et la réduction
déterministe de parcours, sans estimation robuste du gain CPU.

Sur 32 passages, la navigation passe de 34 921 064 à 34 304 195 crédits.
Le pic de détail est de 198 600 octets et le pic PMR hôte de 433 264
octets. Les huit corps terminent les 256 transferts sous le grant de
comparaison de 40 millions. Avec les 30 millions du plafond standard,
ils s'arrêtent encore au repos après 27 passages et 216 transferts,
avec les fenêtres libérées.
[Sondes et relevés](evidence/t133-ground-detail.zip) ·
[Corpus régional T131](studio.md#studio-long-regional-group).

Les 22 cas ciblés passent sur Windows et Linux, dont les trois
fixtures OBJ, les éditions régionales, le quota et le contrôle des
colonnes de 63 et 64 spans. Après l'expiration de la régénération
CMake sous WSL, le rejeu Linux a réutilisé le plan Ninja local et
lancé directement le nouveau contrat de compaction. Les cas
`compact-range` et `aborts` passent sous ASan et UBSan Linux.
Les sondes ont été retirées des exécutables normaux. Le formatage
épinglé et le nommage des fichiers C++ possédés modifiés passent.
[Portée de validation](../tools/test/DEVELOPMENT.md).

<a id="ground-watershed-updates"></a>

### Mises à jour du watershed dans sa file de niveaux — T134

Chaque expansion sélectionne les mises à jour à partir des régions et
distances au début du balayage. Elle les applique ensuite dans l'ordre
des cases sélectionnées. Les cases déjà consommées portent désormais
la mise à jour et son successeur jusqu'à l'application. Le marqueur
de consommation est rétabli avant tout autre parcours de la file. Un
refus de travail interrompt le champ compact encore privé du build.
Pour Q cases visitées et D mises à jour, le balayage et l'application
restent en O(Q+D), avec O(1) espace supplémentaire au lieu de O(D).
La croissance de la file d'entrée conserve sa propre comptabilité.
[Recast épinglé, expansion et fusion](https://github.com/recastnavigation/recastnavigation/blob/6dc1667f580357e8a2154c28b7867bea7e8ad3a7/Recast/Source/RecastRegion.cpp) ·
[WG21, représentation copiée et contrainte de taille](https://eel.is/c++draft/bit.cast) ·
[Kalibera et Jones, protocole de comparaison](https://kar.kent.ac.uk/33611/).

La sonde Linux Debug sépare l'érosion, le champ de distances et les
régions. Chaque couple indique les valeurs avant et après. Les octets
sont les demandes cumulées au backend, déjà incluses dans les crédits.
Le temps CPU d'une capture par version sert à situer les étapes.

| Corpus | Étape | Crédits | Octets | CPU (ms) |
| --- | --- | ---: | ---: | ---: |
| 8 passages, 9 builds | Érosion | 371 340 → 371 340 | 21 708 → 21 708 | 5,903 → 6,189 |
| | Distances | 600 426 → 600 426 | 86 832 → 86 832 | 8,805 → 9,052 |
| | Régions | 1 636 695 → 1 305 279 | 1 058 220 → 726 804 | 8,860 → 8,196 |
| 32 passages, 33 builds | Érosion | 1 361 580 → 1 361 580 | 79 596 → 79 596 | 21,737 → 21,753 |
| | Distances | 2 201 562 → 2 201 562 | 318 384 → 318 384 | 29,944 → 29,357 |
| | Régions | 6 001 215 → 4 786 023 | 3 880 140 → 2 664 948 | 30,098 → 28,321 |
| Relief, 3 builds | Érosion | 24 672 → 24 672 | 1 134 → 1 134 | 0,288 → 0,302 |
| | Distances | 37 068 → 37 068 | 4 536 → 4 536 | 0,397 → 0,394 |
| | Régions | 134 304 → 123 112 | 100 096 → 88 904 | 0,618 → 0,567 |
| OBJ irrégulier, 2 builds | Érosion | 852 932 → 852 932 | 34 122 → 34 122 | 10,654 → 9,861 |
| | Distances | 1 212 469 → 1 212 469 | 136 488 → 136 488 | 14,533 → 12,334 |
| | Régions | 2 250 993 → 2 135 585 | 862 732 → 747 324 | 24,064 → 19,182 |

Sur 32 passages, la file différée montait à 288 mises à jour dans
un balayage et allouait 1 215 192 octets en 1 617 appels cumulés.
Ces appels disparaissent. Le cas irrégulier atteint 2 342 mises à
jour et 382 entrées de fusion, contre deux entrées de fusion sur le
parcours régional. Les files de niveaux peuvent atteindre 5 236
cases sur l'OBJ. Réduire la réserve initiale à partir du seul parcours
régional aurait ignoré cette dispersion. Conserver le vecteur d'un
niveau au suivant prolongerait sa résidence pendant d'autres phases.
Les 47 empreintes des régions du champ compact concordent.
Les preuves, les 256 transferts, l'arrivée et les pics publiés de
détail et de PMR sont identiques sur le cas long.
[Sondes et captures T134](evidence/t134-ground-watershed.zip).

Les huit corps terminent les 32 passages avec 33 089 003 crédits
au lieu de 34 304 195 sous le grant de comparaison. Les 30 millions
du plafond standard permettent 28 passages et 224 transferts au lieu
de 27 et 216. Le groupe s'arrête au repos, sans transfert partiel,
et libère les fenêtres. Les deux OS donnent les mêmes crédits.
Les 22 cas ciblés passent par OS, avec la catégorie de compaction
lancée directement depuis l'arbre Linux existant. Les catégories
`generation` et `aborts` passent sous ASan et UBSan Linux.
[Portée de validation](../tools/test/DEVELOPMENT.md).

<a id="ground-raster-span-pool"></a>

### Pages de spans rasterisées à la demande — T135

Le champ de hauteur réemploie en priorité les spans retirés par la
fusion. Quand la liste de réemploi est vide, il délivre la prochaine
case de la page courante ou demande une page sous le quota existant.
Une page reste possédée par le champ avant toute délivrance de case.
Le curseur retire la boucle qui reliait d'avance chaque case neuve.
Pour P pages de B cases, il économise O(P×B) écritures et vérifications
de boucle. Chaque délivrance ou réemploi est en O(1), hors coût de
l'allocateur amont. Le stockage des pages reste O(P×B), avec O(1)
état de curseur par champ. La taille des pages et les règles de fusion
restent identiques. Une arène monotone retiendrait aussi les spans
retirés. Des pages plus petites modifieraient le nombre de demandes,
alors que le pic observé varie de 513 à 39 065 spans selon le corpus.
[Recast épinglé, rasterisation](https://github.com/recastnavigation/recastnavigation/blob/6dc1667f580357e8a2154c28b7867bea7e8ad3a7/Recast/Source/RecastRasterization.cpp) ·
[WG21, arène monotone](https://eel.is/c++draft/mem.res.monotonic.buffer.mem) ·
[Johnstone et Wilson, fragmentation et surcoûts](https://doi.org/10.1145/301589.286864).

La sonde Linux Debug couvre l'appel raster. Les octets sont facturés
dans les crédits de pages. Le coût hors pages de l'insertion couvre
les visites et fusions de spans. Le reste couvre l'appel raster et
le découpage des triangles. Le temps CPU provient d'une capture par
version et sert à situer les coûts.

| Corpus | Pages | Octets de pages | Crédits de pages avant → après | Insertion hors pages | Reste du raster | CPU (ms) avant → après |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 8 passages, 9 builds | 27 | 884 952 | 940 248 → 884 952 | 87 939 | 967 797 | 14,495 → 12,858 |
| 32 passages, 33 builds | 99 | 3 244 824 | 3 447 576 → 3 244 824 | 322 443 | 3 548 589 | 57,733 → 48,672 |
| Relief, 4 builds | 4 | 131 104 | 139 296 → 131 104 | 2 048 | 32 788 | 0,672 → 0,425 |
| OBJ irrégulier, 2 builds | 36 | 1 179 936 | 1 253 664 → 1 179 936 | 240 466 | 2 966 463 | 53,553 → 44,758 |

Les 48 empreintes des colonnes, des intervalles ordonnés et des zones
avant filtres concordent. Le nombre de pages, le pic de spans vivants et
le nombre de fusions concordent aussi. Le curseur augmente de 8 octets
la taille du champ et son pic de construction sur les deux plateformes.
Les 32 passages passent de 33 089 003 à 32 886 515 crédits, soit
202 488 économisés après le coût du curseur. Sous 30 millions, les huit
corps atteignent 29 passages et 232 transferts contre 28 et 224. Ils
s'arrêtent au repos et libèrent les fenêtres. Au grant de comparaison,
les 256 transferts, l'arrivée et les preuves sont identiques.
[Captures et scripts T135](evidence/t135-ground-raster.zip) ·
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/).

Les 22 cas ciblés passent sur chaque OS, avec le contrat de
compaction lancé directement sous Linux. Le scénario de refus remplit
la première page, force le réemploi du span fusionné à capacité
exacte, puis vérifie le refus de la seconde page et la libération
des blocs. `generation` et `aborts` passent sous ASan et UBSan Linux.
Le formatage et le contrôle de nommage du test modifié passent.
[Portée de validation](../tools/test/DEVELOPMENT.md).

<a id="ground-local-topology-reuse"></a>

### Topologie Ground commune aux repères distincts — T137

`RecastGroundBuilder::buildWithTopologyReuse` accepte un seul mesh
résident du même propriétaire mémoire. Le builder vérifie le repère,
les bornes, la précision d'aller-retour, les triangles dégénérés et
les limites de grille avant toute comparaison. Le témoin conserve
les sommets convertis, ordonnés par triangle, et les paramètres
effectifs de Recast. L'égalité est bit à bit pour les flottants,
y compris les zéros signés. L'ordre et l'orientation des triangles
participent à la comparaison. Le chemin de réemploi exige le
mode d'arrondi au plus proche et un environnement flottant commun.
Le constructeur ordinaire garde son contrat et ne retient aucun
témoin. Un témoin est aussi omis s'il dépasse le reste du quota de
travail ou d'octets retenus après la construction.
[Recast, entrée et configuration](https://recastnav.com/group__recast.html) ·
[WG21, propriété partagée](https://eel.is/c++draft/util.smartptr.shared) ·
[Bazel, réemploi à partir des entrées effectives](https://bazel.build/remote/caching).

Les vues conservent chacune les paramètres physiques demandés, le
repère et la révision. Le quota retenu du propriétaire porte une
seule fois les tableaux immuables. Le résultat indique les octets
de topologie accessibles, y compris ceux déjà facturés. Le contrôle
fixe est compté séparément de la mémoire PMR. Pour le sol natif,
le contrôle déclaré d'une construction ordinaire passe de 272
à 408 octets avec le propriétaire de topologie séparé. Studio examine seulement
l'autre case de ses fenêtres vivantes et prépare les offres dans le
nouveau repère. La preuve de mouvement reste liée à sa propre scène
et à son propre ticket. Un cache global élargirait la rétention et
l'invalidation. Une empreinte seule ne permettrait pas de vérifier
l'identité des entrées.

Pour T triangles, la préparation et la comparaison facturée
prennent O(T) travail. Le témoin occupe O(T) octets, soit neuf
flottants par triangle. La comparaison ajoute O(1) état, hors
tableaux de préparation, et chaque vue ajoute O(1) contrôle. En cas
de différence, le travail normal de Recast reste dû. La préparation
à la demande conserve le quota des tableaux temporaires.

| Banc | Mesure | Construction → réemploi |
| --- | --- | ---: |
| Sol natif, deux triangles | Crédits du builder | 391 667 → 103 |
| Sol natif, deux triangles | Allocations PMR | 54 → 3 |
| Sol natif, deux triangles | Pic temporaire, octets | 74 006 → 194 |
| Ground régional, douze triangles | Crédits du builder | 883 041 → 613 |
| Ground régional, douze triangles | Pic temporaire, octets | 153 816 → 684 |
| Ground régional, huit passages | Navigation, crédits | 7 997 784 → 1 820 800 |
| Ground régional, 32 passages | Navigation, crédits | 32 001 756 → 4 646 500 |
| Ground régional, 32 passages | Pic PMR hôte, octets | 433 272 → 385 248 |

Sur 40 demandes Ground à repères distincts, 38 réemploient une
topologie et deux la construisent. Un premier build de douze
triangles paie 12 crédits et 432 octets pour son témoin. L'édition
de collision introduit une tuile à 24 triangles et déclenche sa
reconstruction. Cette tuile ajoute 24 crédits et 864 octets à
son build de référence. Les trois tableaux d'une vue réutilisée
concordent avec une reconstruction indépendante dans le repère
translaté. Les tests vérifient qu'un changement d'un ULP du
sommet, l'ordre, la grille ou les réglages suffisent à reconstruire.
[Sondes et captures T137](evidence/t137-ground-local-topology.zip) ·
[Kalibera et Jones, portée des comparaisons](https://kar.kent.ac.uk/33611/).

Le parcours Ground de 32 passages termine les 256 transferts sous
le quota standard de 30 millions, avec les mêmes arrivées, le même
reçu différé et les mêmes compteurs de preuve physique. Sous un
quota d'essai de 3,5 millions, il s'arrête au repos après 22
passages et 176 transferts, sans fenêtre retenue. Le Volume conserve
les mêmes résultats sur le corpus. Les 51 cas ciblés par OS et
les huit catégories sous ASan/UBSan Linux passent. Le formatage
épinglé et le contrôle de nommage des quatre unités modifiées passent.
[Portée de validation](../tools/test/DEVELOPMENT.md).

## Ground public T08

### Contrats réalisés

`GroundBuilder` construit synchroniquement un candidat possédé, sans publier ou
modifier le monde. `RecastGroundBuilder` fournit l'implémentation locale ;
`GroundMesh` expose des vues constantes de sommets, polygones, coins/voisins,
configuration, repère et révision. Il ne garde ni triangles empruntés, ni budget,
ni temporaires Recast. La ressource PMR doit lui survivre. Le résultat possède
son contrôle fixe ; les octets dynamiques retenus ont leur propre quota.

`SourceRevision` est partagé sous `rgn/support/source_revision.h` : monde et
recherche dépendent de cette valeur commune, sans dépendance `world → planning`.
Son propriétaire définit les données/configurations concernées. Pour une recherche,
le composite inclut aussi but, modèles et coûts ; égalité n'est pas une validation
du monde. Aucune identité globale, source copiée ou couche Engine supplémentaire.
Fondements de composition/propriété : S18/S21/S03, recherche : S07/S36/S40.

Les triangles d'entrée sont en double dans le monde déclaré. Le build reçoit
origine, axe vertical cardinal signé et bounds locaux contenant tous les sommets.
Les six repères sont directs ; pas de normalisation ou clipping implicites.
La conversion locale float et le retour aux entrées respectent l'erreur maximale
par composante demandée. Le mesh conserve ses positions/centres **en double local**,
avec le repère ; il ne leur ajoute pas une grande origine qui écraserait les
petits décalages. Cela ne recrée aucune précision perdue par l'hôte. Fondements :
S41/S42/S43 ; conversion vers le backend local retenu : S21.

Tous les paramètres `GroundSettings` et quotas sont explicites, sans défaut
comportemental. Le mesh expose l'espacement effectif des cellules, après conversion,
et les demandes physiques originales. Hauteur/rayon sont arrondis au voxel
supérieur, montée au voxel inférieur ; le rapport expose ces valeurs et la grille.
Pente, erreur de contour, arêtes et régions gardent les unités déclarées. L'erreur
de conversion ne comprend pas la discrétisation voxel/contour, ni une preuve de
collision. Les filtres Recast et watershed forment cette implémentation ; aucun
algorithme différent n'est sélectionné implicitement selon la scène.

Les limites de représentation refusent avant troncature : hauteur compacte
3–255 voxels, rayon au plus 127 voxels, index de span sur 24 bits, au plus 63
spans marchables par colonne pour les connexions, plage verticale Recast et
carrés de diagonale/arête représentables en entier signé. Les normales float
doivent aussi être calculables. Ce sont des invariants du backend, pas des
budgets cachés à augmenter. Les diagnostics d'erreur/avertissement refusent
la publication du candidat ; un retour booléen seul ne suffit pas.

`GroundSearchSpace` est un adaptateur de connectivité vers le contrat A*
existant : état = polygone, action = coin source, coût = distance locale entre
centres, borne heuristique nulle explicite. Il inspecte tous les voisins sous
crédits, sans géométrie allouée par agent, projection d'endpoints ou lien de saut
inventé. La qualité concerne ce graphe de centres ; ce n'est pas un corridor
lissé ni une trajectoire physique. Ground reste une topologie locale par profil,
sans couture multi-tuile, streaming ou exécution hôte déjà qualifiés.

### Validation et preuves retenues

[Archive ciblée](evidence/ground-topology.zip) : sept CTests Ground sur Windows
et Linux, regroupés en cinq catégories ; les cinq régressions A* et le contrat de
package sont rejoués pour l'identité commune. Les consommateurs installés exercent
réellement Ground via le seul SDK public, sur les deux OS. Studio est relié et son
aide exécutée, sans campagne graphique ni mouvement animé.

| Catégorie | Couverture |
| --- | --- |
| Génération | Sol, détour autour d'un trou, plateformes disjointes/refus de chemin dans les deux sens, entrées vides/invalides, colonnes non représentables |
| Paramètres | Pente, dégagement sous plafond, rayon, marche franchissable/refusée, discrétisation effective, sous-flux de normale et carrés débordables |
| Précision/révisions | Six axes à 10¹²/10¹⁶, coordonnées locales conservées, erreur de conversion refusée, échelle/ordre des triangles, nouveaux candidats sans mutation de l'ancien |
| Consommation | `nav_test`, `dungeon`, `undulating`, chaque topologie inspectée, trajet dans la composante principale vérifié aller/retour contre Dijkstra, géométrie modifiée puis reconstruite sous autre révision |
| Ressources | Frontières exactes/zéro de quotas, chaque allocation refusée à son tour, échec amont typé, durée de vie/libération, crédits cumulés build/recherche, packages et profilage opté |

Les sept cas Ground et les cinq cas privés passent aussi sous ASan/UBSan Linux
avec détection de fuites. Les rouges sont conservés : connexions de couches
perdues malgré succès booléen, carré d'arête débordable, origine nulle du
consommateur externe incompatible avec l'erreur choisie, puis sélection naïve
du polygone zéro. Les deux derniers correctifs concernent le consommateur de
test pour tous les corpus : origine issue de l'enveloppe et composante issue de
la topologie. Aucun nom de fixture, tolérance augmentée ou chemin fourni au kernel.

Mesures du build Debug Linux, avant le rebuild d'édition et hors objets de test,
contrôle fixe et métadonnées de l'amont/RSS :

| Corpus | Triangles | Polygones | États du trajet | Pic temporaire demandé | Retenu demandé | Crédits du build |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| nav_test | 1 612 | 205 | 17 | 1 319 939 o | 34 960 o | 7 415 709 |
| dungeon | 10 133 | 119 | 33 | 1 281 693 o | 19 304 o | 6 089 397 |
| undulating | 5 202 | 542 | 18 | 1 593 241 o | 93 680 o | 8 395 756 |

Sur le petit sol synthétique des ressources : 73 998 octets temporaires au pic,
1 392 retenus et 272 de contrôle fixe, 429 300 crédits, identiques sur les deux OS.
Les images de l'archive proviennent des captures natives et ont été inspectées :
mesh gris, liens de centres orange, départ vert, but rouge ; axes locaux cohérents.
Les régions disjointes restent disjointes. Une capture ne prouve pas l'arrivée
physique d'un agent ou l'accessibilité de toute une carte avec ce profil.

La flamme réelle perf/FlameGraph couvre vingt rejeux externes Debug, incluant
chargement OBJ, deux constructions, oracle et A*. Les poids sont ceux des
périodes `cpu-clock:u` à 199 Hz, pas le compte de samples. Son rôle est diagnostic,
sans comparaison Release ou gain annoncé. Les fichiers sources des captures,
logs, empreintes et flamme restent compressés ; aucun SDK/binaire archivé.

### Fermeture des contours et fin de T08

Les deux limites amont de 40 000 pas sont retirées. Les parcours géométrique
et de régions ont un contrat privé explicite ; ils ferment sur l'état orienté
initial ou rendent un refus. Pour S spans et quatre directions, la garde utilise
au plus 4S transitions et O(1) de mémoire auxiliaire. Cette borne structurelle
signale une topologie incohérente ; les crédits publics peuvent interrompre avant.
Les sorties restent non publiées après refus. Une arête manquante ne produit plus
un retour précoce ressemblant à un contour terminé.

[Preuves de correction](evidence/ground-contours.zip) : le rouge produisait
20 001 sommets pour 24 006 attendus. Après correction, les rectangles 12 000×3
et 3×12 000 rendent chacun les 24 006 sommets et 48 008 crédits de parcours de
régions. Les cycles ne revenant pas au départ, arêtes incohérentes et budgets
épuisés au-delà de l'ancien plafond refusent. Le builder public est aussi testé
sur deux sols longs de 12 000 unités, sans perdre leurs extrémités.

Le tableau de contours peut croître sous le même quota : sa réallocation réussie
est une information de progression. Elle ne fait plus refuser un build complet.
Les diagnostics de géométrie incomplète restent refusants. Le cas à neuf trous
exerce la croissance et chaque échec d'allocation de ce pipeline est injecté,
avec vérification de libération. Les réserves initiales restent des choix de
conteneur sous quota ; le nombre de passes aux niveaux intermédiaires définit
la variante watershed conservée. Sa phase de niveau zéro converge sans plafond
d'itérations, sous crédits publics. Aucun budget ni tolérance n'est augmenté.

Treize CTests ciblés (cinq backend, sept Ground, package) passent par OS ; douze
cas backend/Ground passent sous ASan/UBSan Linux. Les consommateurs CMake installés
passent sur les deux OS ; Studio est relié et son aide exécutée. Les captures des
trois corpus sont identiques octet par octet à la référence conservée. Le manifeste
et l'adaptation déterministe sont vérifiés, sans réécriture d'entrées inchangées.
La flamme de l'unité précédente reste sa référence diagnostique ; ce correctif
ne revendique pas d'accélération ni de qualification Release.

**T08 est terminé dans son périmètre de construction/topologie Ground et adaptation
à la recherche commune.** Les cinq catégories ciblées, corrections et limites
sont documentées ici. La preuve locale de fermeture s'appuie sur le modèle Recast
S21 ; les alternatives avec états visités et détection de cycles sont discutées
avec S48/S49. Ce n'est pas un DFS ajouté au runtime ni une promesse sur toute
représentation ou géométrie physique arbitraire.

La construction Ground ne clôt ni les deux parcours Studio ni le produit :
mouvements hôtes marche/saut/dash/vol, Volume/SVO, collision continue, suivi,
smoothing/steering, multi-agent, longue distance et bindings restent au backlog.

<a id="movement-models"></a>

## Mouvements hôtes — première unité de T09

Le socle natif contient désormais un contrat de modèle, un registre local par
profil et `prepareMovement`. Les modèles configurés de marche, dash et saut
partagent géométrie double, `SourceRevision`, `WorkBudget` et `WorkContext` avec
la recherche. L'ancien contexte dédié à A* disparaît ; ni mouvement ni monde
n'a besoin de dépendre d'A*. Aucun nouveau produit, SDK parallèle ou ancien
contrôleur n'est réinstallé.

**Évolution de la surface publique.** Les factories nommées de cette première
tranche sont désormais retirées : [les déclarations et leur builder](#declarative-movement)
composent les mêmes calculs communs. La description et les preuves suivantes
conservent le contexte de qualification initial ; elles ne prescrivent plus une
API par comportement de démonstration.

### Contrats et choix

- **État/requête.** Position, vitesse, support optionnel et identité d'état hôte
  sous révision ; corps opaque et durée explicites. La position seule ne définit
  pas l'identité d'un état de recherche. Les données supplémentaires de posture,
  orientation ou ressources restent possédées par l'hôte, cohérentes et bornées.
- **Modèle.** Instance configurée retenue ; prédiction, échantillon et enveloppe
  d'un intervalle sont substituables. Le candidat est une valeur non modifiable
  par ses accesseurs, avec requête/programme et révisions ; pas d'objet virtuel
  ou allocation dynamique par action. Les tokens d'extension restent sous la
  propriété/révision du modèle et de la source. Un modèle hôte non polynomial
  est exercé sans branche supplémentaire dans le consommateur.
- **Primitives natives.** Marche/dash : cubique d'Hermite en base Bézier, positions
  et vitesses aux endpoints. La marche exige un support continu ; le dash exige
  le respect des contacts déclarés aux endpoints, sans sol continu imposé. Les
  profils choisissent leurs limites et durée ; le nom dash ne crée pas une
  vitesse ou un changement de vitesse caché. Saut : même noyau, composante
  verticale balistique sous gravité uniforme et changements de vitesse explicites
  au départ/à l'arrivée. Les limites verticales portent sur la vitesse ascendante
  de décollage et la valeur absolue de vitesse pré-contact à l'atterrissage.
  L'hôte vérifie aussi sa capacité à réaliser les changements de vitesse.
- **Validation.** `prepareMovement` contrôle entrées/configuration, révisions,
  endpoints et leur vitesse/état, puis consulte le monde physique. Celui-ci
  doit certifier tout le corps, contacts et capacités sur le mouvement entier.
  Une couverture endpoints seule est `unsupported/coverage`. Les callbacks
  synchrones et leurs vues ne s'échappent pas ; ils ne publient et n'appliquent
  rien. Les métadonnées sont O(1), les propriétaires sérialisent leurs mutations.
  Les révisions incluent configuration, géométrie et état hôte pertinents.
- **Refus.** Crédits/quota épuisés, allocations échouées, révisions modifiées et
  échecs de sampler restent latents, même si un callback les ignore et retourne
  `ready`. Les exceptions sont traduites ; aucun candidat après refus. La cause
  physique est conservée pour `refused/unsupported`, sans retry ou renouvellement.
- **Ressources.** Les settings natifs, tolérances et quotas sont tous fournis.
  L'arène PMR standard d'une préparation récupère son scratch même après exception.
  Le quota compte les blocs amont, croissance/surcoût de l'arène compris, jusqu'au
  retour ; libérer un conteneur n'y rembourse pas des crédits. Modèles conservés,
  registres, données hôtes et ressource système sont hors de ce quota et restent
  sous leurs propriétaires explicites. Les modèles natifs ne demandent aucun
  scratch dans le cas d'une vue physique sans obstacles allouants. Ce n'est pas
  une mesure de RSS ni une promesse sur les allocations d'une extension.

Les courbes sont des primitives proposées, pas du smoothing de chemins déjà
validés. Bornes de dérivées par enveloppe conservative des contrôles : elles
peuvent refuser une primitive réalisable. Enveloppes de position par intervalles
à arrondis extérieurs `nextafter`, sous doubles IEC 559 sans fast-math ; intervalle
large peut nécessiter une subdivision hôte sous quota. L'erreur des endpoints
est comparée aux tolérances publiques. Dépassements numériques refusent.
Fondements/alternatives : S01/S02/S03, S50/S51/S52 et S18/S45/S03 dans
[le catalogue](research/refoundation_sources.md). Les décisions et leurs limites
sont décrites dans cette section ; Git conserve le contexte actif T09 précédent.
L'inclusion de la primitive numérique n'est pas une preuve de la physique d'un
hôte arbitraire ; les implémentations hôtes doivent respecter ces contrats.

### Validation et limites actuelles

[Preuves ciblées](evidence/movement-models.zip) : onze CTests par OS (Windows/GCC
13.1, Linux/GCC 13.3) : cinq mouvements, cinq A* après extraction du contexte et
package ; consommateurs CMake installés compilés/exécutés sur les deux OS.
Les cinq catégories mouvements passent aussi sous ASan/UBSan Linux avec détection
des fuites et arrêt sur erreur. Les arguments et codes de sortie sont conservés.
Les premiers lancements du pilote WSL instrumenté transmettaient mal les variables
du shell ; ils ne qualifiaient aucun test. Le lancement final utilise des arguments
directs `--exec`, sans shell intermédiaire. Aucun seuil n'a été modifié pour passer.

1. **Extensions/profils** : registre vide, clés invalides/dupliquées/inconnues,
   rétention, modèle hôte cosinus, capacités/coûts/priorités par profil, settings invalides.
2. **Physique proposée** : supports, portée et vitesses de saut, plafond, dash
   intercepté malgré endpoints libres et corps élargi ; variations échelle,
   translation, axe et direction de parcours. Hôte de test à boîtes fixes,
   subdivision d'enveloppes et témoin de collision, pas deux points échantillonnés.
3. **Numérique** : comparaison analytique balistique/Hermite, 160 courbes avec
   vitesses non nulles et 101 échantillons par sous-intervalle, translation à
   10⁸, rotation de gravité, endpoints, constante à 10³⁰⁰ et subnormales,
   refus des valeurs invalides/débordements. Cette campagne n'est pas une preuve
   exhaustive de l'arithmétique sur tous les doubles.
4. **Validité/protocole** : monde/modèle modifiés, révision rendue incohérente,
   endpoints erronés, couverture partielle, absence de bornes/NaN, exceptions
   et erreurs du sampler ignorées par l'hôte.
5. **Ressources** : crédits exacts/insuffisants/cumulés, zéro scratch natif,
   quota nul, refus amont et exceptions aval, allocations ignorées par callbacks,
   libération après succès/refus/exception et copie de candidat.

L'unité initiale ci-dessus prépare/valide des mouvements. L'unité suivante ajoute
leur génération Ground et la recherche mixte ; aucune commande n'est encore
appliquée et aucune arrivée n'est observée par cette première unité. T09 restait ouvert jusqu'au parcours
appliqué/observé. Studio, Minecraft, Volume, multi-agent et longue distance ne
sont pas qualifiés par ces modèles.

<a id="movement-gravity-revision"></a>

### Révision de la gravité avant la prédiction — T173 P02

La préparation commune lit la gravité après la réservation initiale de
travail, puis contrôle la révision du monde et du modèle avant `predict`.
L'hôte peut avancer la révision pendant la lecture. Le témoin Windows a
reproduit l'appel au modèle sur cette révision périmée. L'appel pouvait
épuiser le budget de prédiction et rendre le diagnostic de révision moins
précis. Après correction, le témoin reçoit `stale`, avec le travail déjà
consommé, zéro prédiction et zéro validation. Un budget initial vide
refuse sans lire la gravité. La préparation stable conserve les crédits
mesurés par les tests à budget exact.

Le contrôle réutilise la garde de la tentative, en O(1) temps et espace
hors accès aux révisions du modèle et du monde. Laisser le seul contrôle
après `predict` permettrait de poursuivre après une invalidation détectable.
Figer la gravité dans la configuration déplacerait une donnée du monde
vers le profil et changerait les services hôtes. La propriété de thread et
les révisions publiées définissent la cohérence de ces lectures.
[MuJoCo, modèle de simulation et gravité](https://mujoco.readthedocs.io/en/stable/programming/simulation.html),
[OMPL, validation des mouvements par l'hôte](https://ompl.kavrakilab.org/stateValidation.html),
[Nav2, fraîcheur des entrées du contrôleur](https://api.nav2.org/nav2-rolling/html/controller__server_8cpp_source.html).

Les cinq CTests `movement` de la sélection passent sous Windows et Linux
x64 dans les arbres existants. Le connecteur de reprise repasse aussi après
relien du noyau sur les deux plateformes. Clang-tidy analyse les deux unités
et couvre 20 fichiers sans diagnostic, avec 682 hors portée. Clang-format
22.1.8 vérifie les 702 fichiers concernés par le formateur.
[Périmètre](../tools/test/DEVELOPMENT.md).

<a id="movement-local-curves"></a>

### Courbes relatives et coût des scènes translatées

Le banc natif de préintégration T09 a exposé une dépendance indésirable des
enveloppes à l'origine du monde. Répéter des coordonnées absolues dans les
intervalles Bézier gonflait les bornes et forçait le validateur du corps à
subdiviser massivement. La régression ciblée compare les mêmes sous-intervalles
aux origines 10³, 10⁸ et 10¹² : le rouge « translation inflated interval bound »
est conservé dans [les preuves](evidence/ground-movements.zip).

Contrôles, échantillons et bornes emploient désormais le repère initial du
mouvement ; l'origine est ajoutée une fois, avec arrondis extérieurs pour les
bounds. Les endpoints rendent leurs doubles déclarés et sont inclus explicitement
aux intervalles correspondants. Les propriétés Hermite/Bézier sont préservées
en arithmétique réelle ; les derniers bits numériques peuvent changer. Les
tolérances publiques, limites dynamiques et contrôles de collision sont conservés.
Temps/espace des primitives restent O(1), sans nouvelles données retenues par
candidat. Il s'agit d'un meilleur conditionnement/constantes, pas d'un changement
d'ordre asymptotique. Fondements/alternative : S50/S51/S52 ; décision D11.

Sur trois répétitions Linux/GCC 13.3 **Debug** du même lot natif de préintégration,
la médiane passe de **13,276 s à 0,366 s**. Même géométrie, profils, durées,
énumération et quotas ; seules les deux sources privées des courbes diffèrent
après normalisation du déplacement de package des adaptateurs. Le lot comprend
construction Ground/source, recherches aller/retour, profil plus restreint,
deux variantes translatées/mises à l'échelle et revalidation des actions choisies.
Il ne s'agit pas d'un benchmark runtime Release ou d'une qualification générale.

Chaque variante conserve 49 états, coût 15 et huit étapes. Les crédits du premier
trajet translaté passent de 8 127 840 à 57 600 ; le pic A* reste 8 024 octets.
Les trois variantes rendent désormais 57 600 crédits pour cette mesure cumulée
construction/source/recherche. Ce chiffre n'inclut pas tout le process ni chaque
rejeu ultérieur du lot ; les autres propriétaires mémoire restent distincts.
La baisse vient des subdivisions évitées, sans relever les limites.

Les flammes réelles avant/après ont été rendues et inspectées. Largeur = poids
des périodes `cpu-clock:u`, 199 Hz, DWARF 4 KiB ; certains bas de piles restent
inconnus. Avant : 2 591 samples ; après : 66, diagnostic plus clairsemé, pas une
preuve que tous les points chauds ont disparu. Trois mesures sans perf sont
conservées séparément. L'archive garde logs, SVG/PNG, piles repliées, SHA des
binaires/entrées, pilote et petit instantané du workload de préintégration, pas
de SDK, binaire ou nouveau build. Le test numérique corrigé est rejoué dans les
cinq catégories mouvements et sous ASan/UBSan ; les scènes natives préparent
encore des mouvements sans appliquer de commandes physiques.

<a id="ground-movement-search"></a>

### Génération Ground et recherche de mouvements

`planning/movement` prépare le problème discret et l'adapte au `SearchSpace`
commun ; les modèles et la physique gardent leurs propriétaires. Ground donne
la surface discrétisée, un `GroundStateSampler` hôte en tire des états physiques,
et `MovementSearchSpace` n'offre à A* que des transitions validées pour tout le
corps. Il n'existe pas de branche par nom de mouvement dans ces consommateurs.
Le `GroundSearchSpace` topologique de T08 reste utilisé par les régressions et
consommateurs de topologie ; il n'est jamais un fallback après refus physique.

**Génération.** Centres, sommets et points d'arêtes selon l'espacement public,
puis zéro ou plusieurs états canoniques par point : vitesse, support, état hôte.
Le sampler retrouve la hauteur/le support physiques, selon sa géométrie et sa
configuration de corps ; la hauteur voxel n'est pas une preuve de contact.
Déplacement de projection maximal, voisinages, modèles, durées, nombre d'états
et octets sont publics. Le sampler garantit la compatibilité de sa vue avec
le mesh employé ; il peut refuser une vue périmée ou des données absentes.
Mesh/sampler restent empruntés et révisés ; états/options sont possédés et
partagés, leurs spans d'entrée ne s'échappent pas. Les modèles sont retenus et
immuables. Le scratch standard des callbacks est repris après chaque point.

**Graphe implicite.** Pour N états et C options modèle/durée, stockage partagé
O(N+C), énumération exhaustive de voisinage O(N·C) par expansion et O(1) stockage
d'arêtes. La validation et les allocations/callbacks ont leurs propres coûts.
L'encodage structurel `(départ, arrivée, option)` rend des identités d'actions
reproductibles ; débordement refuse avant publication. Aucun candidat n'est
conservé par arête explorée : les propositions choisies sont redécrites et
revalidées avant de pouvoir préparer une commande. Les états de même position
et de vitesses différentes restent distincts.

**Recherche/validité.** Heuristique nulle, sans hypothèse sur un coût minimal de
déplacement hôte ; A* garde ses contrats de coûts/priorités. Une révision d'essai
fournie par composition couvre aussi le but et les contrôles effectifs, en plus
des vues source/monde surveillées. Source périmée, données absentes, capacité ou
couverture inconnue, et quotas interrompent explicitement. Seul un refus physique
vérifié élimine une arête. Les nouveaux statuts de source propagent les refus
imbriqués à A*, sans les transformer en `noPath`. Les vues changées demandent un
nouvel essai autorisé ; aucune reconstruction ou relance cachée.
Sources, bornes et alternatives : S02/S03/S40, S18/S45/S03 et S02/S03/S53/S54,
décrites dans cette section.

[Preuves d'intégration](evidence/ground-movement-integration.zip) : **seize CTests
par OS** (cinq graphe de mouvements, cinq mouvements, cinq A*, package), puis
consommateurs CMake installés exécutés sur les deux OS. Dix catégories
mouvements/parcours passent sous ASan/UBSan Linux. La première tentative Gradle
Linux a refusé avec `FileHasher / Input/output error` pendant deux lancements
OS concurrents ; après leur fin, le même arbre/cache passe en séquentiel, sans
suppression de cache ou copie de SDK. La cause concurrente est une hypothèse de
diagnostic, pas une corruption démontrée ni un correctif de produit.

1. **Lattice** : génération depuis le mesh réel, espacement effectif, variantes
   de vitesse au même point, actions redécrites et identités invalides.
2. **Composition** : trois plateformes, obstacle interceptant le dash et gap
   dépassant le saut ; A* choisit marche/saut/dash. Aller/retour, coûts/actions
   revalidés, profil restreint épuisé et variantes échelle/translation/ordre
   des triangles. Aucun lien de réussite écrit pour ces plateformes.
3. **Validité** : vue modifiée avant/pendant construction ou avant recherche,
   source déjà périmée, données manquantes, espacement/projection invalides.
4. **Ressources** : crédits exacts/insuffisants/cumulés, états/octets nuls,
   refus amont, échec de sink ignoré, exception, libération et absence de cache
   retenu par arête après destruction de la recherche.
5. **Extensions** : source indépendante de Ground, identité dynamique, but
   inconnu, quota de préparation imbriqué et preuve physique partielle. A* rend
   le statut précis, sans succès ni `noPath` après énumération non vérifiée.

Cette qualification porte sur le modèle discret déclaré et les physiques de
test. Les trois corpus externes de T08 restent qualifiés pour topologie ; ce lot
ne prétend pas les avoir rejoués avec une physique universelle. Centres/arêtes,
voisinages et durées peuvent rater un mouvement continu réalisable. Les modèles
Ground de ce lot utilisent des jonctions supportées ; aucune projection implicite
de départ/but ou exécution depuis un état aérien n'est fournie. Le scan O(N·C)
n'est pas une solution de navigation très longue distance déjà qualifiée.
L'application réelle et les observations sont qualifiées par l'unité suivante.

<a id="observed-execution"></a>

### Commandes appliquées et observations — fin de T09

**Contexte.** La recherche préparait des mouvements mais ne démontrait pas leur
application. `navigation/MovementExecution` suit maintenant un candidat préparé,
avec une cible hôte substituable `MovementCommandTarget`. La composition appelle
la cible puis transmet ses accusés ; le kernel ne possède ni intégrateur physique,
ni boucle cachée, ni publication directe dans le monde.

**Protocole et propriété.** Trois commandes typées : début, avancement d'un
intervalle et interruption. Une seule commande en attente, identité d'exécution
unique par corps et séquence ordonnée. La cible vérifie source/modèle, observation
et propriétaire avant effets ; elle assure l'exclusivité physique. Une commande
refusée consomme sa séquence mais ne produit aucun nouvel effet. Un accusé appliqué
peut porter une erreur après effets ; inconnu exige une réconciliation explicite,
sans rejeu automatique. L'hôte conserve au plus les résultats annoncés par son
contrat borné ; une ancienne issue non conservée reste inconnue. Un accusé étranger,
mal formé ou tardif ne constitue pas une arrivée. Alternative écartée : déduire
l'application de la simple publication d'une commande. S01/S03/S55 ; S56 précise
le contrôle des ressources, sans compter son écosystème comme une quatrième source.

**Suivi.** Le candidat commence à l'état réellement observé, avec égalité exacte.
Aux jonctions du parcours, la composition prépare et revalide explicitement un
nouveau candidat depuis l'observation ; aucun snap vers le graphe. Temps, position,
vitesse, état hôte et support terminal sont comparés aux tolérances publiques.
La dernière commande comprend contacts/impulsions de terminaison et libération ;
elle seule peut mener à l'arrivée observée. Monde modifié, écart ou quota épuisé
bloquent de nouvelles commandes d'avancement. La demande d'interruption est O(1),
sans allocation/callback/crédit, comme l'annulation de recherche ; elle ne signifie
pas arrêt physique. L'hôte utilise son budget explicite pour freiner ou atterrir,
puis accuse l'arrêt et la libération. Détruire une session ne fait ni l'un ni
l'autre. Alternative écartée : vitesse nulle ou contrôle libéré instantanément.
S18/S45/S03 ; observation/action S01/S55/S03.

**Mécanismes partagés.** Le sampling public borné réutilise les mêmes gardes
privées que la préparation : révision, erreur latente, callback, crédit et PMR.
Une allocation échouée avalée par un modèle ne devient pas `ready`. Session et
commande ont un stockage O(1), hors modèle/données hôtes retenus. Une proposition
ou un accusé effectue un nombre constant de contrôles et au plus un sampling ;
le coût de ce callback et sa mémoire sont propres au modèle et à son quota public.
L'arithmétique scalaire d'intervalles est partagée en support privé ; les identités
exactes zéro préservent les plans constants sans epsilon géométrique ajouté.
S18/S45/S03, garanties numériques S50/S51/S52.

**Hôte de qualification.** Le banc applique forces/masse/gravité et impulsions,
intègre indépendamment le polynôme de Newton, vérifie le corps sur le déplacement
réel, et résout le contact avec le plan physique. Il ne copie jamais une position
prédite dans le corps. Les accélérations initiale/finale du modèle fournissent
les forces pour les trois primitives natives ; les enveloppes physiques utilisent
le polynôme de Newton, pas le sampler Bézier. Supports horizontaux, gravité uniforme,
commande d'accélération linéaire et corps boîte : cette physique de test est
volontairement limitée, sans dépendance Box2D/MuJoCo/Minecraft. Son freinage et son
atterrissage ne sont pas une politique universelle. S51/S57/S58 ; séparation
S01/S03/S55. Une enveloppe trop large ne prouve pas un manque de sol : le vérificateur
de support affine sous travail/mémoire, et ne refuse que sur témoin physique ;
la profondeur de fixture atteinte rend `unsupported/coverage`.

[Preuves ciblées](evidence/observed-execution.zip), le 4 novembre 2026 :

1. **Protocole** : proposition sans effets, issue inconnue/malformée, réconciliation,
   doublon, accusé tardif et second propriétaire refusé. L'arrivée exige les faits.
2. **Parcours** : dix-huit variantes natives depuis Ground/A* : trois échelles,
   trois pas et deux sens, coordonnées translatées et triangles réordonnés. Sept
   actions utilisent les trois modèles, avec application physique et jonctions
   revalidées. Les dix-huit arrivent ; pas de lien de scène codé en dur.
3. **Observations** : gain d'actionnement perturbé détecté, monde révisé avec nouvel
   obstacle, état initial déplacé refusé. L'écart n'est pas corrigé par téléportation.
4. **Interruptions** : freinage sur sol durant un temps non nul et saut engagé
   poursuivi jusqu'à l'atterrissage réel avant libération du propriétaire.
5. **Ressources/intégration** : arrêt demandé malgré crédits de navigation épuisés,
   mémoire de sampling nulle, allocation hôte refusée sans nouvel effet, puis arrêt
   encore ordonné. Seize CTests passent par OS (exécution/parcours/mouvements/package),
   quinze catégories ASan/UBSan Linux et les deux consommateurs CMake installés.
   Aucun rejeu de campagne Ground/Studio ou de tous les tests du produit.

La première exécution rouge et les logs finaux sont conservés. Elle a exposé le
refus prématuré d'une enveloppe de support trop large et la séquence non consommée
par une commande déclinée du banc ; ces deux contrats sont corrigés, sans relâcher
tolérances, budgets ou contrôles du corps. La capture native optée contient les
observations/prédictions de tous les cas (311 382 octets, plafond 1 Mio), avec
rendu inspecté pour un cas ; elle n'est pas une appréciation humaine de naturalité.
Les erreurs maximales de ce rendu sont environ 1,61e-13 en position et 4,44e-15 en
vitesse ; la physique idéale ne permet aucune conclusion comparable sur Minecraft.

**Profil.** Trois runs sans perf des dix-huit variantes, Linux/GCC 13.3 Debug :
médiane **0,703 s**, incluant construction Ground, préparation/recherche et physique.
FlameGraph réelle : `cpu-clock:u`, 199 Hz, DWARF 4 KiB, 139 samples, poids total
698 492 375 ns. La validation des propositions domine ce petit profil ; la physique
appliquée est présente mais peu échantillonnée. Piles inconnues conservées ; ni
gain avant/après, ni exhaustivité des points chauds, ni performance Release revendiqués.
L'archive garde commandes, SHA des entrées/binaires, pilote, piles repliées, SVG/PNG
et captures ; aucun SDK/objet/binaire copié. Les arbres et SDK existants sont réutilisés.

T09 est terminé pour cette tranche native observée. Ce résultat ne qualifie pas
Studio 3D, Volume/vol, steering/smoothing, multi-agent, très longue distance,
bindings ou physique Minecraft : ces propriétaires restent dans le backlog.

<a id="shared-development-host"></a>

### Partage de l'hôte de développement et états exacts — T10

La composition Studio doit partir d'une observation exacte. La source Ground
accepte maintenant un span optionnel d'ancrages hôtes, conservés avant les points
générés, sans snap/fusion. L'hôte fournit des états physiques supportés complets
sous sa révision. Les mêmes limites d'états/octets/travail s'appliquent ; insertion
n'est pas preuve de faisabilité. Toutes les transitions gardent préparation et
validation du corps, sans lien spécial de départ/but ni deuxième A* dans Studio.
H ancrages coûtent O(H) en construction/stockage, sans cache d'arêtes ; les appels
sans ancrages gardent leurs résultats. S02/S03/S40 ; ressources S18/S45/S03.

Le corps boîte, les supports finis et l'actionneur auparavant dans les fixtures
appartiennent désormais à `rgn-studio/src/simulation`, propriétaire de développement
sans GUI ni tests. `ForceHost` dépend du monde et d'un contrat de contacts, pas
d'une scène de fixture. Corps, plan de contact, gravité et limite de subdivision
sont explicites. Les fixtures gardent configuration et hooks de faute, avec les
mêmes tests. Les tests kernel consomment cet hôte ; **la cible kernel livrée ne
dépend pas de Studio**. Pas de nouvelle bibliothèque de production ni de physique
Minecraft. Ownership S18/S03/S55 ; modèle limité S51/S57/S58.

Le calcul scalaire `support/interval_arithmetic.h` est installé avec le SDK : le
simulateur réutilise les mêmes opérations que les enveloppes natives sans inclure
un header privé. Sémantique, hypothèses IEC 559/sans fast-math et complexité O(1)
inchangées ; pas une bibliothèque numérique générale, ni une suppression des
arrondis extérieurs. Bornes physiques de Newton et courbe Bézier restent des
formules distinctes. Fondements et limites : S50/S51/S52.

[Preuves ciblées](evidence/shared-development-host.zip) : seize CTests par OS,
quinze catégories ASan/UBSan Linux, consommateurs CMake des SDK installés sur les
deux OS. Les appels sans ancrages conservent notamment 49 états, coût 15 et huit
états de chemin dans le banc de référence. Ancrages exacts de vitesses différentes,
limite d'états insuffisante et coordonnées non finies refusées sont couverts.
Le nouveau test a trouvé une lecture possible de `sink.status()` avant
`sink.offer()` dans deux arguments d'un même appel : les opérations sont maintenant
séquencées. Le rouge est conservé ; aucune source partielle n'est publiée sous
statut `ready`. Cette erreur était introduite pendant l'ajout, pas une régression
silencieuse déclarée dans les lots antérieurs.

<a id="volume-provider"></a>

## Provider Volume sparse — première unité de T11

**Contexte.** Le parcours de vol demandé a besoin de libre espace 3D, pas de
navmeshes superposés. Cette unité fournit la représentation ; elle ne prétend
pas encore fournir une recherche Volume, un modèle de vol ou son application.
Elle partage géométrie double, `WorkBudget`, contextes et ressource PMR du kernel.
API dans `rgn/world/volume.h`, code original sous `src/world/volume`, sans nouvelle
dépendance ou arbre vendor. Le build et les SDK existants sont réutilisés.

**Entrée et propriété.** `VolumeGeometry` est le contrat de l'hôte pour classifier
une AABB locale entière : libre/occupé sont des garanties sur toute la région
fermée ; mixte connu et données absentes restent distincts. Le cas mixte avec
inconnu permet de raffiner une disponibilité partielle. Pas de solide inféré
depuis des triangles ouverts ni de copie de carte par agent/profil. Cette promesse
de classification appartient à l'hôte ; le kernel ne découvre pas un mensonge
géométrique de son callback. Corps et mouvements sont des consommateurs séparés.
Alternative : coupler le builder à une physique Minecraft ou à une forme de corps.
Fondements indépendants S03/S36/S62 ([catalogue](research/refoundation_sources.md)).

`SparseVolumeBuilder` construit un candidat synchrone possédé, sans garder le
classificateur. Révision changée pendant un callback : `stale`, aucun candidat
publié. Un ancien Volume possédé reste son instantané cohérent après modification
de la source ; la publication/invalidation appartient à l'application. Les lectures
ne conservent aucun workspace mutable dans l'arbre ; contextes, ressources et
callbacks restent sous la responsabilité de leur propriétaire. Aucun thread caché,
transport Java, IO ou reconstruction de fichiers. La concurrence n'est pas qualifiée
par les tests séquentiels de ce lot.

**Structure et compromis.** Un descripteur par région subdivisée : premier enfant
interne, parent et mot de classifications/masque d'enfants. Les huit feuilles sont
implicites ; les seuls enfants internes sont contigus, accessibles par rang
`popcount`. Pas d'AABB, pointeur, objet virtuel ou six voisins par cellule.
Identités de cellule sous révision ; bornes reconstruites depuis le domaine et
les parents. Alternatives : grille dense, AABB/descripteur par feuille, liens
voisins pré-calculés. Ce choix échange du calcul de parcours contre du stockage ;
il ne reprend pas le format GPU, l'encodage Morton ou les briques d'une référence.
Structure/compromis S61/S36/S62, parents/voisinage S63 ; aucun code de ces projets
n'est intégré. Dans les deux ABI testées, un descripteur fait 12 octets ; cela
ne garantit pas une taille universelle ni une mémoire O(1) du monde.

Le domaine est une AABB non dégénérée, éventuellement rectangulaire : chaque axe
est divisé en deux, sans isotropie implicite. Origine double, profondeur maximale,
nombre de cellules adressables et plafonds sont explicites ; pas de niveau 21/53
caché. Une subdivision nécessaire devenue non représentable refuse numériquement.
À la résolution choisie, une cellule mixte reste mixte, et une cellule partiellement
inconnue devient inconnue ; aucune des deux n'est libre. Les opérations sont
**locales** : ajouter/soustraire l'origine et qualifier l'erreur d'un état hôte
absolu relève du consommateur. Mode round-to-nearest exigé et contrôlé, sans
modifier le mode du client ; pas de fast-math. Sources numériques S43/S52/S64,
précision de repère S41. Une profondeur de 1 000 dans un domaine local n'est pas
une qualification d'une distance de navigation arbitraire.

**Requêtes et ressources.** Localiser un point prend O(D) temps et O(1) mémoire
temporaire pour une profondeur D. Lire une cellule par identité reconstruit ses
ancêtres en O(D) temps/scratch ; visiter ou classifier une enveloppe inspecte V
cellules en O(V) temps et O(D) scratch sous plafond, avec élagage spatial. La pile
est explicite, pas une récursion native. Visite complète des feuilles touchées,
y compris aux frontières ; arrêt du sink explicitement `stopped`. Région hors
domaine refusée, pas clippée. Une classification interrompue ne retourne pas un
certificat partiel libre. L'enveloppe d'un corps peut être non libre alors que son
centre est libre ; ce contrôle ne remplace pas encore la validation d'un mouvement.
S18/S03/S62 ; parcours hiérarchiques S61/S63/S36.

Travail cumulé sans reset implicite, scratch et stockage retenu séparés ; les
pics de croissance des vecteurs sont compris dans leurs quotas. Contrôle fixe
et métadonnées allocateur sont séparés. La ressource amont vit plus longtemps que l'arbre ; le callback
géométrique n'est emprunté que pendant le build. Un mode numérique changé ou un
budget épuisé dans un callback refuse même s'il retourne/masque l'erreur. Pas de
candidat partiel `ready` après une limite ou une allocation refusée.

**Qualification ciblée.** [Preuves](evidence/volume-provider.zip) : six CTests
Windows/Linux (les cinq catégories ci-dessous et package), cinq catégories
ASan/UBSan du kernel réel, consommateurs CMake autonomes des SDK installés :

1. Construction : régions homogènes sans descripteurs dynamiques, subdivision
   adaptative, propriété après destruction du classificateur, partition entière
   et cohérence des cellules/identités avec un oracle de boîtes indépendant.
2. Requêtes : visite régionale comparée à l'ensemble des feuilles, faces touchées,
   centre/enveloppe du corps, disponibilité partielle, domaine et refus de sink.
3. Précision : repère translaté, profondeur 1 000, doubles adjacents qui ne se
   subdivisent plus, domaine extrême sans débordement de milieu et refus d'arrondi.
4. Validité : entrées dégénérées/non finies, mutation de révision, callbacks
   fautifs, classe invalide, épuisement masqué, nouvel instantané après édition.
5. Ressources : plafonds séparés, un crédit sous la fin, toutes les neuf allocations
   du cas de référence injectées en échec, localisation sans allocation, query
   scratch refusé et libération vérifiée après chaque refus/destruction.

Cas de contrôle sur les deux OS : 585 cellules logiques, 73 descripteurs, 512
feuilles ; 1 584 octets retenus, pic retenu 2 400, contrôle fixe 312 et pic scratch
384. Les capacités de vecteur expliquent la différence avec 73×12 octets utiles.
Ces compteurs ne sont pas un RSS et excluent géométrie source, allocateurs et
autres composants.

**Profil réel du provider.** Trois fixtures (ouvert, encombré, données partielles),
20 répétitions : 60 builds et 12 000 triplets localisation/identité/enveloppe,
compteurs/checksum égaux sur les runs et sur le sanity check des deux OS.
Sous Linux/GCC 13.3 Debug, médiane de trois runs natifs **0,790 s** ; le plus grand
arbre compte 26 601 cellules logiques, 48 240 octets retenus, 72 896 de pic upstream
suivi, contrôle 312 et scratch 768. FlameGraph CPU optée à 199 Hz, 153 samples,
poids total 768 844 125 ns, image inspectée. La construction apparaît dans 87,58 %
du poids inclusif, `Aabb::classify` dans 22,88 % ; ces pourcentages ne s'ajoutent
pas. Le workload reconstruit volontairement les scènes et inclut le classificateur
de boîtes hôte ; ce n'est pas un profil de suivi avec monde déjà résident. Les piles inconnues
restent incluses. Aucun gain avant/après, performance Release ou budget d'une
application de vol revendiqué. Les données perf brutes étaient plafonnées à 8 Mio,
les fichiers du pilote à 16 Mio ; temporaires supprimés après folding/rendu.

Cette première unité ne qualifiait pas le voisinage et A* avec ancrages exacts.
Ils sont qualifiés dans [l'unité suivante](#volume-search), en distinguant espace
inconnu, graphes conservatifs et impossibilité physique. Le modèle/exécution de
vol et leur scène Studio restent ouverts ; les exigences multi-agent, très longue
distance et bindings restent intactes.

### Épuisement d'une source partielle — recherche commune de T11

`SearchSpace::exhaustionStatus()` est un contrôle de problème constant et sans
exception : il est consulté seulement après épuisement de la frontière connue.
`ready` autorise `noPath` dans le modèle discret déclaré ; une source partielle
peut rendre `missingData` ou un autre refus. Les sources existantes gardent le
défaut `ready`. Une solution connue n'exige pas la complétude globale du monde.
Pas de deuxième solveur, retry ou progression de requête stockée dans un monde.
La révision est vérifiée avant/après ; un crédit et un appel source sont comptés,
sans allocation ni nouveau grant. Alternatives : arrêter au premier voisin
inconnu ou annoncer une impossibilité globale depuis le seul graphe connu.
Fondements indépendants : S40/S62/S03, limites du modèle distinctes de la physique.

[Preuves ciblées](evidence/search-exhaustion.zip) : six CTests par OS, cinq
catégories recherche ASan/UBSan Linux. Un graphe partiel sans route rend
`missingData` ; la même source avec une route connue rend `found` sans appeler
ce contrôle. Statuts imbriqués, révision mutée, statut invalide, crédit manquant
avant le contrôle et requêtes fractionnées sont vérifiés dans les catégories
existantes. Les autres contrats de recherche restent couverts : oracle indépendant,
coûts/identités, annulation et ressources. O(1) temps/mémoire propre au contrôle,
hors coût metadata du client qui doit rester constant. Cela ne qualifie pas
encore un graphe Volume ni une exécution de vol.

<a id="volume-search"></a>

## Graphe Volume et fin de T11

**Contexte et périmètre.** Après le provider sparse, raccorder sa connectivité à
la même recherche et aux mêmes ressources que Ground. `VolumeSearchSpace`, sous
`planning/search`, emprunte un Volume immuable, deux positions locales exactes,
un plafond de scratch et une révision de problème fournis par le consommateur.
Le Volume vit plus longtemps que la source et la requête. Aucun solveur, budget,
vecteur géométrique, graphe copié ou moteur de vol parallèle.

**Modèle déclaré et choix.** Deux états représentent les ancrages exacts ; les
autres sont les centres des feuilles libres. Deux feuilles sont voisines si elles
partagent une face d'aire strictement positive, même de tailles différentes.
Pas de liaison diagonale par arête/coin. Dans la même feuille, une arête relie
directement les positions exactes ; sinon les centres relient les deux ancrages.
Les actions identifient l'état d'arrivée. Coûts euclidiens et heuristique nulle :
optimalité seulement dans ce graphe conservatif, pas parmi tous les mouvements
physiquement possibles. Alternatives : snap aux centres, grille uniforme,
matrice d'arêtes, diagonales ou heuristique liée à une locomotion non déclarée.
Fondements indépendants S36/S63/S40 ; distinction topologie/mouvement S03/S02/S01
dans le [catalogue](research/refoundation_sources.md). L'approbation T05 autorise
ce raccord ; elle ne prouve pas sa performance optimale pour le futur vol.

**Disponibilité et substitution.** `Volume::fullyKnown()` promet, sous révision,
l'absence de données indisponibles dans le domaine représenté ; ni tout-libre,
ni information hors domaine. Cette propriété ne se déduit pas des statistiques.
Les identités uint32 du provider sont opaques : les états utilisent `2 + id`
dans uint64, sans supposer une suite contiguë ni indexer un tableau de cellules.
Un provider alternatif avec une seule cellule d'identité `UINT32_MAX` est couvert.
Le cache fixe contient uniquement les deux preuves d'ancrage, pas une frontière,
une visite ou une progression par requête dans le monde. Sources S18/S03/S62 ;
alternative écartée : dépendre de l'encodage interne de l'unique octree livré.

La fin de recherche utilise le contrat partagé décrit ci-dessus : une route
connue peut être trouvée malgré de l'inconnu ailleurs ; une frontière épuisée dans
un Volume partiellement disponible rend `missingData`. C'est volontairement
conservatif, même si l'inconnu est éloigné de la région explorée. En domaine connu,
`noPath` concerne le graphe à la résolution choisie : une fente peut être fermée
dans une résolution et ouverte dans une autre. Aucun raffinement/retry automatique.
Ancrage inconnu : `missingData` ; mixte connu : `unsupported` ; occupé/hors domaine :
entrée invalide. Révision, callbacks, arrondi et budgets restent contrôlés après
chaque appel, y compris avec les preuves d'ancrage déjà en cache.

**Coûts et ownership.** Pour une profondeur D et Vface cellules visitées par face,
une expansion prend O(D + somme Vface) travail de domaine et O(D) scratch borné,
hors sink/allocateur et mémoire de recherche. Les six faces sont visitées avec
élagage spatial ; aucune liste globale de cellules ou arête n'est retenue par agent.
La préparation initiale des ancrages coûte O(Ddépart + Dbut), puis preuve O(1)
sous la même révision. Contrôle fixe de source mesuré : 256 octets sur les deux
ABI testées. Il n'est pas compris dans les allocations PMR, et sa taille n'est
pas garantie universelle. Les quotas A* comptent aussi les allocations imbriquées
de traversal et de réception ; aucun crédit n'est renouvelé/refinancé implicitement.
Compromis : moins de stockage partagé des voisins, davantage de parcours ; pas
de promesse que ce choix soit le plus rapide pour toute densité/résolution.

**Qualification ciblée.** Les [preuves retenues](evidence/volume-search.zip)
contiennent les logs, commandes, empreintes des sources/binaires et le pilote de
profilage. Seize CTests sur Windows et Linux : cinq provider, cinq graphe, cinq
recherche commune et package. Après extension des tests, les cinq graphe sont
rejoués sur Windows ; la série Linux comprend la version finale. Dix catégories
ASan/UBSan Linux (provider + graphe) passent ; les cinq recherche commune sont
déjà conservées dans l'unité précédente. Consommateurs CMake des SDK installés
sur les deux OS, sans nouvelle copie de SDK. Aucune campagne Ground/Studio.

1. Routes : quatre détours horizontaux/verticaux, aller/retour, origine déclarée
   éloignée ; oracle indépendant de collisions segment/boîtes pour le point,
   optimum comparé à Dijkstra dense indépendant et voisinage comparé à toutes
   les paires de feuilles, y compris tailles différentes et exclusion des coins.
2. Ancrages : positions exactes dans la même feuille, départ égal au but,
   provider alternatif et plus grande identité opaque représentable.
3. Disponibilité : barrière connue versus inconnue, route connue avec inconnu
   ailleurs, but absent ; fente ouverte/fermée selon résolution explicitement
   choisie, corps trop grand refusé malgré une route de points.
4. Validité : provider substitué fautif, statut sans cellule, mauvaise identité,
   exceptions, révision modifiée, changement d'arrondi après cache, annulation,
   copie périmée sans écriture, coordonnées non finies et coût non représentable.
5. Ressources : carte partagée après destruction du workspace, un crédit sous la
   fin, scratch/états/octets limités, allocation amont refusée, arrêt de sink sans
   prétendre à une énumération complète, et consommateurs publics installés.

Les quatre détours donnent chacun 16 états et coût `22.916079783099619` sur les
deux OS, 243 646 crédits de recherche et pics 41 576/41 640 octets. Cas ressources :
monde 1 584 octets, source fixe 256, pic requête 30 504, 349 états, 2 015 transitions
générées et 167 833 crédits. Il s'agit d'allocations demandées, pas du RSS.

**Profil réel de recherche.** Trois mondes résidents construits une fois, puis
12 répétitions de trois recherches alternant aller/retour, avec copie et lecture
des positions du chemin ; aucun oracle dense dans le workload. Total : 36 requêtes,
40 536 expansions, 230 388 transitions générées, 600 positions de chemin,
27 576 504 crédits de requêtes. Mondes : 17 976 octets ; pic workspace d'une requête :
221 728 ; maximum 2 591 états. Mesures Linux/GCC 13.3 Debug, hors démarrage WSL :
trois runs 4,153 / 4,058 / 4,180 s, médiane 4,153 s, compteurs identiques.
FlameGraph à 199 Hz, 808 samples, poids total 4 060 301 000 ns ; PNG inspecté.
`Tree::visit` apparaît dans 89,11 % du poids inclusif, reconstruction `subregion`
34,65 %, `Aabb::fromCorners` 14,85 % ; ces parts ne s'ajoutent pas. Les piles
inconnues sont conservées. Le profil désigne le coût du voisinage à surveiller
quand les mouvements physiques seront raccordés ; il ne démontre aucun gain,
temps Release, fréquence de simulation ou performance du futur SDK.
Capture brute 3 527 296 octets sous plafond 8 Mio, fichiers du pilote sous 16 Mio ;
les temporaires perf sont supprimés après folding/rendu, seule la preuve compacte
est retenue. Aucune écriture implicite dans le runtime.

**Clôture.** T11 est terminé pour la représentation et le graphe géométrique
décrits. Une route de points ne certifie pas un mouvement d'un corps : validation
des trajectoires, forces, arrêt aérien, observations et scène Studio de vol restent
à réaliser dans T12 et la suite. Ni multi-agent, longue distance, hôte Minecraft,
bindings ou produit entier ne sont qualifiés par cette clôture.

<a id="flight-model"></a>

## Première primitive de vol contrôlé — T12 en cours

**Contexte.** La connectivité Volume ne valide ni corps ni forces. Le premier
modèle de vol réutilise le même propriétaire `movement`, la même translation
cubique, les mêmes candidats/révisions/quotas et le registre existant. Pas de copie
de l'algorithme dash, de nouvelle bibliothèque ou de moteur de physique dans le
kernel. L'ancienne API `createFlightModel(FlightSettings, SourceRevision)` et sa
clé kernel `rgn.flight` sont désormais retirées au profit des
[déclarations génériques](#declarative-movement) ; cette section conserve le
contexte et les preuves de la qualification initiale du contrôle sous gravité.

**Hypothèses et configuration.** Contrôle omnidirectionnel, gravité uniforme sous
révision, mouvement de translation 3D avec positions et vitesses de jonction
explicites. `FlightSettings` contient les `TranslationSettings` partagés et le
plafond public d'accélération de contrôle, en force par masse. Pas de défaut
comportemental, masse implicite, aérodynamique, attitude, combustible ou modèle
de décollage/atterrissage. Les endpoints avec support sont refusés : cette primitive
relie des états aériens sans impulsions. Le programme utilise le contrat existant
`endpointSupport` avec supports absents ; cela n'ajoute pas une autorité d'arrêt
aérien à l'hôte Ground. Coût/durée/priorité restent ceux du profil configuré.

**Validation.** Borner vitesse et accélération cinématique ne suffit pas : la
poussée demandée dépend de `accélération - gravité`. Pour la cubique numérique
déclarée, l'accélération est une interpolation convexe des deux contrôles de sa
dérivée seconde. Soustraire la gravité avec intervalles extérieurs, puis borner
la norme par leur boîte coordonnée, donne une limite conservative sur toute la
durée. Le calcul est partagé avec le noyau cubique, O(1) temps/scratch (au plus
trois contrôles), sans allocation par candidat. Il ne calcule pas le pic exact
de poussée ; des mouvements réalisables peuvent être refusés par cette borne.
Les branches marche/dash/saut gardent leur configuration et sémantique antérieures.
Les coûts du classificateur hôte, allocations de configuration et validation du
corps sont exclus de ce coût fixe. Aucun gain de performance revendiqué.

L'hôte continue à valider le corps et l'ensemble de la trajectoire, les contacts,
ses capacités réelles et les forces réalisables. Une courbe préparée n'est pas
une commande appliquée. Alternatives : alias de dash sans poussée maximale,
gravité nulle supposée, seconde copie des calculs ou modèle aéronautique général.
Fondements indépendants : S51 (dérivées/convexité), S58 et S57 (actionnement et
dynamique) ; S03 distingue validité du mouvement et implémentation de l'hôte.
Voir le [catalogue](research/refoundation_sources.md), limites de ces références
incluses. Décision D06 de T12, dans le périmètre de mouvement approuvé en T05.

**Preuves ciblées.** [Archive du modèle](evidence/flight-model.zip) : six CTests
par OS (cinq catégories mouvements + package), cinq catégories ASan/UBSan Linux,
consommateurs CMake autonomes des SDK installés Windows/Linux. Après ajout du
cas de chute, seule la catégorie physique est rejouée sur les deux OS et sous
sanitizers ; elle utilise la version finale des tests. Les mêmes arbres et SDK
sont réutilisés. Aucun test Ground/Studio/A* ou campagne produit supplémentaire.

1. Extensions/profils : registre vide puis enregistrement explicite, coût/priorité
   et révision configurés, limites de poussée invalides et réglages communs invalides.
2. Physique proposée : translation dans les trois axes, obstruction au milieu,
   maintien sous gravité réalisable/refusé selon poussée, zéro gravité sans poussée,
   chute proche du libre sous une allowance numérique explicitement fournie.
3. Numérique : positions/vitesses/accélérations comparées à la formule analytique
   Hermite à vitesses de jonction nulles, gravité tournée/nulle, effort de contrôle
   borné sur les échantillons ; les preuves d'enveloppe restent analytiques.
4. Validité : support demandé à chaque endpoint refusé, état hôte incompatible,
   gravité non finie et capacité hôte refusée. Les erreurs/révisions et refus de
   couverture partielle du contrat commun restent couverts par les mêmes catégories.
5. Ressources : zéro allocation scratch sur le cas sans obstacle, travail cumulé,
   un crédit sous la fin et consommateur public installé ; régressions des autres
   modèles dans les catégories existantes.

**Limites et suite.** Ce lot qualifie préparation/validation de la primitive,
pas la génération d'actions Volume, leur recherche, les forces effectivement
appliquées, l'arrêt aérien ou Studio. T12 reste ouvert. Le profil de la future
exécution native devra inclure physique/observations ; le profil de graphe T11
reste conservé et ne lui est pas substitué. Aucune écriture/profil implicite dans
la bibliothèque et aucune revendication Minecraft, multi-agent ou produit complet.

<a id="movement-completeness"></a>

### Complétude dans le graphe de mouvements

`MovementSource::exhaustionStatus()` fournit désormais les mêmes métadonnées
terminales que `SearchSpace` : défaut `ready` pour les sources finies connues,
`missingData` lorsque l'épuisement des possibilités connues ne conclut pas sur
le domaine absent. `MovementSearchSpace` transmet ce statut, en contrôlant avant
et après les révisions source/monde et la non-réentrance. Une faute réentrante
ignorée reste mémorisée dans la tentative ; aucune poursuite valide ensuite.
Le callback est constant/sans exception et couvert par la révision, pas un état
de progression dans le monde partagé. Le contrôle A* existant possède son crédit
et son compte d'appel ; l'adaptation n'ajoute ni crédit ni allocation. O(1)
temps/mémoire propres, sous le contrat O(1) de la métadonnée hôte.

Contexte : préparer les opportunités Volume sans perdre leur sémantique à la
frontière de validation des mouvements. Alternatives : propager un faux `noPath`,
interrompre toutes les routes connues dès qu'un domaine manque ailleurs, second
solveur ou seconde liste de visites. Fondements indépendants S03/S62/S40 ; décision
D07 de T12, dans les contrats approuvés. Les sources Ground connues conservent
leur défaut ; la recherche de trajectoires continues n'est pas revendiquée.

[Preuves ciblées](evidence/movement-completeness.zip) : onze CTests par OS
(cinq graphe de mouvements, cinq A*, package), cinq catégories graphe ASan/UBSan
Linux et consommateurs des deux SDK installés. Aucun test mouvements/Volume/Studio
supplémentaire, ces implémentations ne changent pas. Les trois catégories modifiées
exercent respectivement :

- Composition : frontière épuisée connue → `noPath`, partielle → `missingData`,
  route connue dans le même modèle partiel → `found` sans appel terminal.
- Validité : refus typé et enum invalide, changement source ou monde dans le
  callback, monde déjà périmé et réentrance ignorée sans reprise autorisée.
- Ressources : un crédit sous la fin n'appelle pas le callback, fractionnement
  sans duplication/refinancement et libération de tout le workspace de requête.

Les autres catégories préservent la génération Ground, les états dynamiques et
les extensions non Ground ; leur passage qualifie ces régressions, pas une source
Volume de mouvements encore à réaliser. T12 reste ouvert : génération et recherche
validée, hôte physique et arrêt aérien puis observations restent à raccorder.

<a id="volume-movement"></a>

## Service générique de mouvements Volume — T12

**Contexte et frontière.** Le service relie les possibilités Volume au même
`MovementSearchSpace` et A* que Ground ; la validation du corps intervient pendant
la recherche, pas comme filtre final d'un chemin de points. Il consomme le contrat
générique `MovementModel`, sans reconnaître un nom walk/jump/dash/flight. Le
contrat modèle/horizon/durées est désormais `MovementChoice`, partagé avec Ground ;
l'ancien type spécialisé a été supprimé de tous les consommateurs actifs.
L'utilisateur a entre-temps réaffirmé U19–U22 : ces mécanismes restent utiles
derrière les builders déclaratifs ; les factories nommées sont maintenant
[retirées](#declarative-movement). Ce lot ne clôt pas les builders globaux.

**Entrées et ownership.** `buildVolumeMovementSource` emprunte un Volume possédé,
deux états d'ancrage locaux exacts et le corps ; il copie les variantes de
vitesse/état hôte ainsi que les choix de modèles/durées du profil. Les modèles sont
partagés et immuables, leurs révisions actives vérifiées avant/après émission.
Le Volume et la ressource amont vivent plus longtemps que la source et ses requêtes.
Une variante par feuille libre représente une identité complète, sans support
inféré ; plusieurs variantes ne sont pas fusionnées par position. Les deux états
d'ancrage restent distincts lorsque vitesse/état hôte diffèrent. Le résultat indique
un départ déjà au but seulement si les états complets sont égaux.

Tous les choix/durées dans l'horizon configuré sont proposés, puis les modèles
et le monde valident leurs corps/trajectoires. Une impossibilité concerne ce
graphe fini : pas tous les mouvements ou points de passage possibles en continu.
Alternatives : un modèle imposé, vitesse nulle obligatoire, copie des états du
monde par agent ou absence de validation durant A*. Fondements S02/S03/S36 ;
identités/recherche S40, dans le [catalogue](research/refoundation_sources.md).

**Connexions partagées.** `VolumeSearchSpace::connections` réutilise le même
parcours de faces et les mêmes ancrages que la recherche géométrique. Cette
opération propose le centre d'entrée et les voisins même lorsque le but est dans
la même feuille, en plus de l'arête directe : la dynamique peut refuser cette
dernière. `expand` conserve son raccourci de points, y compris le coût de travail
des consommateurs existants. Une première tentative d'appliquer le graphe enrichi
au consommateur de points a épuisé son budget de 32 crédits ; le graphe de points
a été conservé et aucun budget augmenté. Les chemins/filtres de face ne sont pas
dupliqués. Fondements indépendants S02/S03/S40, voisinage S63/S36.

**Actions et ressources.** Identité d'état : deux ancrages, puis cellule uint32
opaque × variante. Seuls les voisins de l'expansion sont collectés et triés par
identité ; le provider peut varier leur ordre de visite. Les variantes et options
suivent ensuite l'ordre configuré. Identité d'action : état source × plafond public
de propositions par état + ordinal. Les propositions hors horizon ne consomment
pas de slot d'identité, mais leur inspection consomme du travail. Produits uint64
vérifiés à la construction pour tout ID uint32 possible ; pas de dépendance aux
compteurs diagnostiques ou à une hypothèse de numérotation contiguë.
`describe` réénumère sous les mêmes révisions et refuse toute identité non émise.
Ni table persistante d'arêtes, ni cache de candidats par recherche.

Pour K voisins, D profondeur, V variantes et C options : parcours de faces partagé
puis O(K log K) tri et O(K×V×C) inspection des propositions, O(K+D) scratch propre
hors validation physique/sink/allocateur. Chaque comparaison et option facture le
travail cumulé ; le tri s'interrompt sur crédit épuisé. Config retenue O(V+C),
sans stockage par cellule. Les coûts des résolutions de cellules sous-jacentes
restent ceux du provider, notamment O(D) par lecture ; ils s'ajoutent au travail
de proposition indiqué. Plafonds distincts config/scratch/propositions : une limite
ne devient ni énumération complète ni `noPath`. L'A* conserve aussi son plafond
de requête, couvrant les allocations imbriquées. Alternatives : matrice d'arêtes,
ordre supposé du provider, pack de deux IDs qui déborde ou table de toutes les
cellules. S18/S40/S63, compromis spatiaux S36/S03/S62. Aucun gain revendiqué.

**Preuves ciblées.** [Archive](evidence/volume-movement.zip) : seize CTests
Windows/Linux (cinq source Volume, cinq voisinage, cinq graphe de mouvements Ground,
package), quinze catégories ASan/UBSan Linux correspondantes, consommateurs des
SDK installés sur les deux OS. Le modèle Studio Linux et l'exécutable Windows sont
compilés avec le contrat commun ; pas de campagne Studio ou graphique. Après le
dernier contrôle de réentrance, seules les cinq catégories source sont rejouées
sur les deux OS et sous sanitizers, puis les consommateurs et Studio reliés au
kernel final. Les erreurs initiales sont conservées avec leurs corrections.

1. Génération : deux variantes, plusieurs durées, propriété après destruction
   des entrées, actions reproductibles, identités uint32 maximales et ordre de
   visite volontairement variable ; pas d'alias d'identités ou de merge par position.
2. Routes : quatre détours horizontaux/verticaux et aller/retour, chemin de
   mouvements revalidé, optimum comparé à un BFS indépendant sur boîtes gonflées
   et test segment/boîte continu. Un passage de points trop étroit pour le corps
   rend `noPath` avec des transitions physiques refusées.
3. Disponibilité : barrière connue contre inconnue, route connue avec absence
   ailleurs, départ physiquement identique déjà au but et positions égales avec
   vitesses différentes. Aucune reconstruction ou tentative implicite.
4. Validité : variantes/durées invalides, produit d'identité non représentable,
   modèle modifié pendant émission, source et metadata réentrantes dont l'erreur
   est ignorée, Volume périmé et action invalide sans payload publié.
5. Ressources : propriété/libération des configs et du workspace, construction
   et recherche un crédit sous la fin, caps config/scratch/propositions et allocation
   amont refusée. Le test de crédit a été corrigé pour soustraire le travail de
   construction du compteur cumulatif, sans modifier le contrat ou financer un retry.

Sur les deux ABI : cas ressources monde 216 octets, config 80, contrôle fixe
576, pic requête 6 200, 58 états ; 30 166 crédits cumulatifs incluant construction,
recherche, copie et revalidation des actions. Les quatre détours produisent chacun
10 états et coût 18 ; pics requête 6 872, 207 propositions. Ces chiffres décrivent
les fixtures et allocations demandées, pas RSS ou performance universelle.
Les profils précédents sont conservés ; aucun profil de cette validation ne se
substitue au futur profil de physique réellement appliquée.

**Suite prioritaire.** Remplacer les factories nommées par les déclarations/builder
et migrer les consommateurs de test. La source Volume ne réalise ni cette API haut
niveau, ni application des forces, arrêt aérien, Studio de vol, 2D/2,5D complets,
multi-agent, réparation incrémentale ou très longue distance. T12 reste ouvert.

<a id="declarative-movement"></a>

## Premier builder de mouvements déclaratifs — frontière corrigée dans T12

**Contexte.** L'utilisateur rappelle que l'hôte fournit les informations de
mouvement et que RGN fournit des services composables. Les anciennes factories
walk/jump/dash/flight, leurs types spécialisés et clés réservées sont retirés,
avec les quatre fichiers `.cpp` correspondants et `movement_models.h`. Aucun shim
ou second chemin de compatibilité. Le SDK expose `movement_builder.h` ; le même
interpréteur traite les descriptions, indépendamment de leurs noms applicatifs.
Les exemples de Studio sont des données sous `simulation/movement_descriptions.h`,
sans copie des calculs de trajectoire ou de physique.

**Composition de données.** `MovementBuilder` assemble cinq sections explicites :
limites/métrique, objectif, contact/support, transfert de vitesse aux bornes et
plafond de contrôle. Une section manquante refuse avant allocation du modèle.
`std::nullopt` sélectionné explicitement signifie préserver les vitesses sans
impulsion, ou confier le plafond de contrôle à l'hôte ; il ne supprime jamais
les autres contraintes ni la validation du corps. Une description complète peut
aussi initialiser le builder. `description()` restitue les données validées ;
`build(revision)` en copie une configuration immuable possédée en partage.
Modifier le builder ou ses entrées ne modifie pas un modèle déjà construit.

```cpp
auto movement = MovementBuilder()
    .kinematics(limits, MovementMetric::spatial)
    .objective(objective)
    .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
    .velocityTransfer(std::nullopt)
    .controlAcceleration(controlAcceleration)
    .build(revision);
// Le nom fourni par l'application n'est jamais interprété comme une physique.
registry.add(userMovementName, movement.model);
```

Les limites de vitesse/accélération concernent la courbe entière selon la métrique
choisie ; la portée borne la distance entre endpoints, pas tous les points de la
courbe. Métrique spatiale ou projection dans le plan orthogonal à la gravité,
durée et coûts sont explicites. Un transfert sous gravité uniforme déclare les
intervalles signés permis pour vitesses de départ/arrivée et changements de
vitesse. Les bornes infinies, dans le bon sens, expriment une absence explicite
de borne ; valeurs observées non finies et intervalles invalides refusent.
Aucun signe positif de lancement ni absence de support ne découle d'un nom ou
du seul choix d'un plafond de contrôle. L'hôte garde la validation des contacts,
impulsions, corps et forces réalisables, puis leur application observée.

**Primitives et limites.** Un seul noyau cubique local commun, avec les mêmes
échantillons/enveloppes et contrôles de préparation. Les projections, contraintes
d'axe et de contrôle, conditions de support et objectif se composent sur cette
courbe. Une description peut donc contrôler l'effort sous gravité sur support,
ou autoriser des changements de vitesse négatifs sans supports aux endpoints ;
ce ne sont pas quatre factories renommées. Un modèle hôte non polynomial reste
une extension possible du même contrat. Alternatives : conserver les presets dans
le kernel, demander un modèle C++ pour chaque déclaration simple, ou annoncer un
interpréteur universel de phases non implémenté. Fondements indépendants
S01/S03/S68 ; courbe/enveloppes S51/S50/S52 ; ownership S18, dans le
[catalogue](research/refoundation_sources.md). Aucun framework, format persistant
ou ABI de bindings ajouté dans ce lot initial. La portion cubique à
gravité uniforme conservait alors un état hôte opaque constant.

<a id="world-pose-program"></a>
### Pose déclarée et service du monde

`MovementBuilder.poseFromWorld(true)` demande au monde physique de
rejouer une pose lorsque les deux identités hôte de la phase diffèrent.
Le catalogue peut partager le même modèle entre tentatives. Le modèle
ne possède ni la fonction hôte ni ses données. Le service
`MovementWorld.samplePose` reçoit la révision du modèle, la demande
avec l'identité du corps et le temps dans la phase. La révision du
monde encadre chaque appel. Les mondes de planning et d'exécution
fournissent leur propre service lorsque leurs rôles l'exigent.

L'échantillonnage du modèle et le contrôle des extrémités restent dans
la préparation commune. Les vues du suivi délèguent la pose au même
monde que leurs métadonnées physiques. Une pose indisponible, une
extrémité incompatible, une révision modifiée et l'épuisement du
budget refusent la préparation ou l'échantillonnage. Un validateur qui
ignore une erreur d'échantillonnage ne peut pas valider la tentative.
L'échantillon ne constitue pas à lui seul une preuve de balayage.

Pour la déclaration autonome, les mêmes calculs cubiques s'appliquent.
Les modèles possédant déjà un programme de pose peuvent garder leur
`MovementPoseSampler`. La combinaison d'un sampler propre avec la
pose du monde est refusée. Dupliquer les modèles pour y stocker chaque
callback de tentative introduirait des copies et une ambiguïté sur
le propriétaire. La délégation ajoute O(1) travail de dispatch et
stockage temporaire par échantillon, hors travail du service, et
conserve zéro échantillon. Les phases aux identités égales n'appellent
pas ce service.
[Reynolds, séparation steering et locomotion](https://www.red3d.com/cwr/steer/) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, confinement et durée de vie des callbacks FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

Sous Windows et Linux, le contrat de pose réutilise un modèle dans
deux mondes et le contrat de suivi exerce le plan et la session.
Les régressions ciblées du catalogue, du profil et des entrées C/Java
directes passent également. Le transport du profil orienté reste à
raccorder. [Périmètre de validation](../tools/test/DEVELOPMENT.md).

**Coûts et propriété.** Données et builder sont des valeurs fixes : O(1)
temps/mémoire auxiliaire pour assembler/valider, sans allocation. Une construction
explicite crée le contrôle partagé du modèle, séparé des quotas de préparation.
Prédiction O(1), sans allocation par candidat ; physique hôte, allocateur et
contrôle retenu sont exclus de ce coût. Les calculs de courbe sont partagés,
pas recopiés dans les déclarations. Sur les deux ABI mesurées : description
160 octets, builder 192 ; ce ne sont ni RSS ni tailles universelles.

**Qualification ciblée.** [Preuves](evidence/declarative-movement.zip) : 21 CTests
kernel par OS (cinq déclarations/mouvements, cinq graphe Ground, cinq exécution,
cinq mouvements Volume et package), puis dix parcours/éditions Studio par OS.
Vingt catégories kernel ASan/UBSan Linux et dix catégories du modèle Studio ;
son kernel importé non instrumenté est couvert séparément. Consommateurs publics
des SDK installés sur les deux OS. Pas de campagne A*/backend/Volume/graphique.

1. Builder/données : chacune des cinq sections absente, configuration valide,
   profil/coût/révision et gel du modèle après modification du builder.
2. Composition/physique : combinaisons support/contrôle et transferts signés,
   conservation des tests de corps/collision, gravité tournée/nulle, capacités
   hôtes et trajectoires entièrement vérifiées.
3. Numérique/validité : formules analytiques Hermite/balistique, 160 courbes
   variables, repères éloignés, données non finies, enum/intervalle incohérents,
   conditions de support contradictoires, callbacks et révisions périmées.
4. Ressources/protocole : crédits/quotas/refus d'allocation, candidat sans scratch
   dans le cas simple, recherche sous plafonds, application observée et arrêt
   physique conservés dans les modèles Ground qualifiés.
5. Consommateurs/retrait : configurations Studio existantes interprétées comme
   déclarations hôtes, inspecteur/parcours/éditions migrés, package installé et
   absence vérifiée des anciens symboles/headers SDK. Seuls leurs deux headers
   installés, au contenu comparé à Git, et objets de build connus non référencés
   par Ninja ont été retirés ; 1 804 872 octets d'objets récupérés, pas de clean
   global ni de SDK supplémentaire. Les erreurs de migration initiales et leurs
   corrections sont conservées dans l'archive.

**Profil d'exécution réel conservé.** Trois runs Linux/GCC 13.3 Debug de 18
parcours Ground : 0,748 / 0,749 / 0,737 s, médiane 0,748 s hors démarrage WSL.
Sorties natives intégralement identiques entre runs et à la capture précédente
(y compris états, erreurs d'observation et crédits), dont la médiane était
0,703 s. Ce constat ne démontre ni gain ni équivalence de temps en production.
FlameGraph CPU 199 Hz, 146 samples, poids total 733 668 250 ns, PNG inspecté.
`prepareMovement` apparaît dans 92,47 % du poids inclusif, `boundCubic` 67,12 %,
`Interpreter::predict` 4,79 % ; ces parts ne s'ajoutent pas. Les piles inconnues
sont conservées ; ce workload inclut construction, validation/recherche, forces
et observations, pas GPU ou vol contrôlé. Capture brute 651 316 octets sous
plafond 8 Mio, fichiers du pilote sous 16 Mio, temporaires supprimés après rendu.
Seule la preuve compacte est retenue ; aucune écriture implicite du runtime.

**Suite.** Le retrait des factories est terminé. La composition de plusieurs
phases, les builders globaux et les services de recherche/steering/évitement
restants ne le sont pas. T12 et l'objectif global restent ouverts ; ce lot ne
qualifie pas toutes les dimensions, ORCA/multi-agent, l'incrémental ou le vol observé.

<a id="movement-phases"></a>

## Préparation de mouvements multi-phases — étape de T12

**Contexte et frontière.** Le brainstorm U19/U20 demande la composition de
mouvements décrits par l'hôte. `movement_sequence.h` ajoute un builder de
préparation au propriétaire `movement`, avec les candidats et validateurs
existants. Une phase référence un modèle partagé déjà déclaré dans le profil,
une durée explicite et le but final ou une requête hôte pour sa jonction.
Pas de modèle créé par candidat, de physique copiée ou de comportement nommé
ajouté au kernel. Ce lot prépare la séquence ; il ne crée pas d'autre exécuteur.

**Données et publication.** Les requêtes identifiées sous révision reçoivent
corps, état initial complet courant, but, numéro/temps/durée de phase et contexte
coopératif de travail/scratch. L'hôte retourne des données d'état, pas une
trajectoire supposée valide. Identité de requête zéro permise ; absence de service,
données absentes, capacités non couvertes ou résultat mal formé refusent
explicitement. Chaque phase passe par `prepareMovement`, notamment la validation
du corps entier, des contacts et des impulsions. Sa sortie complète devient
l'entrée suivante : position, vitesse, support et état hôte opaque ne sont pas
réinitialisés. Le but terminal complet doit correspondre exactement à la demande.
L'interpréteur actuel refuse encore les changements d'état hôte opaque non pris
en charge ; le builder de séquence ne contourne pas cette limitation.

Le résultat immuable possède ses candidats et références de modèles ; il ne
retient ni monde, ni requêtes, ni workspace. Les tableaux d'entrée sont empruntés
seulement pendant la préparation. L'amont mémoire et les données de programme
hôtes référencées doivent vivre aussi longtemps que le résultat. Le monde, les
requêtes et tous les modèles sont capturés sous révisions ; mutations pendant
callbacks et mutation d'une phase antérieure sont détectées avant publication.
Une erreur dans une phase tardive ne publie jamais le préfixe préparé.
Un tableau explicitement vide est prêt uniquement si départ et arrivée sont le
même état complet ; durée et coût sont alors nuls. Révisions conservées ne valent
pas autorisation actuelle d'exécution après une modification.

**Choix et coûts.** Réutiliser les candidats et vérifications existants plutôt
qu'aplatir des contacts/impulsions distincts en un faux programme cubique, faire
confiance à une liste de points ou créer un second protocole d'exécution.
Fondements indépendants S01/S02/S03 ; propriété S18, données/actionnement S68,
continuité/observations S55, dans le [catalogue](research/refoundation_sources.md).
Pour P phases, captures puis contrôle final coûtent O(P) en travail propre,
O(P) en scratch de révisions et O(P) en candidats/modèles retenus. Cette double
passe évite les contrôles de toutes les phases antérieures à chaque jonction,
qui coûteraient O(P²). S'ajoutent les coûts des requêtes, modèles, validations et
allocateur, sans garantie constante pour ces services hôtes. Complexité commentée
à l'implémentation. Quotas publics distincts nombre de phases, scratch total,
scratch par préparation et résidence ; contrôle fixe et modèles de profil
comptés séparément. Épuisement/échec d'allocation ignoré par un callback reste
bloquant ; pas de retry, de remboursement de crédits ou de hausse implicite.

**Qualification ciblée.** [Preuves et pilote](evidence/movement-phases.zip) :
onze CTests par OS (cinq phases, cinq régressions du graphe commun, package),
dix catégories ASan/UBSan Linux, consommateurs des SDK installés existants.
Les cinq phases sont rejouées après la finalisation du workload de profilage.
Pas de campagne A*, backend, providers ou Studio inchangés.

1. Composition : coûts/durées, état complet des jonctions, contextes des requêtes,
   durée de vie après libération des entrées, sampler existant et séquence vide.
2. Requêtes : service/données absents, résultat sans état ou incohérent, non-finis,
   support/état hôte non acceptés, mauvais but et collision d'une phase tardive.
3. Validité : monde/requêtes/modèles modifiés pendant callbacks, exceptions,
   réentrance ignorée et crédits épuisés masqués par l'hôte.
4. Ressources : caps de phases/scratch/résidence, budget exact et un crédit de
   moins, chaque point d'allocation amont refusé, libération après échec,
   horloge non représentable et somme de coûts non finie.
5. Intégration : un transfert sous gravité puis une courbe contrôlée sur support,
   deux contrôleurs existants admis séparément aux jonctions stationnaires réelles,
   forces appliquées et état observé, sans copie d'un état prédit dans l'hôte.

Fixture de préparation à trois phases, mêmes mesures sur les deux ABI : 45 crédits,
888 octets retenus/pic, 48 de scratch, 312 de contrôle fixe et deux allocations
amont, toutes libérées. Ce sont des octets demandés, pas RSS ni mesure universelle.
L'intégration à deux phases atteint exactement `(8,0,0)` à vitesse nulle,
40 pas physiques et un contact normal après le transfert aérien. Son premier
test exigeait à tort `time == 4` ; l'horloge vaut `4,0000000000000009` s.
La correction utilise la tolérance temporelle publique déjà passée au contrôleur,
sans changer le produit, ses limites ou la comparaison complète de l'état final.
Échec initial et diagnostic sont conservés avec les résultats finaux.

**Profil borné.** Linux/GCC 13.3 Debug, 4 096 simulations indépendantes de cette
même fixture à deux phases, construction incluse : trois runs natifs à
1,048 / 1,041 / 1,040 s, médiane 1,041 s hors démarrage WSL, sorties identiques.
8 192 phases, 163 840 pas physiques, 1 138 688 crédits navigation et 704 512
physique cumulés. Par simulation : 592 octets retenus, pic scratch 1 120 et
contrôle fixe 312. FlameGraph inspecté, CPU 199 Hz, 207 samples, poids total
1 040 200 875 ns. Parts inclusives : préparation de séquence 8,21 %, proposition
de commande 18,36 %, application hôte 45,89 % ; elles ne s'ajoutent pas.
Les piles comportant un cadre inconnu sont conservées, pas retirées des comptes.
Aucun gain ni diversité de scénarios déduit de ces répétitions. Capture brute
916 112 octets sous plafond 8 Mio, fichiers du pilote bornés à 16 Mio ; bruts
temporaires supprimés après pliage/rendu. Aucun rapport implicite en production.

**Ouvert.** L'autorité d'exécution commune à toute la séquence, ses engagements,
arrêts/interruption et jonctions dynamiques ne sont pas qualifiés par cette
admission séparée à l'arrêt. Sélection de route avec séquences, builders globaux,
profils/configuration et vol réellement observé restent dans T12 et le backlog.
Ce résultat ne clôt ni 2D/2,5D/3D complets, ni services incrémentaux, smoothing,
steering, ORCA/multi-agent ou très longue distance.

<a id="sequence-authority"></a>

## Une autorité d'exécution pour les phases — jonctions observées dans T12

**Contexte.** La préparation multi-phase ne suffisait pas : les contrôleurs
indépendants libéraient le propriétaire à chaque candidat et ne qualifiaient
que des jonctions stationnaires. Le même `MovementExecution` prend maintenant
possession du résultat préparé. Ses commandes/reçus restent l'unique protocole ;
ni contrôleur par phase ni second exécuteur. Le constructeur pour un candidat
reste utile aux consommateurs actuels et partage la même machine d'état.

**Transition et effets.** `phaseFinal()` termine les effets de contact/impulsion
du candidat courant ; `final()` libère aussi le contrôle à la fin de la séquence.
À un endpoint intermédiaire, le propriétaire reste présent, même à vitesse non
nulle. La commande `transition` admet le candidat suivant sous ce même propriétaire,
avec numéros de commande strictement croissants. L'hôte vérifie avant ses effets
le propriétaire, l'ordre, la version observée, les révisions et l'état initial
complet, puis initialise la nouvelle commande physique. Un refus laisse l'ancien
contrôle et le corps en place. Un reçu appliqué change la phase active même s'il
porte ensuite une erreur : l'interruption doit viser le mouvement réellement
commencé. Une issue inconnue reste en attente de réconciliation, sans réémission
implicite. Seule l'observation finale libérée prouve la fin normale.

<a id="sampled-host-movement"></a>

**Traces hôtes discrètes.** `makeSampledMovement` copie sous quota les états
de fin de tick et leurs enveloppes de balayage. Le modèle fige le corps,
la révision et les deux états de la phase. L'échantillonnage expose l'état
complet aux ticks entiers, y compris un contact connu comme absent. Entre
deux ticks, le validateur peut demander une enveloppe conservative couvrant
les ticks concernés. Le monde vérifie la faisabilité, les contacts et le
volume occupé par le corps à partir du balayage déclaré par l'hôte.

La séquence et l'autorité restent celles du noyau. Elles publient une
avance par tick ou par intervalle entier. Pour un intervalle groupé, l'hôte
doit surveiller les ticks intermédiaires et transmettre les écarts, même
si l'état terminal concorde. Les avances fractionnaires sont refusées
avant publication. Un écart à la jonction peut rendre la trace inutilisable
et nécessite alors une nouvelle déclaration issue de l'observation.

Pour N ticks, la création valide et copie en O(N), avec O(N) mémoire
résidente et O(1) état temporaire. Un échantillon et l'enveloppe totale
sont en O(1). Une enveloppe partielle fusionne K ticks en O(K) et consomme
K crédits, sauf si elle couvre toute la trace. Les appels hôte, la preuve
physique et la gestion de l'allocateur ont leurs propres coûts. Un
intégrateur continu demande un modèle capable d'échantillonner entre
deux ticks. La commande groupée évite un aller-retour par tick pour
les hôtes dont l'horloge est indépendante.
[OMPL, propagation de contrôle](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html) ·
[LaValle, contraintes dynamiques](https://lavalle.pl/planning/ch14.pdf) ·
[Box2D, pas et balayage](https://box2d.org/documentation/md_simulation.html)

Les 19 contrats ciblés passent sur Windows et Linux. Les quatre nouveaux
cas vérifient la conservation des états et du balayage, le refus d'une
collision ou d'une trace périmée, le reçu d'un tick ou d'une phase groupée
et la restitution du stockage sous quota. Le format et le nommage sont
vérifiés sur les unités modifiées. L'adaptation C/Java et le saut Paper
préparé à partir de ces traces restent à qualifier.

<a id="sampled-movement-search"></a>

**Recherche de transitions échantillonnées — T101.** Une source
hôte finie fournit des états canoniques et les modèles de ses
arêtes. Le `NavigationBuilder` compose la recherche commune et
la préparation physique existantes. Dans le contrat 3D, le
solveur sélectionne l'arête directe de coût 1 en espace libre.
Si le corps rencontre un obstacle, il choisit trois transitions
de coût total 6. Les trois modèles restent partagés avec la
source. Les jonctions préservent la vitesse non nulle et l'état
hôte. L'autorité acquitte la transition au même temps global,
puis l'avance. L'arrivée correspond à l'état final observé.

Le contrat distingue un graphe couvert épuisé, une couverture
manquante, une vitesse de départ incohérente et une révision
périmée. Un quota insuffisant de travail ou de publication
empêche l'admission, y compris après découverte du chemin.
Le solveur utilise une borne nulle sur les coûts des actions.
Une trajectoire géométrique seule ne garantit pas ces jonctions.
Le résultat porte sur le graphe fini fourni par l'hôte.

Les sept cas ciblés passent sous Windows et Linux x64. Le
[vol connecté T100](build.md#minecraft-connected-native-flight)
utilise la préparation directe d'une séquence échantillonnée.
Le [raccord T102](build.md#sampled-search-binding) qualifie ensuite
la recherche d'une source de transitions échantillonnées en C
et Java.
[LaValle, trajectoires d'actions](https://lavalle.pl/planning/ch14.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Hart, Nilsson et Raphael, recherche sur graphe](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf).

**Jonctions réelles.** L'admission initiale vérifie les modèles de toutes les
phases, leur corps, source et continuité. Ensuite les vérifications portent sur
le monde, les requêtes et le modèle actif ; le prochain modèle est vérifié avant
son admission. Une modification future n'est pas présentée comme détectée par
un rescan de toute la séquence à chaque tick. Aux jonctions, vérifier les écarts
avec les tolérances publiques puis préparer **une fois** la phase suivante depuis
l'état réellement observé, vers son but déclaré et sur sa durée déclarée. Ce
nouveau candidat repasse par le modèle et la validation du corps entier, avec
`MovementChecks` explicites, le même budget cumulatif et une mémoire temporaire
bornée. Aucun état prédit n'est écrit dans la physique ; pas de courbe déplacée
sans validation, de retry ou de nouveau grant caché. Le programme émis porte son
coût effectif ; l'ancien coût préparé reste une estimation, pas une preuve
d'optimalité du parcours réadmis. Temps global et temps/index de phase sont exposés.

**Interruption et propriété.** Une demande avant admission ne produit aucun effet.
Entre deux phases ou après transition, l'interruption utilise le même propriétaire
et laisse l'hôte freiner physiquement. Si la transition est en attente, réconcilier
d'abord son résultat ; annuler n'efface pas ses effets possibles. Révisions ou
crédits périmés n'empêchent pas d'émettre l'intention d'arrêt du contrôle déjà
détenu ; les crédits physiques appartiennent toujours à l'hôte. Détruire la
session ne constitue jamais un arrêt ou une libération physique.

**Choix et coûts.** Alternatives : libération/reprise entre phases, contrôleurs
enveloppés ou réussite déduite de la préparation. S55/S18/S03 motivent la synthèse
protocole/propriété/revalidation ; S02 précise la continuité d'état. Les travaux
sont distincts et leurs limites sont dans le [catalogue](research/refoundation_sources.md).
Leur application ne rend pas la physique transactionnelle. Pour P phases,
admission O(P), état de contrôle supplémentaire O(1) et vérifications propres
O(1) par étape ; s'ajoutent préparation, sampling, callbacks, allocateur et
physique. La séquence conserve ses O(P) candidats, sans recopier la liste par tick
ni allouer un contrôleur par phase. Le pic de préparation aux jonctions est
exposé séparément de celui du sampling. Sur les deux ABI testées, session fixe
1 136 octets ; ce n'est pas une mesure RSS.

**Défaut de réconciliation corrigé.** Le test d'une ancienne transition, rejouée
après une autre commande, a échoué dans l'hôte Studio : la réponse de refus pouvait
remplacer le reçu courant. Le cache conserve maintenant un seul reçu ; une ancienne
commande du contrôle connu, sortie du cache, retourne `unknown` sans effets ni
remplacement de ce reçu. Temps/mémoire O(1), pas d'historique illimité. Cette règle
est vérifiée avec le même `ForceHost` que les parcours Studio.

**Qualification ciblée.** [Preuves compactes](evidence/sequence-authority.zip) :
seize CTests kernel par OS (cinq autorité, cinq exécution, cinq préparation et
package), dix parcours/éditions Studio par OS, consommateurs des SDK installés
existants. Quinze catégories kernel ASan/UBSan Linux et dix catégories du modèle
Studio ; son kernel importé normal est instrumenté séparément par les tests kernel.
Pas de campagne A*, providers Ground/Volume ou graphique. L'ajout final du cas
de contact intermédiaire ne relance que `junctions` et son équivalent instrumenté.
Les erreurs initiales de compilation du banc/package et le nom de catégorie
Studio incorrect sont conservés avec leurs corrections et les résultats finaux.

1. Protocole : propriétaire continu, temps global/local, transition inconnue,
   reçus étrangers/dupliqués/tardifs, refus sans effets, erreur après effets,
   tentative d'un autre écrivain et séquence vide observée sans commande.
2. Jonctions : pas binaires et décimaux, vitesse non nulle, transfert sous gravité
   puis courbe sur support avec impact intermédiaire, petit écart réel revalidé.
   Un obstacle présent dès la préparation n'intercepte que le corps de la courbe
   perturbée : cette transition est refusée, sans modifier les limites de sécurité.
3. Observations : futur modèle modifié avant admission ou à la jonction, requêtes/
   monde périmés, gros écart de vitesse et ancienne version observée ; contrôle
   conservé jusqu'à l'arrêt observé lorsque nécessaire.
4. Interruptions : avant départ, à la jonction non stationnaire, pendant le reçu
   de transition en attente et après sa confirmation ; freinage fini par l'hôte.
5. Ressources : 213 crédits de protocole dans la fixture isolée, budget exact et
   un crédit de moins, épuisement à la jonction sans renouvellement, scratch nul,
   allocation amont refusée, libération de toute la séquence après destruction.

**Profil CPU borné.** Linux/GCC 13.3 Debug : 4 096 simulations indépendantes de la
fixture à deux phases, à vitesse non nulle entre elles, incluant construction,
préparation, commandes, forces et observations. Trois runs natifs 1,214 / 1,201 /
1,189 s, médiane 1,201 s hors démarrage WSL, sorties identiques. Total : 8 192 phases,
131 072 pas physiques, 872 448 crédits du protocole et 704 512 crédits physiques.
La préparation possède son compteur distinct dans cette fixture ; les 213 crédits
par essai ne sont pas le coût total de construction/navigation. Aucune comparaison
de vitesse avec l'ancien workload, qui utilisait d'autres états et pas physiques.
FlameGraph inspecté, 199 Hz, 235 samples et poids total 1 180 904 375 ns : proposition
24,26 %, acquittement 15,32 %, application hôte 46,81 % inclusifs, non additionnables.
Les cadres inconnus restent dans les comptes. Capture brute 1 037 912 octets sous
plafond 8 Mio, sorties du pilote sous 16 Mio ; bruts supprimés après rendu, seule
la preuve compacte est retenue. Aucune écriture implicite du runtime.

**Portée.** Ce lot qualifie des séquences ordonnées et leur autorité générique
sur l'hôte de test à supports horizontaux, y compris contact/impulsion intermédiaire.
L'arrêt aérien, d'autres dynamiques ou l'adaptateur Minecraft demandent leurs
qualifications hôtes ; aucun arrêt universel n'est promis. Studio protège ici ses
parcours existants, son UI n'expose pas encore cette séquence. Builders globaux,
résolution des profils, sélection de routes composées et vol observé restent
ouverts dans T12. Le multi-agent, les autres stratégies et la longue distance
restent des exigences du même produit.

<a id="composed-movement-validation"></a>

### Refus entre validations physiques composées — T173 P03

La tentative de mouvement mémorise déjà les refus d'échantillonnage, de
scratch et de travail. Si le validateur du corps les ignore et répond
`ready`, la politique de phase et les validations de steering consultent
maintenant le résultat de cette même tentative avant de poursuivre. Le
steering applique aussi ce contrôle entre la preuve d'évitement et le
contrôle de frontière. Le code relit l'état à partir de la trajectoire
empruntée par la préparation. Les extensions gardent leur interface
publique et aucun contrôle ne demande un nouvel échantillon.

La garde interne reconnaît la trajectoire finale de préparation. Son coût
est O(1) en temps et espace pour ce type à une base, hors lectures des
révisions hôtes. Elle retourne un refus sur une trajectoire étrangère à la
préparation. Modifier le contrat public de toutes les trajectoires étendrait
l'interface aux hôtes qui ne détiennent pas le budget de la tentative.
Relire un échantillon coûterait du travail supplémentaire. Rejeter au seul
retour de la préparation permettrait toujours un rappel de politique ou de
frontière sur une trajectoire déjà refusée. Le modèle d'exécution reste
synchrone et lié à son thread propriétaire.

OMPL confie la validité de mouvement au validateur du domaine. LLVM
décrit la propagation d'une erreur avant l'étape qui dépend du résultat.
La séquence BehaviorTree.CPP s'arrête sur un enfant en échec. RGN applique
ce principe aux validations d'une même tentative et conserve sa cause.
[OMPL, validité des mouvements](https://ompl.kavrakilab.org/stateValidation.html),
[LLVM, traitement des erreurs](https://llvm.org/docs/ProgrammersManual.html#error-handling),
[BehaviorTree.CPP, SequenceNode](https://github.com/BehaviorTree/BehaviorTree.CPP/blob/master/src/controls/sequence_node.cpp).

Le témoin Windows a reproduit un appel à la politique après un échec de
trajectoire avant la correction. Il vérifie maintenant trois refus
distincts, une requête d'échantillon invalide, un dépassement de scratch
intercepté par l'hôte et un crédit épuisé. La cause remonte jusqu'au
rapport d'exécution, avec zéro commande. Le témoin de steering vérifie
qu'un échantillon refusé bloque le contrôle de frontière et qu'une
validation saine l'appelle. Les cinq CTests de politique de phase et les
deux régressions steering et évitement passent sous Windows et Linux x64.
Clang-tidy analyse neuf unités et couvre 79 fichiers sans diagnostic, avec
624 hors portée. Clang-format 22.1.8 vérifie les 703 fichiers concernés.
[Périmètre exact](../tools/test/DEVELOPMENT.md).

<a id="navigation-composition"></a>

## Builder commun et configuration effective — composition native dans T12

**Contexte.** U04/U19/U20/U22 demandent un kernel composable avec une surface C++
haut niveau. Les services qualifiés existaient séparément ; leur assemblage ne
doit plus être réécrit dans chaque consommateur. `navigation.h` ajoute un builder
et un propriétaire de demande qui composent ces mêmes services, sans solveur ou
exécuteur nouveau. `configuration.h` matérialise l'ordre approuvé dans D05.

**Résolution.** Commun → profil → requête autorisée, par remplacement de sections
typées : stratégie, limites de recherche, vérifications du mouvement, quotas de
séquence, exécution et stockage du chemin. Absence = héritage ; zéro est une valeur
explicite. Chaque couche fournie est validée, même si une couche suivante remplace
sa valeur. La politique de surcharges est obligatoire et une surcharge interdite
refuse même si sa valeur est égale. Pas de fusion récursive de champs implicite,
property bag ou défaut comportemental. Ces sections ne donnent aucun droit
d'ajouter un mouvement, de remplacer un corps ou de contourner le validateur.

La configuration résultante possède ses valeurs et sa clé, avec révisions des
couches/effectives et origine de chaque section. Un changement exige une nouvelle
résolution pour une nouvelle demande ; le plan copie son instantané. Registres,
modèles et données hôtes gardent leurs contrats d'immuabilité et de durée de vie.
La longueur admise de clé est explicitement bornée ; ce cap de caractères n'est
pas un quota d'octets de l'allocateur. Stockage de configuration/contrôle séparé
des quotas de recherche. Pour K caractères, O(K) temps/stockage plus O(1) sections,
sans fichiers ou surveillance implicite. Alternatives : fusion automatique par
champ, valeurs sentinelles ou configuration globale mutable. Trois fondements
distincts S69/S70/S18 ; ROS n'est compté qu'une fois, aucun framework repris.

**Pipeline réelle.** Le builder reçoit corps + `MovementWorld`, configuration
résolue, registre de recherche et choix de mouvements du profil. Ground fournit
maillage/sampler/réglages de génération ; Volume fournit son provider/variantes/
limites ; une source avancée peut fournir directement ses identités de départ/but.
Entrées du builder et registres restent immuables pendant `build` et ses callbacks.
Les deux providers générés sont possédés par le plan. La géométrie complète du
corps appartient aux requêtes hôtes : aucune sphère ou corps ponctuel de remplacement.
Repères/unités doivent être compatibles explicitement, sans projection implicite.

```cpp
auto configured = NavigationConfigurationBuilder()
    .common(commonSettings, commonRevision)
    .profile(profileOverrides, profileRevision)
    .request(requestOverrides, requestRevision)
    .requestPolicy(allowedSections)
    .resolve(effectiveRevision, maximumStrategyKeyLength);
// Vérifier configured.status avant consommation.
auto attempt = NavigationBuilder()
    .body(bodyIdentity, hostQueries)
    .configuration(*configured.configuration)
    .search(searchRegistry)
    .movements(profileChoices)
    .ground(mesh, hostSampler, generationSettings, generationLimits)
    .build(observedState, destination, attemptRevision, work, memory);
// Vérifier attempt.problem ; le consommateur choisit le rythme d'advance.
auto progress = attempt.plan->advance(frameExpansions);
if (progress.phase == NavigationPhase::ready) {
    auto authority = attempt.plan->execution(uniqueExecutionIdentity);
    // authority consomme les mêmes observations/commandes/reçus existants.
}
```

Le plan possède l'adaptateur `MovementSearchSpace` et la requête réelle du registre.
Une clé inconnue ou une factory invalide refuse, sans choisir A* silencieusement.
Un `advance` appelle une tranche de recherche puis, si elle trouve, copie le
chemin entier, décrit les actions et prépare toutes les phases sous quotas.
Révision/racine/but/continuité/corps et coût préparé sont vérifiés avant résultat.
Les endpoints déjà décrits deviennent des données de `MovementPhase`, sans
fabriquer une requête hôte à conserver ; déclarer endpoint et requête ensemble
refuse. La validation modèle/corps reste la même pour données et requêtes.

**Résultat et propriété.** Publication seulement après préparation complète,
avec causes imbriquées conservées (source, stratégie, recherche, mouvement).
La séquence ou l'autorité est transférée une fois ; elle survit au plan sans
retenir ses sources, IDs de graphe ou arènes temporaires. Modèles et programmes
hôtes référencés gardent leurs durées de vie explicites. Annuler ou détruire le
plan n'est jamais un arrêt physique. Source/monde modifiés, réentrance ignorée
ou quota masqué pendant un callback empêchent la publication. La séquence vide
ne commande aucun mouvement et nécessite l'observation exacte à son admission.
Alternatives : résultat de points présumé sûr, callbacks artificiels d'endpoints,
second moteur ou façade laissant toute la pipeline au consommateur. S18/S03/S21,
avec continuité S02 ; aucune dépendance distante intégrée.

**Ressources.** Pour A actions sélectionnées, assemblage propre O(A), chemin et
phases temporaires O(A), sans copie du monde ni cache d'arêtes. Source/recherche/
validation/sampling/allocateur s'ajoutent. Les octets de phases encore vivants sont
soustraits du cap scratch avant la préparation imbriquée ; la séquence retenue
utilise l'amont réel, jamais cette arène temporaire. Emprunteurs retirés avant
sources, buffers et ressources. Le budget fourni reste cumulatif jusqu'à
l'exécution ; pas de grant ajouté par le builder. Contrôles/configuration, monde,
sources, recherche, chemin et résultat ont des comptes séparés. Les métriques de
stages conservées après leur retrait ne sont pas un total RSS courant.

Fixture avancée à deux actions : 96 crédits de construction/recherche/préparation,
dix allocations amont, configuration fixe 256 octets, contrôle plan 1 016, chemin
pic 96, assemblage pic 272 et résultat retenu 592. Après `ready`, seul le résultat
reste vivant dans la ressource mesurée ; tous les dix points d'allocation sont
injectés en échec, sans fuite ni retry. Valeurs identiques sur les deux ABI testées,
hors contrôles fixes et allocations propres aux modèles/configurations.

**Qualification ciblée.** [Preuves](evidence/navigation-composition.zip) : seize
CTest par OS (cinq navigation, cinq phases, cinq autorité, package), quinze
catégories ASan/UBSan Linux, consommateurs des deux SDK installés existants.
Après ajout du parcours sous gravité/package/métriques, seules leurs catégories
modifiées sont rejouées. Studio est recompilé, sans campagne de ses composants
inchangés ou du backend/A*/providers/rendu.

1. Configuration : ordre, provenance, valeurs égales interdites, absence de
   sections, valeurs invalides non masquées, zéro explicite, clé bornée et gel
   après modification des entrées.
2. Sélection : registre réel et source avancée, clé absente/factory vide,
   extension à mauvaise révision/racine/coût refusée, résultat transféré une fois
   et valable après destruction du plan.
3. Parcours : plateformes Ground avec obstacle/transfert, Volume sparse avec
   détour 3D sous gravité ; mêmes validations, autorité et forces appliquées.
   Comptes Ground : 39 850 crédits navigation, 373 physique, 36 pas ; Volume :
   109 459 / 770 / 176. Les compteurs excluent le build Recast de la fixture Ground,
   mais incluent le build Volume de sa fixture ; ce ne sont pas des coûts comparables.
4. Validité : monde/source modifiés, annulation sans effet, callback réentrant,
   état complet d'ancrage erroné ; jamais d'output partiel annoncé prêt.
5. Ressources : budget exact/un crédit de moins, caps chemin/scratch/résidence,
   chaque allocation refusée et source masquant son épuisement temporaire.

**Profil conservé.** Linux/GCC 13.3 Debug, 32 paires indépendantes des deux parcours,
mondes/configuration/source/recherche/préparation/forces/observations inclus :
trois runs natifs 1,945 / 1,929 / 1,890 s, médiane 1,929 s hors lancement WSL,
sorties identiques. Total : 4 777 888 crédits navigation, 36 576 physique et
6 784 pas. FlameGraph inspecté, CPU 199 Hz, 373 samples, poids 1 874 371 625 ns.
`prepareMovement` 65,15 % et `boundCubic` 47,18 % inclusifs ; ce ne sont pas des
parts additionnables. Captures des cadres inconnus conservées ; absence de sample
dans une petite fonction ne prouve pas un coût nul. Aucun gain annoncé contre
les autres workloads. Brut 1 637 604 octets sous plafond 8 Mio, fichiers du pilote
sous 16 Mio ; bruts temporaires supprimés après rendu, preuve compacte retenue.

**Suite et limites.** Première surface commune pour les services réellement
présents, pas tout le catalogue demandé. Réglages de navigation résolus ; catalogue
commun des déclarations/capacités et politique de changement restent ouverts.
Vol normal physiquement appliqué sur ce banc ; l'[arrêt aérien et le maintien](studio.md#free-control-native)
sont ensuite qualifiés dans l'hôte de développement. Le [parcours Volume de Studio](studio.md#volume-studio)
possède ensuite sa preuve ciblée. Pas de qualification Minecraft, multi-agent, recherche
incrémentale, smoothing/steering complet, toutes dimensions ou très longue distance.

<a id="advanced-source-inputs"></a>

### Entrées explicites de la source avancée

**Contexte.** L'audit T13 a reproduit une option sans effet : combiner
`NavigationBuilder::source(...)` avec `movements(...)` laissait la source avancée
utiliser ses propres modèles, même si la sélection séparée était vide. Cela
contredisait U19/U22 et la frontière de composition déjà approuvée.

**Correction.** Cette combinaison retourne désormais `invalidSettings`, dans
les deux ordres d'appels, avant création du plan, callback hôte ou crédit consommé.
Les choix configurent uniquement les sources Ground/Volume générées ; la source
avancée fournit déjà ses transitions et modèles. Aucun changement de signature.
Effacer silencieusement une entrée ou substituer les modèles d'une extension
opaque ne rendrait pas cette configuration effective : ces alternatives sont
écartées. Les fondements de la composition restent S18 (interfaces/ownership),
S03 (validité fournie par l'intégration) et S21 (séparation génération/requête),
trois projets distincts dans le [catalogue sourcé](research/refoundation_sources.md).
Ils motivent la frontière, sans démontrer ce comportement RGN à la place des tests.

**Validation ciblée.** La nouvelle régression échoue avant correction. Après
correction, sélection vide/non vide et deux ordres sont refusés sans callback,
crédit ou allocation PMR ; la catégorie exerce aussi le succès d'une source avancée
sans sélection séparée, les extensions et la durée de vie du résultat. Deux CTests
par OS passent : `rgn.navigation-selection` et `rgn.kernel-build-contract`, sous
Windows/GCC 13.1 et Linux/GCC 13.3. La même catégorie sélection passe sous
ASan/UBSan Linux. Les cinq contrôles structurels et `git diff --check` passent.
[Preuve compacte](evidence/navigation-input-contract.zip) : échec initial, logs
ciblés, patch natif et empreintes des sources ; aucun binaire ou SDK dupliqué.
Le compteur d'allocations vérifié couvre la ressource PMR, pas le mécanisme
d'exception du runtime C++. Aucun gain de performance n'est annoncé.

Ce contrôle d'entrée ne qualifie pas de nouveau parcours. Le catalogue commun
et ses surcharges de profils restent la tâche T13 en revue dans objectif.md.

<a id="movement-source-ownership-inventory"></a>

### Inventaire mémoire avant le catalogue de profils

**But T13.** Distinguer le partage des modèles du coût des sources existantes
avant de fixer les quotas proposés. Sonde de développement optée, sur un Volume
libre, une variante et un modèle déclaratif commun ; aucune recherche ou physique.
Windows/GCC 13.1 et Linux/GCC 13.3 donnent les mêmes valeurs sur ce banc 64 bits :

| Durées par modèle | Sources vivantes | Résidence PMR totale | Pic PMR total | Contrôle fixe total |
| --- | --- | --- | --- | --- |
| 1 | 1 | 80 o | 80 o | 576 o |
| 1 | 8 | 640 o | 640 o | 4 608 o |
| 4 | 1 | 224 o | 320 o | 576 o |
| 4 | 8 | 1 792 o | 1 888 o | 4 608 o |
| 16 | 1 | 800 o | 1 184 o | 576 o |
| 16 | 8 | 6 400 o | 6 784 o | 4 608 o |

Les constructions sont séquentielles : le pic total n'est pas la somme des pics
individuels. Le contrôle fixe est `statistics.controlBytes`, séparé du PMR ;
métadonnées d'allocateur, modèle et bloc de contrôle partagé, géométrie, entrées,
conteneur de la sonde, recherche et validation sont exclus. `sizeof` public sur
ces deux builds : description 160 o, référence partagée 16 o, choix 40 o,
variante 32 o ; ce ne sont pas des tailles portables ou le coût total d'un modèle.

**Ownership vérifié.** Les sources utilisent le même modèle, restent utilisables
après destruction des tableaux d'entrée et de leur propriétaire du modèle, puis
libèrent leur stockage et leur dernière référence. Une construction sœur refusée
par l'allocateur laisse la source existante utilisable et sa résidence intacte.
Cela ne qualifie ni exécution concurrente, catalogue, profils ou multi-agent.

**Conséquence de conception, encore en revue.** Pour A sources, V variantes et
F options modèle/durée aplaties, le stockage actuel de configuration Volume est
O(A × (V + F)), en plus des modèles partagés ; la source Ground conserve aussi
ses états. Une référence au futur profil en O(1) par agent ne supprime pas ces
coûts. P05 doit les garder distincts des futurs quotas de catalogue/résolution ;
aucun partage supplémentaire ni gain n'est revendiqué. Les garanties de vie
restent celles des contrats existants et de S18/S03/S21, pas celles d'un pointeur
partagé supposé rendre les callbacks hôtes thread-safe.

[Preuve reproductible](evidence/profile-ownership-inventory.zip) : sonde, commandes,
résultats et empreintes des sources/bibliothèques, sans binaire ou SDK dupliqué.

<a id="movement-catalogue"></a>

### Catalogue immuable de mouvements — première unité T13

**Contexte et autorisation.** L'utilisateur approuve R1–R4 et demande leur
inscription puis la reprise de l'objectif. `movement_catalogue.h` matérialise
la disponibilité commune, distincte de la sélection explicite par profil.
Le raccord au résolveur et la migration Studio ne sont pas encore effectués.
MovementChoice appartient aux valeurs de mouvement dans `movement.h` ; recherche
et catalogue le consomment. Le catalogue ne dépend pas des contrats du solveur.
Ce déplacement conserve le type et ses règles de copie/vie, sans alias parallèle.

**Composition.** `MovementCatalogueBuilder::entries(span)` ajoute des clés
extensibles ; `base(catalogue).replace(span)` construit une nouvelle version.
Les entrées possèdent clé, durées, révision et modèle. Une définition est une
déclaration interprétable par MovementBuilder ou un modèle opaque fourni par
l'hôte. Le catalogue ne reconnaît pas de nom de comportement. Les entrées
inchangées sont partagées sans retenir le répertoire de la version précédente.
Une entrée peut vivre après son catalogue ; le modèle peut vivre après l'entrée.
Le span de durées rendu par `choice()` exige encore la vie de son entrée jusqu'à
sa copie par le générateur Ground/Volume, comme le contrat MovementChoice existant.

Un ajout sur une clé existante, un remplacement inconnu, une modification sous
la même révision de catalogue, un doublon ou deux modèles différents sous le même
couple identité/révision sont refusés. Le contrôle d'identité comprend les modèles
de la base, même remplacés, car les deux versions peuvent rester utilisées.
Les descriptions sont validées par le validateur existant ; durées finies
strictement positives et horizon fini/non négatif restent des réglages hôtes.
Une liste vide de catalogue signifie aucune disponibilité ; une liste de durées
vide est invalide, sans signification cachée de désactivation.

**Ressources et vies.** Quotas publics d'entrées, somme des octets de clés,
somme des durées et octets locaux vivants ; travail cumulé sans renouvellement.
Les octets incluent modèle déclaratif, objets, contrôles partagés, répertoires,
durées et scratch, avec leur croissance transitoire. L'allocateur standard
rebindable retient le propriétaire PMR jusqu'au dernier contrôle partagé,
références faibles comprises. Le quota lui-même est alloué dans l'amont fourni :
sa taille objet est affichée séparément, son contrôle standard aussi passe dans
l'amont mais n'est pas inclus dans cette seule taille objet. Les modèles opaques
restent à la charge de l'hôte, avec un compteur d'entrées externes.

Les statistiques d'octets locaux ne comprennent pas les entrées héritées,
toujours détenues par leur propriétaire d'allocation. Un amont commun borné couvre
les versions simultanées, y compris les objets de quota. L'amont doit vivre
jusqu'au dernier utilisateur fort/faible ; allocation/libération sur le thread
propriétaire. Aucun pointeur partagé ne rend les callbacks ou l'amont concurrents.
Ces exigences sont explicites, sans nouvelle arène globale ou allocateur métier.

Pour C entrées, R changements, K longueur maximale de clé et D durées admises :
O(K × (C log C + R log C) + D) en construction, O(C+R) références temporaires,
O(C) répertoire et O(somme clés + D + R) nouveau stockage d'entrées, plus modèles.
Lookup O(K log C), sans nouvelle allocation ; callbacks, allocations amont et
coûts de contrôle/libération s'ajoutent. Pas de graphe ou cache par agent ici.
Alternatives : registre mutable global, recopie de tout le catalogue à chaque
profil ou fusion récursive des champs. Les instantanés partagés retiennent des
anciennes allocations tant qu'elles servent : les quotas doivent couvrir cette vie.
Fondements : R1/S69/S70/S18 pour composition, R2/S03/S11/S68 pour validité/coût,
R3/S18/S55/S03 pour versions et R4/S18/S72/S73 pour ownership/ressources ; S74
complète les garanties des opérations standard. Aucune dépendance externe ajoutée.

**Qualification ciblée.** Cinq catégories :

1. Composition : clés triées/possédées, durées copiées, catalogue vide, doublons
   et données invalides, absence de comportements enregistrés implicitement.
2. Révisions : ajout/remplacement, entrée inchangée partagée, ancienne version
   intacte, conflits d'identité et extension devenue obsolète refusés.
3. Vies : catalogue/entrée détruits avant utilisation du modèle, contrôle faible
   gardant l'allocateur vivant, libération complète, constructions répétées.
4. Ressources : frontières exactes de travail/octets, une unité manquante,
   limites de collections, chacune des allocations refusée et deux versions
   sous un amont borné ; échec sans détruire la version existante.
5. Intégration : préparation physique commune et coût réel, collision du corps
   refusée, options consommées par une vraie source Volume qui garde seule son
   modèle après destruction du catalogue et des entrées d'appel.

Onze CTests par OS passent (cinq catalogue, cinq mouvements et package), sous
Windows/GCC 13.1 et Linux/GCC 13.3. Les cinq catégories catalogue passent sous
ASan/UBSan Linux ; après enrichissement, seules ressources/intégration sont
rejouées sur les deux OS et instrumentées. Les SDK installés existants sont mis
à jour et leurs consommateurs CMake compilés/exécutés sur les deux OS.
Le déplacement de MovementChoice vers movement est ensuite contrôlé par les cinq
catégories catalogue et le package sur les deux OS, puis leurs consommateurs
installés ; aucun changement de représentation ou d'algorithme.
Sur le banc Linux à deux entrées/quatre durées : 42 crédits, 1 320 o locaux
retenus, pic local 1 368 o, 48 o d'objet quota séparé, 1 392 o amont retenus,
14 allocations amont. Ce n'est ni la mémoire d'un agent ni une mesure CPU.
[Preuves bornées](evidence/movement-catalogue.zip) : commandes, logs et empreintes ;
pas de binaire, SDK ou capture volumineuse dans l'archive. Une première commande
Windows contenant un pipe dans son regex échoue dans le lanceur batch avant
compilation ; le scope portable documenté `^rgn[.][cmk]` corrige cet appel.

**Suite T13.** Étendre NavigationConfigurationBuilder pour sélectionner les
entrées, résoudre les surcharges autorisées et leur provenance ; raccorder le
builder commun et Studio puis retirer MovementRegistry avec ses consommateurs
(réalisé et qualifié en [fin de T13](studio.md#movement-profiles)).
À cette unité, il était encore utilisé par Studio et des tests ; son retrait
est maintenant documenté en fin de T13. Ce lot catalogue seul ne qualifiait pas
les profils/requêtes, le multi-agent,
les recherches restantes ou de nouveaux parcours Studio.

<a id="movement-profile-resolution"></a>

### Résolution des mouvements par profil et requête — deuxième unité T13

**Contexte.** Après R1–R4, l'utilisateur confirme explicitement P01–P06 :
« Oui, implémente ce contrat ». NavigationConfigurationBuilder résout maintenant
les mouvements du catalogue avec les sections de navigation existantes. La
création d'entrée reste dans movement, partagée avec le catalogue ; interpréteur,
validation physique et autorité ne sont pas dupliqués.

**API et politique.** `movements(catalogue, selection, profileRevision, overrides)`
exige une sélection explicite, éventuellement vide. Aucun ajout au catalogue
n'active un mouvement. Les blocs définition, objectif et génération sont
surchargeables par profil ; définition et objectif dans la même couche sont
ambigus et refusés. Le remplacement de définition fournit une déclaration entière
ou un modèle hôte opaque. Les champs inconnus d'un modèle opaque ne sont jamais
devinés ; modifier son objectif sans déclaration est `unsupported`.

`movementRequest(request, revision)` utilise la politique explicite
`movementRequestPolicy`. La requête peut retirer des clés, réduire les horizons
et sélectionner un sous-multiensemble des durées : dupliquer une durée n'ajoute
pas d'options autorisées. Une modification autorisée de coût/priorité crée un
modèle déclaratif distinct sous révision hôte explicite ; les limites physiques
restent identiques. Une définition physique ne peut pas venir de la requête.
Toutes les couches fournies sont validées, même ensuite masquées ou exclues.
La priorité conserve son rôle de départage à coût égal ; aucune permission ne
provient d'un coût avantageux. La borne nulle du raccord de mouvements reste
valide pour les coûts finis/non négatifs ; cela ne valide pas une autre heuristique.

**Résultat et vies.** La configuration expose les mouvements, leur origine par
bloc, origine de la sélection, catalogue/profil/requête/effectif et politiques effectives. L'ordre de
sélection est conservé. Les entrées possèdent leurs clés/durées ; la table de
MovementChoice est matérialisée une fois par résultat et garde ses entrées.
Une surcharge de génération conserve le modèle et sa déclaration, autorisant
une surcharge d'objectif ultérieure. Une définition/objectif créant un nouveau
modèle exige une nouvelle révision, sans identifiant synthétique ou hash tronqué.
Les conflits sont contrôlés dans les vues connues ; l'hôte reste propriétaire
de la cohérence des identités entre ses vues indépendantes.

`base(profile)` réutilise un profil résolu : sans changement de mouvement, la
table est partagée sans allocation PMR de mouvements ou reconstruction de modèle.
Les métadonnées sont encore vérifiées en O(M), pas une résolution entière en O(1).
Les requêtes ne deviennent pas de nouvelles bases et leurs politiques ne sont
pas extensibles par héritage. Un résultat modifié garde ses entrées, pas une
chaîne de tables parentes ou le catalogue complet. Les anciens calculs conservent
leurs modèles ; une modification réelle du monde reste soumise aux gardes
existantes et à l'interruption physique, jamais annulée par une version immuable.

**Quotas.** L'overload de resolve avec NavigationResolutionLimits, WorkBudget et
PMR borne sélection, clés, durées, allocations transitoires, table et nouveaux
modèles/contrôles. L'entrée historique de résolution navigation seule retourne
`resourcesRequired` si des mouvements lui sont fournis. Les allocations de la
valeur NavigationConfiguration/clé std::string de navigation restent celles du
résolveur existant, distinctes du quota de mouvements et bornées par la longueur
de clé admise ; les métriques PMR ne sont jamais annoncées comme mémoire totale.
Modèles opaques et entrées héritées gardent leurs propriétaires ; un amont commun
borné couvre plusieurs versions. La ressource fournie vit jusqu'au dernier
utilisateur fort/faible, sur le thread propriétaire. Le quota reste vivant via
l'allocateur standard même après destruction de sa table.

Avec C disponibilités, M clés de profil, R surcharges, K longueur de clé et D
durées : temps `O(K × (M log(C+1)+(M+R) log(M+1)) + D log(D+1) + C log(M+1))`,
scratch O(M+R+D), table retenue O(M) plus entrées/modèles modifiés.
La vérification d'identité parcourt le catalogue avec O(M) références temporaires,
pas une copie de ses C entrées par profil. Coûts des callbacks, allocations amont,
libérations et copies de navigation s'ajoutent. Aucun gain CPU n'est revendiqué.
Alternatives : reconstruire tous les modèles par requête, fusion récursive de
champs ou muter un profil actif ; elles perdent partage ou cohérence. R1–R4 et
S18/S03/S11/S68/S69/S70/S72/S73/S74 sont les fondements, avec leurs limites dans
le [catalogue](research/refoundation_sources.md).

**Raccord.** NavigationBuilder consomme la configuration copiée dans son plan.
Les choix bruts sont exclusifs avec une table résolue, même si les deux sont
vides. Le raccord avancé emprunté n'a pas de contrat d'application du profil :
il retourne `NavigationIssue::unsupported` avant callback/travail. Sa composition
brute sans table conserve son comportement. Les providers générés Ground/Volume
consomment effectivement les choix ; aucune option ignorée ou modèle substitué.

**Cinq catégories qualifiées.**

1. Résolution : ordre, zéro/absence, sélection vide, provenance par bloc et versions,
   clés inconnues/doublons, génération seule puis objectif, ajout au catalogue.
2. Capacités : permissions même pour une valeur égale, définition de requête
   interdite, horizon/durée/multiplicité non extensibles, physique à vitesse nulle
   refusant le déplacement malgré coût nul, extensions opaques et révisions.
3. Vies : entrées sélectionnées sans catalogue retenu, table partagée, politiques
   non extensibles, absence de chaîne de requêtes, modèle puis contrôle faible.
4. Ressources : travail/octets exacts et une unité manquante, chaque préfixe de
   travail interrompu, chaque allocation refusée, y compris copie de clé longue,
   nettoyage et préservation du profil existant lors d'un échec de requête.
5. Raccord : Ground entre plateformes et Volume sous gravité réellement préparés,
   configuration d'appel détruite avant préparation finale, choix contradictoires
   et source avancée refusés, consommateur C++ public installé.

Seize CTests passent par OS : cinq profils, cinq catalogues, cinq navigation et
package ; cinq profils passent sous ASan/UBSan Linux. Les enrichissements et la
garde finale du budget sont suivis du rejeu profils/package, puis seuls les deux
cas profils concernés, navigation et package sont rejoués pour les getters de
politique et le refus `unsupported`. Les consommateurs des SDK existants sont
compilés/exécutés sur Windows/GCC 13.1 et Linux/GCC 13.3 ; le package résout un
profil et prépare un parcours via cette configuration.
Sur le banc Linux à un mouvement/objectif/génération remplacés : 94 crédits,
728 o locaux retenus, pic 808 o, 800 o amont retenus, 14 allocations. Pas une
mémoire par agent ou une comparaison de performance avec les autres bancs.
[Preuves bornées](evidence/movement-profiles.zip) : logs, commandes et empreintes.
Le premier lancement CTest Windows reste bloqué au package avec MinGW absent du
PATH parent ; ses processus propres sont identifiés/arrêtés, puis les mêmes tests
passent avec le runtime configuré. Cet essai ne compte pas comme validation.

**Fin de T13.** La [migration Studio](studio.md#movement-profiles) qualifie ensuite
la consommation des profils et les deux parcours. MovementRegistry, son header,
sa source, installation et usages de tests sont retirés ensemble. Onze tests
natifs passent par OS après retrait : cinq mouvements, cinq profils et package ;
les consommateurs installés existants passent également. SearchRegistry reste
le contrat de choix des algorithmes ; aucun alias du registre supprimé.
Aucun multi-agent, algorithme absent ou binding n'est qualifié par T13.

<a id="dijkstra"></a>

## Dijkstra et recherche statique commune — T14

**Contexte.** U05 demande Dijkstra, A*, LPA*, D* Lite et D* via les registries
et builders du produit. T14 ajoute la première stratégie manquante au service
statique existant ; une source dont la borne vaut déjà zéro ne constituait pas
à elle seule une livraison de Dijkstra sélectionnable.

**API et composition.** SearchRegistry installe les clés du catalogue
`searchAlgorithms::aStar` et `searchAlgorithms::dijkstra`. Choisir la seconde
dans NavigationSettings.strategy, puis résoudre la configuration et passer ce
résultat au même NavigationBuilder. SearchSpace, SearchQuery, WorkBudget,
SearchLimits, PMR, statuts, provenance et copie de chemin sont communs. Pas
de défaut changé ou d'algorithme choisi silencieusement en cas de clé inconnue.
Les extensions du registre gardent leur contrat de durée de vie.

```cpp
auto values = navigationSettings;
values.strategy = searchAlgorithms::dijkstra;
auto resolved = NavigationConfigurationBuilder()
    .common(values, revisions.common)
    .requestPolicy(requestPolicy)
    .resolve(revisions.effective, maximumStrategyKeyLength);
if (!resolved.configuration) return host.report(resolved.status);
// Composer ensuite les mêmes providers, corps et mouvements déclarés.
```

La variante de resolve avec ressources reste nécessaire lorsque la configuration
contient des mouvements. Le consommateur C++ installé exerce Dijkstra avec le
builder Volume, puis un profil de mouvements résolu ; pas d'exemple substituant
des réglages physiques ou budgets cachés.

**Un petit moteur.** Le fichier privé a_star.cpp devient best_first.cpp : une
seule classe de recherche possède records, tas lazy, scratch et gardes. Deux
factories fixent sa politique immuable : f=g+h pour A*, g pour Dijkstra. Aucun
second solveur, adaptateur de graphe dupliqué ou interface par helper. Le code
source et sa registration CMake anciens sont retirés ensemble. SearchRegistry
reste extensible ; la politique privée fermée ne devient pas un enum public
limitant les stratégies fournies par l'hôte.

La branche de classement coûte O(1) temps/mémoire par relaxation réussie et
n'ajoute ni table ni file. Ce commentaire est aussi à l'implémentation ; coûts
des callbacks, hachage, tas et allocations sont séparés. Dijkstra ne calcule pas
g+h : une somme inutile débordant ne refuse pas sa distance g finie. Le service
continue toutefois de valider les métadonnées numériques de SearchSpace : coûts
et heuristiques finis/non négatifs, h=0 au but. Tous les refus evaluate/expand et
complétude de source sont propagés. L'admissibilité de h est requise pour A*,
pas pour Dijkstra ; evaluate est encore appelé et son coût hôte reste à payer.

**Choix, sources et limites.** S65 décrit les distances croissantes et leur
relaxation ; S40 distingue UCS et recherche guidée ; S75 explicite poids non
négatifs et stockage des distances/parents ; S18 motive cohésion et ownership.
Quatre travaux indépendants, relus pour T14, dans
[le catalogue sourcé](research/refoundation_sources.md). Le partage du petit
moteur est notre synthèse, pas une architecture imposée par ces références.
Aucun code Boost ou nouvelle dépendance n'est introduit. L'accès au papier A*
Stanford a échoué lors de cette relecture : il n'est pas compté comme consulté.

Alternatives : copier Dijkstra duplique gardes/quotas/résultats ; imposer h=0
à tous les hôtes ne fournit pas un choix autonome ; avancer directement vers
LPA*/D* Lite/D* demanderait un autre contrat de mises à jour. Dijkstra peut
explorer plus qu'A* informé, sans plafond universel de temps ou mémoire. Le coût
optimal concerne le graphe discret stable et l'arithmétique double documentée,
pas tous les mouvements continus possibles. Les priorités ne départagent que
des entrées à score égal ; elles ne modifient pas les coûts.

Pour N états et capacités retenues Q de file/D de scratch : mémoire O(N+Q+D),
plus contrôle fixe, sortie appelant et coûts de source séparés. Pour E émissions
effectivement traitées, R relaxations réussies et chemin de longueur L : travail
de conteneurs attendu O(E + R log(Q+1) + L), hors callbacks/allocateurs et avec
hachage moyen O(1). Une lookup peut coûter O(N) en pire cas, une croissance de
vecteur copie sa capacité ; entrées périmées comptent aux quotas jusqu'au retrait.
Ne pas transposer la complexité publiée d'un autre tas à cette représentation.
Pour A* avec réouvertures, E désigne les émissions réelles, pas seulement les
arêtes distinctes. Aucun gain CPU global ou mémoire par agent n'est annoncé.

**Cinq catégories qualifiées pour chaque stratégie.**

1. Chemins : 32 mêmes graphes orientés de huit états comparés à Bellman-Ford
   indépendant, coûts/actions reconstruits, voisins inversés, cycles/coûts nuls,
   but initial, absence et données manquantes. Dijkstra reçoit aussi des bornes
   finies surestimées ; varier une borne admissible change la trace A*, pas sa
   trace Dijkstra. Débordement du score inutile couvert séparément.
2. Identités/protocole : états sémantiques distincts, actions, provenance,
   priorité à coût égal puis ordre d'insertion, copie entière sous budget,
   résultat survivant à sa query ; advance fractionné n'est pas de la réparation.
3. Ressources : quotas d'états/file/octets, pic exact et une unité manquante,
   chaque préfixe de travail insuffisant, chaque allocation payload refusée,
   libération sans remboursement, requêtes intercalées avec mémoires séparées
   et deux requêtes sous un grant explicitement partagé.
4. Validité : révisions avant/pendant/après, callbacks/complétude refusés,
   annulation, réentrance, exceptions, coûts/heuristiques invalides et dépassements.
   L'hôte ne peut pas masquer un quota épuisé en attrapant son exception.
5. Composition : factories, absence de fallback, registre détruit avant query,
   sélection par configuration et vrais parcours Ground/Volume jusqu'à arrivée
   physique observée, consommateur du package public installé.

Treize CTests par OS passent (dix recherche, sélection/parcours du builder,
package), douze catégories sous ASan/UBSan Linux. Les deux consommateurs CMake
installés passent ; Studio compile sur Windows et en modèle CPU Linux, sans
nouvelle campagne de ses parcours/rendu inchangés. Cinq contrôles structurels
passent également. [Preuves bornées, 23 684 octets](evidence/dijkstra.zip) :
commandes, sorties détaillées, versions et empreintes, sans SDK/binaire copié.

Sur le graphe de ressources à trois états : pic payload 368 octets, contrôle
fixe 392 octets, six allocations PMR, 16 crédits pour les deux stratégies/OS.
Le contrôle A* de T07 faisait 384 octets : le choix de classement est désormais
retenu dans ce contrôle, hors quota dynamique. Ces chiffres ne sont pas la
mémoire totale d'un agent. Les scènes de mouvements avec h=0 donnent les mêmes
compteurs pour les deux stratégies : Ground 39 850 nav / 373 physiques /
36 ticks, Volume 109 459 / 802 / 184. Aucune comparaison CPU déduite de ces
compteurs. Le [FlameGraph Studio conservé](studio.md#movement-profiles) reste
utile à son workload propre ; il ne qualifie pas une performance Dijkstra.

**Fin de T14.** Dijkstra et A* sont disponibles dans ce noyau statique partagé.
LPA*, D* Lite et D* restent ouverts, de même que les autres familles du backlog.
La prochaine tâche doit définir le raccord des mises à jour avant de coder une
réparation ; aucune ancienne implémentation ou cache opaque ne sera rétabli.

<a id="search-changes"></a>

## Graphe révisable et changements partagés — première unité T15

**Contexte et accord.** L'utilisateur approuve T15 P01–P08 : préparer la
réparation comme un service composable en multi-agent. Audit et proposition
sont dans la tâche courante ; l'[expérience de conception](evidence/incremental-design.zip)
reste distincte de la qualification native. La première unité fournit le
contrat `RevisableSearchGraph` et un propriétaire réel de lots de changements.
La session ajoutée ensuite est décrite [ci-dessous](#lpa-session) ; aucun
provider incrémental n'est déduit du contrat seul.

**Graphe.** search_graph.h réutilise états/actions, statuts, WorkContext et
révisions. Presence distingue une absence d'état d'un refus de requête ; les
arêtes exposent from/target/action/coût/priorité, avec le même sens original
pour leur énumération entrante. La borne entre deux états a des unités de coût
et des hypothèses explicites. La vue doit garantir stabilité des IDs dans son
domaine, exhaustivité et cohérence ; aucun matching automatique des anciens
indices de polygones/cellules/ordinaux. Ce header est un contrat compilable,
pas une preuve que les providers actuels ont déjà ces capacités.

**Lots possédés.** SearchChangeSetBuilder emprunte l'entrée pendant build,
vérifie même domaine et version strictement avancée sans wrap, borne son nombre
de K entrées avant copie/déduplication, puis publie M IDs triés uniques.
Zéro et uint64 maximal sont des IDs ordinaires. Le publisher déclare tous les
états affectés, dont les deux endpoints d'arêtes supprimées ; le builder ne
prétend pas détecter une omission sans lire le graphe. Un lot vide entre deux
versions est explicite ; des versions coalescées sont possibles sous cette
garantie de complétude.

Le résultat possède ses IDs, origine/destination et statistiques. Les copies
partagent son stockage immuable sans retenir un lot parent, un graphe ou les
entrées empruntées. Ainsi A consommateurs ne multiplient pas la liste par A.
L'amont PMR reste vivant jusqu'au dernier owner ; copie ne signifie pas accès
concurrent autorisé. Aucun fichier, bus, publication physique ou nouveau grant.

**Ressources et choix.** Limites publiques sur nombre d'entrées originales et
octets ; le travail de copie/comparaison/déduplication est cumulatif. Scratch
O(K), résidence O(M), O(K log K + K + M) travail de préparation hors allocateurs
et librairie. Sortie compacte distincte du scratch : les doublons ne laissent
pas la grande capacité d'entrée retenue par chaque version. Les commentaires
d'implémentation exposent ces coûts et exclusions. Aucune promesse de vitesse
globale n'en est déduite.

Réutilisation de QuotaResource et SharedResourceAllocator : contrôles de quota
amont séparés et reportés, données/control partagé/scratch sous le plafond
d'octets du lot. Le pic inclut buffers d'entrée triée et de sortie simultanés.
Échec = aucun résultat partiel, mémoire récupérée et travail non remboursé.
bad_alloc amont, limite locale et autre exception de ressource restent distincts.
Un amont commun borné peut refuser le lot suivant sans détruire l'ancien.

Fondements : S18/S73/S74 pour ownership et durée de vie, S66/S67/S75 pour les
changements du graphe. Alternatives : emprunter une liste temporaire, la copier
par consommateur ou garder sa capacité pleine de doublons. Les faits et limites
des sources, ainsi que la relecture demandée par l'utilisateur, sont conservés
dans le [catalogue](research/refoundation_sources.md#relecture-t15-demandée-par-lutilisateur).
Pas de dépendance ou code Boost/Protobuf introduit, ni nouvel allocateur.

**Cinq catégories qualifiées.** Canonicalisation (dupes, ordre, IDs extrêmes,
vide), révisions (replay/domaines/recul/wrap/coalescence), vies (entrée mutée ou
détruite, copie puis dernier owner), ressources (chaque préfixe de travail,
chaque allocation refusée, octets exacts/une unité manquante, exceptions de
ressource), isolation (amont plein, ancien lot conservé, 64 consommateurs sans
copie de liste, versions indépendantes sans chaîne d'ancêtres).

Six CTests passent par OS, cinq catégories sous ASan/UBSan Linux et les deux
consommateurs C++ installés passent. L'enrichissement des exceptions autres que
bad_alloc est suivi du seul rejeu ressources normal Windows/Linux et instrumenté
Linux. Les cinq contrôles structurels passent ; aucune campagne des algorithmes,
providers ou Studio inchangés. Arbres et SDK existants réutilisés.
[Preuves bornées : 11 830 octets](evidence/search-changes.zip), commandes, sorties
et empreintes, sans SDK/binaire copié.

Sur la seule entrée de sept IDs dont quatre uniques : 39 crédits, 176 octets
locaux retenus, pic 232 octets et quatre allocations amont, sur les deux OS.
Le contrôle du propriétaire de quota et les métadonnées d'allocateur sont
séparés ; pas une mémoire totale par agent ni une mesure CPU. Les tableaux de
références des 64 consommateurs appartiennent au banc, pas à ces métriques.

**Suite de T15.** La session suivante utilise ce propriétaire de lots ; cette
première unité seule n'enregistrait aucun algorithme ou builder factice.

<a id="lpa-session"></a>
## Session LPA* native — T15 encore ouverte

**Contexte et portée.** U05 demande une vraie réparation, U07/U18–U22 son état
borné et sa composition future. Le contrat T15 P01–P08 est approuvé. Le registre
`IncrementalSearchRegistry` crée maintenant `rgn.lpastar` sur
`RevisableSearchGraph`, sans modifier le registre statique ou annoncer D*/D* Lite.
Le contrat public est dans incremental_search.h ; une implémentation privée
possède tables g/rhs, parents et tas indexé. Aucune copie du monde ou des deltas
par agent, aucun nouveau moteur/module, bus ou écriture runtime.

**Épisodes et propriété.** Départ/but fixes ; autre domaine ou ancrage demande
requiresRestart avant mutation. Révision composite de requête et révision du
graphe restent séparées. Après found/noPath seulement, update prévalide une
nouvelle vue et un lot complet sous un grant explicitement fourni. Refus
préalable : anciennes données conservées, dépense visible et non remboursée ;
aucune validité physique restaurée. Acceptation invalide l'ancien résultat.
Une faute de réparation/copie ou annulation est terminale, sans retry implicite.
busy ne cache pas une file de mises à jour. La libération du dernier snapshot
hôte après acceptation garde un état cohérent ; sa réentrance/annulation est
détectée, jamais effacée par la remise à zéro des compteurs d'épisode.

Sessions sur leur thread propriétaire, non réentrantes. Les vues/lots sont des
owners immuables partagés ; l'amont PMR et le grant courant ont leurs vies
explicites. Les compteurs se règlent aux frontières des appels ; travail par
épisode distinct du total qui inclut les prévalidations refusées. Les tableaux
et parents sont privés, leur copie de chemin complète réserve tous ses crédits
avant écriture, sans callback ou tampon inverse. Aucun calendrier, admission,
réservation ou autorité de mouvement ne découle du chemin trouvé.

**Distances et limites numériques.** Comparaison lexicographique locale des
préfixes décrite ici à la première livraison ; cette métrique historique et les
limites de départage ci-dessous sont remplacées par le
[domaine additif commun](#additive-cost). Les preuves archivées restent datées.
À cette première livraison, comparaison des
préfixes `(coût double, transitions)`, zéro admis sans epsilon ; infini distinct
du double fini maximal. Overflow = numericRange. Le tas utilise la clé LPA*,
puis priorité et ID stable ; pas une promesse FIFO. Avant found, contrôle de la
chaîne, des coûts de parents et de la décroissance stricte des transitions.

En arithmétique exacte, le couple coût non négatif/transitions ajoute `(c,1)`
strictement positif ; l'addition préserve l'ordre lexicographique et une borne
scalaire cohérente étendue en `(h,0)` reste cohérente. C'est le raisonnement qui
motive l'adaptation des invariants du papier aux cycles nuls, distinct de sa
preuve originale à coûts positifs. Les tests d'oracle entier vérifient cette
réalisation ; ils ne sont pas une démonstration générale du programme C++.

Les doubles ne sont pas cette arithmétique exacte. Un suffixe `2^100` fusionne
les totaux issus de préfixes `1` et `nextafter(1,2)` : RGN conserve le préfixe
scalaire inférieur, même s'il a plus de transitions. Aucun minimum global de
transitions parmi tous les totaux finaux arrondis égaux n'est promis. Ce témoin
est testé séparément : lui appliquer l'oracle global coût/transitions avait
initialement produit un échec de test ; la distinction est désormais explicite,
sans suppression du témoin ou modification des coûts. Les 528 épisodes
flottants h=0 comparent le **coût scalaire** et les actions au même oracle frais.
La preuve générale avec arrondis et bornes non nulles reste ouverte ; aucune
optimalité réelle exacte ou couverture universelle n'est déduite de ces essais.
La [correction ultérieure de terminaison informée](#informed-rounding) traite
un surcoût scalaire effectivement reproduit, distinct du départage des transitions.

**Mémoire et travail.** N records conservés, même après disparition d'états,
Q≤N entrées indexées, une seule par record incohérent ; pas de tas de versions
périmées. Limites publiques sur états, file, résidence, scratch et taille du lot.
Un lot partagé garde un owner/cursor O(1) par session ; mémoire de records et
file O(N+Q), graphe/lots séparés. Au-delà du plafond, refus explicite, sans
compactage ou relance cachée. Croissances simultanées comptées dans le pic.

Tas : O(log Q) ajustement/retrait, O(1) scratch. Index de hachage : accès attendu
O(1), pire O(N) ; insertions/réallocations peuvent aussi coûter O(N). D arêtes
incidentes sont collectées puis triées O(D log D), avec scratch O(D), pour
détecter doublons et éviter des callbacks hôtes imbriqués. Une expansion rescane
les prédécesseurs de ses successeurs : somme de leurs degrés, pas seulement
le degré sortant. Scratch O(degré sortant + plus grand degré entrant traité).
Ces coûts sont commentés sur place ; coûts des sources et allocateurs s'ajoutent.
Les quotas coopératifs ne préemptent pas un callback hôte bloqué.

Sur la seule chaîne de trois états, les deux OS observent 84 crédits, 13
allocations amont, pic retenu 976 octets, scratch 80 et contrôle 496 ; prévalidation
de mise à jour 12 crédits. Ce n'est ni une mesure CPU, ni le RSS ou la mémoire
totale d'un agent. Les allocations de source, registre et owners partagés sont
distinctes. Aucune promesse de gain sur A*/Dijkstra n'est faite ici.

**Sources et alternatives.** S66/S67/S75 pour les mises à jour/ordres de
distance, S18/S73/S74 pour propriété/ressources, S01/S03/S18 pour frontières de
planning/physique. S76 complète la revue du tas (même projet que S75, compté une
seule fois) ; S77 explicite les arrondis. Sources et limites relues dans le
[catalogue](research/refoundation_sources.md#relecture-t15-demandée-par-lutilisateur).
Alternatives : tas lazy avec compactages à budgéter, cache d'arêtes par agent,
copie des lots, ou reset sous un nouveau grant ; non retenues pour leurs coûts
ou leur sémantique. Ni Boost ni Protobuf ajouté comme dépendance.

**Cinq catégories ciblées.** Réparations : 2 080 épisodes entiers comparés à
Bellman-Ford frais, 528 flottants avec objectif scalaire, cycles nuls coupés puis
reliés, borne non nulle cohérente, large frontière de 80 états et ancrages égaux.
Updates : suppressions, domaines/révisions, busy, replay et invalidation de copie.
Ressources : chaque préfixe de travail/allocation initiale, plafonds exacts,
prévalidation refusée et ledger, aucune écriture partielle. Validité : refus
imbriqués, callbacks ignorants, coûts/bornes/orientations, overflow, réentrance et
destruction d'owner. Composition : sessions intercalées, profils et vies isolés,
fabriques réelles/refusées ; aucun multi-agent physique déduit.

Treize CTests passent par OS (cinq session, cinq lots, package et les deux
invalidations statiques touchées) ; sept catégories sous ASan/UBSan Linux et
deux consommateurs de SDK installés passent. Le seul enrichissement des coûts
flottants entraîne ensuite le rejeu de la catégorie réparation normal des deux
OS et instrumenté Linux. Arbres/SDK existants réutilisés.
[Preuves bornées : 13 780 octets](evidence/incremental-session.zip), commandes,
sorties et empreintes, sans copie de SDK/binaire.

**Ce qui reste.** Raccord des providers et préparation physique commune, stabilité
réelle des identités, qualification Ground/Volume de bout en bout, analyse
numérique générale et D*/D* Lite. Ne pas cocher la famille entière ou exposer
une option LPA* du NavigationBuilder sans ce raccord. Les profils FlameGraph
restent prévus sur le vrai parcours raccordé ; aucun profil de graphe seul
n'est présenté comme une mesure du mouvement ou de la coordination.

<a id="path-preparation"></a>
## Préparation physique commune — raccord T15 en cours

**Contexte et décision.** P08 impose au résultat réparé le même assemblage que
la navigation statique. Celui de NavigationPlan est maintenant extrait dans
une fonction privée de navigation, path_preparation.h, puis appelé par le plan
existant. Pas de nouveau contrat public, orchestrateur ou deuxième pipeline.
MovementSearchSpace décrit les propositions canoniques et MovementSequenceBuilder
les prépare à nouveau ; physique, modèles, contrôles du corps et autorité restent
dans leurs propriétaires. Fondements S01/S03/S18 relus : séparation
choix/locomotion, validité des mouvements propre à l'hôte, ownership/contrats.
Ils motivent cette composition sans prouver la stabilité des futurs providers.
Alternative écartée : recopier assemble() dans un planner incrémental.

**Précision et ressources.** Le préparateur contrôle found, révision composite,
taille, racine/endpoints/actions et leurs états complets, corps et jonctions.
Après préparation physique, chaque coût de préfixe est confronté aux additions
des actions réellement retenues. Le seul contrôle du total permettait à une
extension de recherche de publier un coût intermédiaire erroné ; une factory
de test le corrompt en conservant le total, et le résultat est désormais refusé.
Aucune tolérance de coût, quantification ou relâchement physique ajouté.

Pour A actions, assemblage et contrôle des préfixes O(A), phases temporaires
O(A), contrôle supplémentaire O(1) de scratch ; coûts de description,
préparation et allocateurs exclus de ces seuls coûts propres. Chaque nouveau
contrôle de préfixe consomme un crédit. La même limite de scratch couvre phases
vivantes et préparation ; les données retenues utilisent le véritable amont,
jamais une ressource locale détruite au retour. La garde du propriétaire vérifie
révisions/annulation/refus aux frontières, sans allocation de std::function.
Le plan garde la copie bornée du chemin et retire ensuite son workspace de
recherche comme avant ; la fonction commune n'en possède pas un autre.

Sur la chaîne de trois états : 98 crédits, dix allocations, 96 octets de chemin,
272 de pic d'assemblage et 592 retenus par la séquence, contrôle du plan 1 200.
Compteurs des deux OS, pas une mesure de RSS par agent ou une promesse de vitesse.
Les deux crédits de vérification de préfixes sont explicites, sans hausse cachée
du grant. Modèles/profils, monde et allocateur conservent leurs propres coûts.

**Qualification ciblée.** Six CTests passent par OS : sélection (dont mauvaise
révision/racine/coûts final et intermédiaire), parcours Ground/Volume A*/Dijkstra
physiquement appliqués/observés, invalidations, ressources, préparation réparée
et package. Les cinq catégories navigation passent sous ASan/UBSan Linux ; les
deux consommateurs installés et les cinq contrôles structurels passent.
Arbres et SDK réutilisés ; aucune campagne des composants inchangés.

L'essai réparé utilise une **fixture** à trois IDs/actions explicitement fixes.
Les arêtes entrantes énumèrent les propositions physiques originales, jamais
leur mouvement inverse. LPA* trouve un trajet, une collision rend noPath, puis
la réouverture est réparée par la même session. Les chemins trouvés utilisent
le même préparateur que NavigationPlan. Une ancienne séquence est refusée à
l'admission dans le nouveau monde ; la séquence revalidée permet un nouveau
begin par l'autorité existante. Ce test ne soumet pas ce begin à un hôte et ne
prouve aucun arrêt observé, remesh stable ou provider révisable de production.
Les parcours statiques appliqués/observés sont leurs régressions, pas une telle
preuve incrémentale. Aucun faux réglage LPA* dans NavigationBuilder.

**FlameGraph conservé.** Capture optée Linux Debug du pipeline existant :
32 paires Ground/Volume indépendantes, trois mesures natives non instrumentées,
médiane 2,208 s. Même sortie pour les trois mesures et la capture ; pas de gain
comparatif revendiqué. perf cpu-clock:u 199 Hz, DWARF 4 096, brut plafonné à
8 Mio : 1 893 908 octets temporaires supprimés après export. Un seul jeu de
sorties possédé pour ce lot, outils épinglés réutilisés, aucun SDK copié.
Piles pondérées par période (2 170 854 000 ns), SVG interactif et aperçu vérifié.

Sur cette capture, 3,01 % du poids de piles contient preparePath et 65,97 %
prepareMovement. Valeurs **inclusives, recouvrantes**, dépendantes du déroulage
DWARF et du build Debug ; aucune addition de ces pourcentages ni transposition
à la Release, aux réparations LPA* ou au multi-agent. Les validations physiques
pendant la recherche occupent une grande part observable du travail ; ne pas
optimiser le seul petit assemblage final sans mesure.
[Preuves et limites : 318 129 octets](evidence/path-preparation.zip) ;
le profil ne modifie aucun budget runtime.

**Suite.** Construire les adaptateurs natifs révisables pour les graphes
canoniques Ground/Volume, leurs owners et changements complets. Monde modifié
et remesh ne sont pas la même opération : sans correspondance sémantique,
restart explicite. Puis qualifier la réparation jusqu'au corps réellement
appliqué/observé, sans changer de propriétaire de mouvement en cours d'action.
T15 et le backlog incrémental restent ouverts.

<a id="movement-graph"></a>
## Graphes physiques natifs Ground/Volume — T15

**Contrat réalisé.** MovementSearchGraph adapte les propositions des providers
natifs au contrat RevisableSearchGraph approuvé. La présence et les propositions
entrantes sont des capacités optionnelles de MovementSource : leur défaut
renvoie unsupported, sans casser les sources statiques avancées ou inventer
une absence. Ground et Volume les implémentent réellement. Les propositions
entrantes gardent from/target/action, modèle et requête **originaux**. La
validation de MovementSearchSpace est commune aux deux sens ; aucun saut/dash
inverse synthétisé. Le préparateur physique commun accepte leurs descriptions,
sans recopier l'assemblage ou ajouter un second contrôleur.

La vue possède source et monde avec shared_ptr, capture leurs révisions et
refuse leur mutation en place ; elle n'a aucun état de recherche ni cache
d'arêtes. Contrôle de la vue : 120 octets sur ces compilateurs, hors contrôle
shared_ptr, source, monde, allocateurs et sessions. Le choix de stockage du
contrôle appartient à l'appelant ; le constructeur n'alloue pas de workspace.
Des entrées invalides n'appellent même pas les métadonnées de la source.
L'amont, géométrie/sampler empruntés par une source et programmes hôtes ont
toujours leurs vies explicites : shared_ptr ne possède pas automatiquement
les objets référencés par un pointeur interne. Ce point reste à encapsuler
dans la composition haut niveau, sans faire passer le partage pour une copie.

**Identités et changements.** Entre versions du monde, la **même** source
canonique conserve géométrie, ancrages, états complets, choix/durées/variantes et
IDs d'actions. Seules leurs validités physiques sous la nouvelle vue changent.
Le publisher fournit domaine/révisions et delta complet ; le constructeur ne
prouve pas qu'un domaine numérique fourni avec une source différente est vrai.
Remesh ou changement de signification des états/actions impose nouveau domaine
et restart explicite. Aucun matching toléré d'anciens indices/ordinaux.
Les essais transmettent tous les IDs comme delta conservateur complet ; cela
ne qualifie pas encore un producteur générique de deltas locaux par géométrie.

Présence représente un état canonique, pas un certificat d'occupation libre
du corps. Les arêtes sont préparées/validées physiquement. Le h=0 est délibéré
pour des coûts hôtes non négatifs sans minorant coût/distance imposé. Les
révisions composite de requête, de graphe, de monde et de source restent
distinctes. Annulation/erreur d'une query ne réinitialise aucun budget du monde.

**Énumération et coûts.** Ground partage un seul énumérateur de paires pour les
deux sens : N états, C options, O(N*C) au pire et O(1) scratch propre, source
retenue O(N+C). Volume réutilise le kernel de faces ; les ancrages restent
dirigés (aucun prédécesseur du départ, aucun successeur du but). Les IDs opaques
sont résolus par le provider : ni interprétation de statistiques en plage d'IDs,
ni conversion d'une erreur en absence. Branches/feuilles bloquées connues peuvent
être absentes ; inconnu/mixte/refus restent missingData/unsupported/refus.

Pour Volume, P prédécesseurs géométriques, V variantes, K voisins sortants,
C options, profondeur D : la version initiale réénumère chaque prédécesseur
physique dans son sens original, conservant exactement ordinaux et plafonds.
Coût = somme sur P*V des énumérations O(K*V*(D+C)), faces et tris en plus ;
scratch O(P+K+D), pas de matrice inverse retenue ou parcours de toutes les cellules.
Les coûts des callbacks/physique/sinks/allocateurs s'ajoutent. La vue elle-même
ajoute O(1) contrôle par appel ; cela ne rend pas l'opération de graphe O(1).
Ces limites sont commentées sur place et ne sont pas présentées comme optimales.

**Fondements et alternatives.** S66/S67/S75 pour incidence dirigée, changements
et recherches ; S03/S18/S74 pour physique et propriété ; S78 complète le choix
d'une capacité entrante distincte. S75/S78 sont un même projet, compté une seule
fois. La complexité O(1) du concept Boost ne s'applique pas à notre énumérateur
implicite. Sources primaires relues ; pas de bibliothèque importée. Alternatives :
matérialiser un index inverse/les coûts par agent ou reconstruire une source à
chaque obstacle. Leurs coûts/vies et la perte des identités ont motivé le partage
d'une source fixe ; ces références ne prouvent ni notre code ni ses performances.

**Cinq catégories qualifiées.** Ground : sept états et 84 propositions,
comparaison exhaustive entrants/sortants, requêtes/modèles/durées/actions
reproduits. Volume : 74 états, 1 352 propositions, feuilles de tailles différentes,
deux variantes/durées, IDs remappés opaques et ordre de visite variable. Ressources :
964 préfixes de travail entrant après préparation explicite des preuves d'ancrage,
ordre fixe pour comparaison, refus d'allocation, arrêt au premier false et aucun
stockage inverse retenu. Validité : monde périmé, réentrance, entrées invalides,
source statique unsupported, résolution opaque refusée et propriétaires partagés.

Réparation : les deux providers suivent found → noPath → found dans une session
LPA* sous grants explicites ; chaque épisode est comparé à un Dijkstra frais.
Le chemin réparé passe par le préparateur commun, puis par MovementExecution
et ForceHost. Les forces sont réellement appliquées dans l'hôte de test et
l'arrivée observée, sans téléportation : 16 pas physiques Ground, 64 Volume.
Épisode final complet (prévalidation/réparation/copie/préparation/autorité) :
1 485 crédits Ground et 3 192 567 Volume. Pas un budget CPU ou un chiffre par
agent universel ; le Volume démontre encore un coût élevé d'accès entrant.
Les deux sources sont natives ; aucun graphe de fixture ne remplace leur génération.

Quinze CTests passent par OS : cinq catégories nouvelles, neuf régressions
directes et package. Cinq catégories ASan/UBSan Linux et deux consommateurs
installés passent. La garde finale du constructeur invalide rejoue seulement
validity sur les deux OS/instrumenté, puis les consommateurs. Arbres et SDK
réutilisés, aucune campagne Studio ou composants inchangés. La géométrie et
la physique de test ne qualifient pas Minecraft ou toutes les situations.

**FlameGraph du raccord.** Trois runs natifs Debug plus une capture cpu-clock:u
199 Hz, DWARF 4 096 ; mêmes sorties, médiane 2,148 s. La mesure inclut fixtures,
génération, trois épisodes, Dijkstra frais par épisode, préparation et application
physique des deux domaines : ce n'est pas le temps du seul LPA*. Brut temporaire
1 876 360 octets sous plafond 8 Mio, supprimé après export ; un jeu de sorties
borné, SVG/aperçu vérifiés et outils épinglés réutilisés. Pas de gain revendiqué.
Les piles contenant Source::incoming pèsent 83,18 %, Source::neighbors 51,17 %,
prepareMovement 20,79 %. Poids inclusifs recouvrants, sensibles au déroulage et
aux noms de templates ; ne pas les additionner. Cela motive l'examen de la
réénumération des variantes, sans cache de monde ou correction par fixture.
[Preuves bornées : 408 670 octets](evidence/movement-graph.zip).

**Suite et limites.** Optimiser génériquement cet accès entrant avec les preuves
comparables avant/après, puis raccorder la session au builder/produit haut niveau
avec les propriétaires des inputs empruntés. Changements en cours d'action,
arrêt observé avant remplacement, deltas locaux, remesh et nouveaux ancrages
gardent leurs contrats/qualifications. Ce test répare avant engagement, il ne
change pas magiquement le départ fixe de LPA*. D* Lite/D* et le multi-agent
restent ouverts ; aucune option publique fictive n'est ajoutée à NavigationBuilder.

<a id="volume-incoming-variants"></a>
## Réutilisation des options entre variantes de départ Volume — T15

**Problème mesuré et décision.** La flamme native précédente révélait un
accès entrant coûteux : le voisinage et toutes les options étaient réénumérés
pour chaque variante d'un même prédécesseur géométrique. La source fixe donne
à ces variantes la même position ; seules vitesse et hostState diffèrent.
L'ordre des voisins/variantes de destination/choix et les filtres de distance
ne dépendent pas de ces deux champs de départ. On peut donc générer une fois
ces options, puis restituer les variantes de départ pour les seules propositions
visant la cible. Aucun candidat physique ni résultat de validation n'est partagé.

**Invariant et garanties.** Le slot d'une option est identique entre variantes
de départ. L'action demeure `from*maximumProposalsPerState+slot`, avec le même
from/target, modèle, durée, corps et états canoniques complets. Une cellule
reprend la position/support de sa variante 0, et vitesse/hostState de la table
pour chaque autre variante. L'ancrage conserve son unique requête exacte.
Les révisions du modèle sont vérifiées après chaque publication ; un changement
arrête la source avant la variante suivante. Le premier false arrête l'appel.
La limite de propositions est toujours vérifiée par l'énumérateur original,
y compris sur les options qui ne ciblent pas l'état demandé. L'ordre entrant
peut changer (il n'était pas garanti) ; LPA* trie déjà les arcs par identité.

Pour P prédécesseurs, Gᵢ coût de génération sortante d'une variante canonique,
V variantes et I sorties entrantes réelles : temps propre `O(Σ Gᵢ + I)` au lieu
de `O(Σ V*Gᵢ)`, génération seulement. Gᵢ conserve ses parcours de faces,
profondeur, variantes de destination, tris et choix. Scratch `O(P+K+D)`, config
retenue `O(V+C)` inchangés ; une copie de proposition locale `O(1)` sur la pile.
Coûts des callbacks/physique/allocateurs exclus de ces coûts propres, sans
promesse de mémoire totale constante. Aucun cache de cellules/arêtes, nouvel
index inverse, relance ou augmentation de grant. Les commentaires locaux
expliquent hypothèses, travail et mémoire.

Alternatives : garder un cache de voisinages/d'arêtes avec résidence et
invalidations, ou diminuer les variantes déclarées. La première demanderait des
quotas supplémentaires ; la seconde changerait les possibilités de l'utilisateur.
Fondements relus : S18 Per.6 pour mesurer les performances, S78 pour incidence
entrante/coût de stockage, S03 pour la validation physique propre à l'hôte.
Trois travaux distincts ; aucun ne prouve cet invariant RGN à notre place.

**Qualification et comparaison.** L'oracle est enrichi **avant** la modification
native : variantes 1/2/4, vitesses et hostState distincts, horizons 0/2/100,
feuilles inégales, IDs opaques et visites variables. Les propositions entrantes
sont comparées exhaustivement aux sorties et à leurs descriptions originales.
Les quatre configurations gardent respectivement 1 352/1 352/600/9 504
propositions, avec les mêmes IDs, requêtes, modèles et durées. V=1 conserve
également ses 277 459 crédits dans cet oracle. Le test du modèle modifié
pendant l'émission confirme stale avant la variante suivante.

Sept CTests passent par OS (trois graphes, trois régressions Volume, package),
trois catégories ASan/UBSan Linux, deux consommateurs installés et cinq
contrôles structurels. Pas de campagne des composants inchangés. Arbres/SDK
existants réutilisés. Les refus de travail/allocation, arrêt sur false et
révisions restent vérifiés ; aucune assertion de sûreté supprimée.

| Même parcours de réparation natif | Avant | Après |
| --- | ---: | ---: |
| Crédits de l'épisode final Volume, préparation/exécution incluses | 3 192 567 | 1 980 109 |
| Pic PMR demandé du parcours Volume | 31 108 octets | 31 108 octets |
| Crédits / pas physiques du contrôle Ground | 1 485 / 16 | 1 485 / 16 |
| Coût / pas physiques Volume | 8 / 64 | 8 / 64 |
| Médiane native Debug du scénario complet | 2,145 s | 1,550 s |

La comparaison vérifie aussi tous les états/actions/coûts de préfixe du chemin
et le même pic PMR Ground (39 918 octets). Réduction de crédits Volume 37,98 %,
temps médian observé du scénario complet −27,75 %. Le contrôle du graphe reste
120 octets. Ni RSS total, pile, métadonnées d'allocateur ni mémoire de l'hôte
ne sont confondus avec les octets PMR suivis. Les crédits de l'oracle complet
incluent également describe() : leur diminution n'est pas la même métrique que
celle de l'épisode de réparation.

**Protocole de performance.** Même source de fixture compilée, entrées, GCC 13.3,
flags Debug et outils épinglés ; trois runs natifs non instrumentés par phase,
puis une capture cpu-clock:u 199 Hz/DWARF 4 096 pour chacune. Un seul fichier
runtime change, volume_source.cpp. Le test supplémentaire de refus de modèle
est dans un autre exécutable, pas dans le benchmark. Le comparateur vérifie
ces empreintes, les sorties exactes hors compteurs de travail, les coûts,
chemins et pics. Les timings incluent fixtures, trois épisodes, Dijkstra frais,
préparation et application physique : pas le seul LPA*, pas une preuve statistique
ou une garantie Release/multi-agent. Les flammes montrent des poids inclusifs,
pas des pourcentages de gain à additionner.

Deux jeux de sorties possédés, brut temporaire plafonné à 8 Mio puis supprimé
(1 928 496 / 1 294 148 octets). Aucun SDK/binaire copié. Aperçus/SVG et mesures
avant/après conservés dans les [preuves bornées : 786 373 octets](evidence/volume-incoming.zip).

**Suite.** Revenir au raccord haut niveau de la session, à ses inputs et à
l'autorité physique existante. La suppression d'une redondance mesurée ne ferme
ni T15, ni remesh/deltas locaux/mouvements de départ, D* Lite/D* ou multi-agent.

<a id="snapshot-authority"></a>

### T15 — Frontières entre snapshots de planning et autorité observée

**Contexte.** La session de graphe possède une vue stable ; l'autorité physique
doit rester confrontée au monde et à l'observation actuels. Avant de sélectionner
le nouveau propriétaire public de leur composition, cinq scénarios caractérisent
les APIs existantes : vrai LPA*, préparation commune et MovementExecution avec
l'hôte appliquant des forces. Aucun nouveau contrat public, mécanisme de snapshot
ou contrôleur n'est implémenté par cette unité.

| Catégorie native | Fait vérifié |
| --- | --- |
| snapshot-admission | Un résultat V1 reste un fait dans son snapshot ; le monde courant V2 ou l'observation hôte V2 refuse son begin. Même en lui donnant le monde gelé V1, une observation actuelle véridique ne devient pas une admission V1. Aucun effet appliqué. |
| snapshot-interruption | Changement de révision pendant un mouvement réellement appliqué : l'autorité reste possédée, demande d'interruption puis freinage physique, vitesse nulle et libération observées. Aucun crédit de planning consommé par l'arrêt et aucun grant d'exécution augmenté. |
| snapshot-receipts | Après effets d'une commande mais avant réception : réparation du planning vers noPath, puis annulation, sans rejouer/effacer la commande. Le résultat inconnu doit encore être réconcilié ; son reçu effectif résout l'autorité malgré le monde devenu périmé. L'ancien grant de navigation est ensuite délibérément épuisé : arrêt observé sous le grant physique hôte distinct, sans nouveau crédit de navigation. |
| snapshot-isolation | Deux sessions partagent exactement la vue V1. La première répare vers V2 bloqué et son corps s'arrête ; l'autre garde son résultat V1 et son grant intact. Ce résultat ancien n'est pas présenté comme valide dans V2. |
| snapshot-lifetime | Une référence aliasée d'une racine possédée conserve monde, grants et PMR après retrait du handle appelant. Le graphe de recherche est détruit avant exécution ; la séquence reste utilisable, puis tout payload suivi et la racine sont libérés sans cycle. |

**Sources et alternatives.** S18/S73/S74 justifient les propriétaires explicites,
les emprunts et les vies de ressource ; S01/S03/S55 distinguent planning, validité
hôte et progression/interruption. Les sections WG21 comptent une fois ; ROS aussi.
Le test d'alias possède réellement toute la racine : il ne déduit pas cette
propriété d'un shared_ptr arbitraire. Préparer/exécuter dans le snapshot gelé
sans observation courante, renouveler le grant avec le planning ou annoncer un
arrêt dès acceptation de l'interruption sont les alternatives explicitement
exclues. Les sources ne prouvent pas automatiquement les assertions RGN.

**Qualification et limites.** Cinq CTests passent par OS Windows/Linux ; les cinq
mêmes catégories passent avec ASan/UBSan Linux. Le contrôle foundation passe.
La géométrie V2 bloquée du snapshot et du monde physique est identique dans les
cas de réparation ; le corps freine avant l'obstacle. Le cas de simple changement
de révision utilise un obstacle lointain. Graphe de test à trois états et hôte
analytique : pas une nouvelle qualification des générateurs Ground/Volume, de
Minecraft, de la navigation complète en mouvement ou d'une coordination entre
deux corps. Le planning LPA* garde ses ancrages fixes.

Seuls test/CMake d'enregistrement et documentation changent. Arbres configurés
et objets instrumentés partagés réutilisés ; aucune réinstallation/copie de SDK,
campagne générale ou nouvelle mesure de performance. Le protocole et les sorties
sont conservés dans [snapshot-authority.zip](evidence/snapshot-authority.zip),
sans binaire ni cache. Le raccord haut niveau proposé dans objectif.md reste
en revue ; ces tests ne valent pas approbation de P09–P12 et T15 reste ouverte.

<a id="informed-rounding"></a>

### T15 — Terminaison LPA* avec heuristique et additions arrondies

**Historique remplacé par [le domaine additif](#additive-cost).** La garde O(Q)
décrite dans cette preuve a été supprimée ; ce n'est plus le contrat courant.

**Défaut reproduit avant correction.** Graphe à cinq états : chaîne de coûts
0,5 / 0,5 / 2^-53 / 2^-53, et arête directe de coût nextafter(1,2). Bornes des
cinq états : 0 / (0,5 + 2^-52) / 2^-52 / 2^-53 / 0. Ces bornes sont réellement
cohérentes et admissibles, pas seulement acceptées par un contrôle arrondi.
Les deux chemins ont le même coût réel exact, mais l'addition double en avant
donne 1 sur la chaîne, nextafter(1,2) sur l'arête directe. L'ancienne terminaison
LPA* publiait cette dernière trop tôt. Ce n'est pas le témoin déjà connu sur le
minimum de transitions parmi des totaux arrondis égaux : ici le coût scalaire
publié est effectivement supérieur à celui calculé pour une autre route.

**Correction dans la stratégie existante.** Garder l'estimation fournie pour
l'ordre du tas et ses contrôles de validité. Avant une terminaison candidate,
vérifier aussi qu'aucun record incohérent de la frontière ne possède un label
de préfixe min(g,rhs) inférieur à celui du but. Sinon continuer le travail sous
le même grant ; pas de found prématuré, de budget augmenté ou de résultat partiel.
Une borne de suffixe en arithmétique réelle ne suffit pas à certifier le total
arrondi d'une succession d'additions. Le contrôle des parents/chaîne reste requis.

Pour Q entrées, le contrôle coûte O(Q) lectures chargées, O(1) scratch et un
drapeau de contrôle par session, sans nouveau tas/index ou cache de graphe.
Il s'applique seulement à une terminaison candidate ayant enregistré une borne
non nulle. Les sessions entièrement h=0 disposent déjà de cet ordre par préfixe
et n'ajoutent aucun scan. Sources/callbacks/allocateurs restent des coûts distincts.
Ce choix est conservateur : sous ce contrat de coût arrondi, la garde peut
imposer l'exploration de toute la boule de coûts de Dijkstra. Le gain d'élagage
de l'heuristique n'est donc pas garanti ; aucun gain CPU n'est revendiqué.
Pour F terminaisons candidates, les scans coûtent O(somme des Q_i), au plus
O(F×N) pour N records ; ce n'est pas un contrôle O(1) global. Un second tas
augmenterait la mémoire et les opérations, sans rétablir cet élagage à lui seul.
Calculer des sommes réelles exactes
changerait les coûts publiés ; exiger une borne dépendant du préfixe demanderait
un nouveau contrat public. Aucun de ces choix n'est introduit implicitement.

**Fondements et limite de raisonnement.** S66 expose la terminaison et ses
hypothèses, S75 le contrat de relaxation/ordre, S77 les arrondis et la perte
d'associativité. Trois travaux distincts, pas une preuve de cette adaptation.
Pour des coûts non négatifs, une extension scalaire arrondie est monotone : un
préfixe supérieur ne donne pas ensuite un scalaire inférieur sous le même suffixe.
Le contrôle supplémentaire n'utilise plus le seul total g+h comme certificat ;
il ne rend pas le couple coût/transitions isotone sous arrondis. Le minimum
global de transitions parmi totaux finaux arrondis égaux reste non promis, et
la démonstration numérique générale de toute la session reste ouverte.

**Qualification ciblée.** Vingt-huit témoins à échelles binaires −1021/−500/−1/0/1/500/
1000 et chaînes de 2/4/8/16 petites arêtes. Avec quatre petites arêtes ou plus,
la surestimation g+h est stricte, indépendamment du départage de clé par nombre
de transitions. Puis 500 épisodes avec ajouts/retraits/coûts et bornes fixes, comparés au coût
scalaire Bellman-Ford frais et aux actions/prefixes réellement copiés. Les coûts
du corpus respectent les différences de potentiels exactes des bornes, sans
epsilon ou arrondi qui masquerait une incohérence. Les 2 080 épisodes entiers et
528 flottants h=0 restent présents. Chaque préfixe des 233 crédits du témoin
informé et chaque refus d'allocation sont testés, ainsi que grant exact, quotas
retenus exacts/une unité manquante et isolation entre sessions h=0/informée.
Environnement de qualification : double binary64, arrondi au plus proche.

Huit CTests passent par OS, cinq catégories ASan/UBSan Linux, consommateurs
installés Windows/Linux et foundation. Le témoin informé retient un pic de
1 848 octets, scratch 200 octets, contrôle 496 octets sur ces compilateurs.
Le contrôle h=0 initial reste à 84 crédits / 976 octets retenus / 80 scratch /
496 contrôle. Les parcours physiques Ground/Volume h=0 gardent exactement les
mêmes états/actions/coûts/crédits/pas et pics PMR avant/après : respectivement
1 485 / 1 980 109 crédits et 39 918 / 31 108 octets de pic. Ce n'est ni du RSS,
ni une garantie de performances ou de mémoire universelle.

La [preuve bornée](evidence/informed-rounding.zip) conserve l'échec natif
initial reproductible, le comparateur h=0, les commandes, empreintes et sorties,
sans SDK/binaire/cache copié ni nouvelle capture FlameGraph. Ce correctif privé
ne sélectionne pas P09–P12 ; T15 et le raccord haut niveau restent ouverts.

<a id="static-rounding"></a>

### T15 — Même critère scalaire pour la terminaison A* statique

**Historique remplacé par [le domaine additif](#additive-cost).** Le candidat
provisoire et son scan décrits ici sont supprimés du noyau courant.

**Défaut vérifié.** Le témoin de sept états, avec quatre petites arêtes de
2^-53 après un préfixe 1, donne initialement nextafter(1,2) dans A* et 1 dans
Dijkstra. La borne fournie est réellement cohérente/admissible ; sa somme
g+h ne certifie pas la succession d'additions arrondies du chemin. Le critère
qualifié est ici le coût double publié, accumulé en avant comme dans la
séquence de mouvements. Il se distingue de la somme réelle exacte des poids :
aucune optimalité sur cette dernière n'est déduite du résultat scalaire.

**Réalisation.** Le noyau BestFirst reste commun à A*/Dijkstra. Un but extrait
avec une borne non nulle enregistrée devient candidat ; sa copie/publication
reste indisponible tant qu'une entrée courante de préfixe moins coûteux subsiste.
Les entrées périmées du tas lazy ne sont pas des préfixes à traiter. Un autre
but peut remplacer le candidat, ou le même but recevoir un meilleur coût.
Frontière vide avec candidat = contrôle du chemin puis found, sans consulter
la complétude globale pour noPath. Échec, révision périmée ou annulation ne
restaurent pas l'ancien candidat. Réouvertures et contrôles numériques restent
présents ; priorité/FIFO ne deviennent pas un objectif global sur tous les buts.

L'ID de but déjà possédé est réutilisé avec deux drapeaux, sans second tas,
recherche ou cache de monde. Pour Q entrées et N records : scan attendu O(Q),
pire O(Q×N) avec hachage, O(1) stockage supplémentaire ; F contrôles cumulent
ces coûts. Les appels de metadata/hôtes ont leur propre coût. La garde peut
imposer toute la boule de coûts de Dijkstra et donc plus d'états/octets retenus
sous les mêmes plafonds explicites. Aucun grant/cap n'est augmenté. Dijkstra
et A* entièrement h=0 gardent leur terminaison directe, sans scan supplémentaire.

**Fondements et alternatives.** S40 pour recherche/but/borne/réouverture, S75
pour distances/relaxation/stockage, S77 pour arrondis : trois travaux distincts,
sans preuve automatique de cette adaptation. Même compromis que la garde LPA* :
un second tas par g consommerait plus de mémoire sans rétablir à lui seul
l'élagage par h ; des sommes exactes ou une borne dépendant du préfixe changent
le critère ou le contrat public. Aucun epsilon, fallback de stratégie ou réglage
comportemental n'est ajouté. L'admissibilité demandée à la source n'est pas
silencieusement supprimée, même si ce contrôle est plus conservateur.

**Cinq catégories ciblées, pour chaque stratégie.** Chemins (28 témoins sur
sept échelles et 112 requêtes supplémentaires d'oracle scalaire, avec cycles,
buts multiples et permutation des voisins, plus les 32 graphes entiers initiaux) ;
identités (candidat invisible, but de remplacement, entrée périmée, frontière
vide) ; ressources (chaque préfixe de travail et refus d'allocation, grant exact,
octets exacts/une unité manquante) ; invalidation (annulation/révision/exception
pendant la phase candidate) ; composition existante (registre, ressource,
durée de vie et sources substituables). Chaque chemin copié est vérifié par
ses actions et préfixes, pas uniquement par son coût final. Le corpus utilise
binary64 et l'arrondi au plus proche, pas tous les environnements numériques.

Treize CTests passent par OS, dix catégories ASan/UBSan Linux et les deux
consommateurs installés. Le filtre est contrôlé par une sélection à blanc de
treize noms ; les cinq tests search-change sont exclus du scope final.
Le témoin A* demande 49 crédits / 12 allocations / 696 octets de pic, Dijkstra
43 crédits avec le même pic. Le contrôle privé reste 392 octets sur les deux
compilateurs. Le contrôle h=0 précédent reste identique pour les deux stratégies :
16 crédits / 6 allocations / pic 368 octets. Ces tailles excluent le monde hôte,
la pile et les métadonnées d'allocateur, et ne sont pas des limites universelles.

Les parcours natifs Ground/Volume utilisent h=0. Leurs compteurs avant/après
sont identiques : 39 854 / 109 470 crédits de navigation, 373 / 802 de physique
et 36 / 184 pas, pour chacune des stratégies. Les assertions d'arrivée et
d'interruption restent présentes ; cette comparaison n'enregistre pas toute
la trajectoire point par point. Les [preuves bornées](evidence/static-rounding.zip)
conservent échec initial, contrôle Dijkstra, comparaisons, empreintes et commandes.
Arbres/SDK réutilisés, aucun cache/binaire copié, campagne Studio ou gain CPU
revendiqué. Ce correctif ne ferme pas la démonstration numérique générale de
toutes les recherches, ni T15 ou l'implémentation du raccord haut niveau P09–P12.

<a id="incremental-configuration"></a>

## Ressources incrémentales dans la configuration commune — première unité P12

**Contexte.** Le 5 novembre, l'utilisateur approuve P09–P12 et retient la session
conservant planning et autorité existante. Avant ce raccord, les cinq limites du
solveur incrémental étaient seulement des arguments du registre bas niveau.
Cette unité donne aux deux limites supplémentaires leur place dans le résolveur
existant, sans créer de configurateur ou dupliquer les trois SearchLimits.

**Contrat réalisé.** NavigationIncrementalResources contient maximumScratchBytes
(octets temporaires du solveur) et maximumChangedStates (nombre d'états modifiés
distincts). NavigationSettings et NavigationOverrides portent la section
optionnelle incremental. Les trois limites communes états/file/octets restent
SearchLimits ; leur mapping au solveur appartient au prochain raccord buildSession.

- Aucune couche ne fournit la section : values().incremental et son origine sont
  absentes ; aucune configuration ou provenance synthétique. Les plans statiques
  restent utilisables. Le futur build incrémental devra refuser cette absence.
- Un override absent hérite ; un override présent remplace les deux champs
  atomiquement. Zéro est un quota zéro explicite. Aucun réglage automatique,
  addition de plafonds, conversion ou allocation proportionnelle aux limites.
- La permission incremental est distincte, refusée si elle n'est pas explicitement
  accordée. Les anciens agrégats de six permissions ne l'autorisent pas. Une
  requête interdite est refusée, même égale ou nulle ; une base peut restreindre
  mais jamais élargir la permission. Aucun résultat partiel en cas de refus.
- L'origine indique common/profile/request uniquement si la section existe.
  Révisions et valeurs sont possédées dans le même snapshot. Les tables de
  mouvements restent partagées : modifier ces deux ressources ne les reconstruit
  pas. Les requêtes résolues ne deviennent pas des bases d'autorité.

**Choix et limites.** Même remplacement de section que les réglages existants,
plutôt que cinq quotas dupliqués, sentinelle zéro = défaut ou réglages hors profils.
Pas d'override de suppression : nullopt signifie déjà héritage. Retirer une section
n'est pas une sélection de stratégie. Tous les size_t sont admis comme valeurs de
quota ; le service conserve ses propres refus de travail, mémoire et capacité.
La résolution seule n'alloue ni workspace ni monde et n'exécute aucun solveur.
Coût supplémentaire O(1) en temps/stockage, aucune allocation dynamique propre à
la section ; résolution globale O(K) pour K caractères de clé, hors mouvements.

Trois fondements indépendants relus : S18 I.4/I.5 pour les contrats typés et
préconditions, S70 pour validation atomique et cycle de vie, S79 pour distinguer
présence et valeur zéro. Aucun format, merge, framework ou dépendance ROS/Protobuf
importé. Ces sources motivent le choix ; les tests ci-dessous qualifient RGN.

**Qualification.** Trois catégories nouvelles : résolution (absence, héritage,
remplacement complet, zéros et limites size_t), permissions (indépendance, refus
même égal, restriction, escalade et atomicité), snapshots (entrées retirées,
requêtes parallèles, provenance et configuration copiée par un plan statique).
Régressions directes configuration/sélection statiques, profils résolution/vies/
intégration et package : neuf CTests par OS ; sept catégories ASan/UBSan Linux ;
deux consommateurs des SDK installés existants. Le consommateur vérifie la nouvelle
section puis prépare un vrai trajet statique malgré ses quotas incrémentaux zéro.
La variante profils vérifie le partage inchangé des mouvements avec ressource
PMR refusant toute allocation. [Preuve bornée](evidence/incremental-config.zip),
commandes et empreintes conservées ; cinq contrôles documentaires passent.

**Suite de cette première unité.** Elle ne qualifie ni le refus du service sans
section, ni sa réparation/exécution, ni D* Lite/D*. Le raccord réalisé ensuite
est décrit ci-dessous avec sa propre preuve.
Aucun gain CPU ou mémoire mesuré annoncé ; pas de campagne Studio, providers ou
physique inchangés, pas de nouveau profil FlameGraph pour une résolution de valeurs.

<a id="navigation-session"></a>

## NavigationSession dans le builder commun — raccord P09–P12

**Contexte et décisions.** Accord utilisateur explicite du 5 novembre : conserver
planning et unique autorité existante dans la session. LPA* et les graphes
physiques existaient, mais leur montage demandait au consommateur de gérer les
générateurs, owners, copies de chemin et préparation. NavigationBuilder offre
maintenant buildSession et la surcharge search(IncrementalSearchRegistry).
Ce raccord compose les services existants ; il ne réimplémente ni solveur,
génération Ground/Volume, préparation ou contrôle physique.

Trois groupes de fondements relus et appliqués, avec leurs limites :

- S18/S73/S74 pour propriétaires et durées de vie. Utiliser des shared_ptr quand
  le partage est réel ; leur groupe propriétaire n'atteste pas la propriété des
  pointeurs transitoires d'un programme hôte ou d'une PMR. L'arène de Protobuf
  motive la durée de vie, sans fournir de quota ou devenir une dépendance.
- S01/S03/S55 pour distinguer planning, validité physique et autorité. Une demande
  d'annulation n'est pas un arrêt observé. ROS ne prouve ni freinage ni libération
  d'un corps, OMPL ne fournit pas la physique de l'hôte, Reynolds ne garantit pas
  la faisabilité d'un mouvement arbitraire.
- S66/S03/S18 pour graphes stables, préparation et composition, avec comparaison
  statique S75. Les limites de coûts nuls/arrondis déjà documentées restent celles
  de RGN ; les articles ne certifient pas notre adaptation. Aucune source ne
  transforme cette tranche en coordination multi-agent ou D* Lite.

Alternatives écartées : transfert extérieur de l'autorité (accord utilisateur),
clone polymorphe implicite de monde (impossible en général), contrôleur par
phase, cache de graphes inverses ou copies de générations lors de chaque update.
Les générateurs copient une fois variantes/options/durées, partagent les modèles
et gardent une seule source canonique par session entre les épisodes.

**Entrées et ownership.** body prend le monde courant possédé ; planning prend
le snapshot de planning possédé. ground prend mesh/sampler possédés, volume son
provider possédé ; source peut prendre une source avancée possédée avec ses
ancrages. Une source avancée reste exclusive des choix/profils de mouvements,
même vides : aucun profil ne peut silencieusement être ignoré. Les overloads
empruntés des plans statiques gardent leur contrat. Les overloads possédés pincent
les inputs pendant le plan, mais son exécuteur transféré emprunte encore monde,
PMR et grant ; conserver leur root séparément ou le plan jusqu'à la fin.

La source générée d'une session est un alias standard d'un propriétaire contenant
mesh/sampler ou Volume et la source ; cette dernière est détruite avant ses
dépendances. Même un solveur enregistré qui retient une vue garde ces inputs.
Un pointeur non nul sans groupe propriétaire est refusé. Les aliases et callbacks
hôtes doivent néanmoins respecter leurs contrats transitifs. Le builder et le
registre peuvent disparaître après build ; pas l'amont PMR ni les programmes
empruntés. Les setters refusent une mutation réentrante pendant la composition,
sans libérer les inputs ou changer le registre depuis un callback.

**Révisions et résultats.** buildSession reçoit NavigationSessionRevisions :
source canonique, graphe et requête composite, sans hash ni remapping implicite.
La configuration copiée détermine la stratégie réellement enregistrée et les cinq
limites ; section incrémentale absente = invalidSettings avant génération.
SearchLimits fournit états/file/octets retenus ; incremental fournit scratch et
états modifiés. Aucun défaut, conversion, fallback ou accroissement de grant.

advance délègue une tranche au solveur. found utilise exactement path_preparation
dans le monde courant, de même révision que le snapshot vérifié ; les phases,
états complets, actions et chaque préfixe de coût sont revalidés. ready signifie
proposition préparée, sans effets physiques. noPath reste distinct d'un refus
ou d'une erreur. copyPath copie les labels sous le grant courant pour inspection
et coordination future ; prepared expose une proposition immuable empruntée
jusqu'à la prochaine mutation/admission. Ces données sont estampillées, pas une
garantie de validité future. Les rapports planning et exécution restent séparés.

update reçoit un nouveau snapshot, le lot COMPLET et la révision de requête avec
son grant explicite. Seuls le monde de planning et les données du solveur évoluent :
ancrages, source, profil, mesh/sampler/Volume et politique de génération restent
fixes. IDs natifs : Ground utilise son répertoire borné, Volume ses identités de
cellules/variantes documentées ; le publisher doit fournir tous les incidents
changés, y compris les endpoints supprimés. RGN ne peut détecter les omissions
génériques. Un remesh ou changement de domaine requiert un nouveau build explicite.
Une vue partagée avec un hôte déjà muté reste stale ; posséder un objet ne permet
pas de reconstruire sa version perdue. Pas de révision ancienne artificiellement
déclarée courante, de restart silencieux ou de copie de monde par agent.

**Commit et grants.** NavigationSessionUpdate distingue la disposition du solveur
et committed/accepted : une annulation ou faute réentrante après adoption de V2
ne signifie jamais rollback vers V1. Les métadonnées et le grant sont adoptés avant
de libérer les anciens owners. Ce choix évite de déduire une durée de vie d'un seul
statut terminal. Alternatives : retenir toutes les versions ou prétendre annuler
le commit après destruction ; elles masqueraient la propriété réelle. S18/S70/S73
étayent les limites d'atomicité et de ressources, pas une transaction physique.
Un refus préflight conserve les anciennes données sans leur promettre une validité
dans le monde réel modifié. Un refus de préparation peut encore être suivi d'une
réparation explicite si le solveur reste found/noPath. Ni budget remboursé ni retry.

**Autorité.** admit exige un résultat préparé courant et reçoit identité/grant
d'exécution explicites. Il conserve au plus une MovementExecution en place.
pending, propose, acknowledge et requestInterruption délèguent à cet exécuteur.
L'hôte conserve ses requêtes et son grant de physique ; premier begin sur l'état
observé EXACT et admission atomique côté hôte. Une route réparée, même ready, ne
remplace pas une autorité non terminale, owned/unknown ou un reçu en attente.
L'identité immédiatement précédente ne peut pas être réutilisée ; l'hôte garantit
plus généralement l'unicité tant que des commandes/reçus peuvent rester vivants.

cancel annule seulement le planning, retire son workspace et libère son emprunt
du grant après retour de l'opération extérieure. Les reçus et interruptions
continuent d'être traités sous l'autorité et le grant d'exécution existants.
Un grant de planning peut alors être détruit sans retirer le mouvement actif.
Un cancel demandé dans un callback n'est pas encore achevé dans ce callback.
La destruction de la session n'applique aucun freinage : l'hôte doit la conserver
jusqu'à réconciliation et arrêt/libération observés. Un départ déplacé n'est pas
un nouvel état initial autorisé : LPA* garde ses ancrages fixes, et l'exécuteur
refuse un begin déviant. Aucun saut de pose ou alias D* Lite.

**Qualification ciblée.** [Preuve bornée](evidence/navigation-session.zip) :
dix-sept CTests par OS, dix catégories ASan/UBSan Linux et deux consommateurs
des SDK installés existants. Cinq catégories du nouveau raccord :

1. Natif : Ground/Volume réels, liaisons directes ET détours multi-phases imposés
   par obstacle, found → blocage/noPath → réouverture, copie du chemin et
   préparation inspectée, puis forces/reçus et arrivée observée.
2. Sélection : section requise, clé absente/statique/D* refusée sans alias,
   quotas commun/profil/requête, catalogue sélectionné ou désactivé explicitement
   sur Ground ET Volume, aucun choix parallèle et durées copiées au build.
3. Ownership : builders/configs/registres retirés, roots natifs/avancés libérés,
   alias vide refusé, plan statique possédé, deux sessions isolées, vieille vue
   mutable refusée et annulation depuis un destructeur après commit V2.
4. Autorité : reçu retardé/inconnu après effets, réparation indépendante,
   remplacement refusé même avec route ready, annulation sans effacer la commande,
   réconciliation et arrêt réel malgré ancien grant d'exécution épuisé ; admission
   périmée refusée puis réparation explicite, identité de remplacement distincte.
5. Ressources : grant exact/un crédit de moins, états/file/résidence/chemin/scratch
   zéro, limite d'états changés sans croissance, restart de domaine explicite,
   réentrance du planning/builder et chaque allocation PMR du lot refusée.

Le contrôle Volume initial utilise 977 crédits de planning, 57 allocations PMR
du raccord après construction du provider, 736 octets de workspace retenu du
solveur et 2 368 octets de contrôle Session sur les deux compilateurs testés.
Contrôle fixe, metadata d'allocateur, modèles, source et monde sont distincts ;
ce ne sont pas une limite universelle, un RSS total ou un gain de mémoire.
L'épisode de réouverture donne les compteurs suivants, copie publique du chemin
comprise pour le planning. Le sampler hôte place effectivement les états Ground
sur le plan de contact de son corps ; il ne prend pas le décalage de rasterisation
Recast pour une position physique. Ces chiffres n'incluent pas les deux épisodes
précédents ni le build Recast/Volume, et ne se comparent pas aux autres corpus.

| Cas natif | Planning | Exécution | Physique | Pas observés |
| --- | ---: | ---: | ---: | ---: |
| Ground direct | 7 109 | 99 | 54 | 16 |
| Volume direct | 385 | 99 | 54 | 16 |
| Ground détour | 7 408 | 325 | 210 | 48 |
| Volume détour | 402 418 | 1 003 | 630 | 144 |

**Profil de référence.** CLI opté, 16 répétitions contenant chacune deux paires
Ground/Volume (directe et détour multi-phase), soit 32 paires indépendantes.
Fixtures/providers, génération, trois épisodes, préparation, copie de chemin et
application physique incluses. Linux/GCC 13.3 Debug : trois runs natifs 4,1494 /
4,1837 / 4,2470 s, médiane 4,1837 s, mêmes sorties ; lancement WSL exclu. Cette
charge ne mesure ni un solveur isolé ni une Release. Capture cpu-clock 199 Hz,
972 samples, poids 4 884 421 500 ns. prepareMovement apparaît dans 28,50 % du poids
inclusif, les cadres MovementSearchGraph dans 70,37 %, Recast dans 0,82 % ; les
cadres se chevauchent, les piles tronquées/inconnues sont conservées. L'énumération
entrante/voisinage Volume ressort dans cette charge ; ce constat motive une mesure
ciblée future, sans justifier un cache par agent ou un gain universel. Aucune
absence de sample n'établit un coût nul.
SVG inspecté, piles/commandes/configuration conservées dans la preuve. Brut
4 239 780 octets sous plafond 8 Mio, fichiers du pilote limités à 16 Mio chacun ;
bruts temporaires possédés retirés après export. Pas de gain comparatif revendiqué.

**Limites.** Ancrages/sources fixes, epochs hôtes honnêtes et callbacks sérialisés.
Ces quatre parcours et les défauts injectés ne qualifient ni physique Minecraft,
Studio dynamique, remesh, départ mobile, D* Lite/D*, sûreté générale d'acteurs
inconnus ou coordination multi-agent. Les coûts suivent désormais le
[domaine additif commun](#additive-cost), avec ses limites explicites.
Les anciennes preuves numériques restent historiques.
La suite de T15 reste dans objectif.md ; aucune famille globale
du backlog n'est cochée par cette tranche.

<a id="additive-cost"></a>

## Coût additif commun — base de la recherche vers le but

**Contexte.** D* Lite calcule des distances depuis le but. L'ancien contrat
additionnait des doubles en sens départ→but en arrondissant à chaque arête.
Un témoin indépendant Python/Fraction montre que cette métrique ne permet pas
un label scalaire de suffixe indépendant du préfixe. Avec h = 2^-53, le suffixe
P = [h,h,h,h] coûte plus que Q = [2h] depuis zéro ; après un préfixe 1,
l'ancienne accumulation donne P = 1, inférieur à Q = 1+2^-52.
Une garde de terminaison supplémentaire ne corrige pas cette incompatibilité.

**Décision technique déléguée D08, distincte des exigences utilisateur.**
Sommer EXACTEMENT les valeurs binary64 finies non négatives fournies par les
arcs. Rapports et préfixes publics doubles arrondissent cette somme une fois,
au plus proche avec départage pair. La sélection utilise les valeurs exactes,
jamais l'égalité de leurs affichages arrondis. Un total exact supérieur au plus
grand double fini est numericRange, même si son affichage arrondi serait maximal.
Infini reste un état inaccessible distinct du maximum fini, sans saturation.

Cela remplace l'ancien objectif d'accumulation arrondie : certains chemins et
coûts publiés peuvent changer de quelques ULP. Les prix d'arcs ne changent pas.
L'exactitude porte sur LEURS valeurs binary64, pas sur une intention décimale,
les produits de tarification, l'intégration physique ou les requêtes hôtes.
Durées et chronologie gardent leur contrat. Une future coordination ne doit pas
déduire une égalité exacte de deux rapports doubles égaux. Aucun nouvel objet
public de coût exact ni garantie d'optimalité multi-agent n'est livré ici.

**Fondements et alternatives.** S77/Goldberg explique la non-associativité ;
S75/Boost.Graph explicite ordre, combinaison et identité du domaine de distance ;
S80/Neal étudie la somme exacte puis correctement arrondie ; S81/Shewchuk motive
l'adaptation du coût de précision. Ce sont des groupes indépendants, pas trois
pages d'un article. S08/S66 éclairent les recherches incrémentales et comptent
comme une seule famille. Références, portions lues et limites sont dans
[le catalogue](research/refoundation_sources.md). La page auteur S81 a été lue,
pas son PostScript inaccessible au lecteur ; aucune performance de ces travaux
n'est transposée à RGN, aucun code arithmétique externe n'est repris.

Long double ou Kahan réduiraient/déplaceraient l'erreur sans garantir cette
algèbre associative. Un quantum imposerait de nouvelles restrictions et un
réglage produit ; un accumulateur maximal par sommet gaspillerait la résidence.
Garder deux métriques selon le sens du solveur rendrait les résultats incohérents.
Le couple LPA* `(coût exact, transitions)` ajoute `(c,1)` strictement positif même
pour c nul ; l'ordre lexicographique est compatible avec l'addition, et `(h,0)`
est une borne admissible/cohérente quand h respecte le contrat scalaire exact.
Ce raisonnement RGN adapte les hypothèses positives du papier ; les sources ne
certifient pas le programme. Les égalités de doubles affichés ne sont pas des
égalités de ce couple.

**Un mécanisme privé commun.** support/binary_cost.h fournit uniquement
l'arithmétique, pas un nouvel algorithme de navigation. Coefficient entier impair
normalisé et exposant, coefficient 64 bits en place ; extension immutable partagée
par PMR seulement si nécessaire. Aucun lien vers un préfixe/ancêtre ou historique
retenu. Contrôles partagés ET chiffres de l'extension sont dans le quota du
propriétaire ; sa PMR doit survivre à toutes les copies. Les résultats publics
ne font pas échapper ces owners. Émissions nearest/even par encodage IEEE,
indépendantes du mode d'arrondi flottant actif ; pas de promesse sur toute la
physique hôte sous des modes non standards. Plateforme binary64 vérifiée au build.

Pour L mots alignés, addition/comparaison O(L), L≤33 pour ce domaine borné ;
cas compact O(1), arrondi O(1). Une addition utilise un tableau structurel de
33 mots, 264 octets sur la pile, séparés des pics de payload PMR. Les allocations
et callbacks restent des coûts supplémentaires. Vérifier un lien parent par
addition alignée en flux est O(L), O(1) mémoire, sans reconstruire d'owner étendu.
Le coût compact mesure 24 octets sur les deux compilateurs, contre 8 auparavant.
Ce choix évite un accumulateur maximal dans chaque label, sans promettre moins
de mémoire qu'un double. 4 096 ajouts de 0,05 restent compacts sans allocation ;
1+denorm_min requiert deux allocations, 200 octets demandés vivants, contrôles
compris. Ce ne sont pas des mesures RSS, métadonnées d'allocateur comprises.

A*, Dijkstra, LPA*, prix des séquences et path_preparation utilisent cette même
arithmétique. A* retrouve la terminaison normale sur extraction du but sous
heuristique admissible ; LPA* garde sa terminaison par clés cohérentes. Les scans
frontierBelow et l'état candidat provisoire imposés par l'ancienne métrique sont
supprimés. Les contrôles d'identité/révision, chaîne/transitions, quota, physique
et grants restent explicites. Aucun retry ou crédit supplémentaire implicite.

**Qualification ciblée, quatre catégories.** arithmetic : 256×16 entrées,
préfixes, sens inverse et permutation ; order : 512 cas, translation,
associativité et coûts exacts distincts malgré affichage égal ; range :
subnormaux, retenues, extrêmes, overflow strict, ties/sticky et quatre modes
d'arrondi ; resources : cas compact, partage étendu, chaque allocation refusée,
quota insuffisant d'un octet et libération complète. Oracle indépendant sur
bitset global, à représentation et algorithme différents de la production.

Les corpus search/incremental comparent les chaînes choisies à Bellman-Ford
avec cet oracle exact, y compris le nombre de transitions LPA* sur les épisodes
flottants. Les anciens témoins de collision d'affichage sont conservés avec le
nouveau critère déclaré. Trois phases réellement préparées avec prix 1/h/h ou
1/denorm/denorm vérifient séquences, builders A*/Dijkstra et NavigationSession.
Un consommateur installé vérifie également la somme arrondie une fois.
40 CTests passent par OS, 39 catégories ASan/UBSan Linux, deux consommateurs des
SDK installés réutilisés et cinq contrôles foundation. Aucun nouveau SDK copié,
pas de campagne complète ou de qualification du rendu.
[Preuve bornée, commandes, empreintes et comparaison](evidence/additive-cost.zip).

**Compromis mesurés.** Contrôle h=0 statique : mêmes 16 crédits/6 allocations,
pic PMR 368→448 octets ; LPA* : mêmes 84 crédits/13 allocations, pic 976→1 360,
scratch 80 et contrôle fixe 496 inchangés. Ne pas comparer les crédits des anciens
témoins informés pour annoncer un gain : leur objectif et chemin ont changé.
Les quatre cas natifs entiers du raccord conservent les compteurs publiés plus
haut (planning, exécution, physique et pas), ainsi que leurs résultats observés.

Même charge complète Linux/GCC 13.3 Debug : 16 répétitions, directe+détour
Ground/Volume, soit 32 paires. Trois timings 4,5846 / 4,5808 / 4,3419 s, médiane
4,5808 s contre 4,1837 s dans navigation-session.zip : **+9,49 %** sur ces mesures
locales séquentielles, sans garantie statistique ou comparaison Release. Le fixture
native est inchangé ; les sorties imprimées sont identiques, sans prétendre
prouver une trajectoire entière identique bit à bit. Captures distinctes des timings.
923 samples cpu-clock 199 Hz, poids 4 638 190 375 ns ; BinaryCost apparaît dans
6,50 %, MovementSearchGraph 65,22 % et prepareMovement 28,17 % du poids inclusif.
Cadres superposés et inconnus conservés : ces parts ne s'additionnent pas et
l'absence d'un symbole ne signifie pas un coût nul. SVG inspecté visuellement.
Brut 4 026 916 octets sous plafond 8 Mio, répertoire temporaire possédé absent
après export vérifié séparément ; PNG d'inspection retiré, SVG/piles conservés.
Sorties du pilote ≤16 Mio/fichier, entrées archivées ≤4 Mio, archive ≤256 Kio.

**Suite.** Ce domaine résout l'incompatibilité métrique reproduite et rend
possible un même calcul de distances dans les deux sens. Il ne livre pas encore
D* Lite/D*, départ mobile, remesh, Studio dynamique ou coordination. L'admissibilité
des bornes, les deltas complets et la physique demeurent des contrats hôtes ; les
corpus finis ne prouvent pas l'ensemble du produit. T15 reste ouverte pour le
départ mobile dans les propriétaires existants.

<a id="dstar-lite"></a>

## D* Lite natif et départ canonique mobile — T15

**Contexte et décision D09.** U05 demande une véritable stratégie D* Lite,
distincte de LPA* et de D*. Après le domaine additif D08, le registre incrémental
offre maintenant searchAlgorithms::dStarLite, clé rgn.dstarlite. Code original
désormais sous planning/incremental/ : même protocole de snapshots, table,
file indexée, budgets, callbacks et rapports que LPA*, avec récurrences explicites.
Le [rangement D34](architecture.md#rangement-des-recherches-incrémentales--d34)
sépare les trois classes finales de leurs mécanismes communs ; il remplace
l'ancienne source incrémentale monolithique et son inscription CMake.
Pas de dépendance externe, graphe inverse copié ou nouvel engine.

Fondements indépendants reconfrontés : S08 figure 3/section D* Lite pour la
recherche vers le but et les clés différées ; S67 sections 2–3 pour l'alternative
D* et ses backpointers ; S75 pour ordre/addition et comparaison statique. S77
explique la limite des additions flottantes, traitée par D08. S08 et S66 sont
une famille de travaux, pas deux validations indépendantes. S18 et les contrats
PMR existants bornent la propriété ; les performances des articles ne prouvent
pas celles de RGN. [Références et limites](research/refoundation_sources.md).

**Algorithme réalisé.** Racine au but fixe ; rhs d'un sommet est le meilleur
coût d'une sortie originale suivi du g de son successeur. La propagation affecte
les prédécesseurs originaux. Une incidence entrante n'inverse jamais un mouvement.
Le couple coût exact/transitions D08 évite les cycles de coût nul ; le nombre
de transitions départage les coûts EXACTS égaux. La file contient au plus une
entrée par sommet incohérent, avec clé lexicographique estimée/actuelle ; priorité
et ID stable ne départagent qu'après cette clé.

Le déplacement du départ accroît km de h(ancien,nouveau) dans le domaine exact.
Une ancienne clé reste une borne inférieure ; à son extraction, si la clé actuelle
est plus grande, une mise à jour indexée remplace l'entrée sans expansion.
Une clé devenue plus petite est une source invalide, pas un prétexte à remettre
toutes les clés à zéro. Les clés incluent g/rhs, h(départ,sommet) et km ; elles
n'utilisent jamais les rapports doubles arrondis. LPA* conserve sa direction,
racine au départ, bornes stables vers le but et ancrages fixes.

Alternatives écartées : copier tout le contrôle de session dans un second
solveur ; renommer LPA* sans distance arrière ; reconstruire la file entière à
chaque départ ; remplacer les coûts nuls par epsilon. Le partage des mécanismes
ne rend pas les stratégies interchangeables hors de leurs capacités déclarées.

**Contrat de déplacement et mises à jour.** reanchor reçoit un autre ID initial
présent, le même but/domaine et une révision de requête avancée, avec son grant
explicite. Le snapshot du graphe est inchangé : aucune fausse révision de monde
ou lot vide artificiellement versionné n'est nécessaire. Un no-op n'achète pas
un nouvel épisode. update accepte aussi une nouvelle vue/lot COMPLET avec un
nouveau départ. Ces opérations se font après found/noPath ; busy ne stocke aucune
file de demandes. LPA* et les extensions n'implémentant pas cette capacité
retournent requiresRestart. Les factories hôtes existantes gardent ce refus
explicite par défaut, sans devoir implémenter un faux déplacement.

Les IDs désignent toujours des états canoniques complets, pas seulement une
position. Déplacer le but, changer de domaine/profil/génération ou remesher sans
mapping impose restart. Le déplacement de planning ne téléporte pas le corps,
ne renouvelle pas un grant physique et ne retire aucune autorité engagée.
Les propositions et résultats sont révisionnés ; refus préalable conserve les
données, sans restaurer une ancienne validité physique. Après adoption, échec ou
annulation restent terminaux dans le nouvel épisode. km ne possède aucune chaîne
d'anciennes vues et n'est jamais remis à zéro pour contourner un dépassement.

La borne est non négative, dirigée, stable dans le domaine et nulle sur elle-même.
D* Lite demande aussi l'inégalité triangulaire entre starts et sommets. Les
incidences rencontrées vérifient h(start,v)≤h(start,u)+c(u,v), et les extractions
vérifient le sens des clés différées. Les triples et arêtes non visités restent
des garanties du fournisseur. h=0 explicitement fourni est valide ; aucun fallback
silencieux ne remplace une borne invalide. Les graphes physiques natifs utilisent
ce zéro déclaré. Ces contrôles ne prouvent pas toute source hôte possible.

**Ressources et copie.** N records, Q≤N entrées : même résidence O(N+Q) que LPA*,
coefficients exacts sous les quotas existants et aucun reverse index par agent.
Déplacement : O(1) métadonnées retenues en plus de km ; préflight h/présence et
arithmétique ont leurs coûts explicites. Le nouveau sommet peut être ajouté sous
le plafond courant. Une remise en file différée coûte O(log Q), pas O(N) par
déplacement. Les degrés incidents sont collectés/triés puis les degrés opposés
rescannés, sans promesse de coût constant des providers.

La copie D* Lite suit les successeurs en sens départ→but, conserve les actions
originales et construit les préfixes exacts. Pour P pas et L≤33 mots exacts :
O(P×L) temps et O(P+L) scratch, plus coûts PMR ; staging complet avant écriture
pour garantir tout-ou-rien même si un préfixe étendu refuse son allocation.
Tous les crédits de copie sont réservés avant écriture. La copie LPA* garde son
parcours inverse sans staging de chemin. Aucun coût implicite de disque.

Le contrôle commun mesure 528 octets sur GCC Windows/Linux, contre 496 avant ce
lot : km et le choix d'algorithme ont un coût même dans LPA*. Le contrôle LPA*
h=0 garde 84 crédits, 13 allocations, pic PMR 1 360, scratch 80. Ligne D* Lite
de cinq sommets avec vérification/copie : 176 crédits de recherche+copie,
21 allocations PMR, pic retenu 2 608, scratch 160. Ce sont des observations de
fixtures, pas un coût universel, une limite d'agent ou une mesure RSS.

**Qualification en cinq catégories.**

1. Repair : 2 112 épisodes sur 64 graphes dirigés, changements de coûts/arêtes et
   départs, cycles nuls, comparés à Bellman-Ford en avant sur l'oracle bitset exact
   indépendant. Cas supplémentaires avec bornes non nulles aux échelles 2^-1000,
   1 et 2^900 ; préfixes demi-ULP et spans incluant denorm_min.
2. Moving-start : même snapshot, marche arrière du départ, but atteint sans
   transition, départ canonique non retenu, absence refusée, clés réellement
   différées sans reconstruction des records, retrait des anciens owners.
3. Updates : busy, no-op, révision insuffisante, but déplacé, refus LPA*, mauvaise
   orientation/duplicata/coût négatif/données manquantes ; annulation depuis
   callback et destructeur après adoption V2 sans faux rollback.
4. Resources : chaque allocation PMR du contrôle refusée, copie atomique,
   plafonds états/file/résidence/scratch, grant zéro et overflow de km sans reset.
5. Composition : deux sessions intercalées sur un snapshot, départs isolés,
   même lot partagé, annulation indépendante ; package installé et builder commun.

16 CTests par OS, 15 catégories ASan/UBSan Linux, deux consommateurs des SDK
installés réutilisés. Les parcours natifs du builder couvrent Ground ET Volume,
liaison directe ET détour multi-phase, initial found → blocage/noPath → réouverture
réparée → préparation commune → admission → forces/reçus → arrivée observée.
Ces quatre parcours gardent leurs ancrages : le départ mobile du solveur n'est
pas encore le départ physique mobile de NavigationSession.

| Réouverture native | Planning D* Lite | Exécution | Physique | Pas observés |
| --- | ---: | ---: | ---: | ---: |
| Ground direct | 7 514 | 99 | 54 | 16 |
| Volume direct | 494 | 99 | 54 | 16 |
| Ground détour | 8 339 | 325 | 210 | 48 |
| Volume détour | 185 497 | 1 003 | 630 | 144 |

Le contrôle LPA* conserve 7 109 / 385 / 7 408 / 402 418 crédits respectivement.
Le gain du cas Volume détour n'est pas celui de tous les cas ; Ground y consomme
plus de planning. Ces crédits incluent copie/préparation, pas seulement le solveur.
Même arrivée/counters physiques ne prouve pas tous les chemins identiques.
[Preuve bornée, logs, profil et empreintes](evidence/dstar-lite.zip).

**Profil CPU opté.** Même binaire Linux/GCC 13.3 Debug, 16 répétitions contenant
direct+détour Ground/Volume (32 paires), fixtures/providers, génération, trois
épisodes, préparation/copie et application physique incluses. Trois timings
D* Lite : 3,4628 / 3,3486 / 3,2663 s ; LPA* : 5,3141 / 5,3366 / 5,0845 s.
Médianes 3,3486 contre 5,3141 s (ratio 0,6301) sur cette seule charge locale.
Lancement WSL exclu, mesures séquentielles, aucune garantie statistique ou
comparaison Release/solveur isolé. Une capture D* Lite séparée cpu-clock 199 Hz
conserve 643 samples, poids 3 231 155 375 ns ; prepareMovement apparaît dans
41,52 %, MovementSearchGraph 54,59 %, BinaryCost 7,93 % et RepairSession 59,41 %
du poids inclusif. Cadres superposés/inconnus conservés ; pas de somme de ces
parts, pas de coût nul déduit d'une absence. SVG inspecté visuellement.
Brut 2 810 556 octets sous plafond 8 Mio, répertoire temporaire possédé absent
après export vérifié séparément ; PNG d'inspection retiré, SVG/piles conservés.
Sorties du pilote ≤16 Mio/fichier, entrées archivées ≤4 Mio, archive ≤256 Kio.

**Limites et suite.** D* original absent, aucun remesh mappé, multi-agent/ORCA,
très longue distance ou Studio dynamique qualifié par cette unité. Le prochain
raccord transporte un départ canonique et son état physique complet dans
NavigationSession en préservant son unique autorité existante. Pas de remapping
de pose arbitraire ou de remplacement silencieux de mouvement engagé.

<a id="mobile-navigation"></a>

## NavigationSession — départ physique canonique mobile

**Contexte et décision D10.** D* Lite réparait depuis un autre ID, mais le
propriétaire haut niveau gardait sa requête physique initiale. U03/U05/U19–U22
demandent une composition utilisable par le builder, pas une réécriture hôte du
planning. reanchor(ID, révision, grant) et la surcharge update(snapshot, lot,
ID, révision, grant) raccordent maintenant cette capacité. L'ancien update sans
ID conserve le départ courant. Les trois entrées utilisent la même mutation
privée dans session.cpp ; préparation et MovementExecution restent partagées.

**Choix sourcés.** S08 direction/départ, S03 validité spécifique à l'hôte et S18
propriété/interfaces fondent la résolution depuis la source possédée, plutôt
qu'une seconde MovementState fournie avec l'ID et pouvant le contredire.
S18/S03/S55 fondent l'adoption séparée de l'autorité physique : la demande
d'annulation d'une action n'en est pas le résultat. Lectures et limites dans
[le catalogue](research/refoundation_sources.md) ; trois groupes indépendants,
sans importer OMPL/ROS ou prétendre que leurs textes prouvent les commits RGN.
Les choix sont délégués par l'utilisateur, pas soumis à une nouvelle validation.

Alternatives rejetées : rapprocher la pose avec une tolérance, reconstruire le
graphe/solveur à chaque déplacement, déplacer les données sous un ancien ID,
adopter snapshot et départ dans deux appels exposant une requête incohérente,
choisir les capacités en comparant le texte de la clé de stratégie. Le contrat
substituable décide réellement : LPA* et une extension sans reanchor renvoient
requiresRestart, sans fallback ou grant acheté en cachette.

**Résolution et ressources.** Si l'ID change, source.state résout position,
vitesse, support et hostState complets sous le nouveau grant et le scratch
incrémental configuré ; position/vitesse doivent être finies. Révisions et
fautes latentes sont vérifiées autour du callback. Le solveur vérifie présence,
but/domaine, requête et capacité avant adoption. Une pose arbitraire absente
de la source ne devient pas un état canonique : il faut des données et un
redémarrage explicites. Source, but, profil et génération restent fixes.

Résolution : O(1) métadonnées retenues, coûts du provider/callback/allocateur en
plus, scratch explicitement plafonné. Aucun clone de monde, répertoire par agent
ou autre contrôleur. peakUpdateBytes rapporte le pic de prévalidation ; work du
résultat NavigationSessionUpdate mesure TOUT l'appel, search.work reste celui
du solveur. planningWork rapporte le grant courant cumulatif, y compris les
prévalidations ; aucune mesure ne rembourse les essais refusés. La mémoire
technique fixe est distincte des payloads PMR et des propriétaires hôtes.

**Commit et erreurs.** Détecter l'adoption par épisode/requête/graphe, même si
le graphe reste inchangé. Après adoption, ancrage, état physique initial,
révisions et grant sont installés avant le retrait des anciens owners et de
l'ancienne proposition. Annulation ou faute de destructeur conserve le commit,
les crédits consommés et l'épisode adopté ; jamais un faux rollback vers V1.
Le résultat distingue committed/accepted du statut terminal éventuel.

Un refus préalable garde les données anciennes, sans promettre leur validité
dans un monde modifié. Un ancien snapshot perdu avant OU pendant la résolution
retire la publication : ce n'est pas un simple échec récupérable conservant ready.
Les appels aux extensions, y compris report, sont sous garde de réentrance ;
une annulation ne peut détruire sa query au milieu de sa propre méthode.
Les travaux du solveur déjà consommés restent rapportés lors d'une faute après
adoption. Les rapports recherche et composition conservent leurs rôles distincts.

**Physique et autorité.** La nouvelle requête passe dans path_preparation et
MovementSequenceBuilder existants. Préparation et admission vérifient le monde
courant ; le premier begin exige l'observation EXACTE du nouvel état initial.
Une nouvelle route ready ne remplace pas une MovementExecution non terminale,
un owner owned/unknown ou un reçu en attente. Cette réparation n'actue pas,
ne renouvelle pas le grant de physique, ne transfère pas l'autorité et n'efface
aucune commande dont l'effet doit encore être réconcilié.

**Qualification ciblée en cinq catégories.**

1. Natif : Ground ET Volume, détour multi-phase du provider réel ; forces jusqu'au
   premier endpoint canonique, arrêt réel avec égalité exacte de l'état complet,
   changement du départ seul OU combiné au nouveau snapshot bloquant le but,
   noPath puis réouverture, préparation commune du suffixe et arrivée observée.
   Aucun snap de pose/velocity n'est ajouté pour faire passer l'essai.
2. Identités : autre ID, absence, domaine/révision/no-op, vitesse non nulle et
   hostState conservés, observation incompatible refusée sans commande, LPA* et
   extension incapable, snapshot perdu avant/pendant résolution. L'hôte Studio
   ordinaire accepte hostState=0 ; le test du drapeau 7 le déclare explicitement
   et conserve le validateur de corps/volume balayé, sans changer le kernel.
3. Ressources/vies : chaque allocation PMR du contrôle refusée, quota scratch,
   grant exact et un crédit de moins, grant zéro, annulation/réentrance avant
   commit, anciennes données et payloads libérés sans retry ou accroissement.
4. Autorité : effet appliqué avant reçu retardé, reçu unknown, route réparée ready
   empêchée de remplacer l'autorité, réconciliation puis freinage/libération réels ;
   un arrêt hors du nouveau canonique reste refusé au premier begin.
5. Composition : même source/monde/lot partagés, deux sessions aux grants/états
   isolés, retrait du snapshot après adoption provoquant l'annulation sans effacer
   le nouveau départ ; consommateur installé passant par le builder réel.

16 CTests par OS, 15 catégories ASan/UBSan Linux, deux consommateurs des SDK
installés réutilisés et cinq contrôles foundation. Scope enregistré avant code,
sans campagne complète ou test du rendu. [Preuve bornée](evidence/mobile-session.zip)
avec commandes/empreintes et scripts, pas de copie de SDK/binaire.

Le contrôle privé Session passe de 2 368 à 2 376 octets sur les compilateurs
testés (compteur peakUpdateBytes). Contrôle de déplacement sur source avancée :
71 crédits jusqu'à la préparation du suffixe, 10 allocations PMR, pic de
prévalidation 64 octets demandé explicitement par le callback de test. Ces
chiffres ne sont ni RSS, ni limites universelles, ni coûts du seul D* Lite.

| Parcours natif | Mode | ID intermédiaire | Reanchor | Blocage combiné | Réouverture | Pas physiques totaux |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Ground | même snapshot puis édition | 4 | 573 | 12 115 | 9 892 | 48 |
| Volume | même snapshot puis édition | 13 | 2 841 | 283 184 | 239 690 | 144 |
| Ground | départ + snapshot combinés | 4 | — | 12 117 | 9 892 | 48 |
| Volume | départ + snapshot combinés | 13 | — | 283 192 | 239 690 | 144 |

Les crédits incluent chaque épisode de composition/préparation et la source
physique, pas seulement le solveur ; les pas comprennent préfixe, arrêt et suffixe.
Même graphe discret et source fixe ne signifie pas même coût de réparation selon
le départ. Aucun gain CPU comparatif revendiqué. Le
[FlameGraph D* Lite conservé](#dstar-lite) reste une référence à ancrages fixes,
pas un profil de cette nouvelle charge mobile ; pas de capture supplémentaire
pour annoncer une optimisation inexistante. Sorties optées des pilotes ≤1 Mio
par log, archive ≤96 Kio ; aucun writer ou cache implicite en production.

**Suite et limites.** Départ vers un ID canonique existant seulement ; pas de
remesh, matching de pose, physique Minecraft, Studio dynamique, très longue
distance ou coordination multi-agent qualifiés. Le raccord mobile D* Lite est
disponible dans ce périmètre. T15 continue par D* original, distinct de D* Lite,
avec ses hypothèses/capacités propres et le même produit unifié.

<a id="original-dstar"></a>

## D* original non focalisé — récurrence distincte dans le propriétaire commun

**Contexte et D11.** U05 demande D* original en plus de LPA*/D* Lite. Le registre
incrémental fournit maintenant searchAlgorithms::dStar, clé rgn.dstar. Il ne
redirige pas vers D* Lite : h/k, RAISE/LOWER et tags NEW/OPEN/CLOSED réalisent la
récurrence originale non focalisée. Aucun rhs, km ou clé heuristique n'intervient
dans ce traitement. Le but reste fixe ; le départ peut sélectionner un autre
ID canonique via les mêmes reanchor/update et NavigationSession.

**Fondements.** S67 section 2.2 et section 3 relues, S08/S66 pour distinguer
l'alternative LPA*/D* Lite, S75 pour le domaine ordonné/additif et la comparaison
statique, S77 pour les limites flottantes traitées par D08 ; S18 pour la propriété.
Trois groupes indépendants S67, S08/S66 et Boost, sans compter deux articles liés
comme deux validations. [Catalogue](research/refoundation_sources.md).
La notation c(X,Y) du papier concerne Y→X ; nos arcs gardent from→target et leurs
actions physiques originales. Aucun code d'un projet externe n'est importé.
La variante focalisée de D* et ses gains ne sont pas attribués à cette réalisation.

**Adaptation RGN et invariants.** INSERT garde la clé minimale historique
appropriée au tag ; après extraction, RAISE examine les sorties et LOWER propage
vers les prédécesseurs. Les arêtes dirigées restent dans leur sens d'origine.
Le couple `(coût exact,transitions)` D08 rend toute extension strictement positive,
y compris pour un prix scalaire nul. Les comparaisons de monotonie portent sur
ce couple, pas sur un double arrondi ou un epsilon. Les preuves à coûts positifs
du papier ne prouvent pas automatiquement cette adaptation ou le programme C++.

Un pilote Python/Fraction indépendant confronte la récurrence à Bellman-Ford :
256 graphes dirigés de 3–9 sommets, 128 éditions locales chacun et starts mobiles,
33 024 épisodes avec vérification des backpointers ; maximum observé 13 pops dans
un épisode. La qualification native décrite ci-dessous est distincte de cette
expérience de conception ; aucune performance native n'en est déduite.

**Suppressions et parallélisme d'actions.** Le lot complet réactive ses endpoints
visités avec la nouvelle valeur de leur liaison parent, même lorsque cette
liaison a disparu de la nouvelle adjacency. Suppression = absence, pas un grand
coût artificiel. NEW non encore découvert sera atteint depuis les endpoints
connus ; une composante sans route ne devient pas une chaîne parent inventée.
Les états retenus gardent leurs IDs/sens et leur résidence bornée, sans recycler
un ID supprimé pour un autre état ou copier un historique de versions.

Les actions parallèles entre mêmes états COMPLETS sont réduites localement à
la moins chère, puis priorité et ID stable départagent. Un arc original est
conservé ; source et catalogue conservent toutes les propositions. Cette dominance
ne concerne que l'objectif du graphe discret déclaré, pas une règle de coordination
temporelle future. Une action parent remplacée à coût égal doit aussi changer
d'identité ; la copie ne conserve pas une action retirée. Tous les arcs collectés
gardent leurs validations numériques/présence, y compris ceux dominés ensuite.

**Organisation et ressources.** Une spécialisation privée de famille compile
les recurrences dans le même protocole propriétaire : snapshots/lots, table,
file indexée, grants, fautes latentes, réentrance, retrait et copie. Les records
D* ne paient pas rhs, borne et double clé heuristique inutilisés ; une assertion
structurelle vérifie leur taille inférieure aux records LPA*/D* Lite. Les tags
utilisent discovered/position, pas un objet/interface par état ou un nouveau
framework. La sélection de famille est au setup, sans variant dispatch par pop.

Pour D sorties/I entrées, collecte/tri O(D log D + I log I), réduction en place
O(D+I), vérifications croisées O(D log I), file O((D+I) log Q) dans un traitement ;
scratch O(D+I), sans index inverse par agent. Hash/PMR/validation physique et
coût des providers s'ajoutent. N records/Q≤N entrées restent sous les mêmes
quotas publics ; la copie en avant et ses préfixes exacts partagent le staging
borné de D* Lite. Overflow de somme/hops, données incomplètes ou capacité refusée
restent explicites, sans saturation, fallback, retry ou crédits supplémentaires.

Sur la même ligne de cinq sommets, copie comprise : D* original contrôle 528,
pic retenu PMR 1 840, scratch 160 octets, 20 allocations et 153 crédits ; D* Lite
528 / 2 608 / 160, 21 allocations et 176 crédits. Ce n'est ni RSS, une garantie
par agent ou un gain universel. Le contrôle LPA* h=0 conserve 84 crédits,
13 allocations, pic 1 360, scratch 80 et contrôle 528 octets.

**Cinq catégories natives.** repair/moving-start/updates/resources/composition
dans le binaire de comparaison existant, sélection de la vraie factory rgn.dstar.
2 112 épisodes aléatoires par famille comparent les chaînes choisies à un oracle
bitset exact/Bellman-Ford EN AVANT, avec lots locaux des seuls endpoints changés.
Cas supplémentaires : cycles nuls déconnectés/reconnectés, présence retirée puis
restaurée sans changement de sens, prix extrêmes/fractionnels/étendus, actions
parallèles et suppression de l'action sélectionnée à coût total identique.
Départs mobiles sur même snapshot, noeuds auparavant non retenus, révisions/but/
domaines, fautes callbacks/orientation, chaque allocation du contrôle refusée,
quotas/copie atomique, range et sessions isolées sur owners/lots partagés.

23 CTests passent sur chaque OS, 22 catégories ASan/UBSan Linux et deux
consommateurs des SDK installés réutilisés. Régressions : cinq catégories LPA*,
cinq D* Lite, builder/config/owners/ressources, parcours fixes ET mobiles des
deux domaines. Les parcours natifs couvrent found → obstacle/noPath → réouverture
→ préparation commune → admission → forces/reçus → arrivée observée ; les mobiles
atteignent puis arrêtent un état canonique exact avant la réparation du suffixe.
[Preuve bornée, commandes, sources et profil](evidence/original-dstar.zip).

| Réouverture fixe | Planning D* original | Exécution | Physique | Pas |
| --- | ---: | ---: | ---: | ---: |
| Ground direct | 3 251 | 99 | 54 | 16 |
| Volume direct | 440 | 99 | 54 | 16 |
| Ground détour | 6 130 | 325 | 210 | 48 |
| Volume détour | 110 675 | 1 003 | 630 | 144 |

Départ mobile Ground/Volume : reanchor seul 66/2 307 crédits, blocage 7 269/
129 776, réouverture 5 181/97 091 ; changement départ+snapshot combiné : blocage
7 271/129 784 puis même réouverture. Physique totale : 48/144 pas, comme le contrôle
D* Lite. Ces crédits comprennent source/préparation/copie, pas seulement le solveur.

**Profil réel opté.** Même binaire Linux/GCC 13.3 Debug, trois runs par stratégie,
16 répétitions de directe+détour Ground/Volume (32 paires), fixtures/providers,
génération, trois épisodes, préparation/copie et application physique incluses.
D* original : 1,6274 / 1,7667 / 1,7613 s ; D* Lite : 3,3096 / 3,5396 / 3,2933 s.
Médianes 1,7613 et 3,3096 s, ratio 0,5322 sur cette charge locale ; lancement WSL
exclu, mesures séquentielles, pas de garantie statistique, Release, solveur isolé
ou identité des chemins bit à bit. Une capture originale séparée cpu-clock 199 Hz
garde 337 samples et 1 693 467 125 ns de poids ; échantillonnage grossier.
MovementSearchGraph apparaît dans 61,42 %, prepareMovement 39,47 %, BinaryCost
2,67 %, RepairSession 58,75 % du poids inclusif. Cadres superposés/inconnus gardés ;
pas de somme de ces parts ou de coût nul déduit de l'absence d'un symbole.
SVG inspecté visuellement. Brut 1 481 152 octets sous plafond 8 Mio, répertoire
temporaire possédé absent après export vérifié séparément ; PNG d'inspection
retiré, SVG/piles conservés. Sorties ≤16 Mio/fichier, archive ≤256 Kio.

<a id="incremental-family"></a>

## Audit de sortie T15 — stratégies et composition dans le périmètre déclaré

L'audit porte sur les exigences de T15, pas sur tous les algorithmes/familles du
produit. La [preuve originale](evidence/original-dstar.zip) référence les archives
précédentes par SHA256 et vérifie les empreintes courantes des propriétaires
statiques/numériques/physiques inchangés depuis leur qualification. Aucune ancienne
preuve d'accumulation arrondie n'est présentée comme le contrat courant.

| Exigence T15 | Preuve et état courant |
| --- | --- |
| Stratégies réelles et distinctes | A*/Dijkstra dans BestFirst, LPA*/D* Lite dans la famille cohérente et D* original dans sa récurrence RAISE/LOWER ; clés publiques/factories/SDK effectifs. [Statique](#dijkstra), [coût exact](#additive-cost), sections incrémentales ci-dessus. |
| Graphe/IDs/versions/lots | [Contrats de graphes et lots](#search-changes), [vues physiques](#movement-graph), domaines et présences explicites. Lots complets exigés du publisher ; from/to et versions vérifiés, omission générique non prouvable sans relire le monde. |
| Réparation/coûts/présences | Oracles exacts indépendants, zéros/hops, changements locaux dirigés et actions parallèles ; cinq catégories par stratégie incrémentale dans le lot courant. Prix/publications suivent D08. |
| Travail/mémoire/callbacks/vies | Quotas publics distincts, grants explicites, heap indexé, allocations refusées, source/host faults, copies atomiques et adoption avant retrait. Mesures contrôle/payload séparées ; pas de monde/versions copiés par agent. |
| Haut niveau et autorité | [NavigationSession](#navigation-session), [départ physique mobile](#mobile-navigation), catalogue/profils et configuration résolue, même préparation et MovementExecution. Réparations ne remplacent pas une autorité engagée ou un reçu inconnu. |
| Consommation effective | Package/consommateurs Windows/Linux installés, Ground/Volume réellement exécutés à ancrages fixes et mobiles. Les programmes statiques, BinaryCost, séquences, préparation et corpus de test statique sont inchangés depuis [leur preuve exacte](evidence/additive-cost.zip). |

**Conclusion de tâche.** T15 est close dans ces contrats : les cinq stratégies
demandées et leur composition native sont réalisées et qualifiées. Cela ne
garantit pas toutes les sources hôtes possibles, les triples heuristiques non
visités, remesh, départ arbitraire hors catalogue, géométrie continue complète,
desktop Studio dynamique, Minecraft, très longue distance ou coordination.
Ces périmètres restent au backlog. L'objectif global de refonte demeure actif ;
la suite traite smoothing/steering composables, pas une nouvelle passe CBS.


<a id="steering-preferences"></a>
## T16a — préférences de steering composables

**Contexte.** T15 fournit les cinq recherches et leurs séquences physiques. Les
126 noms utilisateur n'impliquent ni 126 algorithmes indépendants, ni une nouvelle
autorité de contrôle. Le [classement exhaustif et les contrats](navigation.md#steering-composition)
conservent chaque intention et ses besoins hôtes. Les décisions D01–D05 sont
fondées sur Reynolds, RVO2, Nav2, OMPL, Detour, Ruckig, C++/ROS/Protobuf pour les
vies/ressources ; les regroupements de sources indépendantes sont explicités dans
le [catalogue](research/refoundation_sources.md). Aucun code tiers nouveau importé.

**Réalisation.** Le header `motion/steering.h` définit le service ; les sources
privées sous `motion/steering/` séparent désormais le registre et les trois
primitives stop/seek/arrive ([rangement D33](architecture.md#rangement-des-implémentations-motion--d33)). Le builder de
navigation compose ce service et le résolveur existant possède sa section typée
commune/profil/requête, permissions et provenance. Pas de contrôleur concurrent,
d'historique par agent ou de copie de géométrie.
Le résultat est une vitesse préférée régulée depuis l'observation ; la vitesse
de croisière ne justifie jamais de rabattre instantanément un corps en survitesse.
Une composition pondérée peut annuler ses propres termes ; elle n'est pas un
arbitre de sécurité ni ORCA. Les paramètres/rayons/intervalles et quotas restent
explicites. Les callbacks d'extension configurés sont immuables et coopératifs.

Avec N termes, R clés et K caractères comparés par lookup, le service coûte
O(N K log R) hors callbacks ; O(1) données locales/résultat, scratch callback
sous quota. Les lookups transparents n'allouent/copient aucune clé par évaluation.
Les poids sont normalisés par leur maximum avant somme, sans stocker N sorties,
pour éviter le débordement de poids finis DBL_MAX. Les builtins consomment zéro
allocation PMR ; registre/closures/configuration/modèles et contrôles existants
sont des propriétaires distincts, pas une revendication de RSS nul.

**Qualification ciblée.** [Preuve et pilotes](evidence/steering.zip), 84 029 octets,
SHA256 `91c42f186726a97d2eaa3864679253470d99782aea986c9834b9890b70e2bda0` : 15 CTests
sur chacun de Windows GCC 13.1 et Linux GCC 13.3, cinq catégories steering sous
ASan/UBSan, deux consommateurs des SDK installés réutilisés, cinq contrôles source.
Les régressions directes portent sur les cinq catégories phases et les quatre
configurations navigation ; aucune campagne des recherches inchangées.

| Catégorie | Comportement vérifié |
| --- | --- |
| Composition | Stop progressif, seek spatial/planaire, arrive sur les rayons publics et cible superposée, moyenne pondérée/opposée, poids finis extrêmes, zéros explicites. |
| Validité | Entrées/configuration/stratégie inconnue même de poids nul, extensions mal formées/NaN/statut inconnu/exception, refus numérique et observation en survitesse. |
| Ressources | Chaque grant insuffisant du contrôle puis grant exact, terme/scratch sous quota et refus amont, latched errors ignorées, réentrance/mutation du registre refusées, scratch récupéré. |
| Configuration | Remplacement par section, provenance et snapshot indépendants, permission requête/base sans escalade, couche invalide masquée refusée, profils intercalés partageant le même registre, builder réentrant refusé. |
| Intégration | Corps sur support et vol 3D : seek, rampe arrive puis stop, endpoint COMPLET réalisé explicitement par l'hôte holonome, préparation commune et forces réellement intégrées par MovementExecution. Collision et modèle incapable refusés ; nouvelles préférences sans effet sur commande/autorité engagées. |

Chaque corps applique trois horizons de 0,5 seconde avec quatre pas physiques par
horizon. Les positions ne sont pas recopiées depuis les samples du modèle. Cette
réalisation appartient à l'hôte de développement qui sait ici conserver son
contact/posture ; le kernel n'infère pas de nouvelle sémantique walk/jump/dash.
Les deux anciens headers générés navigation/steering.h de ce lot ont été retirés
des SDK existants ; seul motion/steering.h est installé. L'entrée source et ses
objets intermédiaires remplacés ont été retirés, sans effacer d'autres arbres.
Le fichier steering utilisateur conserve son SHA256 initial et reste hors commit.

**CPU/mémoire et FlameGraph.** Même binaire final Debug, 10 000 paires support/vol,
avec refus physiques et contrôle de l'autorité, soit 36 évaluations/pair. Trois
chronométrages natifs Linux (hors lancement WSL) : 4,773291314 / 4,918433760 /
4,955739611 secondes ; médiane 4,918433760. Chaque répétition conserve exactement
240 000 pas physiques, 300 000 commandes et 4 340 000 crédits de préparation/
steering/exécution (grant de physique distinct). Pic PMR suivi : 1 400 octets pour
la fixture composée, hors stockage configuration/registre/modèle/contrôles et
métadonnées des allocateurs. Ce n'est ni du pur steering ni un budget par agent.

Capture optée cpu-clock 199 Hz/DWARF4096 : 952 samples, périodes cumulées
4,783919 secondes. Poids inclusifs, donc chevauchants : SteeringRegistry::evaluate
8,82 %, builder steer 9,35 %, préparation de séquence 34,35 %, prepareMovement
27,52 %, MovementExecution 23,32 %, hôte de forces 24,58 %. Les frames inconnues
restent dans le dénominateur ; ces samples sont un contrôle de répartition, pas
une mesure exacte des fonctions. Le temps reste largement réparti dans la
validation et l'exécution ; aucune suppression de vérification n'en est déduite.
Pas de gain annoncé sans comparaison, de promesse Release ou de rendu « humain »
prouvé. SVG et PNG inspectés. Raw 4 152 956 octets sous la borne 8 MiB, supprimé
avec son répertoire possédé et absence vérifiée ; dérivé PNG retiré. Sorties
optées limitées à 16 MiB/fichier, entrées archivées à 4 MiB, archive à 256 KiB ;
aucun fichier/runtime/SDK supplémentaire créé implicitement.

**Limites et suite.** Ce lot réalise trois préférences et leur contrat de
substitution, pas le suivi de chemin, des providers Ground/Volume nouveaux,
l'évitement, l'orientation, la coordination, tous les 126 noms, Minecraft ou le
raccord desktop Studio. Smoothing de trajectoire reste ouvert : il doit préparer
un candidat distinct en respectant les jonctions/capacités nécessaires, son propre
coût et la validation du corps. T16 et l'objectif global restent actifs.


<a id="physical-shortcuts"></a>
## T16b — shortcuts de trajectoires physiques

**Contexte et décision.** Les recherches fournissent des actions canoniques et
le premier steering des préférences ; aucun ne supprimait les arrêts artificiels
d'une séquence. Le [contrat de smoothing](navigation.md#physical-shortcuts) décrit
le choix déterministe, les alternatives de retiming/blends/Catmull–Rom, les trois
sources indépendantes par décision et leurs limites. Le service natif possède
un header et une source dans motion ; le builder/résolveur existants le composent.
La première stratégie est un greedy shortcut : les extensions choisissent leurs
essais dans la même passe bornée et le même validateur, sans moteur concurrent.

Une permission hôte autorise explicitement les modèles sans événement
intermédiaire obligatoire, fixe des jonctions et lie ces indices à la révision
EXACTE de l'entrée. Des indices d'un ancien chemin sont refusés. Les phases non
autorisées, objets modèles différents, changements de programme/contact/priorité
et impulsions intérieures protègent les frontières. Les états complets et
impulsions extérieures, ainsi que les bornes chronologiques représentables,
restent identiques. prepareMovement puis MovementSequenceBuilder préparent
le corps/la dynamique de toute la sortie ; le coût exact ne peut augmenter.
La proposition sort avec une révision et un rapport propres : SearchReport et
ses IDs/coûts restent ceux de la recherche initiale.

**Qualification.** [Pilotes, logs, manifeste et FlameGraph](evidence/smoothing.zip),
128 894 octets, SHA256
`9f58b22de7ffad50949d808cc909953b22e06d16ca04aa67c5b00af984cfe738`,
conservent 21 cas CTest DISTINCTS sur chacun de Windows/Linux : cinq smoothing,
cinq phases, quatre configurations navigation, une configuration steering,
un package, cinq Studio Volume. Dix catégories instrumentées passent : cinq
kernel ASan/UBSan et cinq modèle Studio ASan/UBSan (kernel instrumenté séparément).
Les deux consommateurs réutilisent les SDK installés. Cinq contrôles source
complètent le lot ; aucune campagne des solveurs inchangés.

| Catégorie smoothing | Preuve ciblée |
| --- | --- |
| Composition | Suppression physique d'un arrêt intermédiaire (vitesse échantillonnée non nulle), coût/durée/révisions, points obligatoires, modèles différents/non autorisés, impulsions, portée et zéro essai explicites ; extension locale substituée au greedy ; modèle possédé après retrait de l'entrée ; séquence vide et contrôle fixe séparés. |
| Validité | Clés/configurations/indices invalides, ancien binding d'indices, epochs monde/modèle/requêtes, réentrance et sorties incomplètes ; exact price oracle : augmentation refusée même si coût public arrondi identique ; revalidation finale refuse aussi une partie originale devenue invalide. |
| Ressources | Chaque grant inférieur au contrôle puis grant exact, chaque allocation PMR utile refusée, limites scratch/sortie exactes et juste insuffisantes, plafonds de collections, erreurs ignorées/latched et libération atomique. |
| Configuration | Sections commune/profil/requête remplacées et copiées, clés/provenance, permissions et base sans escalade, couche invalide masquée, profils intercalés et builder réentrant refusé. |
| Intégration | Quatre VRAIS parcours du builder : Ground/Volume × ouvert/obstacle, génération native et A*, séquence multiphase, smoothing puis forces indépendantes jusqu'à l'arrivée observée. Une nouvelle proposition sous autorité déjà détenue reste sans effet et ne peut acquérir ce corps. |

Sur les scènes ouvertes, la séquence devient une seule phase ; sous obstacle,
le corps empêche le raccourci direct et le parcours conserve plusieurs phases.
Les modèles sont des déclarations hôtes de test, pas des branches du kernel.
La portée de génération du graphe peut être plus petite que la capacité physique
réelle du modèle : le shortcut doit donc revalider ce dernier au lieu de
réétiqueter une action discrète inexistante. Cela ne prouve ni une optimalité
continue ni toutes les géométries/capacités hôtes.

L'intégration a également exposé une borne conservatrice du polynôme physique
au voisinage de t=3,75 s en vol. Le [correctif de couverture](studio.md#domain-coverage-refinement)
affine les intervalles inconclusifs sous profondeur/crédits/scratch existants,
sans agrandir le monde et sans autoriser un mouvement par quelques points.
Les régressions conservent refus du corps réellement dehors, zéro profondeur et
zéro crédit ; l'inclusion immédiatement concluante reste sans allocation PMR.
Le premier échec est retenu comme diagnostic dans l'archive, séparé des succès.

**Ressources et CPU.** Pour P phases/M modèles/F jonctions/A essais de portée S,
le contrat décrit O(M log(M+1)+P log(M+1)+P+F+A S L) travail propre et O(P+M)
scratch, hors préparation/callbacks/allocateurs ; les prix exacts ont L mots
structurellement bornés. Fins de runs en une passe, lookup O(1) de fenêtre,
comparaisons de tri/recherche chargées ; aucun cache/matrice de paires par agent.
Les scratch coexistant sont soustraits du même plafond et la sortie a un plafond
supplémentaire explicite. L'entrée déjà détenue, les contrôles fixes, les owners
configuration/registre/modèle et les métadonnées d'allocateurs restent séparés.

Première référence Debug GCC 13.3 Linux, 256 ensembles × quatre parcours =
1 024 parcours, incluant construction providers, recherche, refus, smoothing,
proposition alternative sous autorité, préparation et exécution physique.
Trois temps natifs hors lancement WSL : 4,326700842 / 4,427875670 / 4,652745284 s,
médiane 4,427875670 s. Chaque répétition conserve exactement 90 112 pas
physiques, 4 608 essais principaux, 3 840 phases retirées, 7 558 400 crédits
principaux planning/smoothing/exécution. Les grants setup/physique/proposition
alternative sont distincts et exclus de ce compteur de travail, mais inclus dans
le temps total. Pic PMR de la fixture composée : 39 918 octets, pas du RSS ni un
budget universel par agent ; contrôles/registre/configuration/modèles séparés.

FlameGraph opté cpu-clock 199 Hz/DWARF4096 : 868 samples, périodes cumulées
4,3618085 s. Symboles détectés, poids inclusifs INCOMPLETS et non additifs :
prepareMovement 40,32 %, MovementSearchSpace 36,98 %, ForceHost 14,98 %,
SceneWorld::checkDomain 10,60 %, Pass::shortcut 6,22 %,
SmoothingRegistry::prepare 4,38 %. Les frames inconnues/tronquées restent dans le
dénominateur ; un parent manquant peut même donner un poids détecté inférieur
à celui de son enfant. Ce contrôle montre la répartition de cette fixture,
pas le coût exact des fonctions, une comparaison avant/après ou un gain Release.
Les mêmes vérifications de corps restent actives. SVG/PNG inspectés ; raw
3 787 948 octets sous 8 MiB supprimé avec son dossier possédé et absence
indépendamment vérifiée ; dérivé PNG retiré. Sorties optées ≤16 MiB/fichier,
entrées archivées ≤4 MiB, archive ≤256 KiB ; aucune écriture/runtime ou copie SDK
implicite. La limite de capture est posée APRÈS le build, dont la bibliothèque
existante de 28 000 488 octets a été reconstruite dans le même arbre après une
erreur initiale du pilote ; bibliothèques natives/SDK ensuite identiques en octets.

**Audit et suite.** La preuve vérifie que BestFirst, le propriétaire incrémental,
BinaryCost, MovementSequenceBuilder et path_preparation sont LF-identiques à la
preuve T16a déjà conservée. L'édition steering utilisateur conserve son hash et
reste hors commit ; Foxglove/licences/références sont préservés.
Ce lot livre le service synchrone et sa consommation native réelle, pas sa
publication par les owners de planning/admission, le desktop Studio ou le suivi
de chemin piloté par steering. T16 reste active pour ces compositions ; les autres
familles, 126 intentions, coordination, dimensions complètes, longue distance et
bindings restent au backlog global.


<a id="owner-smoothing"></a>
## T16c.1 — publication des shortcuts par les propriétaires

**Contexte et décision.** U04–U07/U18–U22 demandent un flux composable. Le service
T16b ne devait pas forcer les parcours ordinaires à extraire une séquence puis
à reconstruire leur autorité. `NavigationPlan` expose maintenant `prepared` et
`smooth` ; `NavigationSession` transforme son futur candidat par le même appel,
puis conserve son `admit` et son unique `MovementExecution` existants.
Le [contrat public](navigation.md#consommation-haut-niveau) détaille les vies,
révisions, résultats et crédits. Aucun algorithme de recherche n'est remplacé.

Les décisions D12–D14 s'appuient sur trois groupes indépendants par frontière :
S18/Core Guidelines pour possession/emprunt, S03/OMPL pour validation physique et
S55/ROS Actions pour préparation versus mouvement engagé. Pour la transaction,
S87/Abrahams, S18 et S03 fondent préparation temporaire, publication et garanties
conditionnelles ; S55 distingue annulation et terminaison réelle. Pour les coûts,
S40 complète S03/S55. Les références et sections sont dans le
[catalogue primaire](research/refoundation_sources.md). Ces lectures motivent
le contrat ; les tests RGN en vérifient l'adaptation.

Alternatives écartées : extraction manuelle pour le parcours ordinaire, second
contrôleur, stage asynchrone retenant un registre/permissions avant que les indices
soient connus. L'appel explicite synchrone réutilise le compilateur physique,
les configurations, corps, monde et PMR possédés. Le builder autonome garde son
usage réel pour des séquences hôtes extérieures au planning, sans voie concurrente.

**Transaction.** La préparation temporaire ne remplace la proposition qu'après
validation et réservation des deux scans d'epochs. Refus de permission, budget,
allocation ou callback avant adoption gardent l'ancienne proposition. Une
permission liée à un autre résultat ne prouve pas un monde obsolète. La perte
des epochs du propriétaire, cancel/réentrance ou un défaut après adoption termine
le planning, jamais l'autorité physique. Le commit est marqué AVANT le retrait
de l'ancienne séquence ; un callback de retrait ne peut faire croire à un rollback.
Le dernier rapport publié est un snapshot ; une réparation le supprime avant
retour des anciens owners. Les coûts/IDs/pathSize de recherche restent canoniques.

Pour P phases de sortie, le raccord ajoute deux scans chargés O(P), O(1) de stockage
temporaire hors compilateur et un seul snapshot de métadonnées retenu, sans historique,
matrice de paires ou copie de géométrie. L'ancien et le nouveau candidat coexistent
pendant la transaction sous leurs quotas ; configuration/registre/modèles, contrôle
fixe et coûts hôtes/allocateur restent distincts. Les grants ne sont ni remboursés
ni conservés par le smoothing. Les callbacks sont coopératifs, sans préemption ;
la transaction n'annule pas leurs effets externes. Une préparation conservée ou
transformée exige toujours une nouvelle admission physique selon l'autorité existante.

**Qualification ciblée.** Cinq catégories couvrent composition, transactions,
autorité, ressources et intégration. Quatre parcours supplémentaires réutilisent
les vrais providers Ground/Volume, A*, modèle hôte, corps entier/obstacle et forces
indépendantes de T16b ; cette fois, ils passent par `plan.smooth` puis son transfert
`execution`, sans reconstruction manuelle du contrôleur. Les modèles/permissions
restent hôtes, aucun nom walk/jump/dash/flight n'est réservé dans le kernel.

Les tests incluent chaque grant insuffisant du petit scénario et le grant exact,
les refus PMR utiles sans fuite, les jonctions obligatoires, zéro tentative explicite,
les exceptions hôtes, cancel/stale/réentrance avant publication et pendant le retrait.
Le retrait observe la nouvelle révision déjà publiée et distingue commit/issue.
Une session prépare/transforme un candidat pendant un reçu inconnu, refuse le
remplacement d'autorité, conserve commande/grant/observation, puis réconcilie et
interrompt physiquement après annulation du planning. Le SDK installé consomme les
deux nouvelles méthodes en plus du builder autonome. Ce périmètre ne qualifie ni
concurrence multithread, hôte non coopératif, toutes géométries ni coordination.

Les [preuves archivées](evidence/smoothing-owners.zip) identifient l'implémentation
`025df857d`, les sources, commandes, logs et pilotes. Archive de 122 641 octets,
SHA-256 `44cebd0e6b8c3d3b392388d264bacd9e28204ef7f2312bd7ded0b4ad8b15e4fd`.
Résultat : 19 CTests distincts sur chacun de Windows/Linux, six cas instrumentés
ASan/UBSan Linux, deux consommateurs de SDK installés et cinq contrôles de sources.
Les nouveaux tests de retrait couvrent annulation, epoch perdu et réentrance
après adoption ; les suites directes statique/session restent dans le scope.

**Profilage opté.** Debug GCC 13.3/Linux, trois exécutions de 256 lots × quatre
parcours : 3,970815 / 4,064582 / 4,002831 s, médiane 4,002831 s. Chaque exécution
produit `steps=90112 work=7561984 attempts=4608 removed=3840 peak_pmr=39918`.
Le compteur work inclut planning/smoothing/exécution, pas les grants séparés de
setup/physique ; tous sont dans le temps mural. Ce profil owner exclut la
proposition alternative sous autorité du profil T16b : charges différentes,
aucun gain relatif déduit. Capture cpu-clock de poids 4 296 481 875 ns,
brut 3 731 476 octets sous 8 MiB, supprimé avec son répertoire possédé dont
l'absence est vérifiée. SVG inspecté et conservé ; PNG dérivé inspecté puis retiré.

Parts inclusives détectées : MovementSearchSpace 39,18 %, prepareMovement
35,09 %, ForceHost 14,50 %, SceneWorld::checkDomain 9,12 %, smoothPrepared 1,29 %.
Les piles inconnues/tronquées restent visibles ; les parents manquants peuvent
inverser les poids parent/enfant. Ces chiffres ne prouvent ni coût exact d'une
boucle, ni latence Release, vitesse humaine ou RSS par agent. Sorties ≤16 MiB/fichier
après le build explicite, entrées archivées ≤4 MiB, archive ≤256 KiB. Arbres et
SDK réutilisés ; aucune écriture de profil ou reconstruction runtime implicite.
L'audit confirme BestFirst, propriétaire incrémental, BinaryCost et compilateur
physique de séquence LF-identiques à T16b, SDK/bibliothèques natives identiques,
et fichier steering utilisateur conservé hors commit. Le helper de préparation
partagé change uniquement pour le raccord de publication décrit ci-dessus.

T16 reste ouverte pour le raccord Studio puis la consommation du steering de
suivi compatible avec les mouvements ; aucune qualification desktop implicite.


<a id="smoothing-chains"></a>

## Chaînes de smoothing physiques — T26a

`SmoothingSettings` accepte une clé `strategy` ou une liste
ordonnée `chain` avec `maximumPasses` explicite. Un profil
remplace le bloc de smoothing commun en entier. La résolution
possède une copie des clés et vérifie chacune sous la même
limite de taille que pour une stratégie unique. Le registre
résout toutes les clés avant d'appeler une passe.

```cpp
rgn::SmoothingSettings settings{
    {}, attempts, span, models, junctions, scratchBytes, outputBytes};
settings.chain = {hostStrategy, std::string(rgn::smoothingAlgorithms::greedyShortcut)};
settings.maximumPasses = passLimit;
```

Les callbacks hôtes et les stratégies natives utilisent
le même `SmoothingPass`. Chaque passe reçoit la séquence
réalisée et vérifiée par la précédente. Une jonction protégée
garde son temps, son état et ses effets. La vérification
des remplacements reporte ses indices vers la sortie en
un passage, sans changer le droit hôte sur la séquence
d'origine. Les coûts exacts, limites du modèle et contrôles
de trajectoire s'appliquent à chaque préparation.

Les passes partagent les compteurs d'essais et de travail.
Le quota temporaire couvre les données variables des
séquences intermédiaires, les buffers des passes et les
indices des jonctions protégées. Deux séquences privées
peuvent coexister pendant un transfert. Les objets de
contrôle fixes restent un surcoût structurel. Les
modèles restent possédés par le profil.
Seule la dernière séquence utilise le stockage retenu
de la sortie. Aucun historique de toutes les passes
n'est conservé. Pour F jonctions, le tableau d'indices
ajoute O(F) octets à facteur fixe. Son remappage est
intégré au parcours linéaire des phases de sortie.

Les séquences privées utilisent le tampon de révision
réservé à la sortie. Elles restent internes à la préparation.
Après leur retrait, le registre revérifie le monde, les
requêtes et les modèles. En cas de refus ou d'épuisement,
Plan et Session gardent leur proposition d'origine. Sur
succès, ils publient la dernière séquence via la transaction
existante. `completedPasses` indique le nombre de passes
préparées, y compris en cas de refus tardif. L'épuisement
des essais permet encore de conserver des phases si la
stratégie le prévoit. L'épuisement du travail ou de la
mémoire annule la préparation.

MoveIt 2 expose une chaîne ordonnée de post-traitements.
OMPL sépare plusieurs opérations de simplification et leur
validation d'état. Nav2 configure des plugins adaptés à
différentes contraintes. Un choix exclusif rend les passes
incomposables. Un optimiseur unique imposerait sa
représentation et son budget à toutes les stratégies.
RGN réutilise ses transactions et contrôles physiques pour
la chaîne, avec le même contrat pour chaque callback.
[MoveIt 2, Planning Pipeline](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL, PathSimplifier](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[Nav2, Constrained Smoother](https://index.ros.org/p/nav2_constrained_smoother/)

Le banc transforme cinq phases en deux, avec un raccourci
par passe. Le coût passe de 15 à 12 et la durée reste 10.
La jonction protégée est au même temps avec le même état.
Le banc Plan et Session vérifie le refus tardif puis
l'arrivée observée après publication de la chaîne.
Le contrat des passes couvre les remplacements existants.
Catmull–Rom et la descente de gradient demandent un raccord
de propositions géométriques vers la réalisation physique.
Le profil C++ sélectionne une chaîne. Le raccord de scène est décrit
dans la [qualification Studio T26d](studio.md#studio-smoothing-selection).
Les 16 essais ciblés du noyau et les cinq régressions de
smoothing Studio passent sous Windows et Linux. Les cinq
nouvelles catégories passent aussi sous ASan/UBSan.
Le formatage et le nommage des cinq unités et de l'en-tête
modifiés sont conformes.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="catmull-rom-smoothing"></a>

## Catmull–Rom centripète avec réalisation physique — T26b

`rgn.catmull-rom` est une stratégie du registre de
smoothing, utilisable seule ou dans une chaîne.
L'hôte active `allowReshape` dans ses permissions
et liste les modèles autorisés pour la séquence
d'entrée. Les jonctions protégées et les transitions
de modèle, de support ou d'état hôte séparent les
fenêtres. Une corde nulle conserve sa phase d'origine
et sépare également les fenêtres.

La stratégie conserve les positions des nœuds. Elle
utilise la racine de la longueur de chaque corde
comme intervalle paramétrique. Une horloge affine
répartit ces intervalles sur la durée de la fenêtre.
Les vitesses intérieures sont les dérivées
non uniformes de Catmull–Rom, converties en unités
de longueur par unité de temps. Les états et temps
aux deux extrémités restent ceux du trajet d'origine.
Les segments de bord héritent donc des vitesses
imposées par ces états.

`SmoothingPass::reshape` est le raccord commun. Une
passe propose position, vitesse et temps pour chaque
jonction interne d'une fenêtre. Le raccord maintient
le nombre de phases et réutilise le modèle de chaque
phase. Il prépare le mouvement du corps entier et
vérifie les impulsions, le support, les identités
hôtes, les limites et le coût exact de la fenêtre.
Une fenêtre refusée ne modifie ni la sélection ni
le curseur. La stratégie conserve alors l'entrée de
cette fenêtre. Une erreur de travail ou de mémoire
annule la préparation comme dans les autres passes.

Pour P phases et une fenêtre maximale W, le calcul
des cordes et nœuds travaille en O(P) et utilise
O(W) mémoire temporaire dans le quota existant. Il
ne conserve pas de courbe. Le raccord utilise le
suffixe des buffers de la passe pendant l'essai.
Les préparations physiques, les vérifications de
coûts et la mémoire des séquences s'ajoutent à ce
calcul géométrique.

Yuksel, Schaefer et Keyser distinguent les paramètres
uniforme, cordal et centripète, avec des garanties
sur les segments centripètes ordinaires. Bobrow,
Dubowsky et Gibson distinguent la courbe des
contraintes qui fixent sa réalisation temporelle.
OMPL sépare la validité des états et du mouvement
qui les relie. Le raccord par nœuds préserve
l'autorité physique. Un hôte à cubiques d'Hermite
réalise les segments intérieurs à partir de leurs
deux tangentes. Un autre modèle peut réaliser une
trajectoire différente compatible avec les mêmes
états. Les deux cas exigent le balayage du corps.
[Yuksel et al., Catmull–Rom](https://www.cemyuksel.com/research/catmullrom_param/catmullrom_cad.pdf) ·
[Bobrow et al., Time-Optimal Control Along Specified Paths](https://jebobrow.eng.uci.edu/sites/default/files/IJRR1985.PDF) ·
[OMPL, State and Motion Validation](https://ompl.kavrakilab.org/stateValidation.html)

Les bancs vérifient les cordes de longueurs 1 et 4,
la tangente à leur jonction, puis un échantillon
entre deux nœuds intérieurs. Le corps observé passe
par (0,875, 0, −0,125) à l'instant 1 dans les bancs
Volume, avec la stratégie seule et après un shortcut.
La chaîne raccourcit la portion libre après le
point protégé. Un obstacle sur le bombement de la
courbe, une autorisation absente, une hausse du coût
et un crédit insuffisant exercent les refus. Le raccord est
qualifié en C++ et en locomotion de test Volume.
[Studio T26d](studio.md#studio-smoothing-selection) expose
l'autorisation hôte dans le format de scène.
Les 21 essais ciblés du noyau et les cinq régressions
Studio passent sous Windows et Linux. Les cinq nouveaux
cas passent sous ASan/UBSan. Le formatage et le nommage
des trois unités et des deux en-têtes modifiés sont conformes.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="projected-gradient-smoothing"></a>

## Smoothing par descente de gradient projetée — T26c

`rgn.gradient-descent` modifie les positions internes
d'une fenêtre de smoothing. Le profil fournit un bloc
`SmoothingGradientSettings` et l'hôte autorise
`reshape` pour les modèles concernés. Les jonctions
protégées, les changements de modèle, de support ou
d'état hôte, et les segments stationnaires séparent
les fenêtres. Les temps et vitesses des nœuds restent
ceux de l'entrée de cette passe.

Pour des positions courantes `p` et des positions
d'origine `o`, la passe minimise cette énergie.

```text
E(p) = ½ Σ ||p[i] − p[i−1]||² + ½ λ Σ ||p[i] − o[i]||²
```

La première somme parcourt les segments et la seconde
les nœuds internes. L'énergie est en longueur au carré.
Le poids de fidélité `λ` et le pas sont sans unité.
Le pas est positif et au plus `1/(4 + λ)`. Avec
extrémités fixes, la Hessienne a pour diagonale
`2 + λ` et pour sous-diagonales `−1`. Cette borne de
pas suffit à assurer la décroissance de l'énergie en
arithmétique exacte après projection.

Chaque itération calcule tous les nœuds à partir des
mêmes positions, puis applique les mises à jour.
La projection maintient chaque nœud dans la boule
de rayon `maximumDisplacement` centrée sur sa
position d'origine. Un rayon nul conserve l'entrée.
L'itération s'arrête lorsque le plus grand déplacement
est au plus `convergenceDistance` ou lorsque
`maximumIterations` est atteint. Ces distances utilisent
les unités du monde. Le service compare la racine de
deux fois l'énergie avant et après, sans former les
carrés des longueurs. Seul un gain strict déclenche
un essai physique.

Pour P phases, une fenêtre maximale W et I itérations
au plus, le calcul géométrique coûte O(P(I + 1)).
Les deux buffers réutilisés occupent O(W) mémoire
temporaire, sans état retenu. Le travail de chaque
mise à jour et de chaque terme d'énergie est débité.
Le coût exact du modèle, les préparations et le
balayage s'ajoutent à ce calcul. En cas de refus
physique, la fenêtre d'origine est conservée.

Dolgov et al. affinent un trajet de recherche par
optimisation numérique. CHOMP distingue régularité
et éloignement des obstacles. Quinlan et Khatib
utilisent une déformation locale et une information
de dégagement. Ici, l'énergie dépend seulement des
nœuds. Un champ de distance ou une métrique
covariante ajouterait une capacité et des coûts.
Le balayage admet ou refuse la proposition finale.
Le gradient local peut déplacer un nœud vers un
obstacle et ne cherche pas d'autre homotopie.
[Dolgov et al., Practical Search Techniques](https://ai.stanford.edu/~ddolgov/papers/dolgov_gpp_stair08.pdf) ·
[Zucker et al., CHOMP](https://publications.ri.cmu.edu/chomp-covariant-hamiltonian-optimization-for-motion-planning) ·
[Quinlan et Khatib, Elastic Bands](https://khatib.stanford.edu/publications/pdfs/Quinlan_1993_ICRA.pdf)

Dans le banc à deux itérations, l'énergie passe de 4
à 2,7008 et le nœud interne se déplace de (2, 0, 0)
à (1,44, 0, 0,56). Le coût du modèle reste 6. Le
banc Volume observe l'arrivée et la libération de
l'autorité pour le gradient seul et suivi de
Catmull–Rom. Un mur entre les nœuds refuse la
proposition malgré la baisse d'énergie. La sélection
est disponible en C++. Les réglages de scène sont décrits
dans la [qualification Studio T26d](studio.md#studio-smoothing-selection).
Les 26 essais ciblés du noyau et les cinq régressions
Studio passent sous Windows et Linux. Les cinq nouveaux
cas passent sous ASan/UBSan. Le formatage et le nommage
des trois unités et des deux en-têtes modifiés sont conformes.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="phase-admission-policy"></a>
## T16d.1 — réalisation d'une phase avant admission physique

**Contexte et décision.** Une préférence du registre steering ne peut pas
remplacer la vitesse d'un programme engagé. U03/U06/U19–U22 demandent une
composition générique ; la frontière choisie est begin/transition de l'unique
MovementExecution, depuis MovementObservation réelle. Le guide immuable reste
la proposition canonique, pas un relevé des états physiques effectivement réalisés.
Aucun moteur, contrôleur, actionneur ou logique par nom de mouvement n'est ajouté.

D19 conserve position/support/hostState, corps, durée et événements du guide ;
une MovementPhasePolicy possédée ne propose qu'une vitesse terminale et un plafond
de coût fini/non négatif. Le noyau appelle TOUJOURS prepareMovement après cette
proposition, avec l'état initial réel, corps entier et contrôles hôtes existants.
S01/Reynolds sépare steering/locomotion, S03/OMPL distingue état et mouvement
valide, S83/Ruckig illustre l'importance de l'état cinématique complet. Ces trois
travaux indépendants motivent cette frontière, pas une garantie de jerk/optimalité
ou une reprise de leur logiciel. Les sources sont dans le
[catalogue primaire](research/refoundation_sources.md).

D20 retient la policy par shared_ptr const et révision liée au guide exact ;
un alias sans propriétaire est refusé avant callback. Les données hôtes restent
soumises à leurs vies/honnêteté explicites. Un callback par phase admise,
scratch sous MovementChecks.maximumBytes, retiré avant préparation physique ;
pic temporaire max(policy, physique), hors guide/objets/config/registre/allocateur.
Le dernier snapshot de policy rapporte phase/status/work/pic/targetChanged,
sans journal. work comprend la préparation physique ; peakBytes est seulement
le scratch du callback. S18/RAII, S03/validité et S55/Actions sont trois groupes
indépendants pour cette propriété et les refus. Métadonnées d'epochs O(1),
callbacks sérialisés/coopératifs, aucune préemption ou garantie temps réel dur.

D21 écarte mutation active, pré-calcul depuis de prétendues observations futures
et deuxième contrôleur. S01, S55 et S88/Coulter (limites dynamiques de son suivi)
sont trois groupes indépendants. La réaction est aux frontières des PHASES,
pas à chaque tick ni au milieu d'un mouvement engagé. Le streaming à horizon
glissant reste une capacité distincte, avec continuation/hold/grants à définir ;
la très longue distance et la coordination restent des exigences du produit.

**Contrat réalisé.** Le contexte emprunte guide, observation, index et indicateur
structural adjustableVelocity pendant l'appel. Cet indicateur ne donne pas une
permission métier universelle : le fournisseur hôte doit encore conserver ses
modèles autorisés et passages obligatoires. Le futur service natif de suivi
portera ces données ; l'extension générique n'est pas ce builder déjà livré.

La dernière cible, les phases takeoffAndLanding, impulsions, changements de
contact/support/hostState/extension/priorité forment des frontières fixes.
Point/support/hostState du résultat doivent être identiques au guide ; vitesse
finie et coût maximal fini explicite. Les deltas d'impulsions restent exacts
pour un état initial identique ou un guide sans impulsions. Une phase événement
NON éditable peut recalculer son delta depuis une observation déjà admise dans
les tolérances EXISTANTES : copier l'ancien delta viserait une mauvaise vitesse.
Le modèle/validateur hôte conserve ce calcul et ses bornes ; aucun nouvel événement,
aucune tolérance ajoutée. S03/S83/S55 fondent cette distinction entre état et effet.

Contact/priorité/extension ne changent jamais. Le coût du programme réalisé doit
respecter le plafond fourni ; un dépassement refuse (capability), sans baisse
silencieuse des exigences ou réutilisation de l'ancien candidat. Ce coût apparaît
dans la commande réellement proposée ; aucun coût/path/ID de recherche n'est
réécrit et aucune optimalité du parcours réalisé n'est annoncée.

Erreur de shape/énumération, exception, quota, coût, epoch, annulation ou réentrance
avant publication n'émet aucune commande. Sous autorité détenue, le protocole
existant exige une interruption physique. Un reçu inconnu bloque tout nouvel appel
de policy ; jamais de réémission cachée. Un begin/transition APPLIQUÉ adopte la
primitive effective AVANT les vérifications ultérieures, même si le reçu porte
un problème après effets. L'arrêt vise donc le mouvement réellement actif.
Le chemin sans policy conserve l'admission initiale précédente et la préparation
de jonction d'origine ; aucune activation, allocation callback ou travail nouveau
n'y est introduit. Le contrôle fixe et le report sont agrandis, à mesurer séparément.

**Qualification ciblée.** Dix-huit CTests sur chacun de Windows/Linux : cinq
nouveaux, cinq exécution, cinq séquence, package et deux consommateurs owners
statiques/persistants. Dix cas instrumentés Linux (cinq policy et cinq séquence),
deux SDK installés/consommateurs. Les cas enrichis sont recompilés/rejoués dans
les cinq catégories concernées, sans compter une seconde fois les mêmes suites.

| Catégorie | Preuve directe |
| --- | --- |
| Composition physique | Registre seek existant depuis observations réelles, guide de trois phases, corps sur support et en espace libre 3D, vitesses de passage non nulles puis arrivée observée. Aucune autorité libérée entre phases. |
| Frontières | Position/support/hostState/vitesse/forme de résultat/énumérations/coût et exception refusés ; priorité du programme gardée, dernier endpoint fixe, saut non altéré, impulsion recalculée depuis une vitesse réelle tolérée puis corps réellement arrivé. |
| Autorité | Reçu inconnu sans nouvelle évaluation, begin appliqué avec problème puis arrêt de sa primitive effective, annulation/réentrance pendant callback sans commande. |
| Ressources/epochs | Chaque grant insuffisant du petit scénario et grant exact, scratch nul, allocation amont refusée, annulation au retrait du scratch, epochs policy/monde, aucun effet/fuite. |
| Consommation/vies | Interface du SDK installé, policy conservée après retrait du handle hôte, alias sans propriétaire refusé, guide vide confirmé depuis observation exacte sans callback/actuation. |

Les scènes de ce lot sont des hôtes de forces sur support/en espace libre ;
elles ne reconstruisent pas de providers Recast/SVO. Aucun nouveau menu Studio,
service complet de suivi, évitement/ORCA ou coordination n'est qualifié ici.

**Profilage et preuve conservée.** [Archive reproductible](evidence/phase-policy.zip),
implémentation `96812a71f`, 57 981 octets, SHA-256
`c19bf9ebd1cce2b599a9c2a2f8001f15d9a75e9a7e129c700d5fae16f8d962c7`.
Elle contient commandes/logs, manifeste des sources/SDK, pilotes et FlameGraph.
La vérification des cinq catégories enrichies ne gonfle pas le total de 18 CTests
par OS ; dix catégories instrumentées et deux consommateurs installés restent
identifiés. Les cinq contrôles de sources passent ; l'écriture d'un regex de
scope a été corrigée pour ne pas ressembler à un lien Markdown, sans modifier
le vérificateur.

Debug GCC 13.3/Linux, trois runs de 1024 lots × deux corps sur guides finis de
trois phases : 1,337961 / 1,366317 / 1,393007 s, médiane 1,366317 s. Chaque run
produit `nav=724992 physics=528384 ticks=98304 peak_pmr=2024` ; contrôle
MovementExecution 1224 octets et ExecutionReport 136 octets, mesurés séparément.
Le temps inclut préparation du fixture/modèle/guide, registre seek existant,
réalisation physique et forces jusqu'à l'arrivée. Les crédits de préparation du
guide sont séparés des compteurs nav/physics, inclus au temps mural. PMR exclut
registre/modèle, diagnostics de la policy de test, vecteurs standards, contrôle
fixe et métadonnées d'allocateur : pas du RSS par agent. Aucun provider
Recast/SVO, recherche ou GUI dans cette charge ; aucune comparaison de vitesse
à un lot différent, qualification Release ou temps réel dur déduite.

Poids cpu-clock 1 246 231 000 ns ; inclusifs détectés : ForceHost 43,15 %,
SceneWorld::validate 41,53 %, MovementExecution::propose 22,18 %,
prepareMovement 16,13 %, acknowledge 14,52 %, preparePhase 9,27 %.
Piles inconnues/tronquées et recouvrements conservés, aucune répartition additive
ni coût exact d'une boucle ; absence de symbole ne signifie pas coût nul.
Le brut 1 094 492 octets sous 8 MiB a été supprimé avec son répertoire /tmp possédé,
absence indépendamment vérifiée ; PNG dérivé inspecté puis retiré. Écritures
optées ≤16 MiB/fichier APRÈS build, entrées archivées ≤4 MiB, archive ≤256 KiB.
Arbres et SDK réutilisés ; aucune écriture/reconstruction/report runtime implicite.

L'audit confirme que BestFirst, propriétaire incrémental, BinaryCost, compilateur
de séquence, path_preparation, propriétaires NavigationPlan/Session et registre
steering sont LF-identiques à la preuve Studio précédente. Seuls le propriétaire
d'exécution/son contrat et leurs tests changent. Cela ne requalifie pas tout le
produit ; les preuves antérieures, licences, Foxglove et l'édition steering
utilisateur sont conservés.

T16d reste active pour le service natif/configuration/builders et sa consommation.

<a id="path-following-native"></a>
## T16d.2 — service natif de suivi sous permissions

**Contexte et décisions.** U02/U04–U07/U16/U18–U22 demandent une composition
native configurable, pas un callback de suivi à réécrire dans chaque jeu.
PathFollowingBuilder produit maintenant une PathFollowingPolicy possédée,
consommable par MovementExecution. Elle réutilise SteeringRegistry et
prepareMovement ; les règles structurelles/événements sont partagées avec
l'autorité existante dans un helper privé. Aucun nouveau contrôleur/actionneur,
comportement métier ou moteur par domaine. Cette livraison native ne raccorde
pas encore configuration/profils, NavigationPlan/Session ni l'interface Studio.

D22 retient clé/poids/fences copiés et modèles/registre partagés, sous quota,
avec guide lié à sa révision exacte. S01/Reynolds sépare préférence/locomotion,
S03/OMPL garde la validation du mouvement entier et S18/RAII motive les vies
explicites : trois groupes indépendants, sans code importé.
D23 sélectionne depuis l'ordinal établi par observations/reçus, vers l'avant,
sous distance/nombre de phases et frontières fixes. S01, S03 et S83/Ruckig
III–IV (état complet, durée et contraintes) motivent ce choix ; pas une preuve
de suivi générique déduite des références. S88/Pure Pursuit et S89/RPP gardent
leurs hypothèses de véhicule ; pas de courbure automobile appliquée à toute 3D.
Les sources/sections/limites figurent dans le [catalogue primaire](research/refoundation_sources.md).

D24 choisit une famille FINIE EXPLICITE de poids strictement décroissants dans
[0,1] : interpolation de la vitesse du guide vers la préférence du registre,
première paire réalisable retenue. Pour chaque poids, préparer la phase courante
depuis l'observation puis la suivante vers son endpoint complet ORIGINAL ;
respecter événements et plafond absolu public de coût PAR PHASE. Ce second
mouvement est une continuation prédite, pas observée. S01/S03/S83 sont trois
fondements indépendants pour cette adaptation RGN ; elle n'est ni DWA ni Ruckig.
Une préférence unique peut échouer dans un virage malgré un guide valide.
Retiming global et streaming exigent d'autres contrats, non simulés ici.

D25 garde le pool standard local sous cap, sans cache/historique par agent,
avec contrôle des epochs, crédits et allocations après callbacks/retrait.
S18, S03 et S55/autorité motivent vies/validité/effets. Un pool standard n'offre
pas de taille de bloc normative ; son pic réel est plafonné et mesuré. Les
références ne prouvent ni ce programme, ni gain CPU ou temps réel dur.

**Contrats disponibles.** L'hôte fournit SteeringRegistry possédé, clé existante,
SteeringSettings, distance/fenêtre de cible, plafond de coût, limites de modèles/
fences/candidats/clé/scratch, liste de poids et MovementChecks. Aucun défaut
comportemental ou poids ajouté. Les setters empruntent les données jusqu'au build ;
la policy copie ses données, partage modèles/registre, emprunte monde et PMR.
Ces derniers et les programmes hôtes survivent aux handles forts/faibles.
Un alias shared_ptr sans propriétaire est refusé. Le budget de construction
inclut ses allocations payload/contrôle ; quotaControlBytes sépare le propriétaire
du quota, registre/modèles/allocateur externes exclus.

Permissions par IDENTITÉ d'objet, jamais nom ou simple égalité de révisions.
Fences strictement croissantes dans [1,P), sous révision exacte du guide final
(après smoothing éventuel). Le service expose révisions policy/entrée/permissions.
La dernière cible, événements/impulsions et frontières structurelles restent fixes.
Le hint adjustableVelocity ne peut élargir ces règles. La cible part du terminal
actuel et avance sur les segments futurs : zéro distance/fenêtre conserve ce
terminal ; un endpoint fixe peut être visé mais jamais traversé par le scan.
Aucune recherche globale du point le plus proche aux boucles/intersections.

Les refus physiques et unsupported rejettent un candidat. Exception, erreur,
epoch périmée ou quota épuisé terminent sans nouvel essai. Zéro doit figurer
EXPLICITEMENT pour essayer la vitesse du guide ; aucun ajout/repli après une
liste épuisée. La préparation peut choisir une vitesse moins proche du souhait,
sans élargir la sécurité ou modifier le guide/coût/IDs canoniques.
Le résultat local expose cible/préférence, scans/essais/poids retenu/travail/pic ;
ces diagnostics ne sont pas un certificat d'application. MovementExecution
prépare encore la proposition choisie avant toute commande, et conserve ses
reçus inconnus/arrêt observé. Réaction aux frontières des phases seulement.

Pour P phases, M modèles, F fences et K poids : setup
O(P + M log(M+1) + F + K + longueur de clé), données retenues
O(M+F+K+longueur de clé), pas de copie du monde/guide par policy. Évaluation :
deux scans d'epochs O(M), scan W borné O(W(log(M+1)+log(F+1))), au plus 2K
préparations communes puis la préparation d'admission du propriétaire.
États/candidats locaux O(1), chunks du pool plafonnés par scratch public.
Coûts hôtes/registre/physique/allocateur et données déjà partagées sont distincts.

**Qualification ciblée.** 19 CTests distincts sur Windows et Linux : cinq suivi,
cinq phase-policy, cinq sequence, trois steering et package. Les cinq catégories
de suivi et le package enrichis sont recompilés/rejoués, sans les recompter
comme nouvelles suites. Dix catégories ASan/UBSan Linux (cinq suivi/cinq policy)
et deux consommateurs SDK installés passent. Arbres/SDK réutilisés.

| Catégorie | Preuve directe |
| --- | --- |
| Sélection | Distance/fenêtre zéro, borne de scan, fences, boucle/retour, permission par objet et stratégie hôte enregistrée réellement consommée. Guide immuable. |
| Physique | Neuf arrivées réelles : six routes support/espace libre 3D, virages serrés/retours, collision du corps malgré endpoint clair, vitesse réduite pour la phase suivante et événements de saut conservés. Refus de liste/coût sans actuation. |
| Autorité | Reçu inconnu sans nouvel appel, monde modifié sous contrôle détenu puis interruption physique, annulation/réentrance/modèle périmé/exception et priorité altérée sans commande cachée. |
| Ressources | Chaque grant insuffisant setup/appel, grant exact, chaque allocation de construction injectée, scratch nul/amont refusé, erreurs aval ignorées néanmoins fatales et epochs mutées au retrait, sans fuite. |
| Consommation/vies | Nouveau header/service dans les SDK, données copiées, registre/policy retenus par l'autorité après retrait hôte puis libérés, alias vide et anciennes permissions refusés, ordinal invalide et dernier état protégé. |

La famille finie est incomplète, sans garantie d'optimalité/viabilité infinie,
jerk, naturalité universelle ou évitement d'un obstacle apparaissant au milieu
d'une phase. Les hôtes de forces de ce lot ne reconstruisent pas Recast/SVO ;
les raccords Ground/Volume haut niveau, profils et Studio gardent leur validation
propre à réaliser dans T16d. Aucun ORCA, multi-agent ou streaming qualifié ici.

**D26 — optimisation mémoire mesurée.** Le pool initial qualifié au commit
`fc7595f9a` sert les préparations successives avec ses lots par défaut. Une seule
préparation étant vivante à la fois, demander le plus petit lot de renouvellement
(`pool_options.max_blocks_per_chunk=1`) évite une réserve spéculative pour des
essais simultanés. C'est une politique technique d'allocation, pas un nouveau
réglage de mouvement ; les caps publics ne changent pas. Classes de taille,
arrondis et métadonnées restent propres à la STL ; aucune allocation exactement
d'un bloc ou complexité d'allocateur constante n'est promise. S45/WG21 N4861
mem.res.pool donne le mécanisme, S18/Per.6 demande mesure et S73 précise la
granularité/vie des arènes. Trois travaux distincts, sans allocateur maison ni
import Protobuf. Supprimer le pool ferait accumuler les scratch successifs dans
l'arène du propriétaire ; garder le lot par défaut est l'alternative mesurée.

GCC 13.3/Linux Debug, 1024 lots × six routes physiques (6144 arrivées), corps sur
support/en espace libre, virages réguliers/serrés/retours. La charge inclut setup
fixture/modèles/guide/policy, steering, préparations actuelle/suivante/admission
et forces physiques. Elle exclut providers Recast/SVO, recherche, GUI et profils
haut niveau. Crédits setup séparés des compteurs nav/physics, inclus au temps
mural. Trois mesures natives avant : 4,849073 / 4,736983 / 4,604000 s ; après :
4,732414 / 5,023452 / 4,627866 s. Médianes 4,736983 et 4,732414 s : aucun gain
CPU établi face à cette dispersion, aucun résultat Release/temps réel déduit.

Chaque run conserve `navigation=2709504 physics=1585152 ticks=294912` et les
arrivées observées dans les mêmes tolérances. Le pic PMR de la fixture passe de 27952 à 9520 octets
(−65,94 % dans cette charge). Il comprend allocations suivies du guide/policy
et scratch des services/hôte ; exclut objets fixes, conteneurs standards,
registre/modèles/programmes externes et métadonnées d'allocateur. Ce n'est ni
RSS ni mémoire totale par agent. Une seule source runtime change entre mesures,
les options/commentaires du pool ; configuration, modèles et scénarios sont
identiques. Les deux captures et leurs révisions/empreintes sont conservées.

Après ajustement : cinq catégories de suivi et package recompilés/rejoués sur
les deux OS, cinq catégories de suivi ASan/UBSan et deux SDK/consommateurs
réutilisés. Les régressions natives initiales restent identifiées dans le scope
de 19 CTests ; aucun nouveau total gonflé avec les mêmes six tests répétés.

**Preuve conservée.** [Archive native et comparaison mémoire](evidence/path-following.zip),
157 983 octets, SHA-256
`f813b935e6ed4164da9c03e16f1b69110395f2dbee43a8bfa6911844b370cac6`.
Elle lie le service `fc7595f9a` à l'ajustement `a784b27e9`, conserve commandes,
pilotes, logs, SDK/empreintes, trois mesures et une FlameGraph pour chaque version.
Entre les profils, seul path_following.cpp change ; les autres entrées de source
et le scénario sont identiques. Les sources de la référence sont vérifiées
contre Git ; celles du résultat contre l'arbre courant. Aucune copie de SDK ou
binaire dans l'archive ; les preuves précédentes restent intactes.

Poids cpu-clock respectifs : 4 618 089 875 / 4 854 270 750 ns. Inclusifs détectés
avant/après : SceneWorld::validate 50,60/50,62 %, ForceHost 39,83/39,54 %,
prepareMovement 25,79/26,81 %, Following::evaluate 13,17/14,29 %.
Les piles inconnues/tronquées et recouvrements sont conservés ; ces chiffres
ne constituent ni partage additif du CPU ni mesure exacte d'une boucle.
Un pourcentage accru sur une autre capture ne prouve pas un coût absolu accru.

Les deux bruts perf (4 009 404 et 4 213 572 octets, chacun sous 8 MiB) ont été
retirés avec leurs répertoires /tmp possédés ; absence vérifiée indépendamment.
Les PNG inspectés sont retirés par chemin canonique exact ; SVG/folded conservés.
Écritures optées ≤16 MiB/fichier APRÈS build, entrées archivées ≤4 MiB et archive
≤512 KiB. Arbres/SDK réutilisés, aucune écriture/reconstruction implicite du runtime.

<a id="owner-following"></a>
## T16d.3 — profils et admission du suivi par les propriétaires communs

**Contexte et décisions.** U04/U07/U18–U22 demandent des services natifs composés
par les builders, avec configuration commune/profil/requête. Le suivi natif ne
doit pas imposer extraction/reconstruction du guide et une seconde autorité.
D27–D30 raccordent le résolveur et les propriétaires existants ; aucune logique
de suivi par domaine, de mouvement métier ou d'actionneur supplémentaire.

D27 conserve remplacement de sections typées, présence explicite et provenance,
avec validation de chaque couche. S69/Spring (configuration structurée et ordre),
S70/ROS Parameter API (propriétaire/validation atomique) et S79/Protobuf Field
Presence sont trois projets indépendants. Aucun format/framework importé.
Alternatives écartées : fusion récursive implicite, property bag, modification
live d'une autorité ou réglages de steering concurrents.

D29 retire la copie de SteeringSettings de PathFollowingSettings. Le builder
natif reçoit maintenant `steering(registre, réglages)` ; le raccord utilise la
section steering résolue commune. NavigationSettings/Overrides ajoutent following :
sélection native, poids et maximumPolicyBytes. Les spans d'entrée sont empruntés
pendant resolve seulement ; les poids choisis sont copiés dans un bloc PMR
immuable partagé par NavigationConfiguration et ses copies/plans/sessions.
S18/RAII, S74/ownership/allocate_shared et S73/vie des arènes fondent ce partage ;
trois travaux distincts, pas une preuve automatique du programme. Alternatives :
vecteur recopié par agent ou span hôte conservé au-delà du resolve.

Le resolve avec ressources ajoute maximumFollowingCandidates/maximumFollowingBytes.
Chaque couche respecte borne globale de collection, clé et limites de sélection ;
le travail est cumulatif et les valeurs nulles gardent leur sens. Collection,
travail, mémoire et allocation ont leurs refus propres. Le resolve sans grant
refuse ces inputs avec resourcesRequired ; aucune collection copiée sans bornes.
Un bloc de base non modifié est partagé sans nouvelle allocation/ancestry,
après validation sous les nouvelles limites. FollowingConfigurationStatistics
distingue nouveaux octets et partage : zéro nouvelle allocation ne signifie
pas zéro mémoire héritée. La cap couvre le bloc/poids/contrôle alloués sous PMR ;
copies de clés/valeurs standard, objet propriétaire du quota et allocateurs
externes restent séparés. Longueurs de clés bornées, pas une promesse RSS totale.
Réentrance ou mutation du builder depuis l'allocateur ne publie pas de résultat.

D28/D30 construisent la policy sur le DERNIER guide au transfert/admission,
après smoothing éventuel. S18/ownership, S03/validité du mouvement et S55/autorité
et effets sont trois groupes indépendants. Alternatives : policy attachée avant
transformation puis supprimée silencieusement, contrôleur/wrapper concurrent,
remplacement d'une commande engagée. Sources/limites dans le
[catalogue primaire](research/refoundation_sources.md).

**API disponible.** Plan.follow(destination, execution, input, preparationWork)
exige un optional VIDE ; Session.follow(execution,input,work) conserve son unique
MovementExecution. input fournit registre possédé, permissions de l'exact guide
et révision de policy. Réglages/poids/checks viennent de la configuration résolue.
Le service disponible n'est pas activé implicitement : execution/admit existants
sélectionnent le mode sans suivi ; le refus de follow ne s'y replie jamais.

Le plan conserve son grant d'exécution initial ; preparationWork ne le renouvelle
pas et un ancien grant épuisé refuse avant allocation. La session reçoit le grant
explicite de préparation/exécution. Slots occupés, autorités non résolues et
identités réutilisées sont refusés avant travail/allocation. Échec de préparation :
guide conservé, sauf annulation/réentrance/perte de snapshot du propriétaire.
Les modèles/permissions et le registre sont possédés par la policy transférée ;
monde/PMR gardent leurs vies explicites. Une session peut planifier une nouvelle
proposition sans modifier son exécution déjà engagée.

L'ancienne exécution Session TERMINALE est retirée sur l'appel explicite avant
publication de la suivante. Retrait PMR/modèles et dernier registre de setup
restent dans les guards ; leurs callbacks ne peuvent publier une nouvelle
admission par réentrance après sortie du guard. Le résultat committed signale
le transfert/adoption, jamais des effets physiques. Son snapshot following
rapporte construction/révisions/configuration/statistiques ; le problème global
et committed restent à lire, notamment après un callback de retrait. Le corps
avance uniquement par observations, préparation de phase et reçus existants.
Ni nouvelle vitesse canonique, reanchor par proximité ou grant renouvelé.

```cpp
const auto* guide = plan->prepared(); // Borrow for permission binding only.
NavigationFollowingInput following{steeringRegistry,
    {permissionRevision, guide->revision(), authorizedModels, fixedJunctions},
    policyRevision};
auto admitted = plan->follow(execution, executionRevision, following, preparationWork);
// If committed, retain execution and drive observations/receipts/interruption.
// Construction success is not observed motion or a future validity certificate.
```

**Qualification ciblée.** 28 CTests distincts par OS Windows/Linux : cinq nouveaux,
cinq suivi natif, six owners/native smoothing, quatre configurations, trois
profils, une configuration steering, trois sessions et package. Toutes les cibles
sélectionnées sont reconstruites, y compris le consommateur natif du smoothing.
Dix catégories ASan/UBSan Linux (cinq owners/cinq suivi natif) passent ; les deux
SDK/consommateurs installés exercent aussi les nouveaux contrats. Les répétitions
de catégories enrichies ne gonflent pas ces totaux. Aucune campagne des solveurs
ou du desktop inchangé.

| Catégorie | Preuve directe |
| --- | --- |
| Configuration | Couche masquée invalide, surcharge interdite même égale, zéro explicite/provenance, caps globaux, snapshot des poids puis partage des copies/base sans allocation, une section steering nécessaire. |
| Composition | Huit parcours réels Ground/Volume, statiques/incrémentaux, ouverts/avec obstacle ; catalogue hôte et sélection explicite, following du profil et steering de requête réellement consommés. Huit vitesses de passage non nulles, six raccourcis effectifs puis arrivées observées. Deux parcours avancés confirment le même flux lissé/suivi. |
| Transactions | Permissions d'ancien guide, stratégie absente et policy quota nul refusés sans repli/transfert ; slots occupés et réutilisation d'identité refusés avant allocation. |
| Autorité | Reçus inconnus sans évaluation supplémentaire, annulation/réentrance/epochs depuis allocateur, retrait d'ancienne policy terminale ou dernier registre ; aucune commande cachée ni nouvelle autorité après retrait non gardé. |
| Ressources/vies | Chaque grant insuffisant résolution/policy, grant exact, chaque allocation du bloc de configuration injectée, scratch/amont et retraite en échec sans fuite ; un grant frais de préparation ne ressuscite pas celui de l'exécution statique. SDK installé et registre retenu par l'autorité. |

Scènes : hôte de développement avec forces, corps AABB et contacts/gravité
déclarés. Le Ground est ici coplanaire, le Volume est l'espace 3D libre déclaré.
La consommation Studio, repères/dimensions supplémentaires, steering continu,
ORCA/coordination et très longue distance restent ouverts ; cette tranche
ne clôt ni naturalité universelle, ni toutes les intentions du steering.

**Profilage et preuve conservée.** [Archive reproductible](evidence/owner-following.zip),
implémentation `08a48e124`, 135 525 octets, SHA-256
`c59f1909421485568aef99a754be3aac71b9e1540880bec0fd6edaba4ce4ac74`.
Commandes/logs, pilotes, empreintes source/SDK et FlameGraph inclus. L'archive
retient le dernier scope complet avec TOUTES ses cibles reconstruites ; les
premières validations partielles sont exclues, sans gonfler le compteur de suites.

GCC 13.3/Linux Debug : trois runs natifs de 32 lots × huit parcours = 256 arrivées
par run. Temps 3,820120 / 3,483608 / 3,564274 s, médiane 3,564274 s.
Chaque run produit `journeys=256 curved=256 smoothed=192 work=27635584
steps=22528 peak_pmr=40902`. La charge inclut fixtures/providers/catalogues/
profils, recherches statiques/incrémentales, préparation/smoothing/suivi et forces
hôtes jusqu'à l'arrivée observée. Le compteur work exclut le grant physique
séparé, inclus au temps mural. PMR exclut contrôles fixes, conteneurs standards,
modèles/registre/programmes externes et métadonnées d'allocateur : pas du RSS
par agent. Charge différente du lot natif sans providers, aucun gain comparatif
CPU/mémoire ou résultat Release/temps réel dur annoncé.

Poids cpu-clock 3 497 487 000 ns ; inclusifs détectés : MovementSearchSpace
57,61 %, MovementSearchGraph 50,86 %, prepareMovement 31,47 %, SceneWorld::validate
24,28 %, ForceHost 5,17 %, Following::evaluate 1,29 %. Piles inconnues/tronquées et
recouvrements conservés ; pas une répartition additive ni le coût exact d'une
boucle. L'absence d'un petit stage dans les échantillons ne prouve pas coût nul.
Cette trace situe les coûts ; elle ne justifie pas à elle seule un nouveau cache
ou une modification des solveurs avant la consommation Studio.

L'audit confirme BestFirst, propriétaire incrémental, BinaryCost, compilateur de
séquence, préparation/sampling physique, steering/smoothing et MovementExecution
LF-identiques au lot natif précédent. Les owners de composition/configuration et
le builder de suivi sont les surfaces changées. Les preuves précédentes, licences,
Foxglove et l'édition steering utilisateur restent conservés.

Brut perf 3 040 796 octets sous 8 MiB retiré avec son répertoire /tmp possédé ;
absence vérifiée indépendamment. PNG inspecté puis retiré par chemin canonique
et empreinte, SVG/folded conservés. Écritures optées ≤16 MiB/fichier APRÈS build,
entrées archivées ≤4 MiB, archive ≤256 KiB. Arbres/SDK réutilisés ; aucune écriture,
reconstruction ou collecte de rapports implicite dans le runtime.

<a id="guide-recovery"></a>

## Raccord local à un guide après déviation — T28a

Le suivi linéaire peut activer `maximumRecoveryPhases`. À la fin
d'une phase appliquée, l'autorité conserve le corps sous le même
grant. Si la position ou la vitesse diverge, le temps, l'appui,
l'état hôte et la propriété doivent encore correspondre. Une
observation nouvelle à cette frontière suit le même protocole.
La reprise démarre à l'état complet observé.

Le raccord examine les extrémités du guide résident dans l'ordre.
Il écarte une extrémité déjà dépassée dans l'axe local et s'arrête
à une clôture imposée, une phase stationnaire ou un changement
de modèle, d'appui, d'état hôte ou d'effet. Le candidat rejoint
l'état complet du point retenu avec une durée égale au créneau
réservé dans le guide. Le modèle d'origine et la validation du
monde déterminent sa faisabilité et son coût. Les phases en aval
conservent leurs validations d'admission avant commande.

La transition garde l'identité et l'ordre des commandes. Le curseur
reste sur la phase terminée jusqu'au reçu appliqué. Un reçu inconnu
retient la commande en attente. Sans raccord admissible, le noyau
demande le repli de l'hôte et attend l'arrêt observé. Une éventuelle
nouvelle recherche passe par la session existante depuis cet état.
Le suivi orienté, l'évitement coordonné et le transfert régional
conservent leurs contrats spécifiques.

Pour W phases résidentes examinées, F clôtures et M modèles
autorisés, les contrôles de progression et de permission coûtent
O(W × (1 + log(F+1) + log(M+1))). Chaque préparation physique
consomme le grant cumulatif. La reprise conserve O(1) état propre
et réutilise le guide. Un seul essai physique occupe la mémoire
temporaire à la fois, sous le plafond de la préparation existante.
Les budgets du monde et de l'actuation hôte sont séparés.
[Detour, correction de corridor](https://recastnav.com/classdtPathCorridor.html) ·
[Coulter, visée en avant](https://publications.ri.cmu.edu/implementation-of-the-pure-pursuit-path-tracking-algorithm) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[D* Lite, départ mobile](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf)

Les 58 contrats ciblés passent sous Windows et Linux. Les quatre catégories
du lot couvrent l'impulsion latérale avec arrivée Ground et Volume,
le point déjà dépassé, la collision lors du raccord, les refus
sur clôture ou quota et le reçu inconnu. Après le refus du
premier point, un raccord de deux phases est exécuté jusqu'à
l'arrivée prévue au temps 6. Un Plan Ground et une
Session Volume exercent la reprise sur un guide réellement lissé.
Le raccord consomme 21 et 17 crédits sur ces deux guides, avec
respectivement 1 536 et 3 368 octets PMR résidents, identiques
avant et après la proposition. Les pics de préparation du parcours
sont de 8 128 et 1 088 octets. Ces mesures concernent les bancs et
excluent l'actuation physique, qui utilise son propre grant.
Le formatage et le nommage des neuf fichiers C++ modifiés passent.
T28a couvre la reprise locale. La [replanification après un arrêt](#stop-replanning)
relève de T28b. Le raccord entre fenêtres garde sa propre qualification.

<a id="stop-replanning"></a>

## Replanification depuis un arrêt confirmé — T28b

`NavigationSession::reanchorFromStop` vérifie un reçu
d'interruption appliqué avant de lire la source du nouveau
départ. La position, la vitesse, l'appui et l'état hôte doivent
confirmer l'observation de l'arrêt. Le corps doit être libéré
et la version et l'heure cohérentes. Le monde physique et la
vue de recherche doivent correspondre. Une demande d'arrêt
avant le premier effet ou un reçu inconnu ne fournit pas
cette preuve.

Après une édition, T77 accepte une observation nouvelle du même corps
libre et du même état complet, sous une révision strictement plus récente
du même monde. La version de l'observation avance et son heure reste
monotone. Le monde courant et la vue de recherche doivent avoir adopté
cette révision. Cette branche exige un connecteur explicite et sa
validation physique sous la nouvelle géométrie. La validation de la
première commande reste liée à l'observation de la préparation.
Les autres utilisateurs de la preuve d'arrêt conservent leur égalité
de révision.
[LaValle, observation et retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord d'états physiques](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

Un état canonique exact peut déplacer le départ de D* Lite ou
de D*. Au même départ, un nouvel épisode explicite réutilise
le solveur, y compris LPA*, avec la révision de requête et les
crédits fournis. Le graphe conserve sa révision. Un solveur
tiers peut refuser cette opération et demander un redémarrage.

Pour un arrêt hors graphe, l'appelant peut proposer une action
incidente à l'ancre. La source fournit le modèle et la durée.
Le noyau prépare le raccord physique depuis la pose arrêtée,
avant d'adopter l'épisode. Il recompilera ce raccord avec le
suffixe, dans le plafond commun de phases et de préparation.
Le coût canonique est comparé au suffixe exact. Le coût du
raccord est rapporté à part. Sans modèle, appui, couverture
ou budget suffisants, la recherche garde son ancien départ.

L'admission retient l'observation comme borne de fraîcheur.
Une nouvelle commande doit encore partir du même état
physique confirmé et d'une identité distincte. La préparation
ne réclame aucun effet du premier propriétaire. La reprise
concerne une seule vue résidente et un seul raccord explicite.
Elle n'explore pas implicitement les ancres voisines.

La reprise retient O(1) données. Le contrôle de départ est
alloué avant l'adoption et libéré à l'admission ou à l'abandon.
Le coût du modèle, du fournisseur et de la préparation du
corps est couvert par les quotas existants. Le suffixe
réutilise le solveur et le graphe au lieu de dupliquer leurs
états. La comparaison des coûts porte sur les phases que la
session préparait déjà, plus au plus une phase de raccord.
[Koenig et Likhachev, départ mobile](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf) ·
[Detour, limites de la correction locale](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validité de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

Les 49 tests ciblés passent sous Windows et Linux. Les bancs
Ground et Volume parcourent le refus d'un raccord local,
l'interruption à issue inconnue, la libération puis la nouvelle
arrivée. Le cas hors graphe vérifie les refus pour manque de
raccord, quota, collision et couverture. Le cas LPA* ouvre un
nouvel épisode au même départ et refuse une observation
périmée au premier ordre. Formatage et nommage ciblés vérifiés.

| Arrêt | Domaine | Crédits de l'adoption | Crédits de préparation et recherche | Crédits d'exécution |
| --- | --- | ---: | ---: | ---: |
| Canonique | Ground | 12 | 730 | 212 |
| Canonique | Volume | 23 | 2 842 | 890 |
| Hors graphe | Ground | 31 | 803 | 325 |
| Hors graphe | Volume | 317 | 3 758 | 1 003 |

La colonne préparation et recherche mesure le grant total de
l'épisode et inclut l'adoption ainsi que les refus préalables
facturés sur ce grant. L'actuation possède ses propres crédits.
Le contrôle de départ du banc occupe 440 octets pendant la
préparation et retrouve sa taille de base à l'admission.
T28b est qualifiée pour une vue locale cohérente et une action
de raccord explicite. Le [relais dévié](#regional-frontier-recovery)
traite la continuité sous le propriétaire courant.

<a id="stopped-connector-live-revision"></a>

### Révision courante pendant la préparation du départ — T173 P01

`reanchorFromStop` vérifie la révision physique de l'observation après la
résolution de l'état canonique, après la description du connecteur et après
sa préparation physique. Une source hôte peut publier le monde courant
pendant ces opérations, alors que la vue du graphe reste valide. Si seule
la révision courante change, la session rend `invalidUpdate` avec `stale`.
Elle conserve l'épisode et l'autorité déjà arrêtée. Le rapport impute le
travail déjà effectué au budget fourni. La validation physique est évitée
si la source a déjà rendu l'observation périmée. Une publication pendant
la validation écarte son résultat avant l'adoption.

Les comparaisons ajoutent O(1) temps et espace, hors recherche de révision
chez l'hôte. Les contrôles de source, de graphe et de budgets conservent leur
ordre avant la prise d'effet. Valider jusqu'au bout puis rejeter ferait un
appel physique sur une observation connue comme périmée. Copier le monde
courant pour figer sa révision ajouterait de la résidence et changerait le
contrat de l'hôte. Les comparaisons supposent des révisions honnêtes et des
appels sur le thread propriétaire. La commande suivante relève toujours de
l'admission sur observation réelle.

Nav2 peut attendre une vue à jour avant le contrôle sous un délai configuré.
MuJoCo conditionne la reprise d'un pas à l'identité des entrées déjà calculées.
L'odométrie PX4 distingue l'heure d'échantillon et les réinitialisations de
l'estimation. RGN applique ces principes avec ses propres révisions et reçus.
[Nav2, contrôle et fraîcheur](https://api.nav2.org/nav2-rolling/html/controller__server_8cpp_source.html),
[MuJoCo, continuation d'un pas](https://mujoco.readthedocs.io/en/stable/programming/simulation.html),
[PX4, VehicleOdometry](https://docs.px4.io/main/en/msg_docs/VehicleOdometry).

Le témoin `rgn.navigation-session-stop-connector` a reproduit un appel
inattendu au validateur sous Windows avant la correction. Après correction,
il vérifie trois points de publication, avec zéro validation si l'état ou la
description a périmé le départ et un résultat écarté si le monde change pendant
la validation. Les témoins de réouverture, d'arrêt canonique au même départ,
d'autorité mobile et de redémarrage après publication passent aussi.
Les cinq CTests passent sous Windows et Linux x64 (WSL) à partir des arbres
existants. Clang-tidy analyse les deux unités et couvre 61 fichiers sans
diagnostic, avec 641 fichiers hors portée. Clang-format 22.1.8 vérifie
702 fichiers. Le contrôle structurel passe 5/5.
[Périmètre](../tools/test/DEVELOPMENT.md).

<a id="regional-frontier-recovery"></a>

## Raccord depuis une frontière régionale déviée — T28c

Un reçu de fin de fenêtre appliqué peut signaler `recoveryNeeded`
avec un écart de pose ou de vitesse. L'appui, l'état hôte, l'horloge
et le propriétaire doivent encore concorder. Le nouveau permis
fourni à `MovementExecution::proposeRegionalContinuation` lie les
deux révisions, le corps et le grant, l'observation réelle et une
branche de freinage admissible. Le modèle de la première phase
entrante est repris avec cette observation. La fin de phase, le
suffixe et l'horloge du trajet sont conservés. Le monde valide le
corps le long du raccord sous les mêmes quotas.

L'hôte vérifie le permis et l'observation dans la transaction qui
initialise le mouvement. L'exécution attend le reçu portant le bon
permis avant de rendre la fenêtre précédente. Elle garde les deux
fenêtres après un reçu inconnu ou un écho de l'ancien permis, même
si l'hôte a déjà appliqué la transition. En cas de refus ou de
couverture physique manquante, elle demande l'interruption à
l'hôte, qui doit disposer d'une protection applicable à la pose
réelle. Dans les bancs de refus, les fenêtres restent sous le
grant courant jusqu'au reçu d'arrêt. Un préfixe confirmé peut
subsister sans arrivée. Le recalcul après cet arrêt relève d'un
autre épisode.

Le raccord tente une seule préparation, avec O(1) travail et
mémoire propres hors validation du modèle et du monde. Il réutilise
les fenêtres et le guide existants. Une projection de la pose ne
prouverait pas le déplacement. Relancer la recherche à chaque
écart ferait perdre le suffixe même si le raccord est possible.
Le chemin physique doit rester validable dans le monde courant.
[Detour, réparation locale](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[Fraichard et Asama, sûreté du mouvement](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, reçus et effets](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

| Domaine | Fenêtres | Raccords | Crédits des raccords | Pic physique PMR (o) | Deux fenêtres (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 3 | 93 | 93 888 | 48 800 |
| Ground | 12 | 11 | 341 | 93 888 | 48 800 |
| Volume | 4 | 3 | 39 | 12 136 | 2 272 |
| Volume | 12 | 11 | 143 | 12 136 | 2 272 |

Les bancs alternent un écart porté par le reçu et un écart observé
après celui-ci. Les autres cas exercent l'absence de renouvellement,
le rejet de l'ancien permis, la révocation et la perte de couverture.
Les 32 tests ciblés passent sous Windows et Linux, avec les mêmes
mesures. Les quatre bancs de renouvellement passent sous ASan et UBSan.
Le formatage et le nommage des trois fichiers C++ modifiés passent.
Les mesures excluent les contrôles hors PMR, le RSS et l'actuation.
Le [banc de couverture distante](#regional-mixed-coverage) rejoue
séparément la perte d'une région et le freinage après 32 passages.

<a id="regional-stop-replanning"></a>

## Recalcul d'un itinéraire depuis un arrêt régional — T28d

Le premier raffinement peut recevoir un `RegionalStoppedDeparture`.
L'appelant choisit le suffixe dans la topologie courante en gardant
la destination abstraite. Le raffinement vérifie les deux extrémités
du suffixe et le reçu appliqué de l'ancienne exécution avant de charger
une fenêtre. Un reçu inconnu, une observation périmée ou une autre
destination sont refusés à ce stade. L'ancien guide et ses fenêtres
sont libérés au règlement de l'exécution régionale. L'observation
confirmée reste disponible même après cette libération. La topologie
peut changer de révision. T28d garde la révision physique du reçu.
[T78](#regional-resumption-after-world-edit) ajoute le cas d'une édition
du monde après l'arrêt.

Lorsque le corps est hors ancre, l'hôte fournit un modèle autorisé
et une durée. Le monde valide le mouvement de l'arrêt réel à l'état
canonique de l'ancre. La préparation commune ajoute ce mouvement
devant la première fenêtre, avec ses quotas de phases, de mémoire
et de travail. La vérification des coûts canoniques porte sur le
suffixe seul. Une erreur du raccord ne permet pas d'exclure un port
au motif que son raffinement aurait démontré l'absence de chemin.

L'admission exige une autre identité d'exécution et la première
commande confirme la fraîcheur de l'observation arrêtée. La suite
utilise les permis de passage existants. Le préfixe est une preuve
de progression distincte de l'arrivée. La reprise conserve O(1)
métadonnées de contrôle et prépare au plus une phase supplémentaire
dans la première fenêtre. Les coûts du monde et du modèle sont
facturés au grant, et la taille des résumés dépend de la topologie
et du chemin sélectionné. Le graphe ne reçoit aucun sommet artificiel.
La première jonction reste fixe. Le lissage de ce raccord et son
admission par une politique de suivi restent à composer.
[Botea, Müller et Schaeffer, raffinement local](https://webdocs.cs.ualberta.ca/~jonathan/publications/ai_publications/jogd.pdf) ·
[Koenig et Likhachev, départ dans le graphe](https://publications.ri.cmu.edu/d-lite) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

Le raffinement peut recevoir une ressource dédiée aux fenêtres.
La résolution de l'étape, les données de recherche et la préparation
restent sur la ressource du plan. La mesure de la fenêtre suit son
propriétaire, y compris après transfert du plan ou invalidation
par une révision de la topologie.

| Domaine | Fenêtres de l'itinéraire initial | Crédits totaux | Crédits depuis la nouvelle sélection | Pic physique PMR (o) | Deux fenêtres (o) | Pic des résumés (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 3 199 555 | 1 782 903 | 94 184 | 48 800 | 800 |
| Ground | 12 | 8 866 587 | 7 449 863 | 94 184 | 48 800 | 1 696 |
| Volume | 4 | 154 150 | 90 688 | 12 432 | 2 272 | 800 |
| Volume | 12 | 401 230 | 337 696 | 12 432 | 2 272 | 1 696 |

Chaque parcours positif applique un freinage depuis une frontière
déviée, ferme le port initial, reprend par le port alternatif et
observe l'arrivée à la destination initiale. Les deux ports du banc
relient les mêmes ancres avec des durées distinctes. Les refus couvrent
l'arrêt non confirmé, le mauvais suffixe, la pose périmée avant
chargement et après préparation, l'identité réutilisée, le raccord
physiquement refusé, la couverture manquante et `noPath`.
Le pic physique inclut la phase supplémentaire. Les mesures
excluent le RSS, le contrôle hors PMR et l'actuation de l'hôte.
Le banc réutilise un grant cumulé pour l'aller initial et la reprise.
Les 42 tests ciblés passent sous Windows et Linux avec les mêmes
compteurs. Les trois bancs de reprise passent sous ASan et UBSan.
Le formatage et le nommage des sept fichiers C++ modifiés passent.

<a id="regional-resumption-after-world-edit"></a>

## Reprise régionale après révision du monde physique

Une nouvelle révision physique invalide l'ancienne vue. Le
raffinement T78 exige un reçu d'arrêt appliqué, un échantillon
plus récent du même corps libre dans le même état complet et un
connecteur explicite sous la nouvelle révision. La session et le
raffinement utilisent la même règle de fraîcheur. Le raffinement valide
la provenance avant de charger une fenêtre. L'observation, l'identité précédente
et la référence au modèle sont copiées en O(1) espace et temps.
Le préparateur valide le connecteur jusqu'à l'ancre. L'exécution
précédente sert à établir la preuve d'arrêt avant le chargement.
L'hôte fournit la destination abstraite du suffixe. Le raffinement
vérifie qu'elle correspond au dernier état du chemin sélectionné.
La première commande demande une nouvelle
identité et confirme encore l'état observé.
[Botea, Müller et Schaeffer, abstraction et raffinement](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité physique](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, preuve d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

Le banc ferme un port derrière le corps arrêté, refait la sélection
sur la nouvelle vue et observe le raccord et l'arrivée à la destination
initiale. Une observation périmée, simplement réétiquetée, modifiée
ou sans connecteur est refusée avant chargement. Un connecteur
sans durée positive est refusé à ce stade aussi. Le quota de détail
et la couverture physique sont exercés séparément. Si la première
fenêtre a été nécessaire pour vérifier un raccord, elle est rendue
au refus. Les cas historiques de résultat inconnu et de reprise
dans une même révision sont rejoués.

| Domaine | Régions du parcours initial | Crédits cumulés | Crédits de reprise | Pic physique PMR (o) | Fenêtres résidentes (o) | Pic des résumés (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 3 791 598 | 2 374 946 | 94 184 | 48 800 | 800 |
| Ground | 12 | 9 458 686 | 8 041 962 | 94 184 | 48 800 | 1 696 |
| Volume | 4 | 155 329 | 91 867 | 12 432 | 2 272 | 800 |
| Volume | 12 | 402 465 | 338 931 | 12 432 | 2 272 | 1 696 |

Mesures identiques sur Windows et Linux x64. Les crédits de reprise
incluent les refus du banc et la préparation du raccord. Les deux
longueurs gardent le même pic de détail physique dans chaque domaine.
Les résumés abstraits croissent avec le trajet. Les 14 cas ciblés
passent sur les deux plateformes. Ces mesures portent sur le PMR
du banc, hors contrôle fixe, RSS et actuation de l'hôte.
Les trois cas de reprise passent aussi sous ASan et UBSan sous Linux.

Le raffinement régional accepte aussi un connecteur explicite de
durée positive quand le corps est déjà exactement à l'ancrage.
Le modèle prépare un maintien et le monde révisé doit en certifier
la trajectoire entière. Cette phase peut aligner le départ avec
le raccord d'un autre corps. La supprimer laisserait ce maintien
hors du calendrier. Le banc natif `restart-stationary` vérifie
ce cas sur Ground et Volume, y compris le refus en l'absence
de couverture et l'arrivée à la destination d'origine.
[Phillips et Likhachev, maintien dans un intervalle sûr](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord de primitives aux états](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation continue des chemins](https://lavalle.pl/planning/ch5.pdf)

<a id="regional-availability-recovery"></a>

## Reprise après retour du détail régional — T46

Le fournisseur signale `missingData` sur le successeur. Le pilote
conserve le préfixe confirmé et demande l'interruption à l'autorité
active. Après règlement du reçu d'arrêt, les fenêtres et le chemin
périmé peuvent être rendus. L'hôte conserve l'intention et publie
la disponibilité par une révision de la même topologie.

`RegionalRouteRepair::refreshTopology` vérifie que cette révision
est publiée, strictement plus récente et compatible avec la révision
du monde physique. Elle garde le grant existant, incrémente la
révision de requête et retire les exclusions de l'ancien snapshot.
La mise à jour coûte O(1) temps et état, sans allocation, hors coût
des lectures de révision du fournisseur. Un événement répété,
périmé ou non publié ne charge aucune géométrie et ne crée aucune
recherche. Une autre révision du monde physique rend le reçu d'arrêt
incompatible avec ce contrat.

Après l'événement, l'appelant sélectionne de nouveau le suffixe et
affine le premier guide via `RegionalStoppedDeparture`. Le banc
avance l'horloge de l'observation à l'arrêt avant la reprise et
confirme l'arrivée sous une nouvelle autorité. Une recherche
incrémentale pourrait réutiliser le travail avec des deltas
d'arêtes attestés. Le fournisseur de ce lot donne une révision
complète, donc la sélection du suffixe repart de l'ancre d'arrêt.
Le pilote reste responsable de l'abonnement aux événements de
disponibilité.
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Koenig et Likhachev](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)

| Domaine | Fenêtres initiales | Crédits totaux | Crédits après l'arrêt | Pic physique PMR (o) | Pic des résumés PMR (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 3 495 384 | 1 782 920 | 106 976 | 800 |
| Ground | 12 | 9 162 480 | 7 449 944 | 106 976 | 1 696 |
| Volume | 4 | 156 536 | 92 539 | 12 432 | 800 |
| Volume | 12 | 411 016 | 346 947 | 12 432 | 1 696 |

Durant l'attente, le banc mesure zéro crédit de navigation
supplémentaire et zéro octet PMR retenu pour les fenêtres et le
chemin. La prise en compte de la révision coûte un crédit.
Le pic inclut le diagnostic de chargement du successeur.
Les crédits excluent le maintien physique du corps par l'hôte.

Les 48 tests ciblés passent sous Windows et Linux. Les trois
catégories T46 passent sous ASan et UBSan avec les mêmes compteurs.
Les refus couvrent le quota de travail, le plafond de chargement,
le changement de révision physique et le débordement de la
révision de requête. Le contrôle des anciens reçus terminaux
vérifie la restitution de la séquence en plus des fenêtres.

## Diagnostic de cible de phase — correction lors du raccord Studio

Studio révèle un rapport targetChanged toujours faux malgré des commandes
préparées avec une vitesse terminale différente du guide. GDB confirme la
sélection ; la comparaison retenait une référence à request.terminal, puis
affectait ce même objet avant de comparer. Le correctif copie la valeur initiale
pour la comparaison. Aucun choix de vitesse, préparation physique, commande,
tolérance ou quota n'est modifié ; ce diagnostic n'est toujours pas un reçu
d'effet appliqué. Les principes de contrat/valeur (S18), retour de progression
(S55) et mesure numérique explicite (S77) restent distincts d'une preuve du code.

La catégorie composition phase-policy exige maintenant targetChanged=true sur
le premier mouvement et la transition modifiés, puis false sur le point final
fixe. Le test échoue avant correction et passe après. [Preuve bornée](evidence/policy-target-diagnostic.zip)
de 7 483 octets : base `3dd942772`, quatorze logs, onze CTests Windows et Linux,
cinq catégories ASan/UBSan phase-policy Linux et SDK existants mis à jour.
Les cinq catégories de suivi physique natif sont les seules régressions ajoutées
au protocole directement concerné ; ni Studio, ni tous les solveurs ne sont
qualifiés par ce passage. Le portage Studio reste dans objectif.md.

<a id="steering-kinematic-targets"></a>
## Cibles cinématiques et préférences — T16e.1

U05/U06 demandent des stratégies composables sans état d'agent dans le registre
partagé. Le contrat initial ne portait qu'une position cible. S01/[Reynolds,
seek/flee et pursuit/evasion](https://www.red3d.com/cwr/steer/gdc99/),
S05–S06/[RVO2, Using](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/using.html)
et S82/[Nav2 Controller](https://api.nav2.org/nav2-rolling/html/classnav2__core_1_1Controller.html)
étayent la séparation observation/préférence/réalisation. Trois projets distincts,
aucun code repris. Nav2 reçoit pose/vitesse courantes et chemin séparément ; ses
types ROS ne sont pas importés. Ces sources ne prouvent pas une interception,
la réalisation physique ou la sécurité de notre formule.

**D42 — Données et propriété.** SteeringTerm conserve une position et peut
emprunter un SteeringTargetMotion immutable : vitesse, repère versionné,
révision d'observation, sampledAt, validUntil. Avec motion, la position est celle
de sampledAt ; sans motion, c'est un point fixe déjà dans le repère observé.
SteeringEpoch fournit le repère/temps de l'évaluation, facultatif pour les seuls
points fixes, obligatoire pour une observation cinématique. Identités/révisions
non nulles, valeurs finies et sampledAt <= now <= validUntil sont exigés ;
repère incompatible, donnée absente ou observation future/expirée ont des erreurs
explicites. Le contexte du résultat n'est pas un certificat de monde. Les révisions
sont de la provenance : aucun état caché ne détecte à la place de l'hôte un recul
de son horloge ou de ses observations.

Le pointeur const est emprunté pendant l'appel synchrone, comme les clés/termes ;
il ne doit pas changer ni disparaître pendant cet appel. Registre, callbacks et
résultat n'en retiennent aucune référence. L'hôte possède cohérence et mémoire
des snapshots. Alternative écartée : recopier 72 octets de motion dans chaque
terme ou capturer l'état d'une cible dans une closure partagée. Pas de nouvelle
base d'acteurs/index spatial dans le service de préférence.

**D42 — Paramètres et extension.** SteeringSettings contient les blocs typés
facultatifs FleeSettings.safeDistance et SteeringPredictionSettings.maximumPredictionTime.
Tous les blocs présents sont validés, même masqués par un autre profil. La section
entière suit la résolution commune/profil/requête, permissions, snapshots et
provenance existants. Absence ne crée pas de défaut comportemental ; sélectionner
une stratégie exigeant un bloc absent refuse. MATCH_VELOCITY réutilise les limites
communes de vitesse/accélération. Pas de catalogue universel de paramètres,
enum fermé de stratégies, fusion implicite ou nouveau résolveur.

Chaque entrée peut fournir un SteeringValidation sous les mêmes crédits/scratch/
contrats de non-réentrance que son calcul. Les préconditions sont vérifiées même
pour poids nul ; le calcul pondéré reste omis pour ce poids. Données cinématiques
fournies, clés et configuration sont toujours validées. Pas de branchement du
registre sur les noms d'algorithmes. Les callbacks existants sans validateur
gardent leur protocole ; leur configuration capturée reste immutable et sous
responsabilité hôte. Un callback bloqué n'est pas préempté.

| Préférence | Calcul et conditions |
| --- | --- |
| rgn.flee | Direction opposée au décalage tant que distance < safeDistance ; préférence nulle au seuil/au-delà ou en coïncidence, sans direction inventée. |
| rgn.match-velocity | Vitesse de cible explicitement observée, puis bornes communes de croisière et variation depuis la vitesse réelle ; aucune vitesse nulle supposée faute de donnée. |
| rgn.pursue | SEEK sur la position prédite, âge inclus une fois et anticipation min(horizon, distance/maxSpeed), zéro si maxSpeed=0. |
| rgn.evade | Même prédicteur puis FLEE ; exige les deux blocs et une observation cinématique valide. |

Ces poursuites/évasions légères sont des heuristiques à vitesse cible constante,
pas des interceptions optimales. validUntil borne l'utilisation actuelle du
snapshot, pas l'exactitude d'une prédiction future. Horizons/distances nuls sont
littéraux. La division est mise à l'échelle avant saturation ; les résultats
réellement non représentables refusent. Prédiction/géométrie partagées, calculs
concrets dans flee.cpp, match_velocity.cpp, pursue.cpp, evade.cpp. Alternative
écartée : quatre contrôleurs et historiques dupliqués.

NavigationBuilder::steer transmet le contexte par le propriétaire configuré,
sans recherche, requête monde ou effet physique. PathFollowing fournit des points,
pas une observation de cible : MATCH_VELOCITY y refuse sans inventer de vitesse
(MovementStatus::unsupported), corps et temps conservés. Les statuts cible
expirée/repère incompatible sont propagés vers les statuts de mouvement adéquats.
Le formulaire Studio conserve les trois stratégies de suivi démontrées.

**Qualification.** [Preuve bornée](evidence/steering-kinematic-targets.zip),
21 847 octets, SHA-256
`b149e58b9ed76f0e7eda1d471438cdaf44fcf8fa29b1fb2abc5be71e721d1509` :
base `0aa75e390`, sources, pilote et logs. Cinq catégories configuration/géométrie/
composition/validité/ressources et régressions directes : 25 CTests natifs par OS,
dix catégories ASan/UBSan Linux ; cinq following Studio CPU par OS, desktop/help
Windows reconstruits. Dernier delta : commentaires du contrat public et essai
de cible cinématique du package ; package et consommateurs installés reconstruits/
revérifiés sur les deux OS. Pas de campagne solveurs/providers inchangés ou de
nouveau SDK/arbre copié.

Cas couverts : seuils, âge/horizon, zéros, ratio extrême, overflow, données futures/
expirées/repères, poids nul sans masquage, composition sans effets, configurations
immutables, validateur réentrant/exception/erreur de crédits, quotas et allocation.
À un terme natif : trois crédits, pic PMR zéro et zéro allocation de la ressource
comptée. Tailles observées sur les deux OS : terme 56, settings 80, motion 72,
input 72 octets. Setup registre/clés/closures et mémoire des snapshots hôtes hors
compteur ; pas zéro RSS ni gain CPU annoncé. N termes, R entrées, K caractères
comparés : O(N*K*log(R)) plus validateurs/calculs/allocateur ; builtins O(1) en
dimension fixe, scratch/état local constant.

**Limite de T16e.1** : les calculs ne qualifient pas leur réalisation physique.
La démonstration dédiée est qualifiée séparément dans [T16e.2](#steering-realization).
Aucun évitement garanti, coordination, orientation, monde général 2D/2,5D/3D ou
arrivée vers un acteur imprévisible qualifié par ce premier lot.
La [couverture par intention](steering_coverage.csv) garde ces limites visibles.

<a id="steering-realization"></a>
## Réalisation physique des cibles cinématiques — T16e.2

**Contexte et décisions D44/D45.** U03/U05/U06 imposent des préférences
composables et des mouvements appartenant à l'hôte ; U07/U09 imposent ressources
mesurées et observations inspectables. Un consommateur natif de test réutilise
SceneWorld/ForceHost du Studio, MovementSequenceBuilder et MovementExecution.
Le kernel de production, ses stratégies et ses propriétaires restent inchangés.
Les choix ont été consignés avant code dans objectif.md puis reportés ici.

Trois sources primaires indépendantes relues le 5 novembre :
S01/[Reynolds](https://www.red3d.com/cwr/steer/gdc99/) distingue steering et
locomotion ; S03/[OMPL](https://ompl.kavrakilab.org/stateValidation.html) distingue
validité d'état et de mouvement, avec limites de discrétisation ;
S55/[ROS Actions](https://design.ros2.org/articles/actions.html) distingue demande,
retour de progression, résultat et annulation. Elles motivent les frontières,
pas une preuve de nos formules ou de la physique Minecraft. Aucun code importé.

**Raccord hôte.** À chaque frontière de phase, une observation réelle du corps
alimente le builder de steering existant. L'hôte holonome de test déclare une
phase à accélération constante : position terminale = position observée +
(vitesse observée + vitesse proposée) * durée / 2. Corps entier, support,
vitesse et capacités passent par la préparation existante ; seule l'intégration
de forces de ForceHost modifie la pose. Le endpoint prédit n'est jamais assigné
au corps. Quatre intervalles physiques par phase, reçus et retrait d'autorité
réels. Une nouvelle cible ne retargete pas une commande engagée.

La cible est une balise cinématique sans corps ni collision : signal hôte
déterministe, position continue et vitesse constante par morceaux, changement
de direction à quatre secondes pour matching/poursuite. Son passé est défini
avant le début du corpus. Observation retardée de 0,125 s, validité jusqu'à
now + 0,5 s, repère/révisions explicites. Le prédicteur ne connaît pas le virage
futur ; la latence reste visible. Ce signal n'est pas un second agent coordonné.
Alternatives écartées : écrire une courbe dans le corps, contourner la validation,
ajouter un contrôleur parallèle ou annoncer une démo Studio non réalisée.

**Corpus explicite.** Même configuration publique pour les quatre préférences :
vitesse maximale 2, accélération 4, safeDistance 3, horizon 1 s, phases de 0,5 s,
pas de 0,125 s. Seize phases pendant huit secondes, limite de seize commandes
par phase, crédits navigation/physique cumulatifs de 1 000 000 chacun. Ces valeurs
centralisées dans Corpus sont des fixtures, pas des défauts de production.
Ground : plan supporté coplanaire ; Volume : espace libre sous gravité avec
poussée hôte. Les deux utilisent le même modèle d'autorité et la même composition.
Le test de composition ajoute un repère translaté de 1 000 000 unités.

Cinq catégories, sans recopier les algorithmes dans le test :

- Réalisation : huit scènes, vitesses/accélérations observées bornées, endpoint
  complet effectivement rejoint et autorité libérée après chaque phase.
- Composition/isolation : mélange poursuite/matching sur deux corps et repères,
  registre immutable partagé, temps/effets indépendants ; pas de coordination.
- Refus : cible expirée, collision du corps entier et capacité d'accélération
  insuffisante ; ni pose ni temps appliqué pendant ces préparations refusées.
- Autorité : reçu inconnu empêchant une deuxième commande, cible modifiée sans
  effet sur la commande engagée, interruption et freinage de durée positive.
- Ressources : crédits de préparation/physique épuisés et allocation refusée,
  erreurs explicites sans renouvellement ou faux effet.

**Résultats finis identiques Windows/Linux.** Chaque scène : 64 pas physiques,
80 commandes. Ground : 832 crédits navigation, 480 physique, pic PMR 1 400 octets ;
Volume : 768, 352 et 312 octets. PMR libérée après chaque phase ; setup registre,
modèles/monde/snapshots et RSS exclus. Pas de comparaison CPU ou gain annoncé.

| Préférence | Distance initiale → finale Ground | Volume | Inversions entre phases Ground / Volume |
| --- | --- | --- | --- |
| FLEE | 1 → 4 | 1,1180 → 4,1180 | 0 / 0 |
| MATCH_VELOCITY | 4,1231 → 3,3894 | 4,1231 → 3,4038 | 1 / 1 |
| PURSUE | 4,1231 → 0,9166 | 4,1533 → 0,1371 | 2 / 3 |
| EVADE | 1 → 3,3757 | 1,1180 → 4,4670 | 0 / 0 |

Une inversion désigne ici un produit scalaire négatif entre vitesses terminales
successives, pas un diagnostic général de stabilité. Matching reproduit le virage
de la balise puis sa vitesse, sans corriger la séparation. FLEE freine réellement
après sortie du rayon ; sa distance finale ne vaut pas exactement safeDistance.
PURSUE réduit la distance mais décrit des boucles et réaccélérations : **suivi
stable/naturel non qualifié**. Accélération bornée n'implique ni jerk borné ni
convergence. La plus grande variation discrète d'accélération observée est 7,4371
au sol ; elle n'est pas une mesure de jerk continu. EVADE augmente la distance
dans ce corpus sans garantir l'absence de collision avec une cible physique.

**Rejeu T175.** Les cinq recettes et les cinq contrats d'exécution de
cette tranche passent sur Windows et Linux x64. Sur la même balise et
avec les mêmes limites, 65 observations par parcours permettent de
calculer la norme de l'écart entre vitesse du corps et vitesse de la
balise au dernier reçu. Les deux plateformes donnent les mêmes valeurs.

| Préférence | Vitesse relative finale au sol | En Volume | Inversions Ground / Volume |
| --- | ---: | ---: | ---: |
| `PURSUE` | 2,15345 | 1,42775 | 2 / 3 |
| `MAINTAIN_RANGE` | 0,01385 | 0,01411 | 1 / 1 |
| `MAINTAIN_BAND` | 1,24 × 10⁻¹⁶ | 1,24 × 10⁻¹⁶ | 1 / 1 |

PURSUE vise la position prédite avec la préférence SEEK.
La régulation vise une distance ou une bande déclarée et ajuste aussi
la vitesse relative. Ces objectifs distincts expliquent pourquoi la
distance finale seule ne qualifie pas le suivi d'une cible mobile. Les
traces ont été traitées en mémoire, avec le plafond de 66 lignes du banc.
[Périmètre des tests](../tools/test/DEVELOPMENT.md).

**Traces et vérification visuelle.** CLI du seul binaire de développement :
`trace ground|volume rgn.<stratégie> <plafond-de-lignes-positif>`. Catalogue de
format possédé par trace_format dans le pilote ; plafond incluant l'en-tête,
sortie stdout seulement, aucune écriture runtime implicite. Huit captures par OS,
65 observations par scène, plafond 256 ; différence absolue maximale entre OS
nulle sur ces données. Domaine/clé/cap invalides et plafond insuffisant refusent.
Une sortie native sur /dev/full échoue explicitement à l'écriture.

Le renderer scientifique consomme les traces, ne simule aucun mouvement :
trajectoire observée/balise distinguées, point terminal du corps et carré terminal
de la balise, vitesse et séparation sur huit secondes. Ground et Volume PNG
1800×1440 inspectés séparément ; SVG également conservés. Entrées plafonnées à
1 Mio chacune, sorties agrégées à 2 Mio, création exclusive ; quota insuffisant
sans figure écrite et refus d'écrasement vérifiés. Erreurs d'I/O propagées ; une
sortie partielle sur échec reste possible, sans nouvelle tentative implicite.
Environnement effectivement utilisé : WSL Python 3.12.3, matplotlib 3.6.3 déjà
installé. Ce rendu sous une version antérieure à la baseline déclarée dans
requirements.txt ne requalifie pas cette baseline et ne modifie aucune dépendance.
Figures : 1 132 616 octets, sans duplication de SDK ni collecte de profils.

**Preuves et fin du lot.** [Archive bornée](evidence/steering-realization.zip),
749 733 octets, SHA-256
`86c538011aed242fc2a0987550ea3f86c4fdddc775e39512883a58fad5906542` :
base aaaea9de5, 58 membres, manifest/empreintes LF des sources, pilotes exacts,
logs, traces et figures. Cinq CTests par OS et cinq catégories ASan/UBSan Linux
passent. clang-format 22.1.8 : 154 fichiers, aucune modification restante.
Arbres existants réutilisés ; algorithmes/owners inchangés, aucune campagne
solveurs, nouveau package ou qualification Studio interactive/Minecraft.

T16e.2 est terminée dans ce périmètre. Le prochain lot doit traiter la régulation
relative d'une cible mobile, avec hypothèses de stabilité et paramètres publics,
plutôt que masquer les oscillations par un réglage propre à une scène. ORCA,
coordination, orientation et autres intentions demeurent au backlog.

<a id="steering-distance-guard"></a>

### Passer de la poursuite au suivi par une garde de distance — T175 P02

Une condition `maximumTargetDistance` compare la distance euclidienne
entre le corps observé et la référence de décision courante. Le seuil
est inclusif et appartient au programme du profil. La requête apporte
la position et son époque. Le sélecteur compare l'instant et la version
du repère à l'observation courante avant d'utiliser la distance. La
référence de décision et la cible cinématique de la recette ont chacune
leur propre validation. Une référence manquante, périmée ou hors plage
arrête l'évaluation de la garde avant l'acquisition ou la préparation.
Les prédicats court-circuités ne demandent pas cette référence.

Pour N nœuds, le sélecteur garde O(N) temps et O(1) mémoire temporaire.
Les prédicats visités partagent au plus un calcul de distance, avec un
crédit et sans allocation. Le programme partagé reste immuable. Une
garde ne conserve aucun état de poursuite entre les reçus. Une tactique
qui emploie deux seuils et mémorise son mode doit posséder cet état.
Lire la référence dans la première branche casserait l'acquisition unique
après sélection. L'extrapoler dans la garde porterait une seconde politique
de prédiction à côté de celle des recettes.
[Henzinger, transitions conditionnelles](https://www2.eecs.berkeley.edu/Pubs/TechRpts/1996/Archive/ERL-96-28.pdf),
[ROS tf2, observation par repère et instant](https://index.ros.org/p/tf2/),
[Reynolds, sélection des comportements](https://www.red3d.com/cwr/steer/gdc99/).

Le banc déclenche `PURSUE` au-delà de 3,5 unités et `MAINTAIN_RANGE`
à 3,5 unités ou moins, avec une consigne de 2 unités. Au sol comme en volume, une phase
de poursuite et huit phases de suivi gardent la même autorité et le même
budget cumulatif jusqu'au reçu final. À la fin, la distance est de
2,006588 unités et la vitesse relative de 0,012344 unité par seconde.
Les huit continuations consomment ensemble 214 crédits sur ce banc.
Une référence périmée demande l'arrêt déjà validé avant tout callback
de recette ou de résolution physique pour cette continuation.
Ce résultat couvre la balise à vitesse constante et les limites du banc.
Les cinq catégories du sélecteur et les cinq catégories physiques passent
sur Windows et Linux x64 avec les mêmes mesures. Le contrôle de nommage
des unités natives couvre 66 fichiers sans diagnostic. Les 637 autres
sont hors portée de sa base ciblée. Clang-format 22.1.8 vérifie les
703 fichiers concernés du dépôt.
[Périmètre des tests](../tools/test/DEVELOPMENT.md).

<a id="steering-relative-range"></a>
## Distances relatives et suivi de cible — T16f

**Contexte D46/D47.** U03/U05/U06 demandent MAINTAIN_RANGE, MAINTAIN_BAND et
FOLLOW, avec mouvements hôtes et configurations par profil. Les boucles de
PURSUE observées dans T16e motivent une régulation distincte, sans changer cette
heuristique d'interception ni créer un deuxième moteur. Choix consignés avant
code dans objectif.md, contexte conservé ici et dans la preuve avant transition.

**Trois fondements indépendants.** S01/[Reynolds](https://www.red3d.com/cwr/steer/gdc99/)
distingue seek/arrival/pursuit ; S100/[ros2_control PID](https://control.ros.org/rolling/doc/api/classcontrol__toolbox_1_1Pid.html)
et ses [interfaces](https://control.ros.org/rolling/doc/ros2_controllers/pid_controller/doc/userdoc.html)
motivent erreurs, temps, feedforward et limites explicites ;
S101/[WPILib](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/controllers/combining-feedforward-feedback.html)
sépare anticipation/correction et décrit les [limites de saturation](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/introduction/common-control-issues.html).
Deux pages d'un projet restent une source. Aucun contrôleur/code tiers importé ;
ces sources ne prouvent pas notre stabilité ou une physique Minecraft.

**Alternatives.** Seek/flee à seuil peut changer brutalement de préférence.
Matching seul ne corrige pas la séparation. À erreur nulle, ARRIVE propose zéro
et MATCH_VELOCITY propose la vitesse cible : leur moyenne à deux poids positifs
ne reproduit qu'une fraction de cette vitesse. Retenir la vitesse cible additionnée
à une correction d'erreur, sans intégrateur. PD pourrait utiliser la vitesse relative
observée sans historique, mais ajoute un gain ; PID ajoute aussi un état intégral
et ses conditions sous saturation. Ils ne sont pas réalisés ou déclarés inutiles.

**Contrat.** SteeringRangeSettings contient minimumDistance, preferredDistance,
maximumDistance et responseTime : distances hôtes finies non négatives ordonnées,
temps hôte fini strictement positif. Bloc optionnel sans défaut comportemental,
dans le résolveur commun/profil/requête existant : section atomiquement remplacée,
permissions, provenance et snapshots immuables. Un bloc présent invalide refuse
même masqué ou non sélectionné. Deux calculs nommés en .cpp, correction privée
commune ; registre séparé, aucun fichier alias ou framework de contrôle ajouté.

| Stratégie | Correction avant limites communes |
| --- | --- |
| rgn.maintain-range | vitesse cible + direction radiale × (distance - preferredDistance) / responseTime |
| rgn.maintain-band | même calcul vers la borne la plus proche hors [minimumDistance, maximumDistance] ; zéro correction radiale dans la bande fermée |

Point sans motion : point statique déjà contractualisé, vitesse nulle par
définition. Avec motion : données/repère/temps validés, extrapolation vers maintenant
avec âge inclus une fois et vitesse observée explicite, sans anticipation future
ajoutée. Correction nulle conserve la vitesse cible. Coïncidence exigeant une
correction sortante : undefinedDirection, aucun axe inventé. Géométrie/division/
somme non représentable : numericRange. Le registre applique ensuite ses limites
communes de croisière/accélération et sa priorité du freinage depuis une survitesse.

SteeringInput.interval transmet aux calculs et validateurs la durée reçue par
evaluate, ni âge ni validité de cible. Pour ces modes : bloc requis et interval
< 2*responseTime, même à poids nul ; sinon incompatibleInterval. Le suivi de
guide propage undefinedDirection en unsupported et incompatibleInterval en
invalidInput, sans effet sur corps/horloge/commande. Les settings observés passent
de 80 à 120 octets, input de 72 à 80 ; coûts de valeurs/configurations hors PMR
par appel. Consommateurs C++ recompilés ; aucune compatibilité ABI avec d'anciens
binaires annoncée. Aucun binding Java ou algorithme dupliqué.

**D46a — Analyse du pas.** Cible à vitesse constante, direction fixe, aucune
saturation/latence : e est l'erreur signée, w la vitesse relative, h la durée de
phase, k=1/responseTime. La réalisation par rampe de vitesse donne :

```text
e_suivant = (1 - h*k/2)*e - h*w/2
w_suivant = k*e
a = h*k ; q = h*w
[e_suivant ; q_suivant] = [[1-a/2, -1/2], [a, 0]] * [e ; q]
lambda² - (1-a/2)*lambda + a/2 = 0
```

Déduction RGN : stabilité asymptotique de ce seul modèle pour 0<a<2. Racines
réelles positives jusqu'à a=6-4*sqrt(2), puis complexes de module sqrt(a/2).
À a=2, module 1 ; au-delà, produit des modules >1. Pas de monotonie pour toute
vitesse initiale : e=0,1, w=4, h=0,5, k=0,5 donne e_suivant=-0,9125 malgré
des racines positives. Saturation, latence, virage, rotation radiale 3D et autres
mélanges sortent de ces hypothèses. Bande souple, jamais contrainte dure.
[Étude indépendante](evidence/steering-relative-study.zip) : 2 864 octets,
24 comparaisons récurrence/intégrale sur 64 phases, contre-exemple et résidu relatif
maximal 8,24e-15. Le test natif compare aussi les préférences réelles à une intégrale
par huit sous-intervalles pour trois pas (0,125/0,5/1), sans remplacer ForceHost.

**Correction numérique.** Le contrôle initial h/2<T rejetait à tort
h=3*denorm_min, T=2*denorm_min, par arrondi du demi-pas. Rouge conservé puis
comparaison h<=T ou h-T<T, sans division ni doublement débordant. Sous-normaux
graduels et différence exacte dans la zone limite :
S77/[Goldberg, théorème 11](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html)
étaye ce seul point. Seuil, voisins représentables, sous-normaux, très grands
temps et division débordante testés. O(1), aucune allocation ou promesse CPU.

**Réalisation.** Même SceneWorld/ForceHost, builder configuré, préparation du
corps entier et MovementExecution ; seule l'intégration physique déplace le corps.
Vingt scènes positives, dont douze relatives : deux domaines × deux modes ×
trois phases (0,125/0,25/0,5 s), huit secondes physiques et 64 pas. Fixtures :
rayon préféré 1, bande [0,75 ; 1,25], réponse 2 s, vitesse 2, accélération 4.
Balise sans corps/collision, virage à quatre secondes et latence 0,125 s.

| Phase | Erreur finale RANGE Ground / Volume | Excès final hors BAND Ground / Volume |
| --- | --- | --- |
| 0,125 s | 0,024540 / 0,023868 | 0,019775 / 0,019064 |
| 0,25 s | 0,002780 / 0,001681 | 0 / 0 |
| 0,5 s | 0,019264 / 0,019618 | 0 / 0 |

Deux cas BAND restent donc légèrement hors bande à huit secondes : aucune entrée
garantie ou précision toujours meilleure avec un pas réduit. À phase 0,5 s,
erreur moyenne RANGE 0,68176/0,68941, maximum 3,13876/3,17009, transitoire initial
inclus ; vitesse relative finale 0,01385/0,01411. Métriques complètes par cas et
variations discrètes de vitesse/accélération conservées. Une inversion de vitesses
terminales par parcours relatif après virage ; accélération bornée n'implique
ni jerk borné ni naturalité générale. Pas de capture ou coordination qualifiée.

À phase 0,5 s : 80 commandes, Ground 832 crédits navigation/480 physique et pic
PMR 1 400 octets ; Volume 768/352 et 312 octets. Phase 0,125 s : 128 commandes,
Ground 2 176/768, Volume 1 920/640 ; mêmes pics. Crédits cumulatifs sans recharge.
Au seul appel natif d'un terme : trois crédits, zéro allocation/pic PMR comptés.
Registre/modèles/monde/configurations/snapshots et RSS exclus. Correction O(1)
en dimension fixe, mémoire locale constante sans historique ; lookup/mélange/
callbacks/physique/allocateur exclus. Aucun gain CPU ou profil FlameGraph annoncé.

**FOLLOW, recette sans alias.** Observation mobile valide obligatoire, distance
préférée configurée puis sélection maintainRange dans le builder existant :

```cpp
SteeringTerm follow{steeringAlgorithms::maintainRange, sampledPosition, 1, &motion};
auto preference = builder.steer(registry, std::span(&follow, 1), observed,
                                interval, work, memory, epoch);
```

Variables/données/services possédés par l'hôte ; préparer/exécuter ensuite avec
les propriétaires existants. Un point statique est un autre usage de la primitive.
Aucune factory rgn.follow, orientation derrière la cible, trail ou évitement ajouté.

**Validation.** Cinq catégories range : géométrie, dynamique, configuration/
composition, validité et ressources. Cinq catégories physiques communes pour
réalisation, composition, refus, autorité/reçus/interruption et quotas. 35 CTests
ciblés par OS et 25 catégories ASan/UBSan Linux au premier passage ; après le
delta numérique, onze CTests par OS et dix catégories instrumentées rejoués.
Dernier ajout de test : seule path-following selection rejouée sur Windows/Linux
et sous instrumentation pour les deux nouveaux statuts. Packages/consommateurs
installés dans les SDK existants passent, y compris le nouveau mode. Cinq
following Studio CPU par OS et help Windows passent ; produits relinkés et help
revérifié après le dernier delta runtime. Aucune nouvelle campagne graphique,
des solveurs/providers ou de Studio cinématique interactif/Minecraft.

Huit traces, quatre scènes par OS, 65 observations chacune : différence maximale
nulle sur ce corpus, de même pour les douze lignes de métriques relatives.
Figures Ground/Volume 1800×720 inspectées séparément, rayon/bande explicites et
corps/balise/vitesse/séparation distingués : 637 580 octets PNG/SVG, plafond agrégé
2 Mio et entrées 1 Mio. Bande absente/invalide ou stratégies dupliquées refusent.
Rendu existant Python 3.12.3/matplotlib 3.6.3, sans installation ou requalification
de la baseline. Formateur 22.1.8 : 158 fichiers, aucun restant ; steering préservé.

[Preuve bornée](evidence/steering-range.zip) : 504 045 octets, SHA-256
`a46b9bdb77cb480a72df302aa51e18b754b287e4eb51cbce9b66f09be6b26443`,
base e049a7d09, 101 membres : contexte D46/D47, sources/empreintes LF, pilotes,
rouge, validations par étape, métriques, traces et figures. T16f qualifiée dans
ce périmètre ; [autres intentions](steering_coverage.csv), ORCA/coordination,
orientation et couverture générale des dimensions restent ouvertes.

<a id="observed-neighbors"></a>
## Population et voisinage observés — T17a, socle natif

**Contexte D48–D50.** U02/U03/U07 demandent multi-agent, corps hôtes et mémoire
bornée. Le steering produit des préférences ; il lui manquait une population
voisine cohérente. MovementObservation est déplacé inchangé de execution.h vers
movement.h, propriétaire commun de l'état/corps/source. Ancien include compatible
transitivement, aucun second type, changement de layout ou simulateur ajouté.
Les régressions du protocole d'exécution restent qualifiées séparément.

**Choix et sources.** S01/Reynolds, S05–S06–S102/ORCA–RVO–AVO (un groupe lié)
et S103/Nav2 motivent perception datée, réciprocité explicite et séparation de la
physique. Pour l'index, trois projets primaires indépendants :
[S104/PBRT](https://pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies),
[S105/CGAL](https://doc.cgal.org/latest/AABB_tree/index.html),
[S106/Boost.Geometry](https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/spatial_indexes/introduction.html).
Pas de code ou dépendance repris. Les sources exposent alternatives/limites,
elles ne prouvent pas notre sûreté ou performance.

Étude structurelle avant choix : 256/2048/8192 AABB, 32 requêtes par corpus
sparse/dense/tailles mixtes. Ensembles vérifiés contre parcours complet pour
BVH, kd-tree de centres dilaté conservativement et grille avec grands corps
séparés. La grille est meilleure sur certains cas sparse, mais duplique des
références et exige une taille de cellule. À 8192 corps mixtes : BVH 2330 tests
de nœuds +1712 corps, kd dilaté 7822+20896, grille 109 cellules +4106 corps et
11553 références. Ce sont des comptes Python, pas du temps C++ ni une preuve
contre tous les kd-trees/grilles. Retenir BVH médian aplati : taille linéaire,
un seul exemplaire de chaque corps, maximumLeafActors public ; aucune qualité
SAH ou supériorité universelle revendiquée. Une feuille >=N fournit le parcours
linéaire comparable dans le même noyau, sans deuxième implémentation native.

**Contrat et propriété.** NeighborObservation réutilise MovementObservation,
enveloppe AABB conservative hôte, connaissance positionOnly/linearVelocity et
politique réciproque facultative versionnée. Une positionOnly n'est pas une
vitesse nulle connue ; owner n'implique aucune coopération. Une politique sans
vitesse connue refuse. Identités de corps uniques non nulles, sources/versions
valides, états finis et temps exactement alignés sur sampledAt par l'hôte.

NeighborDescription possède révision/repère, sampledAt/validUntil et couverture
complète AABB facultative. Absence ou requête débordant la couverture :
missingCoverage, jamais liste vide qualifiée. Les enveloppes sont figées à
sampledAt ; la fraîcheur n'est ni un swept bound ni une garantie de perception
future. Des enveloppes hors couverture peuvent rester conservées. Plans plats,
niveaux superposés et volumes utilisent les mêmes AABB fermées, dégénérées admises ;
ni projection automatique ni qualification générale de navigation par dimension.

NeighborPopulationBuilder copie une fois les données de setup et publie un
NeighborSource immutable partageable. Interface hôte substituable sous le même
contrat ; son implémentation externe n'est pas qualifiée par nos tests. Pas de
copie du snapshot ou index par agent, historique dans un registre, clé ORCA ou
option d'évitement inactive. Aucun appel à l'autorité ou effet sur les corps.

La requête reçoit révision attendue, repère, temps de fraîcheur, AABB et corps à
exclure facultatif. Span de sortie fourni par le consommateur : indices propres
à cette source/révision, pas un ordre de proximité. Deux parcours : compter puis
réserver exactement le travail d'émission avant toute écriture. Sous budget ou
capacité insuffisante : count=0 et buffer intact ; outputLimit indique seulement
le nombre requis complet. Aucun résultat tronqué publié. Source conservée par
l'appelant ; buffers/budgets indépendants pour lectures simultanées.

**Ressources.** maximumActors/maximumLeafActors/maximumRetainedBytes publics.
Le quota natif compte arrays et objet/contrôle partagé de données. Bootstrap du
quota (objet 48 octets observés, contrôle partagé standard supplémentaire),
métadonnées allocateur, pile de build/STL, buffer d'entrée hôte et sortie sont
hors de ce plafond ; la copie observée native est bien incluse. Une ressource
amont bornée peut limiter l'agrégat des snapshots vivants. Elle doit survivre aux
fortes et faibles références ; mécanismes QuotaResource/SharedResourceAllocator
existants réutilisés, retraite effective testée jusqu'à la dernière référence faible.

216 octets par observation native sur les deux OS ; permutation 4 octets/corps,
nœud 64 octets. À trois corps : 1036 octets retenus/pic, dont 648 observations,
76 index et 312 contrôle natif ; query complète 12 crédits, zéro allocation.
Construction attendue O(N log N) avec nth_element moyen-linéaire, tris/merges
comptés ; O(N+M) retenu, M<=2N-1, pile O(log N) hors PMR. Requête stackless
O(V+B+K), deux passes si résultat non vide, O(1) local sans allocation ; pire
O(N), pas O(log N) universel. Délais CPU/préemption et coûts allocateur/STL
supplémentaires ne sont pas garantis par les crédits.

**Qualification native.** Cinq catégories data/geometry/ownership/composition/
resources ; oracle indépendant de boîtes fermées, plans/niveaux espacés/volume,
grands corps et contacts aux limites, sorties/budgets insuffisants, révisions et
faibles références. Deux hôtes de forces fournissent leurs observations réelles ;
deux lecteurs asynchrones font cent requêtes chacun avec budgets/buffers séparés,
sans commande, appropriation d'autorité ou effet physique. Ce n'est pas de
l'évitement coordonné. Onze CTests par OS avec cinq sequence et package ; dix
catégories ASan/UBSan Linux. Après ajout du test concurrent/pilote : seuls les
cinq neighbor rejoués ; dernier delta de corpus ne rejoue que geometry sur
Windows/Linux et sous instrumentation. SDK et consommateurs existants vérifiés.

**Mesures natives Debug, tâche encore ouverte.** 256/2048/8192 corps, trois
corpus, 32 requêtes et trois répétitions ; oracles et tri des sorties hors
chronométrage. Index feuilles 8 contre feuille unique, mêmes ensembles vérifiés.
À 8192 corps : 1933560 octets retenus contre 1802616, index 163776 contre 32832.
Médianes Linux, temps cumulé des 32 requêtes :

| Corpus | BVH feuilles 8 | Feuille unique |
| --- | --- | --- |
| Sparse | 0,035 ms | 5,690 ms |
| Tailles mixtes | 0,095 ms | 5,819 ms |
| Dense | 7,398 ms | 6,643 ms |

Le dense est aussi moins favorable au BVH sous Windows (16,826 contre 9,946 ms).
Les crédits BVH peuvent être moindres sans temps moindre : travail compté et coût
CPU ne sont pas proportionnels. Trois répétitions Debug ne sont ni un résultat
Release, ni une cible de produit. Aucun basculement/retry caché ajouté ;
maximumLeafActors permet un choix explicite. Ce constat a motivé le diagnostic
CPU D51/D53 ci-dessous, sans optimisation arbitraire par fixture.

**D51 — boucle de profilage isolée.** Le consommateur de développement expose
`profile <leaf> <queries> <credits>`, trois entiers positifs obligatoires. Il
construit le corpus dense explicite de 8 192 enveloppes, vérifie une requête
contre l'oracle, puis mesure seulement les requêtes natives et leurs statuts.
Pas de tri/oracle dans chaque itération, budget cumulatif sans renouvellement.
Les cinq catégories neighbor et six refus du pilote passent sur chaque OS ;
aucune modification du runtime. [GCC Optimize Options](https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html),
[CMake CMAKE_BUILD_TYPE](https://cmake.org/cmake/help/latest/variable/CMAKE_BUILD_TYPE.html)
et [Google Benchmark](https://google.github.io/benchmark/user_guide.html)
retenus dans D51 motivent séparation du setup, configurations et répétitions ;
ce pilote ne qualifie pas une charge de production.

Une première collecte Linux **Debug** conserve deux FlameGraph et les mesures
de trois répétitions : médiane de 10 000 requêtes 3,629 s (feuilles 8) contre
2,440 s (feuille unique), 6 272 résultats par requête identiques. La collecte
est bornée, brute temporaire supprimée après conversion ; oracle/tri initiaux
et setup existent dans le processus et sont distingués dans les piles.
[Preuve et commandes](evidence/neighborhood-query-debug.zip). Ce premier constat
Debug ne justifiait aucune réorganisation des données ni conclusion sur Release.

**D51/D53 — diagnostic terminé, essai rejeté.** Sous GCC 13.3 Linux,
RelWithDebInfo (`-O2 -g -DNDEBUG`), médianes de trois fois 10 000 requêtes denses :
**87,1 µs** par requête BVH feuilles 8, **60,7 µs** feuille unique ; mêmes 6 272
résultats. Les deux FlameGraph pointent les comparaisons AABB (77,5 %/62,2 % des
poids propres, 169/119 échantillons) ; les labels inlinés ne sont pas des comptes
d'appels et aucun compteur matériel ne démontre une cause de cache précise.

Essai D53 : rendre visible en header l'expression de six comparaisons inchangée,
sans attribut forcé, nouvelle donnée ou tolérance. S18/Core Guidelines F.5,
[S107/GCC](https://gcc.gnu.org/onlinedocs/gcc/Inline.html) et
[S108/Abseil](https://abseil.io/fast/75) motivent l'essai, ses coûts de taille et
ses limites. Copier cette logique dans le BVH, changer le stockage ou imposer
LTO à tout le produit auraient élargi le changement. Le dense isolé descend à
55,7/43,5 µs sous Linux optimisé, mais le lot mixte BVH de 8 192 corps passe de
23,5 à 27,5 µs pour 32 requêtes. Windows Debug ralentit également : 11,37/7,49 ms
avant contre 13,40/12,28 ms après, lot dense de 32 requêtes, seconde mesure après
fin des compilations. **Essai retiré : le runtime final reste celui d'avant D53.**
Ni les gains optimisés ni ces micro-mesures Debug ne sont généralisés au produit.

Les 54 lignes comparées par OS conservent tous les résultats, crédits et octets
hors temps. L'essai passe 16 tests geometry/neighbor/Volume/package par OS,
16 en Linux optimisé et à la restauration Debug, dix catégories ASan/UBSan,
SDK/consommateurs existants et dix catégories Studio preview/Volume par OS,
plus desktop Windows/help. Cela qualifie la régression ciblée de l'essai,
pas un nouveau runtime, tous les solveurs ou des déplacements multi-agent.
Charge/fréquence de poste non contrôlées, trois répétitions, compilations Windows
concomitantes à la collecte Linux candidate : pas d'intervalle de confiance ni
de mesure de throughput sur machine isolée. Tailles de code non mesurées.

[Comparaison, quatre FlameGraph et commandes](evidence/neighborhood-query-comparison.zip)
bornés à 205 274 octets, SHA256
`739f2717462755eab282cb90c4b994778f75a052d1a3680001c512fd8d5d6594`,
base `89bb2e77a`. Arbre Linux restauré Debug ; pas de copie SDK de chaque essai,
bruts perf temporaires supprimés, aucune collecte/écriture runtime implicite.
Le compromis de feuilles reste public : pas de basculement caché, de budget
augmenté ou de résultat tronqué. T17a est terminée dans son périmètre d'observations
et de requêtes ; ORCA, réaction physique aux voisins et coordination restent ouverts.

[Preuve native bornée](evidence/neighborhood-native.zip) : 52 119 octets,
SHA-256 `9561acf1191257cc8476e1498c9cdf6fcc6c99e15c66d96fb3daddb59c744125`,
base d1a8a1dbe, 52 membres : décisions avant code, sources/empreintes LF, étude
structurelle, pilotes exacts, logs de validation et 54 mesures par OS. Formateur
22.1.8, 161 fichiers ; vérification finale séparée. Pas de copie SDK/arbre nouveau,
sorties de mesure explicites sous 64 Kio, aucune écriture runtime implicite.

Le [lot T54](studio.md#studio-single-pass-neighborhood) conserve
la publication atomique du tampon de résultats et évite une
seconde traversée du BVH quand la permutation tient dans
un mot de 64 bits. Les statistiques comptent les visites réelles.

<a id="velocity-projection"></a>

## Projection privée de vitesses — T17b/D55

**Contexte et audit.** Le voisinage décrit des états/enveloppes à sampledAt,
pas une trajectoire future ni un rayon ORCA. Une vitesse connue n'est pas une
promesse de constance ; une politique réciproque ne se déduit pas d'owner.
MovementPhasePolicy ne change que des vitesses de frontières autorisées ;
MovementExecution re-prépare le corps, conserve endpoint/support/durée/événements
et possède la seule autorité. Un solveur cinématique ne remplace aucun de ces
propriétaires. Le raccord physique et les hypothèses de réciprocité restent ouverts.

**Premier calcul réel, privé.** avoidance/detail/velocity_projection.{h,cpp}
cherche la projection d'une préférence 3D dans une boule de vitesse et des
demi-espaces `dot(normal, velocity) <= offset`. Les contraintes opposées décrivent
aussi un sous-espace plan, sans moteur 2D recopié. Aucun nouvel acteur, monde,
registre/clé ORCA, API publique ou paramètre inactif n'est exposé par ce lot.

Réduction incrémentale : boule 3D, disque sur le plan actif, puis segment borné
par les lignes précédentes. Les données restent empruntées/immuables ; aucun
plan transformé n'est conservé en tableau, aucune closure/historique par agent.
Ordre déterministe : pire **O(N³)** temps, **O(1)** mémoire locale à dimension
fixe, zéro allocation C++ dans les appels observés et zéro mémoire conservée.
L'entrée O(N), la pile et les coûts de bibliothèque mathématique ne sont pas
une mémoire totale nulle. Les crédits sont cumulatifs pour validation, scans,
constructions et vérification finale ; pas de reset, retry ou résultat partiel.

Choix D55 : [S109/Seidel](https://people.eecs.berkeley.edu/~jrs/meshpapers/SeidelLP.pdf)
pour la réduction de dimension, [S110/Boyd–Vandenberghe](https://web.stanford.edu/~boyd/cvxbook/bv_cvxbook.pdf)
pour ensemble convexe/objectif, [S111/Shewchuk](https://www.cs.cmu.edu/~quake/robust.html)
pour les limites des prédicats numériques. Trois travaux indépendants ; pas de
code repris. La borne espérée linéaire de Seidel n'est pas revendiquée sans son
ordre aléatoire. Alternatives : énumérer les ensembles actifs (retenu comme
oracle, plus coûteux), bibliothèques externes (pas de dépendance ajoutée), deux
implémentations par dimension (duplication). S112/CGAL décrit des QP à contraintes
linéaires, pas directement notre contrainte de boule ; ce n'est pas un backend importé.

**Contrat numérique.** Préférence/coefficients finis, normales non nulles de
longueur représentable, vitesse/tolérance non négatives finies, limite de plans
et WorkBudget explicites. Aucun défaut comportemental. Même arithmétique que
les intervalles communs : IEC 559, sous-normaux graduels et absence de fast-math.
Le résultat est un **candidat numérique**, publié seulement après contrôle
conservateur des résidus et de la vitesse sous l'allocation de précision fournie.
La borne basse de vitesse+tolérance est utilisée avant son carré, sans élargir
une permission par arrondi de cette somme.

La tolérance reste dans les unités des coefficients/vitesses. Un consommateur de
sûreté doit la réserver dans ses contraintes ; elle n'autorise pas à relâcher une
limite physique. À zéro, le contrôle reste littéral et peut refuser une frontière
arrondie. Entrée/limite/travail/numérique et absence de candidat restent distincts.
`noCandidate` n'est pas un certificat exact d'infaisabilité ; le statut candidat
ne certifie ni optimalité exacte ni trajectoire physique. Étendue intermédiaire
finie requise, même si tous les paramètres sont individuellement finis.

**Qualification ciblée.** Cinq catégories geometry/dimensions/optimality/validity/
resources sur Windows GCC 13.1 et Linux GCC 13.3, cinq sous ASan/UBSan Linux.
L'oracle indépendant énumère les ensembles actifs avec matrices de Gram,
déterminants et intersections sphériques ; il ne reprend ni le repère ni le
clipping natif. **512 problèmes, deux ordres, 1 024 comparaisons par OS**, sur un
corpus fini à coefficients variés. Plans embarqués, espace libre, points tangents,
contraintes contradictoires/redondantes, vitesse nulle, entrées invalides,
refus numériques et appels concurrents figurent dans les catégories.

Sonde à trois plans : 21 crédits, 6 tests de plans, 4 de lignes, 3 résolutions de
plans et 3 de segments. Tous les grants de 0 à 20 refusent sans candidat ; le
grant exact réussit puis ne se renouvelle pas. Sur le corpus redondant favorable
8/64/1024 plans empruntés : 27/195/3075 crédits, aucune allocation C++ observée,
même candidat. Ce cas linéaire n'est pas la borne du cas général ni une mesure
CPU/throughput. Le compteur de tests observe les allocations C++ ordinaires,
pas l'ensemble des allocations du processus ou d'une bibliothèque arbitraire.

Formatage 169 fichiers conforme, naming des deux nouvelles unités vérifié en
configurations normale/instrumentée. Aucun changement de l'arithmétique commune,
des headers publics, des services existants ou de leur SDK ; aucune campagne
générale ou qualification Studio déduite. [Contexte, commandes et preuves](evidence/velocity-projection.zip)
bornés à 17 565 octets, base `bfb3ecbde`, 24 membres, SHA256
`3d538e40d37af5dc6a3772433cf4d40e191575c1712356f2620f6e688199f1f9`.

Le [constructeur de contraintes par paire](#orca-pair-constraints) consomme
ce backend pour le modèle cinématique sphérique.

<a id="orca-pair-constraints"></a>

## Contraintes ORCA par paire — T17b/D56

Le constructeur privé sous `motion/avoidance/algorithms/orca.cpp` reçoit un
déplacement relatif `p = B - A`, deux vitesses connues, un rayon combiné
conservateur `R > 0`, un horizon `T > 0` et une responsabilité explicite.
Les coefficients binary64 fournis définissent le modèle. L'appelant doit
établir la couverture des corps, l'arrondi de la conversion des positions
mondiales, le repère, la synchronisation et la validité des prédictions.

La normale candidate provient de la calotte ou du cône tangent à l'obstacle
de vitesse sphérique. L'axe latéral et le seuil de vitesse perpendiculaire
sont explicites. Pour un axe colinéaire, choisir l'axe de coordonnées le
moins aligné donne une direction opposée quand les agents échangent leurs rôles.
La marge de normale fournie par l'appelant incline la normale vers `-p`.

Soit `C = n·p + R||n||`. À un instant `t ∈ (0, T]`, l'obstacle de vitesse
est une boule centrée en `p/t` de rayon `R/t`, dont le support suivant `n`
vaut `C/t`. Une borne supérieure strictement négative de `C` établit à la
fois la séparation initiale et le support maximal à `T`. La construction
vérifie ce signe par intervalles, avec une borne supérieure de norme contrôlée
par son carré. Le seuil de vitesse relative est une borne supérieure de `C/T`.

Face à une vitesse constante `vB`, le seuil absolu pour A est
`n·vB + support`. Entre agents réciproques, il vaut
`(n·vA + n·vB + support) / 2`. Le second agent doit adopter simultanément la
contrainte opposée issue des mêmes données et de la même arithmétique. Les
deux seuils impliquent ensemble la borne sur la vitesse relative. Le plan D55
réserve sa tolérance de vérification `δ` dans une borne inférieure de
`-seuil - δ`. La tangence à la sphère élargie reste admise par ce modèle
linéaire. Le dégagement de la géométrie réelle dépend de la marge du rayon.

Entrée invalide, crédits insuffisants, contact/chevauchement détecté et borne
numérique indécidable donnent des refus explicites. Une marge nulle conserve
sa valeur et peut refuser une tangence. Le calcul prend six phases facturées,
soit **O(1)** temps et mémoire locale en dimension fixe. Aucun tableau,
allocation ou état conservé par paire. La sélection des voisins et la
projection de plusieurs plans ont leurs propres coûts.

Les décisions s'appuient sur [S05/ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf),
[S110/Boyd–Vandenberghe](https://web.stanford.edu/~boyd/cvxbook/bv_cvxbook.pdf)
et [S111/Shewchuk](https://www.cs.cmu.edu/~quake/robust.html). Une normale
frontale unique restreindrait les contournements. Une formule directe avec
epsilon fixe perdrait la borne déclarée. RGN utilise une direction issue
d'ORCA et une vérification de support propre, avec un compromis de
conservativité près de la tangence.

Les cinq catégories geometry/reciprocity/projection/validity/resources passent
sur Windows, Linux et sous ASan/UBSan Linux. Les cinq régressions D55 passent dans
les mêmes configurations après partage de la borne du produit scalaire. L'oracle
de support utilise les coefficients publiés. L'oracle de distance minimise
indépendamment la séparation quadratique des trajectoires linéaires sur
`[0,T]`. Il contrôle 512 paires réciproques et trois populations complètes
de 2, 4 et 8 agents, dont deux en plan et une en volume. Un cas de responsabilité
entière couvre un acteur qui maintient sa vitesse. Les profils de validation
mesurent ici la séparation et les ressources du calcul, sans mesure de débit.

Les budgets de 0 à 5 refusent sans résultat. Les lots de 8, 64 et 1 024 paires
produisent tous leurs plans en 48, 384 et 6 144 crédits cumulatifs, puis le
budget épuisé refuse. Le contrôle de nommage couvre les trois unités normales
et instrumentées. Le format épinglé est conforme sur 172 fichiers.
Le contexte, les scripts et 17 journaux sont conservés dans
[les preuves D56](evidence/orca-constraints.zip), 18 497 octets,
SHA256 `afa2bbfdb4a59087ab3eff72fb823cccc2bba7c505fe901ae29990b12b4d7ea5`.

Le [service de population](#orca-population) assemble les contraintes sur le
voisinage partagé et ajoute le cas d'un voisin externe à déplacement borné.

<a id="orca-population"></a>

## Voisinage et proposition ORCA — T17b/D57

Une vue immuable prépare le calcul sur un `NeighborSource` existant. Elle
valide la version, le repère, l'instant et les enveloppes en une passe sur
les N observations. Elle retient le pointeur partagé et les réglages, sans
copie des corps ni nouvel index. Une proposition reçoit l'indice stable du
corps dans le snapshot, la version, le repère, l'instant exact, la préférence
et la limite de vitesse du profil. La fraîcheur d'une observation après
cet instant ne prolonge pas la validité de sa position pour ce calcul.

La politique déclare un horizon `T`, une borne globale de rayon `M`, une
borne `V` telle que chaque référence se déplace d'au plus `Vt` sur
`[0,T]`, et une marge de séparation. L'hôte assure ces bornes, y compris
pour les acteurs initialement hors couverture. Les sphères centrées sur les
références doivent contenir les corps sur l'horizon, avec un rayon calculé
depuis l'enveloppe initiale. Une apparition sans observation ou un changement
du corps hors de cette borne invalide le modèle.

Pour un corps de rayon `r` et une limite de vitesse `s`, un centre
menaçant est à distance au plus `r + M + T(s+V) + marge`. Son enveloppe
observée est à au plus `M` de ce centre même lorsque le pivot est à
l'extérieur de l'enveloppe. Le demi-côté du cube interrogé ajoute donc
un deuxième `M`. Les coins sont arrondis vers l'extérieur et le BVH exige
la couverture complète du cube. Dans les résultats, une comparaison
d'intervalles écarte uniquement les sphères prouvées hors d'atteinte.
La différence des positions est calculée en double et son erreur L1
symétrique est absorbée dans le rayon de la paire.

La demi-responsabilité exige la même révision de politique et l'adoption
simultanée de propositions compatibles. Pour tout autre acteur, connu ou
position seulement, les centres futurs admissibles forment une boule de
rayon `Vt` autour de sa référence observée. Dans l'espace des vitesses,
cette enveloppe ajoute `V||n||` au support D56, avec responsabilité entière
et sans gonfler la sphère initiale. La taille de l'ensemble reflète la borne
commune, qui peut être trop large pour laisser une proposition.

La vue ne conserve aucun tampon. Chaque appel fournit les spans d'indices
et de plans, avec refus si tous les résultats bruts ne tiennent pas. En plus
du parcours BVH, K voisins coûtent **O(K)** de préparation et de scratch
appelant. La projection déterministe peut coûter **O(K³)** au pire. La vue et
le calcul gardent **O(1)** de mémoire locale et de mémoire supplémentaire
retenue. Le même budget couvre les étapes cumulatives. L'allowance est réservée
dans les plans et dans la vitesse, avec une limite nulle effective à vitesse
zéro. La saturation, l'incertitude numérique et l'absence de proposition
sont distinctes des refus de modèle, de couverture ou de séparation.

Le rayon supplémentaire de la requête couvre les pivots excentrés. Une
requête limitée à un nombre de voisins pourrait en omettre. La prédiction
ensembliste couvre les acteurs externes sous le modèle de déplacement déclaré,
alors qu'une extrapolation de leur dernière vitesse aurait besoin d'une
garantie supplémentaire. Sources et compromis dans
[le catalogue D57](research/refoundation_sources.md).

Les cinq catégories coverage/external/reciprocal/validity/resources et les dix
régressions D55/D56 passent sur Windows, Linux et sous ASan/UBSan Linux.
L'oracle exhaustif confirme la couverture de 82 acteurs à l'origine et avec
un décalage de coordonnées de 2^40, dont un acteur au pivot extérieur. Le test
de voisin externe vérifie le recul nécessaire, la marge continue et le refus
en cas de vitesse de recul insuffisante. Quatre acteurs qui adoptent ensemble
leur proposition avec deux limites de vitesse distinctes gardent leur
séparation dans le modèle linéaire.

Dans le corpus clairsemé de 257 acteurs, la préparation consomme 258 crédits.
Chaque requête mesurée pour le corps isolé teste quatre enveloppes et consomme
22 crédits. Un crédit manquant refuse, ainsi qu'un buffer qui tronquerait les
résultats. Ces chiffres décrivent ce corpus, sans estimation de débit ou de
coût en scène dense. Le format est conforme sur 174 fichiers et le contrôle
de nommage couvre les quatre unités concernées, normales et instrumentées.
Les [preuves D57](evidence/orca-population.zip) incluent le contexte, les
commandes et 22 journaux. Archive de 22 292 octets, SHA256
`4e2f7d3fe8a54a20899ae352ca07af5f15d45557a7a96c6e61a8eaa77ff7df76`.

La proposition D57 porte sur le modèle de vitesse instantanée et constante.
Le [contrôle de phase](#avoidance-admission) vérifie la trajectoire préparée
par l'autorité existante.

<a id="avoidance-admission"></a>

## Séparation continue avant commande — T17b/D58

La sélection d'une vitesse et la vérification de sa réalisation ont deux
frontières. La politique propose une vitesse de jonction si la phase l'autorise.
`MovementExecution` prépare le programme réel depuis l'observation. Un
adaptateur local transmet la validation du monde hôte puis appelle
`MovementPhasePolicy::validatePrepared` avec le même `MovementTrajectory`
et le même budget. Les politiques sans règle supplémentaire gardent la
validation du monde. La couverture entière, les événements, les coûts,
les révisions et le protocole de commandes et reçus de l'autorité continuent
de décider si la phase peut commencer. Une phase verrouillée passe aussi
par la vérification de sa trajectoire.

Le vérificateur privé prend la vue D57 et exige le même corps, état, propriétaire,
instant, repère, version du corps et snapshot que l'observation de préparation.
La durée doit tenir dans l'horizon de prédiction. Le corps doit rester dans
sa sphère centrée sur sa référence. L'hôte déclare une borne de suivi continu
de la trajectoire à temps aligné, ajoutée à la marge géométrique. Les tolérances
d'observation de l'exécution ne fournissent pas cette borne. Une phase préparée
peut accélérer ou s'écarter de la droite initialement proposée.

La requête unique dilate la boîte de référence de la phase de
`r_self + 2M + V*durée + marge + écart`. La couverture complète du cube de
recherche de D57 devient celle de cette boîte dilatée. Pour chaque voisin,
le centre futur appartient à une boule de rayon `Vt`, y compris pour un
membre réciproque dont la commande n'est pas encore appliquée.
Sur un intervalle fermé `[a,b]`, la distance minimale entre la boîte de
référence fournie par le modèle et le centre initial du voisin doit dépasser
`r_self + r_peer + marge + écart + V*b`. Les intervalles numériques vérifient
strictement cette comparaison sur les carrés. Si elle est indécise,
la vérification subdivise en deux intervalles fermés, puis exige une preuve
pour tous les intervalles visités. Un chevauchement d'enveloppes à profondeur
maximale donne `unsupported/coverage`, car le test n'a pas prouvé la séparation.

Avec K voisins et B intervalles traités, le vérificateur effectue au pire
**O(BK)** comparaisons et B−1 appels supplémentaires aux bornes du modèle.
Le BVH est interrogé une seule fois. Les K sphères locales et la pile de
profondeur D occupent **O(K+D)** enregistrements temporaires, plus le scratch
du modèle et les frais de l'allocateur. Ils restent sous le quota de
préparation et sont libérés avec la tentative. Un refus de capacité,
mémoire, travail ou révision ne rend aucune commande de phase.

Une vérification par échantillons pourrait manquer un contact entre
échantillons. Une enveloppe d'écart à la droite D57 pourrait être plus
resserrée, au prix d'une nouvelle borne propre à chaque modèle. Le mécanisme
retenu vérifie les bornes existantes de la trajectoire effectivement préparée.
Sources et comparaison dans [le catalogue D58](research/refoundation_sources.md).

Cinq catégories D58 et 30 régressions directes passent sur Windows et Linux.
D58 et les cinq tests de politique passent sous ASan/UBSan. Les phases
Ground et Volume des hôtes de test atteignent leur position et libèrent
l'autorité. Le contrôle à profondeur zéro refuse le même trajet diagonal
dont la subdivision prouve la séparation. Un autre cas choisit effectivement
une vitesse ORCA de recul, puis refuse la courbe accélérée préparée qui
traverse le voisin. Les tests couvrent aussi l'incertitude d'un acteur et du
suivi, la péremption à une transition déjà possédée et le refus sous quotas.
Une admission mesurée exige 67 crédits et 1 088 octets de pic de préparation.
Les parcours complets consomment 164 crédits au sol et 152 en volume.

Profil opté Linux Debug, 4 096 ensembles de deux phases observées et de
deux refus de contrôle à profondeur zéro. Médiane de trois exécutions
2,553 s, 462 échantillons dans la FlameGraph cpu-clock à 199 Hz.
`validatePrepared` représente 14,7 % du poids inclusif, dont 10,6 % pour
`verifySweptClearance`. Le pilote inclut construction des fixtures, préparation
et application par l'hôte de test. Les piles et la charge restent propres à
ce corpus. Les données brutes temporaires sont retirées après la capture.
L'[archive D58](evidence/orca-admission.zip) conserve commandes, 34 journaux,
contexte et FlameGraph en 81 472 octets, SHA256
`724bd3292ea3ab75f709dd286c845336a611f22ba352a51ecfc3c8b41d1eaa6e`.

La vérification est qualifiée pour la phase préparée et les bornes hôtes
déclarées, avec une application au temps prévu. Le [raccord D59](#following-avoidance)
active cette vérification dans les profils. L'interruption conserve son
protocole physique et demande son propre traitement des occupations dynamiques.

<a id="following-avoidance"></a>

## Évitement activé par le suivi — T17b/D59

`PathFollowingSettings::avoidance` active ORCA et la vérification continue.
Cette section fournit le repère attendu, la borne de suivi continu de l'hôte,
le nombre maximal de voisins et la profondeur de subdivision. La vitesse
maximale vient du steering résolu. Le bloc suit le remplacement et les
permissions commun/profil/requête du suivi. Un profil qui active la section
admet sa proposition par `follow`. Les entrées d'admission directe rendent
un refus et laissent le guide disponible.

L'hôte prépare une fois un `AvoidancePopulation` depuis le `NeighborSource`
immuable et les bornes du modèle. Le handle partage cet index. Le contrôle
de préparation parcourt N observations en **O(N)**, sans duplication de
leurs données. L'hôte peut réutiliser le même snapshot pour plusieurs corps
et fournir à `propose(observation, step, &input)` l'indice de l'acteur dans
ce snapshot. Le paramètre est un emprunt synchrone. La préparation utilise
la même référence pour le choix de cible et le contrôle de la trajectoire.
Les pas d'une phase déjà admise réutilisent son candidat. À la prochaine
frontière, l'appel fournit un snapshot dont le corps, l'état, la version,
le temps et le propriétaire correspondent à l'observation.

Pour une jonction modifiable, le suivi construit les plans ORCA une fois.
Chaque préférence obtenue par les poids explicites passe par la projection
avant les essais physiques de jonction. La responsabilité reste entière
pour tout voisin dans ce raccord public. La proposition doit passer la
validation D58 sur la trajectoire effectivement préparée. Les phases
verrouillées passent aussi par ce contrôle. Un refus D58 arrête la
préparation courante. Le programme déjà admis conserve ses règles de
publication, d'observation et d'interruption.

Les tampons sont bornés par la capacité de profil et le nombre d'autres
acteurs observés. Ils sont temporaires, sous le quota du suivi ou de la
préparation physique, avec crédits réservés avant leur remplissage. Avec
K plans et W poids, le solveur a un coût pessimiste de **O(W K³)** hors
BVH et préparation physique. Les W essais réutilisent les mêmes plans.
La liaison d'un snapshot à une tentative garde **O(1)** données empruntées.

La validité est celle du modèle documenté sur la durée d'une phase, avec
occupations bornées, temps aligné et tracking déclaré. La couverture des
modèles sur relief ou avec changements de capacité, l'évitement pendant
une interruption et la coordination effective de plusieurs autorités
restent ouverts. Les choix de composition et de prédiction s'appuient sur
[le catalogue D59](research/refoundation_sources.md).

Les cinq catégories D59 et 40 régressions directes passent sur Windows et
Linux. Vingt catégories du suivi et d'ORCA passent sous ASan/UBSan Linux.
Les consommateurs CMake Windows et Linux installent le header public et
appellent la préparation de population. Le format et le nommage des unités
modifiées passent. Les deux hôtes de test utilisent quatre snapshots
successifs. Le plan sur support horizontal et la session avec une jonction
en hauteur atteignent leur destination et libèrent l'autorité. Dans les
deux cas, le moteur applique la vitesse de jonction projetée, dont la
composante x est 0,353397 au lieu d'une préférence supérieure à 0,4.
Le pic total de préparation est de 8 128 octets pour le plan et de
1 088 octets pour la session sur ce corpus. Ces valeurs incluent la
préparation physique et ne mesurent pas un coût isolé d'ORCA.

Le pilote exerce aussi la validation d'un bloc profil, le refus d'admission
directe, les snapshots absents et périmés, le mauvais repère, la phase
verrouillée et un quota nul de voisins. Les [preuves D59](evidence/orca-following.zip)
contiennent le contexte, les scripts et 34 journaux. Archive de 32 435 octets,
SHA256 `d926021d03835fb310d8a241c1558f834407ace30804701474b0586bc8faa928`.

Ce raccord termine la tranche T17b à responsabilité entière. La coordination
devra démontrer que plusieurs engagements physiques sont compatibles et
que leur ordre d'application et leurs reçus préservent la preuve.

<a id="ordered-coordination"></a>

## Admission ordonnée sous engagement — T17c/D60

`MovementExecution::engagement()` et `NavigationSession::engagement()`
exposent le candidat effectivement appliqué après un reçu cohérent, avec
l'observation, le numéro de reçu et la durée restante. La phase doit être
active et sous le même propriétaire, avec son temps exact et sans commande
en attente, interruption ou erreur. Un `MovementEngagement` partage le modèle
et le programme du candidat. Il n'acquiert pas de pouvoir sur le corps.
Ses bornes s'obtiennent sur le temps restant relatif à l'observation, avec
crédits cumulatifs et contrôle de la révision du modèle. La durée restante
est arrondie vers le bas si nécessaire. Les temps passés au modèle sont
arrondis vers l'extérieur dans le domaine restant.

L'hôte peut attacher à `AvoidancePhaseInput::commitments` une liste empruntée
d'indices de voisins. Chaque entrée désigne un engagement et une borne de
suivi continu. L'observation appliquée doit correspondre exactement au
snapshot. Le reçu établit le passé. Le [permis D61](#coordination-permits)
lie la preuve à l'obligation de l'hôte pour le futur. L'absence d'engagement
conserve la prédiction externe sous borne de déplacement.

Le calcul D57 construit ses plans pour les voisins sans engagement. Pour un
voisin engagé, le contrôle D58 vérifie les boîtes de ses deux trajectoires
sur les mêmes intervalles fermés et ajoute l'erreur de suivi de chaque corps.
La séparation doit être prouvée sur toute la phase. La portée BVH continue
de dépendre des bornes globales de vitesse, corps et couverture fournies par
l'hôte. Un engagement trop court, absent de l'observation correspondante ou
impossible à borner donne un refus explicite.

Les C engagements empruntés sont contrôlés en **O(C)** à la cible puis à la
validation, sous la capacité de profil. Les K voisins interrogés font au
pire **O(K log(C+1))** comparaisons d'indices facturées à chaque étape.
Les B intervalles de validation peuvent coûter **O(BK)** comparaisons de
boîtes et appels de bornes. Le scratch conserve **O(K+D)** enregistrements
avec profondeur D, plus les allocations des modèles dans le quota existant.
L'export d'un engagement est **O(1)**, hors métadonnées hôte, sans nouveau
contrôleur ni historique des reçus.

L'admission ordonnée exige que les occupations déjà engagées demeurent
valides. L'ordre peut refuser un passage faisable avec un autre horaire.
L'adoption de groupe et la révocation sûre demandent un contrat hôte
supplémentaire. Les alternatives et les sources sont répertoriées dans
[le catalogue T17c](research/refoundation_sources.md).

Les cinq catégories D60 et 45 régressions ciblées passent sur Windows et
Linux. Quinze catégories du suivi et de la coordination passent sous
ASan/UBSan. Les consommateurs CMake installés compilent et exécutent la
nouvelle interface. Le format et le nommage sont conformes.

Les deux hôtes de test exécutent les commandes au même temps planifié.
Sur support horizontal et en volume, les agents parcourent deux phases
dépendantes et atteignent leurs destinations. Le second engagement est
extrait au milieu du mouvement du premier agent. L'admission indépendante
refuse ces croisements sous la borne externe du scénario. L'écart minimal
aux observations synchronisées est de 0,864396 sur support et 0,868146 en
volume. Les essais négatifs refusent une rencontre au même instant, un
acteur externe menaçant, une version différente et une durée insuffisante.
Le reçu inconnu, l'interruption observée et les plafonds de ressources
conservent leurs barrières.

Le profil Linux Debug répète 512 fois les deux scènes avec leurs contrôles,
soit 1 024 croisements et 2 048 arrivées. La médiane est de 1,506 s sur trois
exécutions. La FlameGraph conserve 319 échantillons à 199 Hz. La vérification
continue représente 7,2 % du poids inclusif, dont environ 2,2 % dans les
bornes des engagements. Les chiffres incluent la construction du scénario,
la préparation et l'application physique. Les [preuves D60](evidence/ordered-coordination.zip)
conservent les commandes, 31 journaux et la FlameGraph en 84 930 octets,
SHA256 `354216af7bedc2d8f51151c1abe9a99dea136c7b84e83c0c4a92f83dbccdf7d6`.

<a id="coordination-permits"></a>

## Permis d'application et arrêt différé — T17c/D61

Une tentative qui utilise des engagements emprunte un `MovementPhasePermit`
émis par l'hôte. L'observation du corps dépendant, le repère, la révision de
population, la durée et la liste ordonnée des preuves de pairs doivent
correspondre à la tentative. Chaque preuve identifie le corps, l'exécution,
la version d'observation, le numéro de reçu et la marge de suivi. Le contrôle
est appliqué à la proposition et à la vérification physique. Pour C pairs,
chaque passage coûte **O(C)** comparaisons sous crédits et **O(1)** scratch.
Les listes empruntées restent chez l'appelant. Le noyau retient un seul
identifiant par phase et commande, **O(1)**, sans table historique ni allocation
supplémentaire pour le permis.

Le destinataire doit vérifier et protéger le permis dans la même transaction
hôte que le premier effet. Une commande coordonnée exige cette capacité et
le reçu appliqué doit confirmer le même identifiant. Un écho absent ou
différent laisse la commande en attente de réconciliation. Un refus avant
effet préserve le corps et son propriétaire. Les avances et l'interruption
portent l'identifiant de la phase en cours.

Sur l'hôte de forces synchronisé, la politique de coordination est injectée
séparément de la dynamique. Le pilote de test conserve un engagement à la
fois. Il vérifie le reçu et l'observation du pair à l'application, puis
l'ordre des pas physiques. Une interruption peut garder son reçu inconnu
pendant que le pair continue son programme déjà appliqué. Si le pair atteint
l'échéance et que le dépendant n'a pas atteint son endpoint physique, le
simulateur n'effectue aucun pas supplémentaire. La fin physique observée
du dépendant libère la protection. Le pair freine ensuite sous la validation
physique existante et publie le reçu d'arrêt après le déplacement réel.

Ces résultats supposent un hôte capable de maintenir le programme et une
horloge synchronisée dont les pas sont contrôlés par l'hôte. Le Studio
interactif ne fournit pas encore de planificateur de groupe pour cette
capacité. Une perte d'actionneur, une modification externe du monde ou un
freinage qui sort de l'occupation promise demandent une preuve de contingence.
La fin de la protection d'une phase ne valide pas les occupations dynamiques
après cette phase. L'adoption conjointe de nouveaux programmes reste ouverte.

Trois nouvelles catégories et cinquante régressions ciblées passent sur
Windows et Linux. Les trois catégories vérifient les refus avant effet,
la corrélation des reçus et la continuation d'un croisement pendant un arrêt
en attente. Le dernier cas vérifie la séparation observée et le freinage
après libération, sur support et en volume. Dix-huit catégories passent
sous ASan/UBSan. Les consommateurs CMake installés, le format et le nommage
ciblé passent aussi. Les [preuves D61](evidence/coordination-permit.zip)
contiennent le contexte, les scripts et 31 journaux. Archive de 29 782 octets,
SHA256 `852bab1bc2b6d3c72e99034bb87290957cfd1ed395fd2deb97a0ea2bd9acc195`.

Le [repli régional confirmé T33](studio.md#studio-regional-pair-fallback)
ajoute un règlement anticipé par `completeInterruption`. Après la preuve
physique du groupe, l'hôte confirme les deux reçus et soumet l'interruption
du dépendant et son reçu appliqué au registre. Le noyau vérifie le permis,
le propriétaire antérieur, la séquence et l'observation au repos avec
une version nouvelle et une heure dans l'intervalle protégé. Le contrôle
coûte O(1) temps et mémoire et s'ajoute au règlement nominal existant.

<a id="coordination-contingency"></a>

## Freinage à frontière préparée — T17c/D62

Un engagement peut emprunter une `MovementContingency` versionnée. Elle
décrit une alternative à partir d'un temps relatif au reçu qui ancre
l'engagement. L'observation complète et le numéro de reçu doivent
correspondre au pair. La couverture s'étend jusqu'à la fin de la phase
dépendante, même si le freinage se termine avant. Le permis identifie aussi
la version de l'alternative. L'hôte la vérifie et la conserve pendant
l'engagement. Les bornes de vitesse, de corps et de suivi de la population
s'appliquent aussi à l'alternative.

Pour B tranches de temps et K voisins, la séparation continue effectue
**O(BK)** comparaisons sous crédits et au plus deux appels de bornes par
voisin et par tranche. Les deux boîtes sont comparées séparément. La
vérification de la branche commence à la frontière, incluse dans la preuve.
L'alternative ajoute une référence par voisin sélectionné, **O(K)** sous
le quota existant. Les coûts propres aux callbacks sont à la charge de
l'appelant via le même contexte. Le noyau ne retient ni le programme, ni
les bornes, ni le contexte après la préparation.

L'hôte de forces prépare le profil à partir de son programme appliqué.
Il vérifie la force disponible, le balayage du corps et le maintien au
point d'arrêt. Le profil qui calcule les bornes est celui qui s'exécute.
La bascule exige l'état exact prévu au temps autorisé et la même révision
de monde. Une demande tardive suit le programme nominal D61. Le freinage
et le maintien avancent l'horloge sous les mêmes contrôles physiques.
Le reçu d'arrêt reste en attente jusqu'à la fin physique de la phase
dépendante. La géométrie observée et la politique de coordination restent
responsables de ce qui arrive après cette phase.

Le pilote couvre le support horizontal et le vol dans l'hôte de forces.
La fenêtre de déclenchement se réduit à un instant planifié. L'hôte doit
pouvoir atteindre cet instant, garantir le freinage et maintenir l'arrêt.
Une perte d'actionneur, une interruption en plein saut avec atterrissage
ou un choix atomique de nouvelles phases de plusieurs corps restent des
cas distincts. Le Studio interactif conserve ses parcours existants.

Quatre catégories D62 et 53 régressions du noyau passent sur Windows et
Linux. Les essais couvrent un conflit qui n'existe que dans la branche
d'arrêt, le freinage appliqué ou différé sur support et en volume, une
couverture trop courte, une version changée avant effet et le budget épuisé.
Les 22 scénarios instrumentés passent sous ASan/UBSan, ainsi que les cinq
contrats directs de l'hôte Studio et le consommateur CMake sur chaque OS.
Le contrôle Studio du freinage ordinaire observe 1,6123724357 s et 13 pas
sur les deux OS. Ce contrôle mesure 1 848 octets pour l'objet hôte, hors
objets externes. Le format et le nommage ciblé passent. Les
[preuves D62](evidence/coordination-contingency.zip) contiennent le contexte,
les scripts et 39 journaux. Archive de 34 955 octets, SHA256
`043562fc1d65b0b9d6e3eadcdbed00f46a328ee590390ae0024caeb049fd5efb`.

<a id="coordination-corridor"></a>

## Échange dans un couloir à une voie — T17c/D63

Le pilote compose deux hôtes de forces avec le suivi natif et les permis
existants. Les murs délimitent une voie de 0,32 unité pour des corps de
0,20 unité de largeur. Le domaine limite aussi la hauteur libre à 0,32
unité. Un refuge ouvre le mur latéral au centre. L'essai sur support et
l'essai en volume partagent le plan de déplacement. Le corps sur support
suit sa contrainte de contact.

L'échange comprend cinq créneaux de deux secondes. Le premier corps
atteint le milieu et entre dans le refuge, le second traverse la voie,
puis le premier revient dans la voie et poursuit jusqu'à l'autre bout.
Chaque créneau utilise le maintien physiquement appliqué de l'autre corps
avec un reçu et un permis frais. Les deux reçus terminaux précèdent la
réattribution des rôles. La comparaison du créneau central conserve le
même trajet et la même observation du pair. Elle retire son engagement et
applique la borne externe de déplacement du voisinage.

Le contrôle sans refuge conserve les mêmes bornes verticales. Lorsque
les deux corps partagent une abscisse, les positions accessibles en
largeur et en hauteur ne permettent pas à leurs enveloppes de se croiser.
Le pilote demande une sortie latérale puis un échange frontal. Il teste
aussi le refus d'un ancien permis après remplacement du maintien et la
consommation du quota de voisins par un pair engagé.

L'horaire est choisi par le pilote. Le noyau prépare, vérifie et exécute
les phases individuelles. La mémoire de coordination est bornée à un
permis actif pour deux corps dans cet essai. L'adoption simultanée de
plusieurs nouveaux programmes, le choix en ligne des créneaux et le
passage à l'échelle restent des travaux distincts.

Les quatre nouvelles catégories et les 22 régressions du pilote passent
sur Windows et Linux. Les 26 scénarios passent aussi sous ASan/UBSan.
Le créneau central est refusé avec la seule observation du pair et admis
avec son maintien engagé. Sans refuge, la sortie latérale rencontre le
mur et l'échange frontal est refusé avant tout pas physique. Un permis
ancien et un quota de voisins insuffisant empêchent aussi l'application.
Les deux corps échangent leurs extrémités à 10 s. Chaque essai observe
160 pas physiques et un écart minimal de 0,75 unité aux observations
synchronisées. Le pilote consomme 3 006 crédits sur support et 2 608 en
volume, dont la préparation, le contrôle indépendant et la physique.
Le pic de stockage suivi par le PMR est de 3 816 octets sur les deux
parcours et revient à zéro en fin d'essai. Cette mesure exclut les objets
du pilote et les allocations hors PMR. Le format et le nommage passent.

Le profil Linux Debug répète les deux parcours 256 fois, soit 512
échanges et 1 024 arrivées. La médiane de trois exécutions est de 1,466 s.
La FlameGraph compte 273 échantillons à 199 Hz. Les poids inclusifs sont
de 34,1 % pour l'application physique des pas, 11,0 % pour le contrôle
du domaine et 2,2 % pour la vérification continue entre corps. Ces
pourcentages peuvent se recouvrir. Le profil inclut le montage du
scénario et son contrôle indépendant. Les
[preuves D63](evidence/coordination-corridor.zip) conservent 35 journaux,
le contexte, les scripts et la FlameGraph en 60 343 octets, SHA256
`4c159985a784b4fdc5bb1bde4a87554b612ba49201715c280f6fd1f3282d4674`.

<a id="coordination-group"></a>

## Départ et pas synchronisés d'un groupe — T17c/D64

`verifyCoordinatedPhases` vérifie un lot de candidats et leurs trajectoires
physiques, à la même date et sur une durée commune. Les indices sont
distincts, ordonnés et liés aux observations exactes du snapshot. Les
enveloppes observées donnent les rayons des corps et l'appelant fournit
les marges de suivi. Chaque paire est vérifiée une fois, y compris si la
requête spatiale ne ramène pas le second corps. Les acteurs hors groupe
restent sous l'enveloppe de déplacement D59, qui doit aussi inclure les
alternatives physiques déjà possibles chez ces acteurs.

La preuve emprunte le vérificateur d'intervalles D58 et le même index de
voisinage. Pour G membres, K voisins sélectionnés par trajectoire et B
intervalles visités par trajectoire, elle coûte **O(B(G²+GK))** comparaisons,
hors requêtes, recherche d'indices et coûts des callbacks. Le scratch
réutilise les indices et la pile de subdivision. Il est borné par les
capacités de membres, de voisinage, de profondeur et d'octets fournies à
l'appel. Les candidats, les trajets et le snapshot restent chez l'hôte.

`ForceGroup` est l'adaptateur de simulation sérialisé. Il prépare les effets
dans des copies de l'état physique des hôtes. Au départ, les trajectoires
intégrées par ces copies passent aussi le contrôle statique complet et le
contrôle mutuel. Pour chaque pas, le lot vérifie les observations, les
révisions et les horloges, puis publie les états et les reçus ensemble.
Les copies d'état et les tables de trajectoires occupent **O(G)** dans
l'arène fournie par l'appelant, en plus du scratch des vérifications.
Les hôtes configurés pour le groupe délèguent la publication au lot. Une
répétition du lot courant retrouve ses reçus en mémoire, sans nouvel effet.
Les reçus alimentent toujours les autorités individuelles.

Cette tranche s'applique à une seule phase par corps, de durée identique,
sans impulsion ni atterrissage, sur un hôte qui maîtrise toute l'horloge.
Un refus avant effet laisse le lot en attente du traitement de l'hôte.
Un reçu perdu après publication se réconcilie auprès du corps concerné.
La [tranche D65](#coordination-group-lifecycle) règle l'abandon avant
effet et l'interruption à une frontière au repos.

Les cinq catégories D64 et 61 régressions ciblées passent sous Windows et
Linux. Le groupe atteint les trois destinations sur support et en volume,
avec 48 pas physiques par rotation et un écart minimal observé de 1 unité.
Chaque départ individuel est refusé si les deux autres corps restent à leur
place. Un croisement incompatible, un acteur externe, une observation
périmée et un quota épuisé refusent le lot avant publication. Les reçus
perdus et les répétitions ne rejouent aucun effet. Le pilote consomme
1 136 crédits sur support et 982 en volume, montage et physique compris.

Les 31 scénarios ASan/UBSan, les cinq contrats physiques Studio et les
consommateurs du SDK passent dans leurs périmètres. L'hôte de forces
occupe 1 856 octets dans ces builds, dont 8 pour son lien vers le groupe.
Les essais du groupe utilisent une arène de 128 Kio fournie par le pilote.
Le format et le nommage ciblé passent. Les
[preuves D64](evidence/coordination-group.zip) contiennent 49 journaux,
les scripts et le contexte en 41 108 octets, SHA256
`9daefa552047fd47368e3bcb7fa43b755347fc51594011026d3b64e283df00cf`.

<a id="coordination-group-lifecycle"></a>

## Abandon et arrêt d'un groupe — T17c/D65

Un échec de préparation laisse la tentative en attente, avec sa cause.
`ForceGroup::abandon` règle explicitement un départ resté sans effet.
Il vérifie chaque corps et prépare tous les reçus déclinés avant
publication. La version du départ le plus récent réglé sert de frontière
monotone par corps. Après remplacement d'un reçu, elle empêche de
déclarer qu'un ancien départ est resté sans effet. L'abandon avance la
version observée et conserve la pose, la vitesse et l'horloge. Une
nouvelle proposition utilise l'observation et l'identité de départ
fraîches. Les reçus ajoutent **O(G)** scratch pour G corps, avec une
frontière de version de taille constante par corps.

Un membre peut demander l'arrêt pendant une phase dont l'endpoint
physique est au repos. Il continue sur la trajectoire déjà vérifiée.
Le lot accepte les avances et les interruptions ensemble, sur un
intervalle de phase explicite. La même commande d'arrêt reste en attente
pendant les pas suivants. Son reçu inconnu contient la dernière
observation physique, qui sert aussi de garde contre une perturbation
avant le prochain pas. Le reçu devient appliqué lorsque le corps atteint
le repos et libère son autorité à la frontière commune. Les autres
propriétaires reçoivent leurs reçus d'avance ordinaires.

Le dernier intervalle publié et le reçu de chaque corps rendent le rejeu
idempotent, même quand tous les membres demandent l'arrêt. Un changement
de révision, une observation périmée ou un quota épuisé refuse le pas
entier. L'hôte groupé ne publie ses pas de sécurité que par le groupe.
Le lot réutilise le contrôle physique, les copies d'état et l'horloge de
D64. Le coût supplémentaire du suivi d'un arrêt est constant par corps,
hors contrôle de la trajectoire et callbacks.

Le périmètre couvre les phases D64 sur le simulateur sérialisé avec une
frontière au repos pour les corps interrompus. Le délai dépend de la
phase restante. Une bascule anticipée, une interruption d'un programme
qui finit en mouvement et l'extension à des horloges indépendantes
requièrent d'autres preuves.

Les cinq catégories D65 et les 41 régressions directes passent sous
Windows et Linux. Les essais valident une nouvelle proposition après
abandon, la continuation physique avec un ou trois arrêts, le rejeu,
le changement de révision et l'épuisement des ressources. Un arrêt
demandé à 0,5 s conserve le programme jusqu'à 2 s sur support et en
volume. Les deux essais observent 48 pas et un écart minimal de 1 unité
entre les centres aux pas publiés. Ils consomment 1 106 et 952 crédits,
montage et physique compris. L'hôte de forces occupe 1 864 octets dans
les builds de test, dont huit pour la frontière de version.

Les 36 scénarios sous ASan/UBSan et les cinq contrats physiques Studio
sur chaque OS passent. Le format et le nommage ciblé passent aussi.
Les [preuves D65](evidence/coordination-group-lifecycle.zip) regroupent
le contexte, les scripts et 47 journaux en 36 057 octets, SHA256
`a3c3cc30013b44751ad5ed3ce5aae412656fc84b74a0cac19df692f34b8093ba`.

T17c qualifie ainsi l'admission ordonnée et l'adoption simultanée dans
les limites des hôtes synchronisés décrites ci-dessus. La synthèse
couvre le croisement, le goulet, les acteurs externes, la publication,
les reçus, les arrêts et les ressources. Le choix en ligne des créneaux,
les branches de freinage de groupe et les autres hôtes restent suivis
dans [remaining.md](../remaining.md).

<a id="steering-multi-axis"></a>

## Préférences radiale, tangentielle et angulaire — T16g/D66

`SteeringComposition` sélectionne des rôles dans le registre natif.
La correction `MAINTAIN_RANGE` ou `MAINTAIN_BAND` fournit la vitesse de
translation avec la dérive de la cible. `STRAFE` fournit un incrément
relatif, selon la normale orientée du plan et la vitesse signée du
profil. La composition ajoute la dérive une seule fois et applique
les limites linéaires à la somme. La limite d'accélération prime
lorsque la vitesse observée ne peut pas rejoindre la limite de
croisière dans l'intervalle. Le chemin historique garde la moyenne
pondérée des préférences de translation.

`FACE_TARGET` calcule une préférence angulaire en radians par unité
de temps, à partir d'un cap et d'une vitesse angulaire observés au
même repère et au même instant. La visée utilise le plan demandé ou la
direction spatiale. Le demi-tour planaire suit la normale orientée.
Le demi-tour spatial demande un axe de repli. La visée spatiale laisse
le roulis libre. Le profil borne la vitesse et l'accélération
angulaires, séparément de la translation. Le temps de réponse impose
le même domaine d'intervalle que la régulation radiale à axe fixe.
Une demande de cap seule laisse la préférence de translation absente.

Le builder `NavigationBuilder::composeSteering` applique le profil
résolu et sa provenance. Les modes de tangente et de rotation sont
réservés à leurs rôles, y compris lors du choix d'une stratégie de
suivi linéaire. Les entrées empruntées restent chez l'appelant. Avec
trois axes au plus, la composition garde un scratch local **O(1)**,
hors rappels. Elle effectue jusqu'à trois recherches, chacune
**O(K log R)** pour des clés de K caractères et R stratégies. Les
rappels utilisent le même contexte de travail et d'octets.

Cette tranche calcule des préférences de vitesse et de cap. Le raccord
au mouvement devra vérifier la pose du corps et ses contacts sur la
phase entière, puis comparer les observations et les reçus physiques.
Les modes qui en dépendent restent identifiés dans le catalogue.

Les cinq nouvelles catégories et les 35 régressions directes passent
sous Windows et Linux. Les 20 tests instrumentés passent sous ASan et
UBSan. Les consommateurs du SDK CMake installé invoquent le builder
sur les deux systèmes. Le contrôle du format et du nommage ciblé passe.
Le scénario instrumenté à trois axes consomme huit crédits et aucun
octet de scratch alloué, hors mise en place du registre et physique hôte.
Les [preuves D66](evidence/steering-multi-axis.zip) regroupent le contexte,
les scripts et 34 journaux en 30 309 octets, SHA256
`0c8e9e39948956c1d372e50daef22e707d782ae1040a9f8b97b0067b948b559e`.

<a id="steering-oriented-execution"></a>

## Réalisation d'une phase locale orientée — T16g/D67

`NavigationBuilder::buildSteeringExecution` résout les préférences à
l'instant de l'observation, dans le repère du monde opt-in et avec les
limites du profil. Si un catalogue est configuré, le modèle doit
figurer dans la sélection effective. Le builder refuse une autorité
existante, une observation issue d'une autre source et un horizon ou
un premier pas maximal irreprésentable sur l'horloge observée.

`SteeringMovementWorld` résout l'extrémité du mouvement et vérifie la
trajectoire produite par le modèle dans la préparation commune. La
translation et la rotation sélectionnées sont des consignes terminales.
Un axe absent reste au choix de l'hôte. La validation hôte couvre les
capacités, les contacts, l'état initial et les limites physiques pendant
la phase entière. Un retour limité aux extrémités est refusé. Le monde
couvre le repère et la géométrie du corps dans sa révision. L'hôte
conserve la pose, les vitesses angulaires et la courbe derrière les
identités d'état et de programme existantes. Reynolds (S01), Shoemake
(S124) et Baraff (S125) motivent la séparation entre préférence, pose et
dynamique. Redon et al. (S114), LaValle (S126) et Catto (S127) éclairent
le contrôle continu et les limites des contrôles approchés. Voir les
[sources](research/refoundation_sources.md).

Un seul `MovementExecution` est installé après la préparation. Il
conserve le modèle et la version exacte de l'observation d'admission.
Les commandes et l'interruption suivent le protocole existant. Une
variation de version entre la préparation et le départ exige une nouvelle
préparation. L'hôte contrôle atomiquement le droit d'appliquer chaque
commande et déclare l'état physique réellement observé dans le reçu.
Une divergence de l'identité de pose entraîne un échec de suivi. Si
l'autorité est toujours détenue, elle reste à résoudre par interruption.

Le noyau ne rajoute aucun champ aux états de recherche ou candidats.
Le contrôle du modèle sélectionné parcourt au plus M entrées du profil,
en **O(M)** crédits et **O(1)** espace temporaire, hors références
partagées déjà configurées. La résolution libère sa mémoire temporaire
avant la préparation. Le pic de ces deux étapes est leur maximum.
Les crédits sont cumulatifs sur l'évaluation, la résolution et la
préparation. Les données de pose durables et le coût de l'actuation
appartiennent à l'hôte et sont hors de ces mesures.

Les tests exercent une translation accélérée et une rotation couplées
avec un segment orienté, un axe vertical sur support plan et un axe
horizontal en volume. Le cas en rotation seule heurte une demi-zone
interdite uniquement entre ses deux poses extrêmes. Le modèle de test
borne séparément le déplacement du centre et celui de l'extrémité.
L'hôte d'essai intègre sa dynamique avant de publier un reçu. Ce
périmètre couvre une phase locale. L'enchaînement orienté dans un
guide, le roulis prescrit et les intégrations Studio ou Minecraft
restent ouverts.

Les cinq nouveaux cas et vingt régressions directes passent sous
Windows et Linux. Les cinq nouveaux cas passent sous ASan/UBSan.
Les consommateurs CMake du SDK installé passent sur les deux OS.
Les quatre unités ciblées passent le contrôle de nommage et le
format est conforme. Le cas de référence utilise 15 crédits de
préparation et d'évaluation, avec zéro octet de scratch alloué.
Les [preuves D67](evidence/steering-oriented-execution.zip) regroupent
le contexte, les scripts et 18 journaux en 31 699 octets, SHA256
`8f11e3b2f1e1792a216fca9472fb8d2fff2e3f0b616b21217607e5bb1f045a8c`.

<a id="steering-guide-junctions"></a>

## Admission orientée aux jonctions — T16h/D68

Une politique de phase peut joindre un `SteeringPhaseTarget` à
son extrémité. Il lie les préférences et les limites au monde,
au corps, à la source, à la version de l'observation, au repère
et au temps utilisés. Les paramètres et l'observation de cap
sont copiés par valeur pour la durée de la préparation. La
validation du corps passe par le même adaptateur typé que dans
[D67](#steering-oriented-execution), puis la politique applique
son contrôle additionnel. L'attestation de phase et ses données
empruntées ne persistent pas dans les commandes.

L'orientation peut être ajustée entre deux phases seulement si
la jonction est ordinaire et si les phases partagent la même
instance de modèle et sa révision. Le guide conserve ses positions,
supports, événements et état final. Le plafond de coût de la politique
reste vérifié avant publication. Une politique
respecte en plus les clôtures sémantiques fournies par son hôte.
L'identité opaque ne peut représenter que des changements d'état
autorisés par cette politique et vérifiés par le monde typé.
Lorsqu'une phase suivante démarre avec une pose observée différente
de celle du guide, elle exige une nouvelle validation orientée,
y compris si sa propre sortie est verrouillée. Les permis
coordonnés utilisent leur contrat d'admission dédié.

Les comparaisons consultent deux phases voisines à chaque
jonction, avec un coût **O(1)** en temps et mémoire hors modèle,
monde et politique. La préparation, les limites de travail
et le quota temporaire sont ceux du propriétaire existant.
L'état de recherche, le candidat et le protocole de reçus
gardent leur représentation. En cas de refus, le dernier
propriétaire confirmé garde l'autorité jusqu'au reçu d'arrêt.

Reynolds (S01) motive la séparation de la préférence et de sa
réalisation. Shoemake (S124) et Baraff (S125) motivent la continuité
de la pose et de ses vitesses. LaValle (S126) motive la vérification
du corps sur le segment entier. L'autre option examinée, enchaîner
des phases locales D67, ferait repasser chaque frontière par un
relâchement et une nouvelle acquisition du droit de mouvement.
Voir les [sources](research/refoundation_sources.md).

Les hôtes analytiques d'essai réalisent trois phases au sol et en
volume, avec inversion de vitesse angulaire et retour à la pose
finale prescrite. Une variante touche le mur pendant l'inversion
alors que les deux extrémités sont libres. Le suivi circulaire
avec déplacement du centre et l'intégration au builder de suivi
restent des étapes de T16h.

Les cinq nouveaux cas et les 35 régressions directes passent sous
Windows et Linux. ASan/UBSan valide les cinq nouveaux cas. Les
consommateurs du SDK installé, le format et le contrôle des trois
unités C++ ciblées passent. Les parcours utilisent chacun 91 crédits
avec la construction du guide et zéro octet de scratch à l'admission.
Les [preuves D68](evidence/steering-guide-junctions.zip) regroupent
le contexte, les scripts et 18 journaux en 30 887 octets, SHA256
`066b54791e85b3a3f3eb5544e421daea17b31beb2102bb19349c17f144d60413`.

<a id="oriented-path-following"></a>

## Suivi orienté d'un arc — T16h/D69

`PathFollowingBuilder::oriented` utilise les mêmes autorisations de
modèles, clôtures et plafond de coût que le suivi linéaire. Il copie
les clés des axes et utilise les limites de steering résolues par
profil. La variante orientée prépare une proposition par phase.
Le poids, l'anticipation et l'évitement du suivi linéaire demandent
leur propre mode. Le monde opt-in est emprunté par la politique.

À une jonction éditable, `SteeringFollowingWorld` retourne par valeur
une observation de la cible et du cap, liée au corps, à la version
physique, à la source, à l'instant et au repère. Une cible cinématique
peut porter sa propre échéance. Le registre produit les consignes.
La résolution hôte reçoit aussi l'extrémité du guide, puis le propriétaire
prépare et contrôle le mouvement orienté complet selon D68. Une clôture
conserve sa position, son support, sa vitesse et sa pose terminale.
Si la pose entrante a été ajustée, son balayage est quand même contrôlé
par la capacité orientée. Le refus conserve le dernier propriétaire
confirmé jusqu'au reçu d'arrêt.

Le stockage propre à cette variante contient les clés et les axes.
Il est alloué uniquement pour une politique orientée, sous le quota
du builder. À chaque phase, la requête et le résultat occupent un
nombre fixe de valeurs, **O(1)** hors calcul du registre et de l'hôte.
La sélection fait au plus trois recherches **O(K log R)** pour une
clé de K caractères et R entrées. Les contrôles communs de permissions
et de révisions restent bornés par leurs limites existantes. Aucun
historique de cible par agent ou copie du guide n'est retenu.

La recette **CIRCLE_STRAFE** compose MAINTAIN_RANGE, STRAFE et FACE_TARGET.
Le champ de guidage de S128 sépare correction et tangente. L'anticipation
de S129 vise le trajet, tandis que la recette régule la distance à une
cible observée. Une courbe d'orbite imposée par le noyau doublerait les
contraintes du modèle hôte. S130 distingue contrôle échantillonné et
dynamique réelle. S131 borne les promesses de convergence sur une
courbe fermée. Voir les [sources](research/refoundation_sources.md).

Les hôtes d'essai réalisent quatre phases de 0,5 unité de temps sur
un arc de 0,72 rad, avec trois jonctions ajustées et une pose finale
fixée. Le sol utilise un support plan. L'essai en volume utilise un
plan vertical décalé le long de sa normale. Le rayon de consigne est 4.
Les mesures utilisent les reçus
toutes les 0,25 unité de temps, aux jonctions et entre elles. Le
balayage physique du segment orienté, lui, couvre la trajectoire
entière. Une variante refuse le troisième mouvement devant un
obstacle, avant émission. Les résultats s'appliquent à ce modèle
analytique, à un arc guidé et au builder C++ explicite. L'admission par
[Plan et Session](#owner-oriented-following) est traitée dans D70.
Les autres modes d'orbite restent à qualifier.

Les deux hôtes donnent les mêmes maxima observés sur le corpus.
L'écart de rayon vaut 0,138187 unité, l'écart de visée 0,378633 rad.
Chaque parcours utilise 210 crédits, préparation du guide et de la
politique comprises. Les cinq nouveaux cas et trente régressions
directes passent sous Windows et Linux. Les cinq cas passent aussi
sous ASan/UBSan. Le format, les quatre unités ciblées et les
consommateurs du SDK installé passent. Les
[preuves D69](evidence/oriented-path-following.zip) regroupent le
contexte, les scripts et 18 journaux en 29 990 octets, SHA256
`5bd5ae35d91e83f98edc48cdf728905793d85117af16240398d2250c9b807924`.

<a id="owner-oriented-following"></a>

## Admission du suivi orienté par Plan et Session — T16i/D70

`NavigationFollowingSettings::oriented` sélectionne les axes
de D69 dans la section de suivi. La résolution vérifie leur forme,
les limites de caractères et la capacité d'une proposition. Le bloc
immuable possède les clés orientées ou les poids linéaires. Le
profil peut être dérivé sans recopier ce bloc. Une requête peut
changer le mode si son droit de remplacement du suivi le permet.
La disponibilité des clés dans le registre est vérifiée lors de
la construction de la politique. La configuration et le PMR ont
les mêmes règles de durée de vie que le suivi linéaire.

Le point d'entrée `follow` de Plan et Session transmet la même
sélection effective au builder existant. L'admission vérifie la
capacité `SteeringFollowingWorld` du monde physique courant et
lie la politique à son repère. Le snapshot de Session est utilisé
pour la planification. Les observations de cible et de cap viennent
du monde d'exécution. Le Plan emprunte ce monde, le PMR et le budget
pour la durée du contrôle transféré, selon son contrat public.
La Session conserve son monde courant jusqu'au règlement du contrôle.

Avec un profil orienté, le transfert passe par `follow`. Les erreurs
ordinaires de capacité, de clé, de permission ou de quota rendent
le guide encore disponible. Une autorité en cours interdit une seconde
adoption. Une édition canonique produit un guide d'une nouvelle
révision. Les permissions de l'ancien guide échouent avant transfert.
Un changement de repère après admission demande une interruption
si l'autorité est encore détenue.

Pour K octets de clés, la résolution copie **O(K)** octets sous
quota. Une dérivation sans remplacement partage le même bloc avec
un handle **O(1)** après validation des clés. La vérification de
capacité se fait une fois par admission, sans copie du monde.
Le builder et la préparation de l'hôte gardent leurs propres coûts
bornés. S18 motive l'identification explicite de la capacité et la
durée d'emprunt. S74 motive le bloc immuable partagé. S55 distingue
transfert, résultat physique et interruption. S126 rappelle que le
balayage se vérifie sur chaque mouvement effectivement préparé. Voir
les [sources](research/refoundation_sources.md).

Les essais parcourent l'arc sur support via Plan et en volume via
Session. Le test de capacité utilise aussi un snapshot orienté et un
monde courant sans cette capacité. Les essais vérifient le transfert
sans effet, l'exécution sous une seule autorité, les révisions et les
deux quotas. Les mesures concernent les hôtes analytiques de D69.

Les cinq nouveaux cas et les trente régressions directes passent
sous Windows et Linux. Les cinq nouveaux cas passent aussi sous
ASan/UBSan. Le format, le nommage des six unités ciblées et les
consommateurs du SDK installé passent. Les reçus donnent les
mêmes maxima de rayon et de visée que D69, respectivement
0,138187 unité et 0,378633 rad. Les
[preuves D70](evidence/owner-oriented-following.zip) regroupent
le contexte, les scripts et 18 journaux en 29 826 octets, SHA256
`3a538ee54bbf41f257045490b02f68a47cc2b3a6f857a2ee45f61f30252e8c5f`.

<a id="velocity-facing"></a>

## Cap selon la vitesse observée — T16j/D71

`rgn.face-velocity` est un axe angulaire du registre. Il vise
la vitesse linéaire actuelle du corps. La direction peut être
projetée dans un plan ou suivie en espace. La marche arrière
utilise le sens signé de la vitesse. Un demi-tour planaire
utilise la normale orientée. Un demi-tour spatial demande un
axe de repli lorsque l'axe de rotation est indéterminé. Les
contrôles de repère et de fraîcheur du cap s'appliquent toujours.

Une vitesse exactement nulle ou une projection exactement
nulle demande une vitesse angulaire nulle. Le corps peut continuer
à tourner le temps du freinage, sous la limite d'accélération du
profil. En mouvement, chaque évaluation recalcule le cap depuis
l'observation et garde le roulis libre en espace. La politique
peut composer cet axe avec la distance et la tangente. Le
modèle hôte doit encore réaliser le mouvement et vérifier son
balayage.

Le calcul de projection et de rotation partage le même code
que FACE_TARGET. Pour deux directions de taille fixe, le coût
est **O(1)** en travail et en mémoire temporaire, hors recherche
de clé et préparation physique. La visée selon la vitesse ne
garde aucun historique ni état propre par corps. S01 motive
le cap selon la vitesse et l'absence de nouvelle visée à l'arrêt.
S124 motive la rotation minimale, et S125 la distinction entre
consigne de cap et dynamique angulaire réelle. Voir les
[sources](research/refoundation_sources.md).

Les essais physiques exercent l'arc orienté au sol par Plan et
en volume par Session, puis un arrêt linéaire avec rotation
résiduelle, freinage et reprise vers une nouvelle direction.
Les commandes restent soumises au contrôle continu de l'hôte
et conservent la pose finale prescrite. Cette qualification porte
sur la vitesse observée et les hôtes analytiques du corpus.
La [prédiction LOOK_AHEAD](#predicted-facing) est traitée dans D72.

Les cinq nouveaux cas et 25 régressions directes passent sur
Windows et Linux. Les cinq nouveaux cas passent aussi sous
ASan/UBSan. Le format, le nommage des six unités ciblées et les
consommateurs du SDK installé passent. Les deux arcs donnent un
écart maximal de visée à la vitesse de 0,539882 rad sur les reçus.
Le cas angulaire de référence utilise trois crédits sans
allocation temporaire. Les [preuves D71](evidence/velocity-facing.zip)
regroupent le contexte, les scripts et 18 journaux en 28 989 octets,
SHA256 `80cc631aeb70d98bffbc4b7cac4c9a58f4bf60e61a08aeb891d85f2f17c66295`.

<a id="predicted-facing"></a>

## Cap selon le déplacement prévu — T16j/D72

`rgn.look-ahead` oriente le corps selon un déplacement prévu
par l'hôte. Le déplacement est un vecteur en unités de longueur
depuis l'observation courante. Son horizon relatif est positif
et au plus égal à `maximumPredictionTime`. L'instant et le repère
de départ doivent correspondre à l'observation utilisée pour
évaluer la stratégie. Un horizon au-delà du plafond est refusé
car le déplacement déclaré appartient à son horizon original.
L'hôte fournit la prévision avec le corps, la source et la
version physique dans l'instantané de suivi.

Le calcul réutilise la projection et la rotation de D71.
Un déplacement nul ou sans projection demande de freiner
la rotation dans les limites du profil. Une prévision absente
ou périmée refuse la phase. L'hôte paie le calcul de la
prévision avec les crédits et le scratch de préparation.
Une fois la prévision fournie, la stratégie traite un nombre
fixe de valeurs en **O(1)** travail et mémoire temporaire,
hors recherche de clé et préparation du corps. Elle ne
conserve aucun échantillon ni trajectoire.

S01 distingue la prévision du déplacement et la projection
sur le trajet. S129 décrit l'alternative d'un point de visée
géométrique. S130 rappelle les conditions nécessaires pour
transposer les garanties d'un modèle échantillonné. S126
motive le contrôle du corps sur le mouvement entier. Une
extrapolation à vitesse constante donnerait la direction
actuelle. Une phase nominale du guide pourrait commencer
dans un état différent de l'observation. La prévision hôte
est donc liée à l'état observé, puis le modèle prépare et
valide la trajectoire qui sera réellement proposée. Voir les
[sources](research/refoundation_sources.md).

Sur les arcs d'essai, le monde calcule le déplacement à
0,375 unité de temps depuis l'état observé avec un modèle
cubique jusqu'à la prochaine jonction. Le profil autorise
un horizon de 0,5. Le premier cap tourne dans le sens opposé
à celui que demanderait la vitesse instantanée. Plan sur
support et Session en volume parcourent chacun les quatre
phases sous une seule autorité. Le cas périmé bloque la
transition avant la préparation orientée et conserve le
dernier propriétaire jusqu'au reçu d'arrêt. Les résultats
qualifient ce corpus et ce contrat de prévision hôte.

Les cinq nouveaux cas et les trente régressions directes passent
sur Windows et Linux. Les cinq nouveaux cas passent aussi sous
ASan/UBSan. Le format, le nommage des cinq unités ciblées et les
consommateurs du SDK installé passent. Sur les deux arcs, les
reçus donnent un écart radial maximal de 0,138187 unité et un
écart maximal de 0,619204 rad entre le cap et la vitesse instantanée.
Le cas angulaire de référence utilise trois crédits sans allocation
temporaire, hors prévision hôte. Les [preuves D72](evidence/predicted-facing.zip)
regroupent le contexte, les scripts et 18 journaux en 30 753 octets,
SHA256 `b7d7ab05dbd4676e9ef9d672feb6113017cd1ee09e24e28e88867f2b83730571`.

<a id="independent-facing-orbit"></a>

## Orbite avec cible de regard indépendante — T24a

`PathSteeringAxes::facingTarget` sélectionne le point commun
de translation ou la cible indépendante. Le choix appartient
à la section de suivi orienté du profil. Le monde renvoie les
deux cibles dans le même `PathSteeringObservation`. Une cible
statique appartient au repère et à l'instant du snapshot.
Une cible cinématique peut avoir son propre instant d'échantillonnage,
avec le repère, la révision et la fenêtre de validité du registre.

La recette compose `maintain-range` et `strafe` autour du centre,
avec `face-target` sur la seconde cible. Le mode commun reste
le choix par défaut, y compris pour CIRCLE_STRAFE. Le mode
indépendant rend `missingData` si la cible manque et réutilise
les refus de fraîcheur et de repère du registre. Le calcul fait
un choix et construit une vue locale en O(1) temps et mémoire.
Il ne retient pas le snapshot. Le registre, l'hôte et la validation
physique conservent leurs propres coûts sous les quotas existants.
Une stratégie dédiée dupliquerait les calculs des trois axes.
Deux lectures hôtes risqueraient de combiner des révisions distinctes.
[Reynolds, composition et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Khatib, position et orientation de la tâche](https://khatib.stanford.edu/publications/pdfs/Khatib_1987_RA.pdf) ·
[LaValle, validation dans l'espace des configurations](https://lavalle.pl/planning/ch5.pdf)

Les parcours Ground via Plan et Volume via Session comparent
deux exécutions du même arc. Les positions et vitesses linéaires
observées restent égales. La seconde cible inverse le premier
virage, et le corps conserve la même autorité jusqu'à la pose
finale du guide. Trois autres catégories couvrent les cibles
absentes, périmées ou hors repère, le contact du corps tournant
et le dépassement d'accélération lors du retour à la pose finale.
Un refus pendant le trajet conserve l'autorité jusqu'au reçu
d'arrêt. Les jonctions verrouillées gardent la pose du guide.

Les 45 tests ciblés passent sous Windows et Linux. Les cinq
catégories de la recette passent également sous ASan/UBSan.
Le formatage et les quatre fichiers C++ touchés passent
le contrôle de nommage.
Le corpus qualifie le suivi d'un arc fourni et une rotation
autorisée par les hôtes de test. La génération d'orbites,
le couplage avec l'évitement et le raccord Studio ne font pas
partie de cette validation.

<a id="adaptive-independent-facing"></a>

## Suivi adaptatif avec cible de regard indépendante — T24b

Le profil associe la stratégie linéaire et ses poids habituels à
un axe de regard indépendant. Les clés d'axes et les poids sont
possédés dans le même bloc immuable sous quota. Une combinaison
avec des axes radial ou tangentiel ajouterait un second producteur
de vitesse. Le profil la refuse. Le [raccord d'évitement T24c](#oriented-following-avoidance)
étend ensuite ce profil avec une preuve de voisinage.

À une jonction éditable, le suivi choisit son point sur le guide
et calcule la préférence linéaire. Le même suivi lit un instantané
hôte pour l'axe angulaire. Chaque poids explicite produit un
couple vitesse et cap que l'hôte résout en un seul état terminal.
Le corps entier est contrôlé par le validateur orienté. La
préparation commune contrôle ensuite une continuation depuis
cette jonction. L'autorité revalide le candidat choisi avant sa
commande. Les jonctions verrouillées et la pose finale gardent
le contrat du guide.

Le cap est calculé une fois par phase. Pour K poids, la sélection
effectue au plus K résolutions et 2K préparations d'essai, avec
O(K) arithmétique locale et O(1) état temporaire en plus du
pool borné. Les recherches dans le guide, le registre et les
coûts physiques se comptent séparément. Les deux évaluations
de steering partagent le plafond de termes et les crédits
de la phase. L'hôte reste propriétaire du modèle et des effets.
[Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Khatib](https://khatib.stanford.edu/publications/pdfs/Khatib_1987_RA.pdf) ·
[LaValle](https://lavalle.pl/planning/ch5.pdf)

Le corpus utilise un guide Ground via Plan et Volume via Session.
Les 58 tests ciblés passent sous Windows et Linux, et les trois
catégories du suivi combiné passent sous ASan/UBSan. En Volume,
le premier essai de vitesse est refusé et le poids explicite
suivant est retenu à partir du même instantané de regard. Les
refus couvrent la cible absente, la capacité hôte manquante,
les quotas de mémoire et de termes et le contact du corps
tournant avec conservation de l'autorité jusqu'au reçu d'arrêt.
Le corpus couvre le suivi d'un guide fourni. Une cible de translation
mobile qui impose une nouvelle route relève du replanning de
l'hôte. Le lot ne qualifie pas l'interface Studio.

<a id="oriented-following-avoidance"></a>

## Évitement pendant le suivi orienté — T24c

Le profil de suivi adaptatif accepte les sections de regard
indépendant et d'évitement dans le même repère. L'hôte active
`AvoidancePhaseInput::selfHullCoversPhase` lorsqu'il peut
garantir que la sphère dérivée de son enveloppe observée
contient le corps relatif à sa référence pendant toute phase
proposée. Une rotation rigide autour de la référence conserve
le rayon. Une forme variable doit rester dans la même sphère.
En l'absence de cette garantie, le suivi combiné rend
`unsupported/coverage` avant la résolution. La garantie de
population sur la géométrie et le déplacement des voisins
reste applicable. L'attestation du corps est empruntée pour
l'appel et n'ajoute aucun champ par acteur au snapshot.

Les poids explicites du suivi passent par la projection ORCA.
Chaque essai orienté utilise le même adaptateur que
l'autorité. Le balayage hôte puis le contrôle de séparation
portent sur une seule trajectoire et le même budget. La
continuation depuis la jonction est préparée par le monde
physique. Elle sera contrôlée contre un nouveau snapshot avant
d'être commandée. Les phases verrouillées restent soumises
au contrôle du voisinage.

Pour W poids, K voisins et B intervalles du balayage,
l'ajout de la preuve dans la sélection coûte au plus
O(WBK) comparaisons de séparation. Les plans ORCA restent
construits une fois. Le scratch par essai est borné sous le
pool existant et aucune trajectoire d'essai n'est conservée.
Les bornes du modèle, requêtes d'index et coûts de projection
s'ajoutent séparément. Le voisin sans engagement garde la
borne de déplacement indépendante. Un engagement doit
correspondre à un reçu et à un permis valable. La commande
orientée porte alors la révision du permis et le reçu
appliqué doit restituer cette révision. Le raccord ne crée pas de permis.
[ORCA, hypothèses de réciprocité](https://gamma-web.iacs.umd.edu/ORCA/) ·
[PhysX, formes dans le repère du corps](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html) ·
[LaValle, validation du mouvement](https://lavalle.pl/planning/ch5.pdf)

Les 61 tests ciblés passent sur Windows et Linux. Les quatre
catégories de la combinaison passent aussi sous ASan/UBSan.
Le formatage et le nommage des sept fichiers C++ modifiés
sont vérifiés. Les parcours
Ground via Plan et Volume via Session vérifient qu'un voisin
indépendant réduit la composante de vitesse vers lui et que
le corps conserve sa cible de regard. Un refus de couverture
en cours de trajet garde l'autorité jusqu'au reçu d'arrêt.
Le corpus exerce aussi un permis Ground valide avec un
voisin engagé et refuse un permis d'une autre version avant
la résolution de la phase. Il qualifie des guides fournis,
des enveloppes conservatrices et des voisins couverts par
le modèle du test. La génération de routes et l'interface
Studio restent distinctes de cette preuve.

<a id="moving-frame-steering-target"></a>

## Cible de steering dans un repère mobile — T24d

`resolveSteeringOffset` prend une pose hôte et un décalage
local. La pose exprime l'origine, l'avant, une indication du
haut et les vitesses du repère en coordonnées du monde.
Les axes locaux sont X avant, Y gauche et Z haut. Le calcul
normalise les directions, reconstruit un repère direct et
refuse les directions qui ne définissent aucun axe transversal.
Il transforme le décalage en bras r et retourne la position
`p + r` et la vitesse `v + ω × r` au même instant et sous
la même révision hôte. Pour une dimension fixe, le calcul
est O(1), consomme un crédit et n'alloue aucun stockage.
Un dépassement numérique donne `numericRange`.

Le résultat possède l'observation et prête une vue aux
stratégies existantes. La cible est déclarée instantanée.
Une évaluation à un autre instant est refusée. Les
stratégies de prédiction linéaire refusent un horizon
positif pour cette cible. Elles conservent leur modèle
linéaire pour les cibles qui le déclarent. La rotation
future n'est pas déduite de la vitesse instantanée.
Une prévision nécessite une nouvelle observation ou un
modèle fourni par l'hôte.
[Reynolds, offset pursuit](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Lynch et Park, vitesses rigides](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[ROS REP 103, axes](https://www.ros.org/reps/rep-0103.html)

La recette MOVE_TO_OFFSET réutilise `maintain-range` à
distance voulue nulle. Le choix produit une vitesse
préférée. Les hôtes de test au sol et en volume réalisent
les forces correspondantes avec les contrôles de corps et
les reçus existants. L'orientation relative du corps, la
génération de route et la prévision de la pose hôte sont
des capacités distinctes.

Les 56 tests ciblés passent sous Windows et Linux. Les
quatre catégories ajoutées passent aussi sous ASan/UBSan.
Le formatage et le nommage des huit fichiers C++ modifiés
sont vérifiés. Le
corpus physique réévalue la cible pendant seize phases
de 0,5 s et exerce une origine qui translate avec une
rotation de 0,2 rad/s. Les écarts finaux concordent sur
les deux plateformes.

| Domaine | Écart de position | Écart de vitesse |
|---|---:|---:|
| Ground | 0,015704 | 0,002073 |
| Volume | 0,015711 | 0,002121 |

Les valeurs sont en unités de scène et unités de scène par
seconde. Les tests observent l'arrivée dans le voisinage de
la cible mobile et la libération d'autorité après chaque
phase. Ils ne constituent pas une preuve de convergence pour
des repères ou des corps arbitraires.

<a id="relative-pose-steering"></a>

## Maintien d'une pose relative — T24e

`resolveSteeringPose` compose le décalage et l'attitude locale avec
le même repère mobile que `resolveSteeringOffset`. Il retourne le point,
sa vitesse avec le bras de levier et une attitude monde (avant, haut et
vitesse angulaire). Les deux observations sont instantanées et liées à
la même époque. Les axes de l'agent sont fournis par l'hôte. Les anciennes
stratégies de cap acceptent toujours une observation sans axe haut.

La recette combine `maintain-range` à distance voulue nulle et
`match-attitude`. Cette stratégie calcule le logarithme de la rotation
relative exprimée en axes monde. La composante dominante du quaternion
intermédiaire évite de perdre l'axe près du demi-tour. Le calcul prend
l'arc court. Au demi-tour exact, la composante dominante positive
départage les deux arcs, avec l'ordre X/Y/Z en cas d'égalité numérique.
Une discontinuité subsiste à cette frontière. Les angles d'Euler
introduiraient un ordre et des singularités. La partie antisymétrique
seule s'annulerait au demi-tour.
[Lynch et Park, logarithme de rotation](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-2-3-exponential-coordinates-of-rotation-part-2-of-2/) ·
[Shepperd, conversion par composante dominante](https://ntrs.nasa.gov/citations/19780048191) ·
[Lee et al., suivi de l'attitude](https://arxiv.org/abs/1003.2005)

La vitesse préférée ajoute la vitesse de la référence à l'écart angulaire
divisé par le temps de réponse. Les limites publiques existantes régulent
la vitesse et l'accélération. La résolution du repère consomme un crédit,
et la stratégie utilise les trois crédits usuels de l'axe angulaire.
Le calcul est O(1) en temps et en espace local pour des repères 3D,
sans allocation ni historique, hors registre et appels hôtes.
Une demande de projection planaire est refusée par la stratégie.
L'hôte planaire peut réaliser un lacet, tandis que la réalisation d'un
roulis dépend du modèle hôte. La phase passe par le même contrôle du corps
entier et les mêmes reçus d'exécution que les autres phases orientées.
[LaValle, validation continue](https://lavalle.pl/planning/ch5.pdf)

Les 71 tests ciblés passent sous Windows et Linux, dont cinq nouveaux
cas aussi vérifiés sous ASan/UBSan. Ils couvrent la composition du
repère, le roulis à cap constant, un axe oblique, le demi-tour, les
observations périmées, les quotas et le refus d'un contact entre deux
poses libres. Le formatage et le nommage des neuf fichiers C++ modifiés
sont vérifiés. Les parcours de huit phases de 0,5 s terminent à
0,00029373 unité de scène et 0,02490234 radian de la référence, avec
des résultats identiques pour le lacet au sol et le roulis en volume.
Le banc physique utilise une rotation autour d'un axe fixe. Le
balayage hôte en rotation 3D arbitraire, la prévision de pose et la
stabilité pour une dynamique quelconque restent à qualifier.

<a id="oblique-body-attitude"></a>

### Rotation physique sur un axe oblique en Volume — T174 P02

L'hôte du banc utilise l'axe unitaire `(0, 3/5, 4/5)` et un bras
perpendiculaire. Le registre d'attitude compose la rotation avec la
translation. Le modèle hôte résout et intègre ses commandes angulaires
comme pour ses axes cardinaux. Huit phases de 0,5 s donnent un écart de
position de 0,00029373 unité de scène et un écart de 0,02490234 radian.
Les valeurs concordent sous Windows et Linux x64.

Un second parcours vise un angle qui sature le taux terminal à 4 rad/s.
La phase de 1 s va de 0 à 2 radians. Le bras est dégagé au départ et à
l'arrivée, mais sa projection atteint la paroi près de π/2. Le balayage
refuse la collision avant l'admission. Avec un dégagement suffisant,
l'hôte exécute la même phase et le reçu final confirme la pose à 2 radians
et la libération de l'autorité. Le Ground refuse toujours le roulis que
son actionneur planaire ne sait pas exécuter. Les cinq CTests de pose
relative et d'attitude passent sur les deux plateformes.
Clang-format 22.1.8 vérifie 703 fichiers. Le nommage ciblé couvre 40
fichiers sans diagnostic, avec 663 hors portée.

Le banc sépare le calcul de préférence, l'admission et l'observation.
Comparer uniquement les extrémités manquerait le contact intérieur.
Changer le repère de tout le banc conserverait un actionneur cardinal
dans son repère d'origine. Le contrôle analytique porte sur un axe fixe
fourni par l'hôte et une accélération constante dans la phase.
[Lynch et Park, rotation autour d'un axe](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-2-3-exponential-coordinates-of-rotation-part-2-of-2/),
[Lee et al., position et attitude](https://arxiv.org/abs/1003.2005),
[FCL, collision continue](https://github.com/flexible-collision-library/fcl),
[périmètre de test](../tools/test/DEVELOPMENT.md).

<a id="shared-cubic-interval-complement"></a>

## Mutualisation du complément temporel des bornes cubiques

La capture CPU sur 150 paires de parcours sol/volume a mesuré 450
échantillons dans WSL, avec GNU 13.3, `-O3 -g1 -fno-omit-frame-pointer`
et `perf record -e cpu-clock:u -F 199 --call-graph fp`. Le FlameGraph
agrège les périodes. `boundCubic` porte 28,2 % du poids exclusif et
`__nextafter` 18,9 % à travers les différents appels. Le SVG local
de 86 044 octets est conservé dans
`build/gradle/products/rgn-kernel/profile/corridor-reference.svg`.

Chaque borne réutilise le complément de son intervalle de temps
normalisé, calculé au premier mélange non constant. Pour B mélanges
non constants, les 2B arrondis de ce complément deviennent deux.
Les mélanges constants conservent leur sortie directe. Les produits,
sommes, translations et refus numériques conservent leurs opérations.
Le scratch reste O(1), sans allocation. Une réécriture de l'arrondi
au niveau des bits demanderait une preuve supplémentaire pour les
sous-normaux et les extrêmes. Cette optimisation garde les arrondis
existants et mutualise un résultat indépendant des points interpolés.
[Goldberg, arrondi flottant](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[Boost Interval, propriété d'inclusion](https://www.boost.org/doc/libs/latest/libs/numeric/interval/doc/interval.htm) ·
[C++ Core Guidelines, mesure des gains](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-performance).

Sur le même hôte Windows Release, 20 séries de chaque variante sont
alternées avec `rgn.navigation-contracts profile 25`. Les 40 séries
rendent les mêmes résultats et compteurs de navigation et de physique.
Le banc `resources` rend les mêmes 98 crédits et 10 allocations, ainsi
que les mêmes tailles de sortie. Neuf tests Release ciblés passent pour
les bornes physiques, les cas numériques et les régressions de
navigation avec et sans préférence. Sous Linux, le relink ciblé des
unités modifiées avec les bibliothèques configurées passe aussi les cinq
catégories de mouvement et de validation du corps.

| Latence par série | Avant | Après |
| --- | ---: | ---: |
| Médiane | 484,4 ms | 434,6 ms |
| p95 empirique | 597,7 ms | 488,0 ms |

La médiane baisse de 10,3 % sur ce banc end-to-end de référence. Les
deux variantes ont été relancées dans cette même série pour comparer
la charge de la machine.

<a id="direct-steering-avoidance"></a>

## Approche directe avec évitement — T24f

`SteeringComposition` accepte une stratégie linéaire à la place
de la stratégie radiale. L'hôte peut combiner SEEK avec la tangente
ou l'orientation dans le registre existant. Le profil peut activer
`steeringAvoidance` dans la configuration commune ou par profil.
Une surcharge de requête exige la permission correspondante.
L'activation requiert un instantané de voisinage à chaque préparation.

La phase locale et le suivi guidé partagent la prévalidation des
observations et des permis, les contraintes ORCA et le contrôle
continu de la trajectoire préparée. La phase locale projette une
seule fois sa vitesse préférée. Elle demande au monde hôte de
résoudre une extrémité avec cette vitesse, vérifie les limites, le
balayage du corps et les contacts, puis la séparation continue.
Un acteur indépendant est couvert par sa borne de déplacement.
La préférence brute reste distincte de la vitesse projetée admise.
Le contrôle continu peut refuser une vitesse issue de la projection.
Une somme de forces ne donnerait pas cette preuve. Un guide fictif
introduirait des contraintes de trajectoire étrangères à l'approche
locale. La phase est soumise aux capacités de locomotion de l'hôte.
[Reynolds, steering](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[LaValle, validation du mouvement](https://lavalle.pl/planning/ch5.pdf)

Le corps doit rester dans l'enveloppe sphérique déclarée sur toute
la phase. Le rayon de recherche couvre les acteurs atteignables et
la population fournit une borne de vitesse au moins égale à la
vitesse de croisière configurée. Le calcul réserve O(K) scratch pour
K voisins autorisés et projette en O(K³) au pire, hors requête du
voisinage et vérification de trajectoire. Le scratch de résolution
est libéré avant la préparation physique. Le même budget de travail
couvre les deux étapes. Le candidat et la version d'observation
restent liés jusqu'au premier ordre. Avec un engagement de voisin,
l'exécution transporte la révision du permis jusqu'au reçu de fin.
L'hôte enregistre le permis avant le premier effet et maintient
la protection physique jusqu'à sa clôture.

La preuve porte sur une phase et ses hypothèses de couverture.
Une nouvelle phase requiert une observation fraîche. En l'absence
d'un [plan de locomotion](#planar-avoidance), la projection peut
proposer une direction incompatible avec un support, auquel cas
la locomotion refuse la phase.

Les 80 tests ciblés passent sur Windows et Linux. Les cinq catégories
du lot et la régression de la composition linéaire passent aussi sous
ASan/UBSan. Le formatage et le nommage des 16 fichiers C++ modifiés
sont vérifiés. Le sol conserve son support. Le volume ajoute une
composante verticale. Dans les deux cas, la vitesse préférée de 8
unités de scène/s devient 2,167474 unités de scène/s. En 0,5 s,
le corps avance de 0,541868 unité de scène et garde un écart final
de 1,958132 unité de scène avec un acteur indépendant qui s'en
approche à la vitesse maximale déclarée. Le corpus couvre aussi le
refus du balayage lorsque la marge de suivi empêche de démontrer
la séparation, les quotas, l'observation périmée et la clôture
d'un permis dont l'engagement est confirmé par un reçu.

<a id="planar-avoidance"></a>

## Évitement dans le plan de locomotion — T24g

`AvoidancePhaseInput::velocityPlane` décrit une capacité
terminale dans le repère de la population à l'instant où la
version du corps est observée. L'hôte donne la normale,
le décalage affine et la tolérance du résidu dans les mêmes
unités de coefficients. Il peut exprimer une vitesse normale
non nulle. La préparation refuse une normale dégénérée ou
des valeurs non finies. Elle vérifie aussi la correspondance
exacte avec l'observation et le repère déjà requise par le
voisinage.

Le projecteur réutilise son solveur de disque pour intersecter
le plan affine avec la boule de vitesse. Les demi-espaces
restent les mêmes. Sur le disque, une contrainte parallèle
est constante et peut exclure tout candidat. Une fois la
vitesse reconstruite, les intervalles certifient les demi-espaces
monde originaux, la vitesse maximale et le résidu du plan.
La phase revérifie ce résidu sur l'extrémité résolue par l'hôte,
avec sa tolérance propre. Le corps, ses contacts et la
séparation continue restent vérifiés.
[Van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Boyd et Vandenberghe, contraintes convexes](https://web.stanford.edu/~boyd/cvxbook/) ·
[LaValle, modèles différentiels](https://lavalle.pl/planning/ch13.pdf)

Pour N contraintes, le solveur de disque effectue O(N²) opérations
au pire avec O(1) espace local, hors stockage des contraintes,
requêtes de voisinage et physique. Le projecteur spatial conserve
son coût O(N³). Deux inégalités opposées auraient conservé le
coût spatial et utilisé deux emplacements supplémentaires.
Supprimer la composante normale après une projection spatiale
peut violer une inégalité initiale. Le corpus comporte un témoin
de ce cas, un plan incliné et translaté, une contrainte
parallèle satisfaite ou incompatible et une intersection vide.

Les 81 tests ciblés passent sous Windows et Linux, dont cinq
nouveaux cas également exécutés sous ASan/UBSan. Le formatage
et le nommage des 11 fichiers C++ modifiés sont vérifiés.
Avec un acteur indépendant surélevé, l'hôte au sol refuse le
candidat spatial pour perte de support. Avec le même instantané
et le plan déclaré, le corps avance de 0,586930 unité de scène
en 0,5 s avec une vitesse finale de 2,347720 unités de scène/s.
Le suivi orienté exécute aussi ses phases avec le plan déclaré.
Un décalage de vitesse de l'hôte inférieur à la tolérance générale
de résolution reste refusé s'il sort du plan déclaré.

La preuve numérique peut refuser une limite arrondie,
notamment avec un résidu nul et des coefficients obliques.
Le plan contraint la vitesse terminale. Les limites de variation
de vitesse et les changements de support restent contrôlés par
les étapes de préparation et l'hôte. La
[sélection avec limite d'accélération](#reachable-avoidance)
ajoute la borne de variation terminale à ce même projecteur.

<a id="reachable-avoidance"></a>

## Évitement sous limite d'accélération — T24h

La phase locale et le suivi guidé qui sélectionne une vitesse
utilisent la même enveloppe de variation. Le centre est la
vitesse observée. Le rayon est l'accélération linéaire du
profil effectif multipliée par la durée de la phase. La
sélection conserve la boule de vitesse d'évitement, le plan
hôte éventuel et tous les demi-espaces de voisinage. Une
phase guidée à extrémité fixe garde les limites de son
modèle de mouvement. L'accélération angulaire relève
du steering orienté et du contrôle de locomotion existants.

Le projecteur réutilise la réduction incrémentale de dimension.
La projection de départ est calculée sur l'intersection de
deux boules ou de leurs sections. Si aucune projection
individuelle n'appartient aux deux ensembles, le calcul
utilise l'intersection de leurs frontières. Sur une droite,
il intersecte les deux intervalles avant les contraintes
linéaires précédentes. Ces opérations ajoutent un coût
constant par étape. Pour N contraintes, le coût reste
O(N³) au pire en volume ou O(N²) sur le plan hôte, avec
O(1) espace local et sans allocation dans le projecteur.
Le voisinage, le stockage des contraintes et la validation
physique restent comptés séparément. Rabattre la vitesse
après projection pourrait violer une contrainte de voisinage.
Une grille pourrait manquer une intersection étroite.
[Fox, Burgard et Thrun, fenêtre atteignable](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Boyd et Vandenberghe, contraintes convexes](https://web.stanford.edu/~boyd/cvxbook/)

La certification compare les bornes de la variation en
coordonnées monde et réutilise la tolérance de vitesse
de la préparation. Un rayon nul exige exactement la
vitesse observée. L'extrémité que l'hôte résout est
revérifiée avec la même limite. Les tolérances d'évitement
et du plan gardent leur contrôle propre. Un corps déjà
en survitesse doit pouvoir revenir dans la borne de
vitesse terminale pendant la phase. Une intersection
vide ou un résultat numérique impossible à certifier
refuse la phase sous le même budget.

Les 86 tests ciblés passent sur Windows et Linux. Les cinq
nouveaux cas passent aussi sous ASan/UBSan. Le formatage et
le nommage des dix fichiers C++ modifiés sont vérifiés.
Les essais au sol et en volume partent d'une vitesse de
3 unités de scène/s face à un acteur indépendant. Pour
une phase de 0,5 s, l'ancienne projection aurait demandé
une variation de 1,275588 unité de scène/s. La sélection
admise respecte le maximum de 1 unité de scène/s et le
corps parcourt latéralement 0,124897 unité de scène. Le
corpus couvre aussi les deux frontières actives, le retour
depuis une survitesse quand il est atteignable, l'intersection
vide, le budget et le refus d'une correction hôte à rayon nul.

Cette enveloppe porte sur la vitesse terminale. Le
modèle hôte et le balayage continu restent responsables
des forces, des contacts, des trajectoires et du
voisinage. La borne ne prouve pas qu'une phase est
réalisable ni que l'agent pourra poursuivre au-delà de
l'horizon admis.

<a id="local-steering-continuation"></a>

## Enchaînement local sous une même autorité — T24i

Le builder utilise la même préparation pour une phase locale
isolée et une transition. Une phase peut retenir le corps
à son extrémité si l'hôte fournit un permis de frontière.
`SteeringMovementWorld::validateSteeringBoundary` vérifie
le permis, le candidat exact et le repli physique borné.
Le contrôle de voisinage de la phase couvre sa trajectoire.
L'hôte vérifie séparément le repli et le maintient jusqu'à
la prochaine phase ou au règlement de l'interruption.
Sans autorisation hôte, le builder refuse la rétention.

Le reçu de la dernière avance confirme la frontière. Son
observation exacte, avec état, support, instant, version et
propriétaire, sert à préparer la transition. Celle-ci utilise
la configuration effective et le budget cumulé de l'exécution.
Un nouveau permis ne peut pas recycler la même révision.
Le voisinage et le permis de coordination sont réévalués
depuis les entrées de cette phase. Le permis de coordination
qui arrive à son terme est clôturé même si l'autorité locale
continue. Une nouvelle phase sans permis de frontière
rend le corps après son dernier reçu.

Une transition garde une seule commande en attente sous le
même identifiant d'exécution. Le travail de préparation et le
stockage du modèle sont ceux de la phase locale. Le noyau
garde O(1) métadonnées et au plus un candidat en attente,
hors modèle et coûts de l'hôte. Les cibles et snapshots restent
empruntés pendant la préparation. Le temps écoulé global
et le temps local sont distingués.

Une observation périmée, un refus de préparation ou un budget
épuisé à la frontière laisse l'autorité en place et ouvre
l'interruption. Le reçu inconnu bloque toute nouvelle commande
jusqu'au règlement de la commande en cours. Le destinataire
revalide le permis dans la transaction physique. Si la transition
est refusée, le repli sortant reste sous protection. Un hôte
doit respecter sa propre échéance et appliquer le repli en
cas d'absence de commande. Le reçu physique confirme
l'interruption. Relâcher le corps puis le reprendre
créerait une frontière d'autorité. Un guide fictif ajouterait
des contraintes de points et une seconde description du mouvement.
[Fox, Burgard et Thrun, horizon et arrêt](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Mayne et al., réobservation et faisabilité](https://experts.illinois.edu/en/publications/constrained-model-predictive-control-stability-and-optimality/) ·
[LaValle, planification sous contraintes](https://lavalle.pl/planning/ch14.pdf)

Les 83 tests ciblés passent sous Windows et Linux, dont les
cinq nouveaux cas aussi exécutés sous ASan/UBSan. Le formatage
et le nommage des sept fichiers C++ modifiés sont vérifiés. Au sol et en
volume, les deux phases durent ensemble 1 s et la seconde
ajoute 1,230824 unité de scène de déplacement latéral.
Le corpus vérifie le refus d'un snapshot ancien ou manquant,
l'observation du corps incohérente, le budget épuisé, le permis
révoqué avant effet et le règlement d'un reçu inconnu. L'hôte
d'essai matérialise le repli par un freinage de 0,5 s qui
avance réellement le corps avant de confirmer l'arrêt. Il
vérifie aussi la clôture du permis de voisinage à la frontière
où le corps conserve son propriétaire. L'intégration avec
l'hôte de forces de Studio reste à qualifier.

<a id="steering-plane"></a>

## Régulation de distance à un plan hôte — T24l

`rgn.maintain-plane` occupe l'axe normal du registre de steering.
`SteeringPlaneTarget` donne un point du plan, une normale, une
distance signée et l'epoch exact dans le repère du corps. Une normale
unitaire est dérivée avant le calcul. L'altitude et la profondeur
emploient le même calcul avec leurs propres repères et conventions
de signe. Le temps de réponse appartient aux paramètres de steering
résolus par profil.

La vitesse normale demandée vaut
`(distanceVoulue - dot(position - origine, normale)) / tempsDeRéponse`.
La composition prend la composante tangentielle de la préférence
linéaire/radiale et tangentielle, ou celle de la vitesse observée si
le mode normal est seul. Elle la combine à la correction normale,
puis applique les limites vectorielles usuelles. Au point de
consigne, la correction vise une vitesse normale nulle. L'orientation
reste indépendante. Un SEEK vers un point attirerait aussi le long
du plan. Un terme normal ajouté sans projection pourrait contredire
le contrôle de translation.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, boucle position et vitesse bornée](https://docs.px4.io/main/en/flight_stack/controller_diagrams#multicopter-position-controller) ·
[LaValle, contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

Pour un pas h et un temps de réponse T, la dynamique non saturée
avec une rampe linéaire de vitesse a pour trace 1 − h/(2T) et
déterminant h/(2T). Le test T > h/2 écarte les pas incompatibles
avec ce modèle. La primitive coûte O(1) en calcul et en mémoire
locale, sans allocation ni historique. Le registre facture la
validation, le calcul et la régulation. Les coûts de recherche de
stratégie, de composition avec d'autres axes et du monde physique
s'ajoutent.

Le plan est fixe pendant une évaluation et doit être réobservé
à chaque nouvel epoch. La préférence reste soumise aux capacités
de l'hôte, au balayage du corps, à la saturation et à l'évitement
éventuel. Une altitude minimale garantie demande un contrôle
continu à l'admission. Le suivi d'une surface courbe ou mobile
reste à qualifier.

Le banc analytique intègre quatre parcours, dans les deux sens
en Ground et Volume. Après trois phases de 0,5 s, l'erreur passe
de 1 à 0,046875 unité, avec 1,25 unité parcourue tangentiellement.
Le support est conservé au sol. L'hôte refuse la correction
verticale incompatible avec ce support avant toute commande.
Les essais couvrent aussi le plan oblique, l'inversion du signe,
la consigne atteinte, les quatre axes, les profils, les epochs
et les quotas.

Les 70 tests ciblés du noyau et quatre régressions CPU Studio
passent sur chaque OS. Les cinq nouvelles catégories passent
sous ASan/UBSan Linux. Le format est vérifié. Le contrôle ciblé
du nommage couvre les six fichiers C++ modifiés et leurs
inclusions, soit 37 fichiers sur 254. Les 217 autres fichiers
sont hors de ce contrôle. [Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="direct-steering-setpoints"></a>

## Consignes de direction et de vitesse — T24m

`SteeringDriveRequest` porte une clé et une consigne typée. La
direction reçoit un vecteur et un module explicite en unités
hôte. `rgn.move-direction` normalise le vecteur quand le module
est positif. `rgn.move-velocity` prend directement les trois
composantes. Les deux formes ont une base nulle à vitesse nulle.
Employée seule, cette base demande le repos avec l'accélération
disponible. Le profil continue de borner la vitesse et la
variation de vitesse de la composition entière.

Le corps et la consigne utilisent le même repère et le même
epoch. L'hôte réalise toute transformation et fournit une
consigne à chaque évaluation. Le registre réserve une entrée
typée à ces stratégies. Elles partagent la place de la base
linéaire ou radiale dans la composition, avec orientation,
correction normale et terme tangentiel indépendants.
Une cible spatiale intermédiaire ferait dépendre le calcul de
la position et de la distance. Un tiers fictif détournerait la
sémantique de MATCH_VELOCITY. Le builder contrôle la trajectoire
du corps et l'évitement peut modifier la préférence.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, consignes de vitesse et repères](https://docs.px4.io/main/en/flight_modes/offboard) ·
[RVO2, préférence de vitesse et résolution](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/using.html)

Les deux calculs utilisent O(1) temps et mémoire locale,
sans allocation ni historique. Le registre facture trois
crédits pour la consigne seule, avec le calcul et la régulation.
Les recherches de stratégies, les autres axes et la préparation
physique ont leurs coûts propres. Une consigne vaut pour
l'évaluation courante. La poursuite d'un mouvement utilise des
observations et des commandes successives.

Sur l'hôte analytique, la consigne de direction avance le
corps pendant 0,5 s en Ground et Volume. La consigne nulle
déclenche ensuite 0,5 s de freinage avec déplacement mesuré.
Le corps est observé au repos, avec son contrôle libéré.
L'hôte Ground refuse une consigne verticale incompatible avec
le support avant commande. Face au voisin indépendant du banc,
l'évitement ramène la vitesse demandée de 8 à 2,167474 unités
par unité de temps dans les deux domaines. Le reçu confirme
la vitesse résolue et un déplacement de 0,541868 unité.

Les 75 tests ciblés du noyau et quatre régressions CPU Studio
passent sur Windows et Linux. Les cinq nouvelles catégories
passent aussi sous ASan/UBSan Linux. Le formatage et le nommage
des sept fichiers C++ modifiés sont vérifiés. Le contrôle de
nommage couvre 38 fichiers sur 256 via les unités ciblées.
Les 218 autres sont hors de ce contrôle.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="steering-acceleration"></a>

## Consignes d'accélération — T24n

`rgn.accelerate` prend une direction et un module non négatif.
`rgn.match-acceleration` prend un vecteur signé. Le module et
les composantes sont en longueur par temps carré. Les deux
modes utilisent le repère et l'epoch exacts de la consigne directe.
À module positif, la direction est normalisée. Une direction
nulle à module positif est refusée.

La base de translation est `v_observée + a × h`, où h est
l'intervalle d'évaluation. Une accélération nulle prend la
vitesse observée pour base. L'axe normal et le terme tangentiel
peuvent modifier cette base. Le registre borne ensuite la
vitesse et sa variation, et l'évitement peut déplacer la
préférence dans l'ensemble des vitesses admises. Une force
imposerait une masse et un modèle de contact. Une impulsion
perdrait la durée du mouvement. La trajectoire physique est
résolue, balayée et exécutée par le builder et l'hôte existants.
[Reynolds, locomotion et limites physiques](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, consignes d'accélération](https://docs.px4.io/main/en/flight_modes/offboard) ·
[LaValle, intégration de l'état](https://lavalle.pl/planning/ch14.pdf)

Le calcul partagé intègre trois composantes en O(1) temps et
mémoire locale, sans allocation ni historique. La FMA spécifie
un arrondi pour le produit ajouté. Le runtime MinGW testé rend
l'infini pour `fma(DBL_MAX, 2, -DBL_MAX)`. En cas de résultat
non fini et de signes opposés, un calcul à demi-échelle récupère
la somme dans sa plage. Ce chemin borne le calcul à six FMA
pour les trois composantes. Une vitesse intégrée hors plage est
refusée. Le mode seul utilise trois crédits du registre. Les
autres axes, l'évitement et la préparation physique ont leurs
coûts propres.
[WG14 N1570, §7.12.13.1](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) ·
[MinGW-w64, FMA x86](https://github.com/mingw-w64/mingw-w64/blob/master/mingw-w64-crt/math/fma.c) ·
[GNU libc, FMA logicielle](https://github.com/bminor/glibc/blob/master/sysdeps/ieee754/dbl-64/s_fma.c)

La consigne vaut pour un intervalle. La trajectoire validée
détermine l'accélération instantanée. Le maintien de vitesse
observé avec une consigne nulle suppose que le corps sait
produire ce mouvement sous ses contraintes.

Le banc analytique part à la vitesse `(1, 0, 0)`. Après
0,5 s, il observe `(2, 0, 0)` sur support et
`(2, 0.5, -0.5)` en volume. Une seconde phase à accélération
nulle poursuit à cette vitesse pendant 0,5 s. Le support
est conservé au sol. Une consigne verticale incompatible
avec ce support est refusée avant commande. Dans les deux
domaines, l'évitement du voisin réduit la vitesse intégrée
demandée de 8 à 2,167474 et le reçu confirme la vitesse résolue.

Les 80 tests ciblés du noyau et quatre régressions CPU Studio
passent sur Windows et Linux. Les cinq nouvelles catégories
passent aussi sous ASan/UBSan Linux. Le format et le nommage
des huit fichiers C++ modifiés sont vérifiés. Le contrôle
de nommage couvre 39 fichiers sur 259 via les unités ciblées.
Les 220 autres sont hors de ce contrôle.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="steering-brake"></a>

## Freinage à décélération explicite — T24o

`rgn.brake` reçoit un `SteeringBrakeTarget` dans
`SteeringDriveRequest`. La décélération est finie, non
négative et exprimée en longueur par temps carré. La
consigne utilise l'epoch exact du corps. Le mode multiplie
la vitesse observée par le rapport entre la norme souhaitée
`max(0, |v| - décélération × intervalle)` et la norme observée.
Au repos, la base reste nulle. Le mode préserve le sens du
mouvement jusqu'au repos. Une décélération nulle
prend la vitesse observée comme base. STOP prend zéro dès
le calcul de préférence, puis passe par la même régulation.

Le mode occupe la base de translation du registre. Les
autres axes peuvent la modifier, puis les limites du profil
bornent la composition entière. Un plafond de vitesse peut
demander une réduction plus forte. L'évitement et l'hôte
vérifient la trajectoire proposée. Une intégration sans
plancher pourrait inverser la vitesse. Un amortissement
supposerait une dynamique hôte. Le freinage d'urgence
s'appuie sur sa propre preuve et sur l'autorité engagée.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[Fox, Burgard et Thrun, arrêt admissible](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Box2D, amortissement du corps](https://box2d.org/documentation/md_simulation.html)

Le calcul emploie une norme et une réduction scalaire en
O(1) temps et mémoire locale, sans allocation. Une réduction
qui dépasse la plage vers −∞ se sature aussi à zéro. Le mode
seul utilise trois crédits du registre. Les autres axes et
les contrôles physiques ont leurs coûts propres.

Le mode fixe une préférence de vitesse terminale. Le modèle
physique détermine l'instant et la distance d'arrêt, qui
se vérifient sur la trajectoire et les reçus.

Sur le banc analytique, le corps passe de 2 à 1 unité par
unité de temps pendant la première phase de 0,5 s. Il
atteint le repos à 1 s après une unité de déplacement,
sur support comme en volume. Les reçus libèrent l'autorité.
Le balayage refuse un mur dans la distance de freinage.
Une observation de voisin manquante refuse avant résolution.
Dans un second cas, l'évitement projette la vitesse terminale,
puis le contrôle continu refuse la couverture de la trajectoire.
Les deux refus de trajectoire laissent la pose et l'autorité intactes.

Les 85 tests ciblés du noyau et quatre régressions CPU Studio
passent sur Windows et Linux. Les cinq nouvelles catégories
passent sous ASan/UBSan Linux. Le formatage et le nommage des
six fichiers C++ modifiés sont vérifiés. Le contrôle de nommage
couvre 37 fichiers sur 260. Les 223 autres sont hors de ce
contrôle ciblé. [Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="steering-coast"></a>

## Dérive passive déclarée par l'hôte — T24p

`rgn.coast` sélectionne une translation passive via
`SteeringCoastTarget` et l'epoch exact de `SteeringDriveRequest`.
Le registre renvoie un choix passif. Un terme linéaire,
radial, tangentiel ou normal actif est incompatible avec
ce choix. Une consigne angulaire indépendante reste possible.
Le cap de translation est la direction de la vitesse.

T175 P03. Le registre porte le caractère intrinsèquement passif de
COAST. Le builder et l'évaluation directe réutilisent la même règle
de rôle. Un cumul avec une tangente, une correction de plan ou une
vitesse normale est refusé avant publication de la recette ou appel
aux validateurs de stratégies. Le contrôle du résultat calculé reste
actif pour les extensions qui choisissent leur mode à chaque requête.
La recherche de la clé et le contrôle de rôle partagent une seule
consultation du registre par axe, en O(K log R) pour K caractères et
R stratégies, avec O(1) mémoire locale. Les coûts de l'actionneur et
du balayage dépendent de l'hôte.
[Reynolds, rôles de steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/),
[ROS 2 Control, interfaces d'actionneur](https://control.ros.org/rolling/doc/ros2_control/hardware_interface/doc/hardware_interface_types_userdoc.html),
[Lynch et Park, dynamique sous actionnement nul](https://modernrobotics.northwestern.edu/nu-gm-book-resource/8-5-forward-dynamics-of-open-chains/).

Les cinq contrats de recette, les cinq contrats d'axes et les quatre
contrats d'admission passent sur Windows et Linux x64. Une correction
instrumentée en tangente reste inutilisée après le refus de COAST.
Une extension qui retourne une vitesse active accepte la correction.
Lorsqu'elle retourne une sortie passive, la validation déjà exécutée
est suivie du refus avant le calcul de la correction. Le banc physique
garde la vitesse terminale observée de 1 sous un plafond de 1,25 et
refuse avant acquisition sous 0,75. Le banc Ground exerce aussi la
perte de capacité avant commande et le refus de couverture du voisinage.
[Périmètre des tests](../tools/test/DEVELOPMENT.md).

Le modèle retenu par le profil déclare que tous ses programmes
réalisent leur translation passivement. L'hôte résout
l'endpoint avec `resolveCoasting`, puis `validateCoasting`
atteste la dynamique passive, le cap, les contacts et le
balayage sur la trajectoire entière. Les capacités sont
optionnelles et leurs implémentations de base refusent.
La préparation refuse les impulsions aux extrémités et
contrôle la vitesse finale, sa direction et la variation
autorisée par le profil. La commande transporte le modèle
retenu vers le destinataire. Celui-ci doit respecter cette
dynamique ou refuser avant effet.

Avec l'évitement configuré, la phase exige la population et
les permis usuels. Elle vérifie la trajectoire passive
entière et garde la vitesse que l'hôte a prédite. Un vecteur
actif vers la vitesse courante pourrait demander une
compensation. Une coupure de commande hors du propriétaire
perdrait le suivi des reçus et le repli à une frontière.
[MuJoCo, forces passives et actuation](https://mujoco.readthedocs.io/en/stable/computation/index.html#passive-forces) ·
[Box2D, amortissement et contacts](https://box2d.org/documentation/md_simulation.html) ·
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/)

Le choix seul consomme deux crédits et aucune allocation
temporaire. Le contrôle de l'endpoint coûte O(1) calcul et
mémoire locale. Les coûts de résolution, de balayage,
d'évitement et de validation physique restent imputés à
la préparation existante. L'intégrateur de forces Studio
reste limité aux modèles actifs. Le banc analytique fournit
le premier hôte passif de test.

Dans ce banc, l'amortissement déclaré par l'hôte fait
passer la norme de vitesse de 2 à 1 en 0,5 s. Les deux
pas observés parcourent ensemble 0,721348 unité, sur
support et en volume, avec une orientation indépendante
dans le second cas. Les vérifications distinguent le
choix du registre, la réalisation, les refus de capacité
ou de dynamique et la couverture d'évitement. Un voisin
proche entraîne un refus avant effet, tandis que la
trajectoire reste passive en présence d'un voisin éloigné.

Les 89 tests ciblés du noyau, les neuf régressions Studio et
les cinq tests de recherche avec corps composés passent sur
Windows et Linux. Les quatre cas COAST passent aussi sous
ASan/UBSan. Le formatage passe et l'audit de nommage ne
signale aucun diagnostic dans les six unités de compilation
contrôlées, avec leurs en-têtes. Voir la
[portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="steering-terminal-speed-limit"></a>

## Plafond de vitesse terminale — T24q

`SteeringComposition::terminalSpeedLimit` resserre une demande de
translation. La borne effective est le minimum du plafond contextuel et
du réglage de profil. La composition garde l'orientation indépendante
et la préférence respecte la variation de vitesse disponible. Depuis
une observation en survitesse, cette préférence peut rester au-dessus
du plafond.

La préparation exige une vitesse terminale dans la borne. Une consigne
active utilise l'intersection de la boule de vitesse et de la boule de
variation. L'évitement ajoute ses demi-espaces et, si demandé, son plan
de vitesse. Avec une translation passive, l'hôte garde sa dynamique et
la préparation vérifie directement sa prédiction. Une préférence seule
pourrait être modifiée par la projection ou l'hôte. Appliquer le plafond
à chaque instant empêcherait de commencer une phase de ralentissement
depuis une survitesse. Les limites physiques du profil, du modèle et du
monde continuent de couvrir la trajectoire entière.
[Reynolds, véhicule simple](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, boucle de position](https://docs.px4.io/main/en/flight_stack/controller_diagrams#multicopter-position-controller) ·
[Fox, Burgard et Thrun, vitesses atteignables](https://www.cs.cmu.edu/~dfox/abstracts/colli-ieee.abstract.html)

Le contrôle terminal est strict sur l'état préparé. Le zéro demande
un vecteur nul. Un vecteur à une composante se compare exactement.
Les autres passent par une borne extérieure de la norme au carré.
En l'absence d'évitement, la préférence certifiée passe directement.
Si elle doit être projetée, la marge numérique configurée, lorsqu'elle
est plus petite que le plafond, est réservée à l'intérieur de ce plafond.
Les frontières arrondies qui restent incertaines peuvent être refusées.
Le reçu garde les tolérances ordinaires d'observation. Cette API vise
les phases locales de steering et contrôle leur vitesse terminale.

Le plafond ajoute un crédit à la composition. La vérification et
la projection sans voisins coûtent O(1) en travail, mémoire locale
et stockage supplémentaire, avec la dimension de vitesse fixée à
trois. Les crédits de l'évitement, du modèle et du balayage restent
comptés séparément.

Le banc actif observe une baisse de 4 à 2 unités/s en 0,5 s
sur support et en volume, avec un déplacement de 1,5 unité.
En virage, la préférence régulée dépasse encore 5 unités/s.
La phase réalisée approche la jonction des deux boules en
`(4, 3, 0)` et reste dans le plafond. La dérive passive
atteint 1 unité/s et refuse une borne de 0,75. L'évitement
garde le plafond en plan et en espace, et refuse un plan qui
exige le double de la vitesse autorisée. Le test de refus
couvre aussi un écart de résolution inférieur à la tolérance
d'observation et la demande d'un arrêt au plafond zéro.

Les 94 tests ciblés du noyau et les neuf régressions CPU
Studio passent sur Windows et Linux. Les cinq catégories
du plafond passent aussi sous ASan/UBSan. Le formatage
et le nommage des neuf fichiers C++ touchés sont vérifiés.
Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="vertical-steering"></a>

## Montée, descente, altitude et profondeur — T24r

L'hôte fournit la verticale et le datum dans le repère du corps.
Le registre normalise l'axe et vérifie l'epoch exact. La référence
spatiale est fixe pendant la phase évaluée et se renouvelle entre
les phases. Les consignes utilisent les unités du monde.

| Intention | Composition |
| --- | --- |
| ASCEND | `normalVelocity` sur l'axe vers le haut, avec vitesse positive. |
| DESCEND | `normalVelocity` sur le même axe, avec vitesse négative. Pour diminuer une profondeur mesurée vers le bas, la vitesse sur l'axe de profondeur est négative. |
| MAINTAIN_ALTITUDE | `rgn.maintain-plane` avec le datum, la normale vers le haut et l'altitude signée. |
| MAINTAIN_DEPTH | `rgn.maintain-plane` avec le datum, la normale vers le bas et la profondeur signée. |

`SteeringNormalVelocityTarget` fournit la composante normale
directement. Une valeur nulle demande de réduire cette composante
vers zéro. Le plan et la vitesse directe partagent un seul axe,
exclusif avec la translation passive. La composition garde la
projection tangentielle de la préférence ou de la vitesse observée
si l'axe normal est seul. Le cap angulaire reste indépendant.
La régulation commune peut modifier les composantes sous les bornes
de vitesse et d'accélération. Si un plafond terminal est demandé,
l'admission vérifie l'état proposé dans la borne avant publication.

Une vitesse de translation entière remplacerait aussi le tangent.
Une distance fictive ferait dépendre la vitesse demandée du temps
de réponse du maintien. Les conventions de repère et la distinction
entre commande de vitesse, maintien d'un niveau et réalisation
physique motivent les deux formes de consigne. L'hôte garde la
validation des contacts, des capacités et du corps.
[ROS REP 103, conventions de repère](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst) ·
[PX4, mode altitude](https://docs.px4.io/main/en/flight_modes_mc/altitude) ·
[ArduSub, modes de profondeur](https://ardupilot.org/sub/docs/modes.html)

Le taux direct seul prend deux crédits pour la validation et
la régulation. La composition emploie O(1) calcul et mémoire
locale en dimension trois, sans allocation ni état retenu.
Le coût des autres stratégies et des contrôles hôtes reste séparé.
Les recettes qualifient un datum fourni et un axe arbitraire dans
un repère courant. Les changements continus d'un datum mobile,
le suivi de terrain et les capacités de vol ou de nage dépendent
de leurs contrats hôtes.

Le banc Volume exécute la montée et la descente autour d'une
verticale +Y puis −Z, avec rotation et plafond terminal de
2,5 unités/s. Pour le maintien d'un niveau à 2 unités du datum,
une dérive initiale de 0,5 unité/s fait passer la coordonnée
signée à 2,125, puis à 2,09375 et 2,0390625 après trois phases
de 0,5 s. Le déplacement tangent atteint 1,25 unité. Une
observation périmée est écartée avant la résolution. L'hôte
refuse un départ hors support ou une capacité indisponible
avant qu'une commande puisse être publiée.

Les 99 tests ciblés du noyau et les neuf régressions CPU
Studio passent sur Windows et Linux. Les cinq nouvelles
catégories passent sous ASan/UBSan. Le formatage et le
nommage des quatre fichiers C++ touchés sont vérifiés.
Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="anchor-boundary"></a>

## Préférence radiale et limite autour d'une ancre — T24t

HOLD_RADIUS utilise `rgn.maintain-band` avec une borne basse
nulle et le rayon comme borne haute. Un agent situé hors de la
bande peut préparer une phase qui réduit l'écart tout en restant
hors rayon. LEASH borne la position de référence d'une phase
admise et de son repli. Une position initiale prouvée hors de
la sphère refuse la phase. Le contrôle des contacts et du corps
complet reste celui du monde.

L'hôte installe un `MovementAnchorBoundary` sous la révision
du monde, dans les mêmes coordonnées que la trajectoire. Il
applique `checkAnchorBoundary` aux trajectoires prévues,
réalisées et de repli. Studio stocke la limite dans `SceneWorld`
et l'applique au point de validation partagé de son hôte de
forces. La source du monde reste liée à la limite pendant
l'exécution et une révision différente rend la limite périmée.
Le freinage, le maintien et le reçu restent sous l'autorité
existante.

Une borne supérieure du carré de la distance pour toute la
boîte suffit à certifier un intervalle. Un échantillon prouvé
hors rayon refuse la phase. Quand la boîte est inconclusive,
le contrôle subdivise en profondeur sous quotas. Une preuve
incomplète refuse la couverture. Les arrondis aux frontières
peuvent empêcher une certification. Le rayon zéro exige une
position et une enveloppe constantes au centre.

Le contrôle aux seules extrémités peut manquer une sortie.
La correction radiale ou une projection de vitesse peut guider
la phase, et sa trajectoire reste à vérifier. Les sources
motivent une preuve continue sous les contraintes du modèle.
[LaValle, validation de segments](https://lavalle.pl/planning/node217.html) ·
[MoveIt, contraintes de chemin](https://github.com/moveit/moveit_msgs/blob/ros2/msg/MotionPlanRequest.msg) ·
[Ames et al., invariance sous contrôle](https://arxiv.org/abs/1609.06408)

En 3D, chaque boîte demande O(1) calcul local. Avec une
profondeur D, le contrôle effectue au plus O(2^D) requêtes
avec O(D) mémoire temporaire. Une boîte initiale concluante
ne demande aucune allocation. Le travail des rappels et des
autres contrôles physiques est compté séparément. L'hôte
fournit le rayon, la profondeur et les ressources.

Le test continu refuse une excursion de 1 unité entre deux
extrémités à l'ancre pour un rayon de 0,75. Il certifie une
courbe valide après subdivision et vérifie les refus de
profondeur, de crédits et de mémoire. Dans Studio, la phase
nominale atteint environ 0,375 unité. Le freinage se termine
à environ 0,65625 unité et 0,875 s, sur support et en volume.
Un rayon de 0,5 refuse cette même phase avant le premier
effet à cause du repli. Une force modifiée après préparation
est contrôlée à la réception de la commande. Le point observé
et l'horloge sont conservés si la trajectoire réalisée sort
de la limite. HOLD_RADIUS effectue sa correction depuis
l'extérieur de la bande dans les deux domaines.

Les 23 tests ciblés passent sur Windows et Linux. Les
quatre catégories passent aussi avec le banc et le modèle
Studio instrumentés sous ASan/UBSan, liés au noyau normal.
Formatage et nommage vérifiés sur les quatre fichiers C++
touchés. Voir la [portée de développement](../tools/test/DEVELOPMENT.md).

<a id="steering-region-target"></a>

## Choix d'une cible dans une région — T24u

L'hôte évalue l'appartenance de la position de référence
du corps et fournit les points qu'il juge acceptables.
`SteeringRegionObservation` emprunte ces points et porte la
position interrogée, l'epoch et la révision de la région. Le
résolveur exige la position et l'epoch courants. L'hôte choisit
la révision courante de la région avant d'appeler le résolveur.
Une région peut avoir plusieurs composantes disjointes.

`resolveSteeringRegion` renvoie la position observée si elle
convient déjà. Sinon il choisit le point dont la distance
euclidienne calculée est la plus petite. En cas d'égalité,
il compare les coordonnées monde dans l'ordre X, Y, Z.
Le résultat possède une observation ponctuelle à vitesse nulle,
valide à l'instant demandé et portant la révision de la région.
Le corps au repos peut rester sur place avec SEEK ou ARRIVE.
Un corps déjà en mouvement reste soumis aux limites de freinage.

Le consommateur utilise `result.target->view()` pendant
la composition et conserve le résultat pendant cet appel.
Le monde prépare ensuite le mouvement, vérifie le balayage
et publie les reçus habituels. Un point géométriquement
proche peut avoir une approche bloquée. Le refus appartient
à la phase essayée et l'hôte décide d'une nouvelle demande.
Une cible fixe imposerait de départager les points en amont.
Une projection sur une géométrie particulière mêlerait
la représentation de la région et la validation physique.
[LaValle, formulation du problème](https://lavalle.pl/planning/node37.html) ·
[OMPL, Representing Goals](https://ompl.kavrakilab.org/core/goalRepresentation.html) ·
[MoveIt, MotionPlanRequest](https://github.com/moveit/moveit_msgs/blob/ros2/msg/MotionPlanRequest.msg)

Pour N candidats, la sélection utilise O(N) calcul, un
crédit initial puis un par point. La mémoire temporaire est
O(1) et le résultat retient seulement le point choisi et ses
métadonnées. Une position déjà admise prend un crédit.
Une liste vide hors région, un point invalide, une distance
non représentable ou un quota épuisé refusent la sélection
entière. Les coûts de l'oracle hôte et de la préparation
du mouvement sont séparés.

Le banc propose deux composantes disjointes. Le corps
atteint le point retenu à 2 unités en 0,5 s avec ARRIVE,
sur support puis en volume. Un corps déjà au repos dans
la région garde sa position jusqu'au reçu. Un mur bloque
l'approche du point le plus proche avant tout effet et
une cible périmée refuse avant la résolution physique.

Les 103 tests ciblés du noyau et les neuf régressions CPU
Studio passent sur Windows et Linux. Les quatre nouveaux
cas passent avec le noyau instrumenté sous ASan/UBSan.
Le formatage et le nommage des six fichiers C++ touchés
sont vérifiés. Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="waypoint-cursor"></a>

## Patrouille et aller-retour sur arrivées observées — T24w

`WaypointCursor` sélectionne la cible que l'hôte soumet au builder
de navigation. `PATROL` reboucle après le dernier index. `PING_PONG`
inverse le sens aux extrémités. Une liste d'un point reste en
maintien après l'arrivée. Deux points identiques gardent leur index
et demandent chacun une admission, éventuellement sans déplacement.
L'hôte choisit les tolérances de position et de vitesse dans le
repère et les unités du monde.

Un agent retient le seul index courant, le sens et l'identité
d'exécution du tronçon attendu. Il emprunte une liste immuable
et révisée que plusieurs agents peuvent partager. Chaque appel
coûte O(1) en travail et en état retenu, sans allocation ni balayage
de la liste, hors recherche et physique. Un point non fini est
refusé lorsqu'il devient courant. Dérouler le parcours allouerait
des index redondants et sélectionner le point le plus proche
pourrait sauter une cible après un refus.
[Nav2, séquencement des destinations](https://github.com/ros-navigation/navigation2/blob/main/nav2_waypoint_follower/README.md) ·
[ArduPilot, boucle de mission et arrivée](https://ardupilot.org/plane/docs/common-mavlink-mission-command-messages-mav_cmd.html) ·
[Godot, ordre des répétitions](https://docs.godotengine.org/en/stable/classes/class_animation.html)

L'hôte associe le tronçon prêt avant de le commander et attribue
une identité d'exécution distincte à chaque tronçon. Le curseur
consomme l'arrivée de cette exécution lorsque l'autorité est
libérée et que l'observation correspond au corps, à la révision
physique et aux tolérances. Un reçu en attente, un autre
trajet ou une nouvelle révision ne fait pas progresser l'index.
Après un échec terminal ou une arrivée hors tolérance, l'hôte
peut soumettre une nouvelle demande vers le même point. Il
règle l'ancienne autorité avant de créer un nouveau curseur
pour une liste ou un monde révisé. Le refus du plan, avant
l'association, laisse directement la même cible disponible.

La composition passe par `NavigationPlan` et `MovementExecution`.
L'hôte fournit l'état terminal et, sur Ground, le support. Les
essais natifs exercent un aller et un retour avant une destination
inaccessible, dont le refus laisse le point sélectionné. Le
curseur ne comporte ni ordonnanceur, ni pilotage autonome de
`NavigationSession`, ni interface Studio.

Les quatre catégories et les sept régressions directes passent
sur Windows et Linux. Les quatre catégories passent aussi sous
ASan/UBSan. Le formatage et le nommage des deux unités et des
deux en-têtes touchés sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="steering-exploration"></a>

## Dérive, confinement et destinations aléatoires — T24x

`proposeSteeringWander` calcule une consigne `MOVE_DIRECTION`
à partir du cap précédent, de la vitesse et de l'angle maximal
fournis. En plan, le cap est projeté dans le plan déclaré et
varie dans un arc symétrique. En volume, la direction est
tirée dans un cône autour du cap, uniformément en angle solide.
La validation physique et l'évitement gardent la décision
sur la vitesse réellement réalisable.

ROAM combine cette dérive avec une limite de trajectoire de
l'hôte. Le banc utilise le confinement continu du point de
référence, vérifié aussi pour le freinage. En cas de refus
d'une continuation, l'autorité demande l'arrêt avec le
repli déjà admis. Après le reçu d'arrêt, l'hôte décide
s'il change le cap ou termine l'exploration. Les contacts
et collisions du corps restent des contrôles distincts.

`selectSteeringRandomPoint` tire un index dans une liste
d'hôte datée, liée à un repère et à une révision. Seul le
point tiré est lu. Le résultat copie ce point et sa provenance.
Le builder de navigation vérifie l'accès avant d'admettre
le mouvement. Un refus reste celui du point tiré, sans
nouvelle destination choisie automatiquement.

L'hôte garde la graine, l'offset et le cap. Les générateurs
renvoient un offset proposé, à conserver une fois l'effet
attendu confirmé. Le calcul n'a aucun état partagé. Une
erreur conserve l'offset d'entrée et les crédits déjà
consommés. Le tirage entier est reproductible. Pour l'arc et
le cône, les derniers bits peuvent varier avec les fonctions
mathématiques de la plateforme. Deux graines ne garantissent
pas des flux statistiquement indépendants.

Un arc utilise un crédit et un cône deux. Le tirage de
destination utilise O(D) travail pour D mots, sous le
budget fourni. Le rejet avant modulo évite de favoriser
certains index. Les trois compositions ajoutent O(1)
d'état d'échantillonnage, sans allocation par appel ni copie
de la liste. La recherche, le confinement et la physique
sont comptés séparément. Tirer un nouveau cap indépendant
à chaque phase supprimerait la borne de variation. Choisir
dans la région géométrique sans recherche ne prouverait pas
que l'agent puisse rejoindre la destination.
[Reynolds, Wander](https://www.red3d.com/cwr/steer/gdc99/) ·
[PBRT, échantillonnage multidimensionnel](https://pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions) ·
[Lemire, tirage entier borné](https://arxiv.org/abs/1805.10941) ·
[OMPL, GoalSpace](https://ompl.kavrakilab.org/classompl_1_1base_1_1GoalSpace.html) ·
[Provenance SplitMix64](../third_party.md#tirage-local-pour-le-steering)

Dans le banc Windows, quatre phases WANDER confirment quatre
mots en Ground et huit en Volume, avec 18 pas physiques dans
les deux cas, freinage compris. ROAM confirme deux phases,
avec deux mots en Ground et quatre en Volume. Une troisième
proposition est refusée. Le repli termine après 10 pas
physiques à 0,633 unité du centre environ, sous la limite
de 0,82. Les types compilés sous Linux occupent 16 octets
pour la graine et l'offset et 24 pour le cap, si l'hôte ne
le conserve pas déjà. L'état du mouvement appartient toujours
à l'autorité existante.

Les cinq nouvelles catégories et les vingt-et-une régressions
ciblées passent sur Windows et Linux. Les cinq catégories
passent aussi sous ASan/UBSan. Les cinq unités et les deux
en-têtes touchés passent les contrôles de format et de nommage.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="local-flock"></a>

## Préférences de groupe sur voisinage partagé — T24y

`evaluateFlock` emprunte la population physique préparée et
vérifie l'observation courante du corps. Les identifiants de
groupe fournis par l'hôte suivent l'ordre des observations et
leur révision. Le cube de requête s'étend d'une borne de
gabarit déjà vérifiée pour trouver aussi les corps dont la
forme est décalée du point de référence. Le filtre de groupe
s'applique après la requête. La population entière reste
disponible pour ORCA et le contrôle continu. Le [binding C et Java](build.md#flock-preference-binding)
expose les préférences et les compteurs de ce même calcul.

- SEPARATE moyenne les répulsions de portée finie avec une
  intensité linéaire décroissante. Les centres coïncidents
  ne donnent aucune direction de séparation.
- COHERE moyenne les déplacements vers les voisins, divisés
  par le rayon et mis à l'échelle de la vitesse configurée.
- ALIGN moyenne les vitesses linéaires observées. Un membre
  connu par sa seule position participe aux autres termes.
- FLOCK moyenne les préférences disponibles avec les poids
  explicites. MOVE_VELOCITY, le profil et la préparation
  physique conservent leurs contrôles habituels.

Les termes absents laissent une préférence vide quand aucun
membre ne contribue. L'hôte décide alors de la suite. Les
moyennes progressives évitent les sommes qui débordent avec
des coordonnées ou vitesses importantes. La somme suit
l'ordre de la requête et peut varier dans ses derniers bits
entre index différents. Une politique de priorité stricte
à la répulsion remplacerait les autres termes à proximité.
Un centre global demanderait une autre sémantique et
oublierait la portée du voisinage.
[Reynolds, règles locales](https://www.red3d.com/cwr/papers/1987/boids.html) ·
[Couzin et al., zones d'interaction](https://pubmed.ncbi.nlm.nih.gov/12297066/) ·
[Vicsek et al., alignement](https://journals.aps.org/prl/abstract/10.1103/PhysRevLett.75.1226)

Pour K candidats renvoyés, l'agrégation consomme O(K) en
travail et O(1) en état local, sans allocation. Le scratch
d'indices borné est prêté par l'hôte. Le tableau de groupes
partagé prend un identifiant par acteur et aucun index
spatial supplémentaire. La construction du snapshot,
l'évitement et la physique ont leurs propres coûts. Le
quota d'indices couvre aussi les voisins hors groupe.
Couverture manquante, révision périmée ou budget insuffisant
empêchent de publier une préférence partielle.

Le banc relève 10 crédits par évaluation avec un candidat
et 8 octets d'indices prêtés, sans allocation dans
l'évaluation. Sur support et en volume, le corps réalise
la vitesse de groupe et s'arrête après cinq pas physiques.
Un autre corps en dehors du groupe empêche le départ
quand les enveloppes d'évitement ne sont pas séparées.

Les quatre nouvelles catégories et les treize régressions
ciblées passent sur Windows et Linux. Les quatre nouvelles
catégories passent sous ASan/UBSan. Le formatage et le
nommage des six unités et des deux en-têtes sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="formation-reference"></a>

## Centre, emplacement et affectation de formation — T24z

FORMATION_CENTER calcule les moyennes de position et de
vitesse sur la liste explicite des membres du snapshot.
La liste est strictement ordonnée par index et identifiée
par les révisions de la formation et de la population.
Un membre dont la vitesse est inconnue empêche de publier
un centre cinématique. L'hôte peut partager le résultat
pendant l'epoch dont il est issu. Le [binding C et Java](build.md#observed-formation-center-binding)
expose cette cible à partir du snapshot partagé.

FORMATION_SLOT réutilise le repère fourni par l'hôte.
Le décalage tourne avec lui. La vitesse instantanée
additionne la vitesse du repère et le produit vectoriel
de sa vitesse angulaire avec le bras du décalage.
SLOT_FOLLOW sélectionne l'emplacement à l'index du corps
dans une table d'affectations liée au snapshot. Le corps,
la révision, le repère et l'epoch doivent correspondre.
L'hôte choisit et révise les affectations. Le résolveur
ne réaffecte aucun autre membre et n'ordonne aucun mouvement.

Les trois cibles composent MAINTAIN_RANGE à distance
préférée nulle pour ajouter à la vitesse de la cible
une correction de position. Le profil borne la réponse.
L'évitement et l'autorité physique restent nécessaires.
Un changement d'affectation ne prend effet qu'à une
nouvelle proposition. Un emplacement géométriquement
valide peut être inaccessible au corps.

Le centre observé réagit aux membres présents et un
repère piloté peut conserver une orientation alors que
les vitesses des membres s'annulent. Un repère calé sur
un leader suit ses virages. Un décalage exprimé dans le
monde laisserait l'emplacement fixe pendant une rotation.
[Balch et Arkin, références de formation](https://sites.cc.gatech.edu/ai/robot-lab/tmr/formjour.pdf) ·
[Lewis et Tan, structure virtuelle](https://karhan-tan.github.io/Publications/KarHanTan1996Virtual.pdf) ·
[Reynolds, suivi décalé](https://www.red3d.com/cwr/steer/LeaderFollow.html)

Pour M membres, le centre demande un crédit initial
et un par membre. Les moyennes progressives réutilisent
le calcul du voisinage de groupe en O(M) travail et O(1)
mémoire locale. Un emplacement fixe utilise deux crédits
et une affectation trois, en O(1). Les résultats retiennent
uniquement les données de la cible, sans allocation ni
copie des listes de membres ou des affectations. Le coût
du snapshot et celui du mouvement sont distincts.

Le banc enchaîne le centre, un emplacement fixe puis une
affectation révisée sous la même autorité. La résolution
utilise neuf crédits au total, dont un pour l'affectation
périmée. Le corps change de direction après la nouvelle
affectation et s'arrête après treize pas physiques.
Un obstacle bloque la proposition d'approche sans pas
appliqué, sur support et en volume.

Les cinq nouvelles catégories et les vingt-trois régressions
ciblées passent sur Windows et Linux. Les cinq nouvelles
catégories passent sous ASan/UBSan. Le formatage et le
nommage ont été vérifiés sur les fichiers touchés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="local-queue"></a>

## Suivi longitudinal d'une file locale — T25a

`evaluateQueue` lit le rang de l'agent et celui de son
prédécesseur dans un ordre que l'hôte publie. La tête
conserve son guidage. L'ordre et la population sont
révisés et l'observation courante est vérifiée. Les
indices sont uniques par contrat de publication. Les
autres corps ne changent pas le prédécesseur et restent
considérés par l'évitement.

L'axe local est fourni par l'hôte. La distance signée
entre les enveloppes projetées prend la face arrière
du prédécesseur et la face avant du suiveur. Les
différences se calculent avant la projection avec un
arrondi conservatif. Le temps de suivi accroît l'écart
préféré avec la vitesse avant du suiveur. La consigne
ajoute à la vitesse avant du prédécesseur une
correction proportionnelle à l'erreur d'écart.

Le résultat donne MOVE_VELOCITY et une limite de vitesse
terminale. Cette limite est le minimum entre la vitesse
de croisière et la borne de freinage uniforme déduite
de l'écart disponible, après soustraction de l'écart
minimal. La consigne reste dans le sens de la file.
Le profil, ORCA et l'hôte vérifient la phase entière
et son repli. L'ordre sur un tronçon courbe dépend
du guidage hôte. Le résolveur exige des vitesses
observées et un axe applicable à la paire.

Suivre le voisin le plus proche changerait de cible
en croisant une autre file. Réserver des créneaux
introduirait une coordination et une preuve d'admission
distinctes. Le temps de suivi, l'amortissement et
l'interaction par prédécesseur s'appuient sur les
références suivantes. La loi retenue combine une
correction linéaire et une borne de freinage.
[Reynolds, Leader Following](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Treiber et al., suivi longitudinal](https://arxiv.org/abs/cond-mat/0002177) ·
[Seyfried et al., déplacement en file](https://arxiv.org/abs/physics/0506170)

La tête consomme un crédit et un suiveur deux, en
O(1) travail et mémoire locale. Aucune allocation ni
copie de l'ordre. L'hôte peut partager le même ordre
et snapshot entre agents. La préparation physique
et la publication du snapshot ont leurs propres coûts.
Le [binding C et Java](build.md#local-queue-binding) transporte
les deux entrées de l'ordre utilisées pour chaque corps.

Les bancs Ground et Volume appliquent un freinage,
une attente et une reprise sous la même autorité.
Le prédécesseur passe d'une immobilité à une translation
continue, puis le suiveur repart quand l'écart s'ouvre.
Trois décisions utilisent six crédits et le parcours,
arrêt final compris, utilise quatorze pas physiques.
Un obstacle refuse l'approche avant le premier pas.

Les quatre nouvelles catégories et les vingt-quatre
régressions ciblées passent sous Windows et Linux.
Les quatre nouvelles catégories passent sous ASan/UBSan.
Le formatage et le nommage des fichiers touchés sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="observed-yield"></a>

## Cession de passage sur observations datées — T25b

L'hôte publie la relation de priorité, la zone de conflit
et la révision de l'interaction. La demande identifie le
corps qui cède et le corps prioritaire. Le résolveur
vérifie le repère, le snapshot et l'observation exacte
du corps qui cède. YIELD prépare l'approche d'une place
d'attente. GIVE_WAY vise un refuge. Les places gardent
la zone hors du gabarit à l'arrêt, sous la borne de
rayon du snapshot. YIELD_UNTIL_CLEAR demande un maintien
avec une vitesse terminale nulle. L'hôte fournit une
approche compatible avec sa politique de passage et
applique cette politique dans la validation du monde.

Le signal de libération déclenche une requête qui
élargit la zone par les bornes existantes de gabarit,
de déplacement et de dégagement. L'horizon doit couvrir
la prochaine phase et rester dans la promesse de la
population préparée. Un voisin pouvant atteindre la
zone retarde la reprise, même s'il appartient à une
autre interaction. Une couverture incomplète, un
snapshot périmé ou un quota épuisé refuse la décision.
Le comptage conservatif peut attendre plus longtemps
qu'une vérification de trajectoires individuelles.

Une reprise rend la main au guidage à la frontière
de phase. Le builder vérifie l'évitement, la préparation
physique et le règlement de l'autorité courante.
Une réservation demanderait de protéger un créneau
entre les propriétaires. Un simple score de voisinage
ne distinguerait pas un passage couvert d'une absence
d'observations.
[SUMO, priorité et places d'attente](https://sumo.dlr.de/docs/Networks/SUMO_Road_Networks.html) ·
[Phillips et Likhachev, attente et fenêtre libre](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Van den Berg et al., préférence et évitement](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf)

Le résolveur coûte un crédit initial, puis les crédits
de la requête de voisinage quand la libération est
demandée. La requête compte les recouvrements avec une
sortie vide. Le noyau ne copie aucun index, et la
mémoire locale est O(1). Le coût de la requête dépend
des nœuds et des corps visités. La construction du
snapshot et l'exécution physique sont distinctes.

Sur support et en volume, le banc approche la place
d'attente, rejoint le refuge puis tient sa position.
La zone devient libre après le déplacement du corps
prioritaire. Le guidage reprend seulement après
règlement du reçu retardé. Le parcours utilise 17
crédits de décision et 22 pas physiques jusqu'à
l'arrêt final. Un refuge obstrué est refusé avant
le premier pas.

Les quatre nouvelles catégories et les vingt-six
régressions ciblées passent sous Windows et Linux.
Les quatre nouvelles catégories passent sous ASan/UBSan.
Le formatage et le nommage des fichiers touchés sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="passing-side"></a>

## Préférences latérales sur guide daté — T25c

L'hôte fournit le repère orienté, sa révision, son instant
et l'intervalle des décalages de référence du corps. Le
produit vectoriel de l'axe haut et du sens de progression
donne la gauche. L'inversion du guide inverse cette normale.
Un repère périmé ou dégénéré refuse la préférence.

KEEP_SIDE utilise le décalage configuré. PASS_LEFT et
PASS_RIGHT vérifient l'observation du corps et projettent
les enveloppes du corps et de l'obstacle sur le côté
demandé. Le décalage retenu couvre le minimum configuré,
le dégagement et l'entrée dans l'intervalle latéral.
Un décalage hors intervalle refuse le côté choisi. Les
projections réutilisent la soustraction des faces de QUEUE
avant projection, avec arrondi conservatif.

Le résultat compose MAINTAIN_PLANE sur un plan fixe
pour la phase. Avant régulation, cette correction conserve
le guidage dans le plan, y compris la composante verticale
en Volume. Le guide est réévalué aux frontières. Le
profil, l'évitement et la préparation physique arbitrent
le mouvement et le repli. Les enveloppes présentes
dimensionnent la préférence. La vérification continue
des gabarits appartient à la préparation du mouvement.

Une préférence de côté explicite stabilise le choix entre
les phases. Un décalage constant ignorerait la taille de
l'obstacle. Un changement de voie protégé demanderait une
admission coordonnée. Les références distinguent les
préférences observées, les oscillations au croisement et
le maintien d'un côté.
[Moussaïd et al., interactions piétonnes](https://arxiv.org/abs/0908.3131) ·
[Snape et al., HRVO](https://gamma.cs.unc.edu/HRVO/HRVO-T-RO.pdf) ·
[SUMO, changements de voie](https://sumo.dlr.de/docs/Simulation/Safety.html)

KEEP_SIDE utilise un crédit et un passage deux. Les
résolveurs utilisent O(1) travail et mémoire locale,
sans allocation ni conservation du guide. Les coûts
du guidage et de la préparation physique sont distincts.

Les quatre parcours couvrent les deux côtés, sur support
et en volume. Le corps entier dépasse l'obstacle avant
de poursuivre avec KEEP_SIDE. En volume, le guidage
conserve aussi la montée. Cinq résolutions de passage
et une de maintien prennent onze crédits et le parcours
prend 26 pas physiques, arrêt compris. Le côté obstrué
est refusé avant le premier pas.

Les quatre nouvelles catégories et les vingt-et-une
régressions ciblées passent sous Windows et Linux.
Les quatre nouvelles catégories passent sous ASan/UBSan.
Le formatage et le nommage des fichiers touchés sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="steering-guide-sections"></a>

## Suivi de voie et de couloir — T25d

L'hôte fournit une section et sa révision à l'instant
de l'observation, avec une distance d'anticipation positive.
LANE_FOLLOW avance le point de visée depuis la position
observée, le long du repère et jusqu'à la fin de section.
La visée conserve le décalage transversal. LANE_CENTER
compose la même visée avec MAINTAIN_PLANE pour revenir
au centre. La correction conserve la composante de
progression, y compris une montée dans le repère Volume,
avant la régulation commune.

CORRIDOR_FOLLOW vise un point fourni par l'hôte dans une
boîte admissible. La visée est bornée par la distance
d'anticipation et peut s'écarter de toute ligne centrale.
Le résolveur refuse les points hors section et produit
une cible instantanée pour ARRIVE. Une composition
réutilisée à un autre instant est refusée. L'hôte
réévalue la préférence si le guide change au même
instant. Pour avancer en régime de croisière, il
choisit une anticipation supérieure au rayon d'arrivée
du profil. La direction, le quota et la révision sont
des entrées explicites.

L'hôte choisit les sections et vérifie le corps entier
sur la trajectoire et le repli, avec les contrôles
ordinaires de support, d'obstacles et d'évitement. Dans
le banc Studio, le domaine et un obstacle délimitent
un couloir en L fixe. Le corps observé entre dans le
recouvrement avant le changement de section. Le monde
physique garde sa révision et les replis restent contrôlés
dans le couloir. Le propriétaire des commandes et des
reçus reste le même.
Le noyau ne déduit aucune topologie à partir des boîtes.

L'anticipation de Coulter et la séparation du cap et
de l'écart transversal chez Stanley motivent la
composition avec des primitives indépendantes de la
cinématique d'un véhicule. Le couloir Detour motive
la mise à jour du point local à partir de la progression
observée. Une liste de points seule perd la limite de
corps et un contrôleur automobile complet imposerait
ses hypothèses au mouvement hôte. Les boîtes alignées
limitent le domaine qualifié aux sections que l'hôte peut
ainsi couvrir avec marge.
[Coulter, Pure Pursuit](https://www.ri.cmu.edu/publication_view.html?pub_id=278) ·
[Thrun et al., Stanley](https://ai.stanford.edu/~gabeh/papers/thrun.stanley05.pdf) ·
[Recast Navigation, dtPathCorridor](https://recastnav.com/classdtPathCorridor.html)

Chaque résolution coûte un crédit et utilise O(1) travail
et mémoire locale, sans allocation ni parcours du guide.
La préparation et les contrôles physiques ont leurs propres
coûts. Les parcours Ground et Volume mesurent trois crédits
et 15 pas pour la voie, puis deux crédits et 11 pas pour le
couloir, arrêt compris. Un obstacle et un couloir trop étroit
pour le gabarit empêchent la première commande, même lorsque
la consigne de position est disponible.

Les cinq nouvelles catégories et 23 régressions ciblées
passent sous Windows et Linux. Les cinq catégories passent
aussi sous ASan et UBSan. Le formatage et le nommage des
fichiers touchés sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="traffic-steering"></a>

## Dépassement et insertion — T25e

L'hôte choisit les rôles dans une population datée et
fournit le guide de voie sous sa révision. Les deux
résolveurs vérifient l'observation exacte du corps et
les vitesses des voisins sélectionnés. Une décision
ready sans préférence indique que la manœuvre ne peut
pas être proposée avec ces données. L'hôte conserve
la responsabilité de l'intention et de son repli.

OVERTAKE vérifie l'avantage de vitesse configuré et
compose le côté demandé avec MOVE_VELOCITY. Le corps
se décale à la vitesse longitudinale du voisin tant
que les projections latérales se recouvrent. Une
séparation observée autorise la préférence de croisière.
Le retour vers le centre attend l'écart configuré entre
le devant du voisin et l'arrière du corps qui dépasse.
La taille de l'enveloppe entre dans les deux tests.
Les crédits sont au nombre de quatre pour le passage
ou l'approche et de deux pour le retour.

MERGE prend l'ouverture déclarée entre un voisin avant
et un voisin arrière. Avec l'écart minimal `g`, les
écarts mesurés `d_a` et `d_r`, les vitesses `v_a` et `v_r`
et l'horizon `h`, la plage longitudinale est l'intersection
de `[0, maximumSpeed]` et de
`[v_r - (d_r - g)/h, v_a + (d_a - g)/h]`.
Les deux écarts doivent aussi suffire à l'instant
observé. Le résolveur borne la vitesse moyenne des
voisins à cette plage. Il ajoute MAINTAIN_PLANE
lorsque la vitesse observée est assez proche de la
consigne selon la tolérance configurée. Le calcul
prend trois crédits. Les deux modes travaillent en
O(1) temps et mémoire, sans allocation ni parcours
de la population, une fois le snapshot publié.

La plage estime un déplacement à vitesse constante.
L'hôte limite la phase d'insertion à l'horizon configuré
et réévalue les rôles aux frontières. L'admission utilise
la population complète et contrôle les mouvements
accessibles, les gabarits, les obstacles et le repli
physique. Aucun voisin n'est réputé céder ni réserver
l'ouverture. Une préférence sur le seul prédécesseur
omettrait l'arrière de l'ouverture. Une coordination
par permis peut offrir davantage de garanties lorsque
les participants ont déjà pris des engagements.
[Kesting et al., MOBIL](https://www.mtreiber.de/publications/MOBIL_TRB.pdf) ·
[Milanés et Shladover, Handling Cut-In Vehicles](https://doi.org/10.1080/15472450.2015.1016023) ·
[FHWA, Merging Behavior](https://www.fhwa.dot.gov/publications/research/safety/16057/index.cfm) ·
[Van den Berg et al., ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf)

Dans le banc de forces, le dépassement utilise un
décalage latéral minimal de 2,75 unités et un écart de
retour de 2,4 unités sous la borne commune des vitesses.
Les acteurs indépendants ont leur propre loi de mouvement.
Sur support et en volume, chaque dépassement prend
66 crédits de décision et 79 pas physiques, arrêt compris.
L'insertion entre deux voisins prend 15 crédits et 22 pas.
L'évitement peut modifier la vitesse réellement appliquée.
Le test observe un nouvel ajustement avant de reprendre
le mouvement latéral et conserve les deux écarts.
Les tests refusent une ouverture insuffisante, qui se
referme, ou périmée. Un obstacle refuse une insertion
par ailleurs admissible en projection.

Les cinq nouvelles catégories et 28 régressions ciblées
passent sous Windows et Linux. Les cinq nouvelles
catégories passent aussi sous ASan et UBSan. Le formatage,
le nommage et les 126 entrées du catalogue sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="steering-fields"></a>

## Champs de destination, vectoriels et tangents — T25f

Le champ de destination énumère les arcs entrants du
graphe révisable avec le Dijkstra existant. La direction
de recherche est inverse. Les actions publiées conservent
leur orientation et leurs coûts physiques d'origine.
Le choix utilise la somme exacte des coûts. Parmi les
choix de même coût, le premier qui établit ce coût est
conservé. Le successeur a été extrait plus tôt, donc
les arcs à coût nul ne forment pas de cycle dans la table.

Le constructeur publie uniquement après épuisement
complet de la source. Le plafond mémoire couvre ensemble
la recherche et l'export. Le bloc de contrôle du quota
est rapporté séparément. Une entrée par état atteint
hors destination suffit. La file, les coûts et les
références au graphe sont libérés. Pour V états atteints,
l'export et son tri coûtent O(V log V) opérations en
plus de la recherche. La table retient O(V) mémoire.
La lecture effectue O(log V) comparaisons créditées,
sans allocation ni copie de la table par agent.

FLOW_FIELD utilise une correspondance hôte entre
l'observation du corps et un état de cette révision.
L'hôte partage la table entre les corps dont le
gabarit et les capacités sont compatibles avec le
graphe. La direction est tirée de l'action canonique.
Le noyau refuse une action sans translation hors
destination. La destination donne une consigne nulle.
Le résultat reste une préférence locale. La réalisation
contrôle le mouvement du corps réel, et la preuve
d'arrivée appartient à l'autorité.

VECTOR_FIELD consomme une vitesse hôte au même instant,
dans le même repère et pour la même observation. Une
absence de couverture est un refus distinct d'une
vitesse nulle. SURFACE_FLOW projette cette vitesse sur
le plan tangent du support courant. La normale est
fournie par l'hôte. La projection ne présume pas que
le même support couvre toute la trajectoire. Les deux
opérations utilisent O(1) temps et mémoire sans allocation.
Les trois modes passent par MOVE_VELOCITY, les limites
du profil et les contrôles de trajectoire et de repli.

L'approche réutilise la recherche sur un graphe dirigé,
comme le motive Dijkstra. Reynolds sépare le suivi de
champ et la locomotion. Treuille et ses coauteurs montrent
comment partager un potentiel entre agents. Emerson
distingue l'intégration des coûts, le cache de champs
et leur suivi. Une recherche par agent coûterait un
nouveau parcours du graphe. Un champ dense imposerait
une grille et sa mémoire. La table couvre une seule
source finie et complète. Le découpage en tuiles et la
réparation du champ entre révisions restent à qualifier.
[Dijkstra, plus court chemin](https://doi.org/10.1007/BF01386390) ·
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Treuille et al., Continuum Crowds](https://grail.cs.washington.edu/projects/crowd-flows/78-treuille.pdf) ·
[Emerson, Flow Field Tiles](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter23_Crowd_Pathfinding_and_Steering_Using_Flow_Field_Tiles.pdf)

| Corpus | États atteints | Crédits de construction | Octets retenus | Pic sous quota |
|---|---:|---:|---:|---:|
| Ground | 2 | 356 | 112 | 512 |
| Volume | 74 | 162 095 | 1 840 | 12 104 |

Deux identités de corps compatibles lisent la même table
sur chaque source native. Le banc Studio observe le
suivi tangent sur support et le suivi du champ de
destination en volume. Chaque parcours règle 12 pas
physiques, freinage compris. La consigne nulle intervient
après le changement de zone observé.

Les cinq nouvelles catégories et vingt régressions ciblées
passent sous Windows et Linux. Les cinq catégories passent
aussi sous ASan et UBSan. Le formatage, le nommage et le
catalogue des 126 intentions sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="surface-steering"></a>

## Distance de surface, garde au relief et direction de grimpe — T25g

Le guide fournit un point et une normale orientée pour
l'observation exacte du corps. Une absence de couverture
est explicite. FOLLOW_SURFACE propose à MAINTAIN_PLANE
la distance signée au plan tangent local. La correction
conserve la composante tangentielle de la vitesse de base
avant régulation. Le résolveur prend un crédit.

TERRAIN_FOLLOW reçoit un axe d'élévation et une garde
exprimée le long de cet axe. Pour une normale unitaire
`n` et un axe unitaire `u`, la distance au plan vaut
`garde × dot(n, u)`. Le mouvement tangent maintient alors
la garde axiale sur une pente plane. Un alignement sous
le seuil configuré refuse la projection. Le guide et
la correction se recalculent aux frontières des phases.
Le résolveur prend un crédit. Cette méthode qualifie une
observation locale. L'anticipation et le franchissement
de crêtes demandent une couverture et une préparation
supplémentaires.

CLIMB_DIRECTION compose SURFACE_FLOW avec une autorisation
de mouvement déclarée par l'hôte. Le support observé et
la révision du modèle autorisé doivent correspondre.
L'appelant utilise le même modèle pour l'admission. Le
noyau projette la direction demandée sur le support.
Il n'infère aucune capacité d'adhérence ni de transition
de contact. Le résolveur prend trois crédits. Les trois
résolveurs font O(1) travail et mémoire locale sans
allocation. Les requêtes hôtes, la régulation et la
validation physique sont comptées séparément.

Les requêtes locales de Detour bornent la géométrie
consultée. Miki et ses coauteurs distinguent la mesure
à distance du contact. Bretl montre le rôle du contact
et de l'équilibre sur paroi. Le suivi de terrain ArduPilot
distingue la garde relative et l'anticipation. Une
altitude figée ne suivrait pas la pente. Un modèle
générique de grimpe imposerait des hypothèses de contact
et d'actionnement à tous les hôtes.
[Detour, dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) ·
[Miki et al., Perceptive Locomotion](https://doi.org/10.1126/scirobotics.abk2822) ·
[Bretl, Free-Climbing Robot](https://ai.stanford.edu/~latombe/papers/ijrr-bretl-06/paper.pdf) ·
[ArduPilot, Terrain Following](https://www.ardupilot.org/plane/docs/common-terrain-following.html)

Dans Studio, le suivi d'un plan oblique converge vers
0,45 unité de distance signée et s'arrête à 0,462070
après 10 pas. La montée sur une pente de 0,5 conserve
une garde axiale de 0,75 unité après 14 pas. La perte
du sample appelle le repli précédemment admis.
Sur la paroi de contact fixe, l'acteur monte de
1,011616 unité et garde le support après 14 pas.
L'hôte de forces exerce un contact continu sur une
paroi finie et contrôle le corps entier. Une paroi
trop courte refuse la phase avant effet. L'acquisition
de contact et le passage entre supports restent ouverts.

Les cinq nouvelles catégories et 38 régressions ciblées
passent sous Windows et Linux. Les cinq catégories passent
aussi sous ASan et UBSan. Les régressions incluent les
primitives de translation déjà implémentées dont les
entrées du catalogue ont été rectifiées. Le formatage
et le nommage des fichiers touchés sont vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="angular-steering"></a>

## Attitude et vitesse angulaire — T25h

`ALIGN_ORIENTATION` reçoit une attitude fixe datée.
La base complète comprend un cap et un axe haut.
Le noyau calcule le logarithme de la rotation relative
dans les axes du monde, puis divise l'erreur par le
temps de réponse du profil. Au demi-tour, l'algorithme
choisit la composante dominante et départage les
égalités dans l'ordre X, Y, Z. Le suivi d'un cap seul
ne permettrait pas de choisir le roulis.

`MATCH_ORIENTATION` conserve `rgn.match-attitude`.
La stratégie ajoute la vitesse angulaire observée de
la cible à la même correction. Elle exige la cible
au même instant et dans le même repère que le corps.
`MATCH_ANGULAR_VELOCITY` reçoit une vitesse angulaire
vectorielle datée sans attitude cible. Une consigne
nulle freine selon la capacité du profil. Le taux
se combine avec une translation indépendante.

Les trois modes réutilisent la régulation angulaire
de vitesse et d'accélération. Les deux corrections
de pose vérifient le rapport entre l'intervalle et le
temps de réponse. Le taux seul n'utilise pas ce temps
de réponse. Les calculs sur ces vecteurs 3D utilisent O(1)
temps et mémoire locale sans allocation. La recherche
des stratégies, les contrôles physiques et la
préparation du repli restent comptés séparément.

Grassia décrit la représentation axe-angle. Lee
distingue l'attitude et la vitesse angulaire dans
le suivi de corps rigide. Mahony et ses coauteurs
séparent l'estimation de la rotation de la mesure
du taux. Des angles d'Euler ajouteraient des conventions
et des singularités au contrat. Le noyau conserve des
consignes en axes du monde et délègue le couple et les
contraintes physiques à l'hôte.
[Grassia, Exponential Map](https://www.tandfonline.com/doi/abs/10.1080/10867651.1998.10487493) ·
[Lee, Attitude Tracking on SO(3)](https://arxiv.org/abs/1010.1725) ·
[Mahony et al., Complementary Filters on SO(3)](https://doi.org/10.1109/TAC.2008.923738)

Le banc analytique qualifie le lacet sur support et
le roulis en volume. Pour une cible à 0,5 radian,
l'alignement sans translation atteint 0,4375 radian
après deux phases et un freinage. Le suivi d'une cible
tournante puis d'un taux seul atteint 0,65625 radian et
0,25 unité de translation sous la même autorité. Le
reçu d'interruption confirme l'arrêt après une
décélération finie. Un axe incompatible ou une
collision au milieu du balayage empêche la première
commande. Les rotations spatiales générales restent
soumises au modèle et à la couverture de l'hôte.
Les cinq nouvelles catégories et 25 régressions ciblées
passent sous Windows et Linux. Les cinq nouvelles
catégories passent aussi sous ASan et UBSan. Le
formatage, le nommage C++ et les références du
catalogue de couverture ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="facing-while-moving"></a>

## Garder une cible en vue en se déplaçant — T25i

Les quatre recettes assemblent `FACE_TARGET` et une
préférence de translation dans `SteeringComposition`.
Le même builder prépare les phases initiales et leurs
continuations sous l'autorité de mouvement existante.

| Intention | Translation | Orientation |
| --- | --- | --- |
| `KEEP_FACING` | Consigne indépendante, par exemple `MOVE_DIRECTION` ou `MOVE_VELOCITY` | `FACE_TARGET` avec une cible de regard distincte si nécessaire |
| `BACKPEDAL` | `MOVE_DIRECTION` avec l'opposé du cap observé et une vitesse de recul fournie par l'appelant | `FACE_TARGET` avec la cible de regard |
| `APPROACH_FACING` | `ARRIVE` vers la cible, selon les rayons d'arrivée et de ralentissement du profil | `FACE_TARGET` avec la même cible |
| `RETREAT_FACING` | `FLEE` à l'opposé de la cible tant que la distance de retrait du profil est supérieure à l'écart | `FACE_TARGET` avec la même cible |

Pour reculer, `facing` est l'observation du corps et
`target` l'échantillon de la cible, tous deux renouvelés
à la frontière entre phases. Les emprunts durent le temps
de la préparation. Le plan optionnel restreint le cap
au plan choisi pour la locomotion hôte.

```cpp
rgn::SteeringComposition request{};
request.facing = rgn::SteeringFacingRequest{
    rgn::steeringAlgorithms::faceTarget, &facing, planeNormal};
request.facing->target = target.view();
request.drive = rgn::SteeringDriveRequest{
    rgn::steeringAlgorithms::moveDirection,
    rgn::SteeringDirectionTarget{facing.forward * -1, reverseSpeed},
    facing.epoch};
```

Pour les recettes radiales, renseigner `request.target`
avec `target.view()`, `request.linear` avec la stratégie
choisie et laisser `facing.target` vide pour réutiliser cet
échantillon. L'approche et le retrait utilisent la position
de la cible au début de la phase. Un échantillon mobile est
pris en compte selon son modèle temporel et sa validité.
Ces deux recettes ne compensent pas sa vitesse. Pour le
recul, l'arrière est celui du corps au début de la phase.
Le résultat conserve les limites de vitesse et d'accélération
du profil. La capacité de reculer, le support et le balayage
restent vérifiés par la locomotion hôte.

Reynolds sépare la préférence de steering de la locomotion.
LaValle montre comment l'autorisation d'une vitesse signée
change les configurations atteignables. Grasso et ses
coauteurs mesurent des différences entre marche avant et
arrière. Ces résultats motivent le cap de regard indépendant
et la consigne de recul dans l'axe du corps. Aligner sur la
vitesse ferait tourner le corps dans le sens du déplacement.
Un retrait radial peut partir dans une autre direction que
l'arrière du corps. Les trois stratégies existantes de
translation et la même stratégie de regard couvrent ces
cas sans nouvelle inscription au registre.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[LaValle, Differential Models](https://lavalle.pl/planning/ch13.pdf) ·
[Grasso et al., Forward and Backward Locomotion](https://pubmed.ncbi.nlm.nih.gov/9772246/)

Le banc analytique Ground et Volume mesure un écart de
6 unités ramené à 4 en approche et porté à 8 en retrait.
Dans chaque domaine, une phase latérale tourne vers la
cible, puis le même propriétaire exécute le recul à
2 unités par unité de temps et atteint 0,75 radian.
Une cible expirée empêche la phase suivante et déclenche
le repli admis, dont le reçu confirme l'arrêt linéaire
et angulaire. Une cible coïncidente ou alignée avec la
normale au plan de regard rend le cap indéfini. Le banc refuse un
hôte sans marche arrière et un balayage obstrué.
Le regard est une préférence recalculée à la frontière.
La visibilité sur toute la phase demanderait une preuve
de ligne de vue. Le banc observe le cap et le mouvement
du corps sur les cas décrits.
Les cinq nouvelles catégories et 18 régressions passent
sous Windows et Linux. Les cinq nouvelles catégories
passent également sous ASan et UBSan. Le formatage et
le nommage des deux unités de test ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="circular-orbit"></a>

## Orbite circulaire sur un plan — T25j

`rgn.orbit` est une stratégie linéaire du registre.
`SteeringComposition::target` fournit le centre et
`linearPlaneNormal` la normale dans le repère du monde.
Le plan passe par le centre et conserve sa direction
pendant la phase. La normale doit être finie et non nulle.

```cpp
rgn::SteeringComposition request{};
request.target = center.view();
request.linear = rgn::steeringAlgorithms::orbit;
request.linearPlaneNormal = planeNormal;
```

Pour `ORBIT_POINT`, le centre est un point fixe.
Pour `ORBIT_TARGET`, le centre observé indique son
repère, sa révision, sa vitesse et sa validité. Une
observation linéaire encore valide est avancée à
l'instant du corps. Les nouvelles phases peuvent
utiliser un nouvel échantillon. Le profil fournit
`range.preferredDistance` comme rayon strictement
positif, `range.responseTime` et `plane.responseTime`
en unités de temps hôte, et `tangential.speed` en unités
de longueur par unité de temps. Le sens positif suit le
produit vectoriel de la normale et de la direction vers
le centre. Un signe négatif inverse la tangente.
Une vitesse nulle conserve les corrections de rayon
et d'écart au plan.

La stratégie mesure le rayon projeté dans le plan
et la distance signée au plan séparément. Elle assemble
la correction radiale existante, la tangente et la
correction normale. La vitesse du centre entre une
seule fois. Le registre applique ensuite les limites
communes. L'évaluation linéaire prend O(1) temps
et mémoire locale, hors recherche du registre et
préparation physique. Elle ne retient ni centre ni
historique. Un corps sur l'axe du cercle ne définit
aucune tangente. Dans ce cas, la stratégie refuse
la préférence.

Nelson et ses coauteurs combinent direction tangentielle
et correction d'écart pour un aéronef. Kapitanyuk et ses
coauteurs séparent les composantes d'un champ de suivi
de courbe. Frew et ses coauteurs adaptent une orbite au
mouvement du centre, avec une loi distincte pour la
coordination. Une distance sphérique couplerait la hauteur
au rayon. Un arc fixé dans le monde répond à un autre
contrat de guidage. RGN calcule la vitesse préférée au
début de chaque phase. Les deux réponses exigent un pas
strictement inférieur au double du temps correspondant.
Ce contrôle de l'intervalle provient du modèle linéaire
non saturé. La courbure, l'inertie et les limites de
l'hôte peuvent produire un écart résiduel.
[Nelson et al., Vector Field Path Following](https://www.et.byu.edu/~beard/papers/preprints/NelsonBarberMcLainBeard05.pdf) ·
[Kapitanyuk et al., Guiding Vector Field](https://arxiv.org/abs/1610.04391) ·
[Frew et al., Coordinated Standoff Tracking](https://doi.org/10.2514/1.30507)

Le banc physique exécute huit phases de 0,5 unité
de temps sous la même autorité. Le rayon part de 5
avec une consigne à 4. Après les huit phases, il
mesure 4,285640 et une avancée de 0,853623 radian
en Ground. En Volume, le centre entraîne le plan
incliné en translation et sa normale reste fixe. Le rayon
atteint 4,279567 et l'avancée 0,857865 radian.
L'écart normal final est de 0,002007 unité après
un écart initial de 1. À partir de la troisième phase,
l'écart normal maximal observé aux frontières est
de 0,048828 unité.

Le reçu confirme le freinage en Ground et après
expiration du centre en Volume. Un balayage bloqué
ou une trajectoire incompatible avec le support
est refusé avant publication. Le suivi mesure des
arcs locaux et leurs écarts. Les performances sur
un tour entier, la rotation du plan et les autres
formes orbitales restent à qualifier.
Les cinq nouvelles catégories et 25 régressions
ciblées passent sous Windows et Linux. Les cinq
nouvelles catégories passent également sous ASan et
UBSan. Le formatage, le nommage des unités modifiées
et les références du catalogue ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="variable-radius-orbit"></a>

## Orbites à rayon évolutif — T25k

`SPIRAL_IN` et `SPIRAL_OUT` sélectionnent `rgn.orbit`
avec un `SteeringRadiusProgram` dans la composition.
Le programme fixe le repère et l'instant initial, l'instant
final, ainsi que deux rayons en unités de longueur hôte.
Les rayons sont positifs et compris entre les distances
minimale et maximale du profil. L'intervalle temporel
est fini et strictement positif. Le rayon diminue si le
rayon final est inférieur au rayon initial, et augmente
dans l'autre sens. Le signe de la tangente reste indépendant.

```cpp
request.radiusProgram = rgn::SteeringRadiusProgram{
    begin, endTime, initialRadius, finalRadius};
```

Le registre transmet le programme à l'évaluation linéaire
de l'orbite. Le noyau refuse une date antérieure au début,
un repère incompatible ou un programme invalide.
Le centre continue de respecter ses propres règles
d'observation et de validité. La stratégie lit le rayon
interpolé à l'instant du corps et corrige l'écart observé.
Elle ajoute la vitesse d'évolution radiale moyenne sur
la phase, pondérée par le temps restant avant la borne.
À la borne et au-delà, le rayon de consigne devient le
rayon final et sa vitesse d'évolution est nulle. La
tangente et la correction restent actives.

Gonçalves et ses coauteurs séparent convergence,
circulation et anticipation du mouvement de la courbe.
Frew et Lawrence étudient des courbes dont la taille
évolue. Kapitanyuk et ses coauteurs décrivent le suivi
d'un chemin mobile sous des contraintes de locomotion.
Un guide polaire dépendrait d'une phase angulaire et de
son origine. Une liste de rayons fournis par phase
dépendrait de la cadence. Le programme retenu suit
le temps du monde. Il préserve la variation intégrée
de la consigne même quand une phase traverse la borne.
Les limites de vitesse et d'accélération, la courbure et
la réponse de l'hôte déterminent le rayon réalisé.
La consigne prend O(1) temps et mémoire locale par
évaluation, hors régulation et contrôles physiques,
sans historique ni allocation.
[Frew et Lawrence, Tracking Dynamic Star Curves](https://doi.org/10.2514/1.G002134) ·
[Gonçalves et al., Navigation Along Time-Varying Curves](https://www.cpdee.ufmg.br/~gpereira/papers/tro2010.pdf) ·
[Kapitanyuk et al., Moving Path Following](https://doi.org/10.1016/j.ifacol.2017.08.1340)

Le banc analytique suit une contraction de 5 à 4 sur
support et une expansion de 4 à 5 sur un plan incliné
en Volume. Chaque programme dure 2,25 unités de temps.
La cinquième phase de 0,5 unité franchit sa fin.
Le corps poursuit sa rotation pendant cinq autres
phases sous la même autorité. Le rayon observé après
la dernière phase vaut 4,206814 sur support et 5,208625
en Volume. L'écart maximal observé aux frontières vaut
respectivement 0,206814 et 0,238028. Le reçu confirme
ensuite le freinage.

Les essais refusent la collision avant publication et
une continuation dont l'observation du centre a expiré.
Dans le second cas, l'autorité existante règle le repli.
La qualification couvre des arcs finis et un programme
linéaire. Le rayon réalisé peut dépasser le rayon de
consigne sous l'effet du mouvement physique.
Les cinq nouvelles catégories et 69 régressions
ciblées passent sous Windows et Linux. Les cinq
nouvelles catégories passent également sous ASan
et UBSan. Le formatage, le nommage des unités
modifiées et le catalogue ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="elliptic-orbit"></a>

## Orbite elliptique — T25l

`rgn.elliptic-orbit` reçoit le centre de l'orbite,
la normale du plan et un `SteeringEllipse`. La
direction du premier axe est projetée dans le
plan. Le second axe complète la base par produit
vectoriel. Les deux demi-axes sont exprimés en
unités de longueur du monde, strictement positifs
et compris dans les bornes du profil.

```cpp
rgn::SteeringComposition request{};
request.target = center.view();
request.linear = rgn::steeringAlgorithms::ellipticOrbit;
request.linearPlaneNormal = planeNormal;
request.ellipse = rgn::SteeringEllipse{firstAxis, firstRadius, secondRadius};
```

Le rayon observé rencontre l'ellipse en un point.
Le gradient de l'équation implicite y donne la
normale à la courbe. Le noyau projette sur cette
normale l'écart entre le corps et le point radial.
L'erreur signée a une unité de longueur. Son signe
distingue l'intérieur de l'extérieur. La tangente
est orthogonale à la normale de la courbe. Son sens
positif suit le produit vectoriel de la normale du
plan et de la normale à la courbe dirigée vers
l'intérieur. Un changement de signe de
`tangential.speed` inverse la circulation.

Une correction purement radiale ajouterait une
composante tangentielle sur une ellipse allongée.
La distance euclidienne minimale introduirait
une résolution supplémentaire et des points
équivalents dans certaines régions intérieures.
L'intersection radiale fournit ici le point de
référence en O(1) temps et mémoire locale. Les
rapports d'axes sont mis à l'échelle pour éviter
les carrés de longueurs. Au centre projeté,
aucune direction n'est définie. Une direction du
premier axe parallèle à la normale du plan est
également refusée.

La stratégie partage avec le cercle la résolution
du centre daté, sa vitesse, la correction normale
au plan et l'admission. Les demi-axes égaux
retrouvent le champ circulaire avec les mêmes
réponses. Le profil continue de fixer les vitesses,
les accélérations et les temps de réponse. Les
demi-axes sont fixes pendant une phase. Le programme
de rayon circulaire et la géométrie elliptique
sont mutuellement exclusifs.

Kapitanyuk et ses coauteurs construisent le champ
de suivi à partir d'un gradient et l'éprouvent sur
une ellipse. Chen et ses coauteurs séparent
l'écart à la courbe de la tangente pour commander
un hélicoptère. Gonçalves et ses coauteurs
distinguent correction et circulation dans le
suivi de courbes générales. Ces travaux motivent
les deux composantes, avec leurs propres hypothèses
de dynamique. Le rayon et la tangente restent des
préférences locales soumises au balayage et aux
limites hôtes.
[Kapitanyuk et al., Guiding Vector Field](https://arxiv.org/abs/1610.04391) ·
[Chen et al., Planar Smooth Path Following](https://doi.org/10.1155/2023/8638882) ·
[Gonçalves et al., Navigation Along Time-Varying Curves](https://www.cpdee.ufmg.br/~gpereira/papers/tro2010.pdf)

Le banc analytique suit une ellipse de demi-axes 4
et 2,5 en 48 phases de 0,5 unité de temps. En Ground
et en Volume incliné, la phase orbitale cumulée
atteint 6,723252 radians sous la même autorité.
Le maximum observé de `abs(hypot(x/a, y/b) - 1)`
aux frontières est de 0,126461. Cet écart est
adimensionnel et distinct de la correction en
longueur calculée par la stratégie. L'écart
maximal au plan dans le banc Volume est de
6,66 × 10⁻¹⁶ unité.

Le banc confirme le freinage après le tour et après
expiration du centre. Un obstacle sur la phase
initiale est refusé avant publication. Les limites
mesurées correspondent à la cadence, au profil
et au modèle hôte de ces essais.
Les cinq nouvelles catégories et 27 régressions
ciblées passent sous Windows et Linux. Les cinq
nouvelles catégories passent aussi sous ASan et
UBSan. Le formatage, le nommage des unités
modifiées et le catalogue ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="moving-frame-orbit"></a>

## Orbite dans un repère mobile — T25m

`RELATIVE_ORBIT` utilise `rgn.orbit` ou
`rgn.elliptic-orbit` avec une
`SteeringFrameObservation`. Son origine fournit le
centre. Le repère et l'instant doivent correspondre
exactement à l'observation du corps. La révision de
l'observation est obligatoire. L'hôte renouvelle
l'échantillon entre phases.

```cpp
rgn::SteeringComposition request{};
request.linear = rgn::steeringAlgorithms::orbit;
request.linearPlaneNormal = localNormal;
request.orbitFrame = &frame;
```

`target` reste vide dans la requête. Le noyau
présente l'origine observée comme cible commune,
y compris pour un regard composé sans cible
propre. La normale et l'éventuelle direction
elliptique sont exprimées dans la base locale
avant, gauche, haut. Le centre et ses vitesses
sont exprimés dans les axes du monde. La vitesse
linéaire utilise des unités de longueur par unité
de temps. La vitesse angulaire utilise des radians
par unité de temps.

Le champ calcule la correction et la circulation
relatives sur la géométrie à l'instant observé.
Le transport ajoute la vitesse du centre et
`angularVelocity × (bodyPosition - origin)`.
Le décalage est celui du corps, y compris son
écart au plan. La vitesse du centre entre une
fois. Le signe de circulation est relatif au
repère. En sens opposés, la rotation du repère
peut réduire ou inverser la vitesse tangentielle
dans le monde.

Lynch et Park décrivent le changement de point
d'une vitesse rigide. Kapitanyuk et ses coauteurs
suivent une courbe attachée à un repère mobile.
Gonçalves et ses coauteurs séparent convergence,
circulation et évolution de la courbe. Suivre
uniquement le centre perdrait le transport
angulaire. Recalculer seulement les axes déplacerait
la courbe sans fournir sa vitesse. Le calcul retenu
prend O(1) temps et mémoire locale, hors recherche
de stratégie, régulation et contrôles physiques.
Il utilise un échantillon instantané. La pose au
cours de la phase dépend de l'hôte et du modèle.
[Lynch et Park, Twists](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[Kapitanyuk et al., Moving Path Following](https://doi.org/10.1016/j.ifacol.2017.08.1340) ·
[Gonçalves et al., Navigation Along Time-Varying Curves](https://www.cpdee.ufmg.br/~gpereira/papers/tro2010.pdf)

Le banc analytique exécute douze phases de 0,5
unité de temps. En Ground, l'orbite circulaire
progresse de 1,453558 radian dans le repère et
de 0,703558 radian dans le monde autour du centre.
La rotation opposée du repère représente 0,75
radian. L'écart normalisé maximal au cercle est
de 0,015346 aux frontières. En Volume, le centre
se déplace et le plan de l'ellipse bascule. La
progression relative atteint 1,642794 radian.
Les écarts maximaux mesurés aux frontières sont
de 0,093153 en norme elliptique et de 0,114513
unité au plan.

Le support refuse avant publication un transport
qui ferait décoller le corps. En Volume, un
échantillon expiré empêche la phase suivante.
Le reçu confirme le freinage sous le propriétaire
existant. Les mesures dépendent de la cadence et
de la dynamique du banc.
Les cinq nouvelles catégories et 41 régressions
ciblées passent sous Windows et Linux. Les cinq
nouvelles catégories passent aussi sous ASan et
UBSan. Le formatage, le nommage des unités
modifiées et le catalogue ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="bounded-interception"></a>

## Interception à horizon borné — T25n

`predictSteeringInterception` renvoie un point
possédé et la durée jusqu'à la rencontre dans
le modèle cinématique. Le calcul reçoit la position
observée du corps, une cible, la vitesse maximale
et un horizon. Les distances et le temps utilisent
les unités du monde. Une cible sans mouvement est
fixe. Une cible mobile doit fournir une observation
linéaire valide à l'epoch courant. Une observation
instantanée permet seulement une coïncidence immédiate.
La date de validité porte sur l'usage courant de
l'observation. L'horizon borne sa projection depuis
cet instant.

Le modèle vérifie quand la boule de rayon
`maximumSpeed × durée` atteint la cible.
La vitesse latérale fixe l'existence d'une
direction compatible. La plus grande racine
positive en inverse du temps donne le premier
instant de rencontre. Une tangence compte comme
une rencontre. Si le corps et la cible coïncident,
la durée vaut zéro. À vitesse maximale nulle,
le modèle permet une cible qui traverse le point
du corps. Une cible inaccessible renvoie
`noInterception`. Une rencontre au-delà de
l'horizon renvoie `predictionHorizonExceeded`.
L'epoch périmé, le repère incompatible et les
limites numériques gardent leurs statuts propres.
Au voisinage d'une tangence, la classification
suit l'arrondi des calculs en double précision.

Les composantes sont mises à l'échelle par des
puissances de deux avant les produits. La forme
rationalisée préserve la petite vitesse de
rapprochement quand la cible fuit presque aussi
vite que le corps. La restitution de la durée
combine les exposants avant de revenir aux
unités du monde. Le calcul est O(1) en temps et
mémoire locale, sans allocation. Une requête directe
consomme un crédit. Dans le registre, la recherche
et la régulation suivent les coûts habituels.

`rgn.intercept` utilise le même point et compose
une préférence de direction. Le profil fournit
`maximumSpeed` et `prediction.maximumPredictionTime`.
La vitesse initiale, l'accélération, les contacts et
les obstacles interviennent dans la préparation
physique existante. Le temps prédit est une
candidature dans le modèle isotrope. Le builder
vérifie la trajectoire préparée pour la durée
demandée par l'appelant.

Reynolds réévalue la cible prévisible dans la
boucle de poursuite. Buzikov et Galyaev étudient
le cas où une contrainte de courbure détermine
l'atteignabilité. Tresilian distingue l'estimation
temporelle de la commande physique. Une avance
heuristique peut pointer vers une cible sans
rencontre. Un solveur de locomotion demanderait
les contraintes propres à l'hôte. Le modèle
retenu expose son hypothèse et laisse l'admission
au builder. Goldberg décrit la perte de précision
des racines et le rôle de la rationalisation.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Buzikov et Galyaev, Time-Optimal Interception](https://doi.org/10.1134/S0005117921050015) ·
[Tresilian, Timing Control](https://era.ed.ac.uk/server/api/core/bitstreams/c07d4c5c-edf1-43d7-81b8-e08606eb4c32/content) ·
[Goldberg, Floating-Point Arithmetic](https://doi.org/10.1145/103162.103163)

Les essais couvrent une cible fixe, transversale,
fuyante et une tangence, ainsi qu'une cible passant
par un corps immobile. En Ground et en Volume,
le corps est déjà observé à sa vitesse de croisière.
La cible le croise après 0,5 unité de temps. L'écart
observé au passage est de 0 en Ground et de
4,44 × 10⁻¹⁶ unité en Volume. Ces mesures qualifient
le modèle et la cadence du banc.

Le builder refuse le balayage bloqué avant
publication. L'absence de rencontre ne déclenche
aucune préparation hôte. L'expiration de la cible
empêche une continuation et le reçu confirme le
freinage sous l'autorité existante.
Les cinq nouvelles catégories et 30 régressions
ciblées passent sous Windows et Linux. Les cinq
nouvelles catégories passent aussi sous ASan et
UBSan. Le formatage, le nommage des unités
modifiées et le catalogue ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="accelerated-target-lead"></a>

## Avance sur cible accélérée — T25o

`predictSteeringLead` propage la position et la
vitesse de la cible. L'hôte fournit une observation
datée, une accélération en axes du monde, la durée
d'avance et la fin de validité du modèle accéléré.
L'accélération utilise les unités de longueur par
unité de temps au carré. La durée d'avance part de
l'epoch courant. Le modèle part de la date de
l'échantillon.

```cpp
rgn::SteeringComposition request{};
request.target = target.view();
request.linear = rgn::steeringAlgorithms::leadTarget;
request.lead = rgn::SteeringLeadPrediction{acceleration, anticipation, modelUntil};
```

Le profil fixe `maximumPredictionTime` et
`maximumTargetAcceleration`. Le premier borne
le temps total propagé, âge de l'observation inclus.
Le second borne la norme de l'accélération. Une
norme supérieure est refusée. La cible et le modèle
doivent encore être valides à l'epoch. La durée
demandée doit aussi rester dans la fenêtre du
modèle et dans l'horizon du profil. Une observation
instantanée autorise une avance nulle.

Le calcul applique la loi à accélération constante
à la position et à la vitesse, et retourne deux
vecteurs possédés. Les produits fusionnés évitent
de former le carré de la durée. Le coût est O(1)
en temps et mémoire locale, sans allocation ni
historique. Un résultat hors plage est refusé.
Le registre dirige ensuite le corps vers la
position prévue. Le builder applique ses limites
et les contrôles de trajectoire existants.

Reynolds réévalue la prévision dans la boucle de
steering. Kalman distingue l'état et sa propagation
dans un modèle. Singer relie les manœuvres à des
horizons et corrélations propres à la cible. Une
extrapolation linéaire ignore une accélération
mesurée. Un filtre ajouterait des hypothèses
d'estimation et un historique. RGN reçoit le
modèle déclaré et contrôle sa fenêtre. La durée
de validité est une propriété des données hôtes.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Kalman, Linear Filtering and Prediction](https://people.duke.edu/~hpgavin/SystemID/References/Kalman-JBE-1960.pdf) ·
[Singer, Maneuvering Target Tracking](https://doi.org/10.1109/TAES.1970.310128)

Le banc utilise une accélération transversale de
4 unités de longueur par unité de temps au carré
pendant 0,5 unité de temps. Le corps part à sa
vitesse de croisière. L'écart observé à la position
prévue est de 0 en Ground et de 4,44 × 10⁻¹⁶
unité en Volume. Dans ces deux scénarios, la
projection linéaire est à 0,5 unité du corps.
Ces mesures correspondent aux trajectoires du banc.

Une phase bloquée est refusée avant publication.
Si le modèle accéléré expire entre deux phases,
la continuation est refusée même si l'observation
de base est encore valide. Le reçu confirme alors
le freinage sous l'autorité existante.
Les cinq nouvelles catégories et 38 régressions
ciblées passent sous Windows et Linux. Les cinq
nouvelles catégories passent aussi sous ASan et
UBSan. Le formatage, le nommage des unités
modifiées et le catalogue ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="moving-target-rendezvous"></a>

## Rendez-vous avec une cible mobile — T25p

`rgn.rendezvous` compose une préférence de translation pour
réduire les écarts de position et de vitesse. À l'epoch courant,
la cible fournit une position et une vitesse observées. Une
avance facultative réutilise `SteeringLeadPrediction` et ses
bornes de durée et d'accélération. Le corps est extrapolé à
vitesse constante sur cette même durée `a`. Sans avance, la
position de référence est ramenée à l'epoch courant selon le
modèle de l'observation et sa fenêtre de validité.

```text
écart projeté = position cible prévue − position du corps − a × vitesse du corps
vitesse préférée = vitesse cible prévue + écart projeté / temps de réponse
```

Les positions et l'écart sont en unités de longueur du monde,
les vitesses en longueur par unité de temps. Le profil fournit
`rendezvousResponseTime` dans la même unité que `a` et que le pas
`h`. Le temps de réponse `T` doit être positif, avec `h < 2T` et
`a < T`. Pour une cible à vitesse constante et une rampe de
vitesse linéaire sans saturation, ces conditions suffisent à
stabiliser l'évolution discrète à pas fixe. Par axe, si `e` et
`u` sont les écarts courants de position et de vitesse, la
rampe donne `u' = −(e + a × u) / T` et
`e' = e + h × (u + u') / 2`. Les conditions imposées placent les
deux racines de cette récurrence dans le disque unité.

La préférence est O(1) en temps et en mémoire locale, sans
allocation ni historique. Le registre régule la vitesse et
l'accélération. L'autorité existante contrôle ensuite le
balayage et les contraintes de locomotion avant publication.
Une saturation, un changement de cible ou une locomotion
non linéaire sortent du modèle de convergence. Une cible
physiquement occupée peut être refusée par le balayage. Le
rendez-vous vise un point de référence et sa vitesse, sans
déclarer une arrivée ni prendre possession du mouvement cible.

Kunwar et Benhabib associent le rendez-vous à la concordance
de position et de vitesse. Reynolds sépare la préférence de
steering de la locomotion. LaValle décrit le coût de la
planification dans un espace qui inclut les vitesses et les
limites d'accélération. Poursuivre uniquement le point prévu
laisse libre la vitesse d'approche. Une trajectoire de rendez-vous
complète dépendrait du modèle hôte. La régulation relative est
une préférence locale réévaluée aux frontières admises.
[Kunwar et Benhabib, Rendezvous Guidance](https://doi.org/10.1109/TSMCB.2006.877792) ·
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[LaValle, Planning Under Differential Constraints](https://lavalle.pl/planning/ch14.pdf)

Les deux bancs exécutent treize phases de 0,5 unité de temps
avec le même propriétaire. La cible se déplace à vitesse
constante en Ground. En Volume, elle accélère pendant la
première phase avant de continuer à vitesse constante.
L'avance vaut 0,25 unité de temps et le temps de réponse vaut 1.

| Domaine | Écart final de position | Écart final de vitesse | Dérive maximale sur les trois dernières phases |
|---|---:|---:|---:|
| Ground | 0,000641 | 0,000854 | 0,002563 |
| Volume | 0,000658 | 0,000877 | 0,002632 |

La dérive est la norme de la différence entre les déplacements
du corps et de la cible pendant une phase. Un mur fait refuser
la proposition avant publication. Une observation expirée fait
refuser la continuation, puis le reçu confirme l'arrêt avec
le repli déjà admis. Le banc vérifie aussi l'arrêt volontaire
après les phases de déplacement commun.
Les cinq nouvelles catégories et 43 régressions ciblées
passent sous Windows et Linux. Les cinq nouveaux cas passent
sous ASan/UBSan. Le formatage est conforme et clang-tidy ne
signale aucun diagnostic sur les cinq unités et trois en-têtes
modifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="moving-target-follow-offset"></a>

## Maintien d'un décalage sur cible mobile — T25q

FOLLOW_OFFSET compose `resolveSteeringOffset` et
`steeringAlgorithms::rendezvous`. L'hôte fournit un
décalage en unités de longueur selon les axes locaux
avant, gauche et haut. À chaque frontière, il publie
un repère daté et utilise l'epoch de l'observation du
corps. Le résolveur fournit la position et la vitesse
du point, y compris la vitesse tangentielle due à la
rotation.

```cpp
const auto offset = rgn::resolveSteeringOffset(frame, localOffset, epoch, work);
if (offset.target) {
    rgn::SteeringComposition request{};
    request.linear = rgn::steeringAlgorithms::rendezvous;
    request.target = offset.target->view();
    // Utiliser request avec le builder tant que offset est vivant.
}
```

Le profil règle `rendezvousResponseTime` en unités de
temps. La recette utilise une cible instantanée, avec
une avance nulle. Le résultat du résolveur possède les
données empruntées par la requête durant l'appel. En
cas de refus du résolveur, l'hôte traite son statut
sans proposer de nouveau mouvement. Une cible déjà
résolue expire à la frontière suivante. L'orientation
du suiveur reste indépendante.

Reynolds décrit la construction d'un point décalé
dans la poursuite. Lynch et Park relient la vitesse
d'un corps rigide à son repère. Desai, Ostrowski et
Kumar montrent comment une position relative au
leader s'inscrit dans un problème de locomotion
contraint. Un décalage en axes du monde resterait
fixe pendant le virage. Un contrôleur dédié ferait
double emploi avec la correction position-vitesse.
La composition conserve l'admission du builder et
les limites de chacune de ses primitives.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Lynch et Park, Modern Robotics](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[Desai, Ostrowski et Kumar, Formation Control](https://doi.org/10.1109/70.976023)

Les bancs suivent seize phases de 0,5 unité de temps
sous le même propriétaire. L'origine translate tandis
que le repère tourne à 0,25 radian par unité de temps.
La cible tourne en lacet en Ground et en roulis en
Volume. La référence analytique vérifie le point et
sa vitesse. Les maxima sont relevés sur les huit
dernières phases.

| Domaine | Écart maximal de position | Écart maximal de vitesse | Écart final au décalage fixe en axes du monde |
|---|---:|---:|---:|
| Ground | 0,069886 | 0,018294 | 3,813655 |
| Volume | 0,078120 | 0,020364 | 4,263802 |

Le résolveur refuse un repère incompatible. Une
cible expirée échoue avant la résolution physique.
Un offset frais dont la trajectoire rencontre un mur
échoue au balayage. Dans les deux refus de continuation,
le propriétaire confirme le freinage déjà admis. Ces
essais qualifient le suivi de ce point dans les bancs
de locomotion. Le pas, l'accélération du repère, les
limites du corps et les obstacles peuvent augmenter
l'écart ou empêcher la phase suivante.
Les trois nouvelles catégories et 21 régressions
passent sous Windows et Linux. Les trois nouveaux
cas passent sous ASan/UBSan. Le formatage et le
nommage de l'unité de test modifiée sont conformes.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="observed-target-trail"></a>

## Suivi de la trace d'une cible — T25r

TRAIL compose `resolveSteeringTrail` et `rgn.rendezvous`
sans avance. La fenêtre immuable de l'hôte contient des
positions du monde et des dates strictement croissantes
dans un même repère versionné. Le dernier échantillon
doit correspondre à l'epoch d'évaluation. La révision
de la fenêtre identifie l'observation de sortie.

`distanceBehind` est une longueur positive mesurée
le long des segments depuis la tête de la trace.
`maximumAge` borne l'âge du premier point en unités
de temps. `maximumSegmentLength` borne chaque segment
et `maximumSamples` borne la fenêtre entière. L'hôte
recommence sa fenêtre en cas de téléportation ou de
discontinuité connue. Une trace trop courte, périmée,
discontinue ou hors quota ne produit aucune cible.

Le résolveur remonte les segments, ignore ceux de longueur
nulle et interpole le point demandé. Sur un sommet,
la tangente va vers les échantillons plus récents.
La vitesse d'avancement de la tête, fournie par l'hôte
en longueur par unité de temps, fixe la vitesse le long
de cette tangente. Une tête arrêtée donne une cible à
vitesse nulle. Le résultat instantané possède sa position
et sa vitesse. À la phase suivante, il faut une nouvelle
fenêtre dont la tête est à l'epoch courant.

Le résolveur consomme un crédit de base puis réserve
un crédit par échantillon pour valider toute la fenêtre.
Pour N points, il travaille en O(N) avec O(1) mémoire
locale, sans allocation ni trace conservée. La normalisation
du segment sélectionné réutilise la mise à l'échelle de
`Vec3::unit`, y compris pour des longueurs subnormales.
L'échantillonnage hôte et le balayage restent à part.

Reynolds suit un point derrière le leader. Nestlinger,
Rumetshofer et Solmaz utilisent un historique borné pour
estimer le chemin déjà parcouru. Coulter sélectionne une
cible sur un chemin échantillonné et décrit l'écart possible
entre cette cible et le mouvement. L'offset selon le cap
peut pointer hors de la trace après un virage. Le suivi de
route complet peut préserver les passages obligatoires
et les actions de locomotion. Ici, l'hôte déclare une trace
et le builder vérifie la trajectoire du corps qui la suit.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Nestlinger et al., Leader-Based Trajectory Following](https://doi.org/10.3390/electronics11121866) ·
[Coulter, Pure Pursuit Path Tracking](https://publications.ri.cmu.edu/implementation-of-the-pure-pursuit-path-tracking-algorithm)

Les bancs Ground et Volume suivent deux segments
perpendiculaires, avec un virage horizontal au sol et une
montée en Volume. La cible de suivi reste sur le segment
précédent après le virage de la tête. Seize phases de
0,5 unité de temps sont balayées sous le même propriétaire.
Dans les deux bancs, l'écart maximal mesuré aux frontières
vaut 0,353553 unité de longueur au virage. L'écart final
vaut 0,000178 en position et 0,000520 en vitesse. Ce
suivi local peut s'écarter du segment entre deux observations.
Un mur refuse la proposition avant publication. Un point
expiré refuse la continuation et le reçu confirme l'arrêt
selon le repli déjà admis.
Les cinq nouvelles catégories et 23 régressions passent
sous Windows et Linux. Les cinq nouveaux cas passent
sous ASan/UBSan. Le formatage et le nommage des quatre
unités et deux en-têtes modifiés sont conformes.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="compound-body-search"></a>

## Corps composés en translation — T18a/D73

`MovementSearchSpace` prépare chaque transition proposée avant de la
transmettre au solveur. Le modèle applique les contraintes déclarées sur
la trajectoire. Le monde hôte valide le corps identifié dans la demande,
les contacts et le balayage sur toute la durée. Les états de recherche
portent la position, la vitesse vectorielle, le support et un état hôte
opaque. Les formes restent dans l'hôte sous la révision du monde.

La fixture reprend les formes locales attachées à un corps décrites par
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)
et [Box2D](https://box2d.org/documentation/md_simulation.html). Le contrôle
couvre le segment entier, suivant
[LaValle, §5.3.4](https://lavalle.pl/planning/ch5.pdf). À orientation
constante, la boîte de balayage d'une partie est la somme de la boîte
locale et de l'enveloppe du centre. Les translations monotones sur un
axe et les marges du corpus permettent de trancher les cas testés.
Une boîte englobante unique remplit le vide entre les parties.
Un volume précalculé dépendrait des trajectoires et des révisions.
Le contrôle de P boîtes contre un obstacle coûte **O(P)** en travail et
**O(1)** en scratch hors requête de bornes du modèle. L'hôte stocke les
boîtes une seule fois, avec un crédit de travail par partie examinée.

Sur la même topologie et avec le même modèle, la seconde boîte force
un détour de trois phases (coût 8 contre 2 en direct). Quand l'obstacle
est dans l'espace entre les boîtes, le direct reste possible. La boîte
fusionnée choisit le détour. La hauteur seule change également le choix
en volume et la limite de vitesse seule change le choix sur support.
La première commande est proposée par l'autorité après préparation.
Une révision périmée, un quota qui s'épuise pendant le balayage ou une
couverture limitée aux extrémités empêchent d'autoriser le mouvement.

Le corpus fixe les propositions d'un graphe hôte pour isoler le
contrôle physique avec support ou en espace libre. Les parcours
Ground/Volume natifs servent de régression distincte. Le
[balayage en rotation](#compound-body-rotation) a son propre corpus.
Studio conserve sa boîte de démonstration et l'intégration physique
Minecraft reste ouverte.

Les quatre catégories du corpus et trois régressions passent sur
Windows et Linux. Les quatre catégories passent aussi sous ASan/UBSan.
Le formatage et le contrôle du nommage de la nouvelle unité passent.
La [portée reproductible](../tools/test/DEVELOPMENT.md) reste limitée
aux chemins, à la préparation et à l'admission touchés.

<a id="ground-physical-levels"></a>

## Paliers Ground superposés — T18c/D77

Le maillage Recast du corpus conserve deux paliers qui se
recouvrent en projection. Le graphe des polygones garde les
connexions à l'intérieur de chaque étage. Le sampler hôte utilise
la hauteur du polygone pour identifier le support, puis transforme
la position de référence dans le repère déclaré. Deux ancres à
la même coordonnée horizontale gardent leurs hauteurs et identités
de support. L'assemblage du plan préserve ces états sans les
projeter sur le maillage. Voir
[Recast](https://recastnav.com/group__recast.html),
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) et
[LaValle](https://lavalle.pl/planning/ch5.pdf).

L'hôte refuse le changement de support pour la translation planaire.
Le modèle à gravité uniforme déclare le décollage et la réception.
Le validateur hôte impose une descente autour du bord du palier
haut. Il exploite la concavité verticale jusqu'au milieu, puis
une borne de dégagement horizontal sur la seconde moitié.
La descente directe au travers du palier est refusée. Cette
preuve analytique est en O(1) travail et mémoire pour les deux
surfaces, hors les deux appels de bornes de la trajectoire.
Elle porte sur le corps fixe et les modèles déclarés par ce
corpus. Voir [NASA Glenn](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/ballistic-flight-equations/)
pour la composante verticale sous gravité constante.

Le même plan et la même autorité composent la translation et
la descente. L'hôte intègre le mouvement à partir de sa pose
et de sa vitesse observées, puis déduit le support du point
d'arrivée avant l'impulsion de réception. La recherche A* dans
le repère Y et Dijkstra dans
le repère translaté à verticale −Z trouvent un coût 8. Dans les
deux cas, les observations attestent le décollage, la réception,
la position finale et la libération de la même autorité.
Un budget nul refuse la construction de source sans candidat
ni stockage supplémentaire. Un changement de révision du support
invalide le plan avant publication.

Le corpus distingue la descente au bord et la connexité du
maillage. Il couvre des paliers plats et un transfert descendant.
La [rampe et la marche](#ground-physical-relief) étendent la qualification.

Les quatre catégories et cinq régressions directes passent
sur Windows et Linux. Les quatre catégories passent aussi sous
ASan/UBSan. Formatage et nommage contrôlés. Voir la
[portée des tests](../tools/test/DEVELOPMENT.md).

<a id="ground-physical-relief"></a>

## Rampe et marche Ground — T18c/D78

La rampe du corpus monte de 0,5 unité par unité horizontale.
Le sampler projette les points du maillage sur le plan de
contact à l'intérieur du seuil configuré. Le point de
référence du corps tient compte du coin amont de sa face
inférieure. Le segment de repos à repos reste dans le
domaine convexe de la surface. Le provider rejette la rampe
au seuil de 15° et la construit à 45°. Sur ce même maillage,
les ancres sont éloignées de 8 unités à l'horizontale et de
8,94 unités dans l'espace. Une portée spatiale de 8,25
impose deux phases. Le profil de portée 16 en utilise une.
Les deux trajectoires intégrées suivent le plan avec la
vitesse tangentielle attendue.

Sur la marche d'une unité, le seuil de construction de 0,25
sépare les deux côtés et celui de 1,25 relie les polygones.
Sur le maillage connecté, le profil planaire et le profil
limité à une vitesse de décollage de 8 renvoient `noPath`.
Le transfert autorisé décolle à 8,5, franchit le riser et
atteint le support haut. La validation exige que la première
partie du mouvement reste en retrait du bord et que le
reste du mouvement reste au-dessus du plan haut. Elle
exploite la concavité de la trajectoire verticale. La
réception et la libération de l'autorité sont observées.
Sources sur le seuil du provider, les changements de contact,
la non-pénétration et la gravité constante. [Recast rcConfig](https://recastnav.com/structrcConfig.html),
[Tedrake](https://underactuated.mit.edu/contact.html),
[Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd2.pdf),
[NASA Glenn](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/ballistic-flight-equations/).

Ces preuves couvrent un corps aligné, une rampe affine
et une marche montée par transfert balistique. La preuve
locale du contact affine est en O(1). Celle du dégagement
du riser ajoute deux appels aux bornes du modèle, pour un
seul bord. Le comportement sur d'autres reliefs dépend du
modèle et des requêtes physiques fournis par l'hôte.

Les cinq catégories de la suite et les cinq régressions directes
passent sur Windows et Linux. Les cinq catégories passent aussi
sous ASan/UBSan. Format et nommage vérifiés. Voir la
[portée des tests](../tools/test/DEVELOPMENT.md).

<a id="compound-body-rotation"></a>

## Corps composés en rotation — T18a/D74

Un modèle hôte fait pivoter le corps autour de l'axe vertical,
à centre fixe et avec une vitesse angulaire nulle aux jonctions.
L'orientation est portée par l'état hôte. Le modèle vérifie les
maxima de vitesse et d'accélération angulaires du profil cubique.
La boîte décalée tourne avec le corps, suivant la cinématique de
S125. Une pose cardinale fournit le témoin exact d'un contact avec
le demi-espace obstacle. Sur le demi-tour opposé, la projection
de chaque boîte sur la normale donne une borne de dégagement sur
tout l'intervalle, conformément à S126. Des poses isolées peuvent
manquer ce contact, et une borne indépendante de l'angle recouvre
l'obstacle dans les deux sens. S127 décrit un risque similaire pour
les tests temporels approximatifs en rotation. Voir les
[sources S125–S127](research/refoundation_sources.md).

Les deux poses extrêmes sont libres avec les deux formes. Avec
la seule boîte centrale, la recherche retient le demi-tour de coût
2. La boîte décalée provoque un contact intermédiaire. Le détour
angulaire de coût 8 est alors retenu et admis, sur support et en
espace libre. Le modèle refuse séparément les dépassements de
vitesse et d'accélération. Si une borne chevauche l'obstacle et
qu'aucun contact ne peut être établi par la preuve de la fixture,
la validation retourne `unsupported` sans candidat.

Le contrôle coûte **O(P)** crédits et **O(1)** scratch pour
P boîtes et un demi-espace, en plus de la préparation du modèle.
Ce corpus analytique isole la validation et l'admission sur un
graphe hôte. Il ne réalise pas de commande dans un moteur
physique, et sa borne ne couvre pas la rotation 3D arbitraire.
Ground accepte déjà les variantes via le sampler et Volume via
ses variantes d'état. Les deux produisent des demandes pour la
même identité de corps. Studio utilise encore une boîte fixe pour
la planification et la validation du mouvement intégré. Les
essais natifs et Studio des formes multiples ont leur propre lot.

Les cinq catégories et les trois régressions directes passent sur
Windows et Linux. Les cinq catégories passent aussi sous ASan/UBSan,
avec format et nommage vérifiés. Voir la
[portée des tests](../tools/test/DEVELOPMENT.md).

<a id="ground-volume-transitions"></a>

## Transitions physiques Ground–Volume — T18d/D79

`JoinedMovementSource` compose deux sources statiques et leurs liens dirigés
explicites pour le builder commun. Ground apporte les états supportés du
sampler, Volume les états locaux de son graphe sparse. L'hôte fournit les
translations vers son repère physique, avec axes, unités et sémantique des
états communs. Les positions changent de repère. Vitesses, supports, états
hôtes et identité du corps sont préservés. Deux états aux mêmes coordonnées
gardent leurs identités. Un lien fournit les deux IDs composés, un modèle et
une durée. Les transitions natives et les liens sont tous préparés par le
même validateur de corps avant d'entrer dans la recherche.

Deux recherches séparées fixeraient les jonctions avant de pouvoir comparer
leurs coûts physiques. Une fusion par coordonnées masquerait les changements
de support et de vitesse. Les états de mode distincts suivent la formulation
hybride de [LaValle §7.3](https://lavalle.pl/planning/ch7.pdf). Les liens à
extrémités explicites s'inspirent de
[Detour](https://recastnav.com/structdtOffMeshConnection.html). La séparation du
lien et de la preuve physique suit la distinction entre validation d'état et de
mouvement d'[OMPL](https://ompl.kavrakilab.org/stateValidation.html).

L'hôte possède une table immuable triée par état sortant. Pour L liens et K
liens sortants, la validation structurale coûte **O(L)** et leur recherche
**O(log L + K)**, hors appels enfants et préparation physique. La composition
garde **O(1)** données et scratch en plus de la table et des ressources déjà
détenues par les enfants. Les IDs enfants ont 62 bits, les deux bits de tag
séparent les sources et les actions de lien. `describe` retrouve le même lien
par ordinal et résout les deux états canoniques. Le même crédit couvre tous
les appels et une révision enfant invalide la vue entière.

Le corpus relie deux plateformes Recast disjointes par un départ déclaré,
une proposition du Volume natif et une réception déclarée. Il intègre le
profil cubique par sa base de Hermite, indépendamment de l'échantillonneur
du modèle, et dérive les supports des poses observées. Le parcours dure huit
secondes simulées. La vitesse verticale est non nulle aux deux jonctions
en air et le même propriétaire contrôle les cinq phases jusqu'à la libération
sur le support final. Le balayage d'une boîte fixe refuse un obstacle de
décollage. Le corpus contrôle aussi les positions coïncidentes sans lien,
le repère translaté, `missingData`, les révisions et les quotas.

La composition initiale est sortante et statique pour A*/Dijkstra. Elle
utilise des translations en double et exige un repère dont la résolution
suffit au mouvement. Le [transport cardinal](#mixed-frame-movement) étend
cette base aux axes différents. Le [join révisable](#mixed-revisable-source)
étend la composition à la réparation.

**Validation.** Les cinq catégories et neuf régressions directes passent
sur Windows et Linux. Les cinq catégories passent sous ASan/UBSan Linux.
Les consommateurs des deux SDK installés compilent, lient et exécutent le
contrôle des IDs composés. Le nommage couvre les trois unités modifiées et
le nouveau header. Voir la [portée des tests](../tools/test/DEVELOPMENT.md).

<a id="mixed-revisable-source"></a>

### Réparer une jonction entre Ground et Volume — T146

`JoinedMovementSource::buildRevisable` reçoit la table des liaisons et
un index d'ordinaux trié par cible puis ordinal. Leur propriétaire
les conserve immuables avec les deux sources enfants. La présence
délègue au port de l'état. L'adjacence entrante reproduit le même
arc, son action, son orientation et sa demande physique. Une
source statique avec liaisons refuse l'adjacence entrante sans index.
Le contrôle de l'index coûte O(L) crédits et O(1) espace de travail
pour L liaisons. L'index partagé prend O(L) octets et les appels
coûtent O(log L + K) pour K liaisons incidentes, hors requêtes aux
sources enfants, états canoniques et validation physique.

Une session garde le join et change son snapshot de planning.
L'hôte publie les deux extrémités des arcs dont le résultat
physique a changé. Une liaison obstruée reste dans la table, mais
la validation retire son arc du graphe de recherche. Un changement
de topologie canonique, de repère ou d'ordinal exige un redémarrage explicite.
La réparation réutilise la session et son autorité d'exécution
existantes. Le monde d'exécution reste distinct du snapshot.

Indexer les deux sens évite de parcourir tous les liens lors
de chaque requête entrante. Réparer les deux domaines indépendamment
fixerait les correspondances avant de comparer les trajets. Une
recherche fraîche sert de référence de coût. Le choix de l'arc
garde le contrôle du corps et du mouvement de chaque passage.
[Koenig et Likhachev](https://www.cs.cmu.edu/~motionplanning/papers/sbp_papers/integrated3/koenig_dstarlite_aaai02b.pdf) ·
[Detour](https://recastnav.com/structdtOffMeshConnection.html) ·
[LaValle](https://lavalle.pl/planning/ch14.pdf).

Les 17 contrats du join passent sous Windows et Linux. Le banc
natif ferme un départ et retrouve un autre passage Ground–Volume
avec LPA*, D* Lite et D*. Le coût réparé concorde avec Dijkstra
sur le monde fermé, puis retrouve le coût initial à la réouverture.
Le reçu inconnu empêche une nouvelle admission. Après le reçu
d'arrêt, l'exécution du détour atteint l'autre plateforme et
libère le corps à l'arrivée observée.

La [façade de session mixte du profil](build.md#java-mixed-revisable-profile)
utilise ce join et publie les IDs des deux transferts en C et Java.

<a id="planar-physical-navigation"></a>

## Navigation physique dans un plan 2D — T18e/D80

Le builder commun utilise le provider Ground natif pour une aire plane
triangulée autour d'un obstacle. L'hôte définit le plan local XZ et un seul
support. Le sampler construit les poses à partir des deux coordonnées
tangentes, et l'adaptateur refuse explicitement une ancre hors du plan,
y compris lorsque le départ et le but sont identiques. Les mouvements
conservent le même corps et l'autorité existante jusqu'à l'arrivée observée.

La qualification fixe l'orientation et utilise des rectangles 2D, avec les
configurations de translation correspondant à la partie plane de SE(2).
Le monde valide le balayage entier. Pour le cubique à vitesse nulle aux deux
extrémités, le lieu parcouru est le segment fermé entre les poses. Dilater
l'obstacle par les demi-dimensions du corps ramène la collision à deux
intervalles sur ce segment, en incluant le contact initial. Le calcul coûte
**O(B)** en temps et **O(1)** en scratch pour B obstacles rectangulaires,
hors requête des bornes du modèle. Le contrôle des bornes interdit également
une excursion normale entre deux poses autorisées.
[LaValle §4.2.1 et §4.3](https://lavalle.pl/planning/ch4.pdf),
[Box2D, balayage à orientation fixe](https://box2d.org/documentation/md_collision.html),
[OMPL, SE(2)](https://ompl.kavrakilab.org/classompl_1_1base_1_1SE2StateSpace.html).

Sur le même maillage et avec le même mouvement, l'agent étroit prend le
passage inférieur. L'agent large doit emprunter le passage supérieur, qui
prend plus de temps. L'intégration indépendante du modèle vérifie le support
et la vitesse à chaque observation. Un deuxième modèle produit un arc que
le monde refuse malgré ses deux extrémités dans le plan. Dijkstra rejoue le
trajet dans un repère translaté, avec le même refus d'arc. L'épuisement du
travail en recherche et la limite d'états à la génération ont leurs propres
statuts. Le premier échantillonnage à un mètre a effectivement rencontré le
plafond de 256 états. La fixture finale déclare un espacement de deux mètres
et 512 états, puis exerce séparément un plafond de deux états.

Une source 2D spécialisée pourrait s'appuyer directement sur les données
planes d'un hôte. La tranche utilise Ground pour conserver les ancres, le
support, le builder et les limites existants. Une tranche de Volume aurait
une topologie 3D à filtrer et des états sans support. L'échantillonnage
Ground et sa rasterisation limitent la couverture des passages étroits.
La validation qualifie le corps rectangulaire à orientation fixe et les
modèles déclarés de cette fixture. Elle laisse ouverts la rotation continue
en 2D, les autres empreintes et les cartes à plus grande échelle.

**Validation.** Cinq catégories et huit régressions directes passent sur
Windows et Linux. Les cinq catégories passent sous ASan/UBSan Linux.
Le corpus est couvert par le formatter et l'audit de nommage ciblé.
Voir la [portée des tests](../tools/test/DEVELOPMENT.md).

<a id="planar-coordinated-crossing"></a>

### Croisement coordonné de deux corps en 2D — T176 P04

Deux corps rectangulaires à orientation fixe suivent des segments
orthogonaux dans le même plan XZ. Les deux trajets sont valides dans
la géométrie statique. Leurs phases simultanées échouent à la preuve
continue avec `unsupported` et le motif `coverage`, avant toute prise
d'autorité. L'attente déclarée rend les deux phases suivantes admissibles.
À chaque pas, les observations conservent le plan, les empreintes
disjointes et l'horloge commune. Les reçus libèrent les autorités aux
points attendus. Un crédit de preuve nul refuse avant le premier effet.

Le témoin utilise les observations et empreintes de l'hôte planaire et
la même admission que Ground et Volume. Un oracle indépendant calcule
les positions du cubique de repos à repos et compare les empreintes aux
instants observés. Le noyau couvre l'intervalle entre ces instants.
L'ordre d'attente est fourni par le banc. Le [goulet](#coordination-slot-search)
exerce la sélection automatique des créneaux sur des routes déclarées.
Le croisement 2D fixe l'orientation et la forme des corps.
[LaValle, coordination de chemins](https://lavalle.pl/planning/node325.html) ·
[Stern et al., conflits et attente](https://arxiv.org/abs/1906.08291) ·
[Van den Berg et al., évitement local](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).

Les trois cas de croisement et les deux régressions de navigation 2D
passent sous Windows via CTest et sous Linux avec la commande de
compilation CMake existante et le noyau de l'arbre configuré. Le contrôle
de nommage Clang 22 parse l'unité modifiée sans diagnostic. Il couvre
41 fichiers et en laisse 662 hors du périmètre ciblé.
[Périmètre des tests](../tools/test/DEVELOPMENT.md).

<a id="mixed-frame-movement"></a>

## Raccord physique de repères cardinaux — T18f/D81

`CardinalRotation` représente les 24 permutations signées directes. Ground
réutilise cette valeur pour ses six verticales historiques. Chaque vue de
`JoinedMovementSource` peut déclarer trois directions locales et une origine.
La composition transforme un point par `R p + t` et une vitesse par `R v`.
Elle traite `state`, `expand` et `describe` avec la même convention, conserve
les IDs, et remet les demandes au modèle physique dans le repère commun. Le
support et l'état hôte opaque gardent leur identité et doivent déjà partager
la sémantique de ce monde. Le monde possède la gravité, le corps et les
obstacles. Il valide les enveloppes après la conversion des demandes.

Une rotation rigide générale ajouterait le calcul et la validation de la
base ainsi qu'une politique numérique pour ses erreurs d'orthogonalité.
Une conversion laissée à chaque consommateur du raccord disperserait les
conventions entre les callbacks de source. La permutation signée applique
exactement la rotation aux doubles finis et ne stocke aucune matrice par
état. Les trois composantes demandent **O(1)** temps et scratch, hors appels
enfants et préparation. Les axes répétés, indirects ou inconnus sont refusés.
Les résultats non finis donnent `numericRange`. La vue peut aussi fixer
l'erreur maximale par composante de l'aller-retour de la position, sans
allocation. Un champ vide conserve la vérification de finitude. La borne
ne mesure que cet aller-retour, avec les mêmes doubles que le pipeline.
[LaValle §3.2](https://lavalle.pl/planning/ch3.pdf),
[Eigen, points et vecteurs](https://libeigen.gitlab.io/eigen/docs-nightly/group__TutorialGeometry.html),
[REP 103, repères directs](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[Drake, transformations rigides](https://drake.mit.edu/doxygen_cxx/classdrake_1_1math_1_1_rigid_transform.html).

Le Volume d'essai tourne les axes par `(x, y, z) → (-z, x, -y)` et déplace
son origine par rapport au sol. La vitesse locale d'entrée sur X devient
verticale dans le monde. La recherche retient les cinq phases natives et
explicites attendues. Une intégration indépendante confirme les vitesses aux
deux jonctions et la réception observée sous la même autorité. Un obstacle
monde bloque le départ lorsque le corps traverse le lien. Les tests contrôlent
les 24 rotations, la convention de Ground, le rejet d'une perte de résolution
à grande origine, l'identité d'action et l'invalidation de la vue après
révision. Les [angles non cardinaux](#noncardinal-movement-frames)
sont qualifiés séparément. Les extensions hôtes opaques conservent
leur sémantique déclarée par l'hôte.

**Validation.** Les seize cas ciblés passent sur Windows et Linux, dont les
trois nouvelles catégories. Cinq cas passent sous ASan/UBSan Linux. Les
deux consommateurs des SDK installés vérifient la valeur publique de
rotation et les IDs composés. Format et nommage sont vérifiés sur les
quatre unités et les deux headers publics concernés. Voir la
[portée des tests](../tools/test/DEVELOPMENT.md).

<a id="noncardinal-movement-frames"></a>

## Repères rigides non cardinaux des sources de mouvement — T60

`RigidRotation` accepte les rotations cardinales existantes et les
quaternions finis non nuls. Les composantes du quaternion sont ramenées
à une échelle commune avant de calculer sa norme au carré. La matrice
est construite une fois par valeur. Le transport applique la rotation
et la translation aux points, et la rotation aux vitesses. Le transport
inverse utilise la transposée. Pour un repère général, la vue exige
deux bornes d'erreur locales explicites, en unités de longueur et
de vitesse. Elle mesure les aller-retour sur les valeurs binary64
utilisées par le raccord. Le modèle physique valide les états convertis
et les enveloppes dans le monde commun.

La vue directe et la fenêtre régionale partagent la même conversion
pour les états, les propositions et les actions retrouvées. Le provider
livre des bornes d'ancrage déjà exprimées dans le monde commun. La
fenêtre garde les baux des sources et la vue garde le repère. Les
paramètres d'acquisition restent temporaires. Le calcul et le stockage
du transport sont O(1) par état et par vue respectivement. Les lectures
des sources et la validation physique ont leurs propres coûts.

Une matrice ouverte à l'hôte demanderait une politique de validation
de l'orthogonalité et du déterminant. Calculer depuis le quaternion
à chaque état réduirait la taille du repère et augmenterait le travail
de transport. Le chemin cardinal conserve les sélections et changements
de signe exacts. L'orientation des corps en mouvement reste une
responsabilité du modèle physique. [LaValle](https://lavalle.pl/planning/ch3.pdf) ·
[Drake](https://drake.mit.edu/doxygen_cxx/classdrake_1_1math_1_1_rotation_matrix.html) ·
[Shewchuk](https://people.eecs.berkeley.edu/~jrs/papers/robustr.pdf)

Le banc utilise la rotation autour de Y de cosinus 3/5 et sinus 4/5.
Il construit le trajet Ground–Volume–Ground avec les positions et
vitesses attendues dérivées séparément. L'hôte intègre la trajectoire
et vérifie les deux jonctions non stationnaires sous le même propriétaire.
Le même raccord alimente une fenêtre régionale. Les cas négatifs
couvrent l'obstacle après conversion, les quaternions invalides, une
perte de position et une erreur de vitesse au-delà de leurs bornes.
Un autre oracle vérifie un quaternion aux quatre composantes non nulles.

| Même trajet et mêmes états aux jonctions | Crédits de préparation | Pic PMR du trajet hors fixture (o) |
| --- | ---: | ---: |
| Repère cardinal | 1 902 | 2 936 |
| Repère non cardinal | 1 902 | 2 936 |

Les deux plateformes produisent les mêmes compteurs. La voie générale
effectue deux produits matrice-vecteur à l'aller et deux au retour.
Les crédits comptent le travail de préparation, indépendamment du
nombre d'opérations par transport. Une permutation occupe 3 octets
et la valeur capable de représenter les deux voies en occupe 80.
La fenêtre régionale mesure 80 octets de baux sous quota, 744 octets
de contrôle fixe et 19 crédits de chargement sur ce banc.

Les 69 tests natifs et les 63 régressions Studio ciblés passent sur
Windows et Linux. Les six cas instrumentés passent sous ASan/UBSan.
Les deux consommateurs des SDK installés compilent et appellent la
nouvelle API. Le format et les huit fichiers C++ modifiés passent
les contrôles du dépôt. [Périmètre des tests](../tools/test/DEVELOPMENT.md)

<a id="oblique-movement-ports"></a>

### Transitions observées avec un repère Volume oblique — T174 P01

La qualification dimensionnelle passe les cinq témoins initiaux sur
Windows et Linux x64. Ils couvrent les empreintes en plan, la projection
dans un repère translaté, les paliers et le relief, et une jonction mixte
sous rotation autour de la verticale. [Matrice T148](build.md#dimensional-qualification).

Le trajet Ground–Volume–Ground ajoute le quaternion `(1, 2, 3, 4)` au
repère Volume. Les deux ports mondiaux et leurs vitesses non nulles restent
ceux du trajet de référence. L'oracle obtient les coordonnées locales par
produit de quaternions rationnel indépendant, en appliquant la translation
aux positions et la rotation seule aux vitesses. Les bornes du banc restent
de `1e-10` en position et `1e-12` en vitesse. Appui, état hôte, raccord exact
entre phases et identité de l'autorité sont vérifiés séparément jusqu'à
l'arrivée. Un obstacle bloque la transition avant l'ouverture de l'exécution.

La fenêtre régionale et les requêtes du DSL avec extrémités typées
réutilisent le même repère. Les régressions cardinales et les refus de
perte numérique passent avec la sélection de cinq CTests sur chaque OS.
Le trajet dans ce banc utilise 1 902 crédits et un pic PMR de 2 936 octets
au-dessus de la fixture, comme les deux autres repères du même scénario.
La fenêtre mesure 80 octets de baux et 19 crédits de chargement. Le corps
du banc conserve son orientation physique dans le monde commun. Sa
rotation en mouvement relève d'un témoin distinct.

Les ancres rationnelles et l'oracle indépendant contrôlent la conversion.
Comparer deux transports produits par RGN avec les mêmes formules pourrait
laisser une erreur commune aux deux. Incliner le monde physique entier
ferait varier aussi les appuis et la gravité de l'hôte dans cette comparaison.
[LaValle, transformations](https://lavalle.pl/planning/ch3.pdf),
[Drake, rotation et inverse](https://drake.mit.edu/doxygen_cxx/classdrake_1_1math_1_1_rotation_matrix.html),
[Detour, extrémités de liaison](https://recastnav.com/structdtOffMeshConnection.html).
L'audit de nommage de l'unité couvre 41 fichiers sans diagnostic,
avec 662 hors portée. Clang-format 22.1.8 vérifie les 703 fichiers concernés.

<a id="physical-dimensions-qualification"></a>

### Qualification physique des dimensions et des jonctions — T174 P03

U03, U07, U19–U22 et D07. La [matrice dimensionnelle](build.md#dimensional-qualification)
couvre le plan 2D et ses empreintes, les appuis étagés et les franchissements
2,5D, puis les détours physiquement préparés en 3D. Le
[repère Volume oblique](#oblique-movement-ports) exerce les deux ports et
la [rotation sur un axe oblique](#oblique-body-attitude) exerce le corps
dans une phase Volume. Le dernier témoin relie les deux ports à une pose
hôte fixe non nulle sous le même propriétaire d'exécution.

Le modèle garde cette identité dans les états de départ, d'arrivée et
dans l'échantillon intérieur contrôlé par l'hôte. Le validateur résout
l'enveloppe du corps dans le monde physique, puis vérifie son balayage
complet. Les deux reçus aux ports conservent pose, vitesse et état d'appui.
L'arrivée confirme la libération de l'autorité. Un obstacle au départ
interdit de préparer le trajet. Déduire la pose du repère du provider
ferait dépendre le corps de la représentation de la géométrie. La pose du
témoin est fixe ; la pose variable relève du modèle et de l'actionneur
fournis par chaque hôte.
[LaValle, transformations du corps](https://lavalle.pl/planning/ch3.pdf),
[ROS REP 103, repères et rotations](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[FCL, validation continue](https://github.com/flexible-collision-library/fcl).

Windows et Linux x64 passent chacun cinq contrats noyau (ports, refus
numériques, régression cardinale, fenêtre régionale et DSL) et cinq
contrats Studio (lacet Ground, lacet Volume, refus orientés, trajets
mixtes et refus mixtes). L'hôte Studio accepte le lacet par domaine. Le
profil mixte avec contrôle du lacet est refusé avant publication ou
commande et conserve la scène et la pose observées. Cette combinaison
et les actionneurs supplémentaires restent des capacités à implémenter
chez les hôtes qui les déclarent. Les cinq témoins initiaux de T174 P01
repassent également sur les deux plateformes. L'audit de nommage des
deux unités modifiées passe sans diagnostic. Leurs bases ciblées laissent
respectivement 662 et 645 fichiers hors périmètre.
[Périmètre des tests](../tools/test/DEVELOPMENT.md).

<a id="long-distance-baseline"></a>

## Référence de longue distance sous quotas — T19a/D85

Le builder natif recherche puis prépare un déplacement à travers un couloir
de 12 unités de large, avec une porte tous les 16 et une ouverture alternée.
Ground rasterise le support avec un pas de 0,5. Volume garde une cellule
minimale de 2 et augmente la profondeur de l'octree avec la longueur. La
demi-largeur du corps vaut 0,25, la portée locale 12 et la durée d'une phase
2 dans ce corpus. Le modèle part et arrive au repos. Le monde contrôle le
balayage de la boîte dans chaque phase. Un oracle indépendant vérifie le
côté et le dégagement à chaque porte, la continuité et la longueur du détour.

| Provider | Portée | Distance préparée | Phases | États vus | Crédits de recherche | Pic requête (o) | Recherche et préparation (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 64 | 68,460 | 7 | 225 | 312 969 | 47 480 | 126,5 |
| Ground | 128 | 137,446 | 13 | 453 | 864 223 | 86 616 | 258,9 |
| Ground | 256 | 275,418 | 25 | 909 | 2 590 539 | 164 888 | 571,4 |
| Ground | 512 | 551,363 | 49 | 1 821 | 8 538 403 | 322 328 | 1 286,7 |
| Volume | 64 | 94,828 | 25 | 66 | 61 682 | 11 712 | 13,2 |
| Volume | 128 | 190,828 | 49 | 130 | 136 314 | 22 848 | 28,8 |
| Volume | 256 | 382,828 | 97 | 258 | 294 970 | 45 120 | 61,6 |
| Volume | 512 | 766,828 | 193 | 514 | 630 506 | 89 664 | 131,2 |

Médianes de trois passages séquentiels, GCC 13.3 Debug sous Linux/WSL,
Ryzen 7 7735HS. Les compteurs sont identiques entre répétitions. Les
deux providers proposent des graphes et des résolutions différents.
Les temps et la croissance se lisent par provider. Les octets sont
les demandes PMR, avec ressources distinctes pour géométrie et requête.
Le RSS, les entrées du monde et le scratch de l'oracle ne figurent pas
dans le pic de requête. À 512, Ground garde 34 240 octets de géométrie
après un pic de 878 764, et Volume garde 24 360 après un pic de 37 136.
Les médianes de construction/génération sont respectivement 40,8/1,36 ms
et 5,14/0,030 ms. La séquence finale occupe 14 504 et 57 128 octets.

Les captures optées `perf cpu-clock:u` à 199 Hz comptent 896 échantillons
Ground et 241 Volume, sans échantillon perdu. Les piles de Ground incluent
l'expansion de la source dans 82,6 % du poids et `prepareMovement` dans
67,6 %, avec recouvrement. Volume inclut les visites de l'octree dans 71,8 %
du poids. À 512, Ground effectue 137 757 contrôles du corps (322 808 crédits
comptés par l'hôte). Avec N états et une seule option, le balayage des
destinations charge déjà `2*N-1` crédits par expansion avant ces contrôles.
Le filtrage spatial réduit ce travail de parcours. Le profil montre aussi
le poids du modèle physique parmi les propositions restantes.

Le graphe monolithique reste la référence de parité et conserve le chemin
entier. Des tuiles bornent la construction locale, avec identification et
couverture explicites des raccords. Une abstraction hiérarchique borne le
détail à raffiner mais la sélection des ports peut modifier le chemin et
son coût. Un arbre de géométrie creuse réduit la résidence du monde sans
borner celle du chemin préparé. La prochaine tranche vise d'abord les
propositions Ground, avec une cible de deux fois moins de crédits de
recherche à 512 et la même validation physique. Le chargement à la demande,
le raffinement et l'exécution d'un trajet de cette longueur restent ouverts.
[Detour, maillage tuilé](https://recastnav.com/DetourNavMesh_8h_source.html),
[Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

Les quatre catégories vérifient Ground, Volume, la couverture et les
ressources. Une porte fermée donne `noPath`, une couverture Volume manquante
donne `missingData`, et les quotas de travail et de mémoire ont chacun leur
refus. Les quatre catégories et six régressions passent sous Windows et
Linux. Les quatre catégories passent sous ASan/UBSan Linux. Formatage et
nommage de l'unité contrôlés. Le pilote opté inclut 512 et écrit sur stdout.
CSV, piles et FlameGraphs occupent ensemble moins de 1 Mio dans l'arbre
de validation existant. Voir la [portée des tests](../tools/test/DEVELOPMENT.md).

<a id="ground-proposal-index"></a>

## Index spatial des propositions Ground — T19b/D86

La source construit un arbre de boîtes englobantes sur des blocs de huit
IDs consécutifs. La génération par polygone donne des groupes spatialement
proches. Les ancres restent à leurs positions et dans l'ordre hôte. L'arbre
implicite traverse les blocs dans l'ordre canonique dans les deux sens, sans
table d'arêtes ni permutation. Le calcul de distance d'origine vérifie les
états des blocs restants et chaque durée conserve sa portée déclarée.
Les variantes de vitesse, support et posture restent des états distincts.

Pour N états et L feuilles, la construction facture O(N+L) visites et
retient exactement 2L−1 boîtes sous le quota de la source. La requête
consomme un crédit par boîte visitée et par état examiné, plus les choix
auxquels l'état peut prétendre. Elle n'alloue aucune mémoire d'index et
utilise une pile O(log L). Pour V boîtes visitées, S états examinés,
R états dans la portée maximale et C choix, le travail hors modèle et
validation vaut O(V+S+R*C). Un ordre dispersé ou une portée couvrant le
monde peut conduire au pire cas O(N+N*C). La feuille est un format interne.

Un bloc écarté a une séparation par axe dont la moitié dépasse encore
la portée maximale. Cette marge arithmétique garde les tests près de la
frontière dans la norme d'origine. Si l'étendue peut faire déborder la
distance entre deux états, la source conserve le parcours linéaire pour
renvoyer `numericRange` dans l'ordre attendu. Aucune borne du nouvel index
ne vaut validation d'une trajectoire. Les quotas peuvent interrompre la
construction ou la traversée, et les révisions sont contrôlées avant et
après les rappels de proposition.

Un tri par axe ou le BVH des voisins obligerait à retrouver l'ordre des
IDs. Une grille fixe demanderait une résolution et une conversion en
cellules. L'index réutilise les boîtes et les ressources du noyau. Il ne
partage pas le contrat des observations, spécifique au voisinage.
[Bentley](https://cs.wmich.edu/gupta/teaching/cs6310/lectureNotes_cs6310/kdtree-bentley.pdf),
[Samet](https://cs.umd.edu/~hjs/pubs/SameCSUR84-ocr.pdf),
[Guttman](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf),
[norme libstdc++](https://raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-13.3.0/libstdc++-v3/include/c_global/cmath).

| Portée Ground | Crédits D85 → D86 | Pic requête D85 → D86 (o) | Recherche et préparation D85 → D86 (ms) |
| ---: | ---: | ---: | ---: |
| 64 | 312 969 → 276 405 | 47 480 → 50 216 | 126,5 → 123,6 |
| 128 | 864 223 → 605 485 | 86 616 → 92 040 | 258,9 → 254,0 |
| 256 | 2 590 539 → 1 266 190 | 164 888 → 175 784 | 571,4 → 564,1 |
| 512 | 8 538 403 → 2 591 958 | 322 328 → 344 168 | 1 286,7 → 1 062,9 |

À 512, la recherche utilise 69,6 % de crédits en moins. Les 455 boîtes
ajoutent 21 840 octets à la source en une allocation, environ 12 octets
par état et 6,8 % du pic de requête. La génération passe de 8 397 à 10 445
crédits. Les 1 821 états vus et les 137 757 contrôles physiques restent
identiques. À toutes les portées, les longueurs, phases et compteurs
physiques correspondent à D85. Les compteurs Volume restent identiques.

Les temps sont des médianes de trois répétitions, dans le même arbre
GCC Debug sous WSL. La médiane Ground à 512 baisse de 17,4 %. Celle de
Volume, témoin inchangé, varie de 131,2 à 122,7 ms. Les deux captures
optées reprennent `cpu-clock:u` à 199 Hz et des piles DWARF de 4 Kio.
Elles totalisent 826 échantillons Ground et 259 Volume, sans perte
signalée. `prepareMovement` est présent dans 75,4 % du poids Ground
contre 67,6 % en D85. Cette part inclut les appels sous la traversée
de l'index et renseigne sur le coût restant du contrôle physique.
Les CSV, piles et SVG optés occupent ensemble moins de 1,4 Mio.

**Validation.** L'oracle exhaustif compare en ordre les propositions
et `describe` dans les deux sens, avec variantes colocalisées et portées
limites. Les autres cas vérifient le débordement, le quota, l'arrêt et
les révisions. Les quatre catégories et 22 régressions passent sous
Windows et Linux. Sept exécutions ciblées passent sous ASan/UBSan.
Formatage et nommage sont vérifiés. Le banc utilise un monde déjà fourni
et prépare encore tout le chemin. Le chargement régional et le
raffinement restent à qualifier. Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="ground-proposal-gap-threshold"></a>

### Seuil axial calculé une fois par requête Ground — T132

L'index compare les écarts axiaux à un seuil préparé une fois
par requête. En binary64, le double exact de la portée normale
conserve la décision de l'ancienne division par deux. Sous la plage
normale, le premier flottant suivant le double est conservé si sa
moitié s'arrondit encore dans la portée. Une portée trop grande pour
être doublée sature au maximum fini, car les écarts indexés sont finis.
Les comparaisons s'arrêtent au premier axe séparateur. La distance
exacte, l'ordre des offres, les actions et les rappels restent ceux
du contrat Ground.
[Goldberg, arrondi et sous-normaux](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[WG14 N1570, flottant représentable suivant](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) ·
[Guttman, rejet de boîtes](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf).

Pour V boîtes visitées et L feuilles, la préparation du seuil
coûte O(1). Le parcours reste en O(V) hors états et rappels,
avec une pile O(log L) et les mêmes allocations. Le banc isolé
effectue 49 152 requêtes sur 512 états pour chaque densité. Les
états examinés sont dérivés de la géométrie des feuilles et les
choix d'un oracle linéaire hors chronométrage. Les boîtes sont
déduites du solde des crédits. Le puits garde un témoin d'ordre
sans allouer de trajectoire et sans valider la physique.

| Corpus isolé | Boîtes visitées | États testés | Choix testés | Offres | Crédits |
| --- | ---: | ---: | ---: | ---: | ---: |
| Espacé | 814 080 | 1 167 360 | 1 032 192 | 995 328 | 3 013 632 |
| Dense | 2 743 296 | 9 498 624 | 14 213 376 | 10 935 552 | 26 455 296 |

Les compteurs, le témoin d'ordre et les octets sont identiques
entre versions sur les deux systèmes. Chaque source isolée
retient 43 088 octets et son pic de construction est de 55 424
octets. Le rejeu physique régional garde ses 256 transferts à
32 passages, le verdict du plafond standard, les crédits et le
pic PMR hôte de 433 264 octets.

Les durées ci-dessous sont les médianes et étendues en millisecondes
de cinq processus par version, en Debug MinGW et GCC sous WSL.
Le rejeu Studio utilise une géométrie différente du banc isolé et
inclut construction, recherche, validation physique et reçus.
Les deux mesures ne donnent pas le temps de validation par soustraction.

| Plateforme et banc | Référence | Seuil unique |
| --- | ---: | ---: |
| Windows, espacé | 256,2 [246,5–266,0] | 210,5 [198,7–214,5] |
| Windows, dense | 2 373,3 [2 258,6–2 427,6] | 1 964,1 [1 948,0–1 970,1] |
| Linux, espacé | 208,2 [197,2–236,8] | 167,1 [151,7–207,8] |
| Linux, dense | 1 766,8 [1 650,1–1 891,4] | 1 485,1 [1 388,5–1 697,4] |
| Windows, Studio | 4 505,9 [4 467,0–4 982,2] | 4 181,5 [4 137,7–4 373,4] |
| Linux, Studio | 3 394,3 [3 299,6–3 465,0] | 3 637,9 [3 543,3–4 097,8] |

Les bancs isolés réduisent leurs médianes de 16 à 20 %. Studio
gagne 7,2 % dans le lot Windows. Le premier lot Linux mesure
une hausse de 7,2 %. Le contrôle Linux alterne ensuite les deux
binaires sur le même cœur après échauffement, avec sortie et
compteurs identiques. Les cinq écarts CPU appariés vont de
−16,7 % à +8,3 % pour une médiane de −5,1 %. Ils restent trop
variables pour conclure au gain ou à la régression de bout en
bout sous Linux. Les mesures ne qualifient pas un build Release.
[Mesures et commandes reproduites](evidence/t132-ground-proposals.zip) ·
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/).

Les 15 contrats Ground et quatre cas Studio ciblés passent sous
Windows et Linux. Les cinq catégories de propositions passent
sous ASan et UBSan Linux. L'oracle couvre l'ordre, la révision,
les ressources et les portées limites, dont les sous-normales et
la saturation. Le formatage et le nommage ciblé Linux passent.
[Périmètre des tests](../tools/test/DEVELOPMENT.md).

<a id="ground-shared-sample-set"></a>

### Table Ground immuable et vues ancrées — T65

`buildGroundSampleSet` échantillonne les variantes et construit
l'index sous quota partagé. `buildGroundMovementView` possède les
ancres exactes, les choix de mouvement et l'identité du corps.
L'hôte atteste la compatibilité des politiques d'offre. Chaque
vue garde le contrôle de révision de son propre sampler et
de la table. La limite d'états couvre l'ensemble. Les octets
privés et ceux de la table relèvent de deux propriétaires.

L'oracle compare tous les états, les propositions ordonnées,
les actions entrantes et leur décodage. Il exerce les variantes
au même point, les quotas, les révisions distinctes et le
refus numérique dans le même ordre avec des ancres extrêmes.
La dernière vue libère la table.

Sur 134 offres échantillonnées et deux ancres, la source
individuelle demande 20 144 octets et 365 crédits à construire.
La table demande 20 016 octets et 356 crédits. Chaque vue
demande 272 octets et 9 crédits. Les mêmes consultations
consomment 56 208 crédits avec la source individuelle et
55 604 avec la vue. Le gain de résidence commence à deux vues.
Les octets correspondent aux allocations demandées au PMR.
[Périmètre des tests](../tools/test/DEVELOPMENT.md) ·
[Detour](https://recastnav.com/classdtNavMeshQuery.html) ·
[Botea et al.](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Pivtoraiko et al.](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf)

<a id="regional-movement-window"></a>

## Fenêtre de chargement pour un passage — T19c/D87

`RegionalMovementWindow` demande explicitement deux sources par identité
et révision. Le fournisseur hôte peut construire leur détail dans le
quota PMR commun ou partager des données immuables déjà comptabilisées
chez lui. La fenêtre garde les dépendances des sources, le port dirigé
et le raccord `JoinedMovementSource`. Les références du raccord sont
retirées avant les régions et la ressource du chargement. Les états
locaux des ancres et du port sont résolus dans le repère commun, avec
vitesse, support et état hôte préservés. Les bornes déclarées vérifient
ces points. Le monde hôte vérifie le corps sur la trajectoire entière.

La composition fait deux acquisitions et au plus quatre résolutions
d'état, avec O(1) travail et stockage de métadonnées hors coût des
fournisseurs, sources et allocations. Elle ne parcourt pas les états
de la région. La mémoire temporaire des résolutions d'ancres est libérée
après chaque appel. Les octets chargés, le pic et le contrôle fixe sont
reportés séparément. Un échec détruit les acquisitions partielles et
conserve les crédits déjà débités. `missingData`, `stale`, `workLimit`
et `memoryLimit` restent distincts. Un port absent n'offre aucune
transition entre les deux sources. Avec deux sources connues, le
solveur peut conclure `noPath` sur cette fenêtre.

Le maillage tuilé motive les références locales et leur identité de
région. Le raffinement par raccords sépare la sélection globale et la
préparation locale. La géométrie creuse garde son propre repère et son
stockage. L'assemblage évite de charger tous les détails pour vérifier
un port, et réutilise le solveur et le validateur existants.
[Detour](https://recastnav.com/DetourNavMesh_8h_source.html),
[Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

Le corpus qualifie le passage préparé, les refus de couverture, les
révisions et la libération de la mémoire sous quotas. Le parcours natif
Ground–Volume vérifie le raccord à vitesse non nulle dans un repère
translaté et tourné. Le plan emprunte encore cette fenêtre pendant la
préparation. L'admission protégée contre une révision postérieure,
le relais sur reçu physique et la résidence sur plusieurs passages
restent à intégrer dans l'étape suivante de T19c.

Les cinq catégories et onze régressions directes passent sous Windows
et Linux. Les cinq catégories passent aussi sous ASan/UBSan. Les deux
consommateurs des SDK installés vérifient le lien de la nouvelle API.
Formatage et nommage vérifiés. Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="regional-movement-execution"></a>

## Exécution et libération d'une fenêtre — T19c/D88

`NavigationBuilder::buildRegional` consomme la fenêtre et déduit les
états canoniques dans le repère commun. Il réutilise la recherche et la
préparation du plan statique. Le fournisseur de fenêtre sélectionne ses
modèles sous le contrat des sources avancées. Le plan transfère la
fenêtre avec la séquence à l'unique `MovementExecution`. Les révisions de la fenêtre
et du monde conditionnent l'admission. Chaque commande régionale de
mouvement porte la révision du raccord. L'hôte doit la contrôler
atomiquement avec le corps, l'observation et le propriétaire, puis
l'indiquer dans le reçu appliqué. Le reçu d'interruption reste lié au
propriétaire physique et à son état courant. L'hôte Studio refuse avant
effet les commandes régionales, en attendant son raccord au fournisseur.

Un reçu inconnu ou incomplet laisse la commande et ses deux régions en
attente. Une fin résolue et sans autorité rend la fenêtre. Une arrivée
réussie expose l'observation effectivement reçue, avec sa posture, son
support et sa vitesse. La révision périmée empêche une nouvelle commande
et laisse l'interruption physique disponible. Le contrôle régional
ajoute O(1) travail et stockage par commande hors métadonnées de
l'hôte, coûts de réclamation et validation physique. Le plan ou
l'exécution détient une seule fenêtre, sans table de reçus parallèle.
L'annulation d'un départ non engagé reste sans rappel. Sa fenêtre est
rendue lors de l'opération d'exécution suivante ou à la destruction.

Les gardes des automates hybrides motivent la liaison entre mode et
observation. Simplex sépare l'admission du mouvement et le recours
physique. La sémantique de RPC distingue l'incertitude d'un refus
confirmé. RGN applique ces idées dans son protocole local. Une libération
à la fin de la recherche aurait perdu la garde de révision. Un autre
propriétaire aurait dupliqué la réconciliation des commandes.
[Henzinger et al.](https://www2.eecs.berkeley.edu/Pubs/TechRpts/1998/3418.html),
[Rivera et al.](https://www.sei.cmu.edu/library/an-architectural-description-of-the-simplex-architecture/),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Le raccord Ground–Volume natif exécute trois phases dans un repère
translaté et tourné, avec vitesse non nulle au port et à l'arrivée.
Le corpus de rotation utilise des sources synthétiques, une intégration
cubique indépendante et un relais à vitesse nulle sur support. Avec
4 fenêtres, il consomme 420 crédits pour un pic de 768 octets PMR.
Avec 12, il consomme 1 260 crédits pour le même pic. Après chaque reçu
final, les régions sont rendues avant la destruction de l'autorité
terminée. Les octets mesurent les allocations PMR de la fixture, avec
contrôles fixes, programme hôte et RSS hors mesure. Le corpus ne couvre
pas encore la rotation de fournisseurs natifs ou la continuité entre
deux fenêtres à vitesse non nulle.

Les 36 tests ciblés et les consommateurs des SDK passent sous Windows
et Linux. Dix scénarios passent sous ASan/UBSan. Le formatage et le
nommage des unités et headers modifiés sont vérifiés. Voir les
[commandes](../tools/test/DEVELOPMENT.md).

<a id="native-regional-rolling"></a>

## Rotation de fenêtres natives au repos — T19c/D89

Le fournisseur d'essai construit à la demande deux tuiles de 16 unités
dans la ressource de chaque fenêtre. Ground rasterise le support à un
pas de 0,5. Volume construit un octree de profondeur 3 et conserve
des cellules minimales de 2 unités. Chaque tuile porte un obstacle
sur toute la hauteur. La recherche doit le contourner avant le port
qui relie l'extrémité locale à l'entrée de la tuile suivante.
Les points intermédiaires autorisent une erreur de conversion de
`1e-10` unité dans le repère translaté. Les ancres et l'état d'arrivée
font l'objet d'une égalité exacte.

Un cache global aurait exclu la construction native du pic mesuré.
Le banc utilise des entrées locales analytiques et garde la résolution
constante quand la longueur augmente. La séparation des coordonnées
locales, de la sélection du port et de la géométrie creuse suit les
principes de Detour, HPA* et VDB. Les données de tuiles sont reconstruites
sous leur révision fixe et seuls les IDs d'ancres déclarés sont utilisés.
[Detour](https://recastnav.com/DetourNavMesh_8h_source.html),
[Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

L'hôte de test intègre indépendamment la trajectoire cubique et mesure
la position au franchissement de chaque plan d'obstacle. La publication
contrôle la révision du port et le propriétaire physique. Au reçu final,
les octets PMR des deux régions sont rendus avant la destruction de
l'exécution. Le relais avance l'horloge sous gravité avec une réaction
du sol ou une poussée de maintien. Le passage suivant part du relevé
physique frais. Ce maintien suppose une masse unitaire et une poussée
verticale disponible dans le monde analytique d'essai.

| Domaine | Fenêtres | Distance longitudinale | Phases | Crédits cumulés | Crédits de chargement | Pic total (o) | Pic de chargement (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 64 | 12 | 2 828 432 | 2 366 508 | 68 600 | 68 600 |
| Ground | 12 | 192 | 36 | 8 485 296 | 7 099 524 | 68 600 | 68 600 |
| Volume | 4 | 64 | 24 | 127 064 | 4 356 | 9 224 | 1 528 |
| Volume | 12 | 192 | 72 | 381 192 | 13 068 | 9 224 | 1 528 |

Les pics comptent les octets demandés à la ressource PMR commune. Les
contrôles alloués hors PMR, les modèles partagés, les données de scène
analytiques et le RSS sont hors mesure. Le travail et le nombre de phases
triplent sur ce corpus à fenêtre constante. Le chargement représente
83,7 % des crédits Ground. Chaque provider conserve sa propre résolution
et ses propres transitions. Le passage suivant à vitesse non nulle sous
la même autorité est qualifié dans [D91](#native-moving-regional-handoff).

La capture CPU Ground sous WSL Debug contient 202 échantillons à 199 Hz,
sans perte signalée. `prepareMovement` apparaît dans 62,4 % du poids des
piles et `RecastGroundBuilder::build` dans 4,0 %. Les piles DWARF bornées
à 4 Kio peuvent omettre des ancêtres. Les crédits décrivent le budget
de travail. Le poids des piles donne une indication du coût CPU dans
ce banc, où la préparation physique apparaît fréquemment. La capture
optée conserve 315 975 octets dans l'arbre de validation existant.

Les cas négatifs distinguent la région absente, la révision périmée,
le port fermé, le passage physiquement bloqué et les quotas. Les
refus rendent les allocations avant le prochain passage.

Les compteurs correspondent sur Windows et Linux. Les quatre catégories
et onze régressions directes passent sur les deux OS. Les quatre catégories
passent aussi sous ASan/UBSan. Formatage et nommage vérifiés. Voir les
[commandes](../tools/test/DEVELOPMENT.md).

<a id="moving-regional-handoff"></a>

## Relais régional en mouvement — T19c/D90

`NavigationPlan::stageRegional` cède le guide prêt et sa fenêtre au seul
créneau suivant de `MovementExecution`, avant l'avance finale. La région
commune, son ancre, le corps et l'état
physique complet coïncident. Le mouvement conserve les réglages et crédits
du propriétaire actif. L'admission vérifie la chronologie et les modèles.
Le chargement peut utiliser la différence entre le plafond régional et
les octets exposés par l'exécution. L'admission contrôle la somme des
deux résidences. Les deux guides préparés et leurs scratch gardent les
quotas de leurs propriétaires.

À la dernière avance, la commande garde le propriétaire et porte un
permis de continuation. Ce permis hôte couvre les révisions des deux
fenêtres, le corps, l'état de frontière et le repli physiquement admissible.
L'hôte le contrôle avant effet. Il le confirme dans le reçu appliqué et
garde le repli disponible tant que le mouvement suivant ou l'arrêt
n'est pas confirmé. Une suite périmée avant l'avance finale interdit
le franchissement. Une suite périmée après l'avance engage l'interruption
depuis l'état réellement atteint, sous le même propriétaire.

Le premier mouvement suivant est préparé à nouveau depuis l'observation
exacte. La transition garde l'identifiant de contrôle et la chronologie
des commandes. Son reçu appliqué fait basculer le guide actif et retire
l'ancienne fenêtre. Un reçu inconnu ou dépourvu de confirmation du
permis conserve les deux fenêtres. Le temps d'exécution reste global et
l'indice de phase repart au début du guide adopté.

La vérification initiale coûte O(P) pour P phases du guide suivant. Les
gardes de révision, la somme des octets et l'échange des propriétaires
coûtent O(1), hors préparation physique et réclamation des ressources.
Il n'y a ni graphe fusionné ni copie du trajet. La composition intégrale
aurait conservé le détail de toutes les régions. Les vitesses admissibles,
les états sans issue et les résultats incertains motivent respectivement
la cohérence physique, la réserve de repli et la rétention sur reçu inconnu.
[Pham et Pham](https://arxiv.org/abs/1707.07239),
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Le corpus analytique traverse trois fenêtres à vitesse 1 sous le même
propriétaire, avec deux transferts et une arrivée à l'instant 6. Les
révisions périmées avant et après la frontière, le refus hôte, les reçus
inconnus et les deux quotas sont exercés. La rotation des régions natives
au repos reste vérifiée par D89, et celle en mouvement par
[D91](#native-moving-regional-handoff). La composition avec une politique
de suivi reste à qualifier.

Les 43 tests ciblés et les consommateurs des SDK passent sur Windows et
Linux. Quinze cas passent sous ASan/UBSan. Formatage et nommage vérifiés.
Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="native-moving-regional-handoff"></a>

## Relais natif à vitesse non nulle — T19c/D91

Les régions Ground et Volume du banc D89 sont chargées à la demande,
avec un obstacle par tuile et des ancres d'entrée à vitesse longitudinale
1. Chaque fenêtre contient plusieurs phases de détour et un port. La
trajectoire exécutée comporte au moins une phase courbe par fenêtre.
L'hôte intègre les cubiques en base Hermite et renvoie les états obtenus.
Les vérifications portent sur la vitesse au port, la monotonie des
numéros de commande, le maintien du propriétaire et l'horloge globale.

Le monde d'essai dilate les parois du rayon du corps puis subdivise les
intervalles dont l'enveloppe ne prouve pas le dégagement. Pour K bandes
par intervalle et une profondeur D, le pire cas est O(K × 2^D) en travail
et O(D) en pile, hors coût de l'oracle de bornes. Le banc utilise D = 8
et charge le travail à la préparation. Une ambiguïté à cette profondeur
est un refus. Un cas négatif garde les deux extrémités hors du mur et y
fait entrer la courbe en changeant leurs vitesses. Une corde ou un relevé
aux seules extrémités laisserait passer ce contact. La résolution de
toutes les intersections cubiques aurait ajouté un oracle spécifique.
[LaValle, §5.3.4](https://lavalle.pl/planning/ch5.pdf),
[Kielas-Jensen et al.](https://pmc.ncbi.nlm.nih.gov/articles/PMC8915131/),
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf).

L'hôte vérifie au préalable que la branche de freinage est libre dans
la tuile partagée. Il révoque le permis après le passage du port puis
refuse atomiquement la transition, sans changer l'état observé. Le même
propriétaire applique une unité de freinage avec réaction au sol ou
poussée de maintien en vol. Le corps parcourt encore 0,5 unité et
s'immobilise. Le reçu libère les deux fenêtres sans publier d'arrivée.
Le guide courant est rendu à la destruction de l'exécution.

| Domaine | Fenêtres | Distance longitudinale | Phases | Crédits cumulés | Pic PMR total (o) | Résidence régionale cumulée maximale (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 64 | 12 | 2 833 433 | 93 888 | 48 800 |
| Ground | 12 | 192 | 36 | 8 500 361 | 93 888 | 48 800 |
| Volume | 4 | 64 | 24 | 127 143 | 12 136 | 2 272 |
| Volume | 12 | 192 | 72 | 381 455 | 12 136 | 2 272 |

Le pic PMR inclut le chargement et la préparation sous leurs quotas
respectifs. La résidence régionale compte uniquement les deux fenêtres
adoptées. Les contrôles et données analytiques hors PMR sont exclus.
Le banc qualifie le relais et sa mémoire sur une suite de ports fournie
par l'hôte, avec corps fixe et parois statiques. Le choix global des
ports, la combinaison avec une politique de suivi et les permis Studio
gardent des validations séparées.

Les compteurs sont identiques sous Windows et Linux. Les 18 tests ciblés
passent sur les deux OS, dont les quatre nouvelles catégories. Ces quatre
cas passent également sous ASan/UBSan. Formatage et nommage vérifiés.
Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="regional-local-destination"></a>

## Destination à l'intérieur d'une région — T19d/D92

Une `RegionalMovementWindow` peut porter deux ancres d'une même région
sous la même révision, sans lien externe. Elle charge la région une
seule fois et `JoinedMovementSource` transporte cette vue dans le
repère physique commun. Les actions et les états gardent leurs IDs
locaux dans le premier emplacement. Les IDs du second emplacement ne
résolvent aucun état ni action. Un port déclaré vers la même région ou
deux révisions contradictoires sont refusés avant le chargement.

La fenêtre et le builder conservent le même quota, la préparation du
corps et le transfert d'autorité. La construction d'une fenêtre locale
utilise un chargement et deux résolutions d'ancres, O(1) en travail de
composition et en métadonnées hors opérations de la source et de
l'allocateur. Un deuxième emplacement aliasé aurait doublé l'espace
d'IDs apparent. Une source locale branchée directement aurait perdu
le transport physique et le propriétaire régional. Les passages
intertuiles, le raffinement du cluster final et les repères locaux
motivent cette séparation.
[Detour](https://recastnav.com/DetourNavMesh_8h_source.html),
[HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near_optimal_hierarchical_path-finding_HPA.pdf),
[VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

Ground et Volume contournent l'obstacle et s'arrêtent à l'ancre
intérieure. Le même guide local sert seul et en fin de parcours après
deux transferts à vitesse non nulle. Le banc mesure un chargement pour
le parcours local seul et cinq pour le parcours en trois fenêtres.
Le pic PMR du parcours local seul est de 56 400 octets pour Ground
et de 8 592 pour Volume. Une destination identique à l'ancre de départ
exige toujours une observation exacte, vitesse comprise. Cette arrivée
ne propose aucune commande. La géométrie manquante reste distincte
d'une région parcourue ou d'un passage fermé.

Les 30 tests ciblés et les consommateurs des SDK installés passent sous
Windows et Linux. Les quatre catégories locales passent sous ASan/UBSan.
Les mesures concordent sur les deux OS. Formatage et nommage vérifiés.
Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="regional-route-topology"></a>

## Choix abstrait des ports et raffinement natif — T19d/D93

L'hôte fournit une `RegionalRouteTopology` spécifique au but et au profil.
C'est un `SearchSpace` pour le registre A*/Dijkstra. Un état désigne une
ancre locale sous une révision régionale. Plusieurs actions orientées
peuvent relier les mêmes ancres. Le registre sélectionne selon le coût
abstrait, avec les plafonds habituels de recherche. La topologie ne
charge aucune géométrie. L'appelant borne la copie des pas et garde leur
rapport de recherche pour interpréter les IDs sous la bonne révision.

`resolveRegionalStep` matérialise au plus deux ancres et une action.
La révision est contrôlée autour des consultations. Le résolveur utilise
les crédits cumulés et un scratch plafonné rendu avant de répondre.
Le travail et les métadonnées du raccord sont O(1) par étape hors
consultations et allocateur. Une copie de P pas coûte O(P) en mémoire.
Une étape inter-régions exige un port dirigé. Une étape locale ou un
chemin d'un seul état produit une demande locale. Le builder et
l'autorité gardent la validation physique et la publication.

Un moteur de recherche régional dédié aurait répété les plafonds et
la sélection de stratégie. Évaluer toutes les liaisons à l'avance
aurait chargé le détail de régions hors itinéraire. HPA* motive le
raffinement à la demande, A* l'objectif du graphe déclaré, et LazySP
la séparation de la recherche et des évaluations coûteuses. Les coûts
abstraits du banc ne certifient ni l'ordre ni l'optimalité des coûts
physiques. Le raccord actuel réutilise une recherche statique.
[HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Hart, Nilsson et Raphael](https://doi.org/10.1109/TSSC.1968.300136),
[Dellin et Srinivasa](https://arxiv.org/abs/1603.03490).

| Domaine | Stratégie | Fenêtres | Crédits cumulés | Pic des résumés (o) | Chemin copié (o) | Pic PMR physique (o) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Ground | A* | 4 | 2 491 223 | 800 | 160 | 93 888 |
| Ground | A* | 12 | 8 158 247 | 1 696 | 416 | 93 888 |
| Volume | Dijkstra | 4 | 124 283 | 800 | 160 | 12 136 |
| Volume | Dijkstra | 12 | 378 691 | 1 696 | 416 | 12 136 |

Les ressources PMR sont mesurées séparément. Le pic des résumés inclut
la copie du chemin pendant que la requête vit encore. Les coûts de la
topologie hôte et les contrôles hors PMR ne sont pas comptés. Les guides
sont relayés sous une seule autorité et aboutissent à l'ancre intérieure
vérifiée de la dernière région. La recherche ne résout aucune ancre ou
action avant le raffinement, puis le banc résout une étape par fenêtre.

Les deux stratégies choisissent le port préféré parmi des actions
parallèles. Après une fermeture publiée sous une nouvelle révision,
l'ancien chemin est périmé et une nouvelle recherche trouve l'autre
port. Le builder Ground prépare son mouvement avec une durée distincte.
Une topologie incomplète, une description de port manquante, les
refus de quota et une révision changée pendant le rappel restent
distincts. Le recalcul après un refus physique sous la même révision
est traité dans [D94](#regional-route-repair).

Les 34 tests ciblés et les consommateurs des SDK installés passent sous
Windows et Linux. Les quatre catégories nouvelles passent sous ASan/UBSan.
Les compteurs concordent sur les deux OS. Formatage et nommage vérifiés.
Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="regional-route-repair"></a>

## Recalcul après refus de raffinement — T19d/D94

`RegionalRouteRepair` présente la topologie et ses exclusions au même
registre statique. La vue est liée au corps, au profil, au budget et
aux révisions du monde et de la topologie. Elle emprunte un stockage
de capacité explicite. Un arc est identifié par son origine, sa
destination et son action, ce qui distingue les ports parallèles.
Une exclusion réussie avance la révision de requête et conserve la
topologie partagée. Toute révision physique ou topologique différente
périme la vue et les tentatives qu'elle possède encore.

`NavigationBuilder::refineRegional` résout l'étape, charge la fenêtre
et compose le plan existant. La tentative garde la provenance de son
arc et se poursuit avec `advance`. L'appelant invoque `exclude`
puis démarre une nouvelle recherche sous le même budget. Seul un
`noPath` de la recherche physique complète dans cette tentative
autorise l'exclusion. Les refus de ressources, données manquantes,
annulations et résultats périmés gardent leur statut. Les décisions
de commande et d'interruption restent dans `MovementExecution`.

Pour F exclusions, le filtrage coûte O(log F) par arc avec O(1) de
scratch, et l'insertion O(F) au pire dans le stockage fixe. Les coûts
des rappels hôtes, du solveur et du chargement local sont séparés.
Le budget est débité avant chaque consultation filtrée et avant
l'insertion. Cette vue évite de dupliquer le graphe et permet de mesurer
le recalcul avant de retenir une session incrémentale par agent. HPA*
motive le raffinement à la demande, LazySP la séparation de la sélection
et de la vérification coûteuse, et D* Lite la comparaison avec une
réparation incrémentale sous changements complets. Les coûts abstraits
ne garantissent pas l'optimalité de l'itinéraire physique.
[HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Dellin et Srinivasa](https://arxiv.org/abs/1603.03490),
[Koenig et Likhachev](https://publications.ri.cmu.edu/d-lite).

Dans les bancs Ground et Volume, le port préféré de la deuxième
fenêtre dépasse la portée de son modèle. Le recalcul garde l'ancre
d'entrée et choisit le port parallèle. Le guide alternatif est adopté
par l'autorité déjà active après vérification de l'état complet observé.
Le port préféré de la troisième fenêtre reste disponible. Le trajet
aboutit à l'ancre intérieure avec arrêt et restitution des fenêtres.
Le pic PMR physique de ce corpus reste à 93 888 octets Ground et
12 136 Volume. Le travail cumulé avec une tentative refusée atteint
3 199 414 crédits Ground et 152 807 Volume. Le pic des résumés est de
800 octets. Les deux passages fermés, la capacité d'exclusion nulle,
la géométrie absente et les révisions périmées sont testés séparément.

Les 38 tests ciblés et les consommateurs des SDK installés passent sous
Windows et Linux. Les quatre catégories du lot passent sous ASan/UBSan.
Les compteurs concordent sur les deux OS. Formatage et nommage vérifiés.
Voir les [commandes](../tools/test/DEVELOPMENT.md).

T19d est qualifiée sur les topologies dirigées fournies par l'hôte et les
guides régionaux Ground et Volume du corpus. La qualification à plus
grande distance, le raccord natif entre domaines et la précision sous
grande translation gardent leurs propres mesures.

<a id="regional-route-scale"></a>

## Portée régionale et précision des repères — T19e/D95

Le banc natif garde les tuiles de 16 unités, le raster Ground de 0,5
et l'octree Volume de profondeur 3. Les trois longueurs utilisent
un budget cumulé de 120 millions de crédits, un plafond régional de
1 Mio et un plafond de recherche abstraite de 256 états, 512 entrées
et 1 Mio. Ces valeurs fixent les conditions du banc. La copie finale
est également bornée par le nombre d'états. Le choix abstrait précède
le chargement de la géométrie, qui reste limité au guide courant et au
suivant. Des tuiles de taille différente auraient changé le coût du
détail en même temps que la distance. La séparation des identités de
tuiles, des repères locaux et de l'arithmétique mondiale motive cette
comparaison.
[Detour](https://recastnav.com/DetourNavMesh_8h_source.html),
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf),
[Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html).

| Domaine | Fenêtres | Distance | Sélection | Chargement | Préparation | Conduite | Total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 12 | 188 | 111 | 6 803 561 | 1 353 446 | 1 129 | 8 158 247 |
| Ground | 32 | 508 | 291 | 18 635 841 | 3 686 566 | 3 109 | 22 325 807 |
| Ground | 128 | 2 044 | 1 155 | 75 430 785 | 14 885 542 | 12 613 | 90 330 095 |
| Volume | 12 | 188 | 111 | 12 190 | 364 559 | 1 831 | 378 691 |
| Volume | 32 | 508 | 291 | 33 390 | 976 079 | 4 951 | 1 014 711 |
| Volume | 128 | 2 044 | 1 155 | 135 150 | 3 911 375 | 19 927 | 4 067 607 |

Chaque crédit est compté une fois. La sélection inclut la copie du
chemin. Le chargement compte les fournisseurs natifs. La préparation
inclut la résolution d'étape, l'assemblage et le solveur physique.
La conduite inclut l'admission, les propositions et leurs reçus.
Les parcours ci-dessus passent au premier choix. Sur les quatre fenêtres
de D94, le refus initial, l'exclusion et la nouvelle sélection prennent
ensemble 708 194 crédits Ground et 29 444 Volume. Le compteur de
recalcul inclut la tentative refusée et sépare son coût du chemin retenu.

| Fenêtres | Chemin copié (o) | Pic PMR des résumés (o) | Pic physique Ground (o) | Pic physique Volume (o) |
| ---: | ---: | ---: | ---: | ---: |
| 12 | 416 | 1 696 | 93 888 | 12 136 |
| 32 | 1 056 | 4 304 | 93 888 | 12 136 |
| 128 | 4 128 | 16 640 | 93 888 | 12 136 |

La résidence des deux fenêtres atteint 48 800 octets Ground et 2 272
Volume. Le détail physique rend tous ses octets PMR à la fin. Le chemin
copié suit le nombre d'ancres. Le pic des résumés inclut la requête
pendant cette copie. Les compteurs excluent le RSS, le stockage hôte
et les contrôles hors PMR.

Les deux domaines traversent quatre fenêtres avec un décalage
`(2^26, -2^25, 2^24)` et un aller-retour limité à `1e-7` unité. Le
relais compare les positions, vitesses, supports et états hôtes observés.
À `2^55` sur l'axe vertical, le binaire64 efface la hauteur locale de
l'ancre. Le transport refuse la fenêtre par `numericRange` et restitue
les deux régions. Ce corpus utilise des translations et des corps fixes.

### Profil CPU du trajet Ground à 128 fenêtres

Sous WSL Debug, la commande `rgn.native-regional-contracts profile ground 128`
est capturée avec `perf record --max-size=16M -e cpu-clock:u -F 199
--call-graph dwarf,4096`, puis `perf script`, `stackcollapse-perf.pl` et
`flamegraph.pl`. Les 1 502 échantillons ne signalent aucune perte. Les
poids inclusifs des piles sont de 64,3 % pour `prepareMovement` et de
5,9 % pour `RecastGroundBuilder::build`. Les piles DWARF bornées peuvent
omettre des ancêtres. Les crédits de chargement comptent des opérations
et le profil échantillonne leur durée CPU. Ground consomme 83,5 % des
crédits en chargement à cette portée, tandis que la préparation apparaît
dans la majorité des piles observées. Volume consomme 96,2 % de ses
crédits en préparation. La capture CPU porte sur Ground.

Le SVG vérifié occupe 403 569 octets dans l'arbre existant, sous
`build/gradle/validation/native-regional-rolling/ground-scale-d95.svg`.
La capture brute de 6 541 860 octets et les piles intermédiaires sont
temporaires. Les répétitions chronométrées sont séparées de la capture.
[Gregg, Flame Graphs](https://www.brendangregg.com/flamegraphs.html),
[perf record](https://man7.org/linux/man-pages/man1/perf-record.1.html),
[Google Benchmark, répétitions](https://google.github.io/benchmark/user_guide.html#benchmark_repetitionscount-benchmark_repetitions).

| Domaine | Fenêtres | Trois durées murales WSL Debug (s) | Médiane (s) |
| --- | ---: | --- | ---: |
| Ground | 12 | 0,652 / 0,670 / 0,703 | 0,670 |
| Ground | 32 | 1,950 / 1,815 / 1,765 | 1,815 |
| Ground | 128 | 7,238 / 7,356 / 7,307 | 7,307 |
| Volume | 12 | 0,094 / 0,094 / 0,094 | 0,094 |
| Volume | 32 | 0,236 / 0,264 / 0,239 | 0,239 |
| Volume | 128 | 0,907 / 0,891 / 0,897 | 0,897 |

Les 26 tests ciblés passent sur Windows et Linux. Les quatre nouvelles
catégories passent sous ASan/UBSan. Les compteurs concordent sur les
deux OS. Les durées incluent le processus du banc et caractérisent ce
build Debug. Formatage et nommage vérifiés. Voir les
[commandes](../tools/test/DEVELOPMENT.md).

<a id="reference-performance-thresholds"></a>

## Seuils de régression du corpus de navigation — T63

Les bancs vérifient leur verdict physique avant le plafond de
coût. Les valeurs sont exprimées en crédits de travail et en
octets demandés. Les nombres de cette section définissent la
première référence de régression, limitée aux cartes, aux
corps, aux réglages et aux hôtes déclarés.

### Préparation d'un corridor de portée 512

Le [corridor D85](#long-distance-baseline) impose le passage par
chaque ouverture avec le corps déclaré. Ground prépare 49
phases pour une distance de 551,363. Volume prépare 193 phases
pour 766,828. La destination, les passages et le coût de la
séquence sont comparés à l'oracle du banc. Le test de parcours
inclut désormais la portée 512 en plus des trois portées courtes.

Chaque cellule contient **mesure / plafond**.

| Domaine et propriétaire | Travail (crédits) | Résidence (o) | Pic (o) |
| --- | ---: | ---: | ---: |
| Ground, géométrie | 5 227 395 / 5 750 000 | 34 240 / 38 000 | 878 764 / 1 000 000 |
| Ground, génération et source | 10 445 / 12 000 | 169 328 / 190 000 | 221 216 / 250 000 |
| Ground, requête et séquence | 2 592 987 / 2 900 000 | 14 504 / 16 500 | 344 168 / 390 000 |
| Volume, géométrie | 47 404 / 53 000 | 24 360 / 27 000 | 37 136 / 42 000 |
| Volume, génération et source | 23 / 32 | 80 / 96 | 80 / 96 |
| Volume, requête et séquence | 816 894 / 900 000 | 57 128 / 64 000 | 89 664 / 100 000 |

Le travail de requête inclut celui de génération et le pic de
requête peut recouvrir le pic de la source. La colonne de
résidence de requête porte sur la séquence préparée. Les
résultats excluent le RSS, les entrées géométriques du monde et
le scratch de l'oracle. Les cas négatifs distinguent la porte
fermée, la donnée manquante, le quota de travail et le quota
mémoire.

### Exécution régionale et coordination

| Banc | Travail (crédits) | Résidence des fenêtres (o) | Autres pics et plafonds (o) |
| --- | ---: | ---: | --- |
| Ground, 128 régions | 90 330 095 / 100 000 000 | 48 800 / 54 000 | Physique 93 888 / 104 000 |
| Volume, 128 régions | 4 067 607 / 4 500 000 | 2 272 / 2 600 | Physique 12 136 / 13 500 |
| Studio Volume, 3 corps, 8 passages | Navigation 19 483 / 22 000, hôte 20 678 / 23 000 | 1 152 / 1 280 | Détail 812 / 920, préparation régionale 1 712 / 1 900 |

Les deux trajets régionaux couvrent 2 044 unités. Le chemin
abstrait retient 4 128 octets, plafonnés à 4 600. Le pic des
résumés est de 16 640 octets, plafonné à 18 500. La comparaison
entre 12, 32 et 128 régions vérifie la stabilité du pic
physique et des fenêtres. Le cas de grande translation
conserve une tolérance de 1e-7 unité pour l'ancre et refuse
une hauteur effacée par l'arrondi binaire64.

Dans Studio, les résumés retiennent 1 632 octets, plafonnés à
1 850. Les trois corps arrivent au repos après 24 transferts
et rendent leurs fenêtres. Le quota dimensionné pour deux
corps refuse le troisième sans mouvement. Les pics des
différents propriétaires peuvent se recouvrir. L'échelle
qualifiée ici couvre trois corps sur les parcours régionaux
du banc, avec les conflits et la progression partielle de ses
cas dédiés.

### Temps observés

Les répétitions séquentielles sont séparées de la capture.
Les compteurs ci-dessus sont identiques aux trois passages sur
les deux OS. Même Ryzen 7 7735HS x64, builds Debug, Windows 11
build 26200 avec MinGW GCC 13.1.0, Linux sous WSL2 6.6.87.2
avec GCC 13.3.0.

| Mesure | Windows, trois passages | Linux, trois passages |
| --- | --- | --- |
| Ground 512, recherche et préparation (ms) | 1 310,824 / 1 323,826 / 1 342,243 | 1 125,467 / 1 114,058 / 1 107,275 |
| Volume 512, recherche et préparation (ms) | 142,506 / 145,267 / 147,067 | 141,164 / 143,073 / 180,352 |
| Régional Ground, 128 (s) | 10,718 / 10,746 / 10,855 | 8,358 / 8,625 / 8,963 |
| Régional Volume, 128 (s) | 1,156 / 1,156 / 1,155 | 1,211 / 1,131 / 1,157 |
| Studio, cas triple complet (s) | 0,087 / 0,070 / 0,070 | 0,106 / 0,106 / 0,101 |

Les mesures régionales et Studio incluent le processus de test.
Le cas triple complet inclut les deux tailles, la comparaison
avec une paire et les refus. Les mesures 512 isolent recherche
et préparation. Les plafonds du corpus portent sur les
compteurs déterministes. Les temps caractérisent ces exécutions
Debug et leurs variations sur la machine décrite.
[Mytkowicz et al.](https://sape.inf.usi.ch/publications/asplos09.html) ·
[Kalibera et Jones](https://kar.kent.ac.uk/33611/) ·
[Gregg](https://www.usenix.org/conference/atc17/program/presentation/gregg-flame)

### Capture CPU symbolisée

Le trajet Ground de 128 régions est capturé séparément avec
`perf` 6.8.12, `cpu-clock:u` à 199 Hz et piles DWARF de
4 096 octets. La capture contient 2 086 échantillons et
10,482 s de poids CPU échantillonné. Aucun événement de
perte n'a été signalé. Les piles contenant `prepareMovement`
représentent 64,29 % du poids. Celles contenant
`RecastGroundBuilder::build` représentent 5,99 %. Ces
poids inclusifs peuvent se recouvrir et la profondeur DWARF
peut tronquer des ancêtres.

Le [FlameGraph et son manifeste](evidence/t63-ground-regional.zip)
occupent 62 049 octets. La collecte optée applique une limite
`perf` de 16 Mio, un plafond de fichier temporaire de 32 Mio
et une limite d'archive de 256 Kio. Les fichiers bruts et les
piles intermédiaires sont retirés à la fin. Le format épinglé
et le nommage des trois fichiers C++ passent. Les 14 contrôles
ciblés passent sur Windows et Linux. [Commande et périmètre](../tools/test/DEVELOPMENT.md)
· [manuel perf record](https://www.man7.org/linux/man-pages/man1/perf-record.1.html).

<a id="measured-navigation-envelope"></a>

## Enveloppe mesurée de navigation — T88

La référence couvre quatre catégories de bancs x64. Le corridor natif
prépare des guides Ground ou Volume pour le corps et les ouvertures du
corpus. Le trajet natif régional exécute un guide à 128 régions sur
2 044 unités. Studio exécute deux guides sol–vol–sol dans le même
créneau, avec jonction décalée et maintien terminal. Le banc régional
Studio fait varier la longueur sur trois couloirs, puis la population
sur huit passages, à résolution et largeur de tuile fixes. La précision
est vérifiée à la destination, aux raccords ou par l'oracle du banc
selon le contrat exercé. Le corpus associe du sol et du volume 3D dans
les hôtes décrits. La navigation 2D, les entités Minecraft et le monde
ouvert dynamique ont leurs propres critères.

### Travail et octets

Les compteurs des corridors à portée 512 et de la traversée native
à 128 régions reproduisent les [mesures et plafonds T63](#reference-performance-thresholds).
Les longueurs des guides à portée 512 sont de 551,363 unités et
49 phases en Ground, et 766,828 unités et 193 phases en Volume.
Les arrivées régionales sont confirmées avec restitution des fenêtres.
Le banc de grande translation vérifie aussi une ancre à 1e-7 unité
et le refus d'une hauteur effacée par l'arrondi.

Le départ mixte utilise deux corps et des guides de cinq et six
phases, avec 9 unités de temps simulé dans un créneau. Les deux
arrivées ont une erreur de position mesurée de zéro, sous la
tolérance hôte de 1e-7 unité. Le banc refuse une transaction qui
dépasse son quota avant toute publication.

| Mixte Studio | Mesure | Plafond du banc |
| --- | ---: | ---: |
| Construction Ground / Volume, crédits | 356 864 / 4 | 390 000 / 8 |
| Planification / physique, crédits | 64 227 / 49 645 | 72 000 / 56 000 |
| Monde PMR, pic / résidence, octets | 72 643 / 1 264 | 81 920 / 1 536 |
| Parcours PMR, pic / résidence finale, octets | 153 722 / 151 354 | 180 224 pour le pic |
| Fenêtre PMR, pic, octets | 131 136 | 139 264 |
| Transaction, réserve, octets | 131 072 | quota du profil |

La preuve de séparation mixte consomme 333 crédits dans la
planification. La réserve de transaction appartient au pic de
fenêtre, qui appartient au pic du parcours. La géométrie Ground
retient 1 264 octets PMR. La géométrie Volume du banc tient
dans ses données de contrôle et ne demande aucun octet PMR
retenu. Les tailles de contrôle Ground et Volume sont de 272
et 312 octets, et les descripteurs Volume représentent 12 octets.
Les compteurs PMR ne couvrent que les allocations qui passent
par ces ressources. Les entrées du banc, certains objets de
contrôle et les métadonnées de l'allocateur relèvent du processus.

| Banc régional Studio | Corps | Distance | Fenêtres au pic (o) | Détail partagé au pic (o) | PMR agrégé au pic (o) | Navigation / physique (crédits) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 3 | 5 | 2 016 | 198 600 | 367 624 | 2 920 145 / 2 565 |
| Ground | 3 | 20 | 2 016 | 198 600 | 368 776 | 8 841 779 / 9 855 |
| Ground | 8 | 20 | 5 376 | 198 600 | 420 976 | 9 437 420 / 36 712 |
| Ground | 16 | 20 | 10 752 | 198 600 | 504 528 | 10 268 196 / 108 832 |
| Volume | 3 | 5 | 1 152 | 208 | 172 196 | 4 606 / 3 966 |
| Volume | 3 | 20 | 1 152 | 208 | 173 348 | 18 376 / 15 846 |
| Volume | 8 | 20 | 3 072 | 208 | 229 808 | 53 993 / 57 808 |
| Volume | 16 | 20 | 6 144 | 208 | 320 176 | 126 401 / 167 408 |

Les huit variantes atteignent leurs buts à la position exacte,
au repos et avec reçu terminal. Le détail partagé reste stable.
À 16 corps, le garde-fou Ground T65 impose 16 384 octets aux
fenêtres et 230 000 octets au pic régional, qui atteint 202 408
octets dans ce banc. Le banc utilise une réserve de transaction
de 131 072 octets, sous le quota agrégé de 8 Mio. Le refus
sous quota réduit restitue toutes les fenêtres avant publication.

### Temps observés

AMD Ryzen 7 7735HS, Windows 11 build 26200 avec MinGW GCC 13.1.0,
Linux sous WSL2 6.6.87.2 avec GCC 13.3.0. Les exécutables sont Debug.
Chaque ligne donne la médiane [minimum–maximum] de trois processus
en millisecondes. Les compteurs déterministes concordent entre les
répétitions et les deux OS. La résolution de comptage CPU varie selon
le système et peut atteindre la durée des scénarios très courts.

| Banc | Windows écoulé | Windows CPU | Linux écoulé | Linux CPU |
| --- | ---: | ---: | ---: | ---: |
| Studio mixte, 2 corps | 136,9 [132,7–169,3] | 125 [125–156,3] | 150 [140–170] | 130 [120–140] |
| Studio Ground, 3 corps × 2 passages | 125,9 [123,8–158,8] | 125 [109,4–140,6] | 100 [100–150] | 80 [70–110] |
| Studio Ground, 3 corps × 8 passages | 406,3 [402,9–498,4] | 406,3 [390,6–515,6] | 320 [300–360] | 300 [280–320] |
| Studio Ground, 8 corps × 8 passages | 771,7 [757,8–857,2] | 765,6 [765,6–890,6] | 750 [640–760] | 730 [620–730] |
| Studio Ground, 16 corps × 8 passages | 1276,6 [1274–1564,8] | 1265,6 [1265,6–1546,9] | 1240 [1120–1280] | 1200 [1110–1250] |
| Studio Volume, 3 corps × 2 passages | 23,1 [20,9–29,6] | 15,6 [0–46,9] | 40 [30–40] | 10 [10–10] |
| Studio Volume, 3 corps × 8 passages | 42,7 [42,6–45,1] | 31,3 [31,3–46,9] | 60 [50–70] | 30 [30–40] |
| Studio Volume, 8 corps × 8 passages | 96,1 [88,5–107,6] | 78,1 [78,1–93,8] | 110 [100–140] | 80 [80–100] |
| Studio Volume, 16 corps × 8 passages | 178,1 [168,8–182] | 171,9 [171,9–187,5] | 190 [180–270] | 160 [160–230] |
| Natif Ground, 128 régions | 13934,1 [12526–14448,9] | 13875 [12406,3–14312,5] | 9910 [9570–10040] | 9900 [9620–9940] |
| Natif Volume, 128 régions | 1042,6 [1023,5–1103,6] | 1031,3 [1015,6–1046,9] | 1090 [1090–1240] | 1080 [1080–1210] |

Le corridor à portée 512 mesure la recherche et la préparation à
l'intérieur du processus. Ground donne **2159,1 [2139,2–2161,6] ms** sous Windows
et **1149 [1127,6–1314,5] ms** sous Linux. Volume donne **148,7 [134,7–149,6] ms**
et **139,4 [137,8–140,6] ms**, respectivement. Le banc exécute plusieurs portées
dans le même processus. Le CPU de l'ensemble vaut 10,766 s et
7,220 s pour Ground, puis 0,813 s et 0,760 s pour Volume.

Dans le banc mixte, la planification prend **43,2 [41,4–53,7] ms** sous Windows
et **44,4 [41,7–46] ms** sous Linux. Les 83 appels de rejeu cumulent
**76,4 [74–88,9] ms** et **80,6 [80,4–90,6] ms**, avec des appels
les plus longs de **18,5 [18,3–22,9] ms** et **20,5 [19,9–23,2] ms**. Le chronométrage
inclut la publication et les reçus. L'oracle et la lecture des
rapports entre appels appartiennent au temps du processus.
Les temps caractérisent cet hôte et ce corpus. Les plafonds
de régression portent sur le travail et les octets.
[Kalibera et Jones, répétitions](https://kar.kent.ac.uk/33611/) ·
[Google Benchmark, agrégats](https://github.com/google/benchmark/blob/main/docs/user_guide.md)

### Capture CPU bornée

L'[archive des mesures et du FlameGraph](evidence/t88-mixed-calendar.zip)
occupe 61 419 octets. Elle conserve les relevés Windows et Linux,
les empreintes des binaires, le SVG et le manifeste de capture.
La capture Linux rejoue 40 fois le même
exécutable mixte Debug. `perf` 6.8.12 utilise `cpu-clock:u` à
199 Hz et des piles DWARF de 4 096 octets. Les 1 051 échantillons
représentent 5,281 s de poids CPU. Les traces brutes ont été
retirées après vérification du SVG et de l'archive.

Les piles contenant `SceneWorld::checkDomain` portent **65,18 %**
du poids. Celles contenant `ForceMotion::bounds` en portent
**49,38 %**, et `interval_detail::mul` **40,15 %**. Ces poids
inclusifs se recouvrent. Une trame sans symbole figure dans
97,43 % du poids. Le profil localise donc la chaîne de validation
des bornes, avec une couverture incomplète des ancêtres.
[Gregg, lecture des poids inclusifs](https://www.brendangregg.com/flamegraphs.html)

Les 18 CTests ciblés passent sur chacun des deux OS. Les deux
arguments régionaux hors corpus sont refusés sur Windows et Linux.
Les bancs mixte et régional court passent sous ASan et UBSan Linux.
[Commandes et périmètre](../tools/test/DEVELOPMENT.md)

<a id="studio-force-trajectory-bounds"></a>

### Bornes des trajectoires intégrées Studio — T89

Le modèle de forces évalue les termes carrés et cubiques à partir
des deux carrés d'extrémité. L'intervalle carré commence à zéro
quand le temps local traverse zéro. Le cube est monotone et son
arrondi tient compte du signe de l'extrémité. Les coefficients
fixes sélectionnent deux produits selon leur signe. Le calcul
garde un arrondi extérieur à chaque opération, les constantes
exactes et le refus en cas de débordement.

Pour une trajectoire 3D, les coûts de calcul et de mémoire
temporaire sont O(1), avec zéro état retenu. Le monde continue
de vérifier la couverture, les corps et leurs contacts sous les
mêmes quotas. Le produit d'intervalles générique reste partagé
par les autres calculs. Les consommateurs Studio comprennent les
trajectoires intégrées, les arrêts et les transactions de groupe.
[IEEE 1788.1, intervalles binaires](https://standards.ieee.org/ieee/1788.1/6074/) ·
[Boost Interval, puissances entières](https://live.boost.org/doc/libs/1_68_0/libs/numeric/interval/doc/interval.htm) ·
[Rump, inclusion après arrondi](https://www.tuhh.de/ti3/rump/intlab/ActaNumerica2010.pdf)

L'oracle évalue les extrémités et les racines de la dérivée
en `long double`, avec une évaluation indépendante de la
trajectoire de forces. Les fenêtres couvrent les deux signes,
le passage par zéro et le temps de longueur nulle. Un second
banc vérifie les temps sous-normaux, le cas stationnaire exact,
les entrées non finies et le refus du débordement.

La référence et la variante rejouent chacune neuf processus
Debug par OS sur la machine T88. La table indique la médiane
[minimum–maximum] en millisecondes. Le rejeu physique cumule
les 83 appels du banc, avec la publication et les reçus.

| OS | Mesure | Avant | Après |
| --- | --- | ---: | ---: |
| Windows | Planification | 46,522 [44,547–49,898] | 46,064 [43,389–70,406] |
| Windows | Rejeu physique | 79,99 [76,699–83,292] | 39,778 [38,931–71,983] |
| Windows | Appel de rejeu le plus long | 19,985 [18,695–22,395] | 9,859 [9,116–17,893] |
| Linux | Planification | 42,997 [41,089–55,327] | 41,861 [38,91–45,514] |
| Linux | Rejeu physique | 81,574 [79,414–106,573] | 43,811 [41,723–50,816] |
| Linux | Appel de rejeu le plus long | 20,844 [19,354–26,947] | 10,732 [10,147–14,512] |

La médiane du rejeu physique diminue de **50,3 % sur Windows**
et **46,3 % sur Linux**. Les crédits de planification et de
physique restent à 64 227 et 49 645. Les compteurs d'octets,
les phases, les reçus, les 9 unités de temps simulé et l'erreur
finale de zéro concordent. Les six parcours régionaux Studio
Ground et Volume à 3, 8 et 16 corps sur huit passages gardent
les mêmes verdicts, crédits et pics PMR que T88. Le diagnostic
compare les builds Debug sur cet hôte.

La capture Linux emploie le même protocole T88, avec 40 processus
et le même événement à 199 Hz. Le poids total échantillonné passe
de 5,281 s à 3,372 s. Le poids inclusif de `ForceMotion::bounds`
passe de **49,38 % à 30,55 %**. La capture optimisée contient
671 échantillons, avec une trame sans symbole dans 96,27 % du
poids. Les pourcentages inclusifs se recouvrent. L'archive
contient les répétitions avant et après, les empreintes et
le SVG. Elle occupe 49 809 octets, après retrait des traces
brutes. [Preuves T89](evidence/t89-mixed-calendar.zip)

Les 50 CTests ciblés passent sur chaque OS. Les deux oracles et
quatre cas physiques passent sous ASan et UBSan Linux. La
spécialisation est retenue dans le modèle de forces Studio.
[Commandes de validation](../tools/test/DEVELOPMENT.md)

<a id="regional-mixed-coverage"></a>

## Relais régional entre domaines et couverture perdue — T19e/D96

Le banc D79 fournit les deux plateformes Recast et le volume creux
dans un repère tourné. Une première fenêtre prépare le déplacement
au sol, le décollage et la traversée du volume. La suivante prépare
la réception et le déplacement sur la plateforme d'arrivée. Elles
partagent l'ancre du volume à une vitesse verticale de -1 unité par
unité de temps. Les deux guides sont préparés par le même builder.
L'hôte intègre les phases en base de Hermite et dérive les supports
de la pose. Les commandes conservent le propriétaire et la suite de
numéros. L'arrivée sur support est observée au temps 8.

Le permis inclut une branche de freinage vertical avant le passage
du port. Au refus de l'atterrissage après cette frontière, le même
propriétaire applique une unité de décélération et la compensation
de la gravité. La trajectoire monotone descend de 0,5 unité dans le
volume libre puis se stabilise au temps 6. Les deux fenêtres restent
attachées jusqu'au reçu d'interruption. Le transfert confirmé rend
l'ancienne fenêtre et le reçu terminal rend la dernière. Le banc
emprunte une scène native partagée et charge seulement ses baux dans
les fenêtres. La mesure de chargement du détail natif reste celle de D95.
Les baux cumulés des deux fenêtres occupent 160 octets PMR sur les
deux OS. Après destruction du guide, seule la scène partagée reste résidente.

Dans le banc longitudinal, la recherche trouve d'abord un itinéraire
de 128 fenêtres. Ground et Volume confirment les 32 premiers passages
jusqu'à 512 unités longitudinales. La région exclusive du guide
suivant devient indisponible et le fournisseur renvoie `missingData`
sans allocation. Une nouvelle révision de topologie périme l'itinéraire
copié. Une nouvelle recherche depuis le port observé renvoie
`missingData` sous couverture partielle. Le permis révoqué empêche la
transition. L'arrêt observé est à 512,5 unités du départ et restitue
les deux fenêtres. Le préfixe confirmé reste distinct de l'arrivée,
qui n'est pas publiée. Le pic physique reste à 93 888 octets Ground
et 12 136 octets Volume dans ce banc.

La continuité d'état entre modes, la disponibilité d'une branche de
freinage et la confirmation avant restitution ont des rôles séparés.
Un arrêt instantané ne représenterait pas le déplacement résiduel.
La physique du banc suppose des parois statiques et un maintien actif
disponible en vol. Elle ne couvre pas un hôte qui perd cette capacité.
[LaValle, §7.3](https://lavalle.pl/planning/ch7.pdf),
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Les 22 tests ciblés passent sur Windows et Linux. Les trois nouvelles
catégories passent sous ASan/UBSan. Formatage et nommage vérifiés.
Les [mesures D95](#regional-route-scale) et cette qualification ferment
T19e pour le corpus décrit. Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="shared-regional-residence"></a>

## Résidence de deux parcours régionaux intercalés — T29

Les deux corps parcourent chacun 12 fenêtres sur l'atlas D95,
avec un décalage d'une région et des destinations distinctes.
Chaque corps sélectionne sa route abstraite, prépare ses propres
phases et conserve son autorité jusqu'à l'arrivée. Les fenêtres
suivantes sont préparées pendant que les fenêtres courantes restent
résidentes. Le même banc rejoue les trajets avec construction
privée, puis avec partage du détail par révision.

Le fournisseur de test partage uniquement les maillages Ground
et volumes sparse. Chaque source de mouvement garde son corps,
ses ancres et son quota privé. Un chargement partagé acquiert un
bail fort sous le quota commun. L'accès à un détail résident coûte
O(1) en temps et n'alloue pas de détail supplémentaire. Un défaut
reconstruit la géométrie sous le quota commun et les crédits du
demandeur. Le coût de construction natif reste celui de la région.
La table du banc occupe O(R) emplacements faibles pour R régions
déclarées. Le dernier bail rend la géométrie. Les contrôles faibles
restent comptés jusqu'à la libération des emplacements.

Partager une source de mouvement complète confondrait l'identité
du corps et l'état de recherche. Un cache persistant sans limite
masquerait le coût commun. Le banc utilise l'extension existante
du fournisseur et mesure séparément les deux postes.
[Detour, maillage et état de requête](https://recastnav.com/classdtNavMeshQuery.html) ·
[OpenVDB, arbre et accès à la grille](https://www.openvdb.org/documentation/doxygen/overview.html) ·
[C++, propriétaires faibles et verrouillage](https://eel.is/c++draft/util.smartptr.weak)

| Domaine | Chargement privé, crédits | Chargement partagé, crédits | Total privé, crédits | Total partagé, crédits | Pic PMR privé (o) | Pic PMR partagé (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 13 607 122 | 3 861 661 | 16 316 494 | 6 571 033 | 144 464 | 119 336 |
| Volume | 24 380 | 6 989 | 757 382 | 739 991 | 17 960 | 17 008 |

Les deux domaines passent de 46 constructions de détail à
13 constructions et 33 réutilisations. Le travail hors
chargement est identique. Le rejeu D95 d'un corps à 12 fenêtres
redonne 8 158 247 crédits Ground et 378 691 crédits Volume,
exactement la moitié du travail intercalé en mode privé. En
mode partagé, le pic PMR du détail
commun est de 61 984 octets Ground et 3 040 octets Volume.
Le pic privé par corps est de 67 952 octets Ground et 10 376
octets Volume. Ces pics séparés peuvent survenir à des instants
différents. Le pic global de la table vient d'un compteur unique,
en dehors des résumés abstraits dont les pics privés totalisent
3 392 octets. Les compteurs excluent le RSS, les contrôles fixes
hors PMR, le monde physique et les modèles de l'hôte.

La révocation du permis du corps suiveur déclenche un arrêt
confirmé et libère ses baux. Le premier corps atteint toujours
sa destination. Un plafond calculé à partir d'une seule
construction force le refus de la suivante, conserve le détail
actif et permet le chargement après libération. Les deux autorités
sont actives. Le banc applique leurs commandes successivement
et maintient la séparation des corps par son ordre d'exécution.
L'admission conjointe d'un passage en conflit et un fournisseur
de production restent à qualifier.

Les neuf tests ciblés passent sous Windows et Linux, avec les
mêmes compteurs. Les trois nouvelles catégories couvrent le
partage en Ground, le partage en Volume, la révocation sélective
et les refus de révision ou de quota. Elles passent aussi sous
ASan et UBSan. Le formatage et le nommage du fichier C++ touché
sont vérifiés.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).

<a id="coordinated-regional-transfer"></a>

## Transfert régional à deux permis — T30a

Un plan préparé peut transférer son guide par
`NavigationPlan::stageCoordinatedRegional`. Il reste soumis aux
limites du transfert direct et laisse la fenêtre courante active.
Le dernier pas sortant applique le permis régional et conserve le
repli à la frontière. La proposition de transfert ordinaire
demande ce repli quand le prochain guide exige la coordination.

`MovementExecution::proposeCoordinatedRegionalContinuation`
lie le permis coordonné au corps, à la version et à l'heure
observées, et à la durée de la première phase entrante.
Une déviation à la frontière exige aussi un permis régional
renouvelé. Le propriétaire prépare une seule fois la phase depuis
l'état réel sous ses crédits existants. La commande porte les
deux identifiants. L'hôte vérifie les fenêtres, le repli et la
preuve des pairs contre la trajectoire de cette commande dans
la transaction physique. Le propriétaire ne retient aucun
snapshot de voisins.

Un reçu inconnu ou un reçu appliqué dont il manque un des deux
permis laisse la commande en attente et conserve les deux fenêtres.
Un refus avant effet garde la fenêtre sortante, l'observation
et le freinage. Après un transfert appliqué, les avances de la
phase entrante portent encore le permis coordonné. L'hôte
règle cette protection à la fin physique de la phase et le
propriétaire ne libère le corps qu'au reçu approprié.

Le contrôle des métadonnées ajoute O(1) temps et état retenu,
sans allocation. Le coût du modèle, du monde et de la preuve
des pairs reste imputé à leurs budgets. Le banc utilise le
registre coordonné existant et un corps intégré dans un
corridor de test. Le [banc T30b](#coordinated-regional-passage)
qualifie le choix d'un créneau entre deux corps et la
vérification conjointe de leurs traces.

Dans ce corridor, les deux fenêtres occupent ensemble 544 octets
PMR à la frontière. Le registre hôte occupe 104 octets et la
vérification de son engagement consomme un crédit. Ces compteurs
ne couvrent ni les trajectoires des pairs ni les contrôles fixes
des fenêtres. Les 14 tests ciblés passent sur Windows et Linux.
Les trois nouvelles catégories passent sous ASan et UBSan.
Elles couvrent le transfert exact ou dévié, la confirmation
inconnue ou incomplète, le permis omis ou révoqué et la révision
périmée. Le formatage et le nommage des cinq fichiers C++ modifiés
sont vérifiés. [Commandes ciblées](../tools/test/DEVELOPMENT.md).
[Phillips et Likhachev, fenêtres sûres](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., règlement des effets](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, repli physique](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

<a id="coordinated-regional-passage"></a>

## Deux corps au même passage régional — T30b

Le banc assemble deux fenêtres par corps avec le builder commun.
Les deux phases entrantes traversent la même intersection sur des
axes perpendiculaires. À temps de départ égal, le vérificateur
continu refuse la paire. Un échantillon indépendant confirme
que les enveloppes des deux corps se recouvrent. Dans l'un des
ordres, la première destination occupe encore le passage du
second. `CoordinationSchedule` vérifie les deux mouvements et
leurs maintiens, puis A* sélectionne le seul ordre admissible
en deux créneaux. L'échange des identités des corps inverse le
résultat.

Le calendrier ordonne les traversées. Avant le départ différé,
l'hôte maintient le corps au repos et fait avancer son horloge
physique avec celle du corps actif. La première fenêtre amène
ce dernier à son point de transfert. Avant tout effet, l'hôte
revérifie la commande exacte et le maintien du pair avec
`verifyCoordinatedPhases` sur des observations synchronisées.
Le transfert passe ensuite par les deux permis de T30a.
Chaque pas intègre les programmes admis et confirme un reçu
sous l'autorité correspondante. Les deux arrivées sont observées
aux temps 8 et 16 s dans le banc.

Un reçu inconnu après application du transfert retient les
fenêtres et la protection. Le départ concurrent est bloqué
jusqu'au règlement. Le retrait après préparation et vérification
refuse l'effet, règle l'arrêt depuis la frontière déjà observée
au repos et laisse l'autre corps atteindre sa destination. Le
[banc T30a](#coordinated-regional-transfer) qualifie aussi le
freinage depuis une frontière en mouvement.

| Cas | Crédits sélection | Crédits preuve en exécution | Crédits registre | Pic PMR preuve (o) | Pic PMR sélection (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Passage du corps 1 puis 0 | 571 | 236 | 2 | 960 | 1 816 |
| Passage du corps 0 puis 1 | 571 | 236 | 2 | 960 | 1 896 |
| Reçu inconnu puis réglé | 571 | 236 | 2 | 960 | 1 816 |
| Retrait avant effet | 571 | 236 | 2 | 960 | 1 896 |

Les quatre fenêtres occupent ensemble 1 088 octets PMR. Les
deux registres occupent 208 octets fixes. Les compteurs PMR
excluent le monde, les contrôles fixes et les programmes
conservés par l'hôte. Les crédits de navigation et de physique
sont respectivement 494 et 64 pour les deux arrivées, puis
469 et 48 dans le cas du retrait. Les maxima sont propres à
ce goulet à deux corps et aux quotas du banc. La preuve du
passage repose sur des corridors analytiques statiques et des
mouvements sans gravité. Le portage au simulateur de forces,
les passages simultanés dans des régions éloignées et l'échelle
de production restent à qualifier.

Les 14 tests régionaux passent sur Windows et Linux. Les trois
nouvelles catégories passent aussi sous ASan et UBSan. Les
compteurs concordent entre systèmes. Le formatage et le nommage
du fichier C++ modifié sont vérifiés.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).
[Silver, recherche coopérative sous horizon](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="coordination-slot-search"></a>

## Sélection de créneaux sérialisés — T20a/D97

`CoordinationSchedule` expose le graphe temporel au registre statique.
Un état combine l'indice de créneau et le nombre d'étapes réalisées
par corps. L'action zéro demande un maintien de tous les corps et
les actions suivantes désignent le membre qui avance. Chaque arc
coûte un créneau. A* utilise le nombre d'étapes restantes comme
borne inférieure. Dijkstra explore le même graphe. L'horloge,
l'horizon, les membres et les ressources de recherche ont des
limites explicites. Un identifiant ou un intervalle non représentable
est refusé. `noPath` concerne l'horizon et les programmes déclarés.

Le fournisseur de preuve reçoit le créneau complet et l'état de
progression. Il doit vérifier les étapes physiques, les maintiens,
les engagements, les branches de repli et les acteurs externes
applicables. La couverture manquante reste `missingData`. Le
fournisseur reste sans effet sur la scène. La publication utilise
les observations, les permis et les reçus du mouvement réel.

Pour A membres, l'encodage est contrôlé en O(A) à la construction,
sans allocation. Chaque expansion décode O(A) valeurs et utilise
O(A) octets de scratch à taille de valeur constante. Elle demande
au plus A + 1 vérifications d'arc. Les coûts de preuve et du registre
s'ajoutent à ce décompte. Le graphe complet n'est pas matérialisé.
Une recherche par intervalles sûrs réduirait les états de temps si
le maintien était établi sur chaque intervalle. Un réseau de
dépendances serait adapté à des événements déjà ordonnés. Ce modèle
sérialisé conserve une preuve par créneau et garde les mouvements
simultanés dans leur admission existante.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726),
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf),
[Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796).

Le goulet D63 propose les étapes physiques des deux corps. Pour
chaque créneau, le banc prépare le mouvement et le maintien avec
`prepareMovement` et vérifie leurs enveloppes avec
`verifyCoordinatedPhases`. L'ordre choisi est ensuite exécuté avec
les permis existants. Sur support et en volume, le rôle du refuge
peut être déclaré à gauche ou à droite. Les deux agents échangent
leurs positions au temps 10, en cinq créneaux. Le refuge fermé et
un acteur externe avec déplacement borné refusent l'échange avant
tout pas physique. L'oracle synthétique de trois membres vérifie
une attente commune imposée par le premier créneau.

| Domaine | Membre du refuge | Stratégie | Horizon | Créneaux | Contrôles | Crédits de sélection | Pic PMR (o) |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| Ground | 0 | A* | 6 | 5 | 16 | 1 810 | 2 792 |
| Ground | 1 | Dijkstra | 6 | 5 | 25 | 3 002 | 2 672 |
| Volume | 0 | A* | 6 | 5 | 16 | 1 682 | 2 656 |
| Volume | 1 | Dijkstra | 6 | 5 | 25 | 2 802 | 2 672 |
| Oracle à trois membres | — | A* | 4 | 4 | — | 154 | 1 264 |

Les pics couvrent la sélection et ses preuves dans le PMR, avec
les contrôles fixes et les données hôtes hors mesure. Les essais de
goulet changent à la fois le rôle et la stratégie. Le tableau ne
mesure donc pas leur effet séparé. Une révision pendant le contrôle
d'arc ou avant la copie invalide le résultat. Le raccord d'un chemin
déjà copié à la publication et à la réconciliation est traité dans
[D98](#coordination-slot-replay).

Les 16 tests ciblés et les consommateurs des SDK installés passent sous
Windows et Linux. Les quatre nouvelles catégories passent sous ASan/UBSan.
Les mesures concordent sur les deux OS. Formatage et nommage vérifiés.
Voir les [commandes](../tools/test/DEVELOPMENT.md).

<a id="coordination-slot-replay"></a>

## Publication des créneaux et reçus confirmés — T20a/D98

`CoordinationSchedule::readSlot` relit un arc du chemin copié sous sa
révision. Il vérifie l'indice, le successeur encodé, l'action et le
temps. Le résultat décode la progression de tous les corps dans
l'espace fourni. Une erreur de format, de révision ou de quota laisse
cet espace intact. Le coût est O(A) pour A membres, sans allocation.

`CoordinationReplay` emprunte les routes physiques déclarées, le
chemin copié et un emplacement par corps. Il ouvre un créneau avec
des observations synchronisées à l'ancre prévue et un propriétaire
prêt par corps. Chaque étape et chaque maintien nomment une révision
de modèle. Avant `submit`, le curseur vérifie le début réellement
préparé, le corps, la révision du modèle, les états complets et
l'horloge. L'hôte garde le contrôle atomique du permis et des effets.
L'ouverture coûte O(A²) comparaisons bornées pour distinguer corps et
propriétaires sans index alloué. L'approbation coûte O(1) et la lecture
des arrivées O(A), hors opérations des propriétaires physiques.

Un reçu inconnu ou dépourvu du permis correspondant conserve le
créneau ouvert. Le curseur attend les arrivées confirmées par les
`MovementExecution` existants. Elles doivent porter des observations
plus récentes, au même temps et aux états attendus. Une révision
invalide une prochaine publication. Le règlement d'un effet déjà
appliqué demeure possible sous la même autorité. Un calendrier sans
créneau peut être épuisé sans produire d'arrivée physique.

Le curseur garde un seul index pour la frontière du groupe. Il évite
un index par agent qui pourrait progresser sur des reçus différents.
Depuis le [lot JNI85](build.md#jni-coordination-replay), `approve` et
`settle` reçoivent de nouveaux prêts des autorités en vie. Le curseur
mémorise l'identifiant de leur instance. Une réadmission peut réoccuper
la même adresse avec la même révision publique. L'identifiant attribué
à la première participation détecte ce remplacement, ainsi que l'ordre
inversé ou la disparition d'un membre pendant le règlement. Le stockage
du curseur contient les données de frontière et des identifiants, ce qui
permet de relire les effets après la fin du prêt précédent.
L'horloge et les états suivent les hypothèses de suivi et de calendrier
explicite des sources. La réconciliation reprend l'identité de l'effet
original selon le protocole existant.
[LaValle, §7.1](https://lavalle.pl/planning/ch7.pdf),
[Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Le goulet D97 rejoue son calendrier complet au sol et en volume.
Le corpus refuse une révision après copie ou après préparation du
premier début. Il refuse aussi un mauvais successeur, des horloges
distinctes, un changement d'observation et la substitution d'un
modèle ayant pourtant les mêmes extrémités. Dans le cas de reçu
inconnu, l'effet terminal a lieu une fois. Un reçu sans permis ne
fait pas avancer l'index. La réconciliation confirme le reçu initial
et avance exactement d'un créneau. Si le calendrier a changé pendant
cette attente, le créneau réglé reste confirmé et le suivant est refusé.

Les 19 tests ciblés et le consommateur du SDK installé passent sur
Windows et Linux. Le goulet et les trois catégories de rejeu passent
sous ASan/UBSan. Formatage et nommage sont vérifiés. Voir la
[portée reproductible](../tools/test/DEVELOPMENT.md).

T20a est qualifiée pour les routes déclarées et les créneaux
sérialisés. Le corpus physique porte sur le goulet à deux corps.
Le cas à trois corps est un oracle de recherche. Les fenêtres de
bascule et le freinage anticipé d'un groupe ont leur propre portée.

<a id="coordination-simultaneous-slots"></a>

## Avance simultanée sous séparation continue — T40

Le mode simultané ajoute au calendrier une seule proposition conjointe
par état. Tous les corps dont le trajet est inachevé avancent d'une
phase. Les corps arrivés tiennent leur pose. Il faut au moins deux
corps actifs. L'action 0 reste le maintien, l'action i+1 désigne
le membre i et l'action G+1 désigne l'avance conjointe pour G membres.
La relecture vérifie le successeur complet avant de décoder les états.
Le rejeu et Studio choisissent chaque trajet ou maintien avec la même
question d'appartenance au créneau. Les passages régionaux continuent
de demander un seul membre par transfert.

Le [lot T51](studio.md#studio-bounded-subgroups) étend cette API
avec une liste optionnelle de sous-groupes sous la même révision.
Le calendrier facture leur validation et leur expansion au grant
existant. Le résultat conserve les membres exacts jusqu'au rejeu.
Le [mode T52](studio.md#studio-automatic-subgroups) peut proposer
les masques à partir de la progression sous
`maximumAutomaticSubgroups`. Avec ce mode, l'identité de
l'action dépend de l'état source. La limite peut donner
`unsupported` à l'épuisement si elle ne couvre pas toutes les
combinaisons.

Le nombre de phases restantes du plus long trajet borne le coût
en créneaux. Si la borne atteint l'horizon, une avance individuelle
qui ne la réduit pas est écartée avant la preuve physique. La source
garde O(G) de travail et de mémoire temporaire par expansion,
hors preuves et file de recherche. Elle offre au plus G+2 choix,
et l'action conjointe emprunte les compteurs existants. La relecture
prend O(G) et n'alloue pas. L'énumération de tous les sous-ensembles
pourrait découvrir d'autres solutions avec un coût exponentiel.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Andreychuk et al.](https://ijcai.org/proceedings/2019/6) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

Avec deux routes inégales et un troisième membre déjà arrivé,
A* et Dijkstra trouvent le même coût de deux créneaux. Le rejeu
refuse une action conjointe falsifiée sans écrire dans la sortie.
Le banc distingue un conflit prouvé d'une observation manquante.
L'[actuation Studio](studio.md#studio-simultaneous-coordination)
qualifie la séparation, les reçus et l'arrêt de deux corps.

<a id="coordination-progressing-prefix"></a>

## Créneaux de progression bornés — T41

Le calendrier peut accepter un préfixe. Il termine dès que toutes
les limites visibles sont atteintes ou à l'horizon si au moins une
phase a avancé. Un horizon rempli d'attentes ne donne aucune
progression. Chaque arc coûte G+1−M, avec G corps et M avances.
Une arrivée visible avant l'horizon a priorité. Entre deux préfixes
à l'horizon, le coût favorise le nombre de phases avancées. La borne
de recherche est le minimum du nombre de créneaux restant à
l'horizon et de la borne du calendrier complet.

Le chemin copié vérifie la frontière au même titre que les arcs
individuels. Une fin falsifiée sans progression est refusée avant
écriture des compteurs. Le banc A*/Dijkstra exerce une attente
imposée puis une avance à l'horizon, avec le même coût. Le progrès
est garanti pour le préfixe sélectionné. L'existence d'un autre
chemin hors de la fenêtre reste inconnue en cas de refus.
[Silver](https://ocs.aaai.org/Library/AIIDE/2005/aiide05-020.php) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

Le [conducteur Studio](studio.md#studio-rolling-coordination) renouvelle
la fenêtre après les reçus, en conservant les routes et les budgets.

<a id="coordination-group-braking"></a>

## Freinage anticipé d'un groupe engagé — T20b/D99

`ForceGroup::stopEarly` traite une demande explicite de tous les membres
à la même frontière observée. La durée couvre le freinage et le maintien
de chaque corps jusqu'à une échéance commune avant les endpoints nominaux.
Le groupe vérifie les observations et les séquences reçues, puis prépare
sur ses copies les profils de freinage D62. Un corps déjà au repos
prépare seulement un maintien. Les forces, les contacts et la géométrie
restent vérifiés dans l'hôte.

`verifyCoordinatedContinuations` réutilise le contrôle continu de D64
sur les traces qui remplacent les phases engagées. Il lie le premier
échantillon à l'état reçu et exige le repos à la fin. Les traces
participantes sont comparées deux à deux. Les voisins externes restent
couverts par les bornes du snapshot, y compris pendant le maintien.
Les révisions et les observations courantes sont revérifiées avant
la publication atomique. Chaque propriétaire règle son propre reçu.
Un rejeu après une réponse inconnue retrouve l'effet déjà publié.

Pour G membres, la transaction ajoute O(G) profils, vues et références
temporaires et O(G) contrôles de frontière, hors coût des callbacks
et du balayage. Elle emprunte un scratch borné et réutilisable entre
transactions. La preuve de séparation garde son plafond et ses
tranches existants. Les comparaisons des membres restent quadratiques
au pire. L'arène de l'hôte peut retenir les allocations libérées par
un contrôle jusqu'à la fin de la transaction. Aucun profil ni historique
supplémentaire n'est retenu après celle-ci.

La durée et les forces bornent l'arrêt réalisable. La frontière
atomique associe une seule combinaison de traces engagées aux effets.
Une bascule asynchrone ou un mélange de freinages et de continuations
demanderait de prouver les branches qui pourraient réellement coexister.
[Fraichard et Asama](https://doi.org/10.1163/1568553042674662),
[Ali et Yakovlev](https://arxiv.org/abs/2302.00776),
[Kondo et al.](https://arxiv.org/abs/2303.06222).

Le périmètre est le simulateur de forces sérialisé, sur support
horizontal ou en espace libre, avec une population et un domaine
physique valides jusqu'à l'échéance. Le contrôle repose sur une
borne conservatrice pour les voisins externes. Les effets au-delà
de l'échéance, les horloges indépendantes, les bascules mixtes et la
révocation générale relèvent d'autres qualifications.

Les cinq catégories couvrent l'arrêt observé au sol et en volume,
le reçu inconnu, le délai trop court, la couverture externe, le
conflit avec un pair déjà arrêté, la révision pendant la preuve et
le quota épuisé avant publication. Avec trois corps, la demande à
0,5 s maintient le repos jusqu'à 1 s pour 131 crédits par transaction
sur les deux OS, avec un endpoint nominal à 2 s. Le test de ressources
échoue avec un crédit de moins et réussit avec le grant exact.
Les 27 tests natifs et quatre tests Studio passent sur chaque OS,
avec les consommateurs installés. Sept catégories passent sous
ASan/UBSan. Format et nommage ciblé vérifiés.
Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="coordination-permit-revocation"></a>

## Retrait d'un permis de coordination — T20c/D100

`CoordinationPermitRegistration` est une inscription tenue par la politique
de permis de l'hôte. Elle lie une révision à la source, au corps, à
l'observation et à l'échéance. L'hôte vérifie toujours les engagements de
ses pairs et les contraintes physiques. Il engage l'inscription comme
dernière garde avant le premier effet. L'inscription ne retient aucune
liste de pairs. L'offre, la vérification du lien et le retrait coûtent
O(1) en travail et en mémoire par inscription,
hors preuve des pairs, validation physique et transport du reçu.

Retirer une offre la ferme avant effet. Retirer un permis déjà engagé
ferme l'inscription aux nouveaux départs et conserve sa protection.
Une révision déjà publiée ne peut pas être réémise. Le registre libère
la dépendance sur une observation postérieure de l'exécution liée,
dans la source prévue et à l'échéance commune. La position, la
vitesse, le support et l'état opaque doivent correspondre à
l'endpoint, avec les tolérances explicites de l'hôte pour la
position et la vitesse. Un écart laisse la protection en place.

Le reçu original reste chez le destinataire. Si sa livraison est
inconnue, le propriétaire du mouvement attend sa réconciliation.
L'hôte peut déjà avoir vérifié la fin physique et libéré la
dépendance. Le rejeu du même identifiant renvoie le résultat original
selon le protocole D61. Une révision physique périme une continuation
protégée et ne règle pas, à elle seule, la dépendance. Une politique
qui libérerait dès le retrait pourrait laisser un pair quitter son
occupation promise trop tôt.
[Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf),
[Kondo et al.](https://arxiv.org/abs/2303.06222),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Le pilote D61 consomme cette inscription sur l'hôte de forces
synchronisé. Les décisions et preuves entre plusieurs inscriptions,
la reprise après perte de couverture physique et les autres
destinataires restent à qualifier.

Les cinq catégories vérifient le retrait avant effet, le retrait en
phase engagée, les reçus de départ et de fin perdus, une révision
physique et le manque de crédits. L'inscription occupe 104 octets
sur les deux OS. Le départ observé du banc consomme sept crédits dans
l'hôte. Avec six, il refuse avant de lier la protection et restitue
son scratch. Les 19 tests natifs, deux tests Studio et le consommateur
du SDK installé passent sur Windows et Linux. Sept catégories passent
sous ASan/UBSan. Formatage et nommage ciblé vérifiés.
Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="coordination-mixed-braking"></a>

## Freinage pendant les avances du groupe — T20d/D101

Un pas explicite accompagné d'une population fraîche peut sélectionner
un freinage pour certains membres et l'avance nominale pour les autres.
Chaque freinage utilise le profil physique D62 et garde ses coefficients
dans l'état d'arrêt de l'hôte. Après le repos, cet état maintient le corps
jusqu'à l'endpoint nominal commun. Un autre membre peut rejoindre
l'arrêt à une frontière suivante. Le propriétaire garde son reçu
d'interruption en attente jusqu'à la fin commune. Les autres
propriétaires reçoivent leurs reçus d'avance individuels.

`verifyCoordinatedTraces` réutilise le balayage de groupe sur le
suffixe depuis l'observation courante. Il exige le départ exact des
traces et une durée commune. L'hôte vérifie les forces, le support et
le maintien. Il prépare les effets sur des copies et publie le groupe
ensemble. Un ancien snapshot, une couverture insuffisante, une
révision ou un quota épuisé bloquent tout nouveau pas. La commande
et l'intervalle déjà appliqués sont rejouables sans effet supplémentaire.
Après le premier freinage, les pas doivent conserver le mode de
vérification mixte tant que ce profil est engagé.

Pour G membres, le raccord conserve O(1) coefficients et métadonnées
dans l'état existant de chaque hôte et utilise O(G) vues temporaires
par pas. Le coût du balayage et des callbacks s'ajoute sous les
plafonds existants. Une preuve complète du suffixe est refaite à
chaque pas, avec les bornes de déplacement des acteurs externes.
La garantie couvre l'hôte synchronisé et les branches déclarées
jusqu'à la frontière commune, avec des incréments représentables
sur l'horloge partagée. Un conflit futur bloque le départ même
si une autre bascule, encore non engagée, pourrait l'éviter.

Le maintien prolonge les obligations physiques au-delà du premier
instant au repos. La preuve porte sur la combinaison effectivement
publiée. Une vérification limitée au prochain pas perdrait cette
contrainte et un saut à l'endpoint dépasserait les pas choisis par
les propriétaires.
[Fraichard et Asama](https://doi.org/10.1163/1568553042674662),
[Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf),
[Kondo et al.](https://arxiv.org/abs/2303.06222).

Le banc à trois membres observe les deux arrêts à 0,875 s et 1 s
et l'arrivée du dernier membre à 2 s, au sol et en volume. Les douze
transactions mixtes utilisent respectivement 2 711 et 2 681 crédits,
hors construction des snapshots. Le corpus couvre aussi le conflit
futur d'un maintien, une couverture perdue puis rétablie, la révision,
un reçu d'avance perdu et l'épuisement des quotas avant publication.
Les 25 tests natifs, trois tests Studio et le consommateur installé
passent sur les deux OS. Huit catégories passent sous ASan/UBSan.
Formatage et nommage ciblé vérifiés. Voir la
[portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="coordination-switch-window"></a>

## Fenêtre de bascule sous un permis — T20e/D102

`MovementContingencyWindow` expose une liste immuable de frontières
strictement croissantes et représentables sur l'horloge commune.
Chaque branche porte l'observation et le reçu de l'engagement qui
l'ancre. Le noyau exige une couverture jusqu'à la fin de la phase
dépendante pour chacune. Le permis porte la révision de la liste
entière. Un remplacement entre la preuve et le premier effet
périme l'admission.

Le balayage vérifie séparément le nominal et chaque branche qui peut
occuper la tranche visitée. Pour B tranches, K voisins et A branches,
il effectue O(B × (K + A)) comparaisons au pire, hors coût des bornes
fournies par l'hôte. Le noyau ne copie pas la liste et n'alloue pas
de scratch par branche. L'hôte de forces emprunte les profils et
charge leur vérification initiale en O(A). La sélection coûte
O(log(A + 1)) comparaisons sous crédits et O(1) scratch.

Sur l'hôte synchronisé, une demande choisit la première frontière
encore accessible. Le nominal mène jusqu'à cette frontière. Dès le
premier effet de freinage, l'instant et la révision de la branche
sont conservés pendant le freinage et le maintien. Un état initial
incompatible ou un profil changé refuse le pas. Après la dernière
frontière, une demande suit encore le nominal protégé jusqu'à la
libération. Le reçu d'arrêt reste en attente jusqu'au repos observé
après cette libération.

Les branches restent séparées pour préserver le dégagement entre
elles. La preuve couvre les instants déclarés. Une preuve couvrant
tous les instants d'un intervalle demanderait aussi des bornes sur
les freinages intermédiaires et leur réalisabilité.
[Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf),
[Ali et Yakovlev](https://arxiv.org/abs/2302.00776),
[Kondo et al.](https://arxiv.org/abs/2303.06222).

Le banc applique les deux profils de 0,5 s et 0,75 s sur support et
en volume. Après une demande à 0,875 s, il observe la continuation
nominale jusqu'à l'échéance. Un autre parcours admet le freinage à
0,125 s seul et refuse la liste qui ajoute un freinage conflictuel
à 0,625 s. Les autres cas couvrent la révision du permis, la
couverture trop courte, les dates non ordonnées et le quota épuisé.
Les 20 tests natifs, deux tests Studio et le consommateur installé
passent sous Windows et Linux. Sept catégories passent sous
ASan/UBSan. Formatage et nommage ciblé vérifiés. Voir la
[portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="coordination-simultaneous-permits"></a>

## Protections simultanées — T20f/D103

`ForcePermitCoordination` emprunte des emplacements de permis et
les preuves immuables de leurs pairs. Il lie chaque départ aux
observations et aux reçus appliqués, avant le premier effet. Chaque
emplacement réutilise l'inscription D100. Le retrait ou la fin
physique d'un dépendant règle uniquement son inscription. L'hôte
garde le résultat de chaque commande chez le corps concerné.

La protection d'un pair dure jusqu'à la plus tardive des échéances
actives. Avant un pas, chaque dépendant doit avoir rejoint
l'observation du pair. Un dépendant avance après ses propres pairs.
Le pair ne peut pas dépasser une échéance encore ouverte. La
composition suppose un hôte sérialisé et des pas ordonnés sur une
horloge commune.

Une bascule doit figurer dans toutes les preuves actives pour ce
corps. La sélection compare l'instant, la révision du profil et sa
couverture. Elle utilise l'intersection des branches, avec le
nominal comme trajectoire commune quand aucune bascule n'est
disponible. Une branche déjà appliquée conserve son identité.
Les profils et les listes restent chez le propriétaire.

Pour P emplacements et E entrées de pairs actives, le contrôle
d'un pas et la lecture des échéances coûtent O(P + E). Le premier
consomme des crédits, la seconde s'appuie sur les capacités
fixées à la composition. La recherche énumère le plus petit
ensemble de A branches, avec au plus S branches par preuve.
Elle coûte O(A × (P + E × log(S + 1))) au pire sous crédits et
O(1) scratch. Aucun historique de reçus supplémentaire ni
allocation n'est ajouté au coordinateur.

Les dépendances temporelles, les mouvements engagés et les reçus
restent trois responsabilités distinctes.
[Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf),
[Kondo et al.](https://arxiv.org/abs/2303.06222),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Le banc à trois corps libère séparément les échéances de 1 s et
2 s. Sur support et en volume, il choisit le freinage commun à
0,75 s et garde son maintien après la première libération. Avec
des listes incompatibles, le nominal continue jusqu'à la dernière
échéance. Le corpus couvre aussi le retrait pendant un reçu perdu,
le refus avant effet si une horloge est en retard et le quota
épuisé. Les 17 tests ciblés passent sous Windows et Linux. Cinq
catégories passent sous ASan/UBSan. Formatage et nommage ciblé
vérifiés. Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="external-avoidance-trace"></a>

## Séparation d'une trajectoire hôte — T21b/D108

`verifyAvoidanceTrace` vérifie une trajectoire continue proposée
par l'hôte, par exemple la courbe de forces d'un freinage. Elle
exige le corps, la révision, le repère, l'horloge et l'état exacts
du snapshot à son départ. Le premier échantillon doit retrouver
la position, la vitesse et l'état hôte observés. Le dernier état
doit être fini. L'hôte reste responsable des forces, des contacts
et de l'application de la même trajectoire.

La preuve réutilise le balayage D58 et les quotas des vérifications
de groupe. Un voisin externe est enveloppé par sa taille et son
déplacement maximal depuis l'observation, même s'il annonce une
politique réciproque. La couverture spatiale doit inclure la région
où un voisin peut rejoindre la trajectoire. La fraîcheur du
snapshot et l'horizon de déplacement sont deux conditions séparées.
La preuve d'un freinage s'arrête à la durée demandée. Pour un
maintien au-delà, l'hôte doit fournir une preuve qui le couvre.
Un refus pour couverture signale une séparation indécidable.

Pour une capacité de C indices, K voisins trouvés et B intervalles
visités, la preuve utilise **O(C + B × (K + 1))** travail, en plus
de la requête de voisinage et des callbacks de trajectoire. Les
indices, les voisins et la pile de subdivision utilisent
**O(C + profondeur)** espace temporaire. La vérification emprunte
la trajectoire le temps de l'appel. Un autre freinage requiert sa
propre preuve sur l'intervalle entier.
[Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox et al.](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Fraichard et Asama](https://doi.org/10.1163/1568553042674662)

Le banc utilise les courbes de forces du simulateur. Il refuse un
croisement entre deux extrémités libres, admet le détour et vérifie
un freinage à vitesse terminale nulle. Il vérifie aussi la
révision, le repère, l'horizon, la couverture partielle et les
quotas de voisins, de mémoire et de travail.
Les trois cas et quatorze régressions directes passent sous
Windows et Linux. Les trois cas passent sous ASan/UBSan Linux.
Le format et le nommage des deux unités modifiées passent.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="damped-elastic-steering"></a>

### Ressort amorti et suivi élastique — T150

`rgn.spring` fournit une préférence linéaire vers un point daté.
`rgn.elastic-follow` fournit la correction radiale autour d'une
distance préférée. Sa dérive de base est la vitesse de la cible,
à laquelle la composition peut ajouter un terme tangent.
`SteeringSpringSettings` fixe la raideur en temps⁻², l'amortissement
en temps⁻¹, l'intervalle maximal et la distance en unités de
longueur pour le suivi radial. Le profil doit les fournir.

Le calcul suppose une cible à vitesse constante et une rampe
linéaire de vitesse sur le pas. Pour le pas `h`, l'erreur
`e = positionCible − positionCorps` et la vitesse relative
`w = vitesseCorps − vitesseCible`, la nouvelle erreur vaut
`e′ = e − h(w+w′)/2`. Évaluer le ressort et l'amortisseur
à cette extrémité donne
`w′ = ((1 − kh²/2)w + khe)/(1 + dh + kh²/2)`.
Le calcul radial projette la vitesse relative sur l'axe de
la cible et substitue l'écart de distance à l'erreur vectorielle.
À coïncidence, une distance positive exige un axe et est refusée.
Une distance nulle conserve la dérive. Le ressort ponctuel peut
encore corriger un écart de vitesse à position égale.

Le retour explicite aurait utilisé l'erreur avant le pas.
Le retour en fin de rampe résout le même système en **O(1)** temps
et mémoire temporaire, sans allocation ni historique. Il sépare
le calcul du retour du modèle de locomotion. La saturation de
vitesse et d'accélération, les quotas du registre, le balayage du
corps et les reçus restent au pipeline commun. L'expiration porte
sur l'epoch courant. Un pas accepté ne certifie pas le mouvement
futur de la cible ni la convergence sous saturation ou contact.
[Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[Tan, Liu et Turk](https://faculty.cc.gatech.edu/~turk/my_papers/stable_pd.pdf) ·
[Baraff et Witkin](https://publications.ri.cmu.edu/large-steps-in-cloth-simulation).

Le banc natif contrôle le bilan à l'extrémité des rampes de
0,125 et 0,5 unité de temps. Sur support et en Volume, 16
phases observées du ressort réduisent les écarts de position
et de vitesse à moins de 0,01 dans leurs unités respectives.
Les cas radiaux conservent le terme tangent demandé après
application et reçu. Les tests couvrent aussi la coïncidence,
le plafond d'accélération, le refus sur obstacle avant
publication et la continuation refusée sur cible expirée.
Les 28 contrats ciblés passent sous Windows et Linux x64.
Le formatage épinglé passe. L'audit de nommage couvre 49
fichiers via huit unités sans diagnostic. Les 373 autres
fichiers sont hors de sa base ciblée.
Le [transport T151](build.md#spring-steering-binding) expose les
réglages aux évaluations et aux phases locales C et Java.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="lead-and-escort-steering"></a>

### Guidage en tête et escorte latérale — T152

LEAD suit le point `{avance, 0, 0}` avec une avance positive.
ESCORT suit `{0, côté, 0}`, où une distance signée positive
désigne la gauche et une négative la droite. Les distances
viennent de l'hôte. Le résolveur lit les axes avant, gauche et
haut dans le repère observé de la cible. Il ajoute à la vitesse
de l'origine celle due à la rotation du bras du point.

En C++, passer le décalage à
`resolveSteeringOffset(frame, offset, epoch, work)` et fournir
`result.target->view()` à la composition de
`steeringAlgorithms::rendezvous` tant que le résultat est vivant.
En Java, appeler `steering.targets().offset(frame, offset, epoch, limits)`,
puis utiliser le `Target` obtenu dans une composition linéaire
`rgn.rendezvous` avec un `rendezvousResponseTime` explicite.
À chaque frontière, vérifier le statut et résoudre à nouveau
avec l'observation courante avant de préparer la phase suivante.

Le rendez-vous corrige l'écart au point et reprend sa vitesse.
Le ressort amorti constitue une autre composition avec des gains
et un intervalle configurés. Les deux retrouvent la même vitesse
à l'équilibre. Un décalage en axes du monde ne suivrait pas le
virage. Déduire l'avant de la vitesse rendrait le placement
indéterminé au repos. La séparation, les contacts et le freinage
restent régis par la préparation et les reçus. Une politique de
choix du côté face à une menace relève de l'hôte.
[Reynolds](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Lynch et Park](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[Desai, Ostrowski et Kumar](https://repository.upenn.edu/bitstreams/4d6d3f32-2d5f-46f3-992c-2cae37685cb2/download).

Sur Windows et Linux x64, les 18 contrats natifs ciblés
et le contrat Java passent. Chaque parcours natif règle
16 phases de 0,5 unité de temps. Le corps observé reste
du côté attendu à chaque reçu. Les écarts maximaux sur
les huit dernières phases sont identiques sur les deux OS.

| Banc | Erreur de position | Erreur de vitesse |
| --- | ---: | ---: |
| LEAD Ground | 0,062508 | 0,016380 |
| LEAD Volume | 0,062508 | 0,016380 |
| ESCORT à gauche Ground | 0,063872 | 0,016293 |
| ESCORT à droite Volume | 0,062496 | 0,016292 |

Les cas d'expiration et d'obstacle conservent le propriétaire
jusqu'au freinage observé, sans publier la phase refusée.
Le contrat Java vérifie les trois placements au repos et
après virage, la co-motion et l'expiration. La réalisation
physique des recettes est qualifiée dans le banc C++.
Le formatage passe. L'audit de nommage couvre 33 fichiers via
l'unité modifiée sans diagnostic. Les 389 autres fichiers
sont hors de sa base ciblée.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="anchor-and-guard-steering"></a>

### Ancrage et garde de proximité — T153

ANCHOR compose `rgn.arrive` vers un point fixe. Le profil
définit le rayon d'arrivée, le rayon de ralentissement et
les plafonds de vitesse et d'accélération. La préférence
devient nulle dans le rayon d'arrivée. Le propriétaire
continue à observer le repos et à vérifier les contacts.

GUARD compose `rgn.maintain-band` avec une bande `[0, rayon]`
et un temps de réponse configuré. Dans le réglage de portée,
la distance préférée peut valoir zéro. La bande utilise
ses bornes. À l'intérieur et au bord, la préférence conserve
la vitesse de la cible datée ou zéro pour un point fixe.
À l'extérieur, elle corrige vers la borne haute. Le même
choix se construit en C++ dans `SteeringComposition` ou en
Java avec le terme linéaire pour ANCHOR et l'axe radial de
`Steering.Composition` pour GUARD.

Un maintien à distance fixe déplacerait aussi les corps
déjà à l'intérieur. Une zone de sécurité inviolable demande
une preuve de couverture de la trajectoire avec la dynamique
du corps. Ces recettes règlent des préférences sous les
limites physiques et le balayage commun. La cible du banc
est une référence cinématique. Si elle représente un corps
réel, l'hôte doit aussi le déclarer à la vérification de
séparation. La perception et le choix de réaction aux menaces
restent des décisions de l'hôte.
[Reynolds, arrivée et ralentissement](https://www.red3d.com/cwr/steer/Arrival.html) ·
[Khatib, champs de préférence et environnement](https://khatib.stanford.edu/publications/pdfs/Khatib_1986_IJRR.pdf) ·
[Ames et al., invariance](https://arxiv.org/abs/1609.06408).

Sur Windows et Linux x64, les 17 contrats natifs et le
contrat Java passent. Dans Ground et Volume, l'ancre à
trois unités arrête le corps à 0,375 dans un rayon de 0,5.
Une phase supplémentaire confirme le maintien avant la
libération de l'autorité au repos. Le garde partant à 3
unités revient à 1,945312 dans un rayon de 2 après 16
phases. Au centre et au bord, le corps conserve exactement
son écart avec la dérive de la référence. Les balayages
refusent un obstacle pour les deux recettes. L'expiration
d'une observation de garde refuse la continuation et le
freinage est réglé par le même propriétaire. Java vérifie
le ralentissement, la préférence radiale et l'expiration.
Le formatage passe. L'audit du nommage couvre 33 fichiers
via l'unité modifiée, sans diagnostic. Les 389 autres
fichiers sont hors de sa base ciblée.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="formation-ring-placement"></a>

### Place libre et anneau coordonné — T154

SURROUND compose `selectFreeFormationSlot` avec les places
angulaires déclarées par l'hôte. Le sélecteur lit le repère de
formation, les affectations et le voisinage du même instant.
Il écarte les identifiants déjà attribués à un autre corps,
puis translate la boîte observée du demandeur au point proposé.
La marge configurée élargit chaque axe. Les arrondis extérieurs
et la requête fermée traitent un contact de boîtes comme occupé.
Le résultat distingue une liste saturée, une couverture
manquante et un plafond de travail atteint.

L'ordre stable des identifiants fixe le choix. Pour S places
et A entrées d'affectation, le balayage utilise O(S × A + S)
crédits locaux, plus au plus S requêtes spatiales de comptage.
Le sélecteur utilise O(1) mémoire temporaire et retenue, sans
allocation. Un index supplémentaire des affectations réduirait
la recherche au prix d'un index à maintenir sous révision.
Les deux demandeurs peuvent proposer la même place. L'hôte
sérialise la publication et vérifie la révision de formation,
le voisinage et l'observation avant de publier. La preuve
d'occupation porte sur le volume d'arrivée à l'instant observé,
avec l'orientation actuelle du corps.

ENCIRCLE réutilise les emplacements de formation et l'admission
groupée. Le banc déclare trois bras à 120 degrés, résout leur
position dans un repère dont le centre translate et tourne,
puis prépare chaque phase de repos à repos. La vérification
de groupe balaie la trajectoire de chaque membre avant effet.
L'oracle compare le centre interpolé, les trois distances
entre corps, les reçus et les libérations à chaque endpoint.
Une permutation qui croise deux trajectoires reste refusée
alors que les deux emplacements sont distincts. Le banc
utilise un centre de référence. Une cible physique demande
sa propre couverture dans la preuve de séparation.

Une poursuite cyclique distribuée demanderait un modèle
de communication et de locomotion différent. Le présent
contrat couvre un anneau d'emplacements répartis et un
hôte synchronisé. La stabilisation autonome et les changements
d'effectif en mouvement restent ouverts. Le [binding C et Java](build.md#formation-slot-binding)
expose la sélection et la résolution d'une affectation publiée.
[Franchi, Stegagno et Oriolo](https://arxiv.org/abs/1307.7170) ·
[Sepulchre, Paley et Leonard](https://collaborate.princeton.edu/en/publications/stabilization-of-planar-collective-motion-all-to-all-communicatio/) ·
[Marshall, Broucke et Francis](https://www.control.utoronto.ca/~broucke/Webpapers/MarBroFra-TAC49-11-2004.pdf).

Les 17 contrats ciblés passent sous Windows et Linux x64.
Sur les deux plateformes, quatre phases de deux unités
de temps maintiennent un écart minimal observé de 2,593003
entre centres en Ground comme en Volume. Le sélecteur
refuse une boîte tangente, puis la révision écarte une
proposition concurrente après attribution. La saturation,
la couverture absente et le quota épuisé sont distincts.
Les régressions de freinage groupé passent. Le formatage
est conforme. L'audit couvre 65 fichiers via trois unités
sans diagnostic, avec 358 fichiers hors de sa base ciblée.
[Portée des tests](../tools/test/DEVELOPMENT.md).


<a id="smoothing-fixture-support"></a>

## Géométrie du banc de smoothing et référence du corps

Le contrôle des anciens lots pendant T171 a retrouvé un échec Ground avant
le smoothing : NO_PATH, un état exploré et aucun arc produit. Le témoin Linux
recompilé depuis HEAD `130e3ebbe`, avant la spline naturelle, reproduit le même
échec. Les sources courantes sont restaurées après comparaison dans le même
arbre ; aucune copie de SDK ou de worktree n'est conservée.

Le simulateur décrit le plan de contact du point de référence du corps.
La surface passée à Recast doit donc se trouver à
`world.plane() - world.physics.shape.bottomOffset()`.
Le banc plaçait ses triangles à zéro malgré un décalage inférieur de .1 :
les sommets rasterisés à .25, plus le décalage, sortaient de la couverture
verticale de .25 et tous les états échantillonnés étaient refusés.
La fixture de suivi utilisait déjà la bonne conversion (`f9c721ca3`).

Le banc de smoothing dérive maintenant les triangles de la même enveloppe.
Le contrat existant `rgn.navigation-smoothing-native-integration` passe sous
Windows et Linux, avec ses parcours Ground/Volume, libres/obstrués,
publication par le propriétaire et arrivée physiquement observée.
Les 21 autres contrats ciblés de smoothing passent aussi par OS. Cette
correction de géométrie du banc n'ajoute pas de capacité au moteur.

<a id="natural-cubic-smoothing"></a>

## Spline cubique naturelle et réalisation physique — T171, lot C++

U24 demande des passes natives composables ; U04/U07 imposent réglages publics
et ressources bornées ; U19–U22 conservent les modèles chez l'hôte. La précision
« naturelle » de l'utilisateur désigne une spline C² à dérivées secondes nulles
aux bords. Catmull–Rom ne remplit pas ce contrat par son seul nom.

Le registre commun expose `smoothingAlgorithms::naturalCubic`. Le paramètre
est le temps physique, avec intervalles positifs non uniformes. États, vitesses
et temps extérieurs restent fixes. La naturelle interpole les nœuds libres
ajustés ; un passage obligatoire doit rester une jonction protégée divisant
les fenêtres. Aucun retiming ou relâchement des états extérieurs n'est implicite.

La factorisation tridiagonale des dérivées secondes est commune aux trois
composantes et à deux adjoints donnant la sensibilité des vitesses extérieures
aux positions libres. Une projection QR à deux lignes choisit la correction
de norme euclidienne minimale sous ces vitesses, avec deux passages fixes
d'orthogonalisation, sans équations normales. Non-finis, pivots et normes hors
plage donnent une erreur numérique explicite. Le rang insuffisant peut mener
au refus, en conservant l'entrée, sans fausse preuve.

`SmoothingNaturalSettings` impose `maximumDisplacement` en longueur pour
les nœuds libres et `maximumAccelerationError` en longueur/temps² pour
les raccords réalisés. Aucun défaut caché. La première n'est pas une distance
continue maximale à l'ancien trajet ; toute la courbe reste physiquement validée.

`MovementModel::cubicReference` atteste facultativement quatre contrôles Bézier
relatifs à la position initiale, référence exacte interprétée par le modèle.
L'interpréteur déclaratif réutilise ses contrôles existants. Un modèle opaque
sans attestation conserve son parcours ; un échantillonnage fini n'est jamais
présenté comme une preuve de polynomialité. L'extension virtuelle est compatible
source par défaut, mais impose de reconstruire les binaires C++.

La surcharge `SmoothingPass::reshape` transmet les contraintes de courbe à
la transaction existante : dérivées de la référence réellement préparée, raccord
d'accélération et bords naturels sous la borne publique, corps/contacts, prix
exact et rollback. Les anciens appels gardent leur contrat. Les propriétaires
existants conservent modèles, versions, publication et autorité. Obstacle,
mauvaise réalisation, coût accru ou déplacement excessif refusent la proposition.
READY inchangé n'atteste pas de naturelle réalisée ; les statistiques de
reshapes/refus le distinguent. Une passe ultérieure peut modifier la propriété C².

Pour P phases et W phases dans la plus grande fenêtre admissible, les balayages
géométriques sont O(P), avec O(W) scratch et aucun état de solveur retenu.
Une fenêtre avance aussi sur refus, sans reprises chevauchantes de longueur W.
Chaque balayage débite le travail. Recherche de modèle, préparation hôte,
coût exact, allocations et sortie sont des coûts supplémentaires explicites.

Cinq catégories natives qualifient valeurs/dérivées analytiques et oracle
non uniforme par élimination/KKT rationnelle indépendant du solveur adjoint/QR ;
deux nœuds, rang insuffisant, points confondus, non-finis, timestamps sous-résolus
et translation à 10¹² ; Ground et diagonale réellement 3D sur l'hôte de forces
avec arrivée observée, collision à mi-proposition, modèle opaque et prix refusé ;
travail/scratch/sortie à leur limite et juste en dessous ; composition gradient
puis naturelle, fenêtres protégées, rollback et scratch libéré.

Les 22 tests ciblés, cinq nouveaux et dix-sept régressions directes, passent
sur Windows et Linux x64. Le banc mesure 914 crédits / 6 088 octets de scratch
pour 16 phases, puis 1 842 / 10 632 pour 32 phases sur les deux OS. Ce ne sont
ni du temps processeur ni du RSS ; aucune qualification Studio/Paper, bindings
ou de tous les profils n'en est déduite.

Alternatives : une naturelle temporelle sans ajustement refuserait couramment
les vitesses repos–repos ; une interpolation à dérivées imposées ne serait pas
naturelle. La projection bornée convient aux nœuds déclarés libres et garde
les états extérieurs. Une géométrie naturelle avec retiming demanderait une
réalisation hôte supplémentaire, non annoncée ici.

Fondements indépendants et limites :
[de Boor](https://pages.cs.wisc.edu/~deboor/pgs/cubspl.f),
[SciPy](https://docs.scipy.org/doc/scipy/reference/generated/scipy.interpolate.CubicSpline.html)
et [Boost Math](https://www.boost.org/doc/libs/latest/libs/math/doc/html/math_toolkit/cardinal_cubic_b.html)
définissent famille et alternatives, sans certifier nos mouvements.
[Stanford EE263](https://web.stanford.edu/class/archive/ee/ee263/ee263.1082/lectures/min-norm.pdf)
motive la projection minimale ;
[LAPACK DGTSV](https://netlib.org/lapack/explore-html/d6/ddb/group__gtsv_ga6b06a11b8e2dced10bc9cd3c20a09484.html)
la structure à plusieurs RHS et les échecs explicites ;
[LAPACK WN204](https://netlib.org/lapack/lawnspdf/lawn204.pdf) et
[Eigen](https://libeigen.gitlab.io/eigen/docs-nightly/group__LeastSquares.html)
la réorthogonalisation et les limites des équations normales.
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) distingue états et
validation de mouvement. Aucun code consulté importé ni dépendance runtime
supplémentaire. Le [transport C/Java de T171](build.md#natural-cubic-binding)
est depuis qualifié, avec les mêmes réglages et propriétaires.

Contrôles du lot natif : clang-format 22.1.8 conforme sur 441 fichiers possédés ;
nommage sans diagnostic via les quatre unités modifiées, 58 fichiers couverts.
Les 383 autres fichiers sont hors de cette base ciblée et ne sont pas audités
par ce résultat. Aucun changement du document utilisateur steering.txt.

<a id="fluent-steering-guards"></a>

## Gardes natives possédées pour le DSL — T172, première unité

U19/U25 demandent une composition définie en C++ puis projetée en Java.
L'audit a retrouvé un décalage : Java possède les expressions de garde
all/any/not, mais le C++ demandait une forêt d'indices empruntée. La nouvelle
`SteeringGuardBuilder` construit cette forêt ; elle ne choisit aucun mouvement.

`SteeringGuards` possède un programme immuable partagé. Le builder reçoit
limites de branches, nœuds, profondeur et octets, grant de travail et ressource
upstream. Il assemble all/any binaires, negate unaire et test, avec end explicite
pour chaque scope ouvert. Les racines suivent l'ordre des branches ; le fallback
reste une composition explicite fournie au sélecteur existant. Les prédicats
restent uniquement support et seuil inclusif de vitesse, déjà implémentés.

Fragment, avec limites, grant et seuil fournis par l'application :
```cpp
auto result = SteeringGuardBuilder(guardLimits, setupWork, memory)
    .all()
        .test({SteeringSupportCondition::present, {}})
        .negate()
            .test({SteeringSupportCondition::any, maximumSpeed})
        .end()
    .end()
    .test({SteeringSupportCondition::absent, {}})
    .build();
```

La construction écrit le préordre final directement. Pour N nœuds, temps
amorti O(N), stockage retenu O(N), parcours temporaire O(1) : les liens parents
remplacent une pile récursive et chaque fermeture vérifie ses enfants en O(1).
Aucun AST par nœud, copie de préfixe à chaque opérateur ou second évaluateur.
Les crédits mesurent append/fermeture/validation, pas le temps machine ni
l'allocation upstream. Le pic inclut les allocations demandées du programme/
contrôle et la croissance old+new du vecteur. Le contrôleur QuotaResource est
rapporté séparément par sa taille d'objet ; métadonnées d'allocateur et contrôle
standard de ce contrôleur ne sont pas présentés comme du RSS ou du payload.

Le stockage réutilise SharedResourceAllocator et QuotaResource. L'upstream
doit survivre à tous les résultats ; les allocations partagées conservent leur
contrôle de quota. La vue emprunte son résultat, jamais le builder ; son appel
direct sur un temporaire est interdit. Une copie partage le même stockage ;
un résultat déplacé laisse une vue vide. Le builder publie une fois et se scelle,
sans modifier un programme publié. Les fautes restent bloquantes et le terminal
ne remplace pas un premier refus de ressources par une erreur de scope.

Validation des prédicats et des forêts extraite dans steering/detail/, partagée
par le constructeur et l'ancien sélecteur. Son corps logique est conservé.
Toutes les racines sont validées ; un court-circuit ne masque pas un suffixe
malformé. Une observation non finie reste invalide, pas une condition fausse.
L'évaluation/les limites physiques, l'admission et l'autorité sont inchangées.

Alternatives : AST partagé agréable à composer mais allocation par nœud et
seconde représentation ; templates d'expressions adaptés aux formes statiques
mais plus complexes pour les formes runtime ; copies de forêts pouvant donner
O(N²). Les scopes explicites donnent ici une construction linéaire contrôlable.
Ils ne prétendent pas offrir déjà tout le DSL ni une nouvelle IA générale.

Sources indépendantes revérifiées :
[Core Guidelines R.20/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership)
pour ownership/types explicites,
[WG21 memory_resource](https://eel.is/c++draft/mem.res) pour allocation/durée de
vie, et [Boost Spirit, composition](https://www.boost.org/doc/libs/latest/libs/spirit/doc/html/spirit/qi/reference/operator.html)
pour comparer les modèles d'expression. Aucun code ou dépendance repris.
[Oracle Stream](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/util/stream/Stream.html)
rappelle la séparation construction/terminal et les limites des effets élidés :
les vérifications de sécurité RGN restent obligatoires. Ces références ne
fournissent ni nos quotas ni une preuve de faisabilité physique.

Les cinq catégories passent sur Windows et Linux x64 : logique/table de vérité
et préordre, refus/scopes/prédicats invalides, propriété après builder/copie/
déplacement, limites et composition avec seek/stop. Ressources : grant exact et
un crédit de moins, pic exact et un octet de moins, quotas branches/nœuds/
profondeur, allocation upstream refusée, réentrance d'allocateur, crédits externes
intercalés et absence de fuite. Les six régressions guard/conditional passent
aussi, soit onze tests ciblés par OS.

Mesures identiques sur les deux OS : 5 nœuds, 14 crédits, pic demandé 720 octets ;
16 nœuds, 34 crédits, 1 296 octets ; 32 nœuds, 66 crédits, 2 448 octets.
Aucun gain de temps processeur ou RSS n'est annoncé. Clang-format 22.1.8 conforme
sur 447 fichiers possédés ; nommage sans diagnostic via quatre unités,
15 fichiers couverts et 432 hors de la base ciblée. Les arbres existants sont
réutilisés, sans SDK ou rapport permanent supplémentaire.

**Cette unité ne clôt pas T172.** Le format C/Java et sa consommation sont
inchangés ; aucun test Java supplémentaire n'est annoncé. Java possède déjà
sa description de garde et une conversion mécanique, pas un évaluateur natif
recopié. Reste à composer les autres entrées possédées du DSL, leurs observations
fraîches et les profils, puis qualifier la chaîne physique complète C++/Java.

<a id="owned-steering-recipes"></a>

## Recettes de steering et observations possédées — T172, P04–P06

U19/U25 demandent un DSL natif composable avec parité de binding ; U04/U07
imposent réglages et ressources explicites. Le contrat SteeringComposition
existant emprunte six clés et sept observations. Un profil durable ne doit
pas conserver ces emprunts ni rendre fraîche une ancienne observation.

`SteeringRecipeBuilder` possède immédiatement les clés radial/tangential/
linear/normal/facing/drive, y compris celles d'une expression temporaire.
Le composant normalVelocity est une présence typée sans clé. Les limites
publiques portent sur les caractères sélectionnés et les octets demandés ;
le même grant de travail couvre la construction. Le terminal `build(registry)`
vérifie existence et rôle des clés, sans exécuter de callback ni retenir le
registre. Base linéaire/radiale/drive simultanée et normal + normalVelocity
restent incompatibles. Une clé inconnue n'est pas une recette disponible.

Exemple, avec limites/grant/ressource fournis par l'application :
```cpp
auto recipe = SteeringRecipeBuilder(recipeLimits, setupWork, memory)
    .radial(steeringAlgorithms::maintainRange)
    .tangential(steeringAlgorithms::strafe)
    .facing(steeringAlgorithms::faceTarget)
    .build(registry);
auto bound = recipe.recipe->bind(currentInputs, work);
auto preferred = registry.compose(bound.composition->view(), observed, interval,
                                  settings, work, memory, epoch);
```

Les statuts doivent être vérifiés avant d'accéder aux optionals dans ce
fragment. La recette contient les choix de modes, pas les observations, corps,
historique ou autorité. Les autres paramètres et observations sont fournis dans
le contrat canonique SteeringComposition à chaque bind : aucune seconde famille
de DTO de calcul. Les clés y sont absentes/vides ou identiques à la recette.
Un appel ne peut ajouter/remplacer un axe silencieusement. Les blocs normal/
facing/drive et normalVelocity doivent correspondre aux composants sélectionnés.

`BoundSteeringComposition` possède par valeur mouvement de cible, facing
observé, mouvement de cible facing, prédiction de déplacement, attitude cible,
vitesse angulaire cible et repère orbital. Les autres paramètres sont copiés
et les clés partagées avec la recette. Son état interne n'enregistre pas les
anciens pointeurs : view reconstruit les adresses vers le nouvel objet.
Copie/déplacement et destruction de la recette/source ne laissent pas de lien
vers l'ancien objet. La vue emprunte le résultat et doit être recréée après
un déplacement ; l'appel direct sur temporaire est interdit.

Une liaison réussie atteste cette matérialisation, **pas la faisabilité**.
Aucune requête monde, extrapolation, horodatage neuf, admission ou autorité
n'est ajouté. Le registre conserve fraîcheur/repère/capacités, les réglages
gardent leurs unités et l'exécution conserve ses contrôles physiques. Copier
une cible périmée ne la réactive pas ; l'hôte doit fournir une nouvelle
observation et refaire la liaison. Évaluer dans un autre registre impose
toujours ses propres contrôles d'enregistrement et d'axe.

Construction pour B caractères : O(B) copies/stockage des clés, six rôles
fixes, plus coûts des lookups standard de registre. Liaison : O(B) si elle
compare des clés fournies, sinon copie fixe O(1), sans allocation ni état
caché par agent. Les coûts atomiques de partage et les calculs/validations
suivants sont séparés. Le snapshot inline mesure **1 464 octets** sur les deux
plateformes : ce coût est local, réel et non nul. Le conserver dans un tableau
par agent coûterait autant par élément ; l'API ne le cache pas dans un cache.

Les allocations de recette utilisent QuotaResource/SharedResourceAllocator.
L'upstream survit aux copies et liaisons ; les contrôles de quota sont conservés
par le stockage partagé. Le pic inclut les allocations demandées et croissances
de chaînes ; le contrôleur de quota est rapporté séparément par sa taille
d'objet, hors métadonnées de l'allocateur. Pas de promesse de RSS ou de gain CPU.

Alternatives écartées : références hôtes durables (dangling/stale), observations
dans le profil (fraîcheur masquée), allocation de chaque liaison sur le tas
(churn), et duplication de tous les DTO d'axes. Les records canoniques sont
réutilisés et les calculs restent dans leurs algorithmes existants.
[Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) motive la séparation
choix/steering/locomotion,
[Core Guidelines R.20/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership)
l'ownership explicite, et [WG21 span](https://eel.is/c++draft/views.span)
la distinction entre vue et propriétaire. Les références PMR du
[lot de gardes](#fluent-steering-guards) restent applicables. Aucun code externe
ou dépendance nouvelle ; la documentation ROS inaccessible n'est pas une
source présentée comme vérifiée.

Cinq catégories nouvelles et leurs consommateurs directs passent sous Windows
et Linux x64 : **24 tests ciblés par OS**. Axes/composition canonique, propriété
des sept pointeurs après destruction/copie/déplacement, fraîcheur et refus,
grants/octets exacts puis un de moins, caractères plafonnés et absence
d'allocation de liaison sont vérifiés. Le parcours guarded-phase utilise
gardes possédées et recettes/liasons locales : leurs objets sont détruits après
préparation, avant les effets réellement intégrés Ground/Volume. Le balayage
d'une rotation qui touche l'obstacle reste refusé, et une branche non choisie
n'est pas exécutée.

La recette d'une clé de 120 caractères utilise 124 crédits et un pic demandé
de 441 octets sur les deux OS. Les lookups sont des coûts supplémentaires,
pas des comparaisons de caractères prétendument gratuites. Clang-format 22.1.8
est conforme sur 450 fichiers possédés ; nommage sans diagnostic via trois
unités, 39 fichiers couverts et 411 hors base ciblée. Les arbres existants sont
réutilisés, aucun rapport ou SDK nouveau n'est conservé. steering.txt est intact.

**T172 reste ouverte** : cette unité C++ ne qualifie pas la façade Java de
recette, son incorporation aux profils ou le DSL robotique complet. Le format
C/Java existant est inchangé ; son raccord est la prochaine action avant
d'ajouter d'autres familles natives au DSL.

<a id="profile-steering-recipe"></a>
## Choix de steering détenu par la configuration — T172 P30, raccord C++

Le résolveur possède une section optionnelle steeringChoice (recette/programme) dans
NavigationSettings/NavigationOverrides, sa permission NavigationOverridePolicy
et son origine NavigationOrigins. Il partage par valeur la recette immuable
existante, sans nouveau registry, table ou owner. Les réglages steering
restent une section indépendante et sont requis dans la configuration finale.

Comme les autres sections, absence signifie héritage ; une recette vide ou
moved-from est invalide, même remplacée plus tard. Les six clés sont bornées
par maximumStrategyKeyLength dans toutes les couches. Remplacement atomique,
common puis profile puis request ; une demande sans permission dédiée est
refusée même pour une valeur égale. La permission steering des paramètres
n'accorde pas celle des axes, et base ne peut élargir la permission du profil.

    NavigationOverrides profile;
    profile.steeringChoice = chosenRecipe;
    auto configured = NavigationConfigurationBuilder()
        .common(commonSettings, commonRevision)
        .profile(profile, profileRevision)
        .requestPolicy({.steeringChoice = true})
        .resolve(effectiveRevision, maximumStrategyKeyLength);

La construction initiale de chosenRecipe garde ses quotas/work/PMR et ses
statistiques. La configuration partage cette allocation, avec un handle fixe ;
l'upstream doit survivre à sa dernière référence/binding. Validation de six
axes en O(1), sans recopier leurs caractères. Les autres sections, atomiques,
contrôles/allocation de la recette et overhead d'allocateur sont séparés ;
aucune affirmation de mémoire totale nulle ou de gain CPU/RSS.

NavigationBuilder.composeSteering et la préparation physique commune des
phases/continuations appliquent ce choix aux observations courantes. Les clés
peuvent être omises, vides ou identiques ; un remplacement contradictoire est
refusé. Le chemin weighted-terms est refusé en présence d'une recette fixe.
Sans recette, les calculs directs existants restent inchangés. Un binding
unique sous le grant courant alimente préférence et endpoint/validation,
avec un snapshot inline : O(B) comparaisons chargées pour B caractères fournis,
O(1) stockage, aucune allocation de clés ; coût des services natifs/hôtes séparé.
Son travail rejoint le rapport de préférence, sans renouveler le grant.

Le modèle, le corps, les requêtes de monde, le sweep, l'admission, les reçus
et l'unique autorité restent ceux des services physiques existants. Gardes :
le choix d'une branche ne peut remplacer les axes fixes du profil. Une
préférence ne certifie aucune phase ; la recette peut disparaître après
préparation, les valeurs physiques préparées restent sous leur autorité.
La continuation exige toujours le même snapshot/révision et le grant restant.

Le [raccord C/Java de cette section](build.md#profile-steering-recipe-binding)
est maintenant qualifié. Les entrées ad hoc restent disponibles pour les profils
sans sélection fixe ; elles refusent la coexistence avec une recette configurée.
Le DSL reste défini d'abord en C++ et son grand chaînage possédé est à réaliser :
le binding ne remplace pas cette API native. Pas de nouvelle qualification
Studio, du DSL entier, de gardes durables ou de mouvements hôtes génériques
déduite de ce lot. Recompilation des consommateurs C++ et ABI C/Java 5 requises.

Alternatives écartées : pointeur de recette emprunté, copie des clés par appel,
propriétaire de sélection parallèle et permission confondue avec les paramètres
physiques. Le partage typé dans la configuration conserve un propriétaire
identifiable et le remplacement atomique existant, sans mutation en cours.
Trois références primaires indépendantes revérifiées :
[WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Core Guidelines I.4/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed),
[ROS 2 paramètres](https://design.ros2.org/articles/ros_parameters.html)
(texte de conception pour validation/autorité, pas preuve de nos résultats).

<a id="native-profile-composition"></a>
## Profil possédé et routing natif — T172 P31a

Le header public rgn/navigation/profile.h expose NavigationProfileBuilder,
NavigationRepairSettings, NavigationProfile et NavigationProfileBuild.
La configuration initiale est un snapshot NavigationConfiguration déjà
résolu, avec ses owners de mouvements, following et recette ; le builder
la capture par valeur. repair capture une clé possédée, des ressources
incrémentales et une révision. Les clés restent extensibles : build ne
fait pas de lookup de registre et ne promet pas qu'un mode est disponible.

Exemple de composition native, avec quotas/révisions choisis par l'hôte :

~~~cpp
#include <rgn/navigation/profile.h>
#include <rgn/planning/search_registry.h>

auto built = rgn::NavigationProfileBuilder()
    .configuration(std::move(resolvedConfiguration))
    .repair({std::string(rgn::searchAlgorithms::dStarLite),
             repairResources,
             repairRevision})
    .build(repairResolutionLimits, setupWork, memory);
if (!built.profile) {
    // Inspect built.status and built.movementIssue; no profile was published.
    return;
}
auto profile = std::move(*built.profile);
~~~

profile.configuration conserve la stratégie statique et sa révision ;
profile.repair est absent sans sélection explicite, ou possède le snapshot
de réparation. Les copies et déplacements du résultat gardent les tables
partagées ; les vues des configurations empruntent toujours leur owner.
Le PMR d'origine doit survivre à toutes ses copies. Le builder lui-même
est un setup sérialisé, non copiable/non déplaçable.

Le terminal charge son assemblage au grant explicite puis délègue au même
résolveur pour la réparation. Une base issue d'une demande, une révision
invalide/identique, une permission manquante, une limite ou une réentrance
refuse tout le résultat ; pas de fallback silencieux sur le statique.
Les plafonds fournis au terminal s'appliquent à la dérivation ; le snapshot
statique possède déjà son contrat de résolution. Zéro reste explicite.

Ce profil n'est ni un plan, ni une autorité. Les registres et mondes restent
aux opérations de navigation existantes. Le corps actif, le but, les voisins,
les observations et les permissions liées à une proposition ne sont pas
figés par ce builder. Il ne réalise pas encore le grand profil fluent
common/profile/request et ses sous-chaînes non résolues.

Complexité : pour S octets/entrées standard de navigation, M mouvements
hérités et F unités clés/poids following, capture/copie O(S), handles O(1),
dérivation O(M + F + S) selon le résolveur. Aucune table payload n'est clonée.
Les allocations standard de valeurs et le coût des extensions/allocateurs
sont distincts des compteurs PMR de tables ; aucun plafond RSS agrégé ou
gain de performance n'est déduit de ce partage.

[Décision, alternatives, cartographie et sources](architecture.md#native-profile-composition).
[Preuves et limites](build.md#native-profile-composition).

<a id="native-profile-requests"></a>
## Demande atomique sur profil C++ — T172 P31b

NavigationProfile::request reçoit NavigationProfileRequest et retourne
NavigationProfileBuild. L'entrée est une vue SYNCHRONE : la référence
NavigationOverrides, ses spans et ceux des mouvements restent valides et
inchangés jusqu'au retour. Ce terminal ne promet pas une capture durable
d'une chaîne qui survit à son expression. Le résultat possède ses valeurs.

Avec un profil dont la réparation est activée :

~~~cpp
rgn::NavigationOverrides changes;
changes.search = requestSearchLimits;
auto resolved = profile.request(
    {changes, requestRevision,
     rgn::NavigationRepairRequest{repairRevision, {}}},
    resolutionLimits, requestWork, memory);
~~~

L'absence d'override dans NavigationRepairRequest hérite de la sélection du
profil. Pour la remplacer, NavigationRepairOverride porte une clé empruntée
pendant l'appel et les ressources incrémentales ensemble. Sans réparation
dans le profil, omettre ce rôle et sa révision. configuration.incremental
n'est pas un deuxième canal pour sélectionner la réparation. La clé reste
extensible, validée comme configuration ; le registre est consulté lors
de la recherche, sans présumer de sa disponibilité ici.

validRequestRevisions est un précontrôle de provenance et de fraîcheur :
il ne valide ni permissions, ni physique, ni admission. request vérifie le
même contrat. Les nouvelles révisions sont valides, distinctes entre elles
et différentes des snapshots de départ. Une demande dérivée ne devient
pas une autre base. Les deux résolutions partent toujours de configuration
originale, sous le même grant et les permissions du résolveur.

Le profil possède sa configuration statique. Depuis
[P31c1](#shared-navigation-configuration), chaque NavigationConfiguration
partage son état immuable ; repair est un optional de ce petit handle.
Le wrapper shared_ptr supplémentaire de P31b a été supprimé.
Le résultat n'a aucune autorité, observation ou budget retenu. L'upstream de
résolution doit survivre à tous les snapshots, même sans tables. Les réglages
standard et le contrôle du snapshot restent hors des compteurs de tables.

Pour chaque famille de tables, un plafond B couvre les deux résolutions :
si le premier résultat retient r1, le second reçoit B-r1. Le total publié
est r1+r2, le pic max(p1, r1+p2), avec calculs bornés avant opérations
non signées. NavigationProfileBuild.memory expose ces quatre totaux :
movementResidentBytes/movementPeakBytes et
followingResidentBytes/followingPeakBytes. Les blocs hérités partagés
ne constituent pas une nouvelle allocation. Les compteurs sont nuls
sur échec parce qu'aucun résultat n'est publié ; les crédits et allocations
temporaires déjà consommés ne sont pas remboursés ni annoncés nuls.

Les temporaires restent locaux jusqu'au succès des deux résolutions.
Une erreur de la seconde libère les deux propositions et conserve son
ConfigurationStatus/movementIssue, sans fallback ou retry automatique.
Les appels distincts isolent leur état ; l'hôte fournit la synchronisation
nécessaire aux upstreams et ne mute pas les entrées depuis un callback.
Le transport conserve son CallGuard non réentrant, son thread et ses bits
externes ; il ne recopie plus les règles d'assemblage ou de plafond.

[Sources, alternatives, coûts et limites](architecture.md#native-profile-requests).
[Preuves ciblées](build.md#native-profile-requests).


<a id="shared-navigation-configuration"></a>
## Snapshots et captures durables natives — T172 P31c1

NavigationConfiguration détient un état privé partagé constant : settings,
origines, provenance, politiques et propriétaires de tables/recette. Copies
et moves acquièrent le même état sans allocation ni duplication de clé/passe ;
les sources déplacées restent utilisables. Une révision dérivée possède un
nouvel état, avec les tables inchangées partagées. Aucun état publié n'est muté.

NavigationBuilder::configuration et NavigationConfigurationBuilder::base
capturent ce handle, y compris depuis un temporaire. Par exemple, une fois
le profil résolu :

~~~cpp
auto pending = rgn::NavigationBuilder()
    .configuration(resolvedProfile.configuration);
// Le profil peut disparaître ; pending retient sa configuration choisie.
// Les autres entrées du builder (hôte, registres, etc.) gardent leur contrat.
auto inherited = rgn::NavigationConfigurationBuilder()
    .base(resolvedProfile.configuration);
// Une opération ultérieure utilise le même snapshot, même si la variable
// resolvedProfile a été réassignée entre-temps.
~~~

Ce sont des captures résolues réellement possédées ; common/profile/request,
leurs spans/strings et les autres setters empruntés ne deviennent pas durables
par transitivité. Les ressources hôte/PMR restent à fournir selon leur contrat.

withoutMovementSelection est une projection explicite O(S) sur les settings
possédés, avec une nouvelle allocation état/contrôle sur l'upstream durable
du snapshot. Elle partage following/recette, mais abandonne vraiment table,
politique, provenance et statistiques de mouvements ; aucun parent caché
ne retient cette table. Une allocation refusée lance bad_alloc comme les
copies allouantes de l'ancien contrat, sans changer la source.

La copie de handle est O(1), sans allocation. La dernière libération peut
détruire settings et tables, avec le coût de l'upstream et des modèles ; cette
destruction n'est pas annoncée O(1). Les nouvelles résolutions et projections
paient leurs métadonnées fixes même avec un plafond de tables nul. Ces octets
ne sont pas inclus dans NavigationProfileMemory ni dans les statistiques de
tables ; leurs zéros ne promettent pas un profil de taille nulle.

L'affectation publie le handle complet avant de retirer l'ancien owner.
Les setters de capture gardent leur garde busy pendant les callbacks de
désallocation ; leurs opérations imbriquées sont refusées. L'immuabilité
n'ajoute aucune synchronisation à une ressource PMR ou à une extension hôte.

[Décisions, alternatives et trois sources indépendantes](architecture.md#shared-navigation-configuration).
[Qualifications et mesures bornées](build.md#shared-navigation-configuration).
Le grand DSL C++ et sa parité Java restent dans T172.


<a id="captured-navigation-input"></a>
## Capturer une composition non résolue — T172 P31c2

NavigationConfigurationBuilder::capture fige les entrées actuellement fournies
dans un NavigationConfigurationInput immuable. L'entrée détient les clés et
passes de smoothing, poids/axes de following, sélections et surcharges de
mouvements/durées ; elle partage catalogue, base, modèles et recettes possédés.

~~~cpp
auto captured = rgn::NavigationConfigurationBuilder()
    .common(commonSettings, commonRevision)
    .profile(profileOverrides, profileRevision)
    .requestPolicy(requestPermissions)
    .movements(catalogue, selectedKeys, movementRevision, movementOverrides)
    .movementRequestPolicy(movementPermissions)
    .capture(captureLimits, setupWork, durableMemory);

// Après succès, les records/listes d'entrée peuvent disparaître.
// Les upstreams et programmes hôtes partagés gardent leur contrat de durée de vie.
if (captured.input) {
    auto resolved = captured.input->resolve(
        configurationRevision, resolutionLimits, requestWork, resultMemory);
    // Le résultat publié possède ses valeurs ; captured.input peut être fermé.
}
~~~

Les références restent valides jusqu'au retour de capture. Un temporaire passé
dans LA MÊME expression que capture est admis ; appeler capture plus tard sur un
builder dont les entrées sont déjà détruites reste invalide. Les setters
synchrones existants ne changent pas silencieusement de contrat. Le DSL durable
doit retenir l'input capturé, pas son builder emprunté.

NavigationCaptureLimits possède maximumKeyBytes, maximumPasses, maximumWeights,
maximumMovementItems, maximumDurations et maximumBytes : sommes sur toutes les
couches et listes fournies, même si une couche sera remplacée à la résolution.
Une stratégie simple de smoothing compte une passe ; les items comptent clés
de sélection et patches. Zéro reste zéro. Les capacités physiques, coûts et
durées ne sont pas validés par la capture ; le résolveur canonique reste l'unique
responsable de leurs permissions, versions et cohérence.

Le grant fourni couvre l'acquisition : éléments et caractères chargés avant
copie/allocation variable. Il n'est pas retenu ou renouvelé. Les octets demandés
du nouveau stockage PMR incluent état/contrôle d'input, conteneurs et croissance ;
le contrôle de quota lui-même est upstream-owned et rapporté séparément.
Les compteurs de travail/unités peuvent décrire un préfixe refusé ; aucun input
partiel n'est publié. Sur échec, résidence publiée nulle, pic temporaire demandé
conservé. Copies de l'input : partage O(1), sans parent supplémentaire.
Une instance déplacée sans owner refuse resolve avec invalidSettings.

resolve matérialise ses clés/passes dans les records standard du résolveur
existant, après charges explicites, puis réutilise intégralement sa validation.
Ces temporaires ont une taille logique bornée par l'input mais leurs capacités,
contrôles standard et valeurs publiées ne sont pas comptés dans la limite PMR
de capture. Ce contrat ne constitue pas une borne mémoire/RSS du moteur entier.
Chaque résolution a ses temporaires/grant/PMR fournis ; l'immutabilité ne rend
pas un upstream ou un modèle hôte automatiquement utilisable en concurrence.

[Décisions, alternatives et trois sources indépendantes](architecture.md#captured-navigation-input).
[Qualifications ciblées](build.md#captured-navigation-input).
Les sous-chaînes de famille lisibles, conditions durables, agent/monde/but et
leur exposition Java restent dans le grand DSL T172.


<a id="native-profile-subchains"></a>
## Routing et smoothing fluents en C++ — T172 P32

Le constructeur de composition de NavigationProfileBuilder accepte un
NavigationConfigurationInput commun capturé, ses révisions profil/effective,
NavigationCompositionLimits, le grant setup et son upstream. Ce mode ajoute
une couche de profil au résolveur existant, puis utilise l'assemblage canonique
de réparation. Il n'accepte pas un input déjà attaché à un profil/requête/base.

~~~cpp
rgn::NavigationProfileBuilder explorer{
    capturedCommon, profileRevision, configurationRevision,
    compositionLimits, setupWork, durableMemory};

auto built = explorer
    .routing()
        .search(rgn::searchAlgorithms::aStar, searchLimits)
        .repair(rgn::searchAlgorithms::dStarLite, repairLimits, repairRevision)
        .end()
    .smoothing(smoothingParameters)
        .then(rgn::smoothingAlgorithms::greedyShortcut)
        .then(rgn::smoothingAlgorithms::catmullRom)
        .end()
    .build(resolutionLimits, resolutionWork, resultMemory);
~~~

Chaque argument de limites/réglages est fourni par l'hôte. capturedCommon vient
de NavigationConfigurationBuilder::capture ; catalogue et sélection peuvent y
figurer. L'input peut aussi contenir une couche profil de la même révision que
le constructeur : ses sections sont complétées par les sous-chaînes disjointes.
Déclarer le même bloc dans l'input et dans une sous-chaîne est invalide, même
pour des valeurs égales ; aucune section n'est rabattue dans common. Une autre
révision profil, une base ou une requête reste refusée. Les douze sections
conservent leurs valeurs, origines et propriétaires, dont following et recette.
Voir le [raccord des sections capturées](architecture.md#captured-profile-completion)
et ses [preuves ciblées](build.md#captured-profile-completion).
La politique commune doit autoriser les champs stratégie/incrémental
nécessaires à la dérivation de réparation. Le choix initial de recherche dans
la couche de profil ne donne pas un droit aux futures requêtes.

Les sous-chaînes Routing et Smoothing sont des proxies empruntés au propriétaire
nommé explorer ; les getters refusent un parent rvalue direct. search/repair/then
retournent un petit proxy par valeur, end retrouve le parent. Les clés, même
temporaires, sont copiées lors de leur ajout. Un proxy ne prolonge pas le parent.
Les copies du résultat publié conservent leurs données après destruction du
builder, de l'input et des proxies.

routing absent hérite de la recherche commune ; repair absent n'en ajoute pas.
search remplace clé ET limites statiques, repair remplace sa paire clé/ressources
et sa révision. Les clés sont extensibles : aucun solveur n'est créé au setup,
une clé absente est refusée au moment réel d'utiliser le registre.

smoothingParameters contient les paramètres fixes, un maximumPasses explicite
et aucune sélection préexistante. Une seconde déclaration smoothing est refusée.
then ajoute exactement une passe dans l'ordre fourni ; les doublons sont
conservés. Une section sélectionnée sans passe est invalide. Gradient et spline
naturelle utilisent leurs réglages typés existants. L'absence de smoothing hérite
du commun ; aucune autorisation de déformer les mouvements n'est ajoutée.

NavigationCompositionLimits borne maximumKeyBytes (somme recherche/réparation/
passes), maximumPasses et maximumBytes demandés vivants/pic du nouveau stockage.
Les déplacements de conteneur lors d'une croissance sont chargés avant celle-ci ;
la mémoire temporaire de croissance partage le quota. compositionStatistics expose
travail setup, caractères, passes, résidence/pic et contrôle de quota séparé.
Ces coûts n'incluent pas l'input partagé, les capacités/métadonnées standard de
matérialisation/publication ou l'allocateur hôte.

Le grant setup survit au premier build, puis n'est plus consulté par ce mode
scellé ; chaque résolution utilise le grant explicite de build. Le premier
résultat réduit les plafonds de tables disponibles pour la réparation ; totaux
et pic combinés sont calculés par le propriétaire natif existant. Aucun résultat
partiel, élargissement de permission, retry ou budget renouvelé implicitement.
Le mode historique configuration(snapshot)/repair conserve ses usages et ne se
mélange pas avec la nouvelle composition.

[Décisions, alternatives et quatre sources indépendantes](architecture.md#native-profile-subchains).
[Preuves et limites](build.md#native-profile-subchains).

Le [transport C de ces sous-chaînes](build.md#native-profile-composition-transport)
invoque le même constructeur et le même terminal : capture commune/profil,
sélections par clés, quotas et diagnostics explicites. La [façade fluide Java
de ces sous-chaînes](build.md#java-profile-subchains) utilise maintenant cet appel ;
ses acquisitions et effets sont qualifiés dans le périmètre documenté.
Ce vocabulaire ne couvre pas encore le profil complet, ses conditions, le corps/
monde/but ou leur façade Java. Les services correspondants restent ceux du kernel.


<a id="native-profile-steering-subchain"></a>

## Steering du profil par sous-chaîne native — T172 P34

NavigationProfileBuilder::steering(SteeringSettings) retourne un proxy par valeur,
avec recipe(SteeringRecipe), avoidance(AvoidancePhaseSettings) et end(). Il partage
la recette, copie les réglages, puis passe leurs trois sections disjointes au
même résolveur de profil. Les settings sont déclarés une fois ; les deux sélections
peuvent être remplacées avant le premier terminal, sous les mêmes quotas/gardes.
Leur origine est profile, les permissions de requête restent celles de l'input.

Le parent nommé et la ressource upstream de la recette survivent aux utilisateurs
de leurs vues/partages. Aucun voisin, observation, programme de garde emprunté ou
mouvement n'est retenu par ces setters. Le steering calcule une préférence ; les
modèles hôtes, le corps, le monde courant et l'autorité existante valident/réalisent
les phases. Le raccord des gardes durables aux profils reste ouvert ; la [façade de cette
sous-chaîne C/Java](build.md#fluent-profile-sections-binding) est maintenant qualifiée.

[Exemple C++, 28 contrôles par OS, compteurs et exclusions](build.md#native-profile-steering-subchain),
[décisions, alternatives et quatre travaux indépendants](architecture.md#native-profile-steering-subchain).

<a id="owned-steering-program"></a>
### Programme de steering possédé — T172 P35a

Le contrat natif `rgn/motion/steering_program.h` assemble les propriétaires de
gardes et recettes existants. `SteeringProgramBuilder(guards, limits, work, memory)`
acquiert chaque recette via `when(recipe)`, dans l'ordre des racines, puis un
`otherwise(recipe)` obligatoire et unique. Les setters partagent immédiatement
les payloads ; les sources et le grant de setup peuvent disparaître après
publication. Les upstreams, eux, doivent survivre à tous leurs partages.

```cpp
// guards contient ici une seule racine ; recettes préalablement publiées.
auto built = rgn::SteeringProgramBuilder(guards, programLimits, setupWork, memory)
    .when(conditionalRecipe)
    .otherwise(fallbackRecipe)
    .build();
// freshInputs contient une composition par choix, fallback compris.
auto binding = built.program->bind(freshInputs, observed.state, runtimeWork);
```

L'hôte vérifie les statuts avant de consommer les optionals de cet extrait.
`bind` appelle le même `selectSteeringBranch`, puis uniquement le
`SteeringRecipe::bind` choisi. Il ne lit pas les contenus des entrées inactives,
mais exige une table de la bonne taille et des observations d'agent valides.
Le résultat rapporte le travail et la branche, même si sa liaison refuse.
Le snapshot possède les records pointés de la composition et les clés de sa
recette ; il survit au programme et aux données hôtes. `guards()` et `choice(i)`
retournent des valeurs partagées, y compris sur un programme temporaire.

`maximumChoices` inclut le fallback ; `maximumBytes` borne le bloc/table PMR,
hors payloads hérités, métadonnées upstream et contrôleur de quota. Construction
amortie O(C), stockage O(C) pour C choix ; bind O(N + K) pour N nœuds de garde
et K caractères de clés explicitement fournis, mémoire temporaire O(1), sans
allocation. Les coûts de refcount, de calcul des stratégies et de physique
restent distincts. Pas de nouvel AST, d'état d'agent ni de callbacks de contrôle.

Une garde exprime une préférence. Registre, configuration, modèle hôte, corps,
géométrie et autorité existants vérifient encore fraîcheur et faisabilité.
Un refus choisi ne tente jamais une autre branche. Le [raccord aux profils natifs](#profile-steering-program)
complète ce contrat ; le transport C/Java du programme reste à réaliser. Ce contrat n'achève
ni T172 ni le DSL général. Les seuls prédicats disponibles restent support et
seuil inclusif de vitesse, composables par les opérateurs de gardes existants.

[Décision et sources](architecture.md#owned-steering-program),
[qualification ciblée et limites](build.md#owned-steering-program).

<a id="profile-steering-program"></a>
### Choix de steering typé dans le profil — T172 P35b

Le champ natif `steeringChoice` est un `optional<SteeringChoice>`, avec
`SteeringChoice = variant<SteeringRecipe, SteeringProgram>`. Une seule permission
et une seule origine portent le même nom. Absence hérite ; profil/requête
remplacent le bloc entier selon le résolveur existant. La demande exige sa
permission et ne peut l'élargir depuis une base. Capturer un profil puis lui
ajouter un autre choix fluent est une collision, même entre types différents.

`NavigationProfileBuilder::Steering` propose `recipe` et `program`, remplaçant
la même valeur possédée avant le premier terminal. Aucun alias natif obsolète
`steeringRecipe` n'est conservé. Les champs C/Java de ce nom restent le wire de
la recette fixe ; ils sont adaptés au choix typé sans en annoncer le programme.

Les mêmes `composeSteering`, `buildSteeringExecution` et `continueSteeringExecution`
consomment un `SteeringRequest` : composition unique ou `SteeringProgramInput`
contenant une table fraîche. Un programme configuré exige cette table et choisit
son index via le sélecteur existant. Une composition isolée, des termes pondérés
ou une sélection ad hoc ne peuvent le remplacer. Recette fixe/absence de choix
exigent une composition unique. `SteeringEvaluation.branch` rapporte la branche
du programme, y compris au refus après sélection ; il n'est pas une certification.

`bindSteeringChoice` délègue aux bind existants ; un snapshot unique alimente
préférence et préparation physique, sous le même owner/grant de continuation.
Les upstreams de tous les payloads partagés restent détenus par l'hôte. Aucune
observation/table n'est conservée dans le profil. Le programme cache la taille
maximale de ses clés à l'acquisition (six axes fixes, O(1)) ; le résolveur peut
vérifier le plafond en O(1), même avant un grant, sans parcourir les branches.

[Décision, sources et limites](architecture.md#profile-steering-program),
[qualification et coûts mesurés](build.md#profile-steering-program).

<a id="steering-observation-acquisition"></a>
### Acquérir seulement les observations choisies — T172 P35c1

`SteeringObservationSource::acquire(index, recipe, work)` reçoit la recette que
le kernel a choisie et retourne un `SteeringRecipeBinding` possédé. Le source
acquiert ses données et utilise cette recette pour les lier ; ses temporaires
peuvent disparaître au retour. `SteeringProgramQuery{choices, source}` indique
la cardinalité complète (fallback compris) sans évaluer/décoder les branches
inactives. Cette entrée de `SteeringRequest` est acceptée par les mêmes méthodes
de préférence, préparation et continuation d'un profil conditionnel.

Le programme valide sa forme et sélectionne une fois avec le même sélecteur que
l'entrée par table. Il réserve un crédit avant l'unique acquisition, puis
vérifie statut/forme et identité du payload de recette du binding. Même des clés
identiques ne permettent pas de fournir une autre recette. Il rapporte les
crédits réellement consommés, pas le compteur fourni par le source. Épuisement
ignoré, exception ou résultat incohérent ne publient aucun binding ; l'index
choisi reste inspectable, sans seconde tentative ni fallback implicite.

Un pin local du programme maintient conditions et recettes pendant le callback,
même si ses autres owners sont retirés. Le programme ne conserve pas le source,
sa table ou les observations. L'appelant maintient source et upstreams vivants,
sérialise leur usage ou fournit des sources/grants distincts avec upstreams
synchronisés. Le source ne réentre pas son propre acquire ; il n'existe aucun
busy flag global du programme. Navigation/exécution gardent leurs protections.

Le dispatch est O(1), sans allocation ni copie de C snapshots pour C choix.
La validation/sélection garde son coût O(N), pour N nœuds, et la liaison lit K
caractères explicites en O(K), avec un snapshot inline O(1). Les coûts propres
du source sont additionnels, mais son travail doit utiliser le même grant et sa
mémoire rester bornée par son propriétaire. La frontière ne borne pas un
callback arbitraire qui violerait ce contrat. Fraîcheur, capacités et faisabilité
restent aux validations existantes ; le source n'est ni une IA ni une autorité.

Le transport/DSL Java du programme reste ouvert. À ce stade Java possède des
expressions de gardes en données, pas un handle de `SteeringGuards` natif. Le
nouveau rôle C++ prépare leur raccord sans déplacement de calcul vers Java.

[Décision, alternatives et sources](architecture.md#steering-observation-acquisition),
[preuves ciblées et limites](build.md#steering-observation-acquisition).


<a id="steering-program-transport"></a>
## Capture de gardes et programme C — T172 P35c2a

U06/U19/U25 : les expressions ont leur propriétaire C++ avant leur exposition.
SteeringGuardBuilder.forest(span, conditions) capture immédiatement une forêt
préordonnée sur builder vide, sous ses limites de nœuds/conditions/octets et
son grant. Le terminal build garde l'unique validation de structure/profondeur.
Les entrées peuvent disparaître avant build ; les copies publiées partagent
le payload. Une nouvelle racine fluide peut suivre une forêt complète capturée.
Le premier refus reste conservé même si un upstream réentre puis lève.

Le C possède maintenant RgnSteeringProgram : Create capture les gardes et partage
les recettes natives, dont le dernier choix est le fallback explicite ; Inspect,
Choice et Guard inspectent compteurs/axes/nœuds ; Share crée un handle partageant
les mêmes payloads ; Destroy respecte le thread créateur. Le setup distingue
quotas de conversion, gardes et programme, tailles de handles/contrôleurs et
recettes héritées. Aucun pointeur vers les descripteurs d'entrée n'est conservé.

RgnSteeringProgramCompose prend un source de données : le programme natif
sélectionne une fois, puis ProgramObservations.acquire décode et lie uniquement
la composition choisie avec la recette reçue et le même grant. Le callback reçoit
le crédit restant et déclare son coût externe ; ce coût est débité au succès,
au refus et à l'exception. Une erreur ne sélectionne pas une autre branche.
L'index reste disponible si le refus intervient avant publication d'un epoch.
La préférence réutilise les calculs natifs ; elle ne prouve aucune faisabilité
physique et ne crée pas d'autorité de mouvement.

Les données pointées par l'observation C doivent vivre jusqu'au retour du
downcall. Le C interdit réentrance/destruction de l'owner actif et laisse les
sorties réentrantes intactes. Un callback étranger contient ses exceptions ;
les exceptions C++ sont contenues par le programme natif. Le travail externe
reste déclaré honnêtement par l'hôte, pas mesuré automatiquement.

Complexités hors allocateur/source/registre/physique : capture O(N) temps et
stockage ; setup C O(N+C) et buffer temporaire O(N) ; runtime sélection O(N),
une acquisition et décodage/liaison O(K) caractères, stockage propre fixe O(1).
Pas de lecture des observations inactives, d'AST/évaluateur concurrent ou
d'augmentation implicite de budget. Les optimisations/mécanismes sont commentés
à leur implémentation. [Décisions et sources](architecture.md#steering-program-transport),
[qualification et limites](build.md#steering-program-transport).

La façade Java de programme, les couches/profils C/Java et leur réalisation
physique acquise restent à raccorder. Le grand chaînage complet et le backlog
global ne sont pas terminés par ce transport.


<a id="profile-steering-choice-transport"></a>
## Programme dans les couches de profils C — T172 P35c2b

U04/U06/U19/U25 : le transport des profils rejoint le choix natif, sans autre
résolveur. RgnSteeringChoice accepte exactement un handle recette/programme ;
un pointeur de choix absent hérite, un record vide/double refuse.
RgnNavigationSteeringLayers explicite settings communs et choix
common/profile/composition. Le nouveau ComposeSteering partage capture,
résolution et sous-chaînes C++ avec l'ancien ComposeSections, qui lui délègue
sans nouvelles couches. Les settings communs explicites remplacent entièrement
le bloc dérivé du following historique.

Le choix capturé du profil peut hériter des settings communs ; la sous-chaîne
de composition conserve son propre bloc steering obligatoire. Une présence
ancienne recette/nouveau choix dans la même couche refuse. Les inputs et
handles sources peuvent être fermés dès publication du profil ; chaque couche
capture/share la valeur native sous les quotas et révisions existants.

ResolveSectionsWithChoice remplace le choix entier sous la permission native
et le bit C historique recette, sans privilège programme distinct. Le contrôle
externe précède la conversion ; le résolveur natif reste autoritaire. Choix et
origines se retrouvent dans les deux snapshots ordinaire/réparation, dont les
révisions restent obligatoires. Une permission de choix ne permet pas de changer
les settings physiques ; une requête absente ne supprime pas la section.

InspectSectionsWithChoice publie scalaires/vues et un handle recette/programme
partagé indépendamment du profil. Ses Destroy/Share existants suffisent.
Les vues de scalaires restent empruntées au profil. L'ancien InspectSections
refuse un programme avec la sortie complètement effacée, avant toute publication
de vue. La nouvelle inspection publie après acquisition du handle ; réentrance
ne touche aucune sortie et un thread étranger est refusé.

Conversion des quatre rôles et acquisition d'un choix O(1) temps/état propre,
aucune copie/traversée de N gardes/C recettes. Validation/capture/résolution
native, allocateur, refcount, payloads hérités et retrait final sont des coûts
distincts ; les commentaires d'implémentation donnent ces exclusions.
Les anciennes entrées de phase ne traitent pas un programme comme une recette
libre : le builder natif refuse l'intent isolé avant effet physique.
La nouvelle acquisition physique C/Java et la façade Java restent à réaliser.

[Décisions, alternatives et sources](architecture.md#profile-steering-choice-transport),
[preuves et mesures](build.md#profile-steering-choice-transport).


<a id="steering-program-phase-transport"></a>
## Programme : préparation et continuation physiques C — T172 P35c2c

U06/U19/U25 : quatre exports additifs consomment le SteeringProgramQuery natif,
dans les mêmes preparePhase/continuePhase, NavigationBuilder, SteeringHostWorld
et RgnPlan. ProgramPreparePhase partage son programme dans la configuration
standalone ; ProfilePrepareSteeringProgramPhase utilise seulement le choix
résolu. ProgramContinuePhase et ProgramContinueProfilePhase gardent ce choix,
l'autorité existante et le grant déjà consommé, sans nouveau handle programme.

Le DTO RgnSteeringResponseSettings complète le SteeringInput standalone avec
spring, réponse de plan et rendez-vous. Le profil et la continuation réutilisent
leurs settings résolus. Le source vérifie ces réponses avant de lier la recette ;
une branche ne peut pas changer la physique du profil. Les wrappers nouveaux
refusent la réentrance avant de toucher les sorties. Les données/contextes/
pointeurs du callback vivent jusqu'au retour du downcall ; source non conservé,
snapshot natif possédé ensuite.

Le programme choisit/acquiert une fois dans le builder physique. Aucun pré-bind,
évaluateur ou modèle d'autorité parallèle n'est introduit. Le décodeur des
intents simples conserve son chemin. Le source partagé dérive déjà de
SteeringObservationSource ; seules ses contraintes de réponses optionnelles
s'ajoutent. Configuration programme standalone résolue sous le grant original ;
métadonnées de clés possédées bornées, chaque clé choisie respecte aussi la
limite publique de décodage.

Les diagnostics de préférence sont écrits si configuration, branche ou epoch
existe. Branche/refus/crédits restent lisibles après erreur du source avant
epoch ; une préférence ne prouve jamais admission physique. Le coût externe
déclaré est débité même au refus/exception. Ni retry de branche ni grant renouvelé.

Le refus d'une continuation positionne interruptionRequested sur le même owner.
L'hôte appelle ensuite Propose, applique le Stop et fournit son observation/
reçu ; la libération n'est pas fabriquée par le transport. Une nouvelle frontière
retenue exige un permis de révision strictement plus récente. Les temps begin/end
de la commande sont relatifs à la phase ; Observation.time et l'epoch sont des
temps hôte absolus. Additionner l'origine de phase lors de la reproduction des
échantillons. Ne pas confondre ces axes dans un adaptateur de joueur.

Le monde C est sérialisé et publie une révision explicitement hors callback
actif. Un monde publié périmé refuse avant acquisition ; une preuve physique
portant une autre révision refuse avant publication d'exécution. Les tests
n'impliquent pas une observation implicite du monde externe pendant un callback.

Adaptation O(1) temps/état propre ; pas de tableau de branches ou seconde
traversée des N gardes/C recettes. Le coût natif de sélection/décodage et celui
de physique/validation/allocateur restent distincts et débités normalement.
[Décisions, alternatives, sources](architecture.md#steering-program-phase-transport),
[qualification ciblée](build.md#steering-program-phase-transport).
La façade Java du programme et le grand DSL complet restent ouverts.


<a id="java-steering-program-owner"></a>
## Programme Java : owner et acquisition — T172 P35c2d1

U06/U19/U25 : SteeringProgram reflète le SteeringProgramBuilder/bind natif.
Il ne sélectionne ni n'évalue de garde en Java. Le contrat expose Limits,
Builder AutoCloseable, Snapshot immuable, Report, share et compose. La branche
et le diagnostic natifs sont conservés même si le source refuse avant epoch.
L'acquisition reçoit les axes possédés de la recette choisie par le kernel,
son index et le crédit restant ; aucune composition inactive n'est encodée.

Le builder partage chaque recette dès when/otherwise et conserve les gardes
comme valeurs immuables bornées. Les recettes sources peuvent être fermées avant
build. Un programme réussi est indépendant des captures et de leur builder.
Après échec ou abandon, close libère les captures sur leur thread ; une fermeture
réentrante refusée reste à refaire explicitement après l'appel. Les snapshots
restent lisibles après fermeture, et share conserve les mêmes payloads natifs.

Exemple avec limites, garde, recettes et observations fournis par l'application :

~~~java
try (var setup = SteeringProgram.builder(limits);
     var program = setup.when(guard, firstRecipe)
                       .otherwise(fallbackRecipe)
                       .build().program().orElseThrow()) {
    var result = program.compose(input, acquisition -> {
        if (!acquisition.consume(observationCost))
            return SteeringProgram.Observation.refused(Status.WORK_LIMIT, Steering.Issue.NONE);
        return SteeringProgram.Observation.ready(observations);
    });
}
~~~

Acquisition est valable seulement pendant acquire sur son thread. On peut
conserver ses valeurs d'axes, pas utiliser la vue après retour. Le source déclare
honnêtement son travail ; les octets et calculs VM ne sont pas une mesure CPU.
Son coût est débité au refus et à l'exception. Un consume refusé reste épuisé,
même ignoré. Evaluation contient la cause d'exception éventuelle, sans la laisser
traverser l'upcall. La composition, les clés, le couple status/issue et les epochs
restent contrôlés par le C++ ; aucun fallback implicite après une branche refusée.

Setup Java : O(C+N) adaptation pour C choix et N occurrences de gardes, O(C)
captures privées et O(D) état du parcours de profondeur D ; wire O(C+N).
Les expressions héritées, payloads de recettes, VM, métadonnées allocateur et
stub exécutable FFM restent hors caps de payload/wire. Ces caps ne bornent pas
le RSS. Le rapport wire additionne les octets acquis pendant ce setup, y compris
les pointeurs de partage transitoires. Aucun byte de clé n'est reconstruit.
Préférence : adaptation de callback O(1), encodage du seul payload choisi ;
sélection/validation/calcul natifs et leur travail restent leurs coûts propres.

[Décisions et sources](architecture.md#java-steering-program-owner),
[preuves ciblées](build.md#java-steering-program-owner).
Le programme n'est pas encore raccordé aux couches/chaînes de profil Java ou
aux prepare/continue Java ; leur transport C existe mais n'est pas une façade.
Ce n'est ni une admission physique ni l'achèvement du DSL global.


<a id="java-profile-steering-choice"></a>
## Choix de steering dans les profils Java — T172 P35c2d2

U04/U06/U19/U25 : SteeringChoice représente les deux alternatives natives,
SteeringRecipe ou SteeringProgram. Les deux propriétaires restent ceux de leur
famille. NavigationSections possède un seul Optional<SteeringChoice> ; son
Configuration expose un Optional<SteeringChoice.Inspection>, Recipe(axes) ou
Program(snapshot). Le bit Java devient STEERING_CHOICE, avec le même code ABI.
Les setters steeringRecipe/steeringProgram restent les choix explicites ;
steeringChoice accepte l'alternative typée. Aucun accessor n'efface un programme
pour fabriquer une recette ou une absence.

Le builder de profil compose commonSteering(settings, choice), puis le profil
capturé par configuration(sections, caps), puis la sous-chaîne native
steering(settings).recipe(value) ou program(value). Chaque appel propriétaire
acquiert un partage immédiat ; les handles sources peuvent fermer avant resolve.
Le remplacement porte sur le choix entier, avec permissions, origines, révisions
et réparation résolues exclusivement par le C++. Une requête reste une valeur
empruntée jusqu'au retour synchrone ; son profil publié en possède le choix.

Le builder configuré sans sous-chaînes sait aussi capturer/publier un programme.
Il ne fabrique pas de révisions communes/effectives ni de budgets de capture :
ComposeSteering accepte l'absence de DTO de composition pour le seul profil
configuré, avec options.configuration et layers.profile, sans common, additions
ou sous-chaîne. Il garde input.work/inputBytes et les plafonds du profil.
Les deux builders propriétaires sont terminaux ; utiliser close sur abandon
ou échec, y compris après une fermeture réentrante refusée.

L'inspection C retourne une capability indépendante temporaire. Le lecteur copie
ses valeurs et la détruit même si le rapport refuse. La forêt est reconstruite
itérativement comme données, sans évaluer ses opérateurs ou recréer les recettes.
Ordre, fallback, flags et frontières natives sont conservés et contrôlés. Il ne
s'agit pas d'un nouveau programme exécutable ni d'un résolveur Java d'origines.

NavigationSections.Limits ajoute maximumSteeringInspectionWork ; tous les appels
possèdent une valeur explicite. Un crédit par Info/Choice/Guard de programme
copié, partagé entre les deux snapshots. Report.steeringInspectionWork rapporte
cette adaptation Java, séparément du travail natif de résolution conservé au refus.
maximumReportBytes compte clés UTF-8/doubles ainsi que les tailles ABI des records
programme inspectés, même si le buffer fixe est réutilisé. Ces unités bornent
les comptes avant allocation ; les objets/références VM et contrôles/stubs fixes
ne sont pas des octets PMR ou une limite RSS. Les caps de clés restent ceux de
l'appel, jamais relevés depuis les métadonnées possédées du programme.

Pour N gardes, C choix et K octets de clés : O(N+C+K) inspection/snapshot,
O(D) pile de décodage pour profondeur D et O(C) références de construction.
Les captures/pins de trois rôles sont O(1) et partagent leurs payloads. Les rapports
sont copiés à la résolution explicite, pas à chaque tick ; la préférence native
continue à ne demander les observations que d'une branche.

[Décisions, alternatives et sources](architecture.md#java-profile-steering-choice),
[preuves ciblées](build.md#java-profile-steering-choice).
Les recettes/phases physiques Java existantes restent testées. Un intent simple
ne contourne pas un programme configuré. Les nouvelles préparations/continuations
programme Java restent à exposer, à partir des exports C physiques déjà qualifiés ;
ce lot ne les annonce pas disponibles et ne clôt pas le grand DSL.


<a id="steering-selected-data-source"></a>
## Transport du choix natif vers les sources — T172 P35c2d3a

Cette projection historique est retirée en
[C51](build.md#steering-program-owner-c-abi-retirement). Les callbacks de
programme du paquet Java utilisent les propriétaires JNI.

Le contrat natif SteeringObservationSource::acquire(branch, recipe, work) reste
inchangé. Son complément C RgnSteeringDataSource transmet la recette sélectionnée
par le kernel ; l'appelant fournit les observations, jamais une sélection Java.
La cardinalité de la query vient du programme immuable configuré. Le
[lot C49](build.md#steering-program-observation-c-abi-retirement) retire la
variante historique `RgnSteeringProgramObservations` à taille déclarée.

Exports additifs ABI 5 : rgnSteeringProgramComposeSource,
rgnSteeringProgramPrepareSourcePhase,
rgnNavigationProfilePrepareSteeringProgramSourcePhase,
rgnSteeringProgramContinueSourcePhase et
rgnSteeringProgramContinueSourceProfilePhase. Ils rejoignent les mêmes helpers,
certificats, permis, grants et autorité. Aucun changement d'algorithme C++.

SteeringProgramWire est désormais le codec commun : Acquisition.recipe renvoie
une copie possédée des seuls axes choisis, une fois par acquisition, sous caps
clés/wire. L'utilisation est limitée au thread/scope du callback ; les valeurs
retournées peuvent ensuite survivre. Un quota refusé ne peut pas être ignoré en
attrapant son exception. Le spent hôte est débité même au refus/exception.
Le vieux callback Java qui utilisait un snapshot complet est retiré ; les
inspections explicites du programme restent disponibles, sans copie implicite.

La préférence Java utilise ce transport. Les quatre opérations physiques sont
qualifiées en C et par vrais downcalls/upcalls FFM ; leur façade publique dans
SteeringPhase reste ouverte. [Décisions et limites](architecture.md#steering-selected-data-source),
[preuves ciblées](build.md#steering-selected-data-source).


<a id="java-steering-program-phases"></a>
## Phases programme publiques Java — T172 P35c2d3b

Le contrat de référence reste natif : SteeringProgramQuery transmet une source
à NavigationBuilder et l'autorité sélectionne/acquiert/prépare une seule phase.
Java expose ce parcours par SteeringPhase.Acquired(ObservationSource).
Request/ProfileRequest/NextPhase/ProfileNextPhase possèdent un Intent fermé,
commun aux observations directes, sélections, gardes et acquisitions. Les anciens
constructeurs gardent leurs signatures et adaptent les valeurs à cet intent.

~~~java
var intent = new SteeringPhase.Acquired(selected -> {
    // Les axes choisis viennent du kernel. Ces valeurs sont copiées sous quotas.
    var axes = selected.recipe();
    return SteeringProgram.Observation.ready(host.observations(axes));
});
var opening = profile.prepareSteeringPhase(request.withIntent(intent), host, boundary);
// Après effets réellement appliqués et reçus au endpoint retenu :
var next = new SteeringPhase.ProfileNextPhase(movementKey, duration, intent, null);
var transition = phase.continueProfilePhase(frontier, next, host, renewedBoundary);
~~~

Les noms host/request/profile/phase/frontier représentent les propriétaires et
valeurs d'intégration déjà construits, pas un nouvel exemple autonome de moteur.
En standalone : program.preparePhase(request.withIntent(intent), host, boundary).
ResponseSettings optionnel fixe spring/plane/rendezvous pour cette ouverture ;
le profil garde ses valeurs résolues. Un source ne remplace pas la physique.

Programme et profil d'origine peuvent fermer après préparation : leur choix est
retenu par la configuration native. La continuation ne reçoit pas un nouveau
programme. Elle consomme le même grant et produit une Transition sur la même
autorité. Un refus de données est conservé dans le diagnostic steering, sous le
statut d'ouverture/continuation ; par exemple UNSUPPORTED + préférence MISSING_DATA
avant epoch. Refus de continuation natif : interruption demandée, puis Propose,
Stop et reçu observé pour libérer. Les exceptions d'upcall sont contenues et
transmises par PlanningException/ExecutionException existants.

Ni algorithme ni C/ABI modifié pour cette façade. Le DSL général agent/monde/but
et reprise reste une composition native à réaliser. [Décisions et limites](architecture.md#java-steering-program-phases),
[validation](build.md#java-steering-program-phases).


<a id="native-agent-request"></a>
## Agent, profil et mondes dans la requête C++ — T172 P36a

AgentPlanRequest partage le profil immuable et les mondes et copie ses états.
Les anciennes requêtes agent(body).from(initial).goal(destination) restent valides
avec un builder entièrement configuré. La nouvelle composition native permet :

~~~cpp
auto request = agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .from(initial)
    .goal(destination);
auto plan = staticBuilder.open(request, requestRevision, planWork, memory);

request.planning(planningSnapshot);
auto session = incrementalBuilder.openSession(
    request, sessionRevisions, planningWork, memory);
~~~

Les deux builders sélectionnent leurs registries/providers réels. L'ouverture
statique utilise profile.configuration ; la session utilise profile.repair ou
une principale déjà incrémentale. Ce sont les mêmes NavigationPlan et
NavigationSession, sans wrapper d'exécution. Le builder reste inchangé et la
requête possède ses inputs même après destruction du profil source. Les grants,
upstreams et contrats des overloads empruntés restent à charge du consommateur.

Planning et monde courant ne sont pas confondus : la session requiert les deux
owners et garde les vérifications d'epochs. Le terminal statique refuse planning
explicite, plutôt que d'ignorer cet input. Un monde explicitement null ou un corps
différent de celui configuré refusent avant callbacks ; absence hérite du builder
selon son contrat existant. Le catalogue sélectionné du profil atteint les mêmes
builders Ground/Volume, sans liste parallèle de mouvements ou activation implicite.

L'ouverture ne recherche pas encore, ne lisse pas automatiquement, n'admet pas
une autorité et ne donne pas de commande hôte. advance/smooth/admit/follow/
update et les reçus gardent leurs opérations existantes et grants explicites.
Le grand terminal autonome, les politiques de reprise et la parité C/Java
restent ouverts. [Décisions et limites](architecture.md#native-agent-request),
[preuves](build.md#native-agent-request).


<a id="native-navigation-context"></a>
## Grand terminal C++ sur contexte capturé — T172 P36b

La base du chaînage est native. Un setup déjà propriétaire de ses providers et
registries peut produire un NavigationContext, puis des requêtes durables :

~~~cpp
auto captured = NavigationBuilder()
    .ground(mesh, sampler, groundSettings, groundLimits)
    .search(staticRegistry)
    .repair(incrementalRegistry)
    .capture(contextLimits, setupWork, memory);
auto navigation = std::move(captured.context).value();

auto opened = navigation.agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .planning(planningSnapshot)
    .from(initial)
    .goal(destination)
    .openSession(revisions, planningWork, memory);
~~~

mesh/sampler et les deux registries ci-dessus sont les shared_ptr possédés
acceptés par ces overloads. Les réglages/quotas et le profil sont fournis par le
consommateur. Volume utilise le même capture et les mêmes requêtes ; ses variants
sont copiés sous caps. Une source avancée possédée conserve ses IDs/transitions.
Le terminal statique open utilise sa révision simple et refuse planning explicite.
Le terminal de session utilise les trois révisions source/graph/request et le
snapshot de réparation du profil. Aucun type de résultat opaque ou auto-choisi.

La capture copie les tables empruntées et partage les autres inputs ; les anciennes
API empruntées ne deviennent pas possédées silencieusement. Les entrées de setup
restent stables pendant capture, les modèles restent immuables et les upstreams
survivent aux handles qu'ils servent. Une capture réussie prouve cette détention,
pas la faisabilité d'un trajet ou la sûreté concurrente d'un adaptateur hôte.

Les requêtes pinent le contexte pendant chaque ouverture, même si l'intégration
retire son handle de setup dans un callback. Chaque tentative conserve son
builder/solveur/grant distinct. Les plans et sessions existants retiennent ensuite
les inputs nécessaires ; advance/smooth/admit/follow/update et leurs effets/reçus
restent explicites. Le contexte ne duplique pas leurs protocoles et ne conserve
aucune autorité. Reprise globale et exposition C/Java restent ouvertes.

[Décisions/alternatives/sources](architecture.md#native-navigation-context),
[preuves et coûts](build.md#native-navigation-context).


<a id="native-profile-following-chain"></a>
## Sous-chaîne de suivi du profil natif — T172 P36c1

Le même NavigationProfileBuilder compose désormais le suivi :

~~~cpp
builder.steering(steeringSettings).end()
    .following(followingParameters, maximumPolicyBytes)
        .linear(steeringAlgorithms::seek)
        .weights(candidateWeights)
        .guideRecovery(maximumRecoveryPhases)
        .end();
~~~

followingParameters est un PathFollowingSettings dont strategy est vide ; les
vitesses, horizons, coûts et budgets restent fournis/configurés par le consommateur.
NavigationCompositionLimits comporte un quatrième cap maximumFollowingWeights
après maximumBytes. Axes orientés : axes(PathSteeringAxes) copie les trois clés
optionnelles et les paramètres ; le résolveur valide la compatibilité avec la
sélection linéaire, les poids et les limites de facing configurées.

Les buffers temporaires de clés/poids peuvent disparaître avant build. La sortie
possède les valeurs sur l'upstream de résolution ; réparer partage ce bloc suivant
les règles existantes. Aucun monde/état observé/autorité n'est retenu par le profil.
Les factories sont sélectionnées lors de la consommation réelle ; un setup ne
prétend pas certifier une clé de registry absente. NavigationPlan/NavigationSession
follow, PathFollowingPolicy et MovementExecution sont inchangés.

guideRecovery contrôle les ponts physiques du guide aux jonctions, pas une
classification de déviation par distance. Les fences, événements, supports,
révisions, capacités et reçus restent validés. La récupération de guide avec
avoidance/oriented et les contextes régional/coordination/boundary restent limités
comme avant ; ce raccord n'annonce pas une prise en charge générique supplémentaire.
Grande déviation/monde périmé et décision globale de reprise restent P36c2.

La nouvelle sous-chaîne n'est pas encore exposée comme chaîne C/Java. Les données
correspondantes restent accessibles par l'entrée Java directe
NavigationSections.Following et PathFollowing.Limits, dont maximumRecoveryPhases,
sans calcul de suivi Java. La régression de composition existante est qualifiée
séparément de cette nouvelle API native. [Preuves](build.md#native-profile-following-chain),
[décisions/alternatives/sources](architecture.md#native-profile-following-chain).

<a id="native-recovery-policy"></a>
## Politique de reprise dans la chaîne C++ — P36c2

La politique est native, dans MovementExecutionSettings::recovery, une valeur
optionnelle NavigationRecoverySettings. La sous-chaîne de profil copie toute
la section execution ; permissions, provenance et remplacements restent ceux
du résolveur commun. Aucun owner, registry d'actions ou exécuteur supplémentaire.

```cpp
NavigationRecoverySettings recovery{
    RecoveryDeviationLimits{maximumRejoinDistance, maximumRejoinVelocityError},
    RecoveryContinuation::replan,
    RecoveryContinuation::waitForObservation};

builder.execution(executionLimits)
    .recovery(recovery)
    .end();
```

Les deux seuils sont publics, finis et non négatifs : unités monde pour position,
unités monde/seconde pour vitesse. Les bornes sont inclusives. Zéro est exact.
Une politique explicite sans rejoin interdit les ponts ordinaires, même si le
suivi possède un maximumRecoveryPhases positif. Sans politique explicite, le
contrat de raccord précédent reste disponible. Aucune tolérance physique n'est
réutilisée comme seuil comportemental et aucune valeur universelle n'est ajoutée.

MovementExecution vérifie cette enveloppe à ses jonctions admissibles avant le
pont existant. Une tentative conserve validations de corps, modèle, source,
coût, fences et événements, ainsi que son grant cumulatif. Une enveloppe large
n'assure jamais la faisabilité. En milieu de phase ou avec une capacité de pont
absente, la déviation suit la même interruption. Les raccords régional/coordonné
restent leurs protocoles explicites ; cette enveloppe concerne le pont ordinaire.

ExecutionReport::recovery porte l'action choisie et stopObserved séparément :
rejoinPath désigne une tentative, effacée après transition appliquée ; stop,
stopThenReplan et waitForObservation gardent l'interruption existante. Replan et
attente ne sont des continuations qu'après arrêt. Un reçu inconnu garde la même
commande et l'autorité inconnue. Perdre l'owner ou lire un corps libre ne prouve
pas un arrêt ; seul stopped() après interruption appliquée confirme stopObserved.
Le problème imbriqué d'origine demeure visible, y compris refus physique/quota.

L'hôte fournit ensuite observation fraîche, ancrage canonique, éventuel connector,
version et grant à NavigationSession::reanchorFromStop. LPA* peut rafraîchir son
même départ ; changer de départ exige la capacité de la stratégie. Réparer ne
réadmet pas l'agent : follow/admit a son identité et son grant explicites. Les tests
suivent réellement stop, réconciliation, connector si nécessaire, nouvelle
planification/admission et arrivée Ground/Volume, sans modèle moteur dupliqué.

La décision est O(1) temps/espace, sans allocation. Les valeurs de setup et le
rapport ont une taille fixe ; aucune table du graphe/guide n'est copiée par règle.
Le pont garde son scan borné de phases et les coûts de préparation physique.
Les structures C++ changent de taille : reconstruire les consommateurs natifs.
Les types/fonctions C ABI 5 ne changent pas ; le nouveau proxy et ses diagnostics
ne sont pas encore exposés par les bindings Java. Java ne calcule pas la reprise.

Ce lot ne démontre pas le raccord générique en milieu de phase, les capacités
orientées/avoidance de pont, ni le restart statique depuis une configuration
principale non conservée par la session réparable. Le [redémarrage explicite
P36c4](#explicit-navigation-restart) complète ensuite ce point avec une nouvelle
requête possédée. Il ne ferme pas le grand DSL.
[Décision et sources](architecture.md#native-recovery-policy),
[preuves ciblées](build.md#native-recovery-policy).

<a id="engaged-phase-retarget"></a>
## Reprise du suffixe engagé — P36c3

La politique native peut sélectionner rejoinDuringPhase dans
NavigationRecoverySettings, transmis par la même chaîne execution/recovery du
profil. L'option est désactivée par défaut ; il faut aussi une enveloppe rejoin,
un suivi qui autorise la reprise et un modèle qui atteste permitsRetarget.

```cpp
recovery.rejoinDuringPhase = true;
builder.execution(executionLimits).recovery(recovery).end();
```

Sur petite déviation, MovementExecution réutilise l'état de référence déjà
échantillonné par compare pour vérifier les erreurs publiques position/vitesse.
Une observation à la mauvaise date, un contact/hostState incohérent ou une erreur
hors enveloppe conserve l'interruption. Les temps du suffixe et de son deadline
doivent être exactement représentables : aucune date n'est réécrite ou durée
augmentée pour masquer un arrondi. Une déviation dans un reçu appliqué peut aussi
conserver le propriétaire jusqu'à la préparation du prochain propose explicite.

algorithms/phase_retarget.cpp prépare une seule portion depuis l'état observé,
avec même modèle/corps/endpoint complet et durée restante. La permission de
Following partage la recherche de modèles autorisés et ne franchit aucune
jonction fixe. La préparation valide le corps entier, les événements et le coût
sous le même grant cumulatif, puis demande la capacité pure du modèle.

MovementModel::permitsRetarget(active,elapsed,replacement) refuse par défaut.
L'interpréteur cubique sans transfert de vitesse ni pose variable l'autorise
seulement sous identité des sources/modèles, endpoint/deadline, contact constant,
état hôte constant et absence d'impulsions. PoseInterpreter et SampledModel gardent
le refus, même quand les seuls endpoints semblent compatibles ; un modèle opaque
ne reçoit pas cette capacité par inférence. Les changements de contact takeoff,
impulsions et passivité ne sont pas rendus supportés par ce lot.

La commande retarget est distincte de transition : begin est l'ancien elapsed,
end vaut zéro dans la portion nouvelle. Le candidat actif reste l'ancien jusqu'au
reçu appliqué ; mouvementIndex et échéance globale ne changent pas. Après reçu,
seule l'origine de temps locale avance. Inconnu garde la commande et l'autorité
inconnue, sans resubmit ; refus garde l'ancien mouvement et demande arrêt. Une
erreur signalée après effets conserve le nouveau mouvement comme fait ; une
interruption demandée pendant l'inconnu vise ce qui a réellement été appliqué.

ForceHost réalise cette opération avec ses forces, checks et publication déjà
présents. Le contrôle est conservé ; aucun déplacement, changement de vitesse ou
événement initial n'est appliqué à la jonction. Le target peut refuser avant effets
pour ses propres capacités/budgets. Régional/coordination/groupe/local/protection,
pose/actuateur angulaire et modèles incompatibles gardent leurs refus explicites.
Ce lot n'annonce pas de correction des engagements ORCA ou de leurs permis.

La décision conserve O(1) état et réutilise le sampling de comparaison. Une
préparation et son scratch restent bornés ; permission indexée O(log M), puis
coûts modèle/monde/trajectoire comptés séparément. Ni guide ni recherche copiés,
aucun owner ou budget nouveau. La continuité attestée porte sur position/vitesse
observées ; les états actuels ne prouvent pas accélération/jerk continus. Les
problèmes de ces modèles restent des capacités à construire, pas une garantie
importée d'un algorithme de robot industriel.

Le tag retarget est ajouté aux catalogues C++/C/Java et à la liste jextract.
Les layouts C restent inchangés ; les consommateurs C++ doivent être reconstruits.
L'hôte Java de test refuse explicitement le nouveau kind sans effets : il ne simule
pas un actuateur absent. La sélection fluide de cette politique et ses diagnostics
restent natifs en attendant le raccord C/Java, sans algorithme dupliqué en Java.
[Décision et sources](architecture.md#engaged-phase-retarget),
[qualification ciblée](build.md#engaged-phase-retarget).

<a id="explicit-navigation-restart"></a>
## Nouvelle requête depuis un arrêt confirmé — P36c4

Le DSL demeure natif : NavigationProfileBuilder compose les services,
NavigationContext partage les providers/registries, et AgentPlanRequest possède
les choix de profil, monde et but. afterStop complète cette même requête :

```cpp
auto stopped = oldSession.stopped();
auto request = navigation.agent(body)
                   .usingProfile(profile)
                   .in(currentWorld)
                   .planning(planningWorld)
                   .from(anchor)
                   .afterStop(stopped, observation, connector)
                   .goal(destination);
auto built = request.openSession(revisions, work, memory);
```

NavigationStop est une valeur scellée et copiable, capturée depuis le reçu
d'interruption appliqué de MovementExecution, également accessible par la session.
Un corps libre, une autorité engagée ou un reçu inconnu ne la produisent pas.
La valeur ne conserve ni ancien owner, ni monde, ni profil, ni grant. La requête
copie les métadonnées vérifiées et partage seulement le modèle du connector éventuel.
L'ancien owner/contexte peuvent être fermés après capture ; les PMR, programmes
et entrées hôtes conservent leurs propres obligations de durée de vie.

L'observation fournie doit confirmer le même corps/état complet, sans owner,
avec date/version cohérentes. Un changement de révision du même monde exige
une observation plus récente et un connector explicite, même stationnaire.
Monde courant et snapshot de planning doivent correspondre à cette observation ;
leurs modifications pendant la validation empêchent la publication. Une autre
identité de monde n'est pas un mapping physique implicite.

from choisit le départ canonique du nouveau problème. Sans from, l'état arrêté
sert de départ. Un départ différent exige un NavigationStopConnector validé par
la préparation physique commune. Ce type remplace RegionalStopConnector dans
les consommateurs régionaux natifs, Studio et transport, sans alias abandonné.
Les champs model/duration restent publics et soumis aux mêmes checks/quota.

open sélectionne le chemin statique du profil ; openSession son chemin réparable.
Il faut fournir le nouveau contexte/provider si le maillage a changé sans mapping,
les nouvelles identités de source/graphe/requête et un grant explicite. Le builder
crée réellement un solveur neuf ; aucun ancien ordinal, delta ou épisode n'est
présenté comme réutilisé. reanchorFromStop reste le chemin incrémental lorsqu'il
est compatible, sans changement de contrat de sa réadmission.

La préparation ne réadmet jamais l'agent. follow/admit/execution relie la nouvelle
autorité à l'arrêt et exige une identité d'exécution distincte de la précédente,
pas seulement une révision différente. Le premier effet garde la vérification
d'observation existante. Le suivi statique non régional accepte cette origine ;
le refus de suivi régional protégé reste conservé. Aucun grant n'est renouvelé
implicitement et les commandes physiques utilisent l'autorité existante.

Les erreurs restent typées : invalidInput sans preuve/corps/connector valide,
stale pour observation ou monde, unsupported/endpoint lorsqu'un connector requis
manque, invalidSettings pour un build incomplet, puis quotas/refus physiques des
services existants. Une absence explicite de preuve ne devient pas une ouverture
ordinaire. Une preuve décrit le passé et ne constitue ni verrou concurrent ni
capacité d'engager le corps sans validation hôte.

Capture, copie et métadonnées ajoutées sont O(1), sans allocation PMR dans les
setters. Les ouvertures, préparation et calcul gardent leurs coûts et plafonds
publics ; pic ancien+nouveau si les deux sont retenus. Aucun monde/graphe/guide
n'est copié pour transporter la preuve. Les consommateurs natifs sont reconstruits ;
les layouts C ne changent pas. afterStop et ces owners ne sont pas encore exposés
par la façade Java : la parité complète du grand chaînage reste ouverte.
[Décisions, alternatives et sources](architecture.md#explicit-navigation-restart),
[preuves](build.md#explicit-navigation-restart).


<a id="profile-following-recovery-bindings"></a>
## Parité de suivi/reprise C/Java

Les sous-chaînes C++ Following/Execution déjà décrites ci-dessus sont maintenant
exposées par les sections C et les façades Java de profil, sans autre contrôleur.
Les rapports transmettent le choix de reprise et l'arrêt réellement observé ;
ce diagnostic ne remplace pas la preuve possédée de NavigationStop. Les refus
orientés/actuateur demeurent explicites. [Contrats et preuves ABI 6](build.md#profile-following-recovery-bindings),
[décisions sourcées](architecture.md#profile-following-recovery-bindings).


<a id="owned-stop-restart-binding"></a>
## Preuve d'arrêt et redémarrage dans les bindings

Les bindings exposent maintenant NavigationStop et AgentPlanRequest.afterStop
sans ajouter un second propriétaire de mouvement. La preuve contient les faits
natifs d'arrêt appliqué et survit aux anciens owners ; le connector partage un
modèle du profil hôte et passe par la préparation commune. Nouvelle demande,
ressources et admission restent explicites. [Preuves C/Java et limites](build.md#owned-stop-restart-binding),
[décision sourcée](architecture.md#owned-stop-restart-binding).


<a id="common-profile-assembly"></a>
## Configuration commune et assemblage des bindings

Le DSL reste natif : NavigationProfileBuilder compose les sous-chaînes,
NavigationConfigurationBuilder possède les valeurs communes et résout les
couches ; NavigationContext/AgentPlanRequest relient profil, corps, monde et but.
Le raccord P36e3 construit une seule NavigationSettings commune avant cette
capture existante. Il n'ajoute ni résolveur Java, ni couche, ni algorithme natif.
Les profils principal/réparable conservent les origines et permissions du kernel.

ABI 7 unifie l'entrée C d'assemblage et la façade Java common(...) expose les
blocs communs complets, dont recovery. Les caps globaux de résolution de suivi
sont publics, distincts des caps de conversion/publication par rôle. Les vues
statiques et réparables gardent leurs sélections et ressources explicites.
[Contrat et sources](architecture.md#common-profile-assembly),
[qualification ciblée des deux OS](build.md#common-profile-assembly).
Les contextes mixtes/orientés et les modèles hôtes non exposés demeurent ouverts ;
le grand DSL n'est pas déclaré entièrement disponible.


<a id="oriented-native-context"></a>
## Contexte capturé avec monde orienté

Le contexte C++ transporte déjà les worlds polymorphes et leurs services de pose,
sans copie de l'orientation dans la navigation. La qualification P36f1a passe
par le vrai chaînage context.agent(...).usingProfile(...).in(...).from(...).goal(...),
puis open/openSession et les propriétaires d'admission/exécution existants.
Trois nouvelles catégories couvrent corps avec/sans appui, pose hôte et
statique/D* Lite, refus de capacité/quota et cohérence des révisions/autorités.
Les handles de setup ne sont pas nécessaires à l'exécution du résultat possédé.

[Preuves Windows/Linux et limites](build.md#oriented-native-context),
[audit et sources](architecture.md#oriented-native-context). Les témoins utilisent
ArcSource, pas les providers générés. Le transport des callbacks orientés de la
requête et le contrat natif de composition mixte avec catalogue restent ouverts.


Le [binding C des mondes de requête](build.md#oriented-context-world-transport)
configure désormais les mêmes services HostWorld de suivi/pose ou snapshot.
Capacités et frame sont contrôlés à l'ouverture après composition des setters ;
profil, planning/current et autorité restent séparés. Ce raccord ne change aucun
calcul natif. La façade Java de ces services et la préparation mixte native sous
catalogue sont toujours ouvertes.


<a id="java-oriented-context-worlds"></a>
## Façade Java des services de monde du contexte

AgentPlanRequest.World expose les services de suivi/pose live ou de pose snapshot
sur le binding C commun, sous les mêmes owners natifs. Le constructeur ordinaire
conserve leur absence. Les calculs et contrôles de capacité/frame restent C++ ;
la façade ne résout aucune physique ni profil. Planning/current et leurs callbacks
restent séparés, protégés jusqu'à la fin des dépendants.

[Qualification des 27 tâches par OS](build.md#java-oriented-context-worlds),
[décisions et sources](architecture.md#java-oriented-context-worlds).
Les parcours générés Ground/Volume statiques/réparables sont exercés avec le host
orienté partagé. La composition mixte native sous catalogue demeure à implémenter ;
les règles des sources avancées ne sont pas supprimées par cette parité de monde.

<a id="native-volume-ports"></a>
## Sources Volume avec plusieurs ports exacts

La surcharge native buildVolumeMovementSource(volume, anchors, initialId,
terminalId, variants, choices, body, limits, revision, work, memory) possède
sa table d'états complets, ses variantes et les modèles/durées choisis. Elle
propose toutes les connexions configurées entre ancres d'une même feuille,
ancres et centre, puis les voisins par faces du même noyau géométrique.
Les ports ont des arêtes entrantes et sortantes, y compris le départ et le but.

Pour A ancres et V variantes, les IDs sont [0,A) puis A+cellId*V+variant.
Chaque ancre garde son ID, même si sa position ou son état complet coïncide
avec un autre. Aucun état n'est projeté, fusionné ou déclaré physiquement
atteignable par insertion. Les coordonnées et vitesses sont locales ; le
JoinedMovementSource existant assure leur transport lorsqu'une vue est composée.
Tous les modèles s'interprètent dans le repère commun selon son contrat existant.
La table et son ordre restent fixes pour la vie de la source/révision ; un remesh
ou un changement de table exige un nouveau domaine/restart explicite.

Le générateur partage les mêmes calculs avec la surcharge historique à deux
endpoints dirigés, qui conserve ses IDs et sa topologie. VolumeSearchPorts est
le descripteur emprunté du nouveau mode géométrique ; cette couche ne valide
aucun corps. MovementSearchSpace/MovementSearchGraph préparent les modèles et
valident les mêmes corps/trajectoires dans les deux directions. incoming
reproduit les requêtes et actions originales, sans inverser un contrôle physique.

Mémoire privée O(A+V+C) pour C options modèle/durée aplaties, sous
maximumRetainedBytes, y compris les positions de la vue et la croissance des
vecteurs. Aucun cache par cellule, matrice A² ou copie du Volume. La résolution
et le scan des ports consomment le grant cumulé ; ordre et émission utilisent
maximumScratchBytes et maximumProposalsPerState. Le contrôle de source et les
owners des modèles/géométrie gardent leurs stockages distincts déclarés.

Cette capacité peut être consommée par le join existant et par les recherches
statique/réparable communes. Elle ne résout pas encore la sélection de modèles
pour le grand chaînage natif des providers ni sa parité C/Java.
[Décisions et sources](architecture.md#native-volume-ports),
[preuves et limites](build.md#native-volume-ports).

<a id="native-source-composition"></a>
## Composition native des sources sous le profil résolu

NavigationBuilder::composition(NavigationSourceComposition) déclare des domaines
Ground/Volume possédés, leurs rôles de mouvements, des ports et transferts entre
domaines, les frames/endpoints et les quotas. Les autres sélections de source
la remplacent ; la composition remplace ces sélections. Les choix de modèles
explicites movements() sont exclusifs avec ce chemin de profil résolu.

Le service privé prepareSource est commun aux ouvertures statique/session et aux
anciens générateurs Ground/Volume. Il conserve la configuration effective ; aucune
projection withoutMovementSelection n'est nécessaire dans ce chemin natif. Les
clés, modèles, paramètres, coûts/priorités et durées sont ceux du catalogue résolu,
y compris les surcharges. Les clés absentes/non sélectionnées, générations
identiques dans un rôle, durées interdites et révisions de modèle périmées sont
refusées. Des générations distinctes du même modèle gardent leurs propres couples
horizon/durées, sans les fusionner. Un transfert
explicitement fourni garde la physique complète de son modèle ; le rayon de
génération automatique n'est pas une limite physique implicite de ce lien.

GroundSamplerProvider::acquire(body, context) est un contrat hôte ciblé : un
sampler possédé, cohérent pour le corps demandé, ou un refus. L'acquisition et les
requêtes de sampling restent synchrones, sans actuation ni IO ; leur scratch
n'est pas un allocateur pour des objets retenus. L'hôte possède et borne son
sampler/payload, qui restent séparés des compteurs de tables du kernel.

Les états des ports sont canoniques dans leur source enfant : le sampler Ground
fournit le repère commun, Volume fournit le repère local. Les domaines initial
et terminal explicitement choisis donnent le même sens aux états from/goal du
builder composé. Le join effectue le transport vers le repère commun avant la
séquence physique. Aucun inverse/forward imprécis ou snap n'est ajouté au but.
Les rotations générales gardent les deux bornes d'erreur exigées par le join.
Un afterStop sans from explicite est refusé pour un départ local Volume : une
observation commune ne devient pas une coordonnée locale par interprétation.

Le contexte capture possède ports, transferts, variantes et octets de clés sous
son quota ; les requêtes partagent ce setup et sa géométrie. Une nouvelle source
privée est préparée par ouverture sous les limites supplémentaires des enfants
et le cap agrégé de composition. Les rapports sourceComposition séparent work,
octets/pic retenus et pic de scratch ; somme de pics n'est pas un échantillon RSS.
Les propriétaires/contrôles standards et payloads hôtes/modèles restent déclarés
séparément. Les tables et IDs sont fixes pour cette source et sa révision.

NavigationSession::sourcePorts() donne les IDs immuables des ports dans l'ordre
de leur déclaration, empruntés jusqu'à destruction de la session. Le publisher
peut identifier les endpoints d'un transfert modifié sans deviner les IDs du
source compilé. Il reste responsable de toutes les incidences affectées par un
changement ; cette vue ne produit pas automatiquement un delta géométrique.
La réparation utilise update(snapshot, changes, revision, grant) et l'autorité
existante. Aucun nouveau propriétaire d'exécution ni renouvellement implicite.

[Décisions et sources](architecture.md#native-source-composition),
[preuves ciblées et limites](build.md#native-source-composition).
Les sources avancées/régionales sous catalogue restent explicitement refusées.
Les ouvertures mixtes à profil et les [entrées raw](#raw-composition-transport)
passent par ce raccord ; la surface générale C/Java reste à exposer.

<a id="profile-composition-transport"></a>
### Précontrôle de sélection et ouvertures mixtes à profil

checkNavigationSourceSelection(configuration, composition, work, memory) est un
précontrôle natif de setup, avant construction des providers. Il vérifie les caps
de tables/clés, rôles/doublons, durées autorisées et révisions de modèles, avec
scratch borné ; il renvoie NavigationProblem et ne retient aucun payload. Les
owners de géométrie/sampler peuvent encore être absents. Il n'est pas une preuve
d'endpoint, de frame, de physique ou d'admission ; ouvrir revalide toujours.

Le binding C des plans/sessions mixtes à profil décode ses clés et tables, appelle
ce service puis NavigationBuilder::composition avec la configuration complète.
Le sampler possédé et lié au corps reste indépendant du validator live et du
snapshot. Les IDs renvoyés viennent de la session native. Les erreurs, grants,
arrêts et autorités restent ceux des propriétaires existants.

Le DTO historique représente quatre ancres et deux liens ; il ne limite pas le
service natif à cette taille. Son cap agrégé est sourceBytes Ground + sourceBytes
Volume + inputBytes Ground, avec overflow refusé ; le scratch vient de
sourceScratchBytes Volume et les caps enfants restent additionnels. La conversion
reste bornée par inputBytes. Une future surface générale exposera les caps natifs
directement, avec ses ports/contexte, sans prétendre que ce DTO les expose déjà.

[Décisions et trois sources indépendantes](architecture.md#profile-composition-transport),
[preuves et limites](build.md#profile-composition-transport).

<a id="raw-composition-transport"></a>
### Normalisation des entrées mixtes historiques

rgnMixedPlan/InFrame/WithSmoothing normalisent leurs descriptions vers le catalogue
et la configuration natifs, puis utilisent le même service de composition que les
ouvertures à profil. Aucune source/join n'est construit dans le transport mixte.
Les mouvements reçus et leurs générations restent la sélection explicite de cet
appel. Clés et durées sont possédées après retour ; le PMR temporaire est retiré.

Une révision réutilisée exige la même description canonique et le même modèle
immuable partagé ; une différence de physique/coût/support est refusée avant les
requêtes hôtes. Les générations distinctes peuvent partager ce modèle dans un
rôle. Elles restent des choix distincts : aucune union d'horizons/durées ne crée
de proposition. Seule une génération exactement identique (modèle, distance,
liste ordonnée des durées) est refusée comme doublon. Le précontrôle et l'ouverture
appliquent ce même calcul sous les plafonds explicites et la validation physique.

La conversion, le catalogue et la résolution disposent chacun d'un cap local
inputBytes : trois propriétaires, pas une promesse RSS. Modèles/contrôles standards,
providers et sources ont leurs bornes séparées déclarées. Pas d'augmentation
implicite, de retry ou de second propriétaire d'exécution ; ABI C inchangée.
La surface générale à ports arbitraires/contexte et les modèles hôtes non exposés
restent à raccorder dans les bindings.
[Décisions et sources](architecture.md#raw-composition-transport),
[preuves et limites](build.md#raw-composition-transport).

<a id="captured-source-composition-binding"></a>
### Composition générale des sources depuis C et Java

Le DSL C++ reste le propriétaire de NavigationSourceComposition, du capture et
de la préparation des plans/sessions. rgnNavigationContextComposition et
NavigationContext.composition exposent ce même service. Les domaines sont
optionnels, avec rôles par clés de mouvement, variantes, frame du Volume,
ports à état complet et transferts dirigés par indice/clé/durée. Les domaines
initial/terminal sont explicites. La sélection de mouvement vient du profil,
pas d'une activation automatique du catalogue ni de l'ordre des déclarations.

GroundSamplingProvider acquiert une politique immuable pour le corps de chaque
ouverture, puis peut émettre plusieurs états par point Ground. Le point est dans
le repère commun, le couple corps/révision est transmis au host. Les quotas
maximumStatesPerSample/maximumConversionBytes bornent la conversion ; token
invalide, count excessif, flags non initialisés, refus et exceptions sont explicites.
Les fonctions et données du provider restent valides jusqu'à destruction de tous
les dérivés. L'Arena Java reste ouverte après une fermeture refusée. Le classifier
Volume est consommé pendant la création du contexte uniquement.

Les ports et endpoints Volume sont locaux au frame choisi ; Ground et séquence
physique sont communs. Pas de snap. Les contraintes de round-trip du kernel sont
conservées. Chaque source et chaque monde garde sa révision ; changer le planning
snapshot n'annonce pas que le host a observé le nouveau monde courant.

rgnPlanSourceComposition / sourceComposition() donnent les statistiques immuables
d'ouverture du service natif, pas le RSS ou une mesure en cours d'exécution.
rgnSessionSourcePorts / copySourcePorts(ids, maximumWireBytes) copient les IDs
qualifiés par la source, dans l'ordre des ports déclarés. Capacité insuffisante :
compte requis/source disponibles, aucun ID écrit, aucun retry. Il appartient au
publisher de décrire toutes les incidences affectées ; ces IDs ne sont pas une
preuve de couverture géométrique ni un mapping de remesh. Une réparation garde
la source stable et publie de nouvelles versions de graphe, requête et snapshot.

La conversion C coûte O(P+T+R+K+V) pour P ports, T liens, R clés de rôle, K octets
de clés et V variantes, avec O(P+T+R+V) records temporaires sous inputBytes. Le
capture possède ses tables une fois sous son propre cap. Le buffer de sampling
coûte O(C+M) pour C places et M états émis, O(C) mémoire temporaire et aucun buffer
retenu. La copie des IDs coûte O(P), sans requête du monde. Allocateurs, contrôles,
modèles/providers, géométrie et travail host ont leurs bornes séparées.

ABI 8 requise avec layouts nouveaux additifs. Les entrées historiques restent
consommatrices du même kernel ; ce n'est pas une réintroduction de l'ancien moteur.
Les modèles hôtes non exposés et le reste du grand DSL restent ouverts.
[Décisions et trois sources indépendantes](architecture.md#captured-source-composition-binding),
[preuves et limites](build.md#captured-source-composition-binding).

<a id="profile-gravity-transfer-binding"></a>
### Transferts de vitesse sous gravité dans le profil C et Java

`NavigationProfile.NamedMove` accepte un `GravityTransfer` facultatif. Ses
quatre intervalles bornent les vitesses de départ et d’arrivée ainsi que leurs
changements, signés selon l’axe opposé à la gravité. Les limites de cinématique,
de contact, de contrôle et de génération restent celles du même catalogue.
Le résolveur et l’interpréteur C++ traitent les intervalles et produisent le
programme de mouvement avant la validation du corps par l’hôte.

`rgnNavigationProfileAssembleWithGravityTransfers` emprunte une table clairsemée
ordonnée par indice de catalogue pendant l’assemblage. Chaque indice apparaît
au plus une fois. L’entrée historique passe une table vide au même assembleur.
Le modèle natif possède les valeurs et la sélection reste explicite. Le
plafond `inputBytes` couvre la table en plus du scratch C. Les records FFM
correspondants consomment le plafond wire Java.

`RgnPhase` et `MovementPhase` présentent les deux vecteurs du programme natif.
L’état initial et l’état terminal gardent leurs vitesses canoniques. Le
validateur hôte peut refuser la capacité à appliquer ces effets pendant la
préparation. L’actuateur applique le changement initial à la prise de phase
et le changement terminal à la fin de la dernière commande d’avance de cette phase. Les
reçus conservent la même autorité et le noyau compare les états observés à la
référence et à l’état terminal. Les records C qui embarquent `RgnPhase`
utilisent le layout ABI 9. [Décisions](architecture.md#profile-gravity-transfer-binding) et [validation](build.md#profile-gravity-transfer-binding).

<a id="host-movement-model-binding"></a>
### Modèles de mouvement hôtes dans les profils C et Java

`HostMovementModel.create` fournit un modèle révisé et ses callbacks de
prédiction, sampling et enveloppe. `NavigationProfile.HostedMove` sélectionne
ce handle par une clé et une génération dans le même catalogue que les
mouvements déclaratifs. L’assembleur C `rgnNavigationProfileAssembleWithMovementModels`
partage le `MovementModel` avec le catalogue. Profils résolus, requêtes,
plans et sessions peuvent le conserver. Les stubs Java restent valides pendant
ces emprunts. Le client ferme le handle sur le thread de création après
libération de tous les dérivés. Une fermeture refusée conserve l’Arena et
le handle.

Les callbacks reçoivent des valeurs. La prédiction reçoit les états, le corps,
la durée et la gravité. Les évaluations reçoivent aussi la révision du monde,
la phase, sa priorité et le jeton opaque du programme. Ce même jeton est
visible dans la phase donnée au validateur et dans la commande de l’actuateur.
Les prédictions restent reproductibles sous les révisions correspondantes.
Les enveloppes couvrent la position de référence sur l’intervalle complet.
Le contrôle du corps et l’observation des effets appartiennent au contrat
physique et à l’autorité native existants.

La déclaration de translation passive implique des changements de vitesse
nuls. Le prédicat d’avance doit être pur et constant. Il peut refuser un
intervalle avant publication de la commande. Le transport accepte les
prédictions de contact, y compris une absence explicite de support. Le
sampling se fonde sur le programme et les valeurs révisées. Les
[capacités avancées](#host-movement-capabilities-binding) sont optionnelles.

La création vérifie le plafond du payload natif avant allocation. Les callbacks
à budget reçoivent le solde après le débit du dispatch. Leurs crédits sont
ensuite débités par le noyau. Le compte inclut les crédits rapportés et exclut
les coûts non rapportés du host et les métadonnées. Les callbacks Java qui
lèvent une exception renvoient une erreur du modèle au noyau. Le prédicat
sans budget traduit une exception en refus d’intervalle. ABI 10 porte le
jeton de programme dans `RgnPhase` et dans ses conteneurs.
[Décisions sourcées](architecture.md#host-movement-model-binding) et [validation](build.md#host-movement-model-binding).

<a id="host-movement-capabilities-binding"></a>
### Référence cubique et reciblage des modèles hôtes

`HostMovementModel.create` accepte des capacités optionnelles. Le callback
cubique atteste quatre contrôles Bézier en offsets depuis la position
initiale, dans les axes de la requête. Le temps normalisé couvre toute
la durée de phase. Les contrôles sont finis et les extrémités égales
au zéro et au déplacement prévu. Le modèle s’engage à reproduire cette
courbe dans ses échantillons et ses enveloppes. Le lissage conserve
ses permissions, ses essais physiques et son contrôle des références.

Le prédicat de reciblage reçoit le candidat actif, son temps écoulé
et le suffixe préparé depuis l’état observé. Chaque candidat porte
le corps, les révisions, les états, la durée et le programme. Le
noyau préserve le modèle, les événements et l’échéance. Le changement
prend effet après un reçu appliqué sous l’autorité déjà engagée.

Ces requêtes sont pures et en temps constant. Les valeurs natives
transitent sur la pile. Les stubs Java partagent la durée de vie du
modèle. L’absence, l’exception ou une réponse malformée refusent la
capacité. ABI 11 versionne la définition C du modèle avec ses deux
pointeurs de fonction.
[Décisions sourcées](architecture.md#host-movement-capabilities-binding) et [validation](build.md#host-movement-capabilities-binding).

<a id="agent-endpoint-domains"></a>
### Choisir le domaine de chaque extrémité

Le contexte peut fournir à plusieurs demandes les mêmes providers Ground
et Volume, les mêmes ports et les mêmes transferts. Chaque demande peut
préciser le domaine et l’état de départ ou d’arrivée ensemble.

```cpp
auto request = context.agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .from(rgn::NavigationSourceDomain::ground, start)
    .goal(rgn::NavigationSourceDomain::volume, localGoal);
auto opened = request.open(requestRevision, planningWork, memory);
```

Avec un instantané de planification, la même demande utilise
`planning(snapshot).openSession(revisions, planningWork, memory)`.
Côté Java, les mêmes surcharges prennent `Domain.GROUND` ou
`Domain.VOLUME`. Les états suivent le cadre de leur provider.
La préparation commune applique la transformation Volume une fois
et publie les phases physiques dans le repère commun.

Un appel sans domaine rétablit le défaut du contexte pour l’extrémité
concernée. Le noyau refuse un domaine indisponible avant les appels
hôtes et la génération. Le tag choisit le provider de l’ancre. La
configuration et les mouvements du profil continuent de définir les
capacités du parcours. La reprise depuis un arrêt garde le repère
de l’observation et les exigences de l’ancre Volume explicite.

Les deux symboles C sont additifs sous ABI 11. Le setter C/Java copie
toujours un seul état et le tag scalaire passe par valeur. L’ouverture
conserve seulement deux tags dans la demande et modifie la copie
locale du descripteur. Les tables du contexte restent partagées.
[Décisions](architecture.md#agent-endpoint-domains) et [validation](build.md#agent-endpoint-domains).

<a id="profile-routing-domains"></a>
### Domaines de routage du profil

Le contexte capture les providers disponibles et leurs déclarations.
La sous-chaîne de routage choisit les providers que le profil autorise.
Les deux extrémités de la demande indiquent leurs providers et leurs
repères selon le contrat des extrémités typées.

```cpp
auto built = profileBuilder.routing()
    .domains(rgn::NavigationRoutingDomains::groundAndVolume)
    .search(rgn::searchAlgorithms::aStar, searchLimits)
    .repair(rgn::searchAlgorithms::lpaStar, repairLimits, repairRevision)
    .end()
    .build(resolutionLimits, setupWork, memory);
```

Java expose `routing().domains(Domain.GROUND, Domain.VOLUME)`.
`commonRoutingDomains(...)` fixe le plafond commun du profil composé
et `routingDomains()` lit la permission effective dans le noyau.
L’ABI C 11 ajoute deux symboles pour fournir les ensembles commun et
profil et lire la sélection effective. Les layouts C existants
restent valides.

Le résolveur hérite par défaut de Ground et Volume. Un profil peut
réduire la sélection commune. Les demandes héritent de cette
permission et les snapshots statique et réparable la conservent.
Un élargissement est refusé. Les extrémités interdites produisent
`unsupported` avant génération ou acquisition du sampler.

Une route mono-domaine prépare uniquement les sources, ancres et
modèles permis. Les ports actifs sont exportés dans l’ordre déclaré.
Les transferts inter-domaines sont actifs avec les deux providers.
Les IDs exportés sont opaques et stables pendant la réparation de
la même source. Une autre politique demande une nouvelle ouverture
avec une révision de source distincte.

Le contrat historique de session mixte exige quatre IDs nommés et
une permission mixte. Le contexte général et les sessions directes
acceptent les profils restreints. Les sources opaques et les fenêtres
régionales acceptent la politique Ground et Volume.
[Décisions sourcées](architecture.md#profile-routing-domains) et [validation](build.md#profile-routing-domains).

<a id="mixed-fluent-chain"></a>
### Parcours mixte par le DSL natif

Le profil sélectionne les mouvements décrits par l’hôte et compose
routage, réparation, lissage, steering, suivi et reprise. Le contexte
capture les providers et les transferts. La demande ouvre la session
avec un instantané de planification et un monde d’exécution distinct.

```cpp
auto opened = captured.context->agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .planning(snapshot)
    .from(NavigationSourceDomain::ground, start)
    .goal(NavigationSourceDomain::ground, goal)
    .openSession(revisions, planning, memory);
```

Le test [natif](../modules/rgn-kernel/tests/joined_movement_tests.cpp)
ferme le premier transfert, répare sous un nouveau grant et publie un
guide après deux passes de lissage. Les frontières des transferts sont
protégées. L’admission demande la révision exacte du guide. Le même
propriétaire émet les commandes dont l’hôte intègre les références
physiques et accuse réception. Le scénario perturbé observe une
décision de replanification, puis un freinage avant la libération du
corps. Le [contrat Java](../modules/rgn-java-bindings/src/test/java/rgn/SourceCompositionContract.java)
exerce les mêmes opérations publiques via FFM.

P37c1 a exercé le programme conditionnel par la préférence native et
la préparation locale Java. Le témoin natif utilise désormais aussi
le programme pendant le suivi, via le choix explicite décrit ci-dessous.
[Validation initiale](build.md#mixed-fluent-chain).

<a id="conditional-guide-following"></a>
### Programme de steering pendant le suivi du guide

```cpp
profileBuilder.steering(steeringSettings).program(program).end()
    .following(followingSettings, maximumPolicyBytes)
    .useSteeringProgram()
    .weights(candidateWeights)
    .end();
```

La sélection dans `following` utilise le programme effectif du profil.
L’admission contrôle toutes les recettes et le registre de suivi.
Avec le seul point du guide, un choix contient une base linéaire.
À une jonction éditable, les
gardes sélectionnent une recette sur l’état observé et le guide
fournit son point de visée. Les jonctions protégées conservent leur
comportement. La préférence entre ensuite dans les essais de vitesse,
l’évitement éventuel et la préparation physique habituels. La
session conserve l’unique autorité et les mêmes reçus.

Une recette qui requiert une cible mobile peut être enregistrée.
Si elle est sélectionnée, le validateur du registre refuse les données
manquantes. Le suivi conserve cette erreur sans essayer une autre
branche. Les axes indépendants peuvent fournir l’orientation à
partir de leurs propres observations.

Le suivi conditionnel explicite exige l’admission `follow`.
Le C++ expose l’indice de branche dans les statistiques de l’évaluation
du suivi. Java sélectionne le même programme via
`following(...).useSteeringProgram()` et lit le choix effectif
dans les rapports de sections. [Décisions](architecture.md#conditional-guide-following)
et [contrats C/Java](build.md#conditional-guide-following-binding).

<a id="guide-program-host-observations"></a>
### Observations hôte de la recette de suivi

L’admission C++ accepte une `PathSteeringProgramSource` partagée dans
`NavigationFollowingInput::programSource`. Aux jonctions éditables,
elle reçoit la branche sélectionnée, l’état du corps, le repère et
le temps, la durée de la phase et le point de visée borné du guide.
Elle lie la recette fournie et rend une observation portant le même
corps, la même source, la même version et la même époque. Le programme
refuse un binding qui appartient à une autre recette. Le registre
valide les données de cible, de plan et de consigne.

Le programme peut composer les axes de translation. La pose
indépendante utilise le monde orienté déjà admis. Une limite de
vitesse terminale guide la projection et est certifiée sur les
vitesses candidates et résolues. Le repère est recontrôlé pendant
la validation physique qui précède la commande. Les recettes de
regard et le mouvement passif restent hors de ce contrat de translation.
Java transmet le même contrat avec `PathFollowing.ProgramSource` dans
la demande de suivi. Le callback reçoit la requête et la portée
d’acquisition de la branche, puis retourne les observations et leur
époque. [Décisions](architecture.md#guide-program-host-observations)
et [contrats C/Java](build.md#guide-program-host-binding).

<a id="guide-program-facing"></a>
## Recettes de regard pendant le suivi

T172 P37c4 raccorde l'axe angulaire des recettes au suivi admis.
Le profil choisit `steering().program(...)` puis
`following().useSteeringProgram()`. L'admission transmet la source
d'observations via `NavigationFollowingInput.programSource`. Le monde
live fournit les services de pose et de validation de
`SteeringFollowingWorld`. Le programme possède ses branches et ses clés.

Chaque phase éditable lie une seule recette puis compose ses axes dans
le registre. La pose observée, son époque et sa préférence angulaire
rejoignent la preuve orientée existante. Aucune seconde acquisition de
pose n'est nécessaire. Le résolveur préserve position et support du
guide et la vitesse projetée. Le validateur contrôle le mouvement
complet avant la commande sous l'unique autorité déjà engagée.

Une branche peut sélectionner seulement le regard ou seulement la
translation. La première garde la vitesse du guide, la seconde sa
pose terminale. Une jonction protégée ne sélectionne aucune branche.
Son raccord de pose conserve la preuve physique. Une accélération de
retour excessive refuse la commande et conserve l'autorité jusqu'à
l'arrêt confirmé. Les observations périmées et les changements de
repère sont refusés avant la résolution de locomotion.

Java compose les mêmes choix via les sections du profil et
`PathFollowing.ProgramSource`. Les observations passent dans le
transport existant, y compris les cibles de vitesse angulaire. Le
catalogue C/Java accepte `poseFromWorld` sans politique de regard fixe.
La capacité de pose du monde reste vérifiée à l'ouverture et à la
préparation. Le transport conserve ABI 11.

[Décisions, alternatives et limites](architecture.md#guide-program-facing).

<a id="native-dsl-usage"></a>
## Utiliser les chaînes natives et leur façade Java

Le socle audité par T172 P37c5 possède trois constructions. Le profil
décrit les choix, le contexte partage les sources et registres, puis
la demande fixe le corps, les mondes et les extrémités. Le terminal
ouvre le propriétaire existant de planning. Les commandes demandent
ensuite préparation, admission et observations de l'hôte.

Le parcours C++ compilé est `NativeSetup::profile` puis `nativeChain`
dans `modules/rgn-kernel/tests/joined_movement_tests.cpp`. Son hôte
générique fournit les modèles, corps et validations. Les données de
catalogue arrivent au `NavigationConfigurationBuilder` par
`movements(catalogue, selection, revision, overrides)`, puis `capture`.
Le constructeur suivant reçoit cette capture, les révisions et les
ressources explicites. Extrait du profil compilé.

```cpp
NavigationProfileBuilder builder(
    std::move(*captured.input), profileRevision, effectiveRevision,
    compositionLimits, setupWork, memory);

builder.routing()
    .domains(NavigationRoutingDomains::groundAndVolume)
    .search(searchAlgorithms::aStar, searchLimits)
    .repair(searchAlgorithms::lpaStar, repairResources, repairRevision)
    .end()
    .smoothing(smoothingSettings)
    .then(smoothingAlgorithms::greedyShortcut)
    .then(smoothingAlgorithms::catmullRom)
    .end()
    .steering(steeringSettings)
    .program(program)
    .end()
    .following(followingSettings, followingPolicyBytes)
    .useSteeringProgram()
    .weights(weights)
    .guideRecovery(maximumRecoveryPhases)
    .end()
    .execution(executionSettings)
    .recovery(recoverySettings)
    .end();

auto built = builder.build(resolutionLimits, setupWork, memory);
```

Les noms de paramètres ci-dessus représentent les valeurs du même
test. L'exécutable contient aussi leur construction, leurs bornes et
les contrôles de succès des terminaux. Les chaînes possèdent leurs
clés, poids et choix. Elles n'empruntent pas les vues temporaires
fournies aux setters. La ressource PMR garde sa durée de vie déclarée.

Le contexte est capturé par `NavigationBuilder` après sélection de la
composition des sources et des registres partagés. La demande native
du parcours compilé utilise ce contexte.

```cpp
auto opened = captured.context->agent(body)
    .usingProfile(profile)
    .in(liveWorld)
    .planning(planningSnapshot)
    .from(NavigationSourceDomain::ground, initial)
    .goal(NavigationSourceDomain::ground, destination)
    .openSession(revisions, planningWork, memory);
```

La façade Java suit les mêmes propriétaires. Le constructeur composé
`NavigationProfile.profile(compositionSettings)` reçoit les quotas et
révisions du setup. Ses sections `routing()`, `smoothing(...)`,
`steering(...)`, `following(...)` et `execution(...)` transmettent les
choix au C++. Le catalogue est fourni par `movements(available, selected)`.
L'appel `resolve(catalogueRevision)` publie le profil. Le contexte
`NavigationContext.composition(...)` capture les providers, les ports
et leurs modèles. Extrait du parcours compilé
`SourceCompositionContract.chain`.

```java
try (var context = NavigationContext.composition(sources, contextLimits);
     var profile = chainProfile();
     var request = context.agent(body, requestLimits)
         .usingProfile(profile)
         .in(liveWorld)
         .planning(planningSnapshot)
         .from(Domain.GROUND, initial)
         .goal(Domain.GROUND, destination);
     var session = request.openSession(revisions, planningWork)) {
    // Advance, then smooth and admit with current permissions.
    // Propose commands and acknowledge the host's observed receipts.
}
```

| Choix de l'exemple convenu | Entrée actuelle et durée de vie |
| --- | --- |
| Corps et physique | `agent(body).in(world)` identifie le corps dont l'hôte fournit géométrie, contacts, sampling et validation. Le monde live est distinct du snapshot de planning |
| Mouvements disponibles et sélection du profil | Catalogue immuable natif et sélection explicite ; déclarations communes ou `HostMovementModel` Java retenu dans le catalogue du profil |
| Domaines, recherche et réparation | `routing()` dans le profil ; domaines des extrémités dans la demande ; A*/Dijkstra et LPA*/D* Lite/D* intégrés en Java |
| Passes de smoothing | Sous-chaîne ordonnée `then(...)` ; appel `smooth(...)` avec la révision et les permissions du guide courant avant publication |
| Conditions et opérateurs | `SteeringGuardBuilder.all/any/negate` et `SteeringProgramBuilder.when/otherwise` natifs ; `SteeringGuard.all/any/not` et `SteeringProgram.builder` Java construisent les mêmes données. La sélection reste native |
| Steering et regard | Recette ou programme possédé par le profil ; les observations live de la branche sélectionnée viennent de `PathSteeringProgramSource` côté natif et `PathFollowing.ProgramSource` en Java |
| Évitement | `steering().avoidance(...)` configure la phase locale. Pour le suivi, `PathFollowingSettings.avoidance` ou `ProfileFollowing.Parameters.avoidance` configure la projection ; le snapshot observé accompagne chaque préparation concernée |
| Petits écarts, grands écarts et monde périmé | Seuils et décisions typés de `execution(...).recovery(...)` ; arrêt confirmé et `afterStop(...)` pour un redémarrage. Le raccord de guide utilise son cap séparé ; les politiques orientées refusent ce pont |
| Limites et effets | Quotas distincts de capture, résolution, planning, smoothing et exécution. Les setters de profil et l'ouverture ne transmettent aucune commande à l'hôte |

Les services régionaux, les champs partagés et les familles de steering
spécialisées ont leurs entrées Java directes dans le
[tableau de couverture](build.md#binding-contract-coverage). Les registres
personnalisés et les propriétaires avancés qui y sont absents restent
des écarts de parité. Cette correspondance ne ferme pas leur backlog.
[Qualification ciblée du parcours complet](build.md#native-dsl-delivery-audit).

<a id="c-steering-registry"></a>
## Registre de steering personnalisé depuis C

T172 P38a expose les stratégies du `SteeringRegistry` natif via le
transport de `rgn-java-bindings`. `rgnSteeringRegistryCreate` reçoit
les plafonds d'inscriptions, d'octets de clés et les crédits de setup.
Les modes intégrés restent disponibles dans ce même registre.
`rgnSteeringRegistryAdd` copie la clé et inscrit calcul, validation
optionnelle et axe. Une clé existante est refusée. L'ajout consomme
le budget cumulatif initial et ne le renouvelle pas après un échec.

Le callback reçoit les vues normalisées de `SteeringInput` et
`SteeringSettings`. Positions, vitesses, support, état hôte, repère,
cibles et options conservent leurs sens natifs. Le token permet
`rgnSteeringAlgorithmRemaining`, `rgnSteeringAlgorithmConsume` et
`rgnSteeringAlgorithmAllocate`. Le scratch et les pointeurs empruntés
ne sortent pas de la portée du callback. Un épuisement ignoré refuse
quand même la préférence. Les erreurs du callback passent par le
catalogue existant de statuts et d'issues.

| Usage | Entrée du transport |
| --- | --- |
| Contributions pondérées | `rgnSteeringRegistryEvaluate` |
| Composition des axes | `rgnSteeringRegistryCompose` |
| Construction d'une recette avec clés personnalisées | `rgnSteeringRecipeCreateWithRegistry` |
| Composition d'une recette | `rgnSteeringRegistryComposeRecipe` |
| Programme conditionnel et acquisition choisie | `rgnSteeringRegistryComposeProgram` |
| Admission du suivi sous le registre retenu | `rgnFollowingAdmitWithRegistry` |

L'évaluation et la composition restent des préférences. Le suivi
prépare et valide le mouvement avant sa commande. Il conserve une
référence au registre et la même autorité de mouvement. Les signatures
antérieures conservent leur choix intégré. Les wrappers historiques
de création/composition de recette et de suivi utilisent les mêmes
fonctions avec leur sélection par défaut.

`rgnSteeringRegistryDestroy` refuse pendant un callback, depuis un
autre thread et tant qu'une politique native retient le registre.
Le contexte hôte et les callbacks restent valides jusqu'à la fermeture
réussie. Détruire le plan retire sa politique et libère cette référence.
Le rapport d'inspection décrit les inscriptions personnalisées et
le handle, avec le périmètre mémoire déclaré.

ABI 11 reste explicite. Ce lot fournit le transport C et un trajet
Ground dont les commandes et reçus sont réellement exercés par l'hôte
de test. La [génération FFM et les upcalls Java](build.md#steering-registry-ffm)
sont maintenant qualifiés dans leur périmètre, comme les
[préférences de la façade typée Java](#java-steering-registry). Le [suivi Java](#java-following-registry) et les
[phases locales avec registre personnalisé](#java-registered-steering-phases)
sont ensuite qualifiés dans leurs lots distincts.
[Décisions et limites](architecture.md#c-steering-registry),
[qualification ciblée](build.md#c-steering-registry).

<a id="java-steering-registry"></a>
## Registre personnalisé depuis Java — T172 P38b.2

Le propriétaire `SteeringRegistry` expose le registre C++ existant par
FFM. Après chargement du produit, le consommateur fournit les limites
de setup, de wire et de lecture du callback. Les axes sont un ensemble
fermé ; les clés et calculs hôtes restent extensibles.

```java
var created = SteeringRegistry.create(registryLimits);
try (var registry = created.registry().orElseThrow()) {
    var added = registry.add("host.preference", SteeringRegistry.Axis.LINEAR,
        (observed, settings, context) -> {
            if (!context.consume(hostCredits))
                return SteeringAlgorithm.Result.refused(Status.WORK_LIMIT, Steering.Issue.NONE);
            return SteeringAlgorithm.Result.velocity(hostPreference);
        });
    if (added.status() != Status.READY)
        throw new IllegalStateException(added.toString());
    var built = SteeringRecipe.builder(recipeLimits)
        .linear("host.preference")
        .build(registry);
    try (var recipe = built.recipe().orElseThrow()) {
        var evaluated = registry.compose(recipe, input, observations);
    }
}
```

`registryLimits`, `hostCredits`, `hostPreference`, `recipeLimits`, `input`
et `observations` sont des valeurs hôtes explicites. L'inscription peut
recevoir un quatrième argument de validation, exécuté même à poids nul.
Les évaluations exposent diagnostic natif et exception originale contenue.
La régulation des vitesses/accélérations, les rôles et les quotas restent
dans le noyau. Aucun mode intégré n'est recalculé dans Java.

`evaluate` compose les contributions pondérées. `compose` accepte une
composition d'axes, une recette ou un programme avec son acquisition
typée. La recette ne capture pas son registre : sa composition historique
garde les modes intégrés. Un programme partage les recettes et acquiert
une seule branche, même après fermeture des handles de setup.

Le callback reçoit les snapshots d'état, cibles/mouvement, repères,
prévision, orientation/attitude/vitesse angulaire, plan, drive, orbite,
ellipse, rayon programmé et lead, ainsi que les réglages optionnels.
`remainingWork`, `consume` et `allocate` accèdent au grant/scratch natif.
La mémoire temporaire retourne un `MemorySegment` dont la portée expire
au retour du callback ; le contexte aussi. Un épuisement natif ignoré
refuse tout de même la préférence. Les allocations VM et le travail
externe non déclaré gardent leur périmètre explicite.

La fermeture est explicite, idempotente et sur le thread créateur. Un
refus C conserve les stubs. Les préférences personnalisées Java sont
disponibles, ainsi que leur [injection dans le suivi admis](#java-following-registry).
Les [phases physiques locales](#java-registered-steering-phases) sont
qualifiées séparément. Une préférence seule n'est pas une commande exécutable. [Décisions](architecture.md#java-steering-registry) et
[qualification ciblée](build.md#java-steering-registry).

<a id="java-following-registry"></a>
## Suivi avec registre Java personnalisé — T172 P38b.3a

Une demande de suivi peut choisir le même `SteeringRegistry` que les
évaluations et recettes, en conservant ses permissions et limites :

```java
var admission = plan.follow(request.usingRegistry(registry));
```

`NavigationSession.follow` utilise le même contrat. Les anciennes
demandes sans sélection conservent les modes intégrés. L'admission
n'exécute pas le calcul de steering par avance ; le noyau sélectionne
et appelle les fonctions pendant la préparation physique, avec les
observations courantes et le grant/scratch natifs existants.

Le plan retient le registre et les éventuels stubs d'acquisition du
programme uniquement après publication C. Un refus garde l'ancien
couple. Deux plans du même thread peuvent partager les fonctions ;
leurs appels et causes de callback restent isolés. Une exception est
contenue dans l'upcall puis restituée avec sa cause originale. Un quota
ignoré, une observation périmée ou un refus physique ne deviennent pas
une commande réussie. Les snapshots de callback restent possédés ;
son contexte et son scratch expirent à son retour.

`registry.close()` refuse pendant un callback, depuis un autre thread
et tant qu'une politique native le retient. Le plan ne ferme pas ce
registre partagé. Une réparation conserve l'ancienne politique jusqu'à
la nouvelle admission ; l'ancien registre peut fermer après remplacement
ou destruction du dernier consommateur. Une admission sans suivi
permise retire aussi sa dépendance Java ; les profils imposant un
programme gardent leur refus de contournement.

Le déplacement explicite du départ utilise D* Lite ; LPA* reste à départ
fixe et retourne sa demande de redémarrage, sur Ground comme sur Volume.
Un suffixe terminal protégé peut conserver son mouvement original sans
invoquer le nouveau steering. La qualification inclut aussi un suffixe
réparable où le nouveau calcul et la nouvelle source sont appelés.
Les étapes d'admission, proposition, application et reçus restent
explicites ; aucune seconde autorité Java n'est ajoutée.

Le raccord aux [phases locales de SteeringPhase](#java-registered-steering-phases)
est qualifié séparément ; les autres écarts du backlog global restent ouverts. [Décisions](architecture.md#java-following-registry),
[qualification et limites](build.md#java-following-registry).


<a id="c-registered-steering-phases"></a>
## Phases locales avec registre personnalisé C — T172 P38b.3b

Les quatre entrées de ce lot historique sont retirées en
[C50](build.md#steering-program-phase-c-abi-retirement).

Les entrées rgnSteeringPrepareRegisteredPhase,
rgnNavigationProfilePrepareRegisteredSteeringPhase,
rgnSteeringContinueRegisteredPhase et
rgnSteeringContinueRegisteredProfilePhase adaptent RgnSteeringPhaseIntent
aux helpers existants. Registre requis, exactement une composition, sélection,
garde ou source ; recette optionnelle seulement avec composition.
L'ouverture standalone par source exige aussi le programme. Profils et
continuations réutilisent le programme retenu, sans substitution de réponses.

Chaque opération emprunte les fonctions jusqu'à son retour. Le registre peut
ensuite fermer : MovementExecution possède déjà le modèle et les valeurs
préparées. Une continuation fournit explicitement son registre, éventuellement
un autre owner compatible, sans nouveau grant. Elle garde la même autorité et
publie seulement une proposition ; le reçu confirme tout effet. Une préférence
ne remplace ni le resolver physique ni la validation de trajectoire.

Les anciennes fonctions restent intégrées. Une fermeture dans un callback
est refusée et les jetons/scratch ne survivent pas au calcul. Les épuisements
ignorés restent des refus ; une continuation refusée demande l'interruption
sans libérer l'autorité avant son reçu d'arrêt. [Décisions et limites](architecture.md#c-registered-steering-phases),
[qualification](build.md#c-registered-steering-phases). Cette tranche C seule
ne qualifie pas la façade Java personnalisée des phases.


<a id="java-registered-steering-phases"></a>
## Registre Java des phases locales — T172 P38b.3b

Le même SteeringPhase prépare et continue les calculs personnalisés :

~~~java
var opening = request.usingRegistry(registry);
var prepared = SteeringPhase.prepare(opening, host, boundary);
// Après statut READY et exécution confirmée par reçus :
var next = nextPhase.usingRegistry(registry);
var continued = phase.continuePhase(frontier, next, host, nextBoundary);
~~~

usingRegistry existe aussi sur ProfileRequest et ProfileNextPhase ; les
terminaux existants de SteeringRecipe, SteeringProgram et NavigationProfile
consomment cette sélection. L'absence utilise le registre intégré. La recette
possède les axes et le programme ses gardes, jamais les callbacks du registre.
Chaque opération garde l'emprunt jusqu'à ses décodages Java. Fermer le registre
après préparation ou continuation reste possible avant les commandes/reçus.
La continuation choisit explicitement ses fonctions, sans ajout de crédit.

Les nouvelles sélections natives directes, recettes, conditions et programmes
conservent la préparation du corps et la même autorité. Une erreur de callback
restitue sa cause originale ; le contexte et le scratch expirent au retour.
Un refus de physique, de crédit ou de mémoire ne publie pas de transition et
n'efface pas la nécessité d'un arrêt observé. Les anciens constructeurs restent
présents ; l'arité des record patterns a changé. [Décisions](architecture.md#java-registered-steering-phases),
[qualification et limites](build.md#java-registered-steering-phases).


<a id="static-search-query-transport"></a>
## SearchQuery et SearchSpace en C — T172 P39.1

rgnSearchOpen adapte une description RgnSearchSpace au même SearchRegistry
natif. La stratégie est une clé bornée ; cette entrée utilise les modes
intégrés, sans repli pour une clé inconnue. L'owner RgnSearchQuery possède
requête, crédits et ressource de copie. La description C est copiée mais
ses callbacks/userdata doivent vivre jusqu'à rgnSearchQueryDestroy.

rgnSearchQueryAdvance applique une tranche de maximumExpansions, avec le
même grant jusqu'au résultat ou à l'annulation. rgnSearchQueryRead expose le
rapport conservé, pas une nouvelle certification du monde courant. Les codes
RgnSearchReport.status gardent les causes natives distinctes, dont StateLimit
et FrontierLimit ; le RgnStatus de l'opération peut les regrouper en MemoryLimit.

Dans evaluate/expand, rgnSearchRemaining, rgnSearchConsume et
rgnSearchScratchAllocate utilisent le token courant. rgnSearchEmit est réservé
à expand et transmet le sink natif. Le jeton et les allocations de scratch
expirent au retour ; ne pas conserver ou forger une vue non bornée. Un refus
d'émission impose d'arrêter l'énumération. Un résultat source incomplet reste
MissingData/Unsupported ; seul l'exhaustion complète autorise NoPath.

rgnSearchQueryCopyPath écrit tout ou rien dans la sortie fournie. Une capacité
trop petite expose la taille requise sans dépenser les crédits de copie.
maximumOutputBytes borne le staging natif ; un refus de ce cap ne nie pas
qu'un chemin a été trouvé. Les IDs/actions et coûts publiés restent liés à
la révision de recherche. La copie elle-même recontrôle cette révision.

Réentrance et mauvais thread sont refusés avant callbacks et sorties ; les
exceptions sont contenues. Aucune autorité de mouvement n'est créée par ce
service de recherche générique. Cette fondation ne qualifie pas à elle seule les extensions ; les
[factories C personnalisées](#static-search-registry-transport) sont raccordées
séparément. Sessions incrémentales personnalisées C/Java et qualification
physique restent des obligations distinctes.
[Décisions et sources](architecture.md#static-search-query-transport),
[preuves](build.md#static-search-query-transport).


<a id="static-search-registry-transport"></a>
## Registre C des solveurs statiques — T172 P39.2

rgnSearchRegistryCreate/Add/Inspect/Destroy composent le SearchRegistry natif.
Les caps de stratégies et de clés concernent les entrées personnalisées ; les
deux modes intégrés restent présents. La clé d'une entrée existante ne peut
être remplacée. Le grant de setup est cumulatif, sans retry automatique.

RgnSearchAlgorithmDefinition porte create/advance/copy/cancel/destroy.
create et advance remplissent un RgnSearchReport conservé nativement ; la
lecture du rapport ne rappelle pas l'extension. create publie son userdata et
peut produire immédiatement une solution ou un refus terminal. L'ouverture
Ready signifie propriétaire publié : inspecter le rapport avant d'utiliser un
chemin. Un état partiellement publié est détruit exactement une fois.

rgnSearchOpenWithRegistry utilise le même RgnSearchQuery que le socle direct.
Une clé absente est refusée, pas rabattue sur un mode intégré. Le registre
refuse de fermer pendant un callback, depuis un autre thread ou tant qu'il
est retenu. Le propriétaire ferme ses requêtes avant leurs callbacks/stubs.

Dans un callback d'algorithme, rgnSearchSourceEvaluate, SourceExpand et
SourceExhaustion empruntent la vraie source native. SourceExpand transmet ses
voisins à un consommateur synchrone doté de son propre token. Celui-ci peut
consommer/allouer, mais pas réentrer la source. rgnSearchWorkspaceAllocate
publie un bloc natif valide jusqu'à la destruction de l'algorithme, à la
différence du scratch limité au callback. Les refus ignorés restent effectifs.
Le token ferme dès le retour du callback, avant les validations natives ;
une vérification du but ne prolonge pas ce prêt.

Le wrapper garde les crédits initiaux, la révision et les plafonds du query.
Sa copie est atomique et vérifie forme, coûts publiés et but terminal ; les
arcs, l'objectif exact et l'optimalité restent des obligations de l'extension.
Aucune autorité de mouvement n'est créée. destroy ne doit pas lever ; ses
violations C++ sont comptées dans retirementFailures sans nouveau callback.
Le [raccord aux profils/contextes](#navigation-search-registry) complète ce
service ; la façade Java des factories reste à implémenter.
[Décisions](architecture.md#static-search-registry-transport),
[qualification bornée](build.md#static-search-registry-transport).

<a id="navigation-search-registry"></a>
## Recherche personnalisée dans les contextes et profils C — T172 P39.3

Les créateurs GroundWithSearchRegistry, VolumeWithSearchRegistry et
CompositionWithSearchRegistry capturent un vrai registre statique partagé.
Les anciennes entrées continuent de choisir les modes intégrés. Le handle
doit être vivant sur son thread propriétaire pendant la création ; contexte,
demande et plan gardent ensuite leurs propriétaires natifs. La fermeture
du registre est refusée pendant cette détention. Les callbacks/userdata hôtes
doivent rester valides jusqu'à sa fermeture réussie.

NavigationProfileComposition.search garde son choix extensible existant.
AssembleWithSearchKeys accepte en plus common/profile par descripteur de
section ; ResolveSectionsWithSearchKey expose le même choix à une requête.
Les clés sont copiées sous caps/crédits, avec les mêmes révisions et origines.
Clé et enum stratégie dans la même section sont exclusifs, comme clé et bloc
incremental. La surcharge requiert le droit externe STRATEGY ; elle conserve
le choix de réparation séparé du profil. Un profil ne contient pas de fonction
de recherche. Une clé inconnue est refusée à sa consommation sans fallback.

Le test d'extension délègue à l'A* C++ existant au travers des vues C de source,
avec un workspace fourni par le parent. Son ledger local débite chaque delta
au grant de production avant publication ; il ne renouvelle aucun budget.
Il exerce les providers réels et la préparation physique commune, puis les
commandes et reçus observés Ground, Volume et Ground–Volume–Ground. Aucun
nouvel algorithme ni graphe n'est implémenté dans le binding ou le test.

Les scopes internes du registre conservent désormais la garde de l'appel
extérieur. Le validateur physique du parcours mixte vérifie le refus réentrant
après retour de la factory, avant admission. La copie/destruction de la garde
ne peut pas désarmer un appel vivant.

Limites : l'extension arbitraire reste responsable de son objectif/coût et de
son optimalité. Found ne donne ni mouvement ni permission d'admission. Le
lot ne qualifie pas la façade Java personnalisée, la réparation extensible
ou la coordination globale. [Décisions et sources](architecture.md#navigation-search-registry),
[preuves ciblées](build.md#navigation-search-registry).

<a id="static-search-ffm"></a>
## Stubs Java générés pour SearchQuery/SearchSpace/Registry — T172 P39.4a

La sélection jextract expose les 24 entrées C de recherche statique et de
sélection du registre/clé dans les contextes et profils. Les DTOs et dix types
de callback viennent directement du header C, avec ses constantes de statut.
Aucun solveur ni propriétaire natif n'est ajouté. Les clés extensibles ne sont
pas remplacées par SearchStrategy, qui reste le catalogue fermé des raccourcis
intégrés Java. Les nouvelles classes générées sous rgn.internal.ffm sont une
implémentation interne, pas une façade publique Java stable.

Le banc SearchFfmContract utilise les solveurs natifs sur une source Java et
vérifie une factory stateful minimale. Il exerce revision par valeur, snapshots,
copie d'IDs/actions/coûts, create/advance/copy/cancel/destroy, workspace persistant,
scratch et vues de source synchrones, refus ignorés et copie atomique. Les
exceptions VM sont interceptées dans les stubs du banc. Les arenas survivent
à leurs consommateurs natifs ; un close refusé ne les libère pas.

Limites : le témoin de factory ne sait résoudre qu'un arc et refuse le reste.
Les tests de recherche native exercent un graphe plus général sans le résoudre
en Java. Les créateurs/couches sont liés et refusent les arguments invalides ;
ce contrôle ne qualifie ni leur utilisation physique depuis Java ni un SDK
packagé. La façade publique typée et la composition de registre dans les chaînes
Java restent ouvertes. [Choix/sources](architecture.md#static-search-ffm),
[preuves](build.md#static-search-ffm).

<a id="public-static-query"></a>
## Source et query statiques publics en Java — T172 P39.4b.1

SearchSpace fournit révision, Evaluation, Transition/Sink et complétude du
modèle discret hôte. Context expose le grant original et le scratch natif
pendant l'appel uniquement. SearchQuery.open(source, request) consomme les
A*/Dijkstra intégrés réels : une clé absente refuse, sans fallback. Les clés
personnalisées nécessiteront le registre public encore à réaliser.

```java
var request = new SearchQuery.Request(strategyKey, initialId, workGrant,
    nativeLimits, maximumKeyBytes, maximumOutputBytes, transportLimits);
var opened = SearchQuery.open(hostSpace, request);
// Le consommateur inspecte opened.report() avant d'utiliser l'owner optionnel.
try (var query = opened.query().orElseThrow()) {
    var result = query.advance(expansionSlice);
    if (result.phase() == SearchQuery.Phase.FOUND) {
        var path = query.copyPath();
        // Le statut de copie et sa liste possédée sont distincts du résultat natif.
    }
}
```

read, advance, cancel et copyPath n'ajoutent aucun grant ni retry. Le statut
de l'opération et la phase de la recherche restent distincts ; un refus de
copie Java peut conserver FOUND. Les valeurs copiées survivent à la fermeture.
Les IDs/actions long conservent les bits uint64 de la source ; les coûts sont
les résumés arrondis natifs et ne deviennent pas les clés exactes du solveur.

Request expose limites natives, crédits, cap de clé, staging natif et
TransportLimits(wire, callback, étapes). Ces caps ne mesurent pas les objets
VM/hôtes ou metadata externes. Context, Sink et segments scratch expirent au
retour du callback. Le query retient source/stubs jusqu'après destruction C,
refuse mauvais thread/réentrance, libère la source après close et conserve
callbackFailure() pour inspection même après close réussi.

La recherche d'un graphe fourni par Java n'est pas une admission physique.
Registre/factory typés et sélection dans les chaînes contextes/profils restent
ouverts. [Décisions et limites](architecture.md#public-static-query),
[preuves ciblées](build.md#public-static-query).

<a id="public-static-registry"></a>
## Factories statiques publiques en Java — T172 P39.4b.2a

SearchRegistry.create(limits), add(key, algorithm), inspect et open(source,
request) exposent le registre C réel. Les modes intégrés et les extensions
utilisent le même SearchQuery. Le registre garde stubs et états sous quotas
distincts : définitions/clés/travail natifs, wire/bytes visités et slots VM.
Les queries intégrés ne consomment aucun slot Java. Une clé absente refuse,
aucune entrée existante n'est remplacée, aucun grant n'est renouvelé.

SearchAlgorithm.create reçoit Input et Context et transfère un State isolé.
Son report initial et chaque advance fournissent un Snapshot validé/caché
nativement. Les vues evaluate/expand/exhaustion empruntent la vraie source ;
les consommateurs ont un Workspace propre sans vues récursives. Leurs contexts
et scratch expirent au retour, leurs allocations workspace à la fin de State.close.
Le contexte extérieur est suspendu pendant ces appels. State.copy écrit les
étapes dans le PathSink attendu, sans publication partielle vers le caller.

Refus/exception après publication partielle garde le slot jusqu'au destroy C.
Un State retourné est fermé une seule fois, même si son report échoue. Les
exceptions VM sont contenues et les causes de queries sont isolées. Une
exception de close void incrémente javaRetirementFailures et conserve sa cause,
distinctement du compteur C++ ; elle n'est pas rejouée. retirementFailure et
SearchQuery.callbackFailure restent inspectables après fermeture réussie.
Close refusé conserve stubs/états. Le natif garde l'ordre des refus de réentrance,
confinement et rétention, même pour une query intégrée sans slot Java.

Limites : ce lot qualifie le protocole direct. Le témoin d'extension ne sait
traiter qu'un arc vers un but et refuse un graphe général. Les solveurs natifs
restent qualifiés séparément. Les contextes/profils et leurs parcours physiques
personnalisés restent ouverts ; ce registre ne clôt ni T172 ni les bindings.
[Choix et sources](architecture.md#public-static-registry),
[qualification ciblée](build.md#public-static-registry).

<a id="captured-java-search-registry"></a>
## Registre statique Java partagé par les contextes — T172 P39.4b.2b

Les trois créateurs NavigationContext.ground/volume/composition acceptent une
surcharge avec SearchRegistry en dernier argument. Elle utilise les entrées C
WithSearchRegistry existantes. Le registre doit être produit par RGN, vivant
et sur son thread propriétaire ; null explicite est refusé. Les surcharges
historiques continuent d'utiliser les solveurs intégrés.

~~~java
try (var search = SearchRegistry.create(searchLimits).registry().orElseThrow()) {
    search.add("host.strategy", factory);
    try (var context = NavigationContext.ground(setup, sampler, contextLimits, search);
         var request = context.agent(body, requestLimits)) {
        request.usingProfile(profile).in(currentWorld).from(initial).goal(destination);
        try (var plan = request.open(revision, planningWork)) {
            // Advance, inspect, puis admission explicite : même plan C++.
        }
    }
}
~~~

La valeur profile choisit la stratégie (ProfileRouting.search existant) ; elle
ne possède aucun stub. Le contexte conserve le registre Java ; demande et plan
conservent les propriétaires existants. Fermer plans/sessions, demandes,
contexte, puis registre. Une fermeture native refusée garde les racines intactes.
Après destroy C réussi, le contexte libère sa référence au registre.

Chaque plan possède un Diagnostic et un HostCallbacks propre qui consulte les
causes hôtes/capturées et sa cause terminale de query. Le même diagnostic est
actif lors d'open et de ses opérations natives ultérieures. Un second plan
n'hérite pas des erreurs du premier. Un refus d'emprunt du registre de suivi
libère l'emprunt recherche déjà acquis avant toute réinitialisation d'erreur.
La session emploie le même NativePlan et conserve son solveur incrémental.
Une query peut avoir échoué à create/report tout en laissant le plan initial
planning ; le premier advance propage le statut et sa cause. Aucun retry.

O(1) racines et profondeur fixe de consultation par owner, aucune copie de
registry/geometry par agent. Quotas natifs, slots VM, wire, coûts hôtes et RSS
restent distincts. Les erreurs de retirement Java restent comptées séparément
et inspectables sur le registre après close.

Limites : les parcours physiques qualifiés ici utilisent A*/Dijkstra/réparation
C++ intégrés au registre sélectionné. Les factories Java sont exercées sur les
refus et lifetimes dans les trois domaines, pas comme solveurs généraux. La
délégation à un solveur C++ depuis une factory Java manque encore ; ne pas
ouvrir une requête publique dans un upcall, contourner CallGuard ou recopier
A* en Java. Les clés commune/requête et les parcours physiques personnalisés
restent dans l'action P39.4b.2. Le grand DSL et T172 ne sont pas terminés.
[Décisions et sources](architecture.md#captured-java-search-registry),
[preuves ciblées](build.md#captured-java-search-registry).

<a id="native-search-delegation"></a>
## Composition native depuis une factory C — T172 P39.4b.2c

ABI 11 additive : RgnSearchDelegationLimits et les six nouvelles fonctions
CreateWithDelegation/DelegateCreate/Read/Advance/Cancel/CopyPath, sans modifier
les anciens layouts. L'ancien RegistryCreate désactive cette capacité ; la
création explicite fixe nombre total de créations, profondeur et octets de clé.

Un callback create/advance peut demander un enfant du même registre,
intégré ou personnalisé. La copie restitue seulement le chemin existant : elle
ne crée pas d'enfant et n'autorise aucune expansion. Source, état initial, WorkBudget et ressource PMR
parent sont conservés ; aucune requête Open publique, grant supplémentaire,
source copiée ou autorité de mouvement. L'ID unique n'est pas une adresse.
Le token doit être actif sur le bon owner ; source/consommateur/ancien callback
ne donnent pas accès à ce service. Les fonctions read/advance/cancel valides
rendent Ready pour l'opération : le rapport porte la phase réelle de l'enfant.

Les capacités états/file des enfants se répartissent explicitement dans celles
du parent, sans renouvellement par annulation ou tentative échouée. Leurs octets
passent réellement par le QuotaResource parent, y compris listes et staging.
Les contrôles hors PMR sont rapportés séparément, bornés par le nombre de
créations ; les coûts hôtes et VM restent coopératifs. Un plafond de profondeur
reste à choisir en tenant compte de la pile de l'hôte : ce contrat ne transforme
pas des callbacks synchrones arbitraires en coroutines ou tâches parallèles.

SearchDelegation est un composant privé d'AlgorithmQuery. Le State hôte parent
est détruit avant ses enfants, eux-mêmes avant le workspace et son quota. Pas
de free de handle enfant ; l'annulation d'un enfant exige un token de callback
algorithme actif (cancel/destroy hôtes n'en reçoivent pas). Parent annulé ne
s'exécute plus ; ses états restent possédés jusqu'au retirement de la query.
Les durées des éventuelles vues VM devront suivre ce propriétaire.

Un refus fatal de délégation reste sur le scope même si le callback l'ignore ;
les opérations suivantes ne l'effacent pas. NoPath et annulation explicite d'un
enfant ne choisissent pas implicitement la politique de toute la composition.
La somme des expansions d'une opération respecte la tranche parent, y compris
si une factory est créée et avance un enfant pendant son initialisation. Le rapport
hôte doit couvrir au moins les états/files de ses enfants ; Root bytes/work
restent natifs. Lookup O(Q), stockage O(Q), agrégats/report O(1) ; copie O(P)
sous PMR avec publication atomique, hors coûts du solveur/hôte/allocateur.

Ce service permet un décorateur réel A*/Dijkstra ou une chaîne de factories
personnalisées. La [façade Java](#java-search-delegation) expose maintenant ce
service, avec sa génération FFM et ses parcours physiques qualifiés dans leur
lot. Les clés par couche restent dans objectif.md. Aucun algorithme de recherche n'est recopié dans
le transport. [Choix et sources](architecture.md#native-search-delegation),
[qualification](build.md#native-search-delegation).

<a id="java-search-delegation"></a>
## Factories Java composant les solveurs C++ — T172 P39.4b.2d

SearchRegistry.create(limits, DelegationLimits) active explicitement les trois
plafonds natifs de l'arbre : créations totales, profondeur et octets par clé.
create(limits) conserve la délégation désactivée. Les slots VM du registre,
bytes/work de recherche partagés et wire par callback restent distincts.

SearchAlgorithm.Context.delegate(key, limits) renvoie une Delegate empruntée,
possédée par C jusqu'au retirement parent. Elle offre snapshot (dernière valeur
immuable obtenue), read/advance/copy/cancel avec le Context actif du même Entry.
La vue reste confinée au thread ; le snapshot de valeurs peut être conservé
après retirement. Aucun close/free de l'enfant. State.cancel/close n'ont pas de
token : le parent natif arrête le travail et libère son arbre à son retirement.
Les limites états/file des frères sont explicitement partitionnées et les
bytes/work passent par les mêmes ressources natives.

~~~java
SearchAlgorithm strategy = (input, context) -> {
    var child = context.delegate("rgn.astar", input.limits());
    return new SearchAlgorithm.State() {
        public SearchAlgorithm.Snapshot report() { return child.snapshot(); }
        public SearchAlgorithm.Snapshot advance(SearchAlgorithm.Context current, long slice) {
            return child.advance(current, slice);
        }
        public Status copy(SearchAlgorithm.Context current, SearchAlgorithm.PathSink output) {
            return child.copy(current, output);
        }
        public Status cancel() { return Status.READY; }
        public void close() { /* Seule la vue est détenue ici ; C possède l'enfant. */ }
    };
};
~~~

Cette factory s'inscrit sous une clé choisie, utilisée par ProfileRouting.search
et le NavigationContext sélectionnant le registre. Elle adapte un solveur réel ;
le calcul reste celui d'A* C++. Une autre clé peut désigner Dijkstra ou une autre
factory du même registre. Les contextes Ground/Volume/composition et l'admission
existante restent les seuls propriétaires de préparation/mouvement.

Les nouveaux stubs couvrent six fonctions et RgnSearchDelegationLimits, ABI 11
additive. Les vues valident identité Entry/thread/lease ; contexte parent
suspendu lors des upcalls imbriqués et sérialisation jusqu'à la fin de l'émission
au sink. Les slots report/id/count/limits et le buffer chemin sont réutilisés
sous le Payload existant, chaque visite étant chargée. O(1) contrôles par vue et
callback ; O(P) staging/DTO pour P pas par copie, somme sous cap callback.
VM/hôte/allocateur et PMR/work natifs restent séparés ; aucun gain CPU annoncé.

NativeSearchQuery active le diagnostic de sa query pendant ses opérations,
comme NativePlan, pour les factories créées tardivement. Les refus inter-query
restent des rapports Reentrant dans sa frontière de refus. Un enfant échoué ou
mal retiré conserve sa cause sur la bonne query ; les compteurs de retirement
Java et C++ restent distincts. Found ne donne jamais une autorité de mouvement.

Les parcours physiques statiques Ground/Volume/mixte via factories personnalisées
sont qualifiés dans ce lot ; les clés commune/requête sont qualifiées ensuite
par [P39.4b.2e](#java-search-layers). Ni
réparation personnalisée, ni tout le DSL/bindings ne sont déclarés terminés.
[Décisions et trois sources](architecture.md#java-search-delegation),
[preuves et limites](build.md#java-search-delegation).

<a id="java-search-layers"></a>
## Clés de recherche dans les trois couches Java — T172 P39.4b.2e

NavigationSections.builder().strategy(String) expose les clés du registre natif
sur les couches commune, profil et requête. strategy(SearchStrategy) garde ses
valeurs intégrées ; dans le builder, le dernier de ces setters remplace l'autre.
Le record ajoute strategyKey en dernier composant et conserve son constructeur
précédent. Fournir enum et clé simultanément au constructeur canonique est invalide.

~~~java
builder.common(NavigationSections.builder().strategy("host.common").build(), caps)
    .configuration(NavigationSections.builder().strategy("host.profile").build(), caps)
    .requestPolicy(NavigationSections.Policy.allow(NavigationSections.Section.STRATEGY));
try (var root = builder.resolve(catalogueRevision);
     var selected = root.forRequest(request,
         NavigationSections.builder().strategy("host.request").build(), requestLimits)) {
    // usingProfile(selected) utilise la stratégie effective et le registre du contexte.
}
~~~

builder est le builder composé existant, avec settings, corps/mouvements,
exécution et limites fournis par l'hôte ; ce fragment ne les remplace pas.
NavigationContext détient SearchRegistry ; aucun profil ne détient des stubs.
ProfileRouting.search garde son rôle de couche profil ; il ne doit pas fournir
une deuxième stratégie en même temps que configuration.strategyKey.

C++ résout commune < profil < requête via AssembleWithSearchKeys et
ResolveSectionsWithSearchKey. Les snapshots Configuration.strategy restent des
String exacts et leurs Origins restent natifs. Une requête externe STRATEGY
non autorisée est refusée avant lecture de sa clé, même vide, mal formée ou
supérieure au cap ; les contrôles wire doivent néanmoins tenir dans leur quota.
La clé statique ne remplace ni les paramètres ni le solveur de réparation.
Le profil déjà dérivé n'accepte pas de nouvelle dérivation de requête.
Une clé inconnue à l'ouverture/avance est Unsupported, sans fallback.

La conversion réutilise SearchWire.Payload et le writer borné existant : pour
K unités UTF-16, O(K) scan/encodage et O(UTF-8(K)) bytes temporaires, sans tableau
intermédiaire ; contrôles de présence O(1). Le refus sans droit ne parcourt pas
la chaîne. Les caps de clé, résolution native, wire et rapport sont distincts ;
les rapports possèdent leurs valeurs après destruction des handles.
Le régime d'allocation/VM/hôte n'est pas un quota de RSS total.

[Choix et trois sources indépendantes](architecture.md#java-search-layers),
[qualification ciblée](build.md#java-search-layers).
Le registre incrémental personnalisé, le catalogue autonome et les autres
écarts de bindings/DSL restent ouverts.

<a id="incremental-query-transport"></a>
## Service C de sessions incrémentales — T172 P40a

Le transport ABI 11 ajoute RgnIncrementalQuery, RgnRevisableGraph et
RgnSearchChanges sans modifier les records antérieurs. rgnIncrementalOpen
sélectionne LPA*, D* Lite ou D* depuis IncrementalSearchRegistry. Le graphe
fournit présence, arcs entrants/sortants orientés à l'origine, estimate et
metadata de révision/complétude. Un entrant est un arc dirigé, pas un modèle
physique inversé. Les IDs sémantiques restent stables, zéro compris.

Le flux est Open -> Read/Advance -> CopyPath, puis Update, Reanchor ou Refresh
sous un grant d'épisode explicite. Cancel/Destroy sont explicites ; aucun appel
ne publie une autorité de mouvement. Une clé absente est Unsupported sans
fallback. Le rapport reprend les phases, épisodes, révisions, compteurs et
quotas natifs ; grantWork distingue les crédits de préparation C du seul
travail du solveur. Les étapes ne constituent pas une limite de temps mural.

rgnSearchChangesCreate convertit les IDs dans une entrée bornée puis appelle
SearchChangeSetBuilder. Le batch immuable et trié/dédupliqué se partage dans
plusieurs sessions, même après destruction du handle C initial. Le nombre
original, les bytes de conversion et les bytes du builder ont des caps séparés.
Inspect ne fait pas progresser la recherche. Fournir tous les changements
incidents, y compris les deux extrémités des arcs supprimés, reste la garantie
du publisher ; aucune détection d'omissions ou correspondance ordinale implicite.

Read ne fait qu'une observation. Une mutation Busy/InvalidUpdate/RequiresRestart
ou Refused n'adopte pas un nouveau grant. Le preflight refusé garde les anciennes
données sans garantir leur validité physique dans un autre monde. Accepted
adopte nouveau graphe/grant ; une défaillance ultérieure est terminale pour cet
épisode. Reanchor reste refusé pour LPA* ; D* Lite et D* suivent leurs vrais
implémentations et capacités, sans alias entre algorithmes. Une nouvelle révision
de graphe incompatible nécessite toujours un redémarrage explicite.

Les callbacks empruntent les mêmes tokens rgnSearchRemaining/Consume/
ScratchAllocate ; seul rgnSearchArcEmit peut émettre vers leur sink d'arcs.
Refus de work/scratch/emit ignorés restent effectifs ; les exceptions sont
contenues. Les tokens expirent au retour et les handles sont confinés au thread
propriétaire, sans réentrée. Userdata/callbacks vivent tant que leurs snapshots
sont retenus par une session ; les descripteurs eux-mêmes sont copiés.

CopyPath stage les P pas sous maximumOutputBytes avant toute écriture : O(P)
conversion et stockage temporaires, hors calcul de copie natif/callbacks et coût
d'allocateur. Un buffer trop petit ne consomme pas de copie ; stale/work/bytes
refusent la publication atomiquement. N IDs d'entrée coûtent O(N) conversion
bornée ; le builder natif ajoute O(N log N + N) travail et ses quotas propres.
Les proxies de graphe/contrôles sont O(1), sans copie du graphe par tranche.
La mémoire VM/hôte/allocateur et les blocs de partage ne sont pas du RSS plafonné.

Cette surface C ne qualifie ni de nouvelles factories, ni les bindings Java
incrémentaux personnalisés, ni les parcours physiques de ces extensions.
[Décisions/alternatives et trois sources](architecture.md#incremental-query-transport),
[qualification](build.md#incremental-query-transport).

<a id="incremental-registry-transport"></a>
## Registre incrémental et factories C — T172 P40b.1

RgnIncrementalRegistry possède le même IncrementalSearchRegistry C++ :
Create/Add/Inspect/Destroy, puis rgnIncrementalOpenWithRegistry. Les anciens
records/entrées ABI 11 restent inchangés. Une inscription ne remplace jamais
un mode intégré ni une clé déjà existante ; clés et travail de setup sont
bornés, et le registre reste retenu tant qu'une session l'utilise.

RgnIncrementalAlgorithmDefinition fournit create/advance/mutate/copy/cancel/
destroy ; les rapports lus sont des snapshots natifs cached. mutate distingue
update/reanchor/refresh et les capacités de start mobile/refresh. L'extension
fournit la forme du résultat et ses compteurs propres via
RgnIncrementalAlgorithmSnapshot ; elle ne fournit pas un pointeur de graphe
ou de budget brut. Les limites et ancres viennent du constructeur canonique.

Les vues rgnIncrementalGraphPresence/Estimate/Arcs et ChangedState empruntent
un callback. Les arcs entrants conservent from/target d'origine ; le consumer
a son token de work/scratch synchrone. Les allocations de workspace passent
par rgnSearchWorkspaceAllocate ; aucun algorithme n'est copié dans le binding.
Callbacks/userdata vivent jusqu'au retirement de toutes les sessions retenues.

DelegateCreate/Read/Advance/Mutate/Copy/Cancel/Release composent plusieurs
solveurs intégrés ou factories du même registre, avec mêmes graphe/request/
grant et quota PMR parent. États/file se partitionnent et les créations,
profondeur et clés ont leurs caps. RemainingSteps rend la tranche disponible ;
la somme des tranches demandées aux enfants et des pas propres déclarés doit
tenir dans celle du parent. Les pas sales, ancres et réinsertions ne sont pas
inférés seulement des expansions. Pas de nouveau budget ou retry par enfant.

Sur mutation, les survivants portent tous le nouvel épisode avant que
l'ancien grant puisse disparaître. Un refus Ready+Refused conserve l'état
opaque selon la garantie du fournisseur ; un enfant déjà adopté/détruit ou
une exception après entrée rend un rollback non démontré. Le pont adopte alors
un épisode terminal en échec. Accepted ne signifie donc pas Found : lire
current.search.status avant de préparer ou admettre un mouvement.
Les erreurs n'autorisent jamais une nouvelle physique, publication partielle
ou renouvellement de l'exécution. Les IDs des enfants sont opaques et locaux
au propriétaire ; les tokens expirent au retour et les réentrées sont refusées.

Release retire immédiatement un enfant devenu inutile, sans rembourser ses
créations. Une factory peut explicitement remplacer LPA* par D* Lite sous le
grant candidat, puis employer le vrai reanchor de ce backend. Copy ne peut
créer/avancer/muter/retirer un enfant ; staging et validation de forme/ancres/
coûts précèdent l'écriture du chemin. Une extension reste responsable de sa
validité algorithmique ; les consommateurs physiques doivent garder leurs
validations natives habituelles.

Pour Q enfants : lookup/libération O(Q), comptes/report O(1) grâce aux caches,
mémoire de contrôles O(Q). Leurs calculs, destructeurs, callbacks et allocateur
sont des coûts séparés. Pour P pas, copie/staging O(P) sous caps explicites.
Pour K bytes de clé et N inscriptions, lookup moyen O(K), pire O(N*K) ; clés
et travail sont chargés, stockage utilisateur/VM/stack et coût d'allocateur
restent distincts. Ces bornes ne promettent ni temps mural ni RSS total.

Ce lot qualifie le service C direct : capture, clés de réparation des profils,
stubs/façade Java et parcours physiques personnalisés restent à raccorder.
[Choix/alternatives et trois sources](architecture.md#incremental-registry-transport),
[qualification ciblée](build.md#incremental-registry-transport).

<a id="captured-incremental-registry"></a>
## Registres sélectionnés dans les contextes C — T172 P40b.2, capture

GroundWithRegistries, VolumeWithRegistries et CompositionWithRegistries
reçoivent RgnNavigationRegistries. Le descripteur emprunté doit être présent ;
search/repair nuls signifient explicitement intégré. Un handle présent doit
être vivant sur son thread. Le contexte retient les deux registres natifs
canoniques via le builder existant. Destroy du registre reste AuthorityUnresolved
tant que ce contexte ou ses descendants le retiennent. Userdata/callbacks hôtes
restent vivants jusqu'à leur retirement ; aucune ownership C++ de l'hôte n'est
inventée. Les anciens créateurs et records gardent leur ABI et leur comportement.

Le profil composé peut déjà désigner une factory incrémentale par sa clé ouverte
RgnNavigationRepairSelection. La session utilise alors cette factory sur la vraie
source révisable et ses grants. Les vues/copies déléguées conservent le même graphe,
les quotas PMR et la publication existante. Le code de test ne fait que transporter
un ID enfant vers les vrais LPA*/D* Lite/D*, sans calcul de recherche recopié.
Le registre statique choisi reste utilisable simultanément dans la même capture.

La sélection ajoute O(1) temps/propriétaires partagés, sans copie du graphe,
provider ou registre par agent ; les coûts de géométrie et de capture préexistants
restent séparés. Les tailles standard/refcounts, userdata/VM et callbacks ne
constituent pas un RSS plafonné. Les sessions C possèdent actuellement un nouveau
grant candidat explicite par mutation ; ces parcours ne qualifient pas un appelant
C++ réutilisant une adresse de WorkBudget entre épisodes. Les clés de réparation
commune/profil/requête et la nouvelle surface Java restent ouvertes.
[Décision et sources](architecture.md#captured-incremental-registry).

<a id="native-repair-layers"></a>
## Choix de réparation commun/profil/requête — C++ T172 P40b.2b.1

NavigationProfileBuilder expose commonRepair et repair, également disponibles
dans routing(). Une déclaration possède clé, ressources et révision. Le profil
surcharge le commun ; l'override de NavigationProfile::request surcharge ce choix
pour une demande. L'absence hérite et les zéros gardent leur sens littéral.
Le builder valide aussi le commun surchargé. La recherche statique reste distincte.
Le choix ne donne aucun droit supplémentaire : la dérivation utilise toujours le
NavigationConfigurationBuilder existant et ses permissions strategy/incremental.

~~~cpp
builder.routing()
    .commonRepair(commonKey, commonResources, commonRepairRevision)
    .repair(profileKey, profileResources, profileRepairRevision)
    .end();
~~~

Le snapshot repair garde ses origines techniques historiques. La nouvelle
NavigationProfile::repairProvenance décrit séparément le choix externe : origin
common/profile/request et révision de sa déclaration. Une demande héritée garde
l'ancienne provenance du choix tout en publiant une nouvelle révision effective
repair ; un override explicite prend l'origine request et sa révision repair.
Un profil agrégé manuellement sans provenance reste inconnu sur ce point ; la
requête héritée n'en invente pas. Le profil publié ne retient ni builder ni grant.

Les deux clés de setup passent par le même compteur agrégé et le PMR de composition
que search/smoothing, y compris le commun surchargé. Copies/adaptation sont O(K)
pour K caractères fournis ; la prévalidation du commun est scalaire et réserve
Kc crédits. Le nouveau payload de provenance est O(1), sans autre clé ou propriétaire.
Les tables, configurations, contrôles, capacités standard et upstreams gardent
leurs coûts et durées existants ; cela ne borne pas le RSS de l'hôte.

Ce contrat natif ne transporte pas encore les deux nouvelles couches en C/Java.
[Décision, alternatives et trois sources](architecture.md#native-repair-layers).

<a id="repair-layer-transport"></a>
## Choix de réparation par couche C — T172 P40b.2b.2

AssembleWithRepairLayers reçoit séparément les clés statiques existantes et
RgnNavigationRepairLayers. Ce dernier donne common/profile, chacun avec clé,
ressources et révision, plus un maximumKeyBytes agrégé. Les deux déclarations
sont transmises au builder natif ; le transport ne choisit pas le gagnant.
Le commun peut coexister avec options.repair/composition.repair historiques ;
deux déclarations de profil concurrentes sont invalides. Les anciens appels
forwardent null vers le même helper ; aucun ancien layout ABI 11 ne change.

ResolveSectionsWithStrategies prend la clé statique et un
RgnNavigationRepairOverride distinct. L'override remplace le bloc entier clé/
scratch/changedStates, sous le bit externe Incremental ; STRATEGY seul ne le
permet pas. NavigationRequest fournit l'unique repairRevision. Le bloc legacy
incremental concurrent est invalide. Les bits, la présence d'une réparation
parent et les révisions sont vérifiés avant lecture de la nouvelle clé.
L'absence hérite et aucun de ces choix ne renouvelle une autorité de mouvement.

InspectRepairChoice renvoie NavigationProfile::repairProvenance : origine externe
et révision de la déclaration choisie, distinctes des origines techniques du
snapshot repair. Une absence est Unsupported avec output vidé. Les clés/DTO sont
empruntés seulement jusqu'au retour de la résolution ; les profils publiés
possèdent leurs données et conservent les mêmes grants externes.

Pour K nouveaux caractères et deux rôles, la conversion est O(K) en travail et
copies standard, sous le cap wire agrégé ; la composition capture ensuite ses
propres clés sous le PMR existant. Les compteurs PMR n'incluent pas ces chaînes
standard de conversion, contrôles/refcounts ni mémoire hôte/VM. Le cap de
résolution de composition reste explicite ; le chemin sans composition reçoit
le cap public des réparations, sans déduire une limite de caractères non admis.
L'inspection est O(1), sans copie de clé ou propriétaire supplémentaire.

Ces entrées C ne qualifient pas encore les nouveaux stubs FFM ou leur façade
Java incrémentale. [Décision et trois sources](architecture.md#repair-layer-transport).

<a id="incremental-search-ffm"></a>
## Protocole incrémental FFM généré — T172 P40c.1

Les déclarations Java internes proviennent du header ABI 11 : graphe révisable,
batch immutable partagé, session incrémentale, factory complète et délégation
vers les solveurs natifs. Les ID zéro et bits uint64 des actions sont conservés.
Les callbacks de graphes/factories restent vivants jusqu'au retirement natif,
contiennent les exceptions Java et ne partagent aucun calcul de recherche Java.
Le registre refuse sa fermeture tant qu'une session le retient.

Les tranches utilisent le grant cumulatif original ; update/reanchor/refresh
reçoivent explicitement un nouveau grant d'épisode. Le statut de l'opération
reste distinct de la disposition de mutation : LPA* refuse le moving-start par
Unsupported/RequiresRestart ; D* Lite/D* l'acceptent. Un enfant qui adopte une
mutation avant un refus contradictoire de son parent conduit à un épisode
accepté en échec terminal, sans retry caché ni retour à une publication périmée.

Les vues de graphe/consumer/algorithme expirent au retour de callback. Les copies
sur capacité insuffisante, staging insuffisant, chemin invalide ou tentative de
mutation depuis copy ne publient aucun octet partiel. Les erreurs de retirement
sont contenues et comptées sans répéter la destruction.

Ceci qualifie le protocole généré, pas une nouvelle façade publique Java ou une
nouvelle intégration physique capture/profil. Les appels Invalid aux nouveaux
records de capture/couches vérifient leurs symboles/descripteurs et sorties,
sans preuve de navigation. [Décision et sources](architecture.md#incremental-search-ffm),
[qualification](build.md#incremental-search-ffm).

<a id="public-incremental-query"></a>
## Graphe/batch/session Java publics — T172 P40c.2

RevisableSearchGraph fournit présence d'ID, estimation entre deux IDs et arcs
entrants/sortants dans leur orientation dirigée d'origine. Révision et exhaustion
sont des métadonnées constantes nonthrowing ; les callbacks utilisent le contexte
travail/scratch commun. READY exige une énumération complète. Le host reste
responsable de l'admissibilité/consistance des bornes et du signalement de tous
les états incidents modifiés ; aucun détecteur d'omissions ou mapping de remesh
n'est inventé. Les IDs/actions gardent leurs bits uint64, dont zéro.

SearchChanges.create reçoit from/to, un tableau d'IDs et cinq limites publiques.
Le tableau n'est pas retenu. Le native trie/déduplique et publie un batch immutable
partagé, ou aucun handle sur refus. Un refus réentrant avant le builder indique
NOT_STARTED, sans inventer une phase de succès ou de panne native. inspect/close sont confinés ; un borrow
interdit close depuis un callback d'update. Après retour, close du batch ne
retire pas les données déjà consommées/partagées par les sessions natives.

IncrementalQuery.open sélectionne le registre intégré ; une clé absente refuse
sans fallback. read/advance/cancel/copyPath et update/reanchor/refresh appellent
les véritables services C. Les mutations prennent un request revision et un
grant explicites. Status d'opération, Disposition, problem et snapshot courant
restent distincts. Un refus préflight garde les anciennes données/grant ; il
ne prouve pas leur validité dans le nouveau monde physique. Une adoption
invalide l'ancienne publication, même si l'épisode finit ensuite en WorkLimit.
LPA* refuse un moving-start ; D* Lite/D* l'acceptent selon leur contrat natif.

Report distingue révision composite du request et révision de graphe, counters
d'épisode, totalWork, pending, scratch peak et grantWork. Les coûts/path prefixes
restent les résumés arrondis du native ; aucun recalcul en Java. copyPath rend
une liste possédée immuable complète, ou vide sur refus. Le cap de pas est
vérifié avant copie et ne dépense aucun crédit natif ; le staging natif garde
son cap distinct. Les caps logiques excluent VM/heap/RSS et temps de callbacks.

La session retient le graphe courant et ses stubs, les remplace seulement après
adoption, conserve la première cause Java après close, et n'autorise aucun retry
après entrée native incertaine. Tous les owners sont confinés, nonréentrants et
sans IO implicite. Cette façade directe ne fournit pas encore la factory custom,
la capture ou le choix par couche Java, ni une nouvelle admission de mouvement.
[Décision/sources](architecture.md#public-incremental-query),
[qualification](build.md#public-incremental-query).

<a id="incremental-consumer-workspace"></a>
## Ressource persistante dans le consumer d'arcs incrémental

Le SourceScope emprunté d'un RgnSearchArcConsumer reçoit le workspace de la
factory incrémentale parente, comme dans le service statique. Les allocations
rgnSearchWorkspaceAllocate utilisent donc le même quota et restent vivantes
jusqu'au retirement parent ; scratch et token expirent au retour du consumer.
La transmission du pointeur est O(1), sans création de ressource indépendante.
Elle n'autorise aucune délégation/progression récursive depuis ce consumer.
Un refus d'allocation ignoré reste propagé du scope consommateur au parent.
[Choix/sources](architecture.md#incremental-consumer-workspace),
[qualification ciblée](build.md#incremental-consumer-workspace).

<a id="incremental-cancel-publication"></a>
## Annulation des résultats incrémentaux personnalisés

Cancel invalide aussi une publication Found/NoPath de CallbackSession. Son
callback hôte est appelé une seule fois pour un épisode sain ; chemin et coût
sont retirés, sans nouveau grant. Un échec de callback produit un état terminal
CallbackFailure. La copie reste Absent et refresh ne peut renouveler un épisode
annulé/échoué. L'acknowledgement C de cancel est Ready si l'appel est entré ;
l'erreur éventuelle reste dans le snapshot de session. Statut d'opération et
phase de recherche ne sont donc pas interchangeables.
[Décision/sources](architecture.md#incremental-cancel-publication),
[qualification](build.md#incremental-cancel-publication).

<a id="public-incremental-registry"></a>
## Registre/factories incrémentales Java publics — T172 P40c.3

IncrementalRegistry.create reçoit les Limits et DelegationLimits existants, tous
explicites. add reçoit clé, Capabilities et factory complète ; les clés restent
extensibles, les capacités sont des booléens fermés. Les callbacks State
report/advance/mutate/copy/cancel/close sont confinés et nonréentrants. Le host
retourne un état distinct par session. Ses snapshots fournissent requête,
phase/path/coût, états/queued/stale cumulés et compteurs propres steps/expansions/
pending ; ces trois derniers excluent les enfants. Les autres compteurs sont
natifs. Les garanties de recherche/heuristique d'une factory restent sa charge,
sans certification d'optimalité par le transport.

Context fournit présence, borne entre deux IDs, arcs orientés, changedState,
remainingSteps et workspace/scratch/travail existants. Les consumers reçoivent
seulement un Workspace emprunté, pas un contexte de recherche récursive. Leur
parent est suspendu. Les accès expirés, étrangers ou d'un autre parent refusent ;
une tentative ignorée reste latched. Les leases workspace vivent jusqu'au
retirement de l'état, même quand un consumer les alloue.

Delegate conserve un ID natif emprunté et un dernier rapport possédé. read,
advance, mutate, copy, cancel et release exigent un contexte actif du même parent.
La mutation utilise le candidat et le grant de ce callback ; aucune requête
indépendante. Le cap d'enfants compte les créations, pas seulement les vivants ;
release n'achète aucun nouveau quota. Copy met en scène tout le chemin avant
émission au sink et reste occupé jusqu'à sa fin, sans admission physique.

LPA*/D* Lite/D* réels restent sélectionnés derrière ces factories. Une déclaration
sans moving-start/refresh refuse avant leur appel même si son enfant sait le
faire. Une mutation enfant adoptée suivie d'un refus parent devient un échec
terminal adopté ; aucun rollback ou retry Java n'est inventé. Cancel retire
aussi une publication Found/NoPath, sans regrant, et son callback n'est pas répété.

Les sources et stubs du registre sont retenus par le même NativeIncrementalQuery.
Close du registre retenu refuse sans invalider les callbacks. La première erreur
par session reste consultable après close ; le registre expose séparément les
échecs de retirement Java/natifs. La copie publique rend un chemin complet
immuable ou une liste vide après refus, y compris sur résultat custom malformé.

Cette surface directe ne qualifie pas encore la capture dans NavigationContext,
les clés common/profile/request Java ni leurs commandes/reçus physiques. Aucun
nouveau mouvement hôte ou solveur Java n'est livré.
[Décision/sources](architecture.md#public-incremental-registry),
[qualification](build.md#public-incremental-registry).

<a id="captured-java-incremental-registry"></a>
## Registres de navigation capturés C/Java — T172 P40c.4

Les nouveaux overloads NavigationContext.ground/volume prennent search et repair
après les limites ; composition prend les mêmes rôles après ses limites. Chaque
null signifie registre intégré pour ce seul rôle. Les anciens overloads avec
SearchRegistry seul conservent leur précondition nonnull. La capture passe par
le même record C généré et conserve les deux objets Java jusqu'au retirement
natif du setup et de ses descendants. Les profils ne retiennent que leurs choix.

Chaque open possède son diagnostic de recherche, partagé entre ses deux rôles,
indépendant du setup et des autres plans. Les callbacks tardifs, y compris mutate
et close de l'état, utilisent les mêmes emprunts de racines que create/advance.
Un refus du second emprunt libère le premier et ne remplace pas le diagnostic de
l'opération qui occupait déjà le second. Un close de registre retenu refuse en
gardant arenas/stubs ; un close de contexte/request avec descendants garde les
mêmes refus natifs. Aucune fermeture réussie avec descendants n'est annoncée.

La préparation statique emploie sa factory SearchRegistry ; la session réparable
emploie la clé ProfileRouting.repair et son IncrementalRegistry. Les solveurs
LPA*/D* Lite/D* restent natifs, comme les commandes/reçus et l'autorité de mouvement.
Une réparation sous reçu inconnu ne remplace pas cette autorité ; le reçu, puis
l'arrêt observé de la même autorité, règlent sa libération. Une collision du
monde courant ne publie ni trajectoire exécutable admise ni commande, même avec
snapshot de planning libre. L'absence d'owner d'exécution peut se signaler par
ExecutionException INVALID, pas uniquement un Optional vide.

Les IDs copiés sont qualifiés par leur révision. canonicalRange reste optionnel,
notamment en Ground : aucun ordinal dense n'est inventé. Les fixtures Ground et
Volume renouvellent un snapshot aux règles physiques identiques et notifient
conservativement les IDs du chemin ; le mixte exerce un vrai changement de route.
Ces preuves ne qualifient pas un remesh Ground sans mapping, une nouvelle
coordination multi-agent, les couches common/request Java ou une borne heap/RSS.
[Décision/sources](architecture.md#captured-java-incremental-registry),
[qualification](build.md#captured-java-incremental-registry).


<a id="java-repair-layers"></a>
## Choix incrémentaux Java commun/profil/requête — T172 P40c.5

NavigationProfile.Builder.commonRepair accepte RepairSettings (builtin) ou
RepairSelection (clé extensible). repair(RepairSelection) ajoute la forme profil ;
les choix existants repair(RepairSettings) et routing().repair restent utilisables.
Déclarer deux représentations concurrentes du profil est invalide. Le natif
valide les deux couches, puis sélectionne profil > commun. Chaque sélection
remplace sa clé, ses deux ressources et sa révision comme un bloc.

Pour une requête :
~~~java
var sections = NavigationSections.builder()
    .repair(new NavigationSections.Repair(repairKey, scratchBytes, changedStates))
    .build();
var derived = root.forRequest(requestWithRepairRevision, sections, requestLimits);
var provenance = derived.repairChoice();
~~~
Les clés statiques restent dans strategy(String), sous permission STRATEGY ;
repair exige INCREMENTAL. Les ressources nulles au sens numérique (zéro) restent
explicites ; absence d'un bloc hérite. Un override n'ajoute pas de réparation à
une racine statique et ne renouvelle ni grant ni autorité. common/configuration
refusent ce bloc de requête sans révision ; utiliser les déclarations de builder.

RepairChoice contient uniquement NavigationRequest.Origin et Revision, copiées
par InspectRepairChoice. Elle peut être absente. Les origines internes des sections
du snapshot repair restent indépendantes, sans être réinterprétées comme choix
externe. La valeur copiée survit aux owners ; une requête dérivée possède sa propre
configuration mais ne peut pas devenir base d'une seconde dérivation.

Les factories sélectionnées passent par le registre incrémental capturé et les
solveurs natifs. Le parcours physique qualifié couvre trois couches sur Ground,
Volume et mixte : commandes/reçus/arrivée, puis réparation sous autorité engagée.
Les hypothèses d'IDs stables et de snapshot conservateur Ground/Volume du lot
précédent restent les mêmes ; le mixte change réellement de route. Ni remesh
sans mapping, ni coordination générale, ni performance produit globale déduite.
[Décisions/sources](architecture.md#java-repair-layers),
[preuves ciblées](build.md#java-repair-layers).

<a id="java-incremental-parity-audit"></a>
## Audit de clôture P40c — parité incrémentale Java

Audit du code courant le 11 novembre, après les sous-lots P40c.1 à P40c.5.
Il compare les entrées incrémentales de navigation.h aux façades publiques et à
leurs propriétaires ; les qualifications précédentes ne sont pas rejouées en
campagne globale. Le dernier lot ajoute ses régressions directes seulement.

| Obligation P40c | Propriétaire / preuve archivée |
| --- | --- |
| ABI et stubs générés | RgnNative, records FFM ; [génération](build.md#incremental-search-ffm) |
| Graphes révisables, batches partagés | RevisableSearchGraph, SearchChanges, NativeSearchChanges create/inspect/destroy ; [sessions](build.md#public-incremental-query) |
| Open/read/advance/update/reanchor/refresh/cancel/copy/close | IncrementalQuery, NativeIncrementalQuery ; [contrats directs](build.md#public-incremental-query) |
| Factories, workspace, capacités, délégation et diagnostics | IncrementalAlgorithm/Registry, NativeIncrementalRegistry ; [registre](build.md#public-incremental-registry) |
| Capture des deux registres et parcours physiques | NavigationContext, NavigationRegistryBindings ; [capture](build.md#captured-java-incremental-registry) |
| Couches, permissions, ressources, provenance externe | NavigationProfile, NavigationSections, RepairLayerWire ; [couches](build.md#java-repair-layers) |

Les six obligations de cette action ont leurs raccords et preuves ciblées.
P40c est clôturable dans ce périmètre ; cela ne clôt ni T172, ni le grand DSL,
ni les cinq obligations globales restantes. Le registre de smoothing C++ n'a
notamment pas de miroir de registre extensible C/Java : le callback HOST existant
et les clés de sous-chaîne ne constituent pas à eux seuls cette parité.


<a id="smoothing-registry-transport"></a>
## Registre de passes C — T172 P41a

RgnSmoothingRegistry contient le SmoothingRegistry natif. Ses appels publics
create/add/inspect/destroy sont owner-thread ; les clés et records callback/user
sont copiés. Les objets derrière user restent hôtes et vivent jusqu'au destroy
réussi. Les quatre builtins natifs sont disponibles dès création ; add refuse
leurs remplacements et les doublons, sans compteur d'enregistrement fantôme.

Les profils sélectionnent déjà des clés extensibles et des doublons ordonnés.
PlanSmoothWithRegistry et SessionSmoothWithRegistry prennent ce registre pendant
smooth seulement ; ils ne le copient ni ne le conservent après l'appel. Un smooth
réussi peut donc être suivi du destroy, puis de l'admission/exécution de sa séquence.
Le terminal session garde son contrôle d'épisode ; l'autorité engagée et la
physique restent régies par les propriétaires existants. Les anciennes entrées
sans registre et HOST utilisent le même calcul et gardent leurs signatures.

Input expose maximumStrategies, maximumKeyBytes, maximumBytes et work ; Report
expose strategies, keyBytes, logicalBytes et work. maximumBytes borne uniquement
le compteur logique décrit dans le header/les décisions, pas le heap/RSS ou PMR
réel. Le grant de setup est cumulatif. Le smooth reçoit son grant explicite,
partagé entre toutes les passes et leurs opérations : aucune croissance cachée.

Le token existant permet inspect/phase/keep/shortcut/reshape contraint. Un essai
est préparé et validé par le service natif ; son refus garde le curseur et l'entrée.
Le callback déclare le travail externe seulement, sous le restant de WorkContext.
Après retour, ses vues ne sont plus valides. Un échec de callback ou de work ne
publie aucune nouvelle révision ; une nouvelle tentative reste explicite.

P41a qualifie cette surface C sur des plans/sessions Volume et ses régressions
natives. Il ne fournit pas encore le registre Java, la génération FFM ou une
nouvelle qualification multi-agent. SmoothingPassInfo ne donne pas tous les
paramètres SmoothingSettings : ce point reste à auditer pour la parité des passes.
[Décisions/sources](architecture.md#smoothing-registry-transport),
[preuves et limites](build.md#smoothing-registry-transport).


<a id="java-smoothing-registry"></a>
## Registre de smoothing Java et réglages des passes — T172 P41b

SmoothingRegistry.create(Limits) crée le registre natif ; add(key, Strategy)
enregistre plusieurs passes distinctes. Les quatre passes intégrées restent dans
le catalogue C++ et ne peuvent pas être remplacées. Le profil choisit ses clés
via smoothing(parameters).then(key/strategy).end(), avec ordre/doublons conservés.
Le registre est fourni à plan.smoothWithRegistry(input, registry), ou à
session.smoothWithRegistry(episode, input, registry). Il est emprunté pour cet
appel seulement. Les overloads sans registre et HOST continuent de fonctionner.

Limits borne nombre de nouvelles stratégies, octets de clés, bytes logiques,
crédits de setup cumulatifs et wire par opération. logicalBytes n'est pas une
mesure PMR/heap/RSS ; ses exclusions restent celles de P41a. Chaque stub accepté
reste vivant jusqu'au destroy natif réussi. Une tentative refusée ne ferme pas
les stubs publiés. Les erreurs hôtes sont rattachées au plan en cours, sans cause
globale qui passerait d'un plan à un autre.

SmoothingPass.configuration(InspectionLimits) retourne un snapshot possédé de
PlanSmoothing.Configuration et les compteurs de copie. Il contient les clés,
maxima Attempts/Span/Models/FixedJunctions/Scratch/Output/Passes et les options
gradient/natural. Ce sont les valeurs natives observées, sans quota de conversion
inventé. InspectionLimits donne ses propres caps de passes/clés/wire. Refus =>
Optional vide ; le token expire au retour du callback. Les valeurs copiées
survivent à ce retour et à la fermeture du registre.

Le même gestionnaire fournit inspect/phase/keep/shortcut/reshape contraint pour
HOST et registres. L'hôte déclare son travail externe ; les opérations de pass
consomment déjà leur part du grant commun. Les essais gardent les permissions de
modèles/jonctions et la physique native. Une erreur ou un budget épuisé ne publie
aucune nouvelle séquence. Le registre peut être fermé avant l'admission/exécution
de la séquence publiée, y compris pour une session réparable.

### Audit du périmètre P41

| Obligation | Raccord et preuve |
| --- | --- |
| Plusieurs fonctions nommées, builtins, doublons | SmoothingRegistry C++, table C possédée, ProfileSmoothing ; tests composition C/Java |
| Durée de vie et quotas de setup | create/add/inspect/destroy C, NativeSmoothingRegistry et arenas ; resources/ownership |
| Paramètres natifs et choix complets | SmoothingPassSettings/Key, codec commun, Configuration ; copies exactes et un de moins |
| Capacités de passe partagées | Token unique, SmoothingPassHandle, callbacks HOST et enregistrés ; anciens contrats Volume/natural |
| Plans/sessions et physique | smoothWithRegistry vers NativePlan, trois domaines ; commandes/reçus/arrivée après close du registre |
| FFM et sources de vérité | Un RgnNative généré par OS, aucun algorithme Java, un record de configuration |

P41 est qualifié dans ce périmètre de registre et de capacités de passe. Il ne
qualifie ni toute la surface C++ du moteur, ni le catalogue autonome de mouvements
Java, ni T172 ou les cinq obligations globales. Les callbacks Java reçoivent les
valeurs physiques transportées, pas un pointeur C++ de modèle ou un allocateur
C++ manipulable par Java ; toute proposition garde la validation native.
[Décisions/sources](architecture.md#java-smoothing-registry),
[preuves et limites](build.md#java-smoothing-registry).


<a id="movement-catalogue-transport"></a>
## Catalogue C partagé et consommation par profils — T172 P42a

RgnMovementCatalogue possède le MovementCatalogue C++ : create/share/inspect,
entry/find et destroy. Create versionne une base avec ajouts/remplacements
atomiques ; les doublons, clés inconnues et collisions de révisions sont refusés
par le service natif. Les clés et durées sont possédées après construction.
Share partage le répertoire en O(1), une version partage ses entrées inchangées,
et la fermeture du handle de base ne les invalide pas.

Chaque définition est soit la description physique native, soit un modèle hôte
immuable. La description expose limites, coût/priorité, metric/contact/endpoints,
accélération de contrôle facultative, poseFromWorld et transfert sous gravité.
Le programme déclaratif natif courant reste un segment cubique sous gravité
uniforme ; ce transport n'annonce pas un interprète arbitraire de phases. Les
extensions passent par les vrais modèles hôtes existants. Leur génération peut
proposer plusieurs durées pour une même définition, sans nom réservé.

AssembleWithCatalogue consomme ce propriétaire, la sélection explicite et les
surcharges de setup, dans l'assemblage de profils existant. La sélection vide
active zéro mouvement. Ajouter une entrée disponible ne modifie aucun profil
déjà publié. Les remplacements de définition au setup restent distincts des
permissions objectif/génération des requêtes. Les profils retiennent les seules
entrées sélectionnées et survivent à la fermeture du catalogue. Un modèle non
sélectionné peut être libéré quand son catalogue disparaît.

InspectMovements retourne le RgnMovementConfigurationReport du profil racine,
avec compteurs/provenances exacts. Les caps de construction du catalogue et
de résolution du profil restent distincts ; maximumSelectedDurations est fourni
explicitement, même pour une entrée multi-durée. Les vues entry/find empruntent
le handle, sauf le pointeur transfer qui vise le record de sortie lui-même.
Confinement de thread et refus de réentrée restent ceux du transport.

Les cinq catégories dédiées qualifient versions, contrats, quotas, détention et
publication ; le corpus mixte qualifie aussi les parcours statiques/réparables
avec catalogue fermé après setup. Ces tests ne qualifient pas de nouveaux
modèles hôtes exécutables ou toute la physique de transfert. FFM et façade Java
du catalogue restent P42b ; les anciennes listes Java ne constituent pas encore
la parité du catalogue autonome. T172 et le backlog global restent ouverts.
[Décisions/sources](architecture.md#movement-catalogue-transport),
[preuves ciblées](build.md#movement-catalogue-transport).


<a id="movement-catalogue-ffm"></a>
## Catalogue natif dans les stubs Java générés — T172 P42b1

RgnNative expose les huit fonctions C du catalogue et de l'assemblage/inspection
des profils. Les neuf layouts générés conservent les pointeurs et les types C,
y compris la clé passée par valeur, les générations multi-durée et les
surcharges typées. La génération ne transforme pas le catalogue en liste Java.

Le banc FFM construit un catalogue depuis une arena temporaire puis inspecte
ses valeurs après fermeture de celle-ci. Il dérive et partage le catalogue,
contrôle l'identité des payloads hérités, les refus atomiques, les bornes natives
exactes puis insuffisantes et le mauvais thread. Un profil consomme le même
catalogue avec surcharge objectif, conserve sa sélection après fermeture du
catalogue et est inspecté directement. Les appels sont réels, sans imitation
Java de la résolution native.

Ce raccord qualifie le protocole généré, pas encore une façade publique
MovementCatalogue, catalogue.select(...), les lifetimes complets des callbacks
Java ou un nouveau trajet physique. Ces travaux restent P42b2 ; le grand DSL,
T172 et le compteur global 17/22 restent ouverts.
[Décisions/sources](architecture.md#movement-catalogue-ffm),
[preuves et limites](build.md#movement-catalogue-ffm).


<a id="java-movement-catalogue"></a>
## Catalogue partagé dans la chaîne Java — T172 P42b2

MovementCatalogue.create(revision, entries, limits) construit le catalogue C++.
Chaque Entry contient une clé hôte, Declared(revision, description) ou
Hosted(revision, model), puis Generation(distance, durations). derive ajoute ou
remplace atomiquement des entrées sous une nouvelle version ; share conserve
le répertoire natif en O(1), avec un nouveau handle fixe.

```java
try (var available = MovementCatalogue.create(version, entries, catalogueLimits)
                         .catalogue().orElseThrow();
     var selected = available.select(selectionLimits, "surface", "transfer");
     var builder = NavigationProfile.profile(profileSettings)) {
    builder.movements(selected)
        .routing(SearchStrategy.A_STAR)
        .execution(preparation)
        .limits(executionLimits);
    selected.close();
    available.close();
    try (var profile = builder.resolve(version)) {
        var information = profile.movementConfiguration();
        // Use this profile in the existing native-backed agent/world/goal chain.
    }
}
```

Les quotas/paramètres viennent ici de l'hôte. Le builder capture sa propre part
au setter ; il ne consomme pas celle du caller. Les profils publiés retiennent
leur seule sélection. Une liste vide active zéro mouvement. Les sous-chaînes
routing/smoothing/steering/following/execution existantes continuent de composer
les mêmes services C++, dont les contrats définissent le DSL avant Java.

La variante select(keys, patches, limits) expose les surcharges de setup natives.
Les patches réutilisent les blocs objectif/génération de MovementRequest.Patch,
avec une Definition facultative réservée au setup. Aucun modèle supplémentaire
ne peut être accordé par une requête non fiable. Les descriptions transportent
tous les champs du segment cubique actuel ; les modèles hôtes restent l'extension
et demeurent caller-owned jusqu'à fermeture après tous leurs dépendants.

inspect lit les statistiques de tentative native ; entry/find copient clé,
révision, génération et description complète, y compris le transfert dont le
pointeur C est local au record de sortie. Les EntryInfo peuvent survivre aux
handles sans pointeur ou arena empruntée. Les lectures et constructions ont
leurs caps wire/copie explicites, distincts du payload natif, du scratch et du
work. La syntaxe de clé invalide, un manque de capacité et une permission refusée
ne sont pas confondus.

Les tests du lot relient ces owners aux parcours Ground/Volume/mixte statiques
et réparables, avec modèles déclaratifs et transfert hôte. Ils ne qualifient pas
un interprète arbitraire, toutes géométries, un nouveau multi-agent, Studio/Paper
ou toute la parité C++. Le compteur global reste 17/22 et T172 demeure ouvert.
[Décisions/sources](architecture.md#java-movement-catalogue),
[validation et exclusions](build.md#java-movement-catalogue).


<a id="generic-destination-table"></a>
## Table de destination indépendante du provider — T172 P43a

DestinationTable.build(graph, input) expose le buildDestinationField C++ existant
sur un RevisableSearchGraph Java : identités stables, arcs dirigés originaux,
coûts finis/non négatifs, y compris nuls, et métadonnées de complétude cohérentes.
Il ne recopie pas le solveur en Java. La construction est synchrone ; ses stubs
de graphe expirent avant le retour. Le résultat partagé conserve seulement la
table et ses statistiques, sous les quotas explicites du build.

```java
var built = DestinationTable.build(graph,
    new DestinationTable.Input(destinationId, searchLimits, buildWork,
                               maximumWireBytes, maximumCallbackBytes));
try (var table = built.table().orElseThrow(); var shared = table.share()) {
    var next = shared.lookup(stateId, expectedGraphRevision, readLimits);
    var statistics = shared.statistics(maximumInspectionWireBytes);
}
```

Les valeurs viennent de l'hôte. Les IDs/actions conservent leurs 64 bits, sans
ordinal dense ni conversion de position. READY sans step désigne la racine ;
NO_PATH signifie absence de couverture dans cette table complète. Un graphe
incomplet ou une limite atteinte ne publie pas de table partielle. Une autre
révision attendue refuse le lookup ; pas de réparation ou retry implicite.

Statistics expose graph/destination, work, états, tous les SearchQuery.Statistics
du parcours, mémoire de table et contrôle fixe. Traversal décrit la construction,
pas une recherche encore retenue. Inspection et lookup ont leurs caps/grants
distincts ; metadata VM/allocateur, alias supplémentaires et stockage hôte ne
sont pas un plafond heap/RSS déduit du payload natif.

DestinationField étend ce même contrat avec state/follow et son Report physique.
Les types communs Memory/ReadLimits/Step/Lookup sont désormais dans DestinationTable.
Les builders Ground/Volume et leurs callbacks restent disponibles ; leurs alias
gardent leur source physique jusqu'à la dernière fermeture. Une table abstraite
n'expose pas ce rôle physique ; le C refuse ces opérations sans source. Un ID
et une action ne valent pas validation du corps, admission ou arrivée observée.

Les deux façades partagent un seul protocole de lifetime Java et le même handle
C. Le pont de graphe est aussi celui des sessions incrémentales ; aucune nouvelle
famille d'algorithmes ou autorité d'exécution n'est créée. L'entrée directe suffit
à ce contrat avancé U25 ; aucun raccord automatique à un profil incompatible.
Les autres lignes de l'audit de parité restent ouvertes.
[Décisions et sources](architecture.md#generic-destination-table),
[qualification ciblée](build.md#generic-destination-table).

<a id="geometry-source-parity"></a>
## Audit fonctionnel géométrie et sources — T172 P43b

Audit de lecture du 11 novembre 2026, socle 1acce0559, complété le 12 novembre
pour les ressources et leurs façades. Il compare les six
headers publics world et les propriétaires de navigation à leur transport et
à leurs consommateurs Java ; aucun test n'est relancé par cet inventaire.

| Contrat natif examiné | Entrée et preuve existante | Conclusion fonctionnelle |
| --- | --- | --- |
| Vec3, Triangle, Aabb | geometry/Vec3, Triangle, Bounds et GeometryWire | Valeurs double ; les [opérations natives](#native-geometry-values) raccordent dix opérations Vec3 et six Aabb, sans calcul Java. Triangle et getters restent des données |
| GroundBuildInput, GroundSettings, GroundFrame et limites | NavigationContext.Ground, GroundRequest.Mesh, ContextWire, buildContextGroundGeometry | Triangles, révision, paramètres et quotas passent au seul builder natif, puis sont partagés. [GroundFrame et Settings.valid](#native-geometry-values) exposent aussi les opérations directes natives |
| GroundMesh et RecastGroundBuilder::buildWithTopologyReuse | Ressource C/Java GroundMesh et capture existante | [Builds, témoin de reuse, metadata et pages natifs](#java-geometry-resources), partage entre contextes simples puis [mixtes](#shared-composition-geometry) après fermeture qualifiés. [Import de topologie hôte](#host-ground-topology-import) et parcours physiques simples/mixtes qualifiés sans rasterisation |
| VolumeGeometry, VolumeBuilder et Volume | Ressource C et façade VolumeGeometry Java ; SparseVolume ou provider hôte | [Build, locate/cell/visit/classify, fullyKnown/statistiques](#java-geometry-resources), partage simple puis [mixte](#shared-composition-geometry) qualifiés pour SparseVolume. [Provider C](#host-volume-transport) puis [façade Java](#java-volume-provider) sans SVO qualifiés, avec captures et parcours physiques simples/mixtes |
| CardinalRotation et RigidRotation | Rotation.Cardinal/Quaternion, PlacementRotation et decoder commun C++ | [Rotations exactes et opérations directes](#exact-placement-rotations) exposées en C/Java, consommées par placements mixtes, sources composées et régions. Permutations explicites sans matrice ; quaternions généraux et bornes conservés, ABI 12 |
| selectPlanarControls | PlanarControls.select et rgnSelectPlanarControlsDetailed ; ancien export C projeté | [Résultat complet](#complete-planar-controls), puis [Settings.valid et Frame.direction](#native-geometry-values) natifs. Diagnostics distincts, sans calcul Java ; consommateur client hors serveur qualifié |
| NavigationSourceComposition | Domaines optionnels, GroundSamplingProvider par corps, variantes Volume, ports/transferts typés, modèles hôtes, limites | Même composition native, pas de moteur Java. SourceCompositionContract couvre journeys/ownership/resources/frames/domains/repair/chain ; ses preuves ne couvrent pas une source physique arbitraire |
| NavigationBuilder::source(MovementSource&, ...) et surcharge partagée | RgnMovementSourceCallbacks/rgnNavigationContextSource et NavigationContext.source/MovementSource | Écart initial corrigé par le [transport C](#host-physical-source-transport), les [layouts FFM](#host-physical-source-ffm), le [profil sans sélection](#java-source-profile) et la [façade physique Java](#host-physical-source-java). Ce contrat physique conserve modèles/demandes/validations, distinct du graphe de coûts SearchSpace |
| NavigationContext::capture, AgentPlanRequest | NativeNavigationContext, NativeAgentPlanRequest et navigation_context.cpp | Capture possédée, snapshots de profil partagés, mondes live/planning distincts. Les surcharges empruntées C++ ne sont pas reproduites comme pointeurs Java ; le contrat possédé évite leur lifetime dangereux, sans prouver les opérations d'injection absentes ci-dessus |

Lecture de propriété : context.cpp refuse une capture des providers/registres
empruntés puis copie les tables bornées et partage les owners existants.
source_composition.cpp reconstruit Ground/Volume à la création du contexte,
pas à chaque agent. Les domaines partagent ces ressources et acquièrent le
sampler du corps à l'ouverture. NativeNavigationContext retient son arena,
HostCallbacks et registres ; rgnNavigationContextDestroy refuse avec demandes
vivantes, et rgnAgentRequestDestroy refuse avec plans/sessions dépendants.
Le Java ne ferme pas l'arena lorsqu'une destruction native refuse. Cela ne
qualifie pas la lecture parallèle d'un owner confiné.

Lecture complémentaire P43e du 12 novembre : ContextData possède NavigationContext,
AgentData partage ContextData, et le capture existant possède les ressources
du builder. Les contextes Ground/Volume simples et la composition utilisent déjà
les mêmes builders/décodeurs, avec new_delete_resource comme upstream durable.
Une ouverture depuis données reconstruit la géométrie ; les nouveaux terminaux
à ressource partagent maintenant la valeur native. Les spans ou callbacks de
construction ne deviennent pas pour autant une vue exportable persistante.
Les domaines composés C ne sont consommés que par source_composition.cpp et son
wire Java, un contrat C et la probe ABI : l'extension doit changer ensemble ces
consommateurs et les layouts, sans contourner le capture existant.

MovementBody.value est une identité opaque, pas des dimensions que le transport
pourrait comparer arithmétiquement aux réglages d'érosion Ground. Le sampler est
acquis par corps, et la validation physique demeure hôte/modèle. Un partage ne
doit pas inventer un certificat universel ni supprimer ces appels. Les réglages
effectifs et la révision du mesh doivent rester inspectables. Les requêtes Volume
conservent leurs résultats typés, quotas et interruptions ; leurs IDs sont sous
révision. La [génération préparée](build.md#jextract-argument-preflight) n'implémente
pas ces APIs à lui seul. Le [transport de ressources C](#geometry-resource-transport)
les raccorde ensuite aux contextes simples, puis les [façades Java](#java-geometry-resources).
Le [partage mixte](#shared-composition-geometry) puis l'[import Ground](#host-ground-topology-import)
sont ensuite qualifiés ; le [provider Volume externe](#java-volume-provider) est
également raccordé. Les [valeurs géométriques directes](#native-geometry-values)
complètent cette famille, sans fermer la parité des autres services.
Les décisions d'ownership s'appuient aussi sur
[F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr),
[MemorySegment 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
et [rcPolyMesh](https://recastnav.com/structrcPolyMesh.html), avec les limites
respectives de partage, confinement et quantification ; le contrat natif reste
l'autorité sur la précision RGN en doubles.

La source avancée C++ conserve ses modèles/voisins ; navigation.cpp refuse
avant callbacks une sélection de mouvements résolue qui prétendrait la
reconfigurer. Son extension Java doit conserver ce refus et les validations
physiques, plutôt que convertir artificiellement la source en Ground/Volume.
Au socle audité, le resolve C/Java imposait encore movements(...) et la sélection.
Les nouveaux terminaux [C](#host-physical-source-transport) et
[Java](#java-source-profile) exposent désormais l'absence explicite de sélection,
sans retirer les mouvements d'un profil. La [façade de source physique Java](#host-physical-source-java)
complète le raccord. Les [rotations cardinales exactes](#exact-placement-rotations)
sont ensuite raccordées. Les queries et le partage entre contextes simples sont
ensuite qualifiés, suivis du partage mixte ; les imports et les autres opérations de valeurs
manquantes restent ouverts dans remaining.md. Le
[résultat planaire complet](#complete-planar-controls) est ensuite exposé et
qualifié, sans déclarer fermées les autres lignes.

[Décisions et sources](architecture.md#geometry-source-parity),
[preuves existantes et portée de l'audit](build.md#geometry-source-parity).

<a id="host-physical-source-transport"></a>
## Brancher une source physique hôte par le contexte C

L'entrée additive rgnNavigationContextSource adapte le MovementSource C++
existant. L'hôte fournit RgnMovementSourceCallbacks : revision/state/expand/
describe requis, presence/incoming/exhaustion optionnels. Les callbacks de
calcul reçoivent un token SourceScope et retournent un RgnStatus de transport ;
les résultats status/sourceStatus utilisent les valeurs rgnSearchSource*.
state et describe distinguent explicitement absence et valeur fournie. Les
métadonnées ont identité/révision non nulles. Une exception ou valeur invalide
conserve un défaut dans l’adaptateur ; recréer le contexte après correction,
sans retry implicite ni vue zéro acceptée comme une source cohérente.

Une RgnMovementTransition contient from, target, action, model et une
RgnHostMovementRequest complète (états initial/terminal, corps, durée).
model est un index du catalogue immuable, dans l'ordre trié de ses entrées.
Il ne désigne ni l'ID du modèle ni son ordre à l'entrée du builder. La source
conserve sa propre génération de propositions ; les durées du catalogue ne
remplacent pas la durée explicitement déclarée dans la requête. Le kernel
prépare et valide le modèle dans les limites physiques existantes.

expand/incoming émettent les propositions avec rgnMovementSourceEmit et
arrêtent dès refus. rgnSearchConsume/Remaining/ScratchAllocate restent les
services temporaires de crédits/mémoire ; une allocation refusée ou un crédit
épuisé ne peut être effacé par un retour READY. Le sink et son token expirent
au retour, sont confinés au thread, et le sink refuse une émission récursive
pendant le traitement aval de la précédente. Aucune copie ou cache de graphe
n'est retenu par l'adaptateur. La capture partage le catalogue et les registres,
avec son quota de payload et ses contrôles fixes séparément comptés.

Le profil se crée avec rgnNavigationProfileAssembleForSource : même assembly,
sections et réparation, mais aucune sélection de mouvements. input.catalogue
et les pointeurs/compteurs de catalogue/sélection restent nuls ; aucune permission
de surcharge de mouvement concurrente n'est accordée. Les anciens terminaux
avec sélection conservent leur refus sur une source avancée, même pour une
sélection vide. Les endpoints ne portent pas de tags Ground/Volume inventés.

Le contexte produit ensuite les AgentPlanRequest habituels, .usingProfile,
.in/.planning, .from/.goal et terminaux statique/session. Les IDs d'ancrage
proviennent du setup source ; les états demandés doivent leur correspondre.
Pour openSession, revisions.source doit correspondre à callbacks.revision.
La réparation change le graphe/monde de planning sous batch explicite ; la
publication du monde courant reste un appel distinct rgnSessionPublishWorld.
Une source sans présence/voisins entrants n'obtient pas cette capacité par
inférence. Un changement d'identités exige le restart explicite prévu par le
contrat, pas une réutilisation silencieuse.

Le contexte conserve les descripteurs, mais l'hôte C conserve userdata/stubs
jusqu'à la destruction acceptée des dépendants. Le catalogue original peut
être fermé après capture ; les modèles natifs restent partagés. Les modèles
hôtes gardent leur règle de lifetime de callbacks. Une fermeture refusée ne
doit libérer aucune de ces données. Le C capture déjà la part indépendante de
catalogue ; la [façade Java suivante](#host-physical-source-java) retient les stubs
de source dans l'arena du contexte, sans handle de catalogue supplémentaire.
Les modèles hôtes restent caller-owned selon leur contrat de callbacks.

[Décisions et sources](architecture.md#host-physical-source-transport),
[tests et portée](build.md#host-physical-source-transport).

<a id="host-physical-source-ffm"></a>
## Source physique : génération FFM qualifiée

T172 P43b2a génère les trois exports du [contrat C](#host-physical-source-transport),
RgnMovementNodeResult, RgnMovementTransition, RgnMovementLookup et
RgnMovementSourceCallbacks, avec les trois types de fonctions state/expand/
describe. Les métadonnées et callbacks optionnels conservent leurs signatures
communes. Les tailles, alignements et tous les offsets des quatre records sont
comparés au probe C réel sur les deux plateformes.

Le consommateur MovementSourceFfmContract appelle ces stubs, utilise le catalogue
natif public, ferme ses handles de catalogue/profil initiaux puis obtient un
plan physique avec états/actions à bit haut, modèle sélectionné et durée de
proposition. Il exerce flags invalides, dérive de source, ressources, exceptions
capturées, thread/réentrance, GC et tokens expirés. Il ne définit pas une nouvelle
API publique de source ou un modèle de mouvement dans le produit.

Un callback de révision qui traite une exception Java renvoie une sentinelle,
rejetée par le C comme INVALID ; la fixture conserve la cause. Un callback de
calcul qui possède un code de transport renvoie CALLBACK_FAILURE. Aucun unwind
Java ne traverse C. Le [raccord public suivant](#host-physical-source-java)
conserve cette cause après les resets d'erreurs transitoires, notamment lorsque
le défaut natif reste latched et que le callback n'est plus rappelé.

La qualification de ce protocole seul ne livre pas NavigationContext.source.
Le [terminal public de profil sans sélection](#java-source-profile) est raccordé
dans le lot suivant ; la [façade physique Java](#host-physical-source-java)
raccorde ensuite ses arenas/diagnostics et les parcours réparables. Le compteur
global demeure 17/22.
[Décisions et sources](architecture.md#host-physical-source-ffm),
[vingt validations JVM et exclusions](build.md#host-physical-source-ffm).


<a id="java-source-profile"></a>
## Terminal de profil Java pour source hôte

NavigationProfile.Builder expose resolveForSource(profile, setup) pour le
builder simple et resolveForSource() pour le composé. Ce dernier reprend les
révisions et grants de sa factory. Le profil n'a aucune sélection de mouvements ;
le contexte physique fournit les modèles via son catalogue immuable. Déclarer
une sélection, même vide, refuse avant assembly ; autoriser les surcharges de
mouvements refuse au niveau natif. Les terminaux resolve existants restent
sélectionnés explicitement et n'infèrent jamais ce mode.

Le même assemblage transporte routage, sections, permissions et réparation.
La provenance et les limites des requêtes dérivées restent natives. Si un profil
est réparable, sa requête doit fournir la révision de son snapshot de réparation
comme dans les profils existants. La demande capture le profil, qui peut ensuite
être fermé ; aucune autorité n'est recréée par cette fermeture. Une préparation
physique se transfère à l'autorité existante et finit par des reçus observés.

Le consommateur SourceProfileContract utilise la source physique FFM générique :
IDs zéro/bit haut, action opaque, modèle trié et durée fournie par l'hôte. Il
ne fournit pas une façade publique de callbacks de source.
La [façade physique Java](#host-physical-source-java) complète ensuite le contexte,
ses diagnostics et les parcours réparables. T172 et le compteur global 17/22
restent ouverts.
[Décisions/sources](architecture.md#java-source-profile),
[contrôles ciblés](build.md#java-source-profile).


<a id="host-physical-source-java"></a>
## Source physique hôte par les bindings Java

MovementSource fournit revision/state/expand/describe et, pour la réparation,
presence/incoming. Les états sont canoniques (position, vitesse, support et état
hôte) ; describe reproduit la transition offerte sous la même révision.
Transition contient from/target/action/model et HostMovementModel.Request.
model est l'indice du répertoire trié de MovementCatalogue, consultable par ses
lectures existantes ; ce n'est ni un ID de modèle ni une sélection de profil.
Le validateur physique et les capacités du modèle restent appliqués nativement.

```java
var setup = new NavigationContext.Source(topology, models, initialId, terminalId,
    new MovementSource.Limits(callbackStagingBytes));
var context = NavigationContext.source(setup, contextLimits, searchRegistry, repairRegistry);
```

Un registre null choisit l'implémentation intégrée dans ce rôle. Le profil commun
se termine par resolveForSource ; la demande garde usingProfile/in/planning/
from/goal/open/openSession. Le contexte partage le catalogue natif et retient
les stubs ; le catalogue original et le profil peuvent fermer après capture.
Les modèles hôtes demeurent caller-owned et vivants/ouverts jusqu'à la retraite
des dépendants. Un close refusé ne détruit aucun stub. Les appels sont synchrones,
confinés au thread propriétaire et non réentrants ; sink, contexte de callback
et vues du scratch expirent au retour. Crédits, scratch natif et staging Java
sont des quotas distincts, sans retries ni ajustement implicite.

presence/incoming par défaut sont UNSUPPORTED. L'exhaustion par défaut READY
promet un problème fini complet : les hôtes incomplets doivent annoncer leur
état réel pour éviter un faux NoPath. Le profil sélectionné ordinaire ne peut
pas reconfigurer cette source ; les tags Ground/Volume ne sont pas inventés.
La révision source d'une session est celle de l'hôte. Réparation de planning et
publication du monde courant restent explicites et séparées. Une séquence
statique préparée possède ses modèles et ne réinterroge plus la topologie.

Une exception de révision devient INVALID avec sa cause persistante ; une
exception de calcul devient CALLBACK_FAILURE avec sa cause. Les erreurs
transitoires ne contaminent pas une autre demande. Le plan terminal conserve
son premier diagnostic après les resets faits par une autre demande. Une
[adoption native commise](build.md#episode-planning-diagnostics) ouvre la durée
de vie du nouvel épisode et retire l'ancien défaut ; un refus avant commit
conserve la préparation précédente. Les trois transitions de réparation utilisent
le même propriétaire, sans nouveau grant implicite ou autorité.
Ce raccord ne qualifie pas les opérations GroundMesh/Volume manquantes,
ni les rotations cardinales exactes. Le
[résultat complet des contrôles planaires](#complete-planar-controls) est raccordé
ensuite dans son propre lot.
[Décisions et sources](architecture.md#host-physical-source-java),
[tests et exclusions](build.md#host-physical-source-java).


<a id="complete-planar-controls"></a>
## Sélection planaire : axes, repère et diagnostics C/Java

Le kernel conserve selectPlanarControls. Le nouveau DTO C
RgnPlanarControlSelection transporte selection/axes/forward/right, via
rgnSelectPlanarControlsDetailed. Le RgnStatus de transport conserve READY,
ABSENT et INVALID ; les tags détaillés distinguent Ready, Neutral, InvalidView,
InvalidInput et InvalidSettings. Unavailable signifie que le wire a été refusé
avant le calcul. Les tags ne dépendent pas des ordinaux du C++.

Java PlanarControls.select retourne Selection(status, detail, longitudinal,
lateral, frame). Frame contient les deux vecteurs natifs. La façade délègue
l'encodage/appel/décodage au codec interne ; elle ne normalise ni ne choisit
l'action en Java. Un résultat inconnu refuse par LinkageError. Les cas neutral
et invalides ont les axes et le frame nuls exactement comme le kernel.

Les paramètres restent publics, dont le plan up, minimumPlanarFraction,
tieTolerance et diagonal. L'hôte possède toujours la fraîcheur du regard,
l'association aux actions, leur application et les observations. Les repères
hors plan Y sont vérifiés au niveau du service ; le banc Minecraft reste son
consommateur avec son plan d'entrée propre.

Les anciens appels C projettent le même résultat vers les axes, sans seconde
implémentation. ABI 11 et anciens layouts conservés, nouveau DTO sondé avec
sizeof/alignof et tous ses offsets sur Windows/Linux. Le nouveau select Java
requiert l'export détaillé ; une bibliothèque sans cet export ne simule pas le
résultat. Ce lot ne qualifie pas les opérations de rotation cardinales exactes
ni les lectures/injections/partages GroundMesh/Volume encore au backlog.
[Décisions et trois sources](architecture.md#complete-planar-controls),
[scope et résultats](build.md#complete-planar-controls).

<a id="exact-placement-rotations"></a>
## Rotations exactes des bindings — T172 P43d

Rotation.Cardinal décrit les images parent des trois axes locaux positifs ;
Rotation.Quaternion conserve le scalaire puis le vecteur du quaternion, dont
la norme n'est pas une échelle géométrique. Les déclarations immuables Java ne
recopient pas le validateur : inspect, rotate et unrotate délèguent au kernel.
Les 24 permutations directes sont acceptées ; axes répétés et réflexions sont
refusés. Les quaternions ne deviennent jamais implicitement cardinaux.

RgnRotationInput (48 octets, alignement 8 sur les deux plateformes qualifiées)
porte le choix explicite ; RgnPlacementRotation (64 octets, alignement 8) y joint
les bornes publiques maximumPositionError/maximumVelocityError. Le decoder C++
commun appelle CardinalRotation::fromAxes ou RigidRotation::fromQuaternion.
Placements mixtes, compositions de sources et chargements régionaux consomment
cette même valeur ; aucune seconde rotation Java ni approximation quaternion
d'une déclaration cardinale. PlacementRotation remplace les anciennes classes
nichées et RgnMixedFrame dans l'ABI **12** ; les consommateurs C recompilent.

Exemple de description Java, avec imports des types rgn.geometry :

```java
var rotation = new Rotation.Cardinal(Rotation.Axis.NEGATIVE_Z,
    Rotation.Axis.POSITIVE_Y, Rotation.Axis.POSITIVE_X);
var placement = new PlacementRotation(rotation, 0, 0);
var transformed = rotation.rotate(new Vec3(1, 2, 3)); // READY, (3, 2, -1)
```

Le placement se transmet à volumeFrame ou au champ optionnel des sources/régions.
Un résultat Applied expose une valeur uniquement si READY ; INVALID refuse
descripteur/vecteur non valide, NUMERIC_RANGE refuse une sortie générale non
finie. La permutation cardinale conserve exactement les composantes finies et
leurs signes, y compris subnormaux et zéro signé. Cette garantie ne supprime pas
les erreurs des translations ou matrices générales ; leurs bornes ne sont pas
augmentées par le binding. Temps/pile natifs O(1), sans heap, historique ou handle
par valeur ; allocations VM/FFM et coûts hôtes distincts.

[Décision, alternatives et trois sources](architecture.md#exact-placement-rotations),
[qualification ciblée et limites](build.md#exact-placement-rotations).

<a id="geometry-resource-transport"></a>
## Ressources géométriques natives accessibles en C — T172 P43e

RgnGroundMeshBuildInput porte l'entrée géométrique, les triangles empruntés,
travail/conversion et le choix explicite de reuse. Le chemin de décodage commun
appelle RecastGroundBuilder::build ou buildWithTopologyReuse. Le handle expose
révision, repère, paramètres effectifs, statistiques et comptes ; les trois
lectures paginées retournent sommets/polygones/corners dans le repère LOCAL natif
en double. Budget ou bornes refusés ne publient pas une page partielle. Un hint
non admissible n'autorise aucun retry de budget ou changement de tolérance.

RgnVolumeBuildInput est une déclaration géométrique pure : aucune limite de
source de mouvement ou mouvement nommé. Le classifier est emprunté durant la
construction, puis le SparseVolume natif possède ses cellules. Inspect expose
bounds/origin/settings/fullyKnown et statistiques complètes, dont descriptorBytes.
fullyKnown ne certifie pas un espace libre : Mixed reste conservatif et l'inconnu
n'est pas remplacé par Free. Les queries délèguent les limites et statistiques
natives ; les références de cellule sont qualifiées par SourceRevision.

Les rapports conservent les raisons nommées (dont Outside/InvalidSettings et
limites distinctes), et les flags de présence. Le statut de retour est toujours
à vérifier ; une entrée refusée au fence de réentrance ne touche pas aux sorties.
Le visitor est synchrone : READY continue, CANCELLED arrête, WORK_LIMIT signale
son propre refus de travail. Les autres codes deviennent CALLBACK_FAILURE, avec
callbackStatus conservé. Un dépassement de crédits fait priorité et reste limité.
Le détail natif STOPPED distingue une interruption par le sink d'une limite du
backend. Les cellules offertes ne survivent pas au callback sans copie explicite.

rgnNavigationContextGroundMesh et rgnNavigationContextVolumeResource capturent
la même valeur native immuable dans les propriétaires de contexte existants.
Sampler/source et variantes sont propres au contexte, les géométries ne le sont
pas. Les corps demeurent des IDs opaques ; la validation physique existante n'est
ni supprimée ni remplacée par une adjacency de mesh. Les constructeurs historiques
depuis triangles/classifier gardent le même comportement et les mêmes layouts.

Coûts : conversion Ground O(T) pour T triangles sous inputBytes, build et query
selon le backend avec leurs limites ; capture Volume O(V) pour V variantes,
partage de géométrie O(1) en owners. Rapports de payload accessible partagés,
pas d'addition par contexte pour prétendre à des bytes alloués. Contrôles fixes
std/host, leur allocator et RSS restent séparés. Un volume homogène peut avoir
zéro payload cellulaire avec un descripteur toujours vivant.

ABI **13**, nouveaux types et tous offsets sondés sur Windows/Linux. Le raccord
C est qualifié dans ce lot ; façades Java, partage mixte et import de topologies
ou implémentations Volume alternatives restent à raccorder. Ce transport de
ressources intégrées n'est pas une parité globale de ces contrats.
[Décisions, alternatives, sources](architecture.md#geometry-resource-transport),
[scope, commandes et résultats](build.md#geometry-resource-transport).

<a id="java-geometry-resources"></a>
## Ressources géométriques Java — T172 P43e

GroundMesh.build/buildReusable/buildReusing exposent les builds natifs et leurs
statuts/détails/statistiques sous limites de travail, conversion, temporaire,
retenu, cellules et wire. Le choix reusable demande un témoin initial ; une
construction ordinaire reste sans ce témoin. Inspect expose repère, révision,
settings effectifs et comptes. vertices/polygons/corners copient seulement une
page bornée par capacity/work/wire ; aucune page partielle sur refus. Les indices
uint32 sont des longs non négatifs et les voisins absents restent explicites.

VolumeGeometry.build emprunte un Classifier pendant le seul build. Inspect expose
la révision, origin/bounds/settings, fullyKnown et statistiques complètes. locate,
cell, classify et visit appellent les queries natives avec travail/scratch/wire.
La référence de cellule porte sa révision ; les résultats n'exposent une valeur
que sur READY. Le visitor reçoit une cellule copiée (pas un segment natif) et
available ; il renvoie statut/crédits. Le rapport conserve statut générique,
détail natif, callbackStatus, consommation et cause hôte éventuelle.

NavigationContext.ground(GroundMesh, GroundSource, Sampler, Limits[, registres])
et volume(VolumeGeometry, variantes, VolumeSource, Limits[, registres]) capturent
la ressource native existante. Deux contextes peuvent fonctionner après fermeture
du handle Java ; sampler/variantes, profils, requêtes et recherches restent propres
à leurs owners. Close et borrow sont confinés au thread ; fermeture idempotente,
accès fermé ou réentrant refusé. Le wrapper ne garde ni triangles ni classifier.
Les anciens constructeurs depuis données restent actifs et partagent les codecs.

ABI 13 inchangée pour ce raccord Java. La topologie n'est pas une validation du
corps ou du mouvement ; les samplers/validateurs et reçus hôtes restent nécessaires.
Lot initial limité aux contextes simples, suivi du [raccord mixte](#shared-composition-geometry).
L'import de topologie ou de Volume externe reste ouvert ; pas de garantie RSS/heap
hôte ou d'accès multi-thread des façades.
Le compteur global reste 17/22 et la parité complète reste ouverte.
[Décisions et sources](architecture.md#java-geometry-resources),
[tests et limites](build.md#java-geometry-resources).

<a id="shared-composition-geometry"></a>
## Ressources résidentes dans les domaines composés — T172 P43e

RgnNavigationGroundDomain.geometry référence maintenant RgnGroundMeshSource,
sélection Construct ou Resident. Construct emprunte l'entrée Ground et ses
triangles ; Resident emprunte un RgnGroundMesh. Source/sampling/movements restent
séparés. RgnNavigationVolumeDomain sépare RgnVolumeGeometrySource, limites de
source, variantes/mouvements et translation/rotation. Son build utilise
RgnVolumeGeometryInput pur ; son résident ne reçoit aucun classifier.

Les tags sont fermés, reserved et branches inactives validés avant callback.
Le décodeur unique retient les shared_ptr puis utilise la même composition et
capture natives, sous les mêmes quotas cumulés. Aucun build, classification,
copie de topologie/tree ou changement de révision pour Resident. Un défaut de
branche ne déclenche pas un repli sur construction. Les contrôles physiques,
samplers par corps, transferts et autorité existants sont conservés.

NavigationSourceComposition Java propose GroundGeometry (GroundBuild ou
GroundResource) et VolumeGeometryInput (VolumeBuild ou VolumeResource). La
source et le placement n'appartiennent pas au choix de géométrie. Les anciens
constructeurs depuis données restent utilisables. Le transport maintient les
borrows pendant toute la création ; deux contextes mixtes et des contextes
simples peuvent ensuite consommer les mêmes ressources après fermeture des
handles géométriques. Classifier temporaire, provider/samplers retenus par leur
contexte ; aucun pointeur emprunté à l'arena de build ne survit à son appel.

ABI 14 coordonnée, pas d'exports de composition parallèles. Les données restent
locales à leurs frames/révisions ; les permutations cardinales et translations
du domaine ne changent pas le stockage géométrique partagé. Le mesh ne certifie
pas tous les corps ; leur ID opaque ne remplace pas les validations hôtes.
Imports de topologie/Volume alternatif et autres opérations de valeurs restent
ouverts ; le raccord mixte ne clôt pas la parité ni le backlog global.
[Décisions, alternatives et sources](architecture.md#shared-composition-geometry),
[qualification ciblée](build.md#shared-composition-geometry).

<a id="host-ground-topology-import"></a>
## Topologie Ground importée — T172 P43e

GroundTopologyInput emprunte trois spans locaux doubles, GroundFrame,
GroundSettings et SourceRevision. importGroundMesh valide puis possède les tables
dans un GroundMesh immuable utilisant QuotaResource. GroundImportLimits borne les
trois comptes et le payload retenu ; le WorkBudget de l'appelant reste cumulatif.
GroundImportResult conserve un statut, une issue, un indice optionnel et les
statistiques ; aucun mesh ne sort sur refus. Les échecs d'upstream et quotas sont
distingués et libèrent les allocations, avec seulement le pic observé conservé.

La validation couvre les invariants structurels et la borne de round-trip du
repère, sans certificat géométrique ou physique. Spans non compactés/partagés et
voisins dirigés sont conservés. Le constructeur de settings et sa validité commune
résident dans settings.cpp ; frame.cpp conserve les transformations de repère.

rgnGroundMeshImport expose deux DTO entièrement sondés sous ABI 15 : conversion
temporaire C distincte du stockage natif retenu, statuts et issues mappés
explicitement. GroundMesh.importTopology encode les tables sous quota wire ;
aucun calcul de navigation n'est recopié en Java. Le handle publié est celui des
ressources existantes : après sa fermeture, les contextes capturés partagent
encore le mesh. Les statistiques voxel et topologyReused restent nuls/faux.
Le contrôle fixe et les surcoûts d'allocateur/VM ne sont pas le RSS.

[Décisions, alternatives, complexités et sources](architecture.md#host-ground-topology-import),
[preuves et limites](build.md#host-ground-topology-import). L'import Ground seul
ne ferme ni l'adaptation Volume externe ni la parité globale U25 ; compteur 17/22.

<a id="host-volume-transport"></a>
## Implémentation hôte du Volume dans le transport C — T172 P43e

rgnVolumeHostCreate capture un RgnVolumeHostDefinition et produit le RgnVolume
existant, sans builder SparseVolume. HostVolume implémente les métadonnées et les
quatre queries natives. RgnVolumeHostResult porte un détail fermé, une cellule ou
une région selon le rôle, et les visites déclarées. Branches inactives nulles
exigées. rgnVolumeHostOffer transmet la cellule au sink courant seulement sous un
token actif de visite, après contrôles structurels ; un refus reste latched.

SourceScope partage le WorkBudget cumulatif ; QuotaResource borne le scratch
au cap provider/méthode. Les crédits et pics sont observés au transport ; les
visites sont déclarées et les offres comptées au franchissement de frontière.
RgnVolumeInfo expose Native/External et declaredExternalBytes séparément. Les
comptes géométriques externes restent déclaratifs ; le payload natif mesuré est
nul et le contrôle fixe rapporté. Les agrégats existants des contextes ne comptent
pas les octets externes comme une allocation nouvelle.

Les requêtes directes et captures simples/mixtes contrôlent l'état externe sous
la barrière d'appel avant d'invoquer ses callbacks. Les volumes construits gardent
leur cycle de vie ; Destroy d'un externe partagé refuse AuthorityUnresolved.
La libération des données/stubs reste au producteur après succès Destroy.
La façade Java du producteur et les parcours physiques avec ce provider restent
requis avant de qualifier le raccord complet ; les métadonnées/layouts Java sont
coordonnés à ABI16. Aucun solveur, déplacement ou certificat physique ajouté ici.
[Décisions/sources](architecture.md#host-volume-transport), [qualification ciblée](build.md#host-volume-transport).

<a id="java-volume-provider"></a>
## Provider Volume Java dans les mêmes contextes — T172 P43e

VolumeGeometry.attach possède les stubs d'un VolumeProvider dans NativeVolume,
derrière le même RgnVolume. ProviderLimits sépare contrôle, scratch et wire de
création/callback. QueryContext dans support est le contrat technique commun ;
SearchSpace.Context le conserve par héritage. Le codec de famille transporte les
cellules/métadonnées/codes ; une région absente n'est jamais encodée comme Free.
requiredControlBytes préserve le préflight C même sur refus, sans fausser les
compteurs d'allocation publiée. Les anciens constructeurs de BuildReport restent utilisables.

Les contextes gardent une référence forte au seul NativeVolume externe jusqu'à
destruction native réussie. Les demandes/plans/sessions conservent déjà leur
contexte. La fermeture du provider partagé refuse sans fermer ses stubs ; les
builds classiques gardent leur ancien cycle de vie. Les roots de diagnostic
capturent seulement des diagnostics, avec remise à zéro transitoire et cause
metadata persistante. Les causes terminales des plans restent celles de leurs
épisodes, même après un succès d'une demande sœur.

Les queries et parcours physiques sur trois slabs hôtes à IDs non contigus sont
qualifiés dans le [lot ciblé](build.md#java-volume-provider), avec corps/profils,
plans/sessions, admission et reçus simples/mixtes. Aucun classifier/SVO ni calcul
de navigation Java ajouté. ABI16 inchangée. Les opérations géométriques unitaires
et la parité globale restent ouvertes, compteur 17/22.
[Décisions, alternatives et sources](architecture.md#java-volume-provider).

<a id="native-geometry-values"></a>
## Opérations géométriques C/Java — T172 P43f

Vec3 expose finite/length/unit, sameCoordinates, add/subtract/multiply/divide,
dot/cross par le seul calcul natif. L'égalité du record Java reste inchangée.
Bounds expose fromCorners/fromTriangle optionnels, center/classify/overlaps/merged.
Les corners inversés/non finis n'ont pas de valeur construite ; les autres
méthodes refusent un candidat Bounds qui ne peut pas devenir Aabb. Dégénérescence
permise, touching inclus, midpoint natif sans overflow de la somme des coins.
Ni collision ni physique ne sont certifiées par ces seules opérations.

GroundFrame.toLocal/toWorld garde les six conventions cardinales et l'absence
sur coordonnées invalides/overflow. GroundMesh.Settings.valid partage la conversion
de l'import ; PlanarControls.Settings.valid et Frame.direction appellent aussi
les helpers C++ existants. Les axes de direction sont les entiers natifs, sans
restriction ajoutée aux pas unitaires des résultats de sélection.

Les six exports sont synchrones et sans propriétaire persistant ; deux records
transportent présence, valeur et prédicat/relation. Les tags sont fermés, fixes
et distincts des enums C++. READY n'implique pas une valeur optionnelle présente.
Une erreur de protocole produit INVALID avec sortie effacée. Les méthodes de
valeur demandent une bibliothèque native chargée ; leur construction comme DTO
reste possible sans calcul. Appels indépendants depuis deux threads Java
qualifiés ; cela ne rend pas les handles géométriques confinés partageables.

L'[inventaire world](#geometry-source-parity) est actualisé. Les tests couvrent
valeurs, erreurs et consommation Ground jusqu'aux reçus statiques/réparables,
ainsi qu'une construction/query Volume préparée depuis les valeurs C. Ils ne
qualifient pas tous les domaines/agents ni toutes les capacités restantes.
[Décisions sourcées](architecture.md#native-geometry-values),
[commandes et résultats](build.md#native-geometry-values). ABI actuelle 17.

<a id="movement-binding-parity"></a>
## Audit mouvements/préparation — T172 P44

Lecture du 12 novembre 2026, socle 45dc4eff9 : les sept headers publics movement
sont comparés aux propriétaires C/Java et aux consommateurs existants. Ce tableau
est actualisé après le terminal générique et le candidat individuel C/Java de P44e. Il ne transforme pas les résultats des lots précédents
en campagne globale.
Le [propriétaire C commun des modèles](build.md#shared-movement-model-owner)
(ABI 21) partage déclarations, traces et callbacks hôtes. Ce préalable qualifié
ne suffit pas à prouver toute la parité décrite ci-dessous.

| Contrat C++ | Raccord observé | Conclusion et limites |
| --- | --- | --- |
| movement.h : états, observations, programmes, candidats | State, Observation, MovementPhase, MovementModel.Request/Candidate/Sample et codecs MovementWire | Les valeurs communes ne dépendent plus du modèle hôte. Positions/vitesses/support/hostState, révisions et programme sont transportés. Le candidat natif reste préparé et détenu par PreparedMovement ; un DTO ne permet pas d'en fabriquer un valide |
| MovementModel : predict/sample/bounds, capacités | HostMovementModel, host_movement.cpp, NativeHostMovementModel ; [lot hôte](#host-movement-model-binding) et [capacités](#host-movement-capabilities-binding) | Callbacks et modèles personnalisés sont effectivement consommés par profils/plans. cubicReference/passiveTranslation/supportsAdvance/permitsRetarget sont présents. [P44g](build.md#host-model-physical-context) raccorde QueryContext aux vrais crédits/scratch natifs et retire Result.work/used. sampleInWorld expose la vue callback-locale metadata/pose, avec fallback sample ; la validation arbitraire depuis ce callback reste hors de cette vue. Tokens/erreurs latched/quotas et consommateurs sont qualifiés dans leur lot |
| MovementWorld : revision/gravity/samplePose/validate | World/hosts, HostWorld et [MovementWorld Java individuel](build.md#java-prepared-movement) sur RgnMovementWorldHost | Le candidat C/Java lit révision/gravité live, réutilise pose/TrajectoryScope et conserve Check(detail/refusal/coverage/source). MovementCoverage est commun à monde/trajectoire ; les causes des callbacks monde/modèle sont conservées. Le validateur historique projette encore le check : unification des autres consommateurs à poursuivre. Géométrie/certificat du corps restent hôte-owned |
| prepareMovement/sampleMovement | RgnPreparedMovement et PreparedMovement Java, terminal MovementPreparation individuel | Les deux façades possèdent le candidat natif et son modèle partagé, appellent les fonctions C++ et conservent statistiques/refus/provenance/check. Elles échantillonnent avant admission sous grants explicites et révisions live, sans autorité. Inspection copiée, sources fermées, causes, quotas et consommateurs sont raccordés ; séquence et samplePending restent des opérations distinctes |
| movement_builder.h | MovementCatalogue.Description, requêtes/configuration de mouvements, makeModel | Les blocs de description (limites, métrique, objectif, contacts, transfert, contrôle, pose) ont des codecs existants ; le record historique CubicMovement n'en est pas toute la surface. La surcharge build avec MovementPoseSampler indépendant reste à comparer, sans la confondre avec le service de pose du monde |
| movement_catalogue.h | MovementCatalogue et NativeMovementCatalogue ; [lot catalogue](#java-movement-catalogue) et capture model(key, limites) | Versions, sélection explicite, descriptions/hôtes, générations et quotas sont raccordés. La capture fournit le MovementModel commun, indépendant du handle de catalogue. Hosted et HostedMove acceptent le MovementModel commun : captures déclarées, traces et modèles hôtes se réinsèrent sans physique Java. Les prêts indexés ABI24 collectent les capsules initiales des slots réels ; derive recapture les remplacements, share partage la liste immuable, profils principal/réparation dédupliquent les racines sélectionnées. Plans/sessions/steering et contextes de source conservent leurs snapshots propres. [Contrat](architecture.md#java-shared-model-insertion). Les handles/share bornés remplacent intentionnellement les spans empruntés |
| movement_sequence.h | MovementPreparation.Request/Phase/Target, MovementEndpointQueries et [façade Java générique](build.md#java-generic-movement-preparation) | Modèles communs, queries live ou états par phase, pose existante et statistiques/provenance complètes sont exposés sous le même NativePlan/MovementExecution. Rapports copiés après admission, refus sans plan partiel et roots après fermeture des entrées sont qualifiés. MovementSequenceRequest reste une commodité du même helper natif ; cela ne ferme pas la préparation individuelle |
| sampled_movement.h | SampledMovement/Step, convertSampledMove, rgnPrepareGroundSequenceWithSamples et MovementModel.sampled | États, sweeps de tick, coût/priorité, contact et cap de modèle rejoignent makeSampledMovement. La factory Java du modèle appelle le C natif, possède la trace et expose ses diagnostics sous caps distincts. L'hôte demeure responsable du balayage intra-tick et des effets physiques ; aucune interpolation continue n'est inventée |
| engagement.h | executionEngagement dans execution.cpp, coordination_phase.cpp/trace_proof.cpp ; C et Java P44c | Capture/observation/reçu/remaining/bounds/destruction sont [raccordés en C](build.md#retained-movement-engagement-transport) et dans la [façade Java](build.md#java-movement-engagement), avec modèle partagé, grants, diagnostics et racine du modèle hôte conservée. Le getter C++ model() fournit un emprunt en lecture au bridge, sans pointeur public Java. Garder un engagement ne prolonge jamais une autorité |
| anchor_boundary.h | MovementTrajectory.checkAnchorBoundary délègue au checkAnchorBoundary natif via le même emprunt | P44b conserve révision, subdivision, couverture, refus et quotas. Ce check de sphère sur toute la trajectoire porte sur le point de référence ; AnchorValidator Java valide toujours un état exact. Aucun des deux ne remplace une preuve de corps/contact |

Le ScopedTrajectory local au steering est retiré : la validation classique et
les phases de steering utilisent TrajectoryScope dans transport/movement, composé
avec SourceScope. Les exports steering sample/bounds consommés délèguent au même
mécanisme. La vue Java expire au retour et refuse hors thread ou pendant une
query de modèle/pose. Aucun second owner de trajectoire ou protocole de budget.

NavigationPlan.Report(status/work/phases/cost/duration) ne remplace pas les
diagnostics spécialisés. MovementPreparation.Report conserve maintenant les facts
complets de séquence et NavigationPlan.preparation les copie après admission.
MovementRefusal est le catalogue fermé commun à préparation et trajectoire,
avec tags explicites. Après les raccords individuels et des contextes de modèles
C/Java, le sampler indépendant du builder et la richesse du résultat
MovementWorld.validate des consommateurs historiques restent à auditer. Aucune absence de champ n'est déclarée
bénigne parce que les trajets existants passent. Le backlog reste **17/22**.

Le [préalable de filtres jextract](build.md#jextract-record-selection) a libéré de
la marge sans changer sa surface ni son ABI. Le raccord P44b utilise cette marge
et passe à l'ABI 18. Le backlog global reste 17/22 ; les lignes encore ouvertes
ne sont pas fermées par la qualification des trajectoires.

<a id="quota-failure-cause"></a>
## Cause des refus PMR — T172 P44b

Le contexte physique emploie une arena monotone au-dessus de QuotaResource.
Un bridge ne peut donc pas reconnaître le plafond en inspectant directement
le type de WorkContext.memory. QuotaResource::LimitExceeded dérive désormais
de std::bad_alloc et signale uniquement le dépassement de son propre plafond.
Les exceptions de l'upstream sont propagées sans conversion. Les compteurs et
flags gardent leur contrat : exhausted signifie plafond local, allocationFailed
signifie que l'upstream a levé, y compris un autre QuotaResource.

Ce choix conserve les catch de la classe standard et traverse les arenas PMR
sans ajouter de registre ou introspecter une chaîne de ressources. Alternatives
écartées : assimiler tout bad_alloc à un plafond local, ou dynamic_cast de
l'arena vers QuotaResource. Pas de changement des quotas, tailles ou algorithmes.
Le test ne constitue pas une promesse sur tout allocateur tiers qui transformerait
lui-même les exceptions.

Sources primaires indépendantes : [draft C++ PMR](https://eel.is/c++draft/mem.res.monotonic.buffer.mem)
pour l'allocation depuis l'upstream ; [Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
pour l'ownership des ressources et la libération sur erreur ;
[libc++ memory_resource](https://github.com/llvm/llvm-project/blob/main/libcxx/src/memory_resource.cpp)
comme implémentation de comparaison, sans dépendance à LLVM ni preuve déduite
pour libstdc++. Les tests locaux restent l'évidence sur nos outils.

Windows et Linux : les trois CTests rgn.quota-{limits,arenas,upstream} passent.
Ils couvrent plafond exact et libération, deux arenas imbriquées et catch de
std::bad_alloc, échec du null_memory_resource et quotas imbriqués avec attribution
des flags. Aucun binaire tiers ni campagne globale n'est créé pour ce lot.


<a id="java-movement-status"></a>
## Catalogue de statut mouvement Java — T172 P44c

MovementStatus porte les détails natifs communs aux queries de trajectoire et
aux engagements. MovementTrajectory.Query.detail utilise ce type ; l'ancien
MovementTrajectory.Detail est retiré, sans alias déprécié. UNAVAILABLE indique
l'absence de résultat natif, distincte des erreurs propres à MovementStatus.
MovementWire possède l'unique décodage des tags explicites ; aucune hypothèse
sur les ordinaux Java, aucune modification des valeurs C ou des calculs natifs.
Les cinq catégories Trajectory Java passent sur Windows/Linux avec ce catalogue.

Sources indépendantes : [draft C++ enum](https://eel.is/c++draft/dcl.enum) pour
le type natif fermé ; [Oracle Enum 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/Enum.html)
pour le rôle d'ordinal, qui ne définit pas notre protocole ;
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
pour une frontière de format explicite. Garder deux enums ou un catalogue par
façade créerait une divergence sans responsabilité distincte. La projection
rgn.support.Status demeure distincte du détail exact natif.


<a id="owned-movement-allocation"></a>
## Allocation possédée du modèle et du sampler indépendant — T172 P46

**Contexte.** Le remplacement des racines Java exige que la vraie capture native
retienne le callback et sa ressource. MovementBuilder savait déjà composer le
sampler C++, mais sa création publique utilisait seulement l'allocateur standard.
Les catalogues/profils disposaient d'une allocation bornée privée. Exposer la
taille de PoseInterpreter à JNI ou y inventer un cap créerait une seconde autorité.
Ce prérequis relève de U03/U07/U14/U25 ; la migration publique Java reste ouverte.

**Contrat.** `MovementBuilder::build(revision, sampler, memory)` accepte une
`shared_ptr<pmr::memory_resource>`. Elle alloue modèle et contrôle partagé via
l'allocateur fourni, sans changer prédiction, courbe, contraintes ou validation.
Un sampler absent sélectionne l'interpréteur existant ; un sampler présent compose
le même interpréteur avec sa vraie extension. Aucun callback n'est exécuté pendant
la création. Ressource absente, description invalide ou deux propriétaires de pose
(sampler et poseFromWorld) donnent invalidSettings avant allocation.
QuotaResource::LimitExceeded donne memoryLimit ; les autres exceptions d'allocation,
y compris celles d'un PMR personnalisé, donnent allocationFailure. Aucun modèle
n'est publié en échec et le contrat noexcept est préservé. Les build existants
conservent leur allocation standard ; le nouveau raccord JNI doit choisir la
ressource possédée explicitement, sans deviner les tailles privées.

`rgn/support/shared_resource_allocator.h` rend public le mécanisme standard déjà
utilisé par quinze propriétaires natifs. Il est déplacé, pas recopié ; ses usages
internes changent seulement d'include/qualification. Il est installé avec le SDK.
L'allocateur rebondi conserve la ressource jusqu'à la libération du dernier contrôle
faible, après destruction de l'objet. Une référence à la ressource dans le sampler
seul ne garantirait pas cette durée de vie. La ressource ne possède pas implicitement
son éventuel upstream emprunté ; celui-ci survit à toutes ses allocations. Le partage
ne synchronise pas un PMR ou des callbacks non sûrs en concurrence.

Exemple de composition C++ (réglages fournis par l'appelant, pas de cap caché) :

```cpp
auto memory = std::allocate_shared<QuotaResource>(
    std::pmr::polymorphic_allocator<QuotaResource>(&upstream), maximumModelBytes, upstream);
auto sampler = std::allocate_shared<HostPoseSampler>(
    SharedResourceAllocator<HostPoseSampler>(memory), hostProgram);
auto creation = builder.build(modelRevision, sampler, memory);
```

HostPoseSampler est l'extension de l'hôte au contrat MovementPoseSampler, pas un
comportement du kernel. Son contrôle et l'interpréteur partagent le même cap réel.
Un sampler préexistant est une dépendance partagée, dont le stockage n'est pas
recompté comme création du modèle. Le contrôleur QuotaResource et ses métadonnées
sont alloués séparément dans l'upstream fourni ; JVM, état hôte et scratch d'une
préparation relèvent de leurs propriétaires distincts. La création du modèle est
O(1) en travail et stockage natifs, hors allocateur/refcounts ; pas de nouvelle
copie de programme ou de trace. Aucun gain CPU/RSS n'est revendiqué.

**Alternatives et trois fondements indépendants relus.** sizeof privé transporté,
borne estimée, PMR local, quota global ou second interpréteur sont rejetés pour
leur couplage, durée de vie ou duplication. Un polymorphic_allocator emprunte son
PMR ; la ressource possédée évite le pointeur pendant après retour du builder.
[ISO allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create)
fonde rebinding/publication atomique sous exception ;
[Boost.SmartPtr](https://www.boost.org/doc/libs/latest/libs/smart_ptr/doc/html/smart_ptr.html)
distingue propriétaire partagé, contrôle faible et allocation ;
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html)
illustre la propriété séparée du proxy et de ses callbacks natifs. Pas de dépendance
Boost/SWIG ni code tiers ajouté. [Qualification ciblée](build.md#owned-movement-allocation).


<a id="owned-movement-selection"></a>
## Sélection de mouvements possédée, commune aux consommateurs

T172/P46, U03/U04/U07/U14/U25. Le raccord JNI ne doit pas réimplémenter
la copie des clés, patches et durées déjà assurée par la capture de configuration.
`rgn::MovementSelection` est un snapshot immuable de préparation : il partage
le catalogue et les modèles C++ réels et possède ses clés/patches/durées.
Il ne possède ni monde, ni autorité, ni budget renouvelable ; il ne résout pas
les règles physiques ou les permissions. Une sélection vide est explicite.
`configure(builder, profileRevision)` fournit des vues stables au builder commun ;
le snapshot doit vivre jusqu'à resolve/capture. Le profil publié possède ensuite
son résultat indépendamment. Une copie, y compris depuis une rvalue, conserve
un snapshot valide ; les vues empruntées restent liées à sa durée de vie.

La capture de configuration et cette sélection utilisent le même mécanisme
`navigation/detail/movement_capture.h`, extrait sans changer les calculs de
crédits, quotas ou l'ordre de capture. La réservation avant publication des vues
préserve les clés courtes SSO comme les longues. Les caps publiques portent sur
items combinés (clés + patches), octets de clés agrégés, durées et octets PMR.
Le travail est débité du budget fourni ; les refus ne publient aucun propriétaire
partiel. Coût de capture O(M + K + D) pour M items, K octets et D durées,
avec stockage nouveau O(M + K + D). Payloads hérités, compteurs de références,
contrôleur, métadonnées upstream et destruction finale sont distincts.
L'upstream survit à tous les propriétaires/références faibles ; partager un
snapshot ne rend pas une extension hôte ou un allocateur thread-safe.

Choix local fondé sur [C++ Core Guidelines, RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii),
[ISO, shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[SWIG, proxies Java/directors et ownership](https://www.swig.org/Doc4.4/Java.html)
et [Oracle JNI, références et publication](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
revérifiés avant réalisation. Les sources justifient les mécanismes, pas cette
API locale. Alternatives écartées : deuxième capture dans JNI, fausse configuration
commune pour extraire un sous-bloc, façades Java sources conservées. Ces chemins
dupliquent le protocole ou inventent des réglages. Une interface virtuelle n'ajoute
pas de substitution utile à ce snapshot de données. Les validations sémantiques
restent au résolveur existant, y compris pour une définition physique invalide
capturée telle quelle. Le catalogue peut donc contenir une clé non sélectionnée,
et figer une clé inconnue ne la rend pas exécutable.

Ce lot prépare le raccord réel sélection/profil JNI ; il ne bascule pas les
factories publiques Java et ne clôt ni P46 ni le backlog. Le prochain adaptateur
réutilise ce propriétaire et les modèles partagés avec `readPeer` commun, sans
prêt C temporaire ou conservation des façades. L'inspection de patches doit
séparer métadonnées et entrées pouvant fournir un modèle, sans propriétaire caché
à fermer. [Qualification ciblée](build.md#owned-movement-selection).

<a id="navigation-owner-qualification"></a>

## Contrats d'exécution, de ressources et d'extensions — clôture T173

U03, U05, U07, U19–U22. Les règles d'assemblage, d'ownership et de
ressources sont celles des [contrats D01–D08](navigation.md). Le builder
C++ compose une vue du monde, une configuration, un modèle de mouvement,
un service de recherche et une exécution après admission explicite.
La session conserve le graphe et son état de réparation. Une commande
et son reçu restent sous l'autorité déjà engagée pendant une réparation.

| Propriétaire | Contrat vérifié | Preuves et limites |
| --- | --- | --- |
| Monde | Le provider possède la géométrie. La vue de planning garde son identité et sa révision. L'admission compare les faits du monde courant. | [Ground public](#ground-public-t08), [Volume sparse](#volume-provider), [providers et sources hôtes](#geometry-source-parity). Les modèles de corps et les données disponibles déterminent la garantie physique. |
| Mouvement | Le modèle propose coût, durée et trajectoire. Le monde valide le balayage, les contacts et l'état complet. Les refus de callbacks restent visibles. | [Modèles hôtes](#movement-models), [corps composé](#compound-body-search), [balayage orienté](#compound-body-rotation), [préparation multi-phase](#movement-phases), [révision de gravité](#movement-gravity-revision). |
| Recherche | Les stratégies sélectionnées partagent les sources et distinguent clés, révisions, données manquantes, limites et chemin. La réparation conserve les identités et garde le monde courant distinct. | [Recherche et quotas](#recherche-et-ressources-communes-t07), [famille incrémentale](#incremental-family), [contrats de session](#snapshot-authority). Une révision sans correspondance exige une nouvelle demande. |
| Préparation et suivi | Lissage et politique de phase réutilisent le modèle et sa validation sous le budget applicable. Une étape qui refuse bloque les extensions en aval. | [Chaînes de lissage](#smoothing-chains), [validation composée](#composed-movement-validation), [registre de lissage](#java-smoothing-registry). La couverture des stratégies de steering reste un jalon distinct. |
| Navigation | Une autorité obtient l'observation, propose et attend le reçu. Un reçu inconnu garde la commande en attente. L'arrêt observé permet de repartir depuis le monde courant. | [Exécution observée](#observed-execution), [séquences et reçus](#sequence-authority), [arrêt en vol dans l'hôte de test](studio.md#free-control-native), [connecteur et révision](#stopped-connector-live-revision). |
| Ressources et configuration | Le profil résolu porte choix, provenance et plafonds. Le budget cumule le travail visité. Le scratch, la mémoire retenue et le contrôle sont comptés dans les propriétaires qui les détiennent. | [Configuration et composition](#navigation-composition), [allocation des modèles](#owned-movement-allocation), [paquets et consommateurs](build.md#binding-dsl-milestone). Les octets comptés sont ceux des contrats, avec les coûts de l'hôte et de l'allocateur explicités dans leurs mesures. |

Les cinq cas `rgn.navigation-agent-*` ont été relinkés avec les corrections
T173 et passent chacun sous Windows et Linux x64. Ils vérifient le plan et
la session en Ground et Volume avec parcours direct et détour, la restitution
des providers après fermeture, le refus de réentrance et des entrées incohérentes,
l'ouverture sous crédit exact et un crédit de moins, puis la réparation après
blocage et réouverture du monde jusqu'aux reçus physiques. Sous Linux, le banc
mesure l'ouverture à 22 crédits Ground et 10 Volume sur ses fixtures, avec
560 octets pour la demande et 768 pour le builder sur cette ABI.

Ces preuves ferment le contrat des propriétaires composés et de leurs points
d'extension dans les modèles couverts. Les garanties dimensionnelles, les
compositions de steering et la coordination multi-agent sont qualifiées
par leurs propres scénarios. [Backlog](../remaining.md),
[périmètre de test](../tools/test/DEVELOPMENT.md).
