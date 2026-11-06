# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20d : coordonner un freinage avec des phases qui continuent

### Contexte et exigences

U02, U03, U07 et U19 demandent de composer des mouvements et des
contraintes propres à chaque agent. [D65](docs/kernel.md#coordination-group-lifecycle)
mêle les avances et les demandes d'arrêt à l'endpoint.
[D99](docs/kernel.md#coordination-group-braking) qualifie le
remplacement anticipé de tout un groupe à une frontière commune.
[D100](docs/kernel.md#coordination-permit-revocation) sépare le
retrait d'un permis et la fin physique de sa protection.
Un membre doit pouvoir choisir un freinage quand d'autres doivent
continuer leur phase, sous une preuve commune de leurs occupations.

### Travail et critères de fin

1. Auditer les traces engagées et le pas de groupe. Identifier une
   frontière commune à laquelle l'hôte connaît la branche et le
   reçu de chaque membre. Définir la durée de protection et ce que
   le membre arrêté doit encore maintenir.
2. Raccorder la validation continue d'une combinaison explicite de
   branches nominales et de freinages, avec le corps, le maintien,
   les acteurs externes et les quotas existants. Préserver la
   publication atomique et les reçus individuels. Refuser une
   combinaison dont les traces ne couvrent pas la même échéance.
3. Qualifier trois à cinq catégories ciblées. Inclure des vitesses
   et des instants d'arrêt différents, un conflit qui n'existe que
   dans la combinaison, une couverture périmée ou insuffisante et
   la réconciliation d'un membre. Vérifier les effets observés et
   les ressources sous Windows, Linux et ASan/UBSan.

### Sources à confronter

- La possibilité de s'arrêter dépend de la dynamique du système
  et des obstacles. [Fraichard et Asama](https://doi.org/10.1163/1568553042674662).
- Les événements et les marges temporelles rendent les dépendances
  explicites à l'exécution. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- La séparation dépend des trajectoires réellement engagées pendant
  une publication. [Kondo et al.](https://arxiv.org/abs/2303.06222).

### P01 — Protéger les branches jusqu'à la frontière nominale commune

Le pas D65 consomme des commandes courtes et conserve les reçus
individuels. Le lot D99 publie tout le freinage en une transaction.
Dans un lot mixte, l'hôte conserve le profil physique du membre qui
freine dans son état d'arrêt existant. Il le maintient au repos
jusqu'à l'endpoint nominal commun et conserve son reçu en attente
jusqu'à cette frontière. Les autres propriétaires publient leurs
avances habituelles. Un autre membre peut choisir le freinage à
une frontière suivante.

Chaque pas exige un snapshot commun à jour et vérifie les traces
effectivement retenues jusqu'à la fin nominale de la phase. Il
réutilise la preuve continue du groupe, avec les bornes des acteurs
externes et les quotas existants. Le départ exact des traces se
vérifie sur les observations. Les copies et la publication atomique
restent dans la transaction D65. Un pas nominal ne peut contourner
la preuve après une bascule. Une révision ou une couverture devenue
insuffisante suspend la publication et conserve les reçus.

Une transaction unique jusqu'à la fin retirerait aux propriétaires
la maîtrise du pas. Une preuve limitée au prochain pas ne couvrirait
pas l'arrêt et le maintien que l'hôte vient d'engager. Conserver
une preuve de séparation sans la revérifier dépendrait d'un modèle
de population immuable sur toute la phase. Le choix retenu coûte
une preuve du suffixe par pas et refuse quand les données courantes
ne suffisent pas. Les sources ci-dessus motivent la séparation des
événements, la possibilité physique d'arrêter et le lien entre
preuve et trajectoires engagées.

### Validation de P01 et clôture

[D101](docs/kernel.md#coordination-mixed-braking) qualifie les
cinq catégories sur l'hôte synchronisé. Deux membres atteignent le
repos aux pas observés de 0,875 s et 1 s. Le troisième termine sa
phase à 2 s. Un conflit futur avec un maintien empêche la première
publication. Les révisions, la couverture et les quotas sont
revérifiés pendant les pas. Le reçu perdu est récupéré sans répéter le pas.
Les 25 tests natifs, trois tests Studio et le SDK installé passent
sur Windows et Linux. Huit catégories passent sous ASan/UBSan.

T20d est qualifiée jusqu'à la frontière commune de la phase.
Une fenêtre garantie avant la sélection de l'instant de bascule
reste à qualifier.
