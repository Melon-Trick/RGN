# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20b : qualifier le freinage d'un groupe engagé

### Contexte et exigences

U02, U07 et U19 demandent une coordination compatible avec les
mouvements et les limites propres à chaque corps. [D62](docs/kernel.md#coordination-contingency)
qualifie une branche de freinage préparée pour un corps. Le groupe
synchronisé [D65](docs/kernel.md#coordination-group-lifecycle) sait
régler une demande d'arrêt à l'endpoint nominal au repos.
[D98](docs/kernel.md#coordination-slot-replay) attend les frontières
observées avant de changer de créneau. Il reste à qualifier le choix
et l'admission d'une branche de freinage avant l'endpoint d'un groupe
engagé, sous un contrat physique et temporel explicite.

### Travail et critères de fin

1. Auditer `MovementContingency`, le vérificateur continu et la
   transaction de groupe. Relever les instants de bascule représentables,
   les preuves réutilisables et le propriétaire du choix.
2. Proposer une première tranche bornée pour une frontière déclarée.
   Vérifier le freinage jusqu'au repos et le maintien suivant, avec les
   corps, les trajectoires déjà engagées et les acteurs externes sous
   couverture. Conserver l'application atomique hôte et les reçus
   individuels. Distinguer l'arrêt à l'endpoint, la branche anticipée
   et la couverture insuffisante.
3. Qualifier trois à cinq catégories ciblées. Couvrir une bascule
   réalisable, une séparation ou un maintien impossibles, une
   révision et un reçu inconnu. Vérifier les quotas, la restitution
   des ressources et le résultat observé sous Windows, Linux et
   ASan/UBSan.

### Sources à confronter

- La possibilité de s'arrêter dépend de la dynamique du système
  et de celle des obstacles. [Fraichard et Asama](https://doi.org/10.1163/1568553042674662).
- L'attente instantanée change les solutions quand l'accélération et
  la décélération sont bornées. [Ali et Yakovlev](https://arxiv.org/abs/2302.00776).
- Une trajectoire proposée et une trajectoire engagée ont des rôles
  distincts en présence de délais. [Kondo et al.](https://arxiv.org/abs/2303.06222).

### Prochaine action

Tracer les branches individuelles préparées de D62 jusqu'aux
propositions de groupe de D65. Établir ce qui peut être prouvé
à une même frontière et réutilisé dans le permis existant.
