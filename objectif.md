# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T143 — Suivi orienté et évitement dans le profil commun

### Contexte et exigences

U19, U22, U23 et U25 demandent une composition de steering paramétrable,
le pilotage du regard et le même contrôle côté Java.
[T142](docs/build.md#incremental-navigation-profile) raccorde les sessions
Ground et Volume au profil natif, qui possède déjà le suivi linéaire.
Les ouvertures directes des planners portent les axes orientés, les
requêtes hôte de pose et les réglages d'évitement dans un même objet.
La chaîne résolue doit conserver la maîtrise de ces capacités.

### Décisions à éprouver

Séparer les réglages immuables de suivi orienté et d'évitement des
observations et callbacks liés à un corps et à une ouverture.
Auditer comment la preuve de pose et la révision de modèle restent
cohérentes depuis le catalogue jusqu'à l'admission et à l'exécution.
Évaluer le partage des axes et poids déjà détenus par la configuration.
Le transport direct crée aujourd'hui un `PoseInterpreter` par modèle,
qui possède un `HostPoseSampler` contenant des pointeurs hôte.
Le catalogue résolu crée ses modèles avant l'ouverture. Comparer un
service de pose fourni par le monde à une liaison de programmes
immuables au niveau des entrées du catalogue. Une arène de tentative
ne peut pas devenir la durée de vie d'un modèle partagé.
Le noyau retient le service du monde pour les déclarations qui
l'activent. L'échantillonnage utilise la vue physique déjà contrôlée
par la tentative. Les programmes autonomes et l'interpréteur avec
sampler propre gardent leur contrat. Une déclaration qui demande la
pose au monde refuse la combinaison avec un sampler propre.
Le choix évite de dupliquer un modèle par ouverture et de conserver
une fermeture Java dans le catalogue. Un programme autonome reste
adapté lorsqu'il possède toutes ses données et peut rejouer la pose
indépendamment de l'hôte.
L'installation des callbacks doit respecter la durée de vie de
l'instantané de planning et celle du validateur du monde courant.
Une permission d'évitement ne vaut que pour l'observation et le repère
qui ont été contrôlés.

Le raccord statique Ground et Volume résout les axes, les poids, les
limites d'évitement et la révision du repère à la création du profil.
Chaque déclaration sélectionne explicitement le service de pose du
monde. L'ouverture lie les callbacks au monde physique fixe du plan et
contrôle leur repère avant les requêtes de géométrie. Le propriétaire
d'exécution et les permissions restent ceux du suivi existant.
L'API directe et la chaîne Java partagent cette ouverture native.

Comparer à une reconstruction de toutes les options par tentative.
Elle conserverait l'API directe mais multiplierait les validations et
ferait dépendre la politique de la durée de vie des callbacks.
Étudier un transport additif autour du contrat de suivi existant,
avec refus explicite des combinaisons de corps, pose ou repère non
prises en charge. Écarter l'instanciation d'une deuxième autorité.
[Reynolds, séparation entre steering et locomotion](https://www.red3d.com/cwr/steer/) ·
[Van den Berg et al., hypothèses de l'évitement réciproque](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Oracle, propriété et confinement FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Le socle C++ ajoute `poseFromWorld` et propage la requête de pose
dans les vues de préparation orientée. Les contrats ciblés vérifient
le partage d'un modèle entre deux mondes, la révision, les extrémités,
le coût sous quota et l'appel au monde courant lors du suivi.
Ils passent sous Windows et Linux, ainsi que les régressions
des ouvertures directes C et Java.
[Contrat de pose du noyau](docs/kernel.md#world-pose-program).

Le transport statique sépare la politique et la liaison des callbacks.
La suite Java exerce deux ouvertures d'un profil Ground, la fermeture
du profil avant l'admission, l'arrivée, le refus physique et trois
refus à l'ouverture. Elle couvre aussi le suivi prédictif Volume et
une preuve d'évitement pour un plan Ground issu du profil.
[Transport statique et résultats](docs/build.md#resolved-oriented-following).

Examiner la création et le remplacement des instantanés de session
avant de lier les requêtes de pose à leur arène.
Le descripteur C de pose directe ne porte pas la révision du monde.
L'entrée du profil doit identifier la vue qui répond, ou lier un
sampler distinct à chaque instantané adopté. Ne pas utiliser le
callback du monde courant comme preuve de l'instantané sans contrat
explicite de rejeu.
Qualifier un changement de regard avec translation, un obstacle
ou voisin, un refus sur observation de pose ou révision invalide,
un quota insuffisant et un arrêt après perte de la preuve.
Rejouer uniquement les contrats de suivi et sessions concernés et
comparer l'observation des clients C++ et Java. Suivre séparément
les opérateurs du DSL et les sessions mixtes dans le backlog.
