# CBS : réutiliser les sélections sans conflit entre deux passes

13 octobre 2026 · PLAN-001 / ARCH-001 · GCC13 Linux/Windows x86-64.
Référence native `5f1cc2da`, native-identique au main `f0324481`.

Le diagnostic sépare les identités physiques et les requêtes de minimum. Sur
le mixte exact, 98 952 contrôles physiques de la seconde passe ont les mêmes
options, dont 94 771 sans conflit ; 244 requêtes de minimum ont changé. Aucun
minimum ne se réutilise sur cette seule observation.

`CbsSnapshotPhysicalPairWork` implémente le port de sélection partagé et son
cycle de vie de deux passes. Le domaine choisit sa politique par composition
statique ; les anciens matchings à trois arguments restent substituables.
Il copie route/départ, garde seulement les réponses négatives terminées et
repart après normalisation. Le contexte physique capturé reste le même. Chaque
paire conserve son admission de travail/contrôle ; réponses positives, misses
et étendues supérieures au mot vont au service physique. Aucun crédit ajouté
au quota, aucune certification de faisabilité par la sélection. Valeur locale
de 1 552 octets GCC/Clang, zéro heap, pas de rétention par nœud. Le repli au-delà
de64 est une capacité de stockage, pas une limite d'agents ni un réglage métier.

| Aperçu original, zéro pas | Travail avant → après | Admissions | Résultat |
| --- | ---: | ---: | --- |
| 24 retour/ordre, borné1,25 | 547 194 → 514 768 (−5,93%) | 199 → 199 | Même objectif134,950007 et mêmes routes |
| 12 aller, borné1,25 | 126 192 → 125 154 (−0,82%) | 67 → 67 | Même objectif et mêmes routes |
| 24 mixte, exact | 1 000 000 → 1 000 000 | 706 → 822 (+16,43%) | Deux refus au plafond, aucune arrivée |

Les deux bornés conservent tous les champs hors temps, sauf travail facturé
et, pour24, témoins641→633. Le cache relatif direct évince sur ses lectures ;
les lectures évitées changent les recomputations. Ce compteur compte des
témoins produits, pas des collisions uniques. Pic PMR inchangé sur ces deux
recherches ; le mixte explore davantage et son pic passe5 951 824→6 043 120.
Le runner instrumenté et le runner propre ont toutes leurs sorties identiques.

![Travail et admissions mesurés](work.png)

## Cinq catégories de validation

1. Identités : neuf étendues0/1/2/3/8/24/64/65/128,12 532 paires, mutations
   des deux routes/départs, positifs, refus, cache vide et normalisation.
2. Contrats/ownership : admission avant lookup, refus annulé, trois politiques
   substituables dont une non copiable, six prepares, scratch libéré et pic
   identique ; GCC/Clang UBSan. Les fautes injectées dans les sondes privées désactivant
   reuse ou identité échouent ; leurs résultats sont conservés.
3. Anciens consommateurs : CBS-bounds21/CBS-Recast24, coordination40 et Java
   FFM/publication ; trois anciens retours72 arrivées et généralisation8.
   Le défaut séparé de fixture est corrigé dans son [rapport](../studio-cbs-budget-fixtures-20261013/README.md).
4. Originaux/ressources : trois replays comparés et huit exacts au plafond
   1M/4096/64Mio. Les huit restent budgetExceeded,513–822 admissions ; zéro
   pas dans ces aperçus. L'essai de préfixe512 est exclu de la qualification
   de latence : la référence s'arrêtait au travail485 nœuds, le candidat au
   plafond512. Les attentes initiales trop strictes de compteur sont documentées
   par les sorties et les différences conservées, sans seuil historique modifié.
5. CPU/architecture : un échauffement, huit triplets CPU0 selon la politique
   native commune ; 256 previews avec caches recréés, routes préparées une fois,
   même recherche achevée199 nœuds, configuration originale. Médianes29,61088→
   29,46604ms, contrôle30,17583ms stable. Non-régression conforme ; **aucun gain
   CPU établi** dans cette dispersion. La correction finale de composition
   conserve les707 sections exécutables octet pour octet et tous les champs
   hors temps des trois replays. Frontières, IDE, baseline numérique164 et diff
   passent ; aucune nouvelle identité/configuration ABI/Java/Studio.

![Contrôle temporel](timing.png)

## Profils et suite

Vrais perf `cpu-clock:u`,199Hz,DWARF32K : piles CBS sans parent/feuille inconnus.
Les labels d'affichage décodent les symboles et agrègent les instanciations par
fonction ; les poids sont conservés et les piles originales restent dans
l'archive. Largeur = temps CPU échantillonné dans ce profil, couleurs = fonctions,
profondeur = appels. Une capture isolée ne démontre pas une accélération.

![Référence](reference-flamegraph.png)
![Candidat](candidate-flamegraph.png)

[SVG référence](reference-flamegraph.svg) · [SVG candidat](candidate-flamegraph.svg).
`__nextafter` représente17,43/18,19% du CPU propre CBS dans ces captures ; les
rejets spatiaux et comparaisons continues restent dominants. Prochaine action :
compter les arrondis vers zéro sur les gaps non positifs et les produits/sommes
nuls, puis qualifier leur élimination algébrique avec oracle binaire et flags
FENV. Polls finis et pages restent ensuite à examiner. Aucun changement de
rejet spatial n'est intégré dans ce lot. Les huit exacts, PLAN-001/ARCH-001 et
la qualification globale des boucles restent ouverts.

[Résumé](summary.json) · [Evidence complète](evidence.zip) ·
[Hashes, CRC et lecture intégrale](manifest.json). Les données perf brutes sont
séparées dans `perf-reference.zip` et `perf-candidate.zip`, chacune sous50Mio.
Pas de suppression de source/package : la politique physique reste le repli.
