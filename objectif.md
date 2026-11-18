# Objectif RGN

Le [backlog](remaining.md) conserve la qualification et l'exigence U28
encore ouverte. Le bilan transversal de performance suit sa réalisation.

## Tâche courante — T179 — Trajet partiel explicite U28

### Contexte

Le [cahier des charges](cahier_des_charges.md) demande d'autoriser par
configuration un trajet jusqu'à un arrêt validé quand le but complet
reste inaccessible. Le résultat expose le but initial, le point d'arrêt
et la cause qui conditionne la reprise. Le [classement U27](docs/navigation.md#volume-destination-ranking-scale)
compare les destinations et conserve leur graphe pour la sélection.
U28 conserve un seul but et requiert une preuve d'arrêt du corps.

### Décision, alternatives et limites

Le résultat partiel est désactivé par défaut. Quand la politique est
active, une route complète garde la priorité. Le résultat partiel
identifie l'état complet d'arrêt et la cause signifiée par la recherche
du but. La demande originale reste lisible. Un arrêt exige un trajet
physiquement préparé et une phase de maintien immobile déclarée et
validée selon la configuration et le modèle hôte. La durée testée est
configurable. Le maintien et l'admission restent sous l'autorité du
mouvement existante.

Le premier raccord utilise les états atteints et leurs parents dans
la recherche statique partagée par A* et Dijkstra, sous la révision
capturée. Il évalue les arrêts après un échec pertinent de l'itinéraire
complet. Comparer les arrêts selon la progression vers le but dans
le repère commun, puis par coût et identifiant pour le départage.
Le profil peut limiter le progrès minimal et les causes acceptées.
L'état doit être atteignable et suffisamment avancer dans le cadre
configuré. Le noyau respecte le crédit et la mémoire restants du plan.
Les erreurs de cohérence, la péremption, l'annulation et l'épuisement
des ressources gardent leurs résultats explicites.

Prendre le sommet le plus proche ou tronquer un trajet à une frontière
ne donne aucune preuve d'arrêt physique. Relancer une recherche par
arrêt répéterait les expansions. Reprendre implicitement dès l'arrivée
au bout du préfixe contournerait l'observation et les nouvelles
révisions. La première tranche s'appuie sur les preuves déjà retenues
par le solveur. Le modèle de maintien reste un mouvement de l'hôte.
Les données manquantes doivent être distinguées d'une déconnexion
établie, y compris lorsque la source refuse le but avant la traversée.
La capacité des autres stratégies et des sessions de réparation reste
à vérifier avant d'exposer leurs options.

La première tranche vérifie l'épuisement du graphe connu avant de
sélectionner un préfixe. Les coûts des parents sont définitifs à ce point,
même avec une heuristique admissible qui rouvre certains états. Elle lit
les enregistrements existants avec un contrôle de taille fixe. Chaque
phase de maintien vérifie la collision du corps et les contacts dans
le préparateur normal. Une boîte conservatrice réduite à la position
d'arrêt prouve la translation nulle sur tout l'intervalle, avec des états
identiques aux extrémités et sans impulsion. L'arrêt est une phase de la
séquence publiée. La preuve est revérifiée sur la phase effectivement
préparée.

Sous option de couverture manquante, la traversée isole une expansion
incomplète et conserve les coûts définitifs sur le graphe des expansions
complètes. Les arcs offerts avant le refus sont écartés ensemble. La preuve
rejoue ainsi des actions que leur fournisseur peut décrire, y compris
lorsqu'il doit réénumérer leurs voisins. Accepter ces arcs provisoires
affaiblirait cette garantie. Arrêter toute la recherche masquerait les
branches couvertes, dont une peut encore atteindre le but. La traversée
conserve un indicateur de couverture, sans table ni seconde recherche.

En Volume, la disponibilité du but est vérifiée avant la construction
de la source. Un but inaccessible admissible à l'option est conservé
dans la demande et n'a aucun sommet dans le graphe. Le départ et les
jonctions déclarées conservent leur contrôle habituel. La projection du
but réutilise le transport des états de la composition et ses limites
de précision. Une projection sur le bord inventerait un état physique.
Charger une nouvelle zone ou changer de révision relève de la reprise
sur observation.
[Detour, chemin sur la topologie visitée](https://recastnav.com/classdtNavMeshQuery.html) ·
[Nav2, choix explicite sur l'espace inconnu](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/planners_plugins/configuring_navfn/) ·
[Koenig et Likhachev, adaptation aux nouvelles observations](https://aaai.org/Papers/AAAI/2002/AAAI02-072.pdf).

[Detour, finalisation partielle sur la topologie visitée](https://recastnav.com/classdtNavMeshQuery.html) ·
[OMPL, statuts distincts pour les résultats approximatifs et exacts](https://ompl.kavrakilab.org/structompl_1_1base_1_1PlannerStatus.html) ·
[Nav2, activation de la planification partielle et dernier but atteint](https://docs.nav2.org/rolling/configuration_and_development/migration_guides/kilted/Kilted/#partial-paths-from-planner-server).

La reprise native utilise le même arrêt observé et le même connecteur
physique que les redémarrages existants. Une fin de maintien confirmée
libère l'autorité et permet de capturer une preuve de reprise, distincte
de l'arrivée au but et d'une interruption appliquée. Le transfert du
plan emporte le but local et le but projeté sans retenir le graphe ou
l'ancien propriétaire. Le DSL vérifie la fraîcheur du nouvel échantillon
et la projection du but avant de créer une nouvelle recherche sous le
crédit fourni. Après un changement de révision, le connecteur reste
obligatoire. Un changement de repère qui déplacerait le but est refusé.

Déduire la reprise de la fin d'une séquence nue perdrait le motif de
l'arrêt et le but d'origine. Une relance automatique pourrait reprendre
sur des données toujours absentes ou sur une observation périmée.
La reprise reste une demande de l'application, avec un départ canonique
explicite si la composition le requiert. Les résultats partiels restent
statiques. Cette reprise n'ajoute aucune session de réparation implicite.
[Nav2, distinction du dernier point d'un résultat partiel](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/bt_plugins/actions/ComputePathThroughPoses/) ·
[MoveIt, acquisition de l'état actuel et de la scène](https://moveit.picknik.ai/main/doc/concepts/planning_scene_monitor.html) ·
[ROS REP 105, continuité et conventions des repères](https://reps.openrobotics.org/rep-0105/).

La projection Java de la politique passe par les sections du DSL. Elle
emprunte un modèle natif déjà capturé. Le résolveur conserve le partage
du modèle et la permission atomique de requête. Le rapport copie le but,
l'arrêt et la cause depuis le résultat natif. `partialStop()` capture
la preuve dans le propriétaire JNI qui sert déjà les arrêts, en
distinguant le maintien terminé de l'interruption. Copier seulement les
faits Java dans la requête permettrait d'inventer une observation validée.
`resume()` emprunte donc la preuve native et applique les mêmes contrôles
de modèle, de savoir-faire physique, de repère et de révision que le DSL
C++. La mémoire partagée du modèle et les objets JVM sont distincts du
bloc fixe du propriétaire JNI.
[Spécification JNI, références et exceptions](https://docs.oracle.com/en/java/javase/24/docs/specs/jni/design.html) ·
[C++ Core Guidelines, propriété des références partagées](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner) ·
[Nav2, métadonnées du résultat partiel](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/bt_plugins/actions/ComputePathThroughPoses/).

Studio passe le mode, le modèle et la durée du maintien au planificateur
statique. L'inspection distingue le préfixe proposé de l'arrêt confirmé.
Le bouton de reprise soumet un ordre au propriétaire existant. L'édition
valide la pose et conserve la preuve tant que le même corps arrêté peut
servir au départ. Après publication, le modèle et la durée du connecteur
sont recherchés dans le profil courant. Le but initial reste dans la
preuve et l'ouverture utilise le crédit de la nouvelle demande.

Republier le but de la scène après édition déplacerait l'intention.
Lancer la reprise automatiquement empêcherait l'utilisateur de vérifier
le nouvel état et d'autoriser le calcul. Le maintien du préfixe utilise
la préparation physique canonique. Le lissage s'applique aux résultats
complets. Le réglage partiel est incompatible avec le suivi adaptable
dans ce planificateur et n'est proposé que pour les parcours statiques.
[Nav2, résultat partiel et point effectivement atteint](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/bt_plugins/actions/ComputePathThroughPoses/) ·
[MoveIt, observation du corps et de la scène](https://moveit.picknik.ai/main/doc/concepts/planning_scene_monitor.html) ·
[ROS REP 105, continuité entre observation physique et repères](https://reps.openrobotics.org/rep-0105/).

### Validation et prochaine action

- Comparer l'absence de politique et la priorité du trajet complet sur
  un graphe qui dispose aussi d'un arrêt intermédiaire.
- Préparer un arrêt accessible malgré une destination séparée, puis
  refuser les états sans maintien validé, y compris un arrêt en Volume.
- Distinguer le but inaccessible et la couverture manquante. Exercer
  les refus d'activation, de révision et de budget avant la publication.
- Conserver le but et l'arrêt dans le DSL C++, dans la projection Java
  et dans Studio. Observer la fin physique avant toute demande de reprise.
- Mesurer les crédits, les allocations et le pic de recherche sur les
  trajets complets et partiels à différentes tailles.

Le [trajet partiel statique](docs/navigation.md#partial-static-navigation)
utilise le préparateur commun sur le graphe connu épuisé. Les tests
exercent la configuration et le maintien appliqué par l'hôte. Le plan
garde la cause du but initial et les compteurs du même budget.

Les [cas de couverture](docs/navigation.md#couverture-incomplète-avant-ou-pendant-la-recherche)
traitent le but Volume absent ou bloqué, les expansions manquantes et
le transport du but dans une composition mixte. Les tests exercent
aussi un trajet complet malgré une branche inconnue.

La [reprise native](docs/navigation.md#partial-navigation-resume)
atteint le but initial après publication d'une nouvelle révision. Les
contrats couvrent l'absence de preuve avant le reçu, le nouveau crédit,
le changement d'autorité et la conservation du but en repère mixte.

Le [DSL Java](docs/navigation.md#partial-navigation-java) expose la
politique et sa provenance, le résultat et la reprise depuis une
preuve observée. Trois scénarios et les régressions ciblées passent
sous Windows et Linux avec `-Xcheck:jni`.

Le [trajet partiel dans Studio](docs/studio.md#studio-partial-navigation)
conserve la preuve après publication de la couverture. Les cas Ground,
Volume et mixtes atteignent le but initial après une commande de reprise.
Le test d'édition conserve l'arrêt en vol et le refus de support périmé est
explicite. Le desktop et les contrats ciblés sont vérifiés sur les deux
plateformes.

Les [mesures U28](docs/navigation.md#partial-navigation-scale) comparent
le mode désactivé, le trajet complet avec option active et le trajet
partiel. Les compteurs natifs et le maintien sont vérifiés de 16 à 256
états, avec un profil CPU Linux. La projection Java est mesurée hors
instrumentation, puis inspectée avec JFR. Le même déplacement Volume
sert à comparer les frames Studio. Les catégories ciblées et les mesures
qualifient le lot. La référence transversale U07 suit cette validation.
