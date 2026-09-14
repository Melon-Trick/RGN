# Rapports de navigation et chronologie — 14 septembre 2026

Navigation Studio conserve désormais les résultats du contrôleur natif et les
collisions de son corps contre le terrain source, détectées avec Jolt 5.5.0.
Le relief édité reproduit une collision au pas 329 : le rapport échoue même si
la route native existe. La chronologie permet de revoir les poses précédentes.
Une arrivée sans collision détectée reste `unverified` pour la physique :
ces balayages ne simulent pas la gravité ni la réponse des contacts.

Validation Release ARM64 : 92/92 contrats fonctionnels Linux (hors benchmarks),
puis 4/4 contrats éditeur sur les dernières sources ; 7/7 contrats Windows
éditeur/Recast et rejeu final des contrats modèle, événements ImGui et rapports.
17 captures par plateforme, issues du framebuffer réel. La capture historique
vérifie le pas demandé et montre 2,00 s sur un enregistrement de 5,48 s.
Le corpus externe comprend 32 parcours Recast dungeon par plateforme, avant/après
édition et dans les deux sens ; les échecs observés restent dans les rapports.
Les totaux exacts figurent dans [summary.json](summary.json).

Deux injections de défaut contrôlées reproduisent l'absence d'audit corporel et
la projection d'un agent restrictif sous une rampe : les assertions échouent,
puis passent après restauration. Ce ne sont pas des builds de l'ancien commit.
Clang-tidy : 20/21 unités modifiées passent ; le diagnostic connu dans
portable-file-dialogs reste visible, sans désactivation. Jscpd : 760 fichiers,
0 clone au seuil du dépôt. Aucun verdict de performance : REG-002 reste ouvert.

[evidence.zip](evidence.zip) conserve journaux, JUnit, hashes des captures,
rapports autonomes des scènes ciblées et synthèses des 32 cas externes.
Les synthèses omettent la géométrie et les traces répétées ; elles ne sont pas
des fichiers d'import. Le rejeu régénère les rapports autonomes complets.

```sh
ctest --test-dir build/Linux/native-performance -LE benchmark --output-on-failure
xvfb-run -a python3 tools/editor/capture_scenarios.py \
  --build build/Linux/native-performance/tools/editor --output /tmp/editor-evidence
```

![Échec corporel](report-failure.png)
![Historique au pas 120](timeline-history.png)
![Arrivée, validation physique incomplète](report-arrival.png)

Les permissions et limites par agent sont sauvegardées. Les tests de ce lot
refusent encore explicitement l'exécution des liens de saut/chute. L'escalade,
les échelles et leurs exécuteurs font l'objet du lot suivant ; EDIT-001 reste ouvert.
