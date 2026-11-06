# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T27a — Pilotage directionnel relatif à la caméra

### Contexte et exigences

U23 distingue la locomotion avant d'un mob et les commandes
directionnelles d'un joueur. Le noyau fournit une consigne
de déplacement, et l'hôte possède les entrées et le mouvement
observé. Le banc Paper Ground qualifie l'arrivée, le blocage
et l'arrêt d'un ArmorStand sur serveur local. Un adaptateur
joueur doit traduire la direction selon la caméra effectivement
appliquée, avec des associations comme ZQSD configurables.
La politique qui choisit où regarder fera l'objet d'une tranche
distincte. Voir [U23](docs/navigation.md#player-input-and-gaze)
et le [banc Paper](docs/build.md#minecraft-ground-server).

### P01 — Traduire la consigne à la frontière hôte

Comparer la projection dans le plan de commande, des touches
gravées dans le noyau et la rotation systématique de la vue
vers la consigne. La projection permet de choisir des actions
avant/arrière/gauche/droite selon la vue observée. La liaison
entre action et touche appartient à l'hôte. Le cap de la
caméra et le déplacement restent deux entrées indépendantes.
Les actions sont recalculées à partir du cap effectif,
avec quantification configurable, départage déterministe,
diagonales conformes au contrat hôte et une sortie neutre
lorsque les observations nécessaires ne sont plus valides.

Microsoft sépare les contrôles de vue et de déplacement.
Godot fournit un vecteur normalisé depuis quatre actions
et sépare leurs associations des actions. Fabric décrit
les associations côté client, tandis que Paper expose les
entrées reçues. Ces sources motivent une traduction hôte
sans dépendance Minecraft dans le noyau.
[Microsoft, Move-look](https://learn.microsoft.com/en-us/windows/uwp/gaming/tutorial--adding-move-look-controls-to-your-directx-game) ·
[Godot, vecteur d'actions](https://docs.godotengine.org/en/stable/classes/class_input.html#class-input-method-get-vector) ·
[Fabric, associations de touches](https://docs.fabricmc.net/develop/key-mappings) ·
[Paper, entrées joueur](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html)

### Critères de fin

1. Qualifier des directions cardinales et diagonales
   avec cap fixe, puis recalculer les actions lorsque
   le cap change à direction monde constante.
2. Qualifier les associations configurables, le départage
   et la sortie neutre face à une observation périmée.
3. Exercer le résultat avec un hôte de test qui observe
   le corps et remet les reçus à l'autorité existante.
4. Documenter les unités, les limites de l'adaptateur
   et la frontière avec le futur pilotage de caméra
   et sa qualification sur un client Minecraft.

### Prochaine action

Identifier la frontière hôte à réutiliser et les réglages
nécessaires, puis isoler le plus petit lot qui traverse
les commandes, leur application et l'observation physique.
