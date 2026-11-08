# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T167 — Champ de destination partagé dans les bindings

### Contexte et exigences

[T25f](docs/kernel.md#steering-fields) qualifie la table native
de destination et son suivi sur un graphe physique. T166 expose
les échantillons hôtes locaux. U02, U05, U06, U07 et U25 demandent
aussi le partage du calcul global entre corps compatibles et
l'accès à ce service depuis C et Java.

### Décisions à éprouver

Raccorder le constructeur de DestinationField et son suivi aux
propriétaires de sources physiques Ground et Volume existants.
Partager une table immuable sous quotas, avec une vue de graphe
et des révisions explicites pour décrire les actions d'origine.
Distinguer la mémoire retenue par la table de celle de cette vue.
Préserver l'épuisement complet de la source avant publication,
les coûts d'origine et l'absence de cycle à coût nul.

Une recherche par corps répéterait le parcours du graphe. Une
grille dense imposerait sa topologie et sa mémoire. Une copie
de la source dans chaque lecteur annulerait le partage demandé.
Le lecteur fournit son observation, sa localisation compatible
et ses propres crédits, puis fait préparer le mouvement du
corps courant. La consigne nulle à la destination reste distincte
du constat d'arrivée par l'autorité.
[Dijkstra](https://doi.org/10.1007/BF01386390) ·
[Treuille et al.](https://grail.cs.washington.edu/projects/crowd-flows/78-treuille.pdf) ·
[Emerson](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter23_Crowd_Pathfinding_and_Steering_Using_Flow_Field_Tiles.pdf).

### Raccord retenu après audit

Le service C++ existe déjà : `buildDestinationField` consomme
`MovementSearchGraph`, dont les sources Ground/Volume énumèrent les arcs
entrants. Le transport possède ensemble géométrie, sampler, modèles,
source, vue physique et table ; il appelle ces services publics sans
réimplémenter leur recherche. Des handles copiés partagent ce propriétaire.
Leurs appels restent sur le thread propriétaire, sans réentrance. Les
callbacks hôtes vivent jusqu'au dernier handle ; Java doit retenir leur arena.

Les révisions source/graphe sont distinctes du monde. La destination est
l'ancre terminale canonique, sans projection implicite. L'hôte localise
explicitement chaque corps compatible ; le transport expose aussi l'état
canonique et la décision originale pour l'inspection. Une observation
actuelle et un budget par lecture produisent une préférence de vitesse,
pas une admission. La physique du lecteur reste à préparer séparément.
Le transport ne certifie pas la compatibilité de profils arbitraires.

Table, source et géométrie rapportent leurs octets séparément, avec
contrôles fixes identifiables et quotas de construction existants. Les
conversions temporaires sont bornées avant décodage. Une nouvelle API
native de planning ou une copie de graphe ferait double emploi ici.
Treuille motive le partage pour des buts communs ; Emerson distingue les
types de mouvement. Leurs modèles continus/grilles ne remplacent pas notre
graphe physique dirigé. Dijkstra motive le parcours inverse existant.
Les trois sources ci-dessus ont été revérifiées le 8 novembre ; Dijkstra
n'est accessible ici qu'en notice éditeur, pas en texte intégral. Ce
raccord ne change pas l'algorithme natif déjà qualifié T25f.

### Durées de vie et conversion Java

Une instance Java partage une petite durée de vie locale avec ses copies :
thread créateur, arena confinée de callbacks, nombre de handles et garde
commune. Le dernier close détruit le handle natif avant de fermer l'arena.
Les tableaux et structures d'entrée restent dans une arena d'appel ; les
conversions GroundWire/VolumeWire et les upcalls existants sont réutilisés.
Le partage natif demeure celui du service C, sans second graphe Java.
Les compteurs et identifiants opaques traversent le binding sans calcul de
navigation. Les crédits natifs, la mémoire temporaire native et les octets
de conversion FFM ont des limites publiques distinctes.

Une arena globale garderait les stubs indéfiniment ; une arena par copie
laisserait la source native avec des pointeurs vers la copie fermée. Une
arena partagée entre threads ne rendrait pas ce service propriétaire-thread
concurrent. Une libération par GC perdrait le moment explicite demandé.
Le coût du suivi Java est fixe par lecture, celui du parcours natif reste
celui déjà documenté ; les stubs VM et objets hôtes ne sont pas des octets
de table. La responsabilité de close reste explicite, comme AutoCloseable.
[Arena Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) ·
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html).
La troisième source décrit l'invariant de vie des callbacks FFI ; elle
n'introduit ni code Rust ni mécanisme de build supplémentaire.

### Validation et prochaine action

Le [résultat complet de T167](docs/build.md#java-shared-destination-field)
conserve contexte, choix et limites. Dix CTests passent par OS. Les cinq
catégories Java passent directement et depuis le paquet installé Windows/Linux
x64 avec FFM régénéré. Le corps bas est admis et le plus haut refusé sur
obstacle dans les deux domaines. L'action stationnaire hors destination est
refusée en translation. Formatage et nommage ciblé vérifiés ; steering
utilisateur préservé.

Committer l'unité, puis remplacer le bloc par T168 : auditer la couverture
C++/C/Java/DSL et ses manques réels avant le prochain correctif. Le backlog
global et l'objectif Codex demeurent ouverts.
