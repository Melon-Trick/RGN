# EDIT-001 — Navigation Studio, 14 septembre 2026

Lot construit sur `1cf0e89f`, Windows ARM64/LLVM-MinGW Release et Linux ARM64/WSL
Release. Aucun algorithme natif de navigation modifié par ce lot : les tests et
l'éditeur partagent le lecteur OBJ et le générateur de géométrie du laboratoire.

## Preuves

- Contrats éditeur Windows et Linux : picking, sculpture, solide de 12 triangles,
  annulation (géométrie et bornes), sauvegarde/import, invalidation après édition,
  contrôleur natif, arrivée d'un acteur, croisement ORCA, OBJ Recast dungeon de
  10 133 triangles et capture produite par le codec Java de production.
- **90/90 contrats fonctionnels Linux passent**, dont les anciens contrats et
  les sept tests étiquetés corpus (scènes Recast et deux directions/éditions dans
  leurs suites existantes). Les images historiques CTest passent également.
- Campagne complète initiale : **109/110**. Le benchmark streaming échoue à
  **329,507 ms > 320 ms**. Trois répétitions isolées passent à **273,925**,
  **269,551**, **271,867 ms**, sans modification du plafond. Échec initial retenu ;
  cette observation ne résout pas REG-002 et ne mesure aucune amélioration moteur.
- Dix unités C++ propres à l'éditeur passent Clang-tidy strict ; les deux unités
  retouchées ensuite sont recontrôlées. Le scan élargi conserve le diagnostic
  existant `misc-explicit-constructor` du kernel Ground intégré, hors sources
  éditeur. Le formatage des sources propres à l'éditeur passe.
- Vérification des **27 fichiers de trois dépendances épinglées** : hashes exacts.
- Duplication : **90/90** fichiers nécessitant le complément compilateur couverts,
  contre 89/90 avant prise en compte des headers `-isystem`. Le test de cette
  correction compile un vrai header externe dans un chemin contenant une espace.
  **966 candidats revus** sur l'ensemble du périmètre ; jscpd n'identifie aucun
  clone sur ses 718 fichiers et seuils historiques. Cela ne prouve pas une absence
  universelle de duplication sémantique. Les données des calques, conversions
  typées, macros JSON et petits contrats conservés ont une décision explicite.

`validation.tar.gz` conserve les rapports bruts, les empreintes de source, la revue,
le premier échec temporel et le test initial de croisement qui demandait une arrivée
non obtenue. Les captures PNG ci-dessous sont des conversions sans retouche de PPM
issus des framebuffers natifs. Les rapports de capture identifient chaque binaire.

![Terrain construit sous Windows](terrain-windows.png)

![Runner multi-acteurs sous Windows](avoidance-windows.png)

![Terrain et navmesh sous Linux](terrain-linux.png)

![Import du codec Minecraft sous Linux](minecraft-linux.png)

## Résultats à interpréter

Le croisement symétrique reste bloqué après 1 200 pas (20 s), avec séparation
minimale de **0,425056 m** et zéro pas hors support. Le test vérifie l'absence de
chevauchement et un statut explicite ; il accepte également une future arrivée
réussie. Il ne transforme pas le blocage actuel en succès de navigation.

La fixture `.btscase` contient deux triangles : elle vérifie le vrai codec Java,
les coordonnées et les paramètres importés ; ce n'est pas une capture de jeu réelle.
La grande géométrie d'import testée provient du corpus externe Recast.
Le runner est cinématique, avec contrôleur natif, ORCA et contrainte de support ;
il ne remplace pas la boucle physique Jolt du laboratoire ni les essais en jeu.
macOS dispose d'une cible Metal et d'une CI configurée, pas d'un essai local exécuté.

## Rejouer

Voir [les commandes et la génération automatisée](../../../../tools/editor/README.md).
`capture_scenarios.py` exécute les contrats puis terrain édité, deux acteurs et
import Minecraft ; il vérifie format/taille/non-uniformité et conserve les logs.
L'inspection visuelle humaine reste nécessaire.

Le [tri des outils](../../../../tools/editor/TOOL_AUDIT.md) supprime l'ancien helper
OBJ et conserve les tests utiles. Le retrait Rerun attend la migration de la
télémétrie temporelle et physique, suivie dans `remaining.md` et `EDIT-001`.
