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

### P01 — Basculer à une frontière observée commune

`MovementEngagement` ancre chaque branche sur une observation issue
d'un reçu appliqué. `ForceHost::prepareStop` fournit déjà le freinage
analytique et son maintien. La transaction de `ForceGroup` prépare
les changements sur ses copies et possède la publication atomique.
Le vérificateur commun accepte aussi les traces de continuation à
partir des engagements observés. Il réutilise la séparation continue,
les enveloppes des voisins externes et les plafonds existants.

L'hôte choisit explicitement une durée commune avant les endpoints
nominaux et fournit la population courante. Tous les membres doivent
demander l'arrêt à la même frontière. Le groupe prépare sur ses copies
le freinage et le maintien jusqu'à l'échéance. Il valide le corps, le
support ou la force de maintien, le départ exact et la séparation de
toutes les traces réellement appliquées. Les effets et les reçus sont
publiés ensemble. Chaque propriétaire règle son reçu d'interruption
avec le protocole existant. Aucun arrêt n'est certifié après l'échéance.

Une bascule échelonnée ou mixte aurait besoin de conserver les
engagements des membres qui continuent et de vérifier les combinaisons
pendant cette période. Le modèle D62 couvre déjà une alternative
individuelle sous protection d'un pair. La bascule groupée à une
frontière commune évite de multiplier les branches pendant une
transaction sérialisée. La fin nominale au repos de D65 reste une
opération explicite distincte. L'arrêt instantané ne respecte pas les
capacités d'un corps mobile. Les références ci-dessus motivent la
prise en compte de la dynamique, de la durée et des engagements.

### Validation de P01 et clôture

[D99](docs/kernel.md#coordination-group-braking) qualifie les cinq
catégories sur l'hôte de forces. Trois corps demandent le freinage
à 0,5 s et sont observés au repos à l'échéance commune de 1 s,
pour 131 crédits, sur support et en volume. Un suiveur qui empiète
sur le maintien d'un pair est refusé avant tout effet. Les révisions,
quotas et reçus sont réglés par la transaction et les propriétaires
existants. Les 27 tests natifs, quatre tests Studio et le SDK installé
passent sur chaque OS. Sept catégories passent sous ASan/UBSan.

T20b est qualifiée pour une bascule commune du groupe synchronisé.
Le retrait de nouveaux permis pendant un effet possible ou engagé
reste à qualifier.
