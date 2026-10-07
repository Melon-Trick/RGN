# Priorités CBS ordinales : essais refusés

PLAN-001 / ARCH-001, 7 octobre 2026. Trois priorités privées : plancher élevé,
moins d'axes de routes ouverts, moins de choix de routes restants. Les deux
catalogues à12 arrivent pour chaque priorité ; les trois retours à24 restent
au million de contrôles. Aucun choix activé dans le produit.

Le rang axes réduit le travail des12 de220537/273689 à141909/169695.
Les choix reproduisent tous ses champs non temporels sur ces cinq scènes,
sans preuve d'équivalence générale. Le plancher donne187165/210715. Les trois
priorités augmentent la mémoire retenue des24 contre la production. Aucun gain
CPU qualifié ni borne de progrès : un rang ordinal n'est pas une distance,
et plusieurs routes peuvent rester permises à une solution.

## Contrats et cinq catégories

1. Score pur sous concept explicite, une implémentation par fichier dans CBS ;
   préférence commune et sélection typée centrale. Factory générique possédant
   son facteur ; recherche, partitions, admission, PMR et certificats communs.
   Aucun oracle gratuit, métadonnée de Node, ABI ou consommateur Java ajouté.
2. Trois scores vérifiés sur32768 triples chacun par compilation : ordre strict,
   transivité et incomparabilité ; forme inconnue à clé constante avec ordre
   historique, factories/Open non copiables/mobiles. Node Option88/relatif104.
3. Par priorité/build,768 graphes appariés/1536 recherches/393216 combinaisons
   indépendantes, échelles0,125/1/8, exact1 et borné1/1,25/2. Optimum et sécurité
   vérifiés ;384 paires exact/facteur1 identiques en résultat/options/coût/travail/
   admission/pic et allocations PMR. Clang22/GCC13 Linux, GCC13 Windows et
   ASan/UBSan passent, NDEBUG actif. Le graphe fixe ne varie pas les masques ;
   les ordres finis et les scènes physiques couvrent les masques de routes.
4. Revue stricte des unités réelles et de leurs headers privés : maximum11,
   seuil17 inchangé. Aucun moteur copié, branche de scène ou exception de quota.
5. Quinze scènes physiques Studio figées, facteur1,25 consommé et ressources
   d'origine :1000000 contrôles,4096 nœuds,64MiB. Sécurité des corps balayés
   vérifiée même pour les refus d'arrivée. Source64/bibliothèque/headless de
   production inchangés ; anciennes preuves publiques conservées par identité,
   aucune nouvelle qualification globale ou contrôlée du temps.

La figure native a été inspectée : gris livré, violet plancher, bleu axes,
ocre choix ; même échelle de travail, arrivées et refus explicités.

![Priorités et budget natif](travail.png)

## Mesures natives

| Priorité | Catalogue | Arrivées | Travail | États admis | Pic PMR octets |
| --- | --- | ---: | ---: | ---: | ---: |
| floor | catalog-12-volume-False | 12 | 187165 | 58 | 2701932 |
| floor | catalog-12-volume-True | 12 | 210715 | 57 | 2698004 |
| floor | catalog-24-volume-True | 0 | 1000000 | 271 | 5168912 |
| floor | catalog-24-volume-True-order | 0 | 1000000 | 282 | 5186640 |
| floor | catalog-24-volume-True-transform | 0 | 1000000 | 272 | 5181552 |
| axes | catalog-12-volume-False | 12 | 141909 | 32 | 2691660 |
| axes | catalog-12-volume-True | 12 | 169695 | 32 | 2688348 |
| axes | catalog-24-volume-True | 0 | 1000000 | 204 | 5119112 |
| axes | catalog-24-volume-True-order | 0 | 1000000 | 221 | 5136736 |
| axes | catalog-24-volume-True-transform | 0 | 1000000 | 212 | 5130112 |
| choices | catalog-12-volume-False | 12 | 141909 | 32 | 2691660 |
| choices | catalog-12-volume-True | 12 | 169695 | 32 | 2688348 |
| choices | catalog-24-volume-True | 0 | 1000000 | 204 | 5119112 |
| choices | catalog-24-volume-True-order | 0 | 1000000 | 221 | 5136736 |
| choices | catalog-24-volume-True-transform | 0 | 1000000 | 212 | 5130112 |

## Décision et reproduction

Ces essais ne résolvent pas les retours. Prochaine action : réduire le coût des
preuves facultatives de borne, en conservant les contraintes, la certification
finale et les budgets ; comparer une borne unaire puis des preuves retenues.
ARCH-001/PLAN-001 restent ouverts, aucun ticket clos.

Archive des sources privées, contrats, commandes et logs des quatre builds,
revue stricte, scènes/rapports/sécurité et producteurs. Binaires privés exclus
avec SHA enregistrés ; référence détachée2c63cb3b vérifiée, sources livrées
jamais remplacées. Reports Linux/tmp copiés avant arrêt WSL. CRC/SHA contrôlés
sur Windows/Linux et objets committés. Pas de campagne large inchangée rejouée.
