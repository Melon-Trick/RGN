# Sources du cahier des charges

Consultation du 3 novembre 2026. Les groupes P01–P06 du
[cahier des charges](../../cahier_des_charges.md) sont des propositions de synthèse,
pas des architectures approuvées. Une source prouve seulement les faits indiqués.
Les références ne constituent pas une décision d’intégration de bibliothèque.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S01 | Reynolds, [Steering Behaviors for Autonomous Characters, 1999](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) | Séparation sélection/steering/locomotion et composition ; pas une preuve de naturalité pour tous les jeux. |
| S02 | Pivtoraiko, Knepper, Kelly, [State Lattices, 2009](https://publications.ri.cmu.edu/differentially-constrained-mobile-robot-motion-planning-in-state-lattices) | Enchaînement de mouvements selon état et dynamique ; la discrétisation et le modèle conditionnent les garanties. |
| S03 | OMPL, [State Validity Checking](https://ompl.kavrakilab.org/stateValidation.html) | Validation d’état et de mouvement fournie par l’intégration ; l’échantillonnage peut manquer une collision. |
| S04 | OMPL, [Optimization Objectives](https://ompl.kavrakilab.org/core/optimizationObjectivesTutorial.html) | Objectifs de coût séparés du planificateur ; ne définit pas notre héritage de configuration. |
| S05 | van den Berg et al., [ORCA](https://gamma-web.iacs.umd.edu/ORCA/) | Évitement réciproque local sous hypothèses ; pas une garantie générale d’arrivée. |
| S06 | RVO2, [Parameter Overview](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/params.html) | Voisinage, horizons et paramètres par agent ; tronquer trop le voisinage compromet la sécurité. |
| S07 | Detour, [dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) | Capacité explicite de nœuds et requêtes fractionnées ; pas une preuve de mémoire constante ni un algorithme incrémental équivalent à D* Lite. |
| S08 | Koenig, Likhachev, [D* Lite, 2002](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) | Réutilisation d’informations entre recherches ; état conservé à mesurer et hypothèses de graphe à respecter. |
| S09 | Botea, Müller, Schaeffer, [Near Optimal Hierarchical Path-Finding, 2004](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) | Abstraction de régions et réduction de recherche sur grilles ; compromis de qualité et de prétraitement, pas de garantie directement transposable aux mouvements hôtes. |
| S10 | Dergachev, Yakovlev, [Reciprocal Collision Avoidance and Locally Confined MAPF, 2021](https://arxiv.org/abs/2107.00246) | Met en évidence des blocages locaux et étudie une résolution supplémentaire ; n’impose pas MAPF/CBS à RGN. |
| S11 | Detour, [dtQueryFilter](https://recastnav.com/classdtQueryFilter.html) | Sépare exclusion et coût ; les conditions du planificateur restent à respecter. |
| S12 | Detour, [dtNavMesh](https://recastnav.com/classdtNavMesh.html) | Géométrie tuilée avec ajout/retrait ; ne fournit pas à lui seul la recherche hiérarchique globale proposée. |
| S13 | Nav3D, [dépôt officiel](https://github.com/darbycostello/Nav3D) | Référence d’organisation volumique sparse et de navigation ; les performances annoncées ne sont pas une comparaison à RGN. |
| S14 | Gregg, [FlameGraph](https://github.com/brendangregg/FlameGraph) | Visualisation de piles échantillonnées ; à distinguer du temps de bout en bout et des mesures mémoire. |

Les trois sources de chaque proposition désignent des travaux/projets distincts.
S05 et S06 ne comptent donc jamais ensemble comme deux fondements indépendants
d’une même proposition. Un même résultat mathématique doit être relu au niveau
du papier avant de revendiquer sa garantie dans un futur contrat RGN.

Les choix du support, du transport et du générateur de bindings sont **ouverts** :
aucun outil n’est sélectionné sans comparaison dédiée et trois sources pertinentes.
Le fichier `docs/edgn/steering.txt` appartient à l’utilisateur ; son inventaire est
une exigence de discussion, pas une preuve scientifique ni 126 algorithmes livrés.
