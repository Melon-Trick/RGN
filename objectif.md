# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20e : qualifier une fenêtre de bascule sous engagement

### Contexte et exigences

U02, U03, U07 et U19 demandent une coordination qui conserve les
contraintes physiques et les engagements observés de chaque agent.
[D62](docs/kernel.md#coordination-contingency) lie un freinage à
un instant unique. [D101](docs/kernel.md#coordination-mixed-braking)
qualifie le choix d'une nouvelle branche à une frontière observée
du groupe avec preuve du suffixe. Une dépendance déjà admise doit
pouvoir tolérer plusieurs instants de bascule déclarés sans élargir
silencieusement la preuve physique.

### Travail et critères de fin

1. Auditer `MovementContingency`, les bornes de séparation et le
   permis qui protège la dépendance. Déterminer les instants
   représentables, la couverture nécessaire et le coût des preuves
   par branche ou par enveloppe commune.
2. Qualifier une fenêtre sous quotas, avec un domaine de bascule
   explicite et une preuve couvrant chaque instant que l'hôte peut
   réellement sélectionner. Conserver le nominal avant la bascule
   et le maintien jusqu'à la libération observée. Lier l'alternative
   et la sélection au même permis et à la même observation.
3. Qualifier trois à cinq catégories ciblées. Couvrir une bascule
   possible à plusieurs instants, un conflit propre à un instant,
   le dépassement de la fenêtre, la péremption de la preuve et le
   coût sous quotas. Vérifier les effets et les reçus sous Windows,
   Linux et ASan/UBSan.

### Sources à confronter

- Les marges temporelles s'appuient sur des contraintes
  d'exécution explicites. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- Une fenêtre d'attente dépend des vitesses et de la décélération
  réalisable. [Ali et Yakovlev](https://arxiv.org/abs/2302.00776).
- La protection tient compte des trajectoires qui peuvent rester
  engagées pendant le délai. [Kondo et al.](https://arxiv.org/abs/2303.06222).

### P01 — Plusieurs frontières déclarées dans le même permis

Le permis conserve une seule révision pour la liste ordonnée des
freinages. Chaque branche emprunte l'engagement, l'observation et le
reçu d'origine. Elle couvre sa bascule exacte, le freinage et le
maintien jusqu'à la fin de la dépendance. Le noyau compare chaque
branche au mouvement dépendant avec le même balayage et le même
budget. L'hôte possède les profils et leurs emplacements.

Le simulateur sélectionne la première frontière encore accessible.
Il continue sur le nominal jusqu'à celle-ci, puis conserve la
branche choisie pendant le freinage et le maintien. Une demande
après la dernière frontière conserve le nominal protégé. La
protection et le reçu d'arrêt restent liés à la libération physique
de la dépendance. Un remplacement de la liste après la preuve
périme le permis avant l'effet.

L'union géométrique des branches remplirait parfois l'espace libre
entre elles. Une fenêtre continue demanderait de prouver aussi
les profils intermédiaires et leur réalisabilité. Le premier
contrat expose les frontières que l'hôte peut atteindre et prouve
toutes celles qu'il lui permet de sélectionner. Il garde une
preuve temporelle et physique pour chacune, conformément aux trois
sources ci-dessus. Les dates intermédiaires restent hors domaine.

### Validation de P01 et clôture

[D102](docs/kernel.md#coordination-switch-window) qualifie les
cinq catégories. Deux bascules distinctes sont observées sur les
deux domaines et une demande tardive conserve le nominal. Un
conflit dans la seule branche tardive refuse tout le permis. Les
révisions, la couverture et les quotas refusent les effets non
prouvés. Les 20 tests natifs, deux tests Studio et le SDK installé
passent sous Windows et Linux. Sept catégories passent sous
ASan/UBSan.

T20e est qualifiée pour les frontières déclarées d'un engagement
sur l'hôte synchronisé. Les intervalles continus et les
interactions entre plusieurs inscriptions restent au backlog.
