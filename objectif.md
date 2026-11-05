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

**D70 — Sélection et admission communes.** La section de suivi
du profil sélectionne l'orientation avec les axes typés de D69.
Les poids linéaires et les clés orientées occupent l'un ou l'autre
du bloc immuable existant. Les clés sont validées et copiées sous
les limites de résolution, puis partagées lors d'une dérivation
sans remplacement. Le builder de politique possède sa sélection
durable. Il emprunte le monde physique et le PMR comme en D69.

La transaction `follow` vérifie le sous-type
`SteeringFollowingWorld` sur le monde physique qu'elle utilise.
Une capacité séparée fournie par l'appelant pourrait décrire un
autre monde. En Session, le snapshot de planning et le monde courant
restent distincts. En Plan, le monde, le budget et le PMR survivent
à l'exécution transférée selon le contrat de la façade. Un profil
orienté exige le transfert avec politique. Un échec ordinaire de
construction de cette politique préserve le guide avant publication.

S18 (C.146 et R.30) motive la vérification explicite d'une capacité
de classe et le choix d'un emprunt durant l'usage. S74 précise
la durée de vie des blocs immuables partagés, sans étendre celle
du PMR et du monde empruntés. S55 sépare adoption, résultat et
annulation. S126 motive le contrôle physique au moment de préparer
chaque mouvement. Une nouvelle façade doublerait la transaction
existante. Une sélection passée seulement à l'admission contournerait
les permissions de remplacement du profil.

Validation D70. Les 35 tests ciblés passent sur Windows et Linux,
dont les cinq cas Plan/Session, profil, capacité/quota et révision.
Les cinq passent aussi sous ASan/UBSan. Le format, le nommage ciblé
et les consommateurs du SDK installé passent. Plan sur support et
Session en volume retrouvent les écarts observés de D69. Le test
de capacité en Session utilise un snapshot orienté avec un monde
courant dépourvu de cette capacité.
