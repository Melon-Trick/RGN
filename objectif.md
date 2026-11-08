# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T106 — Qualifier les changements de mode d'un joueur connecté

### Contexte et exigences

U03, U18–U23 demandent à l'hôte de décrire les mouvements du
joueur et à RGN d'en composer l'exécution observée. Le
[banc mixte Paper](docs/build.md#minecraft-mixed-server) vérifie
déjà le trajet sol–vol–sol d'un mannequin avec une autorité.
Le [joueur connecté](docs/build.md#minecraft-connected-native-flight)
dispose de phases Creative en espace libre et de
[phases Ground](docs/build.md#minecraft-partial-ground) sur appui.
L'armement du vol prépare actuellement le joueur en altitude.

### P01 — Observer capacité, mode et contact séparément

Distinguer le droit de voler, le mode appliqué par le client et
le contact physique observé par Paper. Admettre les transitions
et leurs enveloppes avant effet. Conserver la même autorité et
identifier chaque frontière par les commandes et reçus existants.
Une observation manquante, un mode inattendu ou une entrée non
libérée doivent suspendre la progression sous l'autorité engagée.

Étudier d'abord les transitions du client épinglé depuis le
repos. Son bytecode désactive le vol Creative lors du retour
au sol. Il faut mesurer le tick du changement de mode et le
distinguer du tick de l'ordre, puis décider comment vérifier
le dernier appui et l'ordre de la phase suivante. Deux plans
admis indépendamment introduiraient une rupture d'autorité.
Préférer une séquence déclarée avec validation physique
Ground et Volume partagée. L'API Paper seule ne prouve pas
que le client a pris en compte le mode.
[Paper, droit et état de vol](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#setFlying(boolean)) ·
[Fabric, transport client et serveur](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[W3C, transitions gardées et événements](https://www.w3.org/TR/scxml/#microstep).

### Critères de fin

1. Décoller depuis un appui réel, exécuter un mouvement en
   volume, reprendre appui et observer le repos sur le même
   joueur, avec les entrées vanilla et une seule autorité.
2. Corroborer les modes et contacts de chaque jonction,
   sans déplacer ni injecter une vitesse au joueur pendant
   l'exécution. Respecter le gabarit, la capacité et les quotas.
3. Vérifier le refus avant effet d'un dégagement insuffisant
   ou d'une capacité absente, puis l'arrêt ou l'état inconnu
   sur perte d'observation après engagement.
4. Rejouer les scénarios Ground et Volume directement touchés
   et documenter le périmètre démontré.

### Prochaine action

Qualifier l'ordre des événements Paper et Fabric autour d'un
décollage depuis un appui réel et d'une réception contrôlée.
Déterminer les poses et le mode du client avant et après
chaque effet avec les messages et observations déjà disponibles.
