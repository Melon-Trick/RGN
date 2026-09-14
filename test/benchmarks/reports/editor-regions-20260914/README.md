# EDIT-001 — Relief, corridors et lisibilité, 14 septembre 2026

Windows ARM64 Release/D3D11 et Linux ARM64 Release/OpenGL sous Xvfb.
**91/91 contrats fonctionnels Linux**, **6/6 contrats Windows** (éditeur et corpus
Recast dungeon/undulating), **13 captures natives par plateforme**. Les captures
du relief, du corridor et du maillage ont été inspectées, dont le corridor Linux.

## Défaut et régression

La reconstruction consommait bien la géométrie modifiée. Le renderer remplissait
les seuls contours Recast avec un éventail : une bosse de 3 m restait sous
14 triangles plats à 0,2 m. `region_mesh` reprend maintenant les 76 triangles
détaillés natifs, dont le sommet rasterisé est à 3,2 m. La précision reste celle
du bake ; le renderer ne repeint pas arbitrairement les pentes non navigables.

La preuve rouge réinjecte exactement l'ancien éventail dans l'adaptateur de rendu,
puis exécute le contrat du sommet ; son échec, le petit rollback et sa capture
sont conservés. Le correctif restaure les 76 triangles. Le test vérifie les deux
directions, la reconstruction après sculpture, le retour au terrain plat par
annulation et la conservation du cache lors d'un reset. Les régions du corpus
externe conservent leurs IDs et des triangles finis. Les anciens tests de mondes
édités et de parcours bidirectionnels font partie des 91 contrats rejoués.

Les captures comparent les surfaces ; aucun montage ne modifie la géométrie.

## Rendu

- **Trajets** : terrain, corps visibles, route cyan et corridor vert translucide
  pour l'agent sélectionné. Départ trajet/Cible identifient ses extrémités.
  Les étiquettes proches sont espacées et reliées à leurs points ; l'ancien
  scénario circulaire a servi à reproduire et vérifier leur chevauchement.
- **Régions** : teintes atténuées et éclairage suivant les triangles détaillés.
- **Maillage** : toutes les arêtes détaillées navigables. Détail corridor,
  tuiles, liens, sommets, voxels et autres diagnostics restent activables séparément.

Les corridors remplissent les surfaces retenues par le plan natif : ils peuvent
être larges, sans représenter le volume balayé du corps. Le cache des régions est
créé une fois par reconstruction, en associant les références natives aux IDs ;
les requêtes suivantes ne le recopient pas. L'API historique `debugSnapshot()`
ne change pas de coût : `debugSurface()` est un appel explicite distinct.

Un second test rouge révèle une conversion de nom Windows non Unicode. La
sauvegarde/relecture JSON et les imports réels OBJ/`.btscase` sont maintenant
rejoués sous un nom comportant accents et caractères chinois. Les fichiers
temporaires de sauvegarde conservent eux aussi le chemin natif.

## Preuves et limites

[Résumé, empreintes des binaires et captures](summary.json) ;
[journaux, contrats, scènes et régressions](validation.zip).
Rejeu : `python tools/editor/capture_scenarios.py --build <binaires> --output <preuves>` ;
préfixer par `xvfb-run -a` sous Linux sans écran.

Clang-tidy strict passe sur dix unités et leurs headers possédés, puis sur le dernier
ajustement des étiquettes. jscpd 4.0.5 ne détecte
aucun clone dans 745 fichiers, aux seuils conservés de 100 tokens/12 lignes.
Cela ne constitue pas une preuve d'absence de toute duplication sémantique.
Le diagnostic Windows tiers de portable-file-dialogs reste documenté dans le
[lot précédent](../editor-interactions-20260914/README.md), sans suppression.
Pas de campagne temporelle ni de correction de seuils : REG-002 reste ouvert.
macOS, exercices manuels des dialogues OS, très grands imports et physique complète
restent hors validation de ce lot.

![Ancien remplissage plat](coarse-regions.png)

![Régions suivant le relief](sculpted-regions.png)

![Corridor et route sur le relief](sculpted-corridor.png)

![Maillage détaillé](sculpted-mesh.png)
