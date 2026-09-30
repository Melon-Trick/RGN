# Refonte transversale — ARCH-001

Admission Runner séparée : reset 51 → 9, observations et admission de modèles
sous `actors/runtime`. Six contrats, six replays, 144 rapports équivalents et
sept unités tidy ; [preuves](../test/benchmarks/reports/studio-admission-20260930/README.md).
Reconstruction depuis validée : 21 contrats Studio, 144 rapports équivalents.
Suite : autres responsabilités de session, découplage Application et revue globale.

Commandes de sélection/édition séparées de la lecture ImGui, observation explicite,
picking/drag/placement sous leur propriétaire. Six contrôles et six unités tidy
passent ; [preuves](../test/benchmarks/reports/studio-selection-20260930/README.md).
Admission/initialisation Runner validée dans la tranche suivante ; audit transversal ouvert.

Contrôles du viewport répartis en étapes UI cohérentes, cible autonome de
contrôleurs ; six tests, sept unités tidy et trois captures identiques passent.
[Preuves](../test/benchmarks/reports/studio-viewport-input-20260930/README.md).
Les commandes de sélection/édition sont depuis séparées (voir la tranche ci-dessus) ;
l’admission Runner est traitée dans la tranche ci-dessus.

Ressources graphiques Studio possédées par `IViewportRenderer` : contextes,
pipelines et cibles sont libérés par RAII avant la fermeture du backend.
Le viewport ne dépend plus de Sokol. Captures natives Ground/Volume identiques
et onglet terrain vérifié ; [preuves](../test/benchmarks/reports/studio-viewport-backend-20260930/README.md).
La prochaine tranche concerne les interactions du viewport et l’admission Runner.

Caméra Studio extraite dans `presentation`, sans fenêtre ni backend :
144 configurations et quatre contrôles passent. Les ressources graphiques et
les interactions restent la prochaine frontière de présentation.
[Preuves](../test/benchmarks/reports/studio-camera-20260930/README.md).

Rendu des couches Studio séparé derrière `ISceneView` / `IRenderSink`, sans
Application/Runner/ImGui/Sokol dans les recettes. Cinq contrats et neuf unités
tidy passent ; captures Ground/Volume identiques pixel par pixel.
[Preuves](../test/benchmarks/reports/studio-render-layers-20260930/README.md).
Restent la caméra, les ressources graphiques et l’orchestration des interactions.

Jobs Studio séparés : `IScenePreparer` et candidat propriétaire, durée de vie
asynchrone partagée dans `framework/tasks`. Six contrats passent, dont les
anciens imports/refus/continuations et la substitution du préparateur ; quatre
unités tidy passent. [Preuves](../test/benchmarks/reports/studio-jobs-20260930/README.md).
Le rendu et les autres responsabilités Runner restent à traiter ; l’annulation
du calcul natif de construction n’est pas ajoutée par cette extraction.

Construction Studio séparée sous `navigation/build` : port `INavigationBuilder`,
étapes Ground/Volume et cache de variantes sans Document/Runner/Jolt. Cinq
contrôles ciblés, six replays et 144 rapports identiques hors chronométrages ;
[preuves](../test/benchmarks/reports/studio-navigation-build-20260930/README.md).
Prochaine frontière : jobs, puis rendu ; ARCH-001 reste ouvert.

Décision du 30 septembre 2026 : priorité à la structure de tout le projet,
avant de poursuivre les quatre chantiers fonctionnels PLAN-001. Travail avec un
seul agent, par tranches intégrables sur `main`. Ce plan complète les obligations
de [CODE_REVIEW.md](../CODE_REVIEW.md) ; il ne déclare pas leur réalisation.

Checkpoints du 30 septembre : transport Java séparé en propriétaires et 46 familles
d'appels ; mécanisme FFM et contexte ABI partagés, gardes/parité/publication validés.
Kernel technique natif isolé, identifiants et file prioritaire inclus, lié sans
Engine et validé en complet/minimal.
Options de vue Studio isolées du document et liées sans Engine/physique/graphique.
Contrats d’acteurs et timeline séparés des orchestrateurs, avec gardes transitifs.
Verdicts de rapports et écriture atomique isolés des adaptateurs scène/runner.
Les codecs d’acteurs et de scène composent des étapes nommées ; la scène et son
édition sont liées sans Runner/Jolt. Les autres responsabilités Studio restent
à traiter ; [preuves](../test/benchmarks/reports/studio-scene-codec-20260930/README.md).
Les autres étapes Studio, contrôle d'exécution et revue globale restent ouvertes.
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
Les autres responsabilités Runner et le rendu restent en revue.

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

Après cette refonte, terminer successivement congestion/réservations,
LPA*/D* Lite/flow fields, formations/CBS puis GPU. Le refus du groupe de 128 agents
à 2,5167 s reste une régression fonctionnelle ouverte ; il n'est pas l'objectif
immédiat de la tranche architecturale Java.
