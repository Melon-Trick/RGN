# CBS : certificat de départ du kernel radial

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `142f382ddfeda8a5f481d5eff86e4994249a14ee`.
Le parcours d'exclusion partagé conserve maintenant un rayon certifié sous
`CbsPairEscapeStrategy`. La façade scalaire historique publie seulement son
ancien coût/complétude ; caches, ABI et stratégies hôtes restent identiques.

## Cinq catégories validées

1. **Compatibilité historique** : 27 540 cas, trois implémentations comparées
   à la référence pré-extraction conservée exclusivement dans les tests.
   Bits du coût, complétude, ordre des rappels et travail identiques. Fenêtres
   0/1/3/7, tous départs admis, exclusions asymétriques de largeurs 0/1/3,
   trois topologies (contiguë, contacts supplémentaires, exclusion totale),
   routes 0/63, ordre transformé, exposants 0/500/1000 et plafonds présents/absents.
2. **Certificat indépendant** : 141 480 départs faisables énumérés indépendamment
   des rappels du kernel. Chacun domine au moins un des deux corners : retarder
   le premier ou le second du rayon. Les corners hors fenêtre sont écartés avant
   addition de ticks. Le minimum des deux objectifs canoniques complets à
   24 termes est inférieur ou égal à chaque objectif faisable, dans les deux
   placements d'acteurs et avec des coûts hétérogènes. Aucun corner n'est déclaré
   faisable. Les 13 608 plafonds partiels peuvent conserver un rayon prouvé par
   les exclusions précédentes, sans devenir des minima scalaires exacts.
3. **Admission et ownership** : 118 752 préfixes payés budget/cancel comparés à
   l'ancienne référence. Aucun rappel supplémentaire ni allocation dans le
   kernel ; certificat retourné par valeur, aucun callback/objet géométrique
   retenu. Les 64 substitutions/refus historiques de composition et cache sont
   rejoués. Le coût scalaire et les slots de cache de 64 octets restent inchangés.
4. **Consommateurs** : cinq anciens consommateurs recompilés contre les headers
   candidats ; development `cbs-bounds` **11/11**. Les quatre originaux Studio
   conservent exactement tous les champs hors temps d'exécution, dont routes,
   objectif, travail et pic scratch. Deux 12 arrivent ; les deux 24 restent
   refusés au million de contrôles, avec zéro arrivée. Les contrôles de corps
   sont ceux des replays natifs originaux. Pas de nouvelle qualification
   Recast/Java, de variantes physiques, de timings CPU ni de qualification globale.
5. **Architecture/conventions** : contrat explicite du certificat, kernel radial
   unique et consommateur scalaire séparés. Complexité native 14 conservée,
   wrapper sans branche ; fixture maximale 13 après séparation des axes,
   construction des corners et vérification des feuilles. Strict deux unités
   passantes ; ancienne fixture 25 avant séparation retenue dans les preuves.

## Limites et prochaine action

La correction des **six dépassements flottants** de la composition du matching
reste ouverte : le certificat radial n'est pas encore transporté dans le
minimum sur toutes les routes ni composé dans l'objectif global de CBS.
Il dépend des préconditions relatives/horloge/holds déjà requises par le domaine.
Ce lot ne prouve aucune progression universelle, gain CPU ou résolution à 24.
Prochaine action : conserver ce certificat dans la composition fixe et une
agrégation complète de toutes les routes, puis qualifier une borne canonique
monotone sous les gardes de travail/mémoire inchangés. Ne pas sommer des bornes
globales ni ajouter une tolérance de coupe.

![Ressources natives exactement conservées](resources.png)
Gris : référence acceptée ; vert : extraction du kernel radial. Axes communs par
unité. [Mesures](measurements.json), [résumé](summary.json), [manifest](manifest.json),
[sources, commandes, journaux et régressions](evidence.zip).
Archive : 652,622 octets, SHA-256 `62bb3ad476815d473d5b5f67ea4e0bc05582c91a82931b69efe5c6286fd521fa`.
