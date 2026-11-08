# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T149 — Voisin mobile indépendant sur Paper

### Contexte et exigences

Le point multi-agent de [remaining](remaining.md) demande de couvrir les
corps indépendants dans un hôte réel. Le [banc Paper](docs/build.md#minecraft-shared-trace-population)
partage un instantané entre deux trajectoires, mais son acteur extérieur
doit rester à une pose fixe. Studio qualifie déjà un voisin mobile de modèle
affine. T149 doit vérifier, sur le serveur Paper isolé, ce que le binding
et l'hôte peuvent réellement prouver avec un acteur non piloté par RGN.

### Décisions

Garder le snapshot commun par pas et les propriétaires d'exécution actuels.
Faire évoluer un acteur de la fixture sous une loi bornée indépendante des
décisions RGN. Relever sa hitbox et son état réels sur le thread serveur.
Exiger une couverture des chunks et de l'inventaire sur l'horizon prouvé.
Utiliser une borne hôte qui couvre tout le pas et vérifier les états
effectivement observés. Les scénarios de refus doivent prouver que les
deux propositions pendantes sont déclinées avant leur publication.

Le déplacement borné rend le test reproductible. La vitesse instantanée
seule ne borne pas une accélération ou une téléportation. Partager la
responsabilité d'évitement supposerait un acteur coopératif. Une boîte
balayée trop large peut aussi produire un refus conservateur. Garder le
contrat existant et identifier ce que le scénario permet de borner.
Un mob à IA libre ou un joueur extérieur sans garantie de gabarit et de
déplacement reste hors de cette qualification.

Le banc conserve le contrôle de départ sur la phase entière pour
les cas stationnaires. Pour le voisin mobile, les reçus de début
prennent la propriété sans déplacement. Chaque tick physique
exige ensuite la preuve partagée. Le voisin a son propre actionneur
horizontal. Il peut effectuer son pas borné même si RGN décline
ses deux commandes. Le contrôle compare les lectures serveur
avant et après le tick. Un pas hors borne est rejeté avant toute
publication. Les refus sont testés au premier tick depuis le repos,
ce qui isole la décision de publication d'une stratégie de freinage.
Après le refus, l'autorité reste engagée jusqu'au reçu de
l'interruption. Le banc vérifie le repos au terme du tick et
règle cette interruption sans commander de déplacement.

[Paper, inventaire et chunks chargés](https://jd.papermc.io/paper/26.1.2/org/bukkit/World.html#getNearbyEntities(org.bukkit.util.BoundingBox)) ·
[Van den Berg et al., réciprocité ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox, Burgard et Thrun, admissibilité selon la dynamique](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance).

### Validation et prochaine action

Lire `PaperGroupProbe`, le cycle de pas serveur et les règles du lanceur.
Localiser la frontière qui garantit la borne et l'instant où elle est
consommée. Ajouter un passage avec déplacement mesuré de l'acteur,
un conflit refusé avant effet et une perte de couverture ou une rupture
de borne refusée avant effet. Vérifier les deux arrivées et la libération
des autorités pour le passage. Rejouer la régression de l'acteur immobile
et les tests directs du lanceur. Utiliser l'installation de banc
existante et ses limites de stockage. Consigner les observations,
crédits et cas vérifiés dans `docs/build.md`.
