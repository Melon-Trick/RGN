# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T48 — Attendre le détail natif d'un parcours glissant

### Contexte et exigences

[T47](docs/studio.md#studio-regional-availability) relie la
notification de l'hôte à un parcours Volume à un corps.
Le [parcours Studio à fenêtres glissantes](docs/studio.md#studio-regional-joint-transaction)
charge déjà le détail natif sous un plafond commun en Ground et
Volume. U02, U07 et U08 demandent de maintenir la progression
observée et de borner le travail lorsque le monde détaillé manque.

### P01 — Attendre à une frontière physique réglée

Exercer une région indisponible après un passage confirmé, au
point où les corps sont libérés et physiquement au repos. Le
fournisseur et le conducteur existants doivent exposer le manque
sans exclure le port. Retirer le raffinement et les fenêtres
encore inactifs. À la publication d'une nouvelle révision,
reprendre sous les mêmes crédits avec le préfixe, les états
observés et les destinations initiales.

Replanifier à chaque image répéterait une requête sans nouvelle
information. Laisser avancer un agent hors couverture rendrait
son admission invalide. La frontière au repos évite de demander
un nouvel arrêt dans cette tranche. Les trois références
motivent le chargement versionné, le suivi du préfixe et
l'admission à partir d'observations réglées.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. En Ground et Volume, régler un préfixe avant l'indisponibilité
   et attendre sous les plafonds de détail et de fenêtres.
2. Une notification périmée, un refus de budget et une annulation
   restent distincts et ne produisent aucun effet physique.
3. Un événement récent permet de reprendre depuis les deux états
   confirmés puis de confirmer les destinations initiales.
4. Mesurer le travail et la résidence à deux longueurs et
   rejouer les parcours de reprise et de transfert concernés.

### Prochaine action

Identifier dans `PassageMap` le point de publication du détail
et dans `RegionalPassage` la frontière où les deux reçus sont
déjà réglés. Garder la transition d'attente indépendante du
choix du fournisseur Ground ou Volume.
