# État partagé du routage retenu — 18 octobre 2026

Extraction privée seule depuis `f25c3def` : `RouteTopology` et `RouteState`
quittent l’orchestrateur pour le kernel commun du sous-package incrémental.
LPA* inverse et D* Lite conservent leurs stratégies distinctes, la même file,
les mêmes tie-breaks et buffers. Aucun réglage, algorithme ou ABI public ajouté.
Le contrôle coopératif en cours de préparation est exclu de ce commit.

## Contrat et architecture

L’appelant sérialise l’accès. Topologie immuable partageable, coûts/file propres
à chaque contexte ; aucune recherche d’un service global ni callback retenu.
Les primitives de tas et d’arêtes restent inline : aucun dispatch virtuel ou
allocation ajouté par l’extraction. Pour V nœuds/E arêtes : topologie O(V+E),
état mutable O(V) ; coûts des allocateurs, copies et destructions séparés.
Ce déplacement ne revendique aucun gain CPU et ne constitue pas un audit global.
L’orchestrateur de ce commit descend à 356 lignes ; le kernel privé en a 225.

## Qualification bornée

1. GCC13 Release : production et contrats historiques incrémental/provider
   recompilés avec les options du build configuré, deux exécutables passants.
2. Clang22 Release : même périmètre et deux exécutables passants. Sources et
   headers de la référence superposés empêchent tout mélange avec le correctif
   d’annulation non livré ; SDK natif de référence vérifié par SHA-256.
3. Vingt et un workloads historiques : quatorze exécutables identiques réutilisent
   leur qualification datée ; sept changés sont relancés. Contrats absolus,
   métriques déterministes et comparatifs alternés avec contrôle passent dans
   ce périmètre, seuils inchangés. Les refus streaming antérieurs restent dans
   `prior-qualification.json` ; ce rejeu mesure 248,889 ms de requêtes sous 320 ms.
   Aucun gain de recherche attribué à cette variation de temps.

Pas de nouvelle campagne Studio physique, Java, GPU matériel ni Recast édité
exhaustive pour cette extraction de code seule. Les tests historiques existants
sont conservés. L’annulation en cours de recherche et la guidance spatiale restent
les prochaines actions PLAN-001 ; les grands verdicts Ground ne changent pas.

## Preuves

[evidence.zip](evidence.zip) contient les deux sources candidates isolées, les
headers de référence utilisés, commandes/logs GCC et Clang, identités des SDK et
21 binaires, sept séries de contrats/métriques/temps, qualification précédente et
producteurs. Les binaires et SDK sont des caches locaux immuables, non vendus
avec les preuves. [Intégrité](manifest.json).
