# Transactions de graphe et sortie d'un thread hôte

ARCH-001 / KIN-001 / REG-002, 28 octobre 2026. Qualification ciblée du propriétaire
multidomaine et des sauts Ground générés jusqu'aux ports C et Java. Aucune suite
globale, campagne Studio, CBS ou publication Maven n'est déduite de ce lot.

## 1. Refus initial conservé

Le nouveau parcours FFM termine ses 120 situations, puis le processus Java
Windows échoue avec **0xC0000374**, reproduit deux fois par Gradle. Le compteur
imprimé avant le crash n'est pas un passage. Trois diagnostics GDB réutilisent
les classes Gradle, sans second javac ni dump volumineux.

La pile s'arrête dans le destructeur de
`std::vector<const MultiDomainPlanner*>`, appelé par le nettoyage TLS du runtime
MinGW. L'objet vector lui-même est déjà rempli de `0xFEEEFEEE` : le destructeur
lit un stockage libéré. Le désassemblage distingue cet appel de la libération
ultérieure du nœud de nettoyage. L'ordre observé est compatible avec la
libération du TLS émulé avant ses destructeurs C++ ; il ne désigne pas une
erreur de route ou un acquittement accepté à tort. Le mécanisme de liste et
d'appel des destructeurs est décrit dans les [sources GCC](https://gnu.googlesource.com/gcc/+/refs/heads/devel/c%2B%2B-contracts/libstdc%2B%2B-v3/libsupc%2B%2B/atexit_thread.cc).
La preuve locale, plutôt qu'une attribution générale à tous les toolchains,
fonde le correctif.

## 2. Propriétaire et coûts

Le registre de présence appartient maintenant aux transactions existantes.
Chaque implémentation de planner possède un marqueur de deux pointeurs ; le TLS
ne contient que la tête empruntée, sans destructeur C++ ni vector alloué.
L'entrée lie ce marqueur sous le verrou récursif. Commit, rollback et exception
de préparation le retirent avant déverrouillage. Les getters gardent leur règle :
le thread écrivain voit sa proposition ; les autres voient le snapshot publié.

Pour k planners actifs dans le thread, insertion O(1), appartenance/retrait O(k),
comme la recherche/retrait précédents. Aucun callback ni allocation ajouté à
ce registre ; les coûts de checkpoints, stores et verrous sont distincts.
Le stockage auxiliaire TLS est O(1), avec deux pointeurs retenus par planner
existant. Ce transfert d'ownership ne revendique pas de gain CPU global.
L'ancien chemin concurrent de vector TLS est retiré, sans nouveau framework,
mode, réglage public ou autorité. Les cinq contrats de composition et la
publication atomique existante restent aux mêmes propriétaires.

## 3. Publication et rollback

Huit variantes combinent commit/abandon de deux planners, rôles inversés et
imbrication A→B→A. Un lecteur dans un autre thread vérifie les anciens snapshots
avant publication ; le thread écrivain voit ses propres providers. La réentrée
après retrait des marqueurs reste utilisable. Les vingt catégories historiques
de mutations sous injection d'allocation sont conservées.

Le même invariant de registrations est partagé par les trois assertions de
rollback de la fixture, avec ordre et court-circuit préservés. Sa complexité
cognitive héritée 27 est corrigée ; propriétaire et fixture passent les revues
strictes et cognitives ciblées. La fixture C passe ses deux revues directes.

## 4. Chaîne Ground jusqu'aux consommateurs

Les [24 parcours C++ par OS déjà qualifiés](../jerk-rest-overlap-20261028/README.md)
sont complétés par **24 arrivées C opaques et 24 arrivées Java FFM par OS** :
trois échelles, deux translations, deux orientations et deux sens, corps à
rayon positif. Les providers et liens sont réellement générés depuis les
triangles, sans provider factice ou accès C++ interne dans les ports.
Le nouvel agent est posé explicitement à l'ancre capturée de son parcours ;
ce choix de fixture ne relocalise pas implicitement un corps hôte existant.

Chaque port conserve 24 refus sans support, 24 supports inconnus, 24 mauvaises
poses d'atterrissage et 24 annulations. Polling et requête périmée n'acquittent
rien. L'hôte échantillonne la courbe native depuis sa pose observée, fournit
explicitement impact et support, puis acquitte ; aucun tick de mouvement
supplémentaire au tick d'acquittement. La reprise rejoint l'ancre finale au
rayon configuré, avec vitesse et accélération nulles. Le snapshot C d'action
reste lisible après destruction de l'Engine.

![Résultats C et Java retenus, par OS](journeys.png)

Arrivées à gauche ; les quatre autres colonnes sont les issues négatives
attendues. Les comptes proviennent des sorties natives/FFM et sont identiques
entre les deux OS ; ils ne mesurent pas une couverture physique universelle.

La case des sauts générés est close dans ce périmètre C++/C/Java : ce n'est pas
une garantie de collisions balistiques arbitraires, de contacts Minecraft, de
corps non sphériques ou de mutations après publication. Les fixtures restent
deux plateformes sans plafond, avec contact simulé. Ces autres obligations
restent ouvertes sous KIN-001/ARCH-001.

## 5. Exécution ciblée et preuves

Les scopes explicites `graph-publication` et `ground-actions-c` sélectionnent
seulement trois contrats natifs. Le seul main FFM est
`JavaGroundJumpJourneyTest`, choisi par `-PnativeTestMain=...` sur `nativeTest`.
L'omission garde `JavaBindingTestSuite`, qui inclut la nouvelle régression.
Le SDK et les caches Gradle de chaque OS sont réutilisés ; aucune copie de SDK.

`evidence.zip` conserve sources, commandes, revues, reçus, sorties et diagnostics
initiaux ; `qualification.json` décrit les empreintes et résultats. Le contrôle
mémoire porte sur le seul parcours C. Schéma et déclarations publiques restent
inchangés ; seul l'objet planner change dans le SDK. `verify.py --check-source`
vérifie aussi les sources courantes sélectionnées ; sans l'option, la preuve
reste datée. `storage.json` décrit la rétention et le retrait du scratch clos.
Memcheck conserve 745 056 allocations/libérations, 104 220 169 octets cumulés,
zéro retenu, erreur ou fuite. La configuration Linux interrompue
et les diagnostics statiques initiaux restent datés ; ils ne deviennent pas des
passages parce que le contrôle final réussit. La configuration WSL sur NTFS
domine le temps de retour ; aucun temps CPU de navigation n'en est déduit.

`remaining` passe à **127/222 cases cochées, 95 ouvertes**. Aucun ticket global
n'est clos ; les limites restantes restent explicites dans le suivi.
