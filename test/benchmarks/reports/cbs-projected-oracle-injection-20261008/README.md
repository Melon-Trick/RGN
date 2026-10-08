# CBS : oracle de groupe injecté, couverture vérifiée

PLAN-001 / ARCH-001, 8 octobre 2026, produit `d314f963`.

Le diagnostic privé reçoit maintenant son oracle par le contrat de projection
payée. La composition conserve l’oracle fini par défaut ; elle pourra fournir
un autre solveur sans le recopier dans le diagnostic. Un résultat obtenu sous
une autre couverture ne produit aucune borne globale de la requête courante.

## Quatre catégories

1. **Contrats, substitutions et anciens lots.** Les deux politiques de sélection
   passent chacune Clang22/GCC13 Linux, GCC13 Windows et ASan/UBSan, NDEBUG.
   Neuf frontières d’injection : trois statuts, couverture différente, coût
   hors lattice, infini, diagnostic absent, échec hôte et interruption au quota.
   Oracle injecté invoqué une seule fois avec la requête/preuve admises ; aucune
   admission ni allocation parasite, compteurs parents conservés. Une signature
   incompatible est refusée statiquement. Par build, les18 432 optima finis,
   11 refus/sept interruptions, route63/substitutions et les anciens768 graphes,
   288 optima/393216 identités restent passants, avec les64 graphes physiques,
   sept frontières et douze cas de diagnostic précédents.
2. **Architecture et consommateur.** Politique détenue par valeur, captures
   empruntées valides pendant l’appel synchrone, type vide par défaut avec
   no_unique_address. Le consommateur dépend de CbsProjectedGroupRelaxation,
   les exceptions restent propagées par le scope RAII. Pas de dispatch hôte,
   singleton, copie d’algorithme ou allocation ajoutée. Strict des deux fixtures
   et headers nouveaux, complexité≤17 ; unité native privée compatible et
   stricte. Refus initial de garde de type réparé, sans suppression. Trois
   fichiers privés changent : diagnostic, type par défaut du domaine et tests.
3. **Régression rouge/verte de couverture.** Retirer uniquement le garde de
   couverture permettrait de présenter une borne sous différences temporelles
   comme une borne de routeMasks. Le mutant privé Clang NDEBUG échoue sur
   « foreign projection coverage or objective published » ; les huit builds
   finaux passent. Ce mutant est une omission contrôlée, pas un échec établi
   de la production ni un ancien commit dont l’API accepterait cet oracle.
4. **Provenance et limites.** Sources privées finales, commandes, refus et
   dépendances retenus avec CRC/SHA Windows/Linux et objets Git distincts des
   octets compilés. Aucun changement de comportement ou ABI du produit,
   aucun nouveau rejeu physique, GUI, Java ou timing dans cette extraction.
   Les18 replays du lot précédent restent leurs preuves datées ; leur coût
   n’est pas revendiqué pour un nouveau solveur.

```mermaid
flowchart LR
    C[Composition] --> D[Diagnostic unique]
    D --> I[Contrat de projection payée]
    I --> F[Oracle fini actuel]
    I --> R[Futur oracle relatif]
    I --> S[Substitutions de test]
    D --> G[Garde de couverture et objectif]
    G --> O[Observation scalaire]
```

L’oracle relatif reste à construire et qualifier : preuve temporelle du même
snapshot distincte de la preuve d’objectif, capacités de masques/remappages et
doublons, oracle indépendant et interruptions avant mesure physique. Ne pas
faire passer une capacité non supportée ou un calcul interrompu pour NoPath.
Si une borne conjointe est calculée, la recomposer avec des groupes extérieurs
disjoints et comparer le gain au travail payé avant toute intégration.

[Le solve fini reste refusé sur les grands cas physiques](../cbs-current-physical-group-20261008/README.md).
Exact large conserve huit refus historiques ; le borné conserve ses arrivées
datées. Aucun ticket clos, remaining ouvert, aucune qualification universelle.
Sources et commandes dans evidence.zip ; aucun quota ou test historique retiré.
