# CBS : participant à moins de routes, essai rejeté

PLAN-001 / ARCH-001, **11 octobre 2026**, référence `3945a34a`.
Deux grands exacts toujours au quota, deux bornés inchangés, retour12 légèrement
plus coûteux. Aucun comportement de production intégré.

## Quatre catégories

1. **Sélection.** Contrat statique de préférence pure sur deux masques non
   vides de routes admises. Choisir seulement un participant non fixé ; absence
   si les deux sont fixés. Historique par défaut, moins de routes sélectionné
   explicitement dans la composition privée. 260 100 comparaisons avec comptage
   indépendant des bits, bits hauts/permutations ; 96 408 choix différents.
   Les égalités gardent l'ordre des participants. Aucun oracle gratuit.
2. **Vrai domaine.** 18 partitions des deux implémentations : les enfants
   existants route sélectionnée/complement restent disjoints et exhaustifs,
   parent immuable, matrice inchangée partagée, objectif commun et admission
   du travail conservés. Tests GCC13 du sélecteur, build natif réel GCC13,
   Clang22 ASan/UBSan/NDEBUG/leaks des deux fixtures passent. Refus de fixture
   initial : port booléen du domaine relatif mal représenté par un optional,
   puis compteur de charge non lu ; corrigés sans détendre les diagnostics.
3. **Consommateurs et ressources.** Cinq rapports complets CPU Windows x86_64,
   caps 1M/4096/64MiB, 1800 pas/120 s. Les trois bornés conservent tous leurs
   champs fonctionnels hors travail/conflits, admissions/PMR et durées : 48
   arrivées, objectifs/routes et audit des corps balayés/kinématique conservés.
   Les deux exacts : zéro arrivée. Sortie3 volontaire sur succès du runner,
   `physics=not_simulated`. Aucun nouveau rejeu Recast/C/Java/GUI, des six autres
   exacts, ou qualification CPU/RSS et physique hôte.
4. **Isolation et décision.** Un seul objet CBS modifié sur 384 membres,
   archive de production inchangée. Pas de qualification native Clang stricte/
   cognitive ou d'architecture globale. Producteurs et preuves ZIP relus par
   CRC/SHA, figure inspectée. La diminution de routes permises est un indice
   plus grossier que les largeurs de MDD à coût optimal de la littérature ;
   le profil RGN antérieur montrait souvent un singleton au coût unaire minimal.

| Cas | Travail livré / essai | États livré / essai | PMR livré / essai | Arrivées |
| --- | ---: | ---: | ---: | ---: |
| Exact24 aller | 1000000 / 1000000 | 607 / 581 | 5383348 / 5371908 | 0 |
| Exact24 retour | 1000000 / 1000000 | 538 / 538 | 5373244 / 5373244 | 0 |
| Borné1,25 ·24 aller | 637713 / 637713 | 226 / 226 | 5100928 / 5100928 | 24 |
| Borné1,25 ·12 aller | 146691 / 146691 | 67 / 67 | 2705012 / 2705012 | 12 |
| Borné1,25 ·12 retour | 154861 / 155003 | 69 / 70 | 2702984 / 2703340 | 12 |

![Travail et arrivées](work.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune. Moins d'états
à travail épuisé ne prouve pas une amélioration du solveur.

La [publication des auteurs sur les partitions disjointes](https://idm-lab.org/bib/abstracts/papers/icaps19a.pdf),
consultée le 11 octobre, étudie aussi le choix du participant le plus contraint.
L'indice de largeur de RGN reste distinct : aucune garantie externe transférée,
aucun code externe adopté. Prochaine action : vérifier la preuve puis mesurer
la jointure des six projections spatiales déjà stockées, avec arrondis
conservateurs et payload inchangé. PLAN-001 / ARCH-001 restent ouverts.

[Mesures](measurements.json), [différences](comparison.json), [reçu](receipt.json),
[preuves](evidence.zip), [producteurs](producers.zip), [SHA](manifest.json).
Les scripts privés nécessitent les références et arbres Windows datés.
