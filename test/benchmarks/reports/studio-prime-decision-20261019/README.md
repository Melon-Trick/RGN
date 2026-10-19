# Prime Studio — décision de récupération et origine de la prévision

Qualification du **19 octobre 2026**, KIN-001/REG-002, référence `54d52bc1`.
Correction d'un contrat de test ; aucun changement des algorithmes, réglages,
budgets, ABI ou résultats de production.

## Cause établie

L'assertion Studio comparait l'identité des admissions du premier pas :
`forecast` pour le calcul à froid, `retainedForecast` pour le résultat primé.
Le contrat natif de `retainPreparedIntents` conserve précisément un candidat
spéculatif, utilisable au déclencheur ordinaire de récupération. Le contrat
natif `initialObservationDoesNotAdvanceHost` exige déjà `retainedForecast`.
Ces deux identités indiquent la même récupération avec une provenance différente.

L'instrumentation conserve l'assertion originale et reproduit son échec sur
la référence livrée sans optimisation mémoire et le candidat réel : admission
**2 contre 3**, status success des deux côtés, 404 pas calculés contre zéro.
Les états physiques sont déjà égaux avant l'échec. Le refus du lot mémoire
était donc un constat de test, pas une preuve d'un défaut de la décision native.

## Correction et garde renforcée

Le helper privé de test `preservesInitialDecision` permet uniquement l'identité
inchangée ou `forecast → retainedForecast`. Il exige aussi les mêmes statuts
d'intention et de prévision. `none`/`reactive` ne peuvent jamais devenir une
récupération par cette équivalence. Une matrice indépendante des **16 paires**
vérifie ces permissions ; **32 mutations de statuts** doivent être rejetées.
L'oracle reste dans le test Studio propriétaire ; aucun normaliseur ni nouvel
algorithme de production n'est ajouté.

Toutes les assertions de corps, vitesse, accélération, événements/legs, repos
final, non-publication pendant prime, allocations refusées, annulation et scène
périmée restent conservées. Aucun timeout ou seuil physique modifié.

## Quatre catégories de preuve

1. **Causalité.** Client instrumenté, assertion originale conservée : référence
   et candidat échouent de la même manière. Sources, commandes et logs retenus.
2. **Contrat et contre-épreuves.** 16 paires et 32 mutations de statuts ; une
   ablation privée ne change que la comparaison de décision. Elle passe les
   quatre replays complets Ground/Volume × destination/stopping sur référence
   et candidat, en gardant toutes les assertions physiques et le repos final.
3. **Contrats maintenus.** Huit tests via `development.py` sur chaque plateforme :
   prime Studio et pas différé ordinaire, préparation native, API publique,
   intentions physiques, captures, remplacements et packages. Les quatre
   replays prime gardent trois runners physiquement égaux à chaque frame,
   six refus d'allocation sans fuite de ledger et l'annulation sans publication.
4. **Revue et périmètre.** Clang 22 et clang-tidy 22 passent sur l'unité modifiée.
   Aucun fichier de production modifié ; noyau Linux identique par SHA-256 au
   lot mémoire et à H. Les campagnes Ground/CBS/FFM/profils de
   [ce lot](../ground-route-observation-20261019/README.md) conservent leurs
   preuves datées ; elles ne sont pas réannoncées comme nouvelles exécutions.

## Limites et suite

`rgn.editor-intent-job` est requalifié dans ce périmètre. Le timeout Windows
`rgn.editor-intent-step-stopping` à180s était conservé ouvert dans ce lot.
Le [lot de complétion](../studio-intent-completion-20261019/README.md)
l’attribue ensuite au polling temporisé et le requalifie sous le seuil inchangé. Les neuf grands flux locaux,
la progression universelle, la parité coopérative dédiée et le budget mémoire
transversal restent ouverts. Aucun gain CPU ni qualification globale Studio.

Prochaine action : attribuer le timeout sous les seuils inchangés, puis reprendre
guidance/dépendances des membres mobiles. Les entrées, recettes, sources exactes,
logs et identités sont dans `evidence.tar.xz` ; chaque membre est relu et vérifié
par taille/SHA-256 dans `manifest.json`.
