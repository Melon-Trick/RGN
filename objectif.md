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

### Prochaine action

Tracer les preuves, échéances et identités dans le pilote à une
dépendance. Identifier les contrôles qui doivent être communs
à toutes les inscriptions actives d'un corps.
