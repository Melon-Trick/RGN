# Reprise collective avec actions — 25 septembre 2026

ABI 1.105 : 500 fonctions C, 46 configurations, table de 4 032 octets.
`NavigationReservationObservation.prediction` raccorde les modèles d'action purs
à la reprise Engine. Les groupes peuvent mêler actions, contrôleurs continus
et modèles physiques continus ; aucune boucle de simulation n'est copiée en Java.
[Contrat](../../../../docs/action_trajectories.md).

## Validation

- Six contrats natifs réussis en 4,57 s : playback-schedule, engine-driven,
  reservation-recovery, reservation-replan, engine-setup et engine-action-execution.
- Une/deux actions dans les deux directions : 143 et 230 ticks exactement égaux
  avant/après reprise en cours d'action. Horloge/exécuteur vivant préservés.
- Groupe de deux routes avec actions : erreur du second modèle, exception et
  épuisement du quota commun conservent chaque knot des deux réservations.
- Corpus Recast existant : 540 comparaisons de routes, 96 prévisions continues,
  terrains modifiés et directions inversées, sans changement d'oracle.
- Profil minimal : playback-schedule et reservation-recovery passent en 0,51 s.
- C/Java : cinq gardes ABI/configuration/parité, FFM, Spotless, Javadoc et publication
  locale passent. Dernier cycle avec caches : 32,10 s. Groupe Java mixte avec
  callback nul pour le corps immobile ; exceptions propagées, replan unsupported
  explicite, aucune modification de l'action vivante par une prévision.
- Neuf unités modifiées passent clang-tidy. jscpd signale trois paires d'imports
  Java historiques et les deux wrappers ABI de formation : ils délèguent déjà au
  même template ; aucun algorithme n'est dupliqué. Le seuil global zéro demeure
  refusé, il n'est pas présenté comme une réussite.
- Comparatifs navigation-engine et registry-pipeline face à la référence 209a4af3 :
  métriques et contrôles temporels passent avec la politique existante. Le rapport
  reste un diagnostic de deux entrées (`diagnostic_passed`), pas une certification
  de l'ensemble des benchmarks (`passed` global demeure faux).

La figure issue des CSV natifs inclut une reprise temporelle à chaque action.
L'hôte de test définit explicitement un transfert à 4 m/s puis une réception
inélastique ; cela ne certifie pas la physique de tous les mondes.

![Positions prévues et observées](playback.png)

## Limites

Replan géométrique des actions, arrêt en action, reprise d'une action échouée,
modèle dynamique et prédicteur combinés sur le même agent restent refusés.
Pas de changement du runner Studio. Adaptateurs fins incrémentaux, formations/CBS
physiques et GPU restent ouverts dans PLAN-001. Aucune campagne globale annoncée.

L'archive conserve journaux, commandes, manifeste source, résultats et CSV.
Les corrections intermédiaires concernent includes et conversion numérique ;
une invocation de build contenait un mauvais nom de cible, corrigé avant tests.
Aucun seuil ni ancien test n'a été relâché.
