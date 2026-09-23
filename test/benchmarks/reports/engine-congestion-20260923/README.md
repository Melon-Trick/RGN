# Congestion dans les requêtes Engine — 23 septembre 2026

Implémentation `7c02931e`, base `58c63647`, Windows ARM64 Release, LLVM MinGW 22. Le manifeste de
`evidence.zip` identifie les sources et fixtures. ABI additive **1.75** :
444 fonctions, table 64 bits de 3 584 octets, 38 configurations contrôlées.

## Comportement livré

L’Engine retient un service de congestion WORLD initialisé. Chaque début de
requête capture les observations et compose la politique hôte existante. La
préparation est commune aux appels synchrones, workers, destinations suivantes
et recalculs automatiques. L’attache/détachement ne déclenche pas une nouvelle
route ; la source est choisie au début de planification d’un travail en file.

Le handle C/Java peut être fermé après l’attache : l’Engine conserve la source.
Une attache locale/non initialisée refusée préserve l’ancienne. Le code ne stocke
pas la capture dans les réglages des futurs recalculs, pour éviter d’additionner
la même pression à chaque replan. L’hôte fournit temps, observations et stamp.

Le premier replay a révélé qu’une politique vide après expiration désactivait
encore le raccourci Volume : coût 12 contre 6,9282 sans politique. La préparation
n’ajoute maintenant aucune politique quand le service est vide. Le test exige
le coût exact initial après expiration et après détachement ; il ne relève pas
une tolérance pour accepter ce changement.

## Validation

- Profil complet : **171/171** tests, puis replay ciblé final du recalcul automatique.
- Profil minimal : **3/3** coordination, query-policy et navigation-engine, puis
  replay final de coordination. Aucun module Ground/avoidance n’est nécessaire.
- C++ et Java/FFM : source non initialisée refusée, attache, modification entre
  requêtes, capture async fraîche, expiration, détachement et durée de vie.
  C++ vérifie aussi portée locale refusée, composition avec coût hôte et replan
  automatique après changement du monde et observations renouvelées.
- Corpus Recast Ground monolithique/streaming : terrains édités et directions
  inversées comparés à une politique hôte indépendante. Statuts, coûts et points
  de la route Engine doivent correspondre. Les **16 refus historiques sous
  congestion** restent conservés ; parité de refus ne signifie pas arrivée.
- Suite Java complète, Spotless et Javadoc avec avertissements bloquants : passage.
- Huit unités clang-tidy inspectées ; le diagnostic d’include du premier passage
  est corrigé, unités touchées revérifiées. Aucun diagnostic projet final.
- Audit AST des fichiers touchés contre les sources possédées : aucun groupe
  substantiel exact ; six ressemblances normalisées préexistantes revues. Les
  macros, attributs et arguments par défaut limitent le parsing de six fichiers ;
  cet audit ne constitue pas une preuve universelle de zéro duplication.
- Garde Java : **444 entrées C, 38 configurations** ; schéma, baseline numérique
  et mapping IDE passent. Aucun nouveau diagnostic n’est masqué.

**Framework `native-common` accepté : 144 tests référence, 171 candidat et 21
benchmarks, huit tours alternés avec contrôles de référence, seuils inchangés.**

La campagne `native-common` est conservée dans `evidence.zip` avec ses résultats
et son verdict. La référence `441c3faa` précède aussi CBS/formations ; cette
comparaison vérifie les changements accumulés, sans attribuer un gain de temps
à cette seule intégration. Les processus Linux supplémentaires de streaming et
catalogues ne font pas partie de ce profil. Aucun nouveau passage Linux annoncé.

## Limites et suite

Il reste à produire la densité depuis les corps, déclencher les replans avec
hystérésis, mutualiser les captures actives inchangées et raccorder Studio
(contrôles, scènes, rapports, vues). Les réservations ne gouvernent pas encore
les contrôleurs physiques. Les budgets du service ne sont pas un plafond global
de mémoire Engine. Les objectifs LPA*/flow fields, formations/CBS et GPU gardent
leurs limites dans `remaining.md` ; PLAN-001 et ARCH-001 restent ouverts.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev -R '^beyond-the-stars.coordination$' -V
ctest --test-dir build/Windows/native-dev -R 'ground-corpus' --output-on-failure
python tools/visualization/render_engine_congestion.py `
  build/Windows/native-dev/coordination.csv.engine.csv build/engine-congestion.png
python tools/test/run_native_regression.py `
  --policy tools/test/regression/profiles/native-common.json `
  --reference-build build/Windows/congestion-reference `
  --candidate-build build/Windows/native-dev --output build/engine-congestion-replay --jobs 2
```

La figure utilise les coordonnées et coûts réellement émis par le test natif.
La pression est uniforme : les trois trajets affichés se superposent. Le coût de
recherche est distinct de la longueur géométrique après traitement du chemin ;
ce graphique ne démontre pas un détour, une mesure de temps ou une foule évitée.

![Coûts natifs avant et après expiration](routes.png)
