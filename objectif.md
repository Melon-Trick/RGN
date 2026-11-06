# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19c : fenêtre régionale et raccord physique

### Contexte et exigences

Le cahier des charges demande des trajets très longs avec une quantité
bornée de données détaillées par agent. La [référence D85](docs/kernel.md#long-distance-baseline)
et l'[index D86](docs/kernel.md#ground-proposal-index) réduisent le travail
local mesuré. Le builder conserve encore le monde fourni et prépare toutes
les phases du trajet. Il faut pouvoir chercher et exécuter la prochaine
portion avec une fenêtre limitée, puis libérer ses données quand l'agent
a franchi un raccord observé. Les mêmes modèles, contraintes de corps
et règles d'admission doivent servir au sol et en volume.

### Travail et critères de fin

1. Auditer les propriétaires Ground, Volume et `JoinedMovementSource`.
   Définir une fenêtre régionale immuable, avec bornes, identités
   stables sous révision, couverture explicite et quotas de chargement/
   préparation. Distinguer une région manquante, une frontière fermée,
   un monde révisé et un refus de ressources. Garder le chargement
   explicite et les fournisseurs géométriques indépendants du planning.
2. Raffiner et préparer un passage dirigé à partir d'états canoniques
   dans une fenêtre locale. Réutiliser les providers et la validation
   commune, avec un lien dont le corps, la posture, la vitesse et le
   repère restent cohérents des deux côtés. Une absence de preuve ou
   un changement de révision doit empêcher l'admission du passage.
3. Qualifier la progression entre plusieurs fenêtres avec l'autorité
   existante et une observation de frontière. Mesurer la résidence et
   le travail en augmentant le nombre de régions à fenêtre égale.
   Utiliser une suite de ports déclarée par l'hôte pour isoler ce
   contrat. La recherche globale des ports aura sa tranche dédiée.
4. Qualifier trois à cinq catégories, dont des franchissements Ground
   et Volume, couverture/révisions et refus sous quotas. Vérifier
   l'exécution observée, la libération de l'ancienne fenêtre et les
   régressions directes sous Windows/Linux et ASan/UBSan.

### Sources à confronter

- Le maillage tuilé sépare références locales et identité de tuile.
  Adapter le principe aux révisions et à la disponibilité hôte.
  [Detour](https://recastnav.com/DetourNavMesh_8h_source.html).
- Les raccords locaux peuvent être raffinés au fur et à mesure. Le
  choix global des ports peut influer sur le coût et reste séparé
  de la preuve physique du segment.
  [Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf).
- Une hiérarchie volumique creuse sépare le repère d'index et la
  représentation du monde. Elle ne fixe pas la résidence du planning.
  [Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

### P01 — Deux sources régionales possédées, un raccord existant

Ground garde son maillage et son sampler. Volume garde son octree. Les
sources natives empruntent ces données, et `JoinedMovementSource` emprunte
les deux sources et la table des liens. `NavigationPlan` retire sa requête
après préparation. La séquence conserve les modèles et états physiques,
et l'autorité emprunte encore le monde, le quota et la ressource.

Une fenêtre de passage demande explicitement deux sources au fournisseur
hôte, par identité et révision attendues. Elle possède les deux résultats
et la description de l'unique port dirigé, sous un quota PMR commun de
chargement. Les objets partagés préexistants restent à la charge de
l'hôte. Le corps est commun. Les états désignés sont résolus dans le
repère physique par `JoinedMovementSource` et contrôlés dans les bornes
déclarées. Le port absent représente une frontière fermée dans la vue.
Une région absente, une révision différente ou un quota refusé interrompent
le chargement avec leurs statuts propres. Le solveur décide ensuite de la
connexité du graphe connu. Le monde contrôle toujours le balayage.

Charger toutes les régions retiendrait leur détail. Une carte globale de
ports pourrait choisir l'itinéraire mais ne prouverait pas le passage. La
fenêtre de deux régions isole la charge du prochain passage sans déplacer
la responsabilité de l'admission. Les IDs locaux restent dans le domaine
de révision de leur région. Les IDs composés ne sortent pas de la fenêtre.
Detour motive la séparation des références, HPA* celle du raffinement et
VDB celle du repère volumique. Les limites restent celles des sources
locales et du monde hôte, dont la couverture physique est distincte des
bornes de la fenêtre.

### Validation de P01

Le [lot D87](docs/kernel.md#regional-movement-window) qualifie le chargement,
le raccord préparé, les révisions et la libération des ressources au
chargement. Les 16 tests ciblés et les consommateurs des SDK passent
sur Windows et Linux. Les cinq catégories passent aussi sous ASan/UBSan.
L'exécution et la rotation des fenêtres restent dans T19c.

### Prochaine action

Raccorder la fenêtre à l'autorité d'exécution et mesurer sa rotation
sur plusieurs passages. Vérifier les révisions du raccord jusqu'à
l'admission, puis attendre un reçu appliqué et résolu avant de libérer
une fenêtre utilisée. Un reçu inconnu conserve les ressources et
l'autorité. Étudier un point de relais maintenable par l'hôte et le
cas d'une continuation sous la même autorité à vitesse non nulle.
