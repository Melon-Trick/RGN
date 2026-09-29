# Refus des observations de formation avant copie hôte

ARCH-001 / PLAN-001, 29 septembre 2026.

`observationsFor` copiait un prédicteur d'action sous `operationMutex`, alors que
le Service refuse cette capacité. Une copie de callable appelant `engine.status`
réentrait le verrou et bloquait sans même invoquer le prédicteur. La façade refuse
maintenant dynamique et prédicteur avant leur copie ; le contrat de capacité
supportée reste identique et aucune nouvelle interface n'est ajoutée.

Les deux reproductions anciennes (`prepare`, `update`) atteignent le timeout de
quatre secondes ; les mêmes cas corrigés passent. Le test permanent séparé
`native/tests/engine_formation_observation_tests.cpp` exige zéro copie hôte, refus
explicite et curseur inchangé. CTest borne chaque cas à dix secondes.
Les deux unités compilent avec les warnings stricts ; les deux contrôles tidy passent.

Checkpoint commun : `build/plan-team/runner-commands/20260929-123457-18e8d9ad`,
9/9 tests, dont les deux régressions, l'ancien contrat Engine des formations et
les consommateurs Runner. Ce résultat ne promet aucune réentrance générale des
opérations Engine ni la prise en charge des actions dans une formation mobile.

Reproduction isolée et archives gelées :
`build/plan-team/architecture-review/formation-observation-copy` et
`build/plan-team/architecture-review/runner-phases/libraries.json`.
Les résultats négatifs et positifs sont conservés dans ce dossier.
