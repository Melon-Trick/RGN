# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T27c — Raccord des entrées du joueur Minecraft

### Contexte et exigences

U23 demande des entrées configurables selon la vue effective,
un regard anticipé et des mouvements observés. T27a a qualifié
les entrées planaires dans le simulateur Studio. T27b a qualifié
le regard avec un saut et un parcours mixte dans Studio. Paper
a déjà confirmé le parcours d'un ArmorStand. Il reste à exercer
les entrées et l'observation d'un joueur sur un client de test
relié au banc local, avec la même autorité de mouvement.
Voir [U23](docs/navigation.md#player-input-and-gaze), le
[banc Studio](docs/studio.md#anticipatory-player-gaze) et le
[banc Paper](docs/build.md#minecraft-ground-server).

### P01 — Distinguer l'application cliente et l'observation

Comparer un adaptateur local au client, des entrées système
globales et la commande directe du corps par le serveur.
Étudier un adaptateur de test côté client qui écrit les actions
du jeu sous une autorité explicite et fournit le cap appliqué.
Paper observe les entrées reçues et les effets du mouvement.
Une confirmation de touche ne vaut pas reçu de déplacement.
La rotation de caméra et les actions restent distinctes,
avec résolution et désactivation sous une version cohérente.
Réutiliser les contrats et calculs natifs. Écarter une copie de
l'algorithme de direction en Java, les événements clavier globaux
et les écritures de position pour imiter un trajet joueur.

Les associations de touches Fabric 26.1.2 vivent côté client.
L'événement Paper expose les entrées du joueur reçues côté
serveur. Microsoft documente la composition de vue et déplacement
avec des actions indépendantes. Ces références motivent le
découpage. La compatibilité des points d'application et
d'observation doit être vérifiée pour le banc 26.1.2.
[Fabric 26.1.2, associations de touches](https://docs.fabricmc.net/26.1.2/develop/key-mappings) ·
[Paper 26.1.2, entrées reçues](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html) ·
[Microsoft, Move-look](https://learn.microsoft.com/en-us/windows/uwp/gaming/tutorial--adding-move-look-controls-to-your-directx-game)

### Critères de fin

1. Vérifier les capacités réelles du client et du serveur,
   les limites des bindings et la frontière réutilisable
   pour les commandes et leur observation.
2. Qualifier les actions d'un trajet joueur sur le banc
   local, dont les diagonales et un regard latéral, avec
   associations configurables, position et reçus observés.
3. Qualifier le retour au neutre et l'arrêt sur perte
   d'autorité ou d'observation, sans reçu d'effet inventé.
4. Exercer le regard à l'approche d'un saut si la description
   de locomotion est effectivement réalisable par le client.
   Documenter le périmètre restant pour le saut, le vol
   et les autres mouvements de l'hôte.

### Prochaine action

Auditer les ressources du banc Paper, l'API de contrôle
disponible dans un client de test local et le chemin le
plus court vers une observation physique corrélée.
