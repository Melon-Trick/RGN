# Suite Studio complète — 13 octobre 2026

**102/102 tests Studio enregistrés passent**, dont les **24/24 scènes du
catalogue**. Code natif `b3071d31`, MinGW GCC 13 x86_64 Release, Windows.
Suite conservée : `20261013-203317-01d6b185` ; build incrémental puis exécution
fraîche de tous les noms `rgn.editor-*` présents dans le catalogue CTest.
Aucun test désactivé, manquant, ignoré ni timeout accepté comme succès.

Cinq catégories de vérification :

1. Couverture : sélection de 102 noms dérivée du catalogue, gardes communes
   de `development.py`, JUnit exactement égal à cette sélection.
2. Scènes natives : 24 entrées du manifeste, SHA et politique de qualité inchangés ;
   navigation, absence de première erreur d'acteur, durées simulées et profils
   de vitesse/ralentissement contrôlés.
3. Consommateurs : interface/modèle/codecs, construction/import, acteurs et
   dynamiques, foules, formations, coordination, CBS et budgets sous les contrats
   CTest originaux. Les oracles de foule/corps balayés sont ceux de leurs lots.
4. Admission/refus : cas négatifs, capacités non prises en charge et budgets
   conservent leurs attentes. Passer un contrat de refus n'est pas une arrivée.
5. Preuves : rapports natifs complets, journaux, JUnit, sélection privée et
   producteurs conservés ; ZIP relus intégralement avec CRC et SHA-256.

Commande : `python tools/test/development.py --policy build/studio-global-campaign-20261013/studio-all-policy.json --scope studio-all --build build/Windows/editor --jobs 2 --output build/studio-global-campaign-20261013/full`.
La politique privée reprend les scopes existants, réunit leurs cibles propriétaires
et sélectionne tous les 102 tests Studio ; aucun changement permanent du sélecteur,
du catalogue, du workload, des seuils ou du code de production.
Le premier run `editor-campaign` passe aussi ; son reçu est conservé, le catalogue
complet retenu ci-dessous provient de la suite finale.

| Scène | Résultat | Temps simulé s | Processus s |
|---|---|---:|---:|
| warehouse-chicanes | OK | 22.567 | 0.552 |
| canyon-ledge | OK | 20.567 | 0.235 |
| city-blocks | OK | 25.917 | 0.580 |
| serpentine-walls | OK | 24.983 | 0.612 |
| slalom-gates | OK | 26.900 | 0.583 |
| under-viaduct | OK | 15.117 | 0.689 |
| stair-terrace | OK | 12.967 | 0.625 |
| ramp-catwalk | OK | 12.500 | 0.664 |
| jump-ravine | OK | 15.167 | 0.192 |
| parkour-islands | OK | 17.733 | 0.153 |
| jump-drop-sequence | OK | 17.633 | 0.155 |
| fall-terraces | OK | 14.950 | 0.265 |
| ladder-loading-dock | OK | 9.333 | 0.663 |
| climb-lookout | OK | 10.417 | 0.684 |
| avoidance-crossroads | OK | 13.200 | 0.945 |
| avoidance-convoy | OK | 12.983 | 0.752 |
| avoidance-opposed-hall | OK | 13.500 | 0.747 |
| avoidance-patrols | OK | 37.183 | 0.887 |
| flight-asteroids | OK | 23.067 | 0.879 |
| flight-offset-rings | OK | 16.917 | 0.587 |
| flight-shaft | OK | 13.350 | 0.688 |
| flight-station-decks | OK | 21.183 | 3.283 |
| flight-swarm | OK | 19.050 | 2.106 |
| flight-reactor-spiral | OK | 115.283 | 1.271 |

Limites : qualification des tests automatisés de ce build et de ces scènes,
pas une garantie de toutes les situations ni un contrôle interactif du GUI.
Les rapports headless indiquent `physics=not_simulated` ; les contrats et
oracles spécifiques sont exécutés, aucun moteur physique hôte externe qualifié.
Les huit grands catalogues CBS exacts restent refusés au budget historique
dans leur [rejeu séparé](../cbs-upward-float-step-20261013/README.md).
Les 192 arrivées du palier borné ne remplacent pas cette limite.
EDIT-001, PLAN-001 et ARCH-001 restent ouverts.

[Rapports natifs du catalogue](catalogue-evidence.zip), [suite, JUnit et producteurs](suite-evidence.zip),
[manifeste](manifest.json). Prochaine action : profiler les coûts communs de
recherche/préparation sans mélanger cette qualification fonctionnelle à une mesure
comparée de performance. Aucun gain CPU annoncé dans ce lot.

![Sol, action et vol : rapports natifs](catalog.png)

Gris : terrain ; vert : corridor ; bleu : chemin calculé ; orange : mouvement
observé. Axes en unités du monde, proportions spatiales conservées. Trois
illustrations des scènes validées ; la totalité des 24 rapports reste dans le ZIP.
