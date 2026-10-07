# Guidage ordinal privé et matrice CBS élargie

PLAN-001 / ARCH-001, **7 octobre 2026**. Référence exacte `a147327f`, Open
possédé sous contrats. Aucun comportement borné intégré ni ABI/configuration
publique ajoutée ; production native conservée. Clang22 Linux Release,
GCC Linux/Windows13, ASan/UBSan ; NDEBUG actif.

## Ce que ces expériences isolent

Un noyau focal unique sous port Open possédé, non copiable/mobile. Plancher,
borne dyadique conservatrice et préférences sont séparés ; chacune possède
son fichier. Admission, domaine, kernel de recherche, rétention, conflits et
budgets partagés. Trois variantes :coût élevé/basse borne/ancien serial,
même préférence avec serial récent uniquement sur égalité, et serial récent
comme priorité principale parmi les seuls états éligibles. Ces serials sont
issus de l'admission canonique, sans géométrie ni cas de scène spécial.

Le départage inversé est **identique dans tous les champs non temporels** au
profil coût précédent sur les cinq scènes. Le guidage par serial principal
réussit trois cas sur cinq :il perd24 aller, garde retour24 au quota et arrive
sur24 transformé833189 contrôles/coût132,683340. Les12 utilisent217063/207228
contrôles, coûts62,433337/61,550003. Il n'est pas retenu comme amélioration globale.

La variante guidée par le coût, reconstruite sur les contrats possédés actuels,
est reprise sur les **huit grands cas historiques**. Exact :deux12 arrivent,
huit24 refusés. Borné privé :7/10 cas arrivent,
dont5/8 grands ; les autres refus restent visibles.

| Cas | Agents arrivés | Contrôles | Pic PMR octets | Objectif catalogue s |
| --- | ---: | ---: | ---: | ---: |
| 12-volume-False | 12 | 220537 | 2705012 | 62.500003 |
| 12-volume-True | 12 | 273689 | 2703228 | 62.900003 |
| 24-volume-False | 24 | 920890 | 5061088 | 134.833340 |
| 24-volume-True | 0 | 1000000 | 5082768 | 0.000000 |
| 24-volume-False-mixed | 24 | 544321 | 5593168 | 146.350008 |
| 24-volume-False-order | 24 | 870307 | 5056960 | 134.350007 |
| 24-volume-False-transform | 24 | 853290 | 4979664 | 134.833340 |
| 24-volume-True-mixed | 24 | 556050 | 5608768 | 147.050008 |
| 24-volume-True-order | 0 | 1000000 | 5112968 | 0.000000 |
| 24-volume-True-transform | 0 | 1000000 | 5111816 | 0.000000 |

![Mesures natives sur la matrice élargie](resources.png)

Vert :baisse/égalité ; rouge :hausse. Échelle commune par panneau. La référence
exacte est rejouée pour les cinq entrées complémentaires ; les cinq premières
proviennent du lot Open par identité SHA du binaire. Inputs figés avant chaque
campagne ; sources et bibliothèque vérifiés après. Pas de timing CPU qualifié.

## Cinq catégories de validation

1. **Guidage et éligibilité** :kernel partagé,512 traces/24576 pops pour coût/
   départage et768/36864 pour le serial principal, quatre facteurs et deux ordres.
   Le facteur1 de la préférence coût garde l'ordre exact. Le serial principal
   est vérifié parmi les états éligibles ;16 ties forcés distinguent les serials.
2. **Bornes et ownership** :4096 plafonds par fractions exactes pour chaque
   compilation, extrêmes/invalides sans allocation, PMR/refus/clear/libération,
   contrats historiques56/60 et384 recherches/49152 combinaisons exhaustives à
   trois échelles et deux sélections de conflits. Clang/GCC/ASan/UBSan/Windows.
3. **Architecture ciblée** :port possédé actuel réutilisé, comparateurs séparés
   de la borne et du kernel ; deux unités strictes par variante, seuil17 inchangé.
   Ancienne recherche22 et propriétaires MAPF29/21/67 du lot Open restent ouverts.
   Les stratégies privées ne sont ni exposées ni réparties dans les consommateurs.
4. **Anciens contrats et grands groupes** :21 consommateurs C++/C/Recast par
   variante donnent18/21 ; les trois minimums exacts refusent toujours la
   substitution bornée, noms/logs/XML retenus. Dix scènes dont huit24 :ordres,
   profils mixtes et transformations, quotas inchangés, oracle de corps balayés.
   Un refus au quota et sa sécurité ne constituent pas une arrivée.
5. **Topologies Studio** :12/12 pour l'exact puis12/12 pour le privé coût, sur
   entrepôt à chicanes, corniche, anneaux décalés et puits ;aller/retour,
   LPA*/D* Lite Ground et Volume ordinaire explicitement configuré. Trois acteurs,
   consommateurs/configuration/finalité/sécurité vérifiés ;aucune relaxation du
   quota des graphes fins. Ces scènes restent ouvrables dans Studio.

## Diagnostic et prochaine unité

Le [travail CCBS sur les symétries](https://ojs.aaai.org/index.php/SOCS/article/view/31553)
étudie bypass et cliques ;le [travail CCBS précédent](https://ojs.aaai.org/index.php/AAAI/article/view/17338)
adapte priorité de conflits et partitions disjointes au temps continu. Ces
lectures n'autorisent pas de transférer leurs garanties à nos corps/dynamiques.
Le [code des auteurs EECBS](https://github.com/Jiaoyang-Li/EECBS/blob/master/inc/ECBSNode.h)
compose des priorités de distance et estimations ;notre focal ordinal reste
une sonde distincte, sans estimation apprise ni solver externe mesuré.

La variation de serial seule ne résout pas le retour24. Le coût guidé produit
des arrivées privées supplémentaires, avec objectifs différents du minimum
exact. Une famille publique doit exposer son facteur/garantie et préserver le
heap exact, les préfixes ABI, constructeurs Java, options/persistance/rapports
Studio. Les limites corporelles et temporelles non qualifiées restent explicites.

Les huit refus24 exacts de production, Ground/modèles mixtes, GPU, streaming
et conformité ARCH globale restent ouverts ;aucun ticket clos. Les benchmarks,
Java/publication et launcher du lot Open restent leurs preuves datées sur la
production inchangée, pas une qualification CPU ou une parité publique du focal.
Archive CRC/SHA vérifiée Linux/Windows ;sources, configurations et refus retenus.
