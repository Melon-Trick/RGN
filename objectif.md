# Objectif RGN

Le [backlog](remaining.md) conserve les 22 points qualifiés de la
refonte. Les exigences U26–U29 ouvrent quatre capacités supplémentaires
dans le [cahier des charges](cahier_des_charges.md).

## Tâche courante — T177 — Préférences de corridor U29

### Contexte

Un itinéraire physiquement valide peut être choisi pour sa durée ou
sa marge. Le choix doit influencer la recherche et rester applicable
après lissage. L'intégrateur sélectionne un mode intégré ou fournit le
sien depuis le DSL, dont le contrat est défini en C++.

### Décision, alternatives et limites

La sélection est une section atomique du profil et de la demande.
Trois calculs séparés sous `algorithms/` utilisent le temps préparé,
le déficit relatif de dégagement pondéré par ce temps, ou leur somme
avec un poids fourni. La cible de dégagement et le poids sont publics.
Un objectif personnalisé immuable peut remplacer un mode intégré dans
le DSL C++. Chaque coût est fini, non négatif et reproductible sous la
même révision. Le corps est validé avant l'appel. Le dégagement requis
pour noter un parcours doit couvrir le balayage et venir de l'hôte.
Recherche, réparation, lissage et steering conservent leurs registres
et acceptent leurs propres extensions. Le corridor utilise un objet
de score partagé avec le profil et le contrôle du lissage. Une interface
universelle de callback masquerait les différences entre score, état
de recherche, proposition de lissage et commande de steering.

Le noyau exact additionne les scores sur les mêmes arcs physiques et
rejoue chaque score après préparation. Le coût du modèle reste celui de
l'exécution. Une proposition lissée remplace la séquence seulement si
son objectif reste au moins aussi favorable. Les vues de réparation
appliquent le même contrat aux arcs. L'hôte déclare les changements de
coût dans ses lots. La topologie régionale conserve ses propres coûts
abstraits et le nouveau choix s'applique à son raffinement physique.
Une politique au lissage seul ne peut pas choisir un autre corridor.
Maximiser la marge minimale demanderait une autre forme de coût que
l'objectif additif de ce lot. Le dégagement est une préférence
en plus des validations physiques requises pour chaque mode.

[OMPL, longueur et marge](https://ompl.kavrakilab.org/optimalPlanning.html) ·
[Nav2, coûts et marges en recherche](https://arxiv.org/abs/2401.13078) ·
[Detour, requêtes de marge aux murs](https://recastnav.com/classdtNavMeshQuery.html).

### Validation et prochaine action

Les 13 catégories natives ciblées passent sous Windows et Linux. Elles vérifient
les deux routes, les poids, la durée de vie du score personnalisé dans
le DSL, l'absence de capacité hôte, le refus au lissage et le coût de
la réparation LPA*. Le [contrat natif](docs/navigation.md#corridor-route-objectives)
décrit leurs garanties.

La [référence Release](docs/navigation.md#référence-locale-avant-la-projection-du-corridor)
couvre les parcours sol et volume existants sans préférence.
Le [premier poste CPU traité](docs/kernel.md#shared-cubic-interval-complement)
se situe dans la préparation physique commune.
Le [raccord Studio](docs/studio.md#studio-corridor-preferences) expose les
trois modes et conserve le guide initial pour décision explicite lorsque
le lissage est refusé avec une préférence active. Six tests ciblés passent
sous Windows Debug et Linux. Trois passent aussi sous Windows Release.
Le score Java personnalisé utilise aussi le noyau pour le classement et le
contrôle physique. Le [banc natif croissant](docs/navigation.md#corridor-scale-benchmark)
compare des graphes de 8, 64 et 512 sections avec 512 sections au total par
série. Un chronomètre dans le pilote isole la planification du démarrage
du processus. Le coût isolé du passage JNI complète le lot.

Dans Studio, le modèle borne la référence pour toute la phase. L'hôte
élargit cette borne au corps, y compris l'enveloppe orientée si le
modèle utilise le lacet. La plus petite séparation avec les obstacles
et les faces du domaine est arrondie vers le bas. Les supports Ground
sont des contacts autorisés. Une scène régionale avec frontière ancrée
peut manquer de géométrie au-delà de sa fenêtre et rapporte alors une
couverture manquante.

La norme maximale des écarts de boîte fournit une borne inférieure
euclidienne sans racine carrée. Un parcours courbe ou un corps composé
peut recevoir une valeur pessimiste. Tester seulement les extrémités
laisserait échapper un obstacle intérieur. Affiner systématiquement
les intervalles ajouterait du travail à chaque arc. Le premier raccord
emploie un balayage borné de la scène publiée et une comparaison des
coûts sur les scénarios Studio existants.
[Pan, Chitta et Manocha, requêtes de proximité continues](https://gamma.cs.unc.edu/FCL/fcl_docs/webpage/pdfs/fcl_icra2012.pdf) ·
[Pharr, Jakob et Humphreys, boîtes englobantes](https://www.pbr-book.org/4ed/Geometry_and_Transformations/Bounding_Boxes) ·
[Goldberg, erreurs d'arrondi](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html).

La projection intégrée utilise une valeur typée dans les couches
commune, profil et demande. JNI traduit le mode et ses deux scalaires
vers la sélection native et restitue la provenance calculée par C++.
Le contrôle d'autorisation précède le décodage. Le coût de conversion
est borné par section, hors JVM et résolution native. Le calcul intégré
des arcs s'exécute en C++. Un ordinal Java rendrait les
correspondances dépendantes de l'ordre de l'enum. Un calcul Java
dupliquerait la validation et le classement déjà possédés par C++.
[Spécification JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[C++ Core Guidelines, interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-interfaces) ·
[SWIG, représentation des enums Java](https://swig.org/Doc4.3/Java.html#Java_proper_java_enums).

Les contrats Java de composition, de demande et de compatibilité JNI
passent sous Windows.
Les modes intégrés couvrent héritage, remplacement par une demande
autorisée, collisions de sections, refus de valeur et ouverture
physique avec le mode rapide. Les modes de marge exigent un hôte capable
de décrire le dégagement.

Le score natif et la mesure de dégagement empruntent la même vue de
trajectoire que la validation, après préparation physique. Les requêtes
sur des sous-intervalles conservent le crédit et l’allocateur de l’appel.
Un échec ignoré demeure observable. JNI capture le fournisseur facultatif
sur le monde de planning et ouvre une vue limitée à chaque rappel.
Un monde dépourvu du fournisseur conserve le refus de capacité. Le mode
rapide ne crée aucune vue et n’appelle pas le fournisseur. Passer une
seule boîte empêcherait l’hôte d’affiner les bornes, tandis que publier
le modèle donnerait accès à la prédiction au lieu d’une observation
bornée. Une mesure de la référence doit être élargie par l’hôte au corps
et à sa pose pour constituer une vraie mesure de dégagement.
[Spécification JNI, références et exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#global-and-local-references) ·
[C++ Core Guidelines, séparation des interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-interfaces) ·
[FCL, requêtes continues et séparation](https://gamma.cs.unc.edu/FCL/fcl_docs/webpage/pdfs/fcl_icra2012.pdf).

Les quatre contrats Java ciblés (composition, sections, profil de demande
et compatibilité) passent sous Windows avec JNI 116. La mesure change le
trajet effectivement préparé sur la scène sol et les refus empêchent la
publication. Sept régressions du noyau et six cas Studio ciblés passent
sous Windows avec la trajectoire partagée.
Les sept régressions du noyau passent aussi sous Linux en recompilant les
unités concernées avec la base configurée et en réutilisant son archive.

La sélection Java reprend la variante C++ à deux branches. Le descripteur
intégré reste une valeur, le descripteur personnalisé possède un scorer. La
conversion n’installe qu’un adaptateur immuable par déclaration admise et
partage cet adaptateur entre les configurations de recherche et de réparation.
Le plafond d’entrée borne séparément les nouveaux contrôles de score et la
conversion temporaire. Les captures déjà partagées, la JVM et les données
privées du callback restent des propriétaires distincts. Un registre de noms
ajouterait du stockage et une résolution pour un choix déjà possédé par le
profil. Une stratégie Java de recherche entière risquerait de modifier la
préparation ou le classement. Le callback limité à une phase réemploie la
trajectoire native et son quota. La somme et le contrôle après lissage restent
dans le noyau. Un callback mutable doit respecter la reproductibilité exigée
à révisions identiques.
[Spécification JNI, propriété des références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#global-and-local-references) ·
[C++ Core Guidelines, partage de propriété](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptr) ·
[OMPL, objectif de coût par mouvement](https://ompl.kavrakilab.org/classompl_1_1base_1_1OptimizationObjective.html).

Les quatre contrats Java ciblés passent aussi avec JNI 117, sous Windows
et sous Linux avec `-Xcheck:jni`. Le test au sol compare le parcours rapide
au parcours personnalisé après fermeture des profils. Il vérifie aussi
l'identité de l'objectif côté réparation et le refus des limites, valeurs
et exceptions invalides. Les tests Linux réemploient les classes du JAR
117 avec une bibliothèque temporaire recompilée sous WSL.

Qualifier cinq catégories ciblées. Vérifier le choix et la provenance du
mode, la durée de vie et les erreurs du callback Java, le refus de lissage
en cas de dégradation du score, les vrais parcours Studio et le coût à
échelle croissante. Suivre le [protocole de mesure](cahier_des_charges.md#5-ressources-mesures-et-critères-dacceptation).
Comparer les parcours existants avec la préférence désactivée et mesurer
le coût ajouté en l'activant. Isoler les appels et allocations JNI et le
temps de frame. Profiler avec FlameGraph les postes dominants et confirmer
les gains hors instrumentation.
