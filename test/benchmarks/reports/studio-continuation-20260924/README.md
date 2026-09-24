# PLAN-001 — reprise Studio et précision du suivi

24 septembre 2026, Windows ARM64 Release, ABI 1.84 inchangée.

Studio reconstruit le terrain depuis les observations du groupe réservé, puis
admet routes, corps et horaires avant remplacement du runner. Position, vitesse,
accélération, objectifs et horloge sont conservés. Un refus conserve l'ancien
runner, y compris via l'appel headless direct. Les commandes de lecture sont
désactivées pendant la préparation. Rapports et chronologie commencent un nouvel
épisode géométrique, daté par `report_start_s`.

Le contrôleur ne consomme plus tout son budget de jerk pour réserver une marge
d'arrondi aux grandes coordonnées. Cette marge reste bornée à 1/32 du budget ;
chaque candidat passe les mêmes contrôles physiques et de support. Le test
échoue avec le contrôleur de `dcce49b4` à l'origine 5000 et passe après correction.
Les douze parcours couvrent origines 0/5000/-5000, deux sens et deux pas de temps.

## Validation

- Windows **205/205**, profil minimal **132/132**, Java FFM/layout et publication.
- Huit arrivées après insertion d'un mur pendant le mouvement : deux agents,
  sol/vol, deux directions. Refus d'une configuration modifiée et d'un obstacle
  recouvrant le corps, sans publication partielle ni perte d'élan.
- Reprise des 26 routes Studio disponibles parmi 32 cas Recast dungeon, terrains
  initiaux et édités, deux directions. Les six cas indisponibles restent suivis.
  L'édition en cours de mouvement est testée séparément par les quatre scènes.
- Les **96 replays physiques externes** donnent **40 arrivées**, **1 refus pendant
  le suivi**, **35 routes à transitions non prises en charge**, **20 refus au
  premier mouvement**, contre 22/19/35/20 précédemment. Les contrats verts ne
  certifient donc pas 96 arrivées. Les 36 cas query-policy supplémentaires sont
  comptés séparément dans `corpus.json` : 28 arrivées et huit refus initiaux.
- 24 variantes historiques de fluidité passent. La tentative intermédiaire
  204/205 et son échec stair-terrace sont conservés, comme les erreurs antérieures.
- 18 unités clang-tidy passent après correction des includes. Pas d'inspection
  CLion exécutée. jscpd refuse toujours quatre blocs d'imports Java, 0,05 % ;
  l'AST conserve 157 erreurs de parsing. Aucun zéro global de duplication annoncé.
- navigation-engine, path-following et trajectory passent huit tours alternés
  avec contrôles référence et seuils inchangés. `diagnostic_passed` est vrai dans
  `timings.json` ; le verdict global faux indique une comparaison bornée, pas une
  campagne temporelle complète. Aucune validation Linux/macOS nouvelle dans ce lot.

## Limites et rejeu

Reprise limitée aux groupes réservés cinématiques continus sans politique externe.
Actions, modèles dynamiques et groupes avec avoidance non réservée nécessitent
encore un contrat adapté. L'allocation prioritaire n'est pas CBS. PLAN-001 reste
ouvert pour ces cas, l'arbitrage, les adaptateurs fins, formations/CBS et le GPU.

Construire native-dev puis CTest. Tests ciblés : movement-controller, editor-jobs,
editor-input, editor-replan-corpus et editor-fluidity ; conserver aussi les trois
ground-corpus et query-policy. Les rapports de `editor-jobs` sont rendus par
`python tools/visualization/render_editor_campaign.py <job-contracts> <images>`.
L'archive garde sorties brutes CTest, commandes, erreurs initiales, diagnostics et
rapports des scènes finales. Les durées affichées sur les images sont des mesures
uniques sous charge, pas un comparatif de performance.

De gauche à droite : vol aller/retour, sol aller/retour.

![Reprise après ajout d'un mur](catalog.png)
