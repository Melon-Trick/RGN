# Contrat complet d’étendue de l’historique

ARCH-001 / PLAN-001, **6 octobre 2026**, référence `fa1241f4`.
Le kernel dépendait de `minimumRecords` sans que le concept exige cette
métadonnée. Il pouvait aussi accepter moins de records que le minimum annoncé,
ou annoncer une taille dont le calcul débordait. Les deux politiques intégrées
étaient valides ; ce lot corrige leur contrat d’extension et la défense commune.

Le concept exige maintenant un minimum `size_t` constant et positif.
Le kernel vérifie que son étendue annoncée est représentable et refuse
une capacité retournée sous ce minimum avant toute lecture/écriture.
Aucun mode public, ABI, Java ou algorithme de navigation modifié.

## Quatre catégories

1. **Structure et limites** : quatre politiques invalides auparavant acceptées
  par le concept (minimum absent, flottant, zéro, non constant), rouge avant/
  vert après. Le calcul d’étendue avec minimum `SIZE_MAX` reproduit115 mots
  par overflow unsigned avant ; l’instanciation est maintenant refusée.
2. **Ownership et substitutions** : résultats0/1/2048 avec minimum2 refusés,
  2 050 cellules et canaries intactes par cas ; anciens491 584 contrôles,
  16 capacités et deux propriétaires conservés. Clang/GCC sorties exactes,
  ASan/UBSan ciblés passent ; aucun pool ni écriture après refus.
3. **Consommateurs historiques** : framework1 et CBS11 passent via le runner
  de développement ; bibliothèque native et exécutable Studio headless
  identiques octet par octet à la référence qualifiée. Les campagnes Recast,
  C/Java, dix Studio et timings précédentes restent des preuves datées de
  ces binaires, sans les réannoncer comme une campagne globale actuelle.
4. **Architecture** : métadonnée statique désormais dans le contrat consommé,
  validation partagée dans le kernel, aucune condition dispersée dans les
  politiques/consommateurs. Deux vraies unités strictes passent ; sources,
  commandes, refus initiaux et empreintes retenus. Audit global ouvert.

Les onze tickets restent actifs. Prochaine action PLAN-001 inchangée :
examiner les identités déjà certifiées du cache avant de renforcer les bornes.
Les huit cas à24 restent refusés au quota ; aucune arrivée ou vitesse promise.
Archive CRC/SHA vérifiée, recettes incluses ; DEVELOPMENT.md pour le feedback.
