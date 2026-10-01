# PLAN-001 — freinage après refus du suivi et comparaison des politiques

Windows ARM64, Release, 1er octobre 2026. Base `31bf8ad5` et correctif joint.
Les empreintes des sources, scènes et sorties natives sont dans `matrix.json`.

## Défaut corrigé

Après un déplacement d’évitement près du vide, une accélération de suivi pouvait
être refusée alors qu’un freinage respectant le même support restait possible.
Le contrôleur annule désormais l’état de suivi de la tentative refusée et essaie
son freinage certifié existant. Il conserve la route et la surveillance de
progression ; il ne déclare ni arrivée ni arrêt explicite de l’utilisateur.
Un freinage infaisable reste refusé. Aucun nouveau mode ou contrat ABI.

Le test `controller_recovery_tests.cpp` couvre 18 transformations du cas observé
(trois axes, deux sens, trois échelles). Il vérifie le refus du suivi initial,
le support, vitesse/accélération/jerk et l’arrivée réelle après reprise.
Le code précédent échoue : `negative-control.log`.

## Validation et limites

| Contrôle | Résultat | Preuve |
| --- | --- | --- |
| Suivi, Ground/Volume, Recast, terrains édités et Java | 10 contrats natifs et Java passent | `motion-tracking.json` |
| Coordination et Java | 32 contrats natifs et Java passent | `coordination.json` |
| Catalogue Studio | 24/24 | `editor-campaign.json` |
| Six foules établies dans trois ordres, quatre anciens replays et oracle | 8 tests CTest passent | `editor-crowd-diverse.json` |
| Matrice complète | **18/27 arrivées ; 27/27 contrôles de corps balayés** | `matrix.json` |
| Deux ports et scène mixte sol/vol | 3/3 scènes, 8/8 agents arrivés | `standalone-scenes.json` |
| Comparatif historique | 3/3 benchmarks, huit alternances, référence `209a4af3` | `timing.json` |
| clang-tidy | Deux unités modifiées passent | `clang-tidy.json` |

Les trois dispositions passage/vide/flux opposés échouent toujours dans trois
ordres. Le vide ne refuse plus la commande observée au pas 210, mais reste bloqué
collectivement ensuite. **Ce correctif ne clôt pas PLAN-001.** Aucun seuil, délai
de blocage ou budget augmenté. Les comparatifs temporels passent leurs politiques
existantes ; ils ne démontrent pas un gain.

Les rapports headless indiquent `physics=not_simulated` : le contrôle cinématique
natif et l’oracle indépendant de corps balayés ne sont pas une simulation physique
externe. La scène personnelle `port-montagne-2.json` a seulement été lue ; son
empreinte est conservée, son contenu n’est pas ajouté au dépôt.

L’audit de duplication (`duplication.json`) conserve les groupes des fichiers
touchés : constructeurs vides, accesseurs et petits contrats de fixtures, plus
un helper de test préexistant. Pas de nouvel algorithme dupliqué identifié.
Les **213 erreurs de parsing globales** restent une limite de cet audit ; aucune
dans les deux unités d’implémentation/test nouvelles ou modifiées. Ne pas annoncer
« zéro duplication » pour le dépôt.

## Comparaison contrôlée des options existantes

Douze essais supplémentaires, ordre initial, mêmes scènes et budgets :

| Variante | Passage | Vide | Flux opposés |
| --- | --- | --- | --- |
| ORCA, récupération d’arrêt conservée | 23/64, bloqué | 0/64, bloqué | 0/64, bloqué |
| ORCA réactif seul | Commande refusée, pas 44 | Évitement refusé, pas 8 | Évitement refusé, pas 55 |
| Trafic activé | 24/64, bloqué | Intention refusée, pas 120 | 0/64, bloqué |
| Réservations prioritaires | Horaire refusé | Horaire refusé | Horaire refusé |

`policy-comparison.json` conserve les états, compteurs, empreintes et chemins des
rapports. Ces variantes complètent la matrice, elles ne remplacent aucun échec.
La variante ORCA avec récupération n’utilise aucune admission réactive dans ces
cas : la prévision d’arrêt possède l’admission. Les refus prioritaires ne prouvent
pas l’absence de solution globale. CBS n’a pas été testé dans cette comparaison.

Reproduction : partir de `tools/editor/tests/crowd_scenarios.py::generate`, cas
`doorway64`, `island64`, `counterflow64`, ordre `forward`. Appliquer séparément :

- `orca-stopping` : `avoidance_motion.algorithm = 0`.
- `orca-reactive` : même changement et `avoidance_intents.mode = "reactive_only"`.
- `traffic` : `traffic.enabled = true` et `actors[*].traffic_routing.enabled = true`.
- `reserved-priority` : `reservations.enabled = true`, `reservations.delay_departure = true`.

Exécuter le même runner headless et l’oracle de `crowd_matrix.py` : 1 800 pas,
120 secondes de temps réel maximum par scène. Les sorties complètes locales
sont sous `build/crowd-maneuvers-20261001/{recovery-matrix,policy-comparison}`.
Les autres contrôles utilisent les scopes de `tools/test/development.py` nommés
dans le tableau. Les images sont produites par
`tools/visualization/render_crowd_matrix.py` et ont été inspectées.

![Matrice native](matrix.png)

![Vol](matrix-flight.png)

La [comparaison aux publications](../../../../docs/crowd_navigation_research.md)
définit la suite : dépendances prédites, manœuvres/priorités persistantes,
positions d’attente atteignables et coordination bornée avec exécution certifiée.
