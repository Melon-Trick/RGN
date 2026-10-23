# Refonte transversale — ARCH-001

## État vérifié au 30 septembre

ARCH-001 reste ouvert. Les tranches Studio ci-dessous sont intégrées sur `main`.
Elles partagent les services natifs et conservent GUI/headless ; elles ne
certifient pas toutes les familles du projet. Le passage élargi final couvre
21 contrats, en 81,75 s, avec 144 rapports natifs équivalents hors chronométrages.

| Frontière | Contrat / propriétaire | Preuves |
| --- | --- | --- |
| Construction | `INavigationBuilder`, étapes Ground/variantes/Volume sans Document/Runner/Jolt | [Construction](../test/benchmarks/reports/studio-navigation-build-20260930/README.md) |
| Jobs | `IScenePreparer`, candidat propriétaire et `SingleTask` ; publication sur le propriétaire | [Jobs](../test/benchmarks/reports/studio-jobs-20260930/README.md) |
| Recettes de rendu | `ISceneView` / `IRenderSink`, couches sans GUI ni Runner | [Rendu](../test/benchmarks/reports/studio-render-layers-20260930/README.md) |
| Caméra | Projection/orbite sans fenêtre, 144 combinaisons | [Caméra](../test/benchmarks/reports/studio-camera-20260930/README.md) |
| Ressources graphiques | `IViewportRenderer`, cibles/contextes/pipelines Sokol par RAII | [Backend](../test/benchmarks/reports/studio-viewport-backend-20260930/README.md) |
| Gestes UI | Étapes viewport, peinture/undo, placement et gizmo | [Contrôles](../test/benchmarks/reports/studio-viewport-input-20260930/README.md) |
| Sélection | `PointerInput` / `ISelectionHost`, contexte emprunté, commandes sans Application/Runner/GUI | [Port et substitution](../test/benchmarks/reports/studio-selection-port-20260930/README.md) |
| Admission | `ActorObservation`, modèles par registre natif, étapes individuelles/de groupe | [Admission](../test/benchmarks/reports/studio-admission-20260930/README.md) |
| Reconstruction | Cycle de vie séparé de la composition, publication de continuation conservée | [21 contrats et replays](../test/benchmarks/reports/studio-reconstruction-20260930/README.md) |

Les captures natives Ground/Volume/terrain des tranches de rendu sont identiques
pixel par pixel. Les derniers refactors de préparation reposent sur les contrats
et replays ; ils ne revendiquent pas de nouvelles captures ni de gain de vitesse.

Les commandes ont ensuite été découplées d’Application : sept contrôles ciblés
passent, dont une substitution liée sans Runner/GUI. Les autres responsabilités de session identifiées ont depuis leurs propriétaires
et phases réconciliés dans la revue finale courante ; les constats historiques
ci-dessous conservent leur périmètre et les dettes globales restent ouvertes. L’annulation d’un job peut
empêcher sa publication, mais n’interrompt pas le calcul natif de construction.
Les comptes locaux de tests ne valent pas certification globale C++/C/Java.

Décision du22octobre : migration des propriétaires avant toute fonctionnalité.
Les extractions alors identifiées et leur réconciliation sont achevées dans la
[revue du23octobre](../test/benchmarks/reports/architecture-migration-20261023/README.md).
Cette qualification ne ferme pas les dettes globales ARCH-001 ni les fonctions
PLAN-001. L’objectif général reste suspendu ; travail seul sur `main`.
Ce plan conserve les obligations de [CODE_REVIEW.md](../CODE_REVIEW.md).

Checkpoints du 30 septembre : transport Java séparé en propriétaires et 46 familles
d'appels ; mécanisme FFM et contexte ABI partagés, gardes/parité/publication validés.
Kernel technique natif isolé, identifiants et file prioritaire inclus, lié sans
Engine et validé en complet/minimal.
Options de vue Studio isolées du document et liées sans Engine/physique/graphique.
Contrats d’acteurs et timeline séparés des orchestrateurs, avec gardes transitifs.
Verdicts de rapports et écriture atomique isolés des adaptateurs scène/runner.
Les codecs d’acteurs et de scène composent des étapes nommées ; la scène et son
édition sont liées sans Runner/Jolt. Les phases Runner et le codec de formations sont désormais qualifiés ;
les obligations globales ARCH-001 restent ouvertes ; [preuves](../test/benchmarks/reports/studio-scene-codec-20260930/README.md).
Les contrôles d’exécution et étapes Studio identifiés sont réconciliés dans la revue finale ; les audits de qualité globaux restent ouverts.
Le mécanisme coopératif d’annulation/échéance est désormais dans le kernel ;
`QueryControl` garde ses champs et observateurs métier. Contrats autonomes, 28
contrôles, Java et cinq consommateurs passent ; [preuves](../test/benchmarks/reports/kernel-execution-20260930/README.md).
La géométrie des corps/objets possède désormais sa cible commune : le test d’un
acteur seul révélait deux symboles dépendant de la scène. La boîte est extraite
du terrain du laboratoire, sans recopier sa génération ni importer sa persistance.
[Preuves](../test/benchmarks/reports/studio-geometry-20260930/README.md).
Les pinceaux de terrain sont maintenant une famille de stratégies indépendante,
avec validation/déformation communes et résultats exacts sur 288 configurations.
[Preuves](../test/benchmarks/reports/studio-brush-strategies-20260930/README.md).
Les anciens contrats plats du document, de l’édition et des programmes sont
retirés : propriétaires `scene`, `scene/editing`, `actors/behavior`, corps de code
conservés et tous les consommateurs Studio compilés. Les responsabilités restantes
du Runner et du rendu ne sont pas considérées comme réglées par ce rangement.
[Preuves](../test/benchmarks/reports/studio-packages-20260930/README.md).

Les étapes privées d’action Engine sont séparées avec contexte emprunté et garde
cognitif à 25 ; `updateImpl` passe de 113 à 57, étapes ≤ 20. 30 contrats/Java puis
sept consommateurs passent. Le lot suivant sépare suivi/départs : complexité
finale 13, étapes mouvement ≤ 14, neuf comparaisons de corps, mêmes contrats
rejoués. [Preuves du suivi](../test/benchmarks/reports/session-movement-phases-20260930/README.md).
[Preuves](../test/benchmarks/reports/session-action-phases-20260930/README.md).

Publication corporelle Studio isolée : certification Runner 30 → 14, publication
41 → 5 ; helpers ≤ 16. Contrat autonome, cinq contrôles ciblés, six replays et
144 rapports équivalents hors chronométrages. [Preuves](../test/benchmarks/reports/studio-motion-publication-20260930/README.md).
Le couplage ORCA du Runner est depuis remplacé par `IAvoidanceRuntime` :
adaptateur borné/non borné, capacités natives conservées, 960 pas directs
équivalents et 144 rapports Studio conformes. [Preuves](../test/benchmarks/reports/studio-avoidance-runtime-20260930/README.md).
Les autres responsabilités Runner restent en revue ; les frontières de rendu sont traitées ci-dessus.

## Contrat d'une fonctionnalité

Chaque comportement possède un propriétaire identifiable : contrat, configuration,
orchestration, stratégies/adaptateurs, composition et tests de substitution.
Le consommateur utilise le contrat. Ajouter un algorithme ou backend ne doit pas
modifier la certification commune ni recopier la gestion des quotas et erreurs.
Une composition satisfait elle aussi un contrat explicite.

Interfaces dynamiques, concepts et tables de fonctions typées sont choisis selon
le besoin d'extension et les coûts. Les codecs, types valeurs et helpers purs ont
des contrats de données et de calcul ; les tests vérifient leurs invariants.
Une même interface ne doit pas effacer les distinctions Ground/Volume/Surface.

## Ordre et livrables

| Étape | Travail concret | Preuve de sortie |
| --- | --- | --- |
| Inventaire | Réconcilier la carte des frameworks, les propriétaires, dépendances et constats de revue avec les fichiers réels | Chaque module propriétaire classé ; manques et cycles nommés |
| Transport Java | Extraire les codecs métier de `NativeMemory`, organiser `internal`, isoler chargement, ABI, appels, ownership et exécution | Anciens corps de conversion conservés, parité FFM/layouts, publication, imports contrôlés |
| Kernel/runtime natif | Séparer primitives techniques et types de navigation ; partager mémoire, budgets, annulation, ordonnancement, diagnostics et mécanismes de registres | Frontières CMake, compatibilité des headers, ownership/réentrance, absence d'allocations supplémentaires non évaluées |
| Fonctionnalités natives | Revoir chaque famille ci-dessous, séparer contrats, orchestration, implémentations et sélection | Tests communs de substitution, enregistrement contrôlé, absence de consommateurs liés à un concret sans justification |
| Engine et bindings | Découper les responsabilités de session, requêtes, prévisions, publication et cycle de vie ; garder les adaptateurs sans algorithmes recopiés | Contrats C++/C/Java, exceptions, fermeture, annulation, états périmés et ABI compatibles |
| Studio | Séparer édition, import/persistance, jobs, commandes, simulation, timeline, rapports et rendu | GUI/headless sur les mêmes services ; scènes conservées, caractérisation et replays natifs |
| Gardes et revue globale | Vérifier dépendances, cycles, ownership, complexité, duplication et branches conditionnelles | Rapports à portée explicite ; candidats restants traités ou justifiés, fixtures négatives des gardes |
| Documentation et clôture | Mettre à jour cartes, exemples d'extension, règles et suivi ; enlever les instructions devenues contradictoires | Un nouvel intervenant retrouve les contrats sans reconstruire l'historique ; aucune case fermée sans preuve |

Les dépendances imposent l'ordre à l'intérieur d'une étape. Une tranche migre ses
consommateurs et retire son ancien chemin avant d'en ouvrir une autre. Les
déplacements de fichiers seuls ne constituent pas une extraction de responsabilité.

## Familles à couvrir

| Famille | Responsabilités à distinguer |
| --- | --- |
| Mondes et terrains | Représentation, construction, édition, snapshots, projection, support et inspection |
| Streaming et résidence | Chargement, éviction, cache, invalidation, LOD et observation des agents |
| Recherche | Graphes, objectifs/coûts, A*/Dijkstra et autres stratégies, batch, incrémental et flow fields |
| Construction des routes | Corridor, raffinement, edge cutting, certification du gabarit et transitions |
| Lissage | Courbes, optimiseurs, objectifs de dégagement/centrage, composition et certification |
| Exécution | Suivi, déviation/replan, contraintes cinématiques, modèles physiques, actions et interruptions |
| Steering et avoidance | Intentions, voisinage, solveurs, prévisions, admission et publication atomique |
| Coordination | Congestion, réservations, horaires, récupération, formations et CBS |
| Calcul | Contrat commun, budgets, transferts, sélection et implémentations CPU/GPU |
| Extensions hôtes | Providers, stratégies, callbacks, registres typés, plugins et durées de vie |
| Consommateurs | Engine, C ABI, Java, Studio, sérialisation, debug et outils de validation |

Les primitives génériques restent dans des frameworks cohérents, avec des
consommateurs réels. Les réservations spatio-temporelles restent une fonctionnalité
du domaine. Aucun noyau universel ne doit porter toutes les décisions ou tous les
états du projet ; aucune dépendance implicite par service locator.

## Validation et limite de clôture

Réutiliser les builds et `tools/test/development.py`. Une migration Java de transport
exige les contrats Java, Spotless, Javadoc, FFM, layouts et publication ; elle ne
justifie pas de rejouer tous les benchmarks natifs inchangés. Une modification
d'algorithme ou de chemin chaud exige les régressions historiques, corpus Recast,
mondes édités, deux sens, contrôles de ressources et mesures appropriées.

La conformité exige des frontières contrôlées, responsabilités examinées,
implémentations substituables et consommateurs validés. Ni un pourcentage arbitraire,
ni l'absence de clones textuels, ni une suite verte isolée ne certifie la perfection.
Les constats non vérifiés restent ouverts dans la matrice et `remaining.md`.

Poursuivre PLAN-001 en appliquant ces règles dans chaque tranche. L'ancien
blocage 118/128 est corrigé dans les quatre ordres retenus ;
[preuve](../test/benchmarks/reports/crowd-arrival-20261001/README.md).
Les neuf autres blocages locaux Ground et les limites des quatre chantiers
restent dans [le suivi courant](../remaining.md), sans clôture d'ARCH-001.
