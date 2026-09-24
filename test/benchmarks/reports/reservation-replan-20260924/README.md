# PLAN-001 — replan géométrique atomique

24 septembre 2026, Windows ARM64 Release, ABI 1.84. Les observations d'un groupe
alimentent de nouvelles routes, contrôleurs et réservations. Leur publication
est commune ; un refus conserve toutes les routes et allocations précédentes.
Le moteur refuse leur exécution si le terrain a changé. C++, C et Java exposent
le même service. Les poses, vitesses et accélérations sont conservées.

## Validation

- Windows **204/204**, minimal **132/132** ; Java FFM, layout et publication passent.
- Deux agents contournent un mur ajouté en vol dans les deux sens : quatre
  arrivées, contrôle de séparation et de collision à chaque pas de 0,03125 s.
- Annulation, quotas, départ obsolète, corps tiers et échec du second agent
  vérifient l'absence de publication partielle.
- Le probe Volume échoue sur la référence : révision toujours zéro malgré
  l'édition. Il passe après correction ; les caches et routes voient la mutation.
- Le suivi terminal ne confond plus arrivée et attente de départ. La première
  campagne **203/204** et son refus sont conservés avec la campagne corrigée.
- 15 unités clang-tidy passent après correction d'un include direct. jscpd refuse
  toujours quatre blocs d'imports Java (0,05 %). L'AST conserve 157 erreurs de
  parsing ; aucun zéro global de duplication n'est revendiqué.
- Trois comparatifs historiques passent : navigation-engine, path-following,
  trajectory, huit tours alternés et contrôles référence, politiques inchangées.
  `diagnostic_passed` est vrai dans `timings.json` ; son verdict global faux
  signale qu'il ne s'agit pas d'une campagne temporelle complète.

Les 96 replays physiques Recast, terrains initiaux/édités et deux directions,
ne sont **pas tous réussis** : **22 arrivées, 19 refus pendant la prévision,
35 routes avec transitions non prises en charge, 20 refus au premier mouvement**.
Les 19 refus existaient avant le replan : leur allocation antérieure est conservée.
Les détails restent dans `corpus.json`. Corriger ces mouvements reste ouvert.

## Limites et rejeu

Routes cinématiques continues uniquement. Actions, modèles dynamiques,
noLocomotion, continuation Studio après mutation, arbitrage global et autres
intégrations PLAN-001 restent ouverts. Le scratch de groupe n'est pas entièrement
admis dans le budget mémoire transversal. Les callbacks ne doivent pas réentrer
dans le même Engine ; l'hôte sérialise mutations, observations et horloge.

Construire native-dev puis CTest ; le test ciblé est
`beyond-the-stars.reservation-replan`. Rejouer également query-policy et les trois
ground-corpus. Java utilise la DLL et l'outil java-abi-layout du même build.
L'archive conserve commandes, sorties brutes non tronquées, erreurs initiales,
CSV et sources de campagnes. `provenance.json` identifie sources et référence.

`tools/visualization/render_reservation_replan.py` génère l'image depuis
`volume.csv`, avec `--log volume-final.log --environment "Windows ARM64, Release"`.
Les temps sont des mesures uniques sous charge, pas une garantie de performance.

![Replan après ajout d'un mur](replan.png)
