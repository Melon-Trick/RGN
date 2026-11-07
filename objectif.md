# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T29 — Mesurer la résidence des parcours régionaux simultanés

### Contexte et exigences

U07–U09 demandent une navigation multi-agent, à longue distance et sous
budgets explicites. Le [banc D95](docs/kernel.md#regional-route-scale)
mesure les fenêtres Ground et Volume d'un trajet isolé. Le
[détour Studio](docs/studio.md#studio-regional-recovery-desktop) vérifie
la fermeture d'un port et la reprise physique d'un agent. Le budget de
fenêtre ne décrit pas la mémoire réellement partagée entre plusieurs
agents. Qualifier d'abord ce point et les effets d'une invalidation
sélective avant de fixer un objectif de capacité.

### P01 — Séparer détail commun, état de trajet et admission

Commencer par des parcours intercalés sur une même topologie Ground ou
Volume. Le fournisseur existant peut partager les données immuables
d'une révision. Mesurer leur coût une fois sous un quota partagé, puis
mesurer les guides, crédits et baux propres à chaque trajet. Un
changement de région périme uniquement les emprunts qui en dépendent.
Le provider doit pouvoir signaler la couverture manquante et refuser
un nouveau chargement lorsque le plafond est atteint. Conserver
chaque autorité physique et les règles existantes d'admission.

Une copie du détail par corps simplifie la durée de vie mais augmente
la résidence avec la population. Un cache global sans plafond masque
ce coût. Les recherches intercalées isolent le partage de données.
Elles ne qualifient la coordination que lorsqu'un test exerce aussi
l'admission conjointe avec des observations physiques. Le périmètre
initial reste un corpus contrôlé, sans objectif de débit produit.
[Botea, Müller et Schaeffer, abstraction de régions](https://www.researchgate.net/publication/228785110_Near_optimal_hierarchical_path-finding_HPA) ·
[Silver, recherche coopérative fenêtrée](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[van den Berg et al., évitement local et hypothèses de couverture](https://gamma-web.iacs.umd.edu/ORCA/)

### P02 — Mesurer le partage à la frontière du fournisseur

Les sources Ground et Volume incorporent l'identité du corps dans
leurs demandes de mouvement. Le banc partage le maillage ou le volume
sparse par révision, avec une source privée par corps sous le quota de
la fenêtre. Il compare la même construction native avec et sans partage.
Un fournisseur de test propriétaire du quota partagé sérialise les
acquisitions et remet les baux aux fenêtres. Aucun partage mutable de
source ni changement d'API pour cette mesure. Les compteurs distinguent
les allocations PMR et les contrôles fixes hors PMR. Une table de test
bornée suffit à mesurer la durée des baux et le refus de quota avant
d'étudier un cache destiné à la production.
[Detour, maillage et état de requête](https://recastnav.com/classdtNavMeshQuery.html) ·
[OpenVDB, arbre et accès à la grille](https://www.openvdb.org/documentation/doxygen/overview.html) ·
[C++, propriétaires faibles et verrouillage](https://eel.is/c++draft/util.smartptr.weak)

### Critères de fin

1. Exercer plusieurs parcours sur les mêmes régions et vérifier
   l'arrivée physique et la restitution des baux pour chaque corps.
2. Comparer au banc isolé à longueur et géométrie égales. Séparer
   données partagées, données privées, travail et pic résident.
3. Rendre un port indisponible pour un des trajets. Vérifier sa
   reprise ou son arrêt confirmé et la poursuite du trajet indépendant.
4. Exercer le plafond partagé et vérifier le refus déterministe,
   la conservation des baux actifs et leur restitution finale.

### Prochaine action

Auditer le fournisseur synchrone, la durée de vie des vues résidentes
et les compteurs de D95. Monter le premier banc natif intercalé sur
les contrats existants, mesurer le partage réel et vérifier quels
coûts sont actuellement hors PMR avant de modifier un contrat.
