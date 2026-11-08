# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T108 — Prouver la séparation d'un acteur indépendant depuis Java

### Contexte et exigences

U02, U03, U07 et U18–U23 demandent un noyau commun qui reçoit
les observations et les capacités de l'hôte. Le [banc groupé
Paper](docs/build.md#minecraft-coordinated-ground) refuse un
voisin hors groupe avant effet. Le [noyau C++](docs/kernel.md#external-avoidance-trace)
sait déjà vérifier la séparation d'une trajectoire déclarée face
à un voisin externe sous une borne de déplacement. Le consommateur
Studio utilise ce service pour le détour et le freinage.

### P01 — Transporter la preuve existante vers l'hôte Java

Exposer la vérification native avec la génération des bindings
existants. Décrire la couverture, les révisions et les bornes
de déplacement des voisins indépendants. Un voisin hors groupe
ne participe pas au partage de responsabilité ORCA. Si sa
trajectoire ou sa couverture ne peut pas être bornée, refuser
la preuve. Le trajet ou le freinage demandé doit rester sous
l'autorité qui possède le mouvement.

Réutiliser le propriétaire des snapshots, les quotas et les
statuts existants. Le transport doit préserver l'enveloppe
continue de la trajectoire hôte, l'identité et les horloges.
Un test entre positions successives pourrait ignorer une
intersection. Refaire le solveur en Java dédoublerait la
preuve et sa gestion des limites.
[Van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox, Burgard et Thrun, trajectoires avec arrêt admissible](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[OpenJDK, génération et appels natifs jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Le transport reçoit séparément l'observation exacte et le repère
du candidat. Le snapshot peut ainsi être confronté à l'observation
de l'autorité. Un simple index dans le snapshot accepterait
implicitement une observation périmée. Le callback de bornes et
son contexte vivent dans l'arène confinée de l'appel Java. C et
Java réutilisent le même adaptateur que le freinage groupé pour
contrôler les extrémités et facturer les requêtes sur le quota
existant. L'hôte reste responsable des bornes intermédiaires et
de la faisabilité physique.

### P02 — Vérifier le pas préparé sur Paper

Le banc groupé réutilise son inventaire chargé et ses propriétaires
existants. Il ajoute un voisin immobile et sans propriétaire natif,
dont la boîte Paper est lue avec celles des deux corps pilotés.
Pour chaque pas, les deux commandes déjà préparées sont contrôlées
sur un instantané commun, avant toute application. L'autre corps
piloté compte lui aussi comme indépendant dans la preuve individuelle,
avec une borne de déplacement tirée de la vitesse du scénario et
de sa marge de suivi. Les boîtes balayées complètes du pas
permettent une preuve conservatrice sans supposer une interpolation
exacte entre deux lectures. Une preuve au départ ne suffirait pas
à valider la fraîcheur des pas suivants. Déduire la borne du seul
vecteur de vitesse observé ignorerait les accélérations et les
acteurs non observés. Cette première qualification suppose un
serveur isolé, un terrain chargé et aucun acteur ni plugin tiers.
[Paper, inventaire et chunks chargés](https://jd.papermc.io/paper/26.1.2/org/bukkit/World.html#getNearbyEntities(org.bukkit.util.BoundingBox)) ·
[Van den Berg et al., hypothèse réciproque](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox, Burgard et Thrun, contrôle local sous contraintes physiques](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance).

### Critères de fin

1. Préserver la même preuve native et les mêmes statuts
   dans les contrats C et Java, sous limites de travail et
   de mémoire explicites.
2. Vérifier un passage, une interception et un freinage
   contre un acteur indépendant, avec refus quand la
   couverture ou l'observation ne suffit plus.
3. Raccorder le consommateur Paper à une observation de
   corps externe. Vérifier la séparation avant publication
   et la cohérence des reçus avec l'autorité engagée.
4. Rejouer les contrats directement concernés et documenter
   les limites de la première couverture, dont les mouvements
   externes sans borne exploitable.

### Prochaine action

Les critères de T108 sont validés sur Windows et Linux x64.
Les [résultats C, Java et Paper](docs/build.md#java-external-avoidance)
et les hypothèses du banc sont conservés dans la documentation.
Une fois ce lot commité, remplacer ce bloc par la prochaine tâche.
