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

### Prochaine action

Tracer la durée de vie des vues et des phases préparées, comparer
l'assemblage local à la rétention d'un graphe complet, puis décider du
contrat d'une fenêtre et du témoin de franchissement avant le code.
