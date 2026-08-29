# Fermeture des écarts fonctionnels du noyau

État vérifié le 29 août 2026. Cette matrice compare les capacités du noyau
engine-agnostic de BeyondTheStars aux catégories publiques de Mercuna. Elle ne
prétend pas remplacer les années de validation terrain d'un produit commercial.

| Domaine | Contrat BeyondTheStars | Preuve native |
|---|---|---|
| Mouvement physique | Registry de modèles remplaçables, ABI de plugin C, modèle véhicule avec traction, freinage, rapports, drag et risque de basculement ; modèle 6-DoF avec poussée, lift, drag, stall, inertie et gravité configurable | `spatial-runtime`, `plugin-host`, `advanced-runtime-benchmark` |
| Trajectoires | Courbes cubiques continues validées contre le volume, table de longueur d'arc, courbure, vitesse sûre, retargeting et détection automatique des déviations/cibles mobiles | `trajectory-shape` |
| Formes | Sphère, capsule et boîte orientée ; rayons de support directionnels dans context steering et ORCA ; obstacles cinématiques externes | `trajectory-shape`, `avoidance` |
| Mondes mobiles | Providers attachés à des repères versionnés, prédiction linéaire/angulaire, chemins relatifs rebasables et invalidation déterministe | `spatial-runtime` |
| Liens spéciaux | Transitions de proximité, sauts balistiques résolus et validés, contraintes vitesse/durée/gravité/directions, parcours guidés par points | `spatial-runtime` |
| Requêtes spatiales | Projection simple/batch, navigabilité batch, sampling déterministe, distance de chemin batch, points atteignables et échantillonnage régulier d'un chemin | `spatial-runtime` |
| Surface | Providers triangulaires, projection avec normale, activation locale COW, tuiles streamées par invokers, budgets, reconstruction runtime et liens automatiques | `surface-navigation` |
| Avoidance | ORCA et context steering, contraintes murales, formes directionnelles, exclusions dirigées, groupes, obstacles stationnaires/cinématiques et récupération de blocage | `avoidance` |
| Résolution | Régions non chevauchantes possédant chacune leur taille de voxel, assemblées dans une seule requête multi-volume | `spatial-runtime` |
| Produit | ABI C/C++, plugins, simulateur et diagnostics renderer-independent. L'outil interactif de validation visuelle constitue l'étape suivante explicitement séparée | `core-api`, `c-api`, `plugin-host`, `production-runtime` |

## Limites assumées

Les modèles physiques fournis sont des références déterministes destinées à la
prédiction et aux tests. Un moteur hôte peut enregistrer son propre modèle de
pneus, rigid bodies, aérodynamique ou vaisseau sans modifier le pathfinder.
L'éditeur, les composants spécifiques Unreal/Unity et les adaptateurs BT/EQS ne
font pas partie du noyau : leurs équivalents se brancheront sur les registries,
événements, snapshots et diagnostics existants.

La prochaine phase produit est un banc visuel connecté au simulateur. Il devra
afficher simultanément volumes/résolutions, surfaces, trajectoires, contraintes
ORCA, repères mobiles et transitions cinématiques, puis enregistrer les scénarios
et leurs métriques pour détecter les régressions.
