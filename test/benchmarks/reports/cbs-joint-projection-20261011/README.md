# CBS : certificat conjoint des six projections

PLAN-001 / ARCH-001, **11 octobre 2026**, parent `210bc00a`, ABI1.124.
Les dix catalogues bornés gardent leurs **216 arrivées**, avec moins de contrôles
facturés et les mêmes états/mémoire PMR. Leurs rapports complets restent identiques
hors travail/conflits et durées. Aller24 :637713→634525 (−0,50 %), aller12 :
146691→145610 (−0,74 %). **Les huit grands exacts restent au million, zéro arrivée.**
Leur supplément d’états/PMR au quota est conservé ; ce n’est pas une résolution.

## Cinq catégories

1. **Contrat et preuve.** Helper de calcul pur partagé dans Planning, aucun mode,
   branche de consommateur, stockage ou ABI/Java ajouté. Les six projections déjà
   stockées satisfont `|P(v)|²+|N(v)|²=4|v|²`. Les écarts entre intervalles sont des
   minorants des composantes du déplacement réel ; leur somme vers le bas dépasse
   seulement un rayon carré arrondi vers l’extérieur. Calcul des écarts unique,
   anciens rejets et court-circuit conservés. Payload72 octets. Certification des
   feuilles, temps/holds, charges et repli partagés inchangés.
2. **Géométrie indépendante et régression.** Distance minimale entre deux segments
   par candidat stationnaire et quatre minima de bord en long double :150000
   modèles à trois échelles,35937 identités entières/contacts limites,12 extrêmes
   (subnormaux à proximité du maximum float). Dix-huit variantes de la régression
   (échelle, permutation d’axes, translation) échouent sur le header parent et
   passent sur le final. Un mutant compilé de rayon joint sous-estimé est refusé.
   Comparaison privée à l’ancien rejet :aucune perte,14 séparations supplémentaires
   confirmées séparément par fractions rationnelles exactes. Les modèles finis
   complètent la preuve algébrique, sans constituer une exhaustivité des flottants.
3. **Index, ressources et revue.** 9216 trajectoires comparées à l’énumération
   indépendante des paires de segments (kernel CCD de feuille commun),24 contacts
   courbes,faux contact de corde et deux injections possédées. Traces historiques
   globales conservées,27 interruptions déterministes,aucune allocation de requête
   et libération du scratch. GCC13 strict,Clang22 ASan/UBSan NDEBUG/leaks, revue
   stricte et complexité≤17 des fixtures et de la composition native passent.
   Refus initiaux de conversion, imports, complexité de l’oracle et commande de
   formatage conservés puis corrigés ; fixtures finales revérifiées. Le dépassement
   préexistant `constrainedPairBounds22` reste ouvert ; pas de scan global ou RSS.
4. **Consommateurs.** `development.py` :bounds21,scale24,coordination40, avec
   Recast Dungeon/Undulating, catalogues historiques, mondes édités, C/layout,
   packages/imports, toute la suite Java FFM,Javadoc et publication locale.
   Six tests du sélecteur d’outillage passent. Dix-huit scènes avec réglages
   originaux :caps1M/4096/64MiB,1800 pas/120s,ordre,profils,repère et deux sens.
   Corps balayés et cinématique contrôlés ; `physics=not_simulated`, aucune
   qualification de GUI/physique hôte. Sortie3 volontaire des bornés réussis,
   sortie1 des huit exacts refusés pendant la reconstruction.
5. **Isolation et timing.** Un seul objet CBS change parmi384 membres ;383 payloads
   identiques à la référence acceptée4c246ff3. Archive privée du replay identique
   au build intégré ; exécutables différents en quatre octets, tous dans le
   timestamp COFF/checksum PE, tous les autres octets identiques ; mutation hors
   métadonnées refusée. [Format PE](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format).
   Navigation-engine historique :même workload,
   baseline et flags,8 rounds alternés, gardes absolus et contrôles de référence
   dans les deux sens passent. Médianes56,4699/54,1374 ms, contrôle60,6114 ;
   dispersion conservée, **aucun gain CPU déclaré**, pas de nouveau verdict pour
   les autres benchmarks. Ancienne campagne préliminaire exclue de la qualification
   finale ; le court-circuit est rétabli avant ce build et tous les replays.
   Sources, commandes, sorties et refus archivés ; CRC/SHA de chaque entrée ZIP
   vérifiés, figure native inspectée. Aucun nouveau code mort en production.

| Catalogue | Travail référence | Travail final | États final | Pic PMR octets | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False-bounded_arrival | 146691 | 145610 | 67 | 2705012 | 12 |
| catalog-12-volume-True-bounded_arrival | 154861 | 154086 | 69 | 2702984 | 12 |
| catalog-24-volume-False-bounded_arrival | 637713 | 634525 | 226 | 5100928 | 24 |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 609 | 5384492 | 0 |
| catalog-24-volume-False-mixed-bounded_arrival | 327805 | 326306 | 88 | 5588656 | 24 |
| catalog-24-volume-False-mixed-exact | 1000000 | 1000000 | 675 | 5923340 | 0 |
| catalog-24-volume-False-order-bounded_arrival | 416250 | 413861 | 106 | 5053984 | 24 |
| catalog-24-volume-False-order-exact | 1000000 | 1000000 | 610 | 5387092 | 0 |
| catalog-24-volume-False-transform-bounded_arrival | 432816 | 430538 | 113 | 4977408 | 24 |
| catalog-24-volume-False-transform-exact | 1000000 | 1000000 | 615 | 5313532 | 0 |
| catalog-24-volume-True-bounded_arrival | 507119 | 503829 | 147 | 5077264 | 24 |
| catalog-24-volume-True-exact | 1000000 | 1000000 | 540 | 5375508 | 0 |
| catalog-24-volume-True-mixed-bounded_arrival | 411708 | 410180 | 115 | 5602384 | 24 |
| catalog-24-volume-True-mixed-exact | 1000000 | 1000000 | 466 | 5798056 | 0 |
| catalog-24-volume-True-order-bounded_arrival | 590715 | 587597 | 199 | 5107336 | 24 |
| catalog-24-volume-True-order-exact | 1000000 | 1000000 | 534 | 5382060 | 0 |
| catalog-24-volume-True-transform-bounded_arrival | 591242 | 588080 | 199 | 5106184 | 24 |
| catalog-24-volume-True-transform-exact | 1000000 | 1000000 | 538 | 5380224 | 0 |

![Contrôles natifs et arrivées](work.png)

Bleu :arrivée vérifiée ; rouge :refus au quota. Échelle commune, quatre cas
illustrés sur18 ; le nombre de contrôles ne mesure pas le temps CPU.

Les essais d’[union temporelle](../cbs-window-bounds-rejected-20261011/README.md),
de [plafond de premier contact](../cbs-certified-upper-rejected-20261011/README.md)
et de [participant](../cbs-route-participant-rejected-20261011/README.md) restent
exclus de production. Prochaine action : mesurer l’ancrage de la prédiction des
bandes positives sur le minimum de séparation, avec certification réelle inchangée.
La [méthode CCBS](https://ojs.aaai.org/index.php/AAAI/article/view/17338) et le
[bypass continu](https://ojs.aaai.org/index.php/SOCS/article/view/31553) concernent
des actions/intervalles ; leur transposition doit préserver nos catalogues physiques
finis, départs quantifiés et objectif au repos. Aucun résultat publié transféré.

Ni PLAN-001 ni ARCH-001 clos ; caps, faisabilité du catalogue et occupation
terminale restent explicites. Pas de garantie universelle, RSS, autre plateforme,
physique hôte ou qualification globale.

[Mesures](measurements.json), [différences complètes](comparison.json),
[isolation](archive-isolation.json), [reçu](receipt.json), [entrées](final-inputs.json),
[fractions exactes](exact-capsules.json), [preuves](evidence.zip),
[producteurs](producers.zip), [SHA](manifest.json).
