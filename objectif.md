# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20f : composer des protections de permis simultanées

### Contexte et exigences

U02, U03, U07 et U19 demandent une coordination à plusieurs agents
avec des preuves liées aux mouvements réellement engagés.
[D100](docs/kernel.md#coordination-permit-revocation) conserve la
protection d'une inscription retirée jusqu'à sa frontière observée.
[D102](docs/kernel.md#coordination-switch-window) borne les
alternatives qu'un pair peut prendre sous un permis.
Le pilote tient une seule dépendance. Un corps peut être protégé
par plusieurs permis simultanés avec des échéances différentes.

### Travail et critères de fin

1. Auditer l'inscription, les clés des reçus et le contrôle du pair
   protégé. Définir le propriétaire des inscriptions et la règle de
   composition quand plusieurs dépendants couvrent le même corps.
2. Qualifier sous quotas des inscriptions simultanées sans libérer
   les autres protections lors du retrait ou du règlement de l'une.
   Conserver les bornes de toutes les preuves en vigueur lors d'une
   avance ou d'une bascule. Refuser une combinaison incompatible
   avant effet. Garder les reçus et l'autorité par corps existants.
3. Qualifier trois à cinq catégories ciblées avec au moins trois
   corps. Couvrir des échéances distinctes, une révocation avec reçu
   inconnu, une incompatibilité de branches ou d'horloges et les
   quotas. Vérifier les effets observés sous Windows, Linux et
   ASan/UBSan.

### Sources à confronter

- Le calendrier d'exécution représente les dépendances physiques
  et leur ordre. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- Les trajectoires engagées conservent leur rôle pendant les
  délais et les nouvelles propositions. [Kondo et al.](https://arxiv.org/abs/2303.06222).
- L'identité d'une commande distingue un effet réconcilié d'une
  nouvelle opération. [RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### P01 — Composer les inscriptions chez le propriétaire hôte

Le coordinateur de l'hôte emprunte des emplacements bornés. Chaque
emplacement conserve l'inscription D100, les pairs, leurs sources et
leurs alternatives immuables. L'admission compare les reçus appliqués
de tous les pairs avant de lier le permis au premier effet. Chaque
dépendant conserve son propriétaire et son reçu. Le retrait et la
libération visent uniquement l'inscription concernée.

Le corps protégé reste engagé jusqu'à la plus tardive des échéances.
Chaque avance vérifie aussi les frontières et les horloges de toutes
ses inscriptions. Un dépendant avance après ses pairs. Un pair attend
que les dépendants aient rattrapé son pas avant de poursuivre.
L'hôte doit ordonner ces événements sur son horloge commune.

Le nominal appartient à toutes les preuves. Une bascule doit
appartenir à l'intersection des branches déclarées, par instant et
identité de profil. Si l'intersection est vide, l'hôte poursuit le
nominal protégé. Une branche déjà appliquée reste liée à son instant.
Les recherches de branche et les contrôles avant effet consomment
le quota de travail. Les lectures d'échéance parcourent seulement
les emplacements et les pairs bornés à la composition.

Une protection unique écraserait les échéances et les preuves des
autres dépendants. Une union d'alternatives permettrait un mouvement
qu'un dépendant n'a pas vérifié. Les trois références ci-dessus
motivent l'ordre des événements, la conservation des engagements
et les identités des effets réconciliés.

### Validation de P01 et clôture

[D103](docs/kernel.md#coordination-simultaneous-permits) qualifie
deux inscriptions avec trois corps et des échéances à 1 s et 2 s.
La bascule à 0,75 s figure dans les deux preuves. Le test retire
un permis pendant la réconciliation de son premier effet et
conserve l'autre jusqu'à son endpoint. Un retard d'horloge et un
quota insuffisant refusent le prochain effet. Les 17 tests ciblés
passent sous Windows et Linux, et cinq catégories sous ASan/UBSan.

T20f est qualifiée sur l'hôte synchronisé. Le parcours interactif
et les autres hôtes restent au backlog.
