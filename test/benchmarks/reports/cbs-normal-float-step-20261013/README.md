# CBS : pas vers zéro partagé, médiane de recherche réduite de15,47 %

13 octobre 2026 · PLAN-001 / ARCH-001 · référence `45d0cc6c`.
GCC13 Release Linux/Windows x86-64, contrôles numériques Clang22/UBSan.

`NormalFloatTowardZero` est un kernel technique partagé dans `framework/math`,
avec un contrat de valeur équivalent à `nextafter(x,+0)`. Sur les nombres
binary64 normaux intérieurs, il décrémente la magnitude encodée d'un bit en
conservant le signe. Format et layout sont vérifiés à la compilation. Zéros,
subnormaux, transition sous le plus petit normal, infinis/NaN, autres formats
et fast-math passent à la bibliothèque. Mode FENV inchangé, mêmes flags/errno
que la bibliothèque, aucun état retenu, allocation ou configuration. Les opérations et leur ordre restent
ceux du kernel spatial historique, y compris les sommes de termes nuls.

Le contrat pur de calcul porte ce helper ; les consommateurs utilisent sa
primitive. Aucun nouvel algorithme sélectionnable, registre, champ ABI ou
dispatch de consommateur. Les encadrements vers−∞/+∞ restent sous leurs propres
contrats : on ne les remplace pas par un pas vers zéro.

## Cinq catégories

1. **Calcul et frontières** : 400 216 voisins binary64 comparés à la bibliothèque,
   bits/flags/errno, dans quatre modes FENV ; deux signes, bornes, zéros,
   subnormaux et payloads NaN. Les 200 112 écarts historiques, 150 000 modèles
   indépendants de capsules, 35 937 contacts/identités, 18 transformations et
   douze extrêmes restent conservés ; payload72.
2. **Substitution et refus techniques** : GCC13/Clang22 UBSan passent ; deux
   fautes (pas de deux ULP, subnormaux pris en fast path) échouent. Un garde
   privé de coût est rouge avant, vert après : un appel à zéro pour un normal.
   Repli de layout et macro fast-math vérifiés, ainsi que float/long double/double
   dans120 cas FENV/errno par contrôle. Aucun signal de plateforme omis.
3. **Cartes et mémoire** : trois originaux, runners propres et instrumentés,
   tous les champs hors temps identiques : routes, objectif, contrôles, témoins,
   admissions, préparation et pic PMR. Huit grands exacts : huit refus identiques
   au million, zéro pas ; limites1M/4096/64Mio conservées.
4. **Consommateurs** : CBS-bounds21, CBS/Recast24 (mondes édités, deux sens),
   coordination40 avec C/Java FFM/publication locale, anciens retours Studio
   3/72 arrivées, généralisation8 et budget5. Aucune campagne globale ni
   qualification ARM/macOS ; les receipts donnent les scopes réellement exécutés.
5. **CPU** : un échauffement, huit triplets CPU0 sous politique native commune,
   256 previews à caches recréés et routes préparées une fois. Recherche bornée
   achevée199 nœuds, mêmes quotas/facteur1,25. Médianes30,16382→25,49714ms,
   −15,47 %, contrôle29,67959ms stable dans les deux sens. Pointe référence36,49ms
   conservée ; candidat23,80–27,40ms. Ce gain concerne la recherche CBS de ce cas,
   pas le temps de préparation ni la latence totale de Studio.

## Appels effectifs du kernel spatial

| Aperçu, zéro pas | Appels avant → après | Réduction | Contrôles/admissions inchangés |
| --- | ---: | ---: | --- |
| 24 mixte exact | 2 478 768 → 1 650 371 | 33,42 % | 1M /822 |
| 24 retour/ordre borné1,25 | 2 991 340 → 1 888 274 | 36,88 % | 514 768 /199 |
| 12 aller borné1,25 | 1 143 467 → 723 877 | 36,69 % | 125 154 /67 |

Les appels avec argument zéro restent191 196/249 482/60 840 dans les deux
versions : leurs effets bibliothèque sont conservés, notamment sous Windows.
Le [prototype conditionnel précédent](../cbs-spatial-rounding-guard-20261013/README.md)
reste rejeté ; ses branches par axe ne sont pas réintroduites.

![Appels](calls.png)
![Timings contrôlés](timing.png)

Orange = référence, bleu = candidat, violet = seconde référence. Axe commun
pour les comptages ; tous les timings sont montrés, seuils inchangés.

![Profil référence](reference-flamegraph.png)
![Profil candidat](candidate-flamegraph.png)

[SVG référence](reference-flamegraph.svg) · [SVG candidat](candidate-flamegraph.svg).
Perf réel199Hz/DWARF32K, sans parents/feuilles inconnus dans les piles CBS.
Largeur = CPU échantillonné, profondeur = appels, couleur = fonction ; poids
conservés après décodage des labels. CPU CBS7,573/6,819s dans ces captures isolées :
attribution uniquement, le gain vient des timings séparés. `__nextafter`
17,92→6,48 % propre ; le calcul inline se retrouve dans `squaredGap`,5,97→12,53 %.
Ne pas additionner les parts inclusives.

Les [fonctions voisines GNU](https://www.gnu.org/software/libc/manual/html_node/FP-Bit-Twiddling.html)
documentent les signaux aux frontières normales. Le
[contrat C++ bit_cast](https://eel.is/c%2B%2Bdraft/bit.cast) fonde le transport
des bits ; les propriétés du format viennent des `numeric_limits`, sans valeurs
métier copiées. Les preuves locales ne qualifient pas toutes les bibliothèques.

Suite : attribuer les seuils/projections recalculés dans `disjoint` et les
traversées de l'index ; chercher des invariants de requête sans changer les
arrondis ni les charges. Polls finis et pages restent à auditer. Huit grands
exacts et PLAN-001/ARCH-001 ouverts ; aucune certification universelle de progrès.

[Résumé](summary.json) · [Evidence complète](evidence.zip) ·
[Hashes/CRC/readback](manifest.json). Perf brut dans deux ZIP inférieurs à50Mio.
Frontières, baseline numérique164, IDE et diff contrôlés. Aucun package vide ou
ancien entry point à retirer ; la bibliothèque reste le repli indispensable.
