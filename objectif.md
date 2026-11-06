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

Inventorier les distributions et l'outillage disponibles localement,
puis comparer les points de capture de la géométrie et les preuves
d'application physique sur un tick du serveur.
