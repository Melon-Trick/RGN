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

### P02 — Mesurer le double appui et la réception vanilla

Le client 26.1.2 arme un second appui pendant sept ticks.
Le scénario envoie deux pressions de saut séparées par des
entrées neutres, puis une progression horizontale en vol
et une descente bornée. Le vol s'enclenche dans la simulation
vanilla et s'arrête au contact. Paper vérifie séparément la
capacité, la pose et l'appui dans une capture bornée.

Les messages conservent le mode de l'entrée et le mode attendu
ou observé après le dernier tick. Un changement prématuré,
manquant ou hors de l'ordre attendu est refusé. Le transport
garde ses tailles et utilise de nouveaux canaux pour distinguer
les versions. L'alternative d'activer le vol depuis Paper
laisserait une course entre la mise à jour de capacité et
l'entrée suivante. Les sources de P01 s'appliquent.
[Mojang, double appui et descente Creative](https://www.minecraft.net/en-us/article/minecraft-controls).

### P03 — Enveloppe de réception

La descente utilise la touche qui sert aussi à s'accroupir.
L'enveloppe balayée du corps debout doit contenir le corps
réel à chaque observation. L'adaptateur accepte à la
réception une pose accroupie contenue dans cette enveloppe,
avec le même plan des pieds. Les changements de capacité,
de terrain ou de gabarit restent distingués.
[Paper, poses du corps](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Pose.html) ·
[Mojang, entrées de descente et d'accroupissement](https://www.minecraft.net/en-us/article/minecraft-controls) ·
[PhysX, dimensions et dégagement du corps](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/CharacterControllers.html).

### P04 — Trois phases préparées, une seule autorité

Placer le tick de bascule dans l'ordre d'entrée. Le neutre
qui suit la seconde pression ou le contact reste dans cet
ordre. Une fenêtre distincte laisserait la dérive dépendre du
temps de transmission. Les reçus déclarent le mode réellement
observé et Paper valide les contacts. Les nouveaux ordres
gardent leur largeur sur `player_order_v6`.

Composer le saut initial, la stabilisation Creative, le
déplacement horizontal et la descente depuis les modèles de
l'hôte. Préparer les trois phases immuables et leur balayage
avant le premier ordre. Les jonctions au repos passent par
les commandes `BEGIN`, `ADVANCE` et `TRANSITION` d'une seule
admission. Une séquence d'ordres calibrés seule ne relie pas
leurs reçus au plan. Le même propriétaire règle le reçu final
après la libération des entrées et le repos observé.
[Mojang, entrées Creative](https://www.minecraft.net/en-us/article/minecraft-controls) ·
[Fabric, messages ordonnés du banc](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[W3C, transitions gardées](https://www.w3.org/TR/scxml/#microstep).

### P05 — Refus et reçu perdu

Refuser l'absence de capacité avant la préparation et un
balayage obstrué avant l'admission. Un reçu terminal manquant
après engagement laisse le grant inconnu, même si Paper
confirme le retour sur appui et l'immobilité. La fermeture du
plan doit alors être refusée. Réutiliser le contrat observé
du [vol connecté](docs/build.md#minecraft-connected-native-flight)
et les garde-fous des sources de P01.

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

Le [calibrage](docs/build.md#minecraft-player-mode-boundaries)
observe les deux bascules sur Paper et Fabric, le déplacement
horizontal et le repos après libération. Le décollage bascule
au quatrième tick, la descente au septième.

Le rejeu natif confirme les trois phases et les deux jonctions
sous une seule autorité. La préparation refuse le plafond.
Le joueur sans capacité ne reçoit aucun ordre. Le reçu perdu
laisse l'autorité inconnue après la libération et le repos.
Les rejeux ciblés de la dalle, du saut natif et du vol
passent. Ouvrir la qualification des gabarits connectés.
