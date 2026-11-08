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

Pour les sessions Ground et Volume, rattacher le sampler et le
validateur de planning au même instantané, dont la révision vient de
la demande ou de la réparation. La liaison C++ conserve un descripteur
de pose par monde physique. Java prépare une arène pour le nouvel
instantané et la transfère au propriétaire uniquement à l'adoption.
Le suivi, la résolution de phase et son échantillonnage restent dans
l'arène du monde courant jusqu'à la destruction de la session.
Une liaison unique à la durée de vie du profil ou un callback de
pose courant réutilisé pour rejouer le planning introduirait un
risque d'accès hors durée de vie ou de preuve fondée sur une autre
révision. La séparation conserve l'autorité existante et demande à
l'hôte un sampler pour chaque instantané. Les sources et limites de
ce choix figurent ci-dessus.

Les deux sessions sont raccordées et qualifiées sous Windows et Linux avec les
[contrats Java et natifs ciblés](docs/build.md#resolved-oriented-session).
L'adoption, les refus, le nouveau sampler et la publication du monde
courant précèdent l'arrivée observée. La comparaison C++ et Java du
regard avec translation et du retrait de preuve sous une autorité
engagée reste ouverte.
Les opérateurs du DSL et les sessions mixtes restent suivis séparément
dans le backlog.

Pour le plan mixte, le classificateur reçoit les bornes locales du
Volume. La source jointe convertit déjà les états des phases vers le
monde avant leur préparation. Le même binding orienté couvre donc
les poses, le steering et la validation physique du trajet complet.
Les identifiants de pose restent des données de l'hôte. Un binding
par domaine imposerait une conversion et une autorité supplémentaire
aux transferts. Les transferts du modèle restent des phases prescrites
et l'évitement conserve les permissions et les preuves existantes.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/) ·
[ROS REP-103, repères et conventions](https://www.ros.org/reps/rep-0103.html) ·
[Van den Berg et al., évitement réciproque](https://gamma-web.iacs.umd.edu/ORCA/).

Le [plan mixte orienté](docs/build.md#resolved-oriented-mixed) passe
sous Windows et Linux dans trois repères, jusqu'à l'arrivée avec les poses
prescrites des deux transferts. Les régressions C, de steering et de
parité mixte non orientée passent.

Pour la parité orientée, étendre le corpus Ground déjà commun à C++
et Java. Les deux hôtes doivent produire indépendamment les mêmes
observations, comparer la pose et la vitesse proposées puis appliquées,
et vérifier l'arrêt et la libération après perte de la preuve. Garder
les identifiants, les unités et la quantification du corpus existant.
