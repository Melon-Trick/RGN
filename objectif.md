# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T100 — Admettre une trajectoire de vol du joueur connecté

### Contexte et exigences

U03 et U19–U22 demandent des mouvements décrits par l'hôte sous une
autorité commune. Le [calibrage T99](docs/build.md#minecraft-connected-flight)
qualifie les fenêtres Fabric de vol Créatif et leur règlement Paper.
Le [modèle échantillonné](docs/kernel.md#sampled-host-movement) reçoit
déjà des états et balayages hôte sous un quota. Raccorder une
trajectoire libre du joueur réel à ce contrat avant d'étendre
la recherche Volume et les transitions du joueur.

### P01 — Décrire la trace et son retour au repos

Établir une récurrence pour les entrées Creative du client épinglé
à partir du bytecode et des mesures T99. Déclarer les états discrets,
la vitesse et les balayages complets du corps à partir d'une
observation initiale compatible. Inclure la dérive du neutre jusqu'au
repos dans la trace. Utiliser la préparation native existante et
des requêtes bornées sur la géométrie Paper. Régler les commandes
avec les mêmes clés et des observations aux deux horloges.

Commander directement des positions ou une vitesse côté serveur
écarterait le comportement du joueur. Une courbe continue ajustée
aux seuls points terminaux manquerait les collisions et l'inertie
entre les ticks. Limiter la première déclaration au profil épinglé,
aux fenêtres dont la récurrence est corroborée et au monde de blocs
pleins contrôlé. Conserver les cas de pose, vitesse ou mode inconnu
comme refus ou résultats non résolus.
[Mojang, commandes de vol](https://www.minecraft.net/article/minecraft-controls) ·
[Paper, réception du tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[LaValle, planification sous contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

### P02 — Déclaration du balayage Volume

La fixture propage l'avance à lacet fixe et l'axe vertical signé
depuis le repos. Elle conserve la vitesse après frottement et
refuse une fenêtre dont la partie neutre se termine encore en
mouvement. L'impulsion verticale précède le filtrage des petites
vitesses. L'impulsion horizontale intervient après ce filtrage.
Le modèle reste propre au client épinglé et hors sprint.

La préparation utilise le contrat échantillonné existant sans
maillage ni appui. La capture doit couvrir l'enveloppe fermée
du corps, avec marge aux faces de la capture. Pour la collision,
le callback vérifie chaque balayage sous le grant restant.
Tester l'enveloppe globale seule refuserait aussi des obstacles
hors trajectoire. Le test hors serveur place un bloc dans
l'enveloppe globale et un autre, dans une scène distincte, sur
la dérive après relâchement. Les sources et limites de P01
s'appliquent.

Les contrats hors serveur passent sous Windows et Linux x64.
Le noyau prépare le vol libre et propose le début sous la même
autorité qu'au sol. Le banc décline cette proposition avant
tout effet et vérifie que l'autorité redevient libre. Le corps
entre en collision pendant la dérive dans le cas obstrué. Le
bloc hors balayage reste admissible. La couverture manquante
et le grant insuffisant donnent des refus distincts.

### P03 — Autorité de la fenêtre Fabric et observations Paper

Le port arme au repos, puis applique dans un seul ordre le segment
actif et la dérive neutre. Paper corrèle chaque application au
couple position et vitesse du tick déclaré. L'incertitude de paquet
s'applique aux positions Paper. Le premier essai a observé au
tick client 38 une pose Paper retardée du déplacement exact d'un
tick (0,05325 bloc), alors que le pas et la vitesse client
concordaient. La correspondance Paper est monotone, avec au plus
deux ticks de retard configurés et sans élargir la marge spatiale.
La vitesse retenue et le pas client restent comparés au tick
exact avec la tolérance numérique du modèle.
La libération du port et des ticks Paper au repos précèdent le
reçu terminal. Une caméra ou une vitesse imposée par le serveur
changerait le mouvement à vérifier.

La capture utilise la hitbox observée, avec marge et quota de
cellules. Elle est revérifiée pendant l'ordre. Les refus de
géométrie n'envoient aucun ordre. Pour la perte de la dernière
application, le banc confirme encore la libération du port et
l'arrêt physique. L'autorité native demeure inconnue, conserve
la séquence et n'émet ni nouvelle commande ni arrivée. La
libération seule ne prouve pas que la commande a été exécutée
entièrement. Les sources et limites de P01 s'appliquent.

### Critères de fin

1. Corroborer la récurrence et les enveloppes d'un vol libre suivi
   de son repos, avec les poses et vitesses du joueur connecté.
2. Préparer et admettre la trace échantillonnée sous une autorité
   native, puis régler son résultat observé via le port Fabric.
3. Refuser une enveloppe obstruée ou hors couverture avant les
   entrées et préserver la sémantique de reçu inconnu.
4. Rejouer les contrats de trace, les fenêtres connectées
   directement touchées et l'arrêt ou la révocation en vol.

### Prochaine action

Les quatre cas du port réel passent sur Paper et Fabric sous
Linux x64. L'arrivée après 96 applications, les deux refus
avant effet et la confirmation finale manquante sont détaillés
dans [la validation T100](docs/build.md#minecraft-connected-native-flight).
Terminer les deux régressions de calibration dans le même rejeu
avant de passer à la recherche de transitions déclarées.

La trace reproduit les arrondis du client. Elle retrouve l'avance
mesurée après 16 entrées (4,4235214241 blocs) et la montée depuis
le repos (5,4376589035 blocs). Après la dernière application d'avance,
le relâchement ajoute environ 4,255797 blocs et prend 52 ticks
avant le filtrage final. La fenêtre neutre de T99 commence après
le premier pas libre et ne mesure donc que les 3,869914 blocs
restants. Le prochain banc devra indexer tous les pas libres à
partir de la dernière application, même aux frontières de fenêtre.
Le rapprochement avec Paper et la qualification de l'arrêt restent
à réaliser sur la trace déclarée.
