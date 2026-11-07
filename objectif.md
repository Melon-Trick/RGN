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

### P02 — Entrées et mesures bornées

Les canaux de commande et d'application changent de version. Le mode
est encodé dans les bits réservés des trames de taille fixe. Le vol
accepte trois états verticaux, montée, neutre et descente, et conserve
le choix horizontal relatif au regard. Le saut Ground reste ponctuel.
Le port refuse une nouvelle montée dans la fenêtre de sept ticks du
double appui du client épinglé. Un appui tenu reste valide. Le rejet
du mode précède l'application de la caméra et des touches.

Le banc prépare le joueur en Créatif avant de lui confier le port.
Paper relit les actions et les positions. Seules les paires dont le
déplacement serveur concorde avec celui du client à l'incertitude
des paquets près contribuent aux bornes mesurées. Les paires regroupées
dans un même tick serveur conservent leur ordre client. Le neutre et
le repos après révocation sont vérifiés sur trois axes. Les refus
vérifient l'absence de mouvement, de changement de caméra et
d'application pendant plusieurs ticks observés aux deux horloges.
Ces mesures qualifient le monde plat et le profil de vol du banc.
Les sources et alternatives de P01 s'appliquent.

La vitesse de vol Paper est fixée à 0,1. Le bytecode du build épinglé
divise cette valeur par deux pour l'attribut client. `LocalPlayer.aiStep`
ajoute trois fois cette vitesse interne sur l'axe vertical. Après le
déplacement, `Player.travel` conserve 0,6 de la vitesse verticale.
Depuis le repos, le pas vertical reste donc borné par
`0,15 / (1 - 0,6)`, soit 0,375 bloc plus l'incertitude numérique.
La fenêtre composée mesure aussi le déplacement tridimensionnel et
son changement entre paires consécutives. Le repos est mesuré après
la décélération induite par le jeu.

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

Le premier passage sous Xvfb confirme les cinq fenêtres de vol et
les deux refus. Terminer le rejeu avec le contrôle de la borne
verticale et le transport, l'arrêt natif et le saut sous les
versions de canaux mises à jour.
