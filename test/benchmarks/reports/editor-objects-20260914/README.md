# Édition 3D et régions — 14 septembre 2026

Windows ARM64/Direct3D 11 et Linux ARM64/WSL/OpenGL, Release.
Les images proviennent du framebuffer natif, avec les mêmes matrices pour le rendu,
le picking et les poignées ImGuizmo. Elles ont été inspectées.

- Deux onglets : terrain et navigation/régions, caméras indépendantes et échelle isotrope.
- Huit primitives conservées comme objets : bloc, dalle, mur, rampe, escalier,
  échelle, colonne et passerelle. Transformations, sélection, duplication, suppression,
  aimantation et annulation/rétablissement. Schéma JSON 2 ; schéma 1 encore lisible.
- 15 IDs de régions natifs sur le donjon Recast, avec filtrage. Deux octets retenus
  par polygone source sont inclus dans le budget du provider ; aucune règle de navigation modifiée.
- 90/90 contrats CTest Linux, dont anciens corpus Recast, mondes édités, sens inverse,
  budgets et ABI. Contrats éditeur Windows et Linux : huit formes, ray picking,
  transformations, transaction refusée sans mutation, historique d'une manipulation,
  persistance et parcours Ground montant/descendant des rampes et escaliers.
- 30 fichiers de dépendances épinglées vérifiés. Clang-tidy : 12 unités possédées,
  puis rejeu des trois unités ajustées ; headers de l'éditeur et des nouveaux contrats inclus.
- L'audit complet et les captures automatiques sont archivés dans `validation.tar.gz`.
  Les candidats normalisés supplémentaires sont des accesseurs et les deux façades
  undo/redo d'une seule implémentation `restore` ; aucune promesse de zéro duplication sémantique.

Les durées visibles sont les mesures du processus courant. Pas de campagne temporelle
comparative relancée : REG-002 reste ouvert. Les échelles ne constituent pas encore
une action d'escalade exécutée ; macOS, physique et streaming complet restent ouverts.
La scène des régions isole le navmesh en masquant le terrain ; ses extrémités importées
ne définissent pas une route valide. Le croisement ORCA conserve son blocage symétrique explicite.

Rejeu : `python tools/editor/capture_scenarios.py --build <dossier-executables> --output <preuves>`.
Sous Linux sans écran : préfixer par `xvfb-run -a`. La commande exécute les contrats,
génère les scènes et capture cinq frames différentes sur chaque plateforme.

![Objets et poignées Windows](objects-windows.png)
![Régions du corpus externe](regions-windows.png)
![Objets Linux](objects-linux.png)
