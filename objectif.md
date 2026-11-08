# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T103 — Exécuter un détour recherché avec le joueur connecté

### Contexte et exigences

U03, U18 et U19–U23 demandent des mouvements fournis par l'hôte
et un contrôle observé via les entrées et la caméra du joueur.
Le [vol T100](docs/build.md#minecraft-connected-native-flight)
valide une commande échantillonnée sous Fabric/Paper. Le
[binding T102](docs/build.md#sampled-search-binding) accepte
un graphe fini de ces commandes et transfère le chemin retenu
à l'autorité native. Relier ces deux tranches sur un obstacle
dans un monde Paper sous quota.

### P01 — Des transitions de vol vérifiables à chaque jonction

Construire côté hôte une petite famille de fenêtres Creative
décrites par leurs entrées, suivies de la dérive neutre. Pour
le premier détour, étudier la montée, l'avance et la descente
à lacet fixe. Le départ d'une phase réutilise l'état terminal
exact de la précédente. Vérifier la continuité des jonctions
avant d'encoder les états canoniques. L'hôte identifie chaque
trace par la révision de modèle, valide ses balayages sur
la même capture bornée et laisse le noyau choisir les actions.

Réutiliser le port Fabric, le rapprochement Paper et l'autorité
de T100. Observer chaque jonction et régler la commande de
transition avant d'envoyer la phase suivante. Libérer le port
à l'arrivée après observation du repos. Une pose prédite
seule ne règle jamais un reçu. Un itinéraire de contournement
imposé par le banc supprimerait la décision du solveur.
Une conversion directe d'un guide géométrique ne vérifierait
ni l'inertie ni les jonctions. Cette tranche qualifie un graphe
local fini et le profil Creative épinglé.
[Mojang, commandes du joueur](https://www.minecraft.net/article/minecraft-controls) ·
[Paper, réception de fin de tick](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf)

### Critères de fin

1. Choisir l'action directe en espace libre et sélectionner le
   détour quand l'obstacle invalide cette action.
2. Exécuter les phases du détour sur le joueur connecté sous
   une seule autorité, puis observer la libération et l'arrivée.
3. Refuser avant effet une couverture manquante ou une route
   entièrement bloquée. Conserver l'issue inconnue si le reçu
   du mouvement se perd.
4. Rejouer les contrats C/Java et les cas Paper/Fabric touchés.

### Prochaine action

Établir les points d'arrivée canoniques des fenêtres de montée,
d'avance et de descente dans l'arène Paper. Adapter le propriétaire
de vol de T100 aux transitions et au validateur de plusieurs
traces, en conservant ses vérifications par tick. À l'altitude
80, le calcul des fenêtres du profil T100 retrouve déjà la
même pose finale pour les deux trajets, avec une excursion
verticale de 5,994 blocs. Vérifier cette égalité sur la
position initiale réellement observée.
