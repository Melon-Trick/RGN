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

La préparation sans maillage `GroundPlanner.prepare` reçoit déjà
un `SampledMove` sans appui avec `ENDPOINT_SUPPORT`. Réutiliser
le contrôle de couverture de `VolumeTerrain`, appliqué au balayage
de chaque tick du corps gonflé par l'incertitude. Le bytecode épinglé
confirme le coefficient d'entrée horizontal `0,98F`, la rétention
`0,91F`, la rétention verticale `0,6` et le filtrage des vitesses
faibles avant déplacement. Modéliser d'abord l'avance à lacet fixe,
sans sprint, et la montée ou descente. Vérifier le repos observé
avant de régler l'arrivée ou l'interruption par le propriétaire natif.

Le calcul qui reproduit les arrondis du client retrouve l'avance
mesurée après 16 entrées (4,4235214241 blocs) et la montée depuis
le repos (5,4376589035 blocs). Après la dernière application d'avance,
le relâchement ajoute environ 4,255797 blocs et prend 52 ticks
avant le filtrage final. La fenêtre neutre de T99 commence après
le premier pas libre et ne mesure donc que les 3,869914 blocs
restants. Le prochain banc devra indexer tous les pas libres à
partir de la dernière application, même aux frontières de fenêtre.
Le rapprochement avec Paper et la qualification de l'arrêt restent
à réaliser sur la trace déclarée.
