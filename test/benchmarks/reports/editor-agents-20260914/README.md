# Corps, programmes et édition contextuelle — 14 septembre 2026

Éditeur C++20 Release, Windows ARM64/D3D11 et Linux ARM64/WSL/OpenGL sous Xvfb.
Les images viennent des framebuffers natifs. Commandes dans
[le guide](../../../../tools/editor/README.md) ; sorties et empreintes dans
`summary.json` et `validation.tar.gz`.

## Fonctionnalités et contrats

- Six programmes natifs : trajet simple, aller-retour, patrouille, boucle, cercle
  et immobile, chacun exécuté pendant 6 000 pas. Pauses, deux cycles complets,
  compteurs, absence de téléportation et reset vérifiés. Répétition infinie et
  arrêt sur destination inaccessible sont des cas séparés.
- Corps capsule/boîte avec dimensions partagées entre rendu et formes ORCA natives.
  Géométrie sans triangles dégénérés pour trois hauteurs ; séparation au croisement
  mixte et parcours Volume dans les deux sens pour chaque corps. Ground réserve
  la diagonale des boîtes ; Volume emploie une enveloppe conservatrice aux pieds.
- Popups de propriétés au clic, placement d'agents dans l'éditeur terrain,
  glissement direct, objectifs placés/replacés à la souris. Les contrats de geste
  contrôlent ancrage, altitude, aimantation, coordonnées du départ, conservation
  de la destination, annulation unique et redo. Les raccourcis d'objets utilisent
  le même traitement que les boutons de popup.
- Peinture continue élever/creuser/aplanir/lisser, rayon/force/altitude cible,
  paramètres du relief persistants. Un geste s'annule en une fois, les objets
  restent indépendants ; le lissage réduit un pic sans fissurer ses sommets partagés.
- Anciennes scènes lisibles ; corps, programmes, objets et paramètres sauvegardés.
  Les anciens tests de croisement restent inchangés : le blocage symétrique ORCA
  est conservé comme résultat, sans prétendre à une arrivée.

90 contrats fonctionnels Linux, incluant le corpus Recast externe, les mondes édités,
les deux sens de parcours et les contrôles d'architecture. Contrats éditeur Windows
et neuf captures par plateforme : terrain, objets, régions, avoidance, Minecraft,
agents, cercle et les deux popups. Les images retenues ont été inspectées.
Le fixture `.btscase` provient du codec Java réel ; aucune capture utilisateur
absente n'est présentée comme disponible.

## Qualité et limites

Clang-tidy strict sur les 19 unités propres de l'éditeur ; le fichier qui instancie
les implémentations des bibliothèques graphiques est distinct des sources auditées.
Audit des méthodes Tree-sitter, complément libclang, PMD CPD et jscpd avec seuils
inchangés. Le registre conserve les décisions par contrat ; son acceptation ne
signifie pas absence de toute duplication sémantique. Les résultats exacts sont
dans `summary.json` et l'archive.

Le programme d'agent a révélé un défaut natif d'arête partagée, corrigé dans un
commit séparé : [régression rouge/verte et 168 métriques sur 21 benchmarks](../ground-shared-edge-20260914/README.md).
Le moteur n'a pas changé depuis cette comparaison. Aucune approbation de performance
globale n'est déduite de ce lot : l'horloge REG-002 reste à résoudre.

Les gestes sont testés au niveau du modèle et les popups capturées dans l'application ;
la campagne ne simule pas l'ensemble des clics utilisateur. La validation manuelle
des interactions, macOS, les grands imports, les builds asynchrones, la physique
Jolt/actions, le streaming/hiérarchie et la timeline restent ouverts dans EDIT-001.
Les corps visibles et leur avoidance ne certifient pas une simulation physique complète.
Les anciens inspecteurs fixes et interactions remplacées sont retirés ; Rerun reste
nécessaire aux consommateurs physiques décrits dans [l'audit outils](../../../../tools/editor/TOOL_AUDIT.md).

![Terrain sculpté et objet](windows-terrain.png)
![Propriétés de l'agent](windows-agent-properties.png)
![Propriétés de l'objet](windows-object-properties.png)
![Corps et itinéraires natifs](windows-agents.png)
![Popup sous Linux](linux-agent-properties.png)
