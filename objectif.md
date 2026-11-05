# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16i : admission du suivi orienté par Plan et Session

### Contexte et exigences

U06 et U19–U22 demandent une composition sélectionnable depuis les
builders natifs. [D69](docs/kernel.md#oriented-path-following)
qualifie un arc avec le builder de suivi explicite. Les façades
[Plan et Session](docs/kernel.md#owner-following) transmettent déjà
au même propriétaire les guides et les politiques de suivi linéaire.
La capacité orientée doit être disponible sur ces deux points d'entrée
avec la même provenance, les mêmes quotas et la même autorité.

### Travail et critères de fin

1. Auditer `NavigationFollowingSettings`, `NavigationFollowingInput`
   et `prepareFollowing`. Comparer une sélection de mode dans le
   profil, une capacité fournie à l'admission et une façade séparée.
   Documenter les durées de vie de l'hôte, des clés, des modèles
   et du PMR. Utiliser S18 (ownership explicite), S74 (durées de
   vie des objets partagés) et S55 (annulation et résultat observé)
   du [catalogue](docs/research/refoundation_sources.md), puis vérifier
   les références primaires avant de choisir le contrat public.
2. Raccorder la sélection au même builder, au profil effectif et
   à la transaction existante de transfert. Une observation vient
   du monde courant d'exécution. Toute incapacité ou incompatibilité
   est visible avant adoption. Le plan ou l'autorité existante reste
   disponible lorsqu'une adoption échoue. Les limites de la première
   composition orientée restent celles de D69.
3. Qualifier trois à cinq catégories ciblées. Vérifier un parcours
   orienté admis par chacune des façades, la sélection par profil,
   les éditions et révisions, les refus de capacité et l'autorité,
   ainsi que les quotas. Conserver les régressions du suivi linéaire
   et publier les preuves.

### Prochaine action

Relever les règles actuelles de copie de la sélection et de partage
des poids dans `NavigationConfigurationBuilder`, puis la frontière
entre la source de planning et le monde physique dans les deux
transactions `follow`. Définir l'entrée de sélection, la preuve de
capacité hôte et les garanties d'adoption avant le premier portage.
