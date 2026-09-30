# Préparation d'une simulation

`Runner::reset` compose quatre étapes sur le thread propriétaire :

1. `initializeActors` choisit le provider compatible et restaure les observations.
2. `initializeTraffic` valide la configuration et collecte l'état initial.
3. `planActors` prépare les routes puis admet les modèles par le registre natif.
4. `admitGroup` prépare formation, avoidance, réservations et première frame.

L'ordre est contractuel : les indicateurs arrivé/garé sont restaurés après le
planning ; les corps désactivés ne résolvent pas de modèle ; les réservations
peuvent essayer une autre affectation de formation. Les erreurs conservent leur
code et leur moment de publication. La capture Ground reste après la préparation.

`ActorObservation` est une valeur indépendante du Runner, copiée sans référence
vivante. `actors/runtime/admission` partage sa restauration et l'admission des
modèles, sans scène, fenêtre ni backend physique. Les étapes de groupe restent
avec Runner : elles possèdent ses transitions, elles ne réimplémentent pas les
algorithmes de formation, trafic ou réservation. Seuil cognitif 25.

La reconstruction est composée dans `build.cpp` : contrôle des continuations,
réinitialisation propriétaire, service `INavigationBuilder`, collision et reset.
`build_state.cpp` joint d'abord le travail de trafic, reprend un budget de routage
compatible et invalide les anciens états dans leur ordre historique. Il ne
construit aucune géométrie. La publication atomique d'une reprise réussie reste
dans `Runner::rebuild` ; un refus ne remplace pas le runner vivant.
