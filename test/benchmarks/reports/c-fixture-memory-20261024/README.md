# Contrats mémoire des fixtures C

Qualification du **24 octobre 2026**, référence `54236b78`, LINT-002. Sept fichiers
de fixtures/transport de test sont concernés ; aucun fichier du SDK de production.

La construction des préfixes historiques de visibilité prépare maintenant un
objet complet typé, puis utilise le helper existant d'allocation réellement courte.
Trois `memcpy` et un `memset` locaux disparaissent. Les queues absentes/partielles
conservent leurs octets tous à un via `UINT32_MAX` ; le champ complet conserve
la politique demandée. Aucun accès typé à un objet alloué trop court n'est ajouté.
Le helper garde les bornes, l'allocation exacte et son contrat de représentation.

Les comparaisons de rollback restent **bit à bit**, padding compris : vues explicites
en octets et comparaison explicite à zéro. Les copies/sentinelles à tailles fixes
restent nécessaires à ces assertions. Dix annotations locales documentent leurs
bornes ou les trois formats de diagnostic littéraux et leurs arguments numériques.
Aucune désactivation globale. Le hash float partagé affirme à la compilation
l'égalité des tailles float/uint32_t, en C11 et en C++ ; aucune conversion numérique
ou violation d'aliasing ne remplace la copie de représentation.

## Cinq catégories

1. **Propriétaires et bornes.** Préfixe partagé réutilisé, quatre opérations brutes
   retirées ; extents des tableaux locaux, objet complet/future tail et préfixe de
   type commun revus. Imports directs et initialisations explicites sont rétablis.
   Les constantes de fixtures, quotas, assertions et cas historiques restent conservés.
   La remise en forme de l'ancienne fonction de placement n'en change pas les valeurs.
2. **Analyse statique.** Six unités ciblées :49 diagnostics avant, zéro après
   (14 avis d'API,18 initialisations,5 dépendances directes,6 comparaisons de
   représentation et6 comparaisons implicites à zéro). Quatre appels sont retirés,
   dix avis qualifiés localement. Extension à **23 fichiers C /27 recettes**, dont
   cinq variantes du plugin :26 recettes passent, une inclusion directe manque dans
   `c_api_tests.c`. Ce refus est conservé ; après ajout du header des identités,
   seule cette recette est rejouée et passe. Manifest complet : seul ce fichier a
   changé entre le relevé et la réconciliation. Toutes les recettes C sont donc
   qualifiées dans ce contexte Linux/Clang22. Les94 avis d'API du relevé initial
   sont réconciliés sous ce périmètre C ; aucun nouveau total natif global déduit.
3. **Consommateurs et sorties.** Six contrats avant/après par OS :24 exécutions
   CTest, plus24 replays directs aux sorties identiques par OS. Le contrat C général
   ajoute quatre exécutions avant/après. Total52. Corpus C++ et C :216 groupes,
   4968 lignes, même empreinte `14628460469690720334`. Visibilité :48 configurations ;
   Ground :288 variantes et17 refus/callbacks ; arrivées au repos :11 cas. Les
   replays et leurs métriques restent identiques, sans qualification CPU nouvelle.
4. **Refus d'altérations.** Huit sondes avant/après Windows/Linux : un `-0.0`
   injecté dans la sortie non participante est toujours refusé (exit4), comme
   l'écrasement du premier octet du canari futur (exit1). Ces refus vérifient que
   les contrôles conservés portent sur les octets, pas seulement l'égalité flottante.
   Les sondes restent privées et archivées ; elles ne modifient pas le SDK.
5. **Mémoire et production.** Douze processus complets Memcheck avant/après,
   zéro erreur/fuite,43404 allocations et libérations cumulées. Dix sondes
   ASan/UBSan instrumentent les cinq fixtures C et leurs headers inline ; le SDK
   lié reste le Release ordinaire, entièrement observé par Memcheck. Les archives
   natives et bibliothèques C sont identiques par OS. Aucun gain CPU ou identité
   des exécutables de fixtures n'est revendiqué.

Les sources, diff, scripts, commandes, manifestes, journaux complets et refus
intermédiaire sont dans `evidence.zip`. Le premier relevé C reste marqué partiel ;
le reçu final le réconcilie, sans effacer l'échec initial.

```sh
python test/benchmarks/reports/c-fixture-memory-20261024/verify.py --check-source
```

ABI1.139, baseline164 et défauts inchangés. Les garde-fous précis sur les appels
connus ne prouvent pas une absence universelle d'erreur mémoire. Pas de nouveau
parcours Studio GUI/Java FFM, corpus Recast ou benchmark pour ces modifications
de fixtures. Les autres sources C++/Studio/Java, headers système et11 fichiers
non configurés du relevé initial restent hors de cette qualification. LINT-002
reste ouvert ; remaining120 cochées/102 ouvertes et11 tickets actifs.
