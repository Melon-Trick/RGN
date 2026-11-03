# Kernel commun — géométrie (T06)

## Contexte et réalisation

L'utilisateur a approuvé [les contrats de navigation](navigation.md), puis demandé
un produit unifié. Le premier composant commun est la géométrie : un seul header
public `rgn/world/geometry.h` et son implémentation sous `src/world`.
`RGN::Kernel` est désormais une bibliothèque statique C++20 réelle, partagée par
ses consommateurs ; aucune bibliothèque par helper ou copie dans Studio.

Ce lot livre des **valeurs et enveloppes**, pas encore de navigation, collision
continue, génération Ground/SVO, A*, mouvement, steering ou coordination.
La prochaine tranche porte les ressources et la recherche communes.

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
