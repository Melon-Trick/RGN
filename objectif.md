# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T57 — Étendre la coordination régionale au-delà de la paire

### Contexte et exigences

[T55](docs/studio.md#studio-larger-physical-groups) et
[T56](docs/studio.md#studio-larger-ground-recovery) qualifient
le groupe ordinaire avec quatre corps au sol et cinq en vol.
Le passage régional Studio partage déjà du détail sous quota
et règle des transferts physiques simultanés pour une paire.
U02, U07, U08 et U18 demandent que le groupe puisse continuer
sur plusieurs régions avec une résidence physique bornée.

### P01 — Identifier les invariants propres au transfert régional

Auditer les limites à deux dans le propriétaire régional,
la transaction physique et les permis. Comparer une
transaction régionale étendue à des transactions par paire
et à la conservation des routes ordinaires complètes. Des
paires indépendantes ne suffisent que si chaque interaction
intergroupe est couverte. Les routes complètes retiennent le
détail au-delà de la fenêtre dont l'agent a besoin.

Préserver les frontières de révision, les observations
individuelles et la rétention des fenêtres jusqu'au reçu.
Les détails partagés et les fenêtres physiques doivent
rester sous les plafonds existants. Le calendrier et le
résumé de route peuvent croître avec la cardinalité et
doivent être mesurés séparément.
[Li et al., horizon glissant](https://arxiv.org/abs/2005.07371) ·
[Detour, maillage tuilé](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al., règlement observé](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Faire traverser plusieurs fenêtres à plus de deux corps
   sous une transaction coordonnée, avec maintien physique
   des membres hors du mouvement proposé.
2. Vérifier le reçu différé, le refus de quota ou de
   révision et la libération de toutes les fenêtres.
3. Comparer travail, résidence et pics à la paire sur
   le même modèle. Distinguer le coût par fenêtre de la
   rétention sur le trajet entier.
4. Rejouer les régressions directes Windows/Linux et les
   nouveaux cas sous ASan/UBSan.

### Prochaine action

Lister les invariants de paire du pilote régional, de
`ForceGroup::bindRegionalSlot` et des permis. Distinguer
le choix d'ordre, la preuve de maintien et le propriétaire
qui peut publier une transaction de plus de deux membres.
