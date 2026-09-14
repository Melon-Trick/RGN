# EDIT-001 — Interactions de l'éditeur, 14 septembre 2026

Windows ARM64 Release / D3D11 et Linux ARM64 Release / OpenGL sous Xvfb.
Les trois CTest éditeur passent sur chaque plateforme : contrats existants avec
Recast dungeon et `.btscase` du codec Java, intégrité des dépendances et nouveau
contrat d'entrée ImGui. Dix captures natives passent par plateforme.

Le nouveau contrat injecte clic, mouvement et relâchement dans ImGui et appelle
le handler de production. Avant correction, il signale « terrain editor follows
simulation instead of start pose » et « navigation view exposes editable properties ».
Après correction : pose de départ glissable dans l'éditeur, clic simple ouvrant
les propriétés, aucune mutation d'agent dans Navigation, démarrage plat sans
acteur/objet ni ancien exemple dans l'annulation. Les exemples historiques restent testés.

Importer et Enregistrer utilisent portable-file-dialogs, révision
`c12ea8c9a727f5320a2b4570aee863bbede2a204`, conservée sans modification.
Les dialogues sont asynchrones, filtrent les formats pris en charge et conservent
la confirmation d'écrasement du système. Zenity est installé dans WSL et ajouté
à la CI Linux. La rotation expose deux boutons de 90° et un pas de gizmo réglable.

[Journaux, régression rouge/verte, scénarios et empreintes](validation.zip).
[Empreintes des captures Windows](windows-captures.json).
Rejeu : `python tools/editor/capture_scenarios.py --build <binaires> --output <preuves>` ;
sous Linux sans écran, préfixer par `xvfb-run -a`.

Le scan strict des neuf unités modifiées ne signale plus de défaut dans le code
possédé. Il conserve un diagnostic Windows `clang-analyzer-cplusplus.NewDeleteLeaks`
dans PFD ligne 742 : copie d'une `std::function` capturée par `std::async`.
Le scan Linux de cette unité passe. Aucune règle ou ligne tierce n'est modifiée
pour masquer ce diagnostic ; ce lot ne revendique pas un lint Windows entièrement vert.
Les dialogues OS et la rotation restent à exercer manuellement ; les captures
prouvent leur intégration visuelle, pas leur interaction complète. macOS non exécuté.
Pas de campagne temporelle : REG-002 reste ouvert. Ce lot ne corrige pas encore
la triangulation simplifiée du remplissage des régions.

![Terrain plat vide](startup.png)

![Rotation dans les propriétés de l'objet](object-properties.png)
