# Dette technique suivie

## ARCH-001 — Finir la séparation sémantique Navigation / Planning

Statut : ouvert. Les cinq racines publiques et d'implémentation existent, mais cela ne prouve
pas à lui seul que chaque responsabilité a migré.

Progrès du lot `planning-boundary` :

- la recherche, la composition, le stockage transactionnel et le raccordement du graphe de providers
  sont déplacés dans `native/src/planning/multi_domain` avec leurs headers publics et privés ;
- `planning/core/i_navigation_provider.h` porte le contrat de requête ; l'adaptateur SVO concret reste
  dans `navigation/providers/volume_navigation_provider.h`. Aucun nouveau type abstrait n'est ajouté ;
- les tests `multi-domain` et `motion-route` sont liés aux objets de leurs kernels sans l'agrégat
  produit ni les adaptateurs de navigation ; le validateur refuse les anciens chemins publics.

Le lot `ground-stream-boundary` déplace le lifecycle de `GroundNavigationStream` dans
`engine/streaming/ground` : capture/cache des tuiles, jobs, raffinement et publication.
`navigation/ground/topology` ne produit que des connexions géométriques, sans accès au planner.
La publication est une méthode privée de l'état existant, commune au build initial et au raffinement.
Validation : 58 tests natifs complets, 50 sans Ground/avoidance, bindings Java Linux/Windows,
6 tests d'intégration Minecraft et test isolé des portails sous Valgrind sans erreur ni fuite.
Cela ne ferme pas l'ensemble d'ARCH-001.

Preuves des responsabilités encore à séparer :

- le générateur de links cinématiques de `navigation/providers` modifie directement ce planner.

La migration doit séparer les données et leur génération des opérations sur le graphe de recherche,
puis déplacer les propriétaires réels avec leurs dépendances CMake. Un déplacement de fichiers
laissant les mêmes couplages n'est pas une fermeture. Les routes, portails continus, actions,
annulations et transactions doivent conserver leurs tests et résultats.

La dépendance inutile Motion → Providers est retirée dans le lot `motion-boundary` : Motion
consomme le contrat de route de Planning. Le test `motion-route` se lie uniquement avec Foundation,
World, Planning et Motion pour rendre toute réintroduction de symboles providers/Engine visible.
Cela ferme cette dépendance particulière, pas ARCH-001 dans son ensemble.

Ce registre décrit des défauts constatés et leurs critères de résolution. Il complète
[`strat.md`](strat.md), sans remplacer les contrats du code ni les tests. Ce n'est pas un audit
exhaustif : l'absence d'une entrée ne prouve pas l'absence de dette.

## PUB-001 — Rollback de publication Ground et échec du raffinement

Statut : ouvert. Le regroupement des écritures dans `MultiDomainPlanner::GraphTransaction`
empêche les lecteurs de voir les étapes intermédiaires normales ; ce n'est pas un rollback.
Dans `engine/streaming/ground/ground_navigation_stream.cpp`, une suppression/remplacement peut
être suivi d'un retour `publicationFailed`. Le destructeur de transaction publie alors les mutations
déjà effectuées. Une exception d'allocation pendant la génération/publication des portails peut
aussi survenir après des remplacements de tuiles. Dans le job de raffinement, cette phase n'est pas
protégée par les handlers qui entourent seulement la construction des tuiles.

Le lot de séparation géométrie/publication ne prétend pas résoudre cela. Il faut préparer les
mutations dans un état privé, conserver le dernier état complet en cas d'échec et publier seulement
après validation de toutes les opérations. Une erreur du job doit devenir un diagnostic observable,
pas une exception non interceptée dans `std::jthread`. Les tests de fermeture doivent injecter des
échecs après la première mutation, pendant la création des portails et lors du raffinement ; vérifier
la conservation des routes/révisions, l'absence de transition pendante et la libération des leases.

## SEM-001 — Sémantique de navigation fermée et imposée par le kernel

- **Statut : ouverte**, constat vérifié le 5 septembre 2026.
- **Priorité : haute** pour l'extensibilité du framework ; pas une preuve de bug de pathfinding.
- **Périmètre :** catégories des zones, métadonnées, filtrage sémantique et exposition publique.

### Preuves dans le code

- [`navigation_semantic.h`](native/include/beyond_the_stars/planning/semantic/navigation_semantic.h)
  définit `NavSemantic` comme un enum fermé (`door`, `stairs`, `water`, `road`, `air`, `vent`,
  `cover`, `danger`, `restricted`). `NavAreaMetadata` porte une seule catégorie.
- [`navigation_semantic.cpp`](native/src/planning/semantic/navigation_semantic.cpp) limite
  explicitement `NavAreaMetadata::valid()` aux valeurs allant jusqu'à `NavSemantic::restricted`.
  Une catégorie propre à un intégrateur n'est donc pas admise par ce contrat.
- `semanticBit()` et `NavigationSemanticPolicySettings::allowedSemanticsMask` encodent les
  catégories dans un masque public de 32 bits.
- Le vocabulaire mélange des objets (`door`), des milieux (`water`) et des propriétés (`danger`).
  Une zone pouvant être à la fois aquatique et dangereuse, une catégorie unique ne représente
  pas directement cette composition. `userData` ne fournit pas un contrat sémantique typé.

### Direction retenue, à implémenter et valider

Le kernel doit manipuler des identifiants sémantiques typés et extensibles fournis par
l'intégrateur. Les noms prédéfinis peuvent rester des constantes facultatives, mais ne doivent
pas définir la liste exhaustive des catégories acceptées. Séparer les étiquettes descriptives,
les restrictions, les coûts et les actions ; préciser les règles de composition et de priorité.

Le stockage interne peut rester compact. Un masque optimisé ou un index local ne doit cependant
pas imposer sa capacité ou son numérotage aux identités publiques. Ne pas remplacer cet enum par
des chaînes allouées ou un registre recherché à chaque expansion du pathfinder.

### Critères de fermeture

1. Une application définit des catégories sans modifier ni recompiler le kernel.
2. Une zone peut combiner des étiquettes orthogonales, avec une politique de filtrage et de coût
   explicite, déterministe et testée.
3. Identités inconnues, doublons, collisions éventuelles et limites de ressources ont un
   comportement documenté ; aucune dépendance à l'ordre implicite d'un enum public.
4. Les contrats C++ et leur exposition C/Java prévue sont alignés, sans dupliquer la logique
   de résolution dans les bindings.
5. Les tests couvrent les catégories personnalisées, les combinaisons, les zones superposées,
   les priorités, les restrictions et les coûts. Les consommateurs de l'ancien contrat migrent.
6. Temps et mémoire du filtrage sont mesurés avant/après sur les mêmes scénarios ; aucune
   allocation par expansion n'est introduite par cette extensibilité.

**Ne pas clôturer cette entrée sur un renommage, l'ajout de quelques valeurs d'enum ou la seule
création de ce document.**
