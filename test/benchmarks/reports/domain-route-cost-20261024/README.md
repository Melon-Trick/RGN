# Coût des estimations multidomaines

La boucle historique de 32 requêtes Ground passe de **219,293 à 172,3855 ms**
en médiane (−21,4 %), sans changer ses résultats ni son plafond de 320 ms.
Les huit triplets ont des contrôles stables ; aucune observation, warmup compris,
ne dépasse ce plafond. Les 21 anciens contrats de benchmark passent.

## Contrat et architecture

Les deux recherches partagent un calcul de coût pur dans
`route_search_support.h`. Avant une estimation, elles remplacent son coût inconnu
par zéro : seuls les résultats finis et non négatifs peuvent former une arête.
Si cette borne ne peut améliorer l'incumbent fini, l'estimation est inutile.
La distance du connecteur est déjà facturée par le contrat ; aucune distance
minimale n'est supposée pour le chemin interne au provider. Les requêtes
partielles conservent toutes leurs estimations et leurs fronts locaux.

L'ordre des additions binary32, le seuil de relaxation historique, le dispatch,
les quotas et les refus nécessaires restent inchangés. Pas de cache, allocation,
nouveau mode ou réglage. Intent reste QueryOptions/MultiDomainSettings ; Candidate
reste la recherche existante ; ProviderQueryReadSet possède les révisions et
certificats. Matérialisation, admission et autorité d'exécution sont conservées.
Les deux objets de recherche sont les seuls modifiés sur **427 objets par OS**.
Le routage retenu, dont le pliage de coût diffère, reste distinct.

Pour E arêtes inspectées, D éliminations prouvées et P coût d'une estimation,
le travail est O(E + (E−D)×P), contre O(E×P) auparavant ; pire cas inchangé.
La vérification est O(1), sans rétention ni allocation ; P inclut callbacks,
allocations et libérations. Le commentaire d'implémentation détaille les limites.

## Cinq catégories de validation

| Catégorie | Preuve retenue |
| --- | --- |
| Régression et variations | 2 352 cas par OS : domaines de fixture Ground/Volume/Surface, transformations, ordres, projections, partiels, coûts génériques, estimates scalaires ou matérialisés ; refus de budget/publication conservés. Référence : 576 assertions d'appels évitables échouent, 2 352 contrôles fonctionnels passent. |
| Anciens contrats et ports | 17 contrats et Java/FFM/publication par OS ; après nettoyage d'includes, quatre contrats par OS et archives natives identiques. DLL Windows relinkée : FFM/publication rejoués. 17 tests Python du runner/scopes passent. |
| Mondes et routes | 208 paires de captures Recast, 24 paires CSV : trois mondes, éditions et deux directions. Égalité hors quatre timers et bijection explicite des IDs locaux ; 29 variantes streaming sérialisées identiques. |
| Qualité et mémoire | Quatre unités Clang22 qualifiées après correction des includes ; échecs initiaux conservés. Deux producteurs et fixture sous ASan/UBSan ; Memcheck sur le SDK entier : 183 613 allocations/libérations, zéro erreur et zéro octet vivant en sortie. |
| Performance | 21 contrats absolus, 17 entrées binaires identiques, quatre comparatifs contrôlés passants. Estimations Ground 147 072→110 688 (−24,7 %) ; instructions de la seule boucle 2 655 408 305→2 088 584 455 (−21,35 %). |

Le benchmark navigation-engine conserve un surcoût mesuré 32,188→33,117 ms,
sous son garde ; pas de gain CPU global annoncé. Les archives SDK de référence
sont complètes, sans remplacement d'objets. Les objets clients vérifiés sont
réutilisés ; aucun SDK/source dupliqué par tentative. Ryzen 7 7735HS, GCC13.3,
WSL2 ; timings épinglés sur le premier CPU autorisé, configuration dans les reçus.

## Profils et limites

Les flamegraphs sont dans l'archive : mêmes largeur/échelle de cycles pondérés,
981/925 échantillons, zéro perte sur les captures sélectionnées. Les piles ayant
un nom non résolu représentent 1,558/1,678 % du poids détecté. Le premier profil
candidat perdait un échantillon ; il reste conservé, avec une seule reprise
diagnostiquée et un tampon perf de 4 Mio par CPU. Aucun seuil de benchmark changé.
Les PNG 1200×398 ont été inspectés. Les profils instrumentés restent diagnostiques.

Ces passages couvrent les campagnes finies indiquées ; ils ne prouvent ni un
progrès universel, ni toute la GUI Studio, ni la résolution des neuf grands refus
Ground. Aucun contrôle UI/format public n'est modifié. Le prototype de clipping
Ground reste sauvegardé : sa réintégration et sa qualification sur ce noyau sont
la prochaine action. ARCH-001/PLAN-001 restent ouverts ; compteurs 120/102 inchangés.

[Archive](evidence.zip) · [Empreintes et mesures](manifest.json) ·
[Entrées publiques figées](public-inputs.json).
`python test/benchmarks/reports/domain-route-cost-20261024/verify.py --check-source`
vérifie les preuves sans extraction et les sources courantes ; sans option,
il vérifie la qualification datée indépendamment des évolutions ultérieures.

## Rétention du lot terminé

Les captures brutes terminées et leurs produits reconstructibles sont retirés
après vérification : **278 425 167 octets** dans le workspace Windows et
**161 805 345 octets** dans le scratch Linux, soit **440 230 512 octets logiques**.
SDK courant, worktrees, références encore nécessaires et prototype Ground
sauvegardé sont conservés. Ce total ne mesure pas la contraction du VHD WSL.
[Reçu Windows](retirement.json) · [Reçu Linux](retirement-linux.json).
