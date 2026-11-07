# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T99 — Calibrer le vol du joueur connecté

### Contexte et exigences

U03 et U19–U22 demandent un moteur commun qui compose les mouvements
déclarés par l'hôte. Le [trajet mixte Paper](docs/build.md#minecraft-mixed-server)
qualifie un mannequin sous contrôle serveur. Le
[banc du joueur connecté](docs/build.md#minecraft-player-kinematics)
possède déjà une autorité d'entrées client et les observations physiques
corrélées côté Paper. Qualifier les entrées 3D et la frontière physique
d'un vrai joueur avant de déclarer sa primitive Volume.

### P01 — Une fenêtre de commandes 3D sous la même autorité

Ajouter un mode de vol explicite dans le contrat versionné du banc,
avec un axe vertical borné et les mêmes clés de fenêtre. Garder la
projection horizontale relative à la caméra. Le client traduit la
montée et la descente en actions natives du jeu. Il n'applique la
fenêtre que si le mode de vol observé correspond à sa déclaration.
Paper corrèle les actions et les positions, y compris pendant la
neutralisation et la révocation. Le bytecode du client épinglé
confirme que deux pressions rapprochées de saut peuvent basculer
le mode. Mesurer cette frontière et refuser une reprise incohérente. Le mode Créatif est préparé par le
banc local avant l'admission de l'autorité.

Une vitesse injectée côté serveur court-circuiterait les entrées
et ne qualifierait pas le joueur connecté. Assimiler le saut ponctuel
du mode Ground à une montée tenue laisserait la sémantique et le
règlement ambigus. Garder le saut Ground compatible et refuser les
axes contradictoires. Le banc ne couvre que le vol Créatif de la
version épinglée, avec géométrie et cadence contrôlées.
[Mojang, commandes de vol](https://www.minecraft.net/article/minecraft-controls) ·
[Paper, entrées appliquées](https://jd.papermc.io/paper/26.1.2/org/bukkit/Input.html) ·
[Lamport, ordre causal des événements](https://lamport.azurewebsites.net/pubs/time-clocks.pdf)

### Critères de fin

1. Observer la montée, la descente et la composition horizontale
   et verticale depuis les fenêtres réellement appliquées par le client.
2. Mesurer les positions et vitesses aux deux horloges et établir
   les bornes physiques que peut déclarer l'hôte en espace libre.
3. Vérifier la neutralisation, le repos et la révocation pendant le vol,
   et refuser un ordre périmé ou incompatible avec le mode observé.
4. Rejouer le transport et les trajectoires connectées directement
   touchées avec les artefacts existants du banc local.

### Prochaine action

Tracer les messages et les actions Fabric/Paper de la fenêtre
existante. Réutiliser les caches vérifiés et qualifier la
première montée et la descente avant de déclarer la primitive.
