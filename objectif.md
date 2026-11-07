# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T37 — Qualifier un parcours coordonné Ground dans Studio

### Contexte et exigences

Le [goulet natif T20a](docs/kernel.md#coordination-slot-replay) exerce
déjà des créneaux sur support et en volume. Le
[conducteur Studio T21a](docs/studio.md#coordinated-volume-desktop) applique
et observe des parcours coordonnés en Volume. Son raccord de route,
ses poses initiales et la durée du créneau dépendent du profil Volume.
U02, U06 et U07 demandent de réutiliser les services sous les contraintes
physiques du domaine. Ce lot qualifie le support horizontal de l'hôte de
développement et prépare la qualification sur d'autres hôtes.

### P01 — Fournir les routes et contacts Ground au conducteur commun

Auditer le raccord actuel entre NavigationBuilder, le calendrier et
ForceGroup. Résoudre les poses et les supports par l'oracle Ground.
Comparer un profil explicite de mouvement continu avec une durée de
créneau commune à une composition de phases de durées différentes.
La première tranche qualifie un profil à jonctions au repos. Ses
maintiens, départs et arrêts doivent conserver le support observé.
Le provider du domaine prépare ses séquences. Le calendrier et le
protocole de publication conservent leurs responsabilités communes.

Un pilotage local peut adapter les vitesses dans un corridor et doit
respecter l'autorité de l'hôte. Le calendrier sérialisé du banc couvre
les passages incompatibles dans son horizon. Une coordination à
horizon glissant reste une option pour un groupe ou un trajet plus
grand. Mesurer la résidence et le travail sur le banc Ground, avec
les mêmes garde-fous de séparation et de réception que le Volume.
[Detour Crowd, corridor et contrôle local](https://recastnav.com/group__crowd.html) ·
[Hönig et al., exécution et progression observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Li et al., résolution à horizon borné](https://arxiv.org/abs/2005.07371)

### P02 — Profil de créneau et repères de l'hôte

La scène Ground sélectionne un seul mouvement continu déclaré par Studio.
Sa durée résolue fixe le créneau commun aux déplacements et aux maintiens.
Les phases préparées doivent commencer et finir au repos. Les variantes à
durées hétérogènes nécessiteraient un calendrier capable de représenter
leurs recouvrements. Le banc garde le calendrier et l'admission actuels.

Ground utilise le repère physique du maillage et l'oracle de contact pour
ses deux corps. Volume conserve son repère physique local. Une édition
garde le domaine et le repère, et revalide les poses et les appuis des deux
corps avant publication. Le maintien est un mouvement soumis au même
contrôle de séparation que le déplacement. Ces choix appliquent les
références P01 au profil à jonctions au repos. Les réactions à des écarts
en cours de créneau et la coordination à horizon glissant restent ouvertes.

### Critères de fin

1. Deux corps issus de routes du provider Ground arrivent au but dans
   l'hôte de forces avec des appuis observés et une séparation vérifiée.
2. Exercer le maintien, l'interruption et un refus avant effet. Vérifier
   l'autorité et les reçus sur les deux corps.
3. Mesurer navigation, actuation et résidence. Rejouer les régressions
   directes de la coordination Volume et du parcours Ground.

### Prochaine action

Isoler dans le conducteur les hypothèses de modèle unique, de durée et
de pose Volume. Rejouer le goulet de référence Ground, puis connecter
les séquences et les contacts de Studio au même calendrier.
