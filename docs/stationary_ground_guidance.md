# Propositions Ground autour d'observations stationnaires

Le contrat C++ `proposeNavigationStationaryGroundRoute`, son entrée C
`rgn_navigation_stationary_ground_propose` et Java
`RGN.proposeStationaryGroundRoute` partagent un seul moteur natif. L'exposition
publique est en qualification ; elle ne constitue pas encore l'intégration
de la guidance à l'orchestrateur Studio.

## Autorité et observations

Le propriétaire fournit une observation immuable du corps contrôlable et de
chaque occupation fixe, en excluant ce corps du tableau des obstacles. Les
vitesses et accélérations doivent être exactement nulles. Une observation
inconnue ou mobile ne peut pas être déclarée stationnaire par l'adaptateur.
Le rayon de chaque sphère conservative doit contenir toutes les orientations
possibles du corps ; le décalage du centre reste explicite.

La proposition ne déplace personne. Elle ne donne aucun droit sur un corps
externe, ne remplace aucun contrôleur et ne déclare aucune arrivée. Le
propriétaire doit encore autoriser le changement de route, vérifier le read-set,
construire le mouvement sous budget, certifier corps/dynamique/séparation et
publier le groupe atomiquement. La permission Studio `allowRestedRetarget`
conserve son sens : une fin de cohorte déjà dans les régions originales.
Elle n'autorise pas cette nouvelle route hors région.

## Géométrie et refus

Le moteur commence par un chord direct. Sinon, quatre coins circonscrits par
obstacle alimentent un graphe fini de visibilité ; les coins restent dans le
plan XY observé du corps. Les deux extrémités gardent leurs coordonnées 3D.
L'oracle de terrain certifie chaque segment entièrement balayé, avec le rayon
de clearance fourni, y compris les transitions de hauteur. Le certificat de
séparation sphérique et ses deux réserves numériques sont partagés avec le
noyau physique existant.

`noPath` signifie qu'aucune proposition n'a été trouvée dans ce graphe fini.
Cela ne démontre ni une impossibilité géométrique ni une garantie de progression
universelle. Les trois stratégies CPU du routeur retenu restent sélectionnées
par la configuration incrémentale existante. Les combinaisons mode/backend
non prises en charge sont refusées explicitement, sans repli CPU.

Les stamps de terrain et contrôles coopératifs sont revérifiés avant publication.
Il n'y a ensuite aucun callback hôte. Une sortie refusée n'expose aucun préfixe ;
seul le préfixe annoncé est écrit en cas de succès. Les compteurs de travail sont
cumulatifs, même si une proposition est refusée : le propriétaire doit transmettre
les compteurs retournés pour conserver un quota partagé entre plusieurs essais.
Les compteurs Java conservent les bits unsigned64 : comparaison/affichage via
`Long.compareUnsigned`/`Long.toUnsignedString`. Le noyau refuse toujours un
dépassement du compteur machine, sans wrap ni remise à zéro.
Le port C met aussi ses compteurs à jour si un callback termine l'appel par une
exception native. Java restitue l'exception hôte originale : aucun résultat n'est
alors retourné, et la séquence de propositions doit être abandonnée plutôt que
reprise implicitement avec l'ancien compteur. Le prochain appel appartient à une
nouvelle admission décidée explicitement par le propriétaire.

## Réglages, mémoire et coûts

L'utilisateur choisit explicitement clearance, déviation des graines, nombres
de corps et de vérifications de paires. Les limites de graphe/recherche et le
backend proviennent de `NavigationIncrementalSettings` / `IncrementalConfig`.
Le flag provider-only `fineGraph` doit être désactivé : ce port ne capture pas
une grille de provider/Engine et refuse ce flag explicitement. Aucun nouveau
défaut métier ni relèvement de quota n'est ajouté. Le ledger
de routage est obligatoire ; le contrôle d'exécution utilise le même ledger
ou aucun ledger distinct. Cette compatibilité et les capacités sont vérifiées
par un contrat commun avant tout staging du transport C.

Pour B obstacles, V au plus 4B+2 nœuds et E arcs admis, la préparation dense
effectue O(V²B) visites de bornes, plus les callbacks de terrain. Les buffers
admis occupent O(V+E). Le routeur existant conserve ses propres coûts de
recherche, d'adjacence et de tri. Un chord direct requiert O(B) visites et
O(1) stockage local dans le port C++ à spans empruntés.

Le transport C capture B observations avant les callbacks et réserve K sorties
temporaires, avec K borné par la capacité de sortie, la limite de nœuds et 4B+2.
Ce supplément O(B+K) en temps et mémoire est admis au même ledger. Ainsi, même
un chord direct par C peut refuser un ledger sans place pour le staging, alors
que le port C++ n'alloue rien dans ce cas. Java borne également son transport
par cette cardinalité ; son Arena, ses valeurs copiées et les tableaux fournis
par l'appelant restent hors du ledger natif.

Ces bornes ne comprennent pas les coûts des allocateurs, callbacks, libérations
ou dépendances internes opaques des oracles. Elles ne sont pas une borne RSS
du processus. L'exposition publique ne revendique aucun gain CPU.

## Qualification en cours

Le scope `stationary-guidance-public` étend `support-consumers` avec le contrat
C11 et la suite Java FFM. Il conserve les corpus et consommateurs historiques.
Les variantes géométriques, refus/budgets, callbacks/ownership, frontières ABI
et non-régressions sont des catégories distinctes ; un passage ciblé ne ferme
pas PLAN-001, ARCH-001 ou la physique hôte arbitraire.

Le port C ABI et la FFM sont exécutés sous Linux x86_64 (GCC13 Release, ABI1.130) :
72 cas/288 points et compteurs identiques bit à bit aux ports Windows C/Java.
La publication Java locale passe. La campagne initiale conserve 50/51 contrats
passants et un timeout de garde ; cinq contrats ciblés finaux passent après
isolation des mutations, avec audit réel, fraîcheur et délai préservés.
[Qualification Linux et limites](../test/benchmarks/reports/stationary-guidance-linux-20261018/README.md).
