# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T165 — Dépassement et insertion observés en C et Java

### Contexte et exigences

[T25e](docs/kernel.md#traffic-steering) qualifie les préférences
de dépassement et d'insertion dans le noyau. U02, U06 et U25
demandent le même accès dans les bindings. T163 et T164 partagent
déjà la correction normale, le guide daté et les valeurs de steering.

### Décisions à éprouver

Emprunter le snapshot existant et exposer les deux évaluateurs
natifs. L'hôte désigne le corps plus lent ou les deux extrémités
de l'ouverture, transmet l'observation courante et les réglages,
puis obtient l'étape, la consigne de vitesse et la correction
normale éventuelle par valeur. Un résultat prêt sans préférence
signifie qu'aucune manœuvre n'est utilisable à cet instant.
Conserver les quotas et le travail constants de conversion,
sans copier les observations de la population.

Une préférence fondée seulement sur le prédécesseur omettrait
l'arrière de l'ouverture. Une réservation ou un modèle complet
de conducteur changerait le contrat. L'hôte borne la phase
d'insertion par l'horizon configuré, renouvelle les rôles aux
frontières et fait admettre la trajectoire et le repli face
à la population complète.
[Kesting et al.](https://akesting.de/download/MOBIL_TRR_2007.pdf) ·
[FHWA](https://www.fhwa.dot.gov/publications/research/safety/16057/index.cfm) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/).

### Validation et prochaine action

Comparer les étapes de décalage, dépassement et retour, puis
l'ajustement de vitesse et l'insertion dans une ouverture.
Vérifier l'absence de manœuvre, les vitesses inconnues, indices,
révisions, instants et quotas. Composer une préférence retournée
avec l'admission physique existante et vérifier le refus face
à un voisin indépendant. Rejouer les contrats C++, C, Studio
et Java ciblés et le paquet installé sous Windows et Linux x64.
