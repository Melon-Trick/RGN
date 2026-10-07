# CBS exact : réutilisation des préparations refusée

PLAN-001 / ARCH-001,7 octobre2026,produit `98f6debc` inchangé.
Deux essais privés conservent les deux petites arrivées mais ne résolvent aucun
des quatre grands cas exacts essayés. Ils restent plus coûteux sur les petits
cas que le produit livré :**aucune activation**.

## Quatre catégories

1. **Contrats et ownership.** Préparation directe/mémo sous même contrat,
   factory/port/implémentations séparés. Cache limité à un parent/query immutable,
   clé canonique complète possédée **avant** normalisation,résultat admissible
   readonly possédé,absence distincte et aucune insertion après interruption.
   Chaque lookup paie une comparaison ;allocation intégralement PMR et sous
   caps originaux. Deuxième essai :admission de candidats sous contrat,identité
   de partition fournie par le domaine,capacité inconnue explicite→aucun rejet.
   Identité relative et split partagent finalement leur helper de choix ;
   aucune règle de scène, nouveau champ Node ou ABI/Java public.
2. **Quatre builds de chaque essai.** Clang22/GCC13 Linux,GCC13 Windows,
   ASan/UBSan NDEBUG ;768 graphes appariés/1536 recherches/393216 combinaisons
   indépendantes,trois échelles/exact/facteurs1/1,25/2. Optimum/borne/feasibilité
   et mémoire libérée passent.384 identités de composition **dans chaque
   moteur privé**,sans identité avec le livré revendiquée. Huit frontières
   d'expansion précédentes conservées ;cache :clé avant mutation,options et
   contraintes distinctes,hit payé,absence mémorisée,interruption non mémorisée,
   allocation refusée/retry,parent incorrect refusé,aucune mémoire restante.
   Identité :256 parents/six paires sur uint8/uint64,oracle popcount indépendant,
   admission unique/hits/capacité inconnue et ownership contrôlés.
3. **Revue finale et refus conservés.** Deux unités réelles de chaque essai
   strictes/seuil17 inchangé. Le premier lint de la fixture d'identité refuse
   un widening cast mal placé :calcul borné par étapes,requalifié sur quatre
   builds. Le split et son identifiant sont revus pour partager leur calcul.
   Cela change les binaires :**transfert refusé**,six replays frais du binaire
   final gardent toutes les métriques hors temps du premier essai unique.
   Deux refus de runner de finalisation (dépendance non copiée encore puis
   __file__ du wrapper absent) sont corrigés sans toucher le produit ;sources
   et compilation finales explicites,aucune campagne héritée par simple nom.
4. **Douze replays physiques et décision.** Six cache +six unique final,
   configuration exacte/facteur1,caps1000000/4096/64MiB et corps balayés passent.
   Les six contrôles historiques du moteur partagé appartiennent au
   [lot précédent](../cbs-prepared-floor-refused-20261007/README.md),pas à une
   nouvelle qualification globale. Les deux12 arrivent ;les24 aller/retour/
   ordre/repère restent au million. Quatre autres grands cas non rejoués,
   aucun Recast/Java/timing privé élargi après ces screens défavorables.

![Cache petits cas](cache-1.png)
![Cache grands retours](cache-2.png)
![Partitions uniques petits cas](unique-1.png)
![Partitions uniques grands retours](unique-2.png)

Bleu :arrivée ;rouge :quota. Compteurs natifs,axes communs ;figures inspectées.

| Catalogue | Travail livré | Cache | Partitions uniques final | Arrivées cache/unique |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 690750 | 872071 | 871388 | 12/12 |
| catalog-12-volume-True | 163975 | 192104 | 192328 | 12/12 |
| catalog-24-volume-False | 1000000 | 1000000 | 1000000 | 0/0 |
| catalog-24-volume-True | 1000000 | 1000000 | 1000000 | 0/0 |
| catalog-24-volume-True-order | 1000000 | 1000000 | 1000000 | 0/0 |
| catalog-24-volume-True-transform | 1000000 | 1000000 | 1000000 | 0/0 |

Le cache restaure le12 aller perdu par l'essai sans cache (1000000→872071),
mais reste au-dessus du livré690750. L'admission unique871388 n'apporte pas
le progrès recherché. Réduire des préparations répétées ne suffit pas ici à
qualifier une meilleure recherche exacte. Aucun gain CPU ou progrès universel.

## Suite

Tester la préparation différée derrière un contrat de cycle de vie :placeholder
admissible max(coût courant,borne ancêtre),préparation uniquement au pop,
clone possédé pour garder les clés admises gelées,requeue avant géométrie/
publication et admission des clés normalisées comptée. Comparer d'abord le
contrôle historique puis optima indépendants,normalisation/refus/ownership et
six replays. Les budgets restent identiques ;aucune augmentation de Node.

Sources/logs/commandes/contrats/replays et refus dans evidence.zip ;binaires
exclus avec SHA/copies build retenus. CRC/SHA Windows/Linux/objets Git committés
vérifiés. PLAN-001/ARCH-001 et les huit grands catalogues exacts restent ouverts.
