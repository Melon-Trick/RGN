# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T146 — Session révisable mixte Ground et Volume

### Contexte et exigences

U19, U22 et U25 demandent un builder commun, des mouvements hôtes
déclarés et un contrôle comparable depuis C++ et Java. Le [plan mixte
statique](docs/build.md#mixed-navigation-profile) traverse Ground et
Volume sous une autorité. Les [sessions révisables par domaine](docs/build.md#incremental-navigation-profile)
réparent déjà leur graphe sous quotas. Il manque un contrat révisable
qui conserve les passages entre domaines et la même autorité.

### Décisions à éprouver

Auditer les sources mixtes et révisables existantes. Vérifier si les
identités de ports, de liaisons et d'états canoniques suffisent à
construire une vue dirigée commune sous les quotas de la
[famille incrémentale](docs/kernel.md#incremental-family). L'hypothèse
à éprouver est de changer explicitement les liaisons concernées,
puis de réutiliser la session et les contrôles de mouvement existants.
Une refonte de géométrie sans correspondance stable demande un
redémarrage explicite.

Comparer cette vue commune à la réparation indépendante de chaque
domaine et à une recherche statique complète. Des réparations locales
isolées peuvent rater un détour qui change de domaine. Une recherche
complète reste une référence de coût et un redémarrage explicite.
Aucune de ces approches ne dispense de valider les transitions et
leurs mouvements dans le monde courant.

[Koenig et Likhachev, D* Lite et révisions d'arcs](https://aaai.org/Papers/AAAI/2002/AAAI02-072.pdf) ·
[Detour, liaisons traversables définies par l'hôte](https://recastnav.com/structdtOffMeshConnection.html) ·
[LaValle, composition de trajectoires sous contraintes](https://lavalle.pl/planning/ch14.pdf).

### Validation et prochaine action

Identifier la plus petite source mixte réutilisable et consigner les
invariants de repère, d'identité et de ressources avant l'implémentation.
Éprouver en C++ un trajet sol–volume–sol, la fermeture d'un passage avec
détour entre domaines, la réouverture et le refus d'une révision sans
correspondance. Comparer le coût réparé à une recherche fraîche et
vérifier la séparation du snapshot de planning, du monde courant et de
l'autorité observée avant le raccord Java.
