# CBS : projection relative complète, borne encore insuffisante

PLAN-001 / ARCH-001, 8 octobre 2026, produit `cb9bc068`.

**Le moteur relatif partagé calcule les quatre bornes conjointes sans épuiser
le budget, mais leur composition avec les seules bornes unaires extérieures
reste plus faible que la borne déjà livrée.** Aucun changement de comportement
n’est intégré au produit. Les quatre grands catalogues restent au quota.

## Cinq catégories de validation

1. **Contrats, optima indépendants et anciens lots.** Deux configurations de
   sélection, chacune sous Clang22/GCC13 Linux, GCC13 Windows et ASan/UBSan,
   NDEBUG : huit builds passent. Par build, 18 432 projections relatives sont
   comparées à une énumération exhaustive indépendante, en plus des 18 432
   projections ordinaires conservées ; 64 graphes, 24 permutations, trois
   échelles et quatre variantes de routes/masques/horizon. Seize frontières
   relatives couvrent capacités absentes, différence temporelle parente,
   doublons canoniques, objectif incompatible, PMR/nœuds/host et quatre
   interruptions de travail ; route63 conservée. Cinq configurations privées
   et les deux factories satisfont les mêmes contrats de probe payé/once.
   Les anciens graphes768, optima288, identités393216, sélection physique64,
   frontières7, root12 et injection9 passent. L’oracle indépendant utilise un
   modèle de conflit abstrait invariant par translation ; il ne qualifie pas
   toutes les géométries de corps balayés.
2. **Architecture et revue stricte.** Le contexte de projection, remapping,
   classification et admission non publiée sont communs aux deux moteurs.
   Le domaine relatif est consommé derrière son contrat, sans copier son
   algorithme. Validation d’arrivée, snapshot et seed de masques ont leurs
   responsabilités séparées. Deux factories sous contrat ; composition privée
   centrale et table immuable, aucune branche de solveur dans le consommateur.
   Strict des deux fixtures/headers ≤17 et unité native propre, sans nouvelle
   suppression. La preuve temporelle du même snapshot est distincte de la
   preuve dyadique d’objectif ; un coût arbitraire même sur la bonne lattice
   est refusé s’il diffère de l’arrivée préparée. Les refus initiaux de build,
   d’includes et de complexité sont retenus avec leurs réparations.
3. **Douze replays physiques.** Six contrôles et six sondes relatives : deux
   catalogues12 et quatre24, aller/retour, ordre et repère. Les six contrôles
   reproduisent tous les champs historiques hors temps. Les deux12 arrivent,
   sans groupe sélectionné. Les quatre24 calculent une borne de groupe, mais
   restent refusés au million. Tous conservent les gardes de sécurité et caps
   originaux 1 000 000 contrôles/4 096 nœuds/64MiB. Les admissions privées
   comptent dans le quota parental ; le solve ne publie aucun plan.
4. **Coût et portée des résultats.** Les quatre projections relatives coûtent
   71 721–105 208 contrôles de tentative et sept admissions chacune, contre
   803 072–810 908 contrôles sans résultat dans le précédent essai ordinaire.
   Le compteur comprend sélection/solve/composition, pas seulement le solve.
   Aucune vitesse CPU n’en est déduite. Borne complète115,63333936408162 /
   116,06667272001505, contre117,73333947360516 /119,00000620633364 et
   119,13333954662085 pour le cas transformé déjà livrés : zéro gain de borne. Sur les12, les comptes1397 et résultats
   précédents sont conservés. Les changements de PMR et d’admissions des24
   ne constituent pas une réussite d’arrivée. `status=0` sans groupe est le
   résultat par défaut, pas une preuve NoPath.
5. **Provenance et visualisation.** Les headers et l’unité native réellement
   compilés sont comparés byte à byte à la source finale ; la fixture copiée
   avant ses derniers tests n’est pas une dépendance de ce build natif.
   Les tests de contrat utilisent la fixture finale. Headers main après les
   headers privés ; référence Linux2c63cb3 vérifiée avant campagnes. Ledgers
   working/Git distincts, archive CRC/SHA vérifiée Windows/Linux/objets Git.
   Figure via tools/visualization, échelles communes, inspectée. Rapport16
   copies scalaires sur pile sans perte ; mémoire totale et verrous externes
   restent non qualifiés.

| Cas | Groupe | Contrôles de tentative | Admissions privées | Admissions totales | Arrivées |
| --- | --- | ---: | ---: | ---: | ---: |
| 12 aller | aucun | 1 397 | 0 | 817 | 12 |
| 12 retour | aucun | 1 397 | 0 | 53 | 12 |
| 24 aller | 1/2/4 | 71 721 | 7 | 369 | 0 |
| 24 retour | 1/2/4 | 105 208 | 7 | 197 | 0 |
| 24 ordre | 1/2/4 | 103 855 | 7 | 207 | 0 |
| 24 repère | 1/2/4 | 102 908 | 7 | 227 | 0 |

Les indices sont des observations, jamais une sélection codée en production.

![Projection relative payée](relative-group-comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Barres : travail total natif,
pas temps CPU. Les admissions privées figurent dans le tableau.

## Décision et suite

Garder ce prototype privé. Recomposer la borne conjointe avec les certificats
payés de groupes extérieurs disjoints, sous la même preuve d’objectif. Vérifier
l’exclusion des trois participants, les certificats incomplets et les arrondis
contre un oracle indépendant ; aucun double comptage, solve gratuit ou crédit.
Si la borne reste dominée, ne pas l’activer pour seulement ajouter du coût.
Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf)
motivent la séparation entre collisions courantes et dépendances des
alternatives ; leurs résultats expérimentaux ne sont pas transférés à RGN.

Capacité actuelle : masques canoniques du snapshot préparé, horizon fini,
translation relative admise et objectif d’arrivée préparée. Différences
parentes et identités de routes éliminées sont explicitement non supportées.
L’admission temporelle doit appartenir exactement au snapshot immuable fourni,
sous le même verrou : une preuve d’objectif seule ne suffit pas.
Les quatre autres grands cas, Recast, Java, GUI et timings contrôlés ne sont
pas rejoués dans ce lot privé. Node88/104, entrées64/56 et ABI1.122 du produit
inchangés. Exact large conserve huit refus ; les arrivées du mode borné restent
leurs preuves datées. Aucun ticket clos, aucune qualification globale.

[Oracle ordinaire refusé](../cbs-current-physical-group-20261008/README.md).
Sources finales, producteurs, logs, scènes et refus dans evidence.zip ; binaires
privés sous build avec SHA. Aucun seuil ni ancien garde retiré.
