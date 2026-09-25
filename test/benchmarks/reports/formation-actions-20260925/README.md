# Formations avec actions — 25 septembre 2026

ABI **1.107**, **502 fonctions C**, 46 configurations, dispatch de 4 048 octets.
L'affectation Engine utilise la prévision complète des routes candidates avec
prédicteur pur par observation. C++/Java conservent `navigateFormation` et leurs
configurations chaînées ; le C ajoute `engine_formation_playback`. Studio partage
les prévisions physiques de son `ActionSession` avec les réservations.

## Résultats

- Les nouveaux contrats échouent sur les deux anciennes implémentations :
  formation Engine à deux membres et formation Studio avec échelle. Les mêmes
  contrats passent après restauration du correctif. Les échecs sont archivés.
- Engine : une/deux actions aller/retour, prévision et exécution réservée identiques
  sur 143/230 ticks, groupe de deux membres, refus sans publication partielle.
- Studio : **12 variantes**, les six anciennes réservations et les six formations
  nouvelles (dock/parkour aller-retour, parkour à deux agents). Recalage pendant
  une action, audits de corps/contact et arrivée au repos.
- **10/10 tests** ciblés (153,03 s), dont anciens tests de formation physique et
  parallèle, ABI C, reconstruction/dynamique Studio et corpus Recast dungeon/
  undulating avec modifications. Dernier passage des deux tests modifiés : 0,77 s.
- **5/5 gardes ABI**, Java FFM/check et publication : 23,01 s. Les tests Java
  couvrent formations avec actions et propagation de l'exception du prédicteur.
- Profil minimal : **2/2** (0,16 s). GUI et headless compilés ; pas de test
  interactif du GUI dans ce lot.
- **7 unités clang-tidy propres**. Duplication : trois blocs d'imports Java déjà
  présents, aucun nouveau clone ; le seuil global zéro reste refusé.

![Formations exécutées par le runner natif](catalog.png)

Les temps figurés sont simulés, pas des temps de calcul. Les traces et corridors
proviennent des rapports natifs. La réception utilise la physique inélastique
déclarée par Studio ; ces scènes ne certifient pas tous les contacts possibles.

## Comparatifs et reproduction

Les comparatifs `navigation-engine` et `registry-pipeline` utilisent la référence
209a4af3, huit paires alternées et la politique native-common inchangée. Consulter
les verdicts dans `formation-benchmarks-current` de l'archive. Le premier lot est
explicitement invalidé : ses exécutables candidats n'avaient pas été reliés au
nouveau code. Il est conservé ; les cibles ont ensuite été reconstruites avant un
unique comparatif isolé. Aucun changement de seuil ni mesure de gain revendiquée.

Rejouer CTest `playback-schedule`, `editor-action-reservations`, `formation-navigation`,
`formation-parallel`, `formation-api`, `formation.dungeon`, `formation.undulating`,
et les gardes/bindings via `tools/test/development.py --scope bindings --publication`.
L'archive conserve commandes, logs, JSON natifs, empreintes et refus intermédiaires.
Le premier refus Studio concernait des sphères de places superposées : le test
déclare désormais des capacités de 1 m pour des places distantes de 3 m ; les
contraintes du moteur n'ont pas été affaiblies.

## Limites

Une action engagée est recalée temporellement, jamais remplacée géométriquement.
Un même agent ne combine pas encore modèle dynamique et action. Le maintien
d'une formation en déplacement, la recherche d'une autre affectation après conflit,
CBS physique, les graphes fins incrémentaux et GPU restent dans PLAN-001.
