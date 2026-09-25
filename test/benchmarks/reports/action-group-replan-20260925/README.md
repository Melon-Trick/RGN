# Recalcul atomique des routes avec actions — 25 septembre 2026

ABI 1.106 : 501 fonctions C, 46 configurations et dispatch de 4 040 octets.
`replanReservations` et `navigateReservations` partagent désormais la prévision
des routes candidates complètes avec prédicteurs par observation. L'ABI C ajoute
`engine_replan_playback`, avec destinations facultatives ; Java garde les mêmes
méthodes et chaînes de configuration. [Contrat](../../../../docs/action_trajectories.md).

## Validation

- Campagne Windows ARM64 Release complète : **228/228**, dont 21 contrats de
  benchmark, corpus Recast édité/bidirectionnel et 32 tests Studio. Compilation
  83,24 s ; tests 363,61 s ; contrôles Python 9,72 s ; Java/publication 23,25 s.
  Total avec découverte : **482,64 s**, soit 8 min 03 s.
- Contrats nouveaux : candidats à une/deux actions dans les deux directions,
  relecture réservée exacte sur 143/230 ticks, reprise temporelle en cours d'action,
  refus de remplacement d'une action engagée. Le refus du second membre préserve
  chaque réservation, les objectifs et identités de requêtes ; des buts modifiés
  sont publiés ensemble seulement après admission.
- Java exerce recalcul et destinations explicites via le vrai callback FFM.
  Toutes les exceptions hôtes restent confinées au pont d'appel existant.
- Profil minimal : playback-schedule et reservation-replan passent en 0,52 s.
- Les huit unités C++ modifiées passent clang-tidy. jscpd conserve trois paires
  d'imports Java historiques ; aucun nouveau clone signalé. Le seuil global zéro
  reste en échec et n'est pas présenté comme validé.
- Comparatif navigation-engine isolé et registry-pipeline répété séparément :
  voir les verdicts du framework archivés. Le premier lot registry a chevauché
  le scan de duplication : son résultat est conservé mais non retenu. Une seule
  reprise isolée a été demandée pour cette raison, avec les mêmes seuils.
  Ces comparatifs ciblés ne sont pas une campagne temporelle complète.

![Recalcul puis exécution native exacte](playback.png)

Le transfert de test utilise la physique hôte déclarée : 4 m/s puis réception
inélastique. Ce graphe ne certifie pas tous les modèles de saut/contact.

## Limites et reproduction

Une action engagée reste réservée avec son exécuteur ; le replan attend sa réception.
Actions et modèles dynamiques combinés, freinage d'action, arbitrage composite,
reconstruction Studio avec actions et les autres intégrations PLAN-001 restent ouverts.

Rejouer `tools/test/development.py --build build/Windows/native-dev --scope full
--jobs 6 --publication`. Les scripts de comparaison utilisent la référence retenue
209a4af3 et la politique native-common inchangée. L'archive conserve rapports,
commandes, résultats intermédiaires, manifeste source et CSV natifs.
