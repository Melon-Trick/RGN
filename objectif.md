# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T73 — Reprendre depuis un arrêt observé dans les bindings

### Contexte et exigences

U05, U18 et U21 demandent un noyau commun et une exécution
physiquement observée. [T72](docs/build.md#binding-incremental-strategies)
expose le départ canonique mobile depuis C et Java. Quand un corps
s'arrête ailleurs que sur cet état, le noyau peut [préparer une reprise
depuis l'arrêt](docs/kernel.md#navigation-session) avec un connecteur
vers un état canonique. Ce contrat reste à exposer au transport.

### P01 — Conserver le reçu d'arrêt et l'identité du connecteur

Auditer le raccord natif reanchorFromStop et sa vérification de
l'observation. Le transport doit préserver la pose, la vitesse,
l'état hôte, le support, la révision et l'identité de la requête.
Vérifier le format minimal pour transmettre une action incidente
identifiée par le noyau, avec sa provenance. Le connecteur doit
rester une phase physiquement validée, sous le grant explicite,
avant d'admettre une nouvelle autorité.

Projeter la position observée vers un sommet pourrait perdre
la vitesse ou le support. Choisir un arc par ses seuls sommets
serait ambigu si plusieurs actions les relient. Réutiliser
l'identité de l'action et laisser le noyau confirmer le reçu,
le connecteur et la jonction physique.
[LaValle, planification avec retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des états](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

### Critères de fin

1. Depuis C et Java, transmettre un arrêt observé et un départ
   canonique avec sa provenance. Exposer l'action du connecteur
   sans déduire son identité de la géométrie.
2. Qualifier la reprise avec et sans connecteur et vérifier
   l'état observé, la jonction et l'arrivée.
3. Refuser les reçus incertains ou périmés, les actions incompatibles
   et les grants insuffisants. Vérifier l'autorité et le rapport.
4. Rejouer les contrats ciblés et les régressions Ground/Volume
   sur Windows et Linux x64.

### Prochaine action

Lire les cas natifs de départ arrêté et de connecteur. Identifier
les rapports, IDs et formats déjà réutilisables depuis le transport C.
