# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T23a : premier hôte Minecraft Ground

### Contexte et exigences

Le premier hôte de jeu demandé est Minecraft. Le [parcours Ground
C et Java](docs/build.md#java-ground-execution) a vérifié la commande
et son règlement sous un hôte de test indépendant. Cette tâche doit
qualifier le raccord avec un serveur Minecraft réel. U02, U03, U07,
U19–U22 gardent le corps, le monde, les observations et les effets
chez l'hôte. Le module Java et le kernel restent génériques.

### P01 — Qualifier un hôte de test sur serveur

Examiner une version Minecraft 26.1+ sur Java 25 et les interfaces
Paper et Fabric avant de choisir le banc. Paper permet d'observer
l'entité et les formes de collision depuis le thread serveur.
Fabric donne accès à d'autres points d'injection de tick au prix
d'un raccord propre au mod et à sa version. Vérifier la disponibilité
d'un serveur et de l'API compatibles, les unités de position et
vitesse, la phase de lecture du tick et les limites des formes
accessibles. La première qualification garde un périmètre explicite
de chunks chargés et un corps contrôlé dont le serveur reste propriétaire
de la physique. La mise en place du banc est une action de développement.
[Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1) ·
[Paper, scheduler](https://docs.papermc.io/paper/dev/scheduler/) ·
[Paper, entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html) ·
[Fabric, événements](https://docs.fabricmc.net/develop/events)

### P02 — Paper 26.1.2 build 74 dans un banc isolé

Retenir Paper pour accéder à l'entité, aux formes de collision et
aux deux extrémités du tick sur le thread serveur. Fabric reste une
alternative pour contrôler une autre phase de la simulation. Le
banc est sous `modules/rgn-java/src/integration/minecraft`, avec
l'avis de droits de `modules/LICENSE`. L'API Paper vient des
bibliothèques du serveur épinglé. Le banc dépend du JAR et du
binaire RGN déjà construits. Les artefacts de test restent dans
`build/gradle/validation/minecraft-ground`. Le lancement exige
une acceptation Minecraft fournie explicitement pour ce serveur.

Le banc lit la hitbox du corps, les formes des blocs et l'état
observé de l'entité. Les supports du premier corpus sont des
blocs entiers sur un plan horizontal. Le domaine doit être
chargé avant la capture. Les obstacles sont traités séparément
du support. L'hôte relit le domaine avant les effets. Les
coordonnées sont en blocs et l'horloge en ticks, avec les
vitesses par tick. Une commande de vitesse est appliquée en
début de tick et le résultat lu à la fin. Le reçu conserve la
position lue et la vitesse moyenne déduite du déplacement
observé. La vitesse interne Paper est relevée au repos.

L'essai place une entité de test dans une arène fermée. Les
scènes visent l'arrivée, le refus sous obstacle et l'arrêt
après un déplacement. L'écriture directe de la position
contournerait la collision du serveur. Un chemin Bukkit
recalculerait la navigation déjà fournie par le kernel.
[Paper, entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html) ·
[Paper, formes](https://jd.papermc.io/paper/26.1.2/org/bukkit/util/VoxelShape.html) ·
[Paper, début de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickStartEvent.html) ·
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Fabric, événements](https://docs.fabricmc.net/develop/events) ·
[Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1)

### P03 — Vérifier le protocole de tick hors serveur

Isoler l'enchaînement commande, effet et observation dans le banc.
Paper fournit les lectures du corps et applique la vitesse sur son
thread. Le même enchaînement peut être testé avec une horloge et un
corps déterministes. Un début de tick inattendu refuse avant effet.
Une lecture incomplète après l'envoi garde la séquence et l'autorité
en attente. Une observation valide du même tick peut la régler.

Un test limité aux formes ne couvre pas la jonction ni l'arrêt.
Un deuxième pilote réservé aux tests risquerait de reproduire les
résultats attendus sans exercer le code du plugin. Le banc délégué
réutilise la séquence, les commandes et les reçus du noyau. Les
valeurs de simulation du corps de test ne qualifient que ce corpus.
[Paper, début de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickStartEvent.html) ·
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[PhysX, lecture après simulation](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html) ·
[ROS 2 Actions, suivi des résultats](https://design.ros2.org/articles/actions.html)

### P04 — Préparer le cache Paper sans démarrer le jeu

Placer le JAR Mojang épinglé dans un cache partagé du banc et
vérifier sa taille et son SHA-256 avant d'appeler Paperclip en
mode `paperclip.patchonly`. Le bytecode du build 74 confirme
la sortie avant l'appel à la classe principale du jeu. Vérifier
ensuite les empreintes des versions et des bibliothèques que
Paperclip déclare. Le dossier du serveur garde son contrôle
d'acceptation distinct. Son démarrage réutilise ce cache.

Le téléchargement implicite au premier démarrage rendrait le
résultat dépendant du réseau et de la confiance TLS du JDK.
Une distribution assemblée à part du lanceur multiplierait les
artefacts à maintenir. Le cache reste dans l'arbre de validation
et la préparation est une action explicite.

Le bytecode du build 74 confirme les mêmes numéros aux deux
bornes du tick et l'activation à distance des entités de
catégorie MISC. Le banc, sans joueur, désactive cette limitation
dans son propre `spigot.yml` et active explicitement les ticks
du corps d'essai. La vérification reste locale au plugin épinglé.
[Paperclip](https://raw.githubusercontent.com/PaperMC/Paperclip/main/java17/src/main/java/io/papermc/paperclip/Paperclip.java) ·
[Manifeste Mojang 26.1.2](https://piston-meta.mojang.com/v1/packages/4e49d699db7dba839226d0ed1fcf36c465c2edbe/26.1.2.json) ·
[Python, subprocess](https://docs.python.org/3/library/subprocess.html) ·
[Configuration Spigot dans Paper](https://docs.papermc.io/paper/reference/spigot-configuration/)

### P05 — Isoler l'effet de la hitbox sur le trajet

Passer deux boîtes Paper exprimées dans le monde par la même
conversion que le plugin. Le corpus hors serveur garde le sol,
le mouvement, la largeur et les extrémités fixes sous un plafond
transversal. Seule la hauteur change. Vérifier le balayage
intermédiaire, le résultat de la recherche native et le refus
avant commande si la forme observée grandit après le planning.
Un mur seul teste le refus d'une route, sans isoler le gabarit.
Un test limité aux poses extrêmes laisserait passer ce plafond.
Le corpus ne simule pas de changement de posture en mouvement.
[Paper, boîte d'entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html#getBoundingBox()) ·
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/stateValidation.html) ·
[PhysX, formes et balayages](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)

### P06 — Vérifier la preuve de fin du banc

Lire les messages complets du journal du plugin épinglé.
Attendre exactement arrivée, blocage, arrêt et fin dans cet
ordre, puis une sortie normale du processus. Un ensemble de
fragments ne détecte ni les doublons ni l'ordre. Un fichier
de résultats séparé ajouterait de la rétention pour quatre
événements. Le préfixe et les niveaux correspondent à la
configuration Log4j et au pont JUL du build 74. Le processus
de test désactive les couleurs de la console pour cette lecture.
[Log4j, Pattern Layout](https://logging.apache.org/log4j/2.x/manual/pattern-layout.html) ·
[Test Anything Protocol, grammaire et plan](https://testanything.org/tap-version-14-specification.html) ·
[Python, deque bornée](https://docs.python.org/3/library/collections.html#collections.deque)

### Critères de fin

1. Consommateur de test démarré sur un serveur Minecraft identifié,
   avec la bibliothèque et le JAR Java issus du build RGN.
2. Un trajet Ground basé sur la géométrie et le corps réellement
   lus sur le serveur, avec arrivée observée via les reçus.
3. Une obstruction ou perte de couverture refuse le mouvement.
   Un arrêt en déplacement libère l'autorité après observation.
4. Vérifier le thread, les versions, les unités, les limites de
   couverture et l'effet des ticks. Relever les traversées et le
   travail sur le périmètre du banc.
5. Documenter la version, la reproduction, les résultats et les
   limites dans le dépôt. Les mouvements hôtes supplémentaires,
   le multi-agent et les autres domaines gardent leur backlog.

### Prochaine action

Le [plugin et son contrat hors serveur](docs/build.md#minecraft-ground-probe)
passent sur Windows et Linux x64. Le cadre translaté prépare deux phases
et le mur donne `NO_PATH`. La géométrie doit être transmise dans le repère
monde, avec les bornes locales séparées. Le lancement vérifie l'acceptation
avant toute écriture serveur.

Le [contrat P03](docs/build.md#minecraft-tick-contract)
exerce le pilote du plugin hors serveur sur les deux plateformes.
Il confirme 240 pas, la jonction, les refus de tick et de couverture,
le règlement d'un effet incertain et l'arrêt observé.

Le [cache P04](docs/build.md#minecraft-paper-runtime) contient
les 105 JAR vérifiés. Windows l'a préparé et WSL l'a réutilisé.
Le contrat hors serveur passe avec le réglage d'activation du banc.

Le [contrat P05](docs/build.md#minecraft-body-clearance) vérifie
le passage du corps bas et le refus du corps haut sur les mêmes
blocs, ainsi que le refus avant effet sur changement de hitbox.
Les résultats concordent sur Windows et Linux x64.

Le [contrôle de fin P06](docs/build.md#minecraft-console-evidence)
passe les cinq catégories Python. Le pont JUL et le format
du build Paper épinglé produisent les lignes attendues dans
un test de journalisation isolé.

Attendre l'acceptation explicite pour ce dossier de test, puis lancer
Paper et exercer les trois scénarios avec ses ticks et observations.
