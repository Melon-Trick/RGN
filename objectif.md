# Objectif RGN

Le [backlog](remaining.md) conserve les qualifications et les exigences
U27 et U28 encore ouvertes. Le bilan transversal de performance reste
dans cet objectif Codex après leur réalisation.

## Tâche courante — T178 — Sélection de destinations U27

### Contexte

Le [cahier des charges](cahier_des_charges.md) demande de filtrer et comparer
des positions candidates à partir de leur accessibilité physique, du coût
du trajet et des observations applicatives. La demande conserve le profil,
la géométrie, les mouvements de l'hôte et les budgets communs. Le résultat
de classement permet de choisir une destination avant d'engager le mouvement.

### Décision, alternatives et limites

La première tranche native partage la file et la relaxation du Dijkstra
existant. Elle part d'un état physique canonique unique et relève le coût
d'une cible lorsque sa distance devient définitive. Le calcul emploie les
arcs dirigés de `MovementSearchGraph`, avec la préparation physique et la
préférence de corridor déjà sélectionnées. Les coûts nuls restent admis.
Le service termine quand toutes les cibles admises ont une distance
définitive ou quand la frontière est épuisée.

L'application fournit des observations immuables pour la révision de la
demande. Elles peuvent exclure une cible ou ajouter un coût terminal explicite,
fini, non négatif et dans l'unité de l'objectif de la recherche. Le coût de
trajet et l'apport de l'application sont exposés séparément. Le classement
additionne les deux avec les coûts exacts utilisés par le noyau et départage
les égalités par l'identifiant stable du candidat. Les observations
applicatives ne modifient ni les arcs physiques ni les capacités du corps.

Le résultat distingue l'exclusion applicative, l'absence d'une cible et
l'inaccessibilité constatée sur un graphe couvert. Manque de données, révision
périmée et limites de travail ou de mémoire interrompent explicitement le
classement. L'opération utilise les quotas existants. Ses données propres
sont bornées par le nombre de candidats et partagent la recherche entre
toutes les cibles. La première tranche prend des états canoniques.
La composition raccordera les positions aux sources Ground, Volume et
mixtes sous leurs règles de couverture. La préparation du parcours choisi
et son admission restent sous les propriétaires existants.

Le service natif reçoit un tampon par requête, de taille égale au nombre
de candidats ou plus grand. Il publie le classement en une copie une fois
la révision et les crédits vérifiés. Le travail du tri, des recherches par
identifiant et de la copie est débité du budget de la requête. Une ressource
PMR commune couvre le tri, le graphe exploré et les coefficients exacts
jusqu'à la publication. L'origine est un état canonique de l'agent. Le
trajet vide confirme seulement qu'il occupe déjà cet état.

Répéter A* par cible revisiterait les arcs communs et répéterait les
validations hôtes. Un champ inverse sert plusieurs origines pour une même
destination. Un arbre complet conserve des données inutiles une fois les
coûts demandés connus. La recherche partagée se limite au modèle d'état
disponible et à son coût additif. Une décision qui dépend de l'histoire du
trajet nécessite que celle-ci soit représentée dans l'état ou par un autre
contrat. L'itinéraire partiel et sa reprise relèvent de U28.

Le DSL reçoit des états complets dans le repère du domaine. La préparation
ajoute seulement les candidats admissibles à sa table d'ancrages. Une
position Volume hors de la fenêtre ou dans une feuille connue bloquée est
absente. La couverture inconnue refuse le classement. Ground garde le
sampler et les conditions physiques de chaque mouvement. L'état complet
égal à l'origine dans le même domaine conserve l'ID de l'origine.

Le classement rend ses lignes et garde la source générée jusqu'à la
sélection d'un candidat accessible. L'ouverture transfère cette source
au plan statique existant, avec la stratégie du profil et le même budget
de travail. Elle revalide les révisions du monde et de la source. Retenir
la file et tous les parents de Dijkstra accroîtrait la mémoire entre les
deux appels. Reconstruire un graphe à deux ancrages pourrait perdre une
étape intermédiaire utilisée pendant le classement. Le plan recherche
un chemin vers la destination choisie sur la topologie réellement comparée.
[Detour, réutilisation des états explorés](https://recastnav.com/classdtNavMeshQuery.html) ·
[OMPL, identité des sommets et durée de vie du graphe](https://ompl.kavrakilab.org/classompl_1_1base_1_1PlannerData.html) ·
[C++ Core Guidelines, partage de propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptr).

La projection Java transmet un tableau de candidats sous le quota
d'entrée et conserve le résultat comme une liste immuable. JNI réserve
les lignes dans le graphe de sortie d'un seul appel, puis recycle ses
références locales par entrée. Le propriétaire natif du classement
prépare la mémoire et les crédits du futur plan. La sélection réussie
transfère ce propriétaire au plan ordinaire. La fermeture de la requête
ou de la vue de classement ne peut donc pas invalider le plan transféré.
Un appel par ligne ajouterait des franchissements. Une reconstruction
Java perdrait l'identité des ancrages et la vérification physique.
La copie d'entrée et la publication débitent le même budget que le
noyau. Les objets JVM et les contrôles fixes sont comptés séparément
des octets PMR.
[Spécification JNI, durée de vie des références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#global-and-local-references) ·
[Android NDK, volume de conversion et appels JNI](https://developer.android.com/ndk/guides/jni-tips#general-tips) ·
[C++ Core Guidelines, transfert de propriété unique](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-unique).

[Dijkstra, coûts minimaux et relaxation](https://doi.org/10.1007/BF01386390) ·
[Boost Graph, événement de sommet extrait](https://github.com/boostorg/graph/blob/develop/include/boost/graph/dijkstra_shortest_paths.hpp) ·
[OMPL, coûts additifs et objectifs composés](https://ompl.kavrakilab.org/optimalPlanning.html).

### Validation et prochaine action

- Comparer chaque coût établi à une recherche indépendante sur la même
  révision, y compris arcs orientés, coûts nuls et égalités.
- Exercer le filtre hôte et le coût terminal sans modifier la faisabilité.
- Distinguer l'absence, la déconnexion couverte et les données manquantes
  ou périmées.
- Vérifier temps de travail, mémoire bornée, identité des cibles et résultat
  cohérent en cas d'épuisement d'un quota.
- Vérifier le raccord des positions sur les domaines physiques puis les
  consommateurs DSL C++, Java et Studio. Comparer le travail et la mémoire
  pour plusieurs destinations à des recherches indépendantes.

Le [classement canonique natif](docs/navigation.md#canonical-destination-ranking)
dispose de quatre catégories ciblées et de leurs régressions directes.
La comparaison Ground/Volume conserve les coûts des trois recherches
indépendantes avec moins de crédits et un surcroît mesuré de mémoire PMR.

Le [terminal de classement du DSL](docs/navigation.md#ranked-navigation-destinations)
ouvre la sélection sur le graphe généré, y compris lorsqu'un autre
candidat sert d'étape intermédiaire. Les tests ciblés valident les
ancrages directs et mixtes, la couverture, les révisions et les quotas.
La [projection Java](docs/navigation.md#ranked-destinations-java)
rend les lignes et transfère le plan natif en gardant son quota.
Le [consommateur Studio](docs/studio.md#studio-ranked-destinations)
présente trois cibles locales et prépare la sélection au moyen du plan
partagé. Il reprend la géométrie immuable de la scène et emploie les
jonctions mixtes dans les deux sens. Les quatre catégories ciblées et
les treize régressions directes passent sous Windows Debug.

Mesurer le coût croissant des ancrages de Volume avec plusieurs
destinations par feuille avant de qualifier U27.
