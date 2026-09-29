# Exception après remplacement du candidat d'intention

Revue P1 du 29 septembre 2026, corrigée dans
`motion_intent_admission.cpp` et couverte par `physical_intent_tests.cpp`.

Après préparation réactive réussie, `prepareForecast` remplace les vitesses
proposées avant de terminer la certification. Une exception `bad_alloc` ou
`length_error` pouvait laisser `reactivePrepared=true` ; le rattrapage publiait
alors le nouveau candidat sous le certificat de l'ancien.

Le droit de fallback est maintenant invalidé **avant** le remplacement. Un refus
de calcul facultatif antérieur conserve son fallback réactif certifié, mais une
certification du candidat de remplacement interrompue ne publie rien.

La régression modifie le candidat préparé puis lève successivement `bad_alloc`,
`length_error` et `runtime_error`, dans les branches nouveau cache et cache retenu.
Les six variantes exigent zéro commit supplémentaire, position/vitesse/accélération
inchangées et statut typé. `tests-before.log` conserve l'échec avant ; `tests.log`
conserve le passage après de la suite native. Preuve isolée fournie par l'agent
propriétaire et relue ; la validation commune appartient au checkpoint coordonné.
Les exécutables/sources de sonde restent sous
`build/plan-team/formation-continuous/intent-publication-exception/`.
