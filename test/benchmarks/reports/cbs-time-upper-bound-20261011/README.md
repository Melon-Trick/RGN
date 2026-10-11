# CBS : partager la recherche exacte des horodatages

**11 octobre 2026 — PLAN-001 / ARCH-001, référence `ee448514`.**
Le curseur de contact et la localisation des feuilles cherchaient chaque
horodatage par dichotomie. Le service technique partagé estime une position,
vérifie les comparaisons exactes de ses deux voisins, puis conserve le repli
binaire si le calendrier est irrégulier. L'estimation ne certifie aucun contact.
Chaque valeur lue par le service est admise et facturée ; aucun crédit nouveau.
La comparaison reste sur l'horloge brute du curseur et sur l'horloge décalée
de l'indice. Le contrôle d'attente initial et les fins maintenues sont conservés.
Le calcul d'adresse de la feuille compacte ne relit aucune valeur géométrique.

Contrat, implémentation et composition statique distincts dans
`framework/ordering`, sans types de navigation, allocation ni état retenu.
Deux consommateurs utilisent ce contrat ; aucune branche par scène, corps,
coordonnée ou nombre d'agents. Pas de mode, API publique, ABI ou copie Java.
Le constructeur du curseur réutilise le même service que l'indice ; les deux
anciennes recherches distinctes sont remplacées. Le kernel CCD, les politiques
CBS, les charges géométriques et les sondes 88/280 octets restent identiques.

Cinq catégories vérifiées :

1. **Régressions et substitution.** 24 recherches sur des trajectoires à 1 024
   segments échouent sur l'ancien curseur, passent avec le correctif au budget 6.
   Échelles temporelles, origines 0/2^40, délais et maintien final variés ;
   indices et temps exacts conservés. 24 autres régressions au budget2 refusent
   le prototype inconditionnel, passent sur la version livrée. Le prototype
   refusé augmente3402 travaux/3456 sans changer résultats/états/PMR ;ses cinq
   replays complets et refus sont conservés hors qualification finale. Les plages
   de sept valeurs au plus gardent la dichotomie (au plus trois lectures contre
   quatre spéculatives). Le préfixe déjà exclu conserve son encadrement et son
   choix de milieu historique :119 recherches ont exactement l'ancienne charge.
   32 768 calendriers uniformes/irréguliers, avec et sans ce préfixe,
   répétitions, grandes horloges et infinis confrontés à une énumération linéaire.
   Dix cas extrêmes, cible NaN suivant les comparaisons strictes, plage virtuelle
   SIZE_MAX, callback de stratégie substitué. Sur la sonde régulière, 10 lectures
   historiques contre 4. Le mutant compilé supprimant la vérification des voisins
   est refusé. L'estimation ou le repli peuvent payer des lectures supplémentaires ;le service ne promet
   pas un nombre moindre pour chaque distribution possible.
2. **Géométrie et ressources.** 5 184 contacts non uniformes, 36 croisements
   et 2 268 bits historiques, puis 36 densités asymétriques et 2 268 autres bits
   comparés à l'énumération des segments. Les 12 anciennes régressions de feuille
   déclinée restent vertes. Trois préfixes d'interruption du lookup, exception du
   lecteur propagée, 14 interruptions des sondes sans allocation et scratch libéré.
3. **Architecture et revue.** Kernel lié sans navigation, GCC13 Release aux flags
   historiques et Clang22 NDEBUG ASan/UBSan/leaks. Revue configurée et complexité
   cognitive ≤17 du nouveau périmètre et de l'unité CBS. Diagnostics stricts
   des fixtures corrigés sans suppression, refus conservé. Un objet changé sur384,
   383 identiques ; archive privée exactement égale à l'intégration. Exécutables
   égaux hors deux champs PE, mutation hors métadonnées refusée. Le commentaire
   initial compilé est conservé avec son SHA. La branche singleton devenue
   inatteignable est supprimée ;son retrait conserve le payload binaire exact.
4. **Consommateurs et variantes.** development.py : kernel1, bounds21, scale24,
   coordination40 ; Recast Dungeon/Undulating, mondes édités, deux sens,
   C/layout/packages/imports et Java FFM/Javadoc/publication locale. 3 456
   catalogues physiques confrontés à l'oracle exhaustif, résultats/états/PMR
   identiques. Les comptes de travail restent identiques sur tous les modèles. 18 rapports Studio complets aux caps initiaux
   1M/4096/64MiB, 1800 pas/120s : dix bornés, 216 arrivées, états/PMR et champs
   fonctionnels identiques hors travail/conflits/durées. Les huit exacts restent
   au million, zéro arrivée ; différences de préfixe conservées. Corps balayés
   et cinématique audités. Sortie3 volontaire des succès et1 des refus ;
   `physics=not_simulated`, aucune validation GUI ou physique hôte.
5. **Timing et provenance.** Navigation-engine historique, workload, flags et
   seuils originaux ; huit rounds alternés avec contrôles de référence dans les
   deux sens passants. Dispersion et mesures conservées, aucun gain CPU déclaré
   ni qualification globale des21 benchmarks. Sources, commandes, sorties,
   refus et deux CSV conservés avec ZIP/SHA/CRC vérifiés ; figure inspectée.

| Catalogue | Travail référence | Livré | États livré | Pic PMR octets | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False-bounded_arrival | 145547 | 138962 | 67 | 2705012 | 12 |
| catalog-12-volume-True-bounded_arrival | 154022 | 148004 | 69 | 2702984 | 12 |
| catalog-24-volume-False-bounded_arrival | 634384 | 608826 | 226 | 5100928 | 24 |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 635 | 5406468 | 0 |
| catalog-24-volume-True-exact | 1000000 | 1000000 | 562 | 5391668 | 0 |
| catalog-24-volume-False-mixed-bounded_arrival | 326221 | 317650 | 88 | 5588656 | 24 |
| catalog-24-volume-False-mixed-exact | 1000000 | 1000000 | 695 | 5942500 | 0 |
| catalog-24-volume-False-order-bounded_arrival | 413735 | 398487 | 106 | 5053984 | 24 |
| catalog-24-volume-False-order-exact | 1000000 | 1000000 | 633 | 5405660 | 0 |
| catalog-24-volume-False-transform-bounded_arrival | 430413 | 412305 | 113 | 4977408 | 24 |
| catalog-24-volume-False-transform-exact | 1000000 | 1000000 | 638 | 5330880 | 0 |
| catalog-24-volume-True-bounded_arrival | 503698 | 486671 | 147 | 5077264 | 24 |
| catalog-24-volume-True-mixed-bounded_arrival | 410113 | 401206 | 115 | 5602384 | 24 |
| catalog-24-volume-True-mixed-exact | 1000000 | 1000000 | 470 | 5801420 | 0 |
| catalog-24-volume-True-order-bounded_arrival | 587467 | 564426 | 199 | 5107336 | 24 |
| catalog-24-volume-True-order-exact | 1000000 | 1000000 | 553 | 5395372 | 0 |
| catalog-24-volume-True-transform-bounded_arrival | 587949 | 564892 | 199 | 5106184 | 24 |
| catalog-24-volume-True-transform-exact | 1000000 | 1000000 | 563 | 5399844 | 0 |

![Travail et arrivées](work.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Même échelle, sélection4/18,
comptes de travail sans gain CPU établi. Les calendriers doivent être ordonnés
sans éléments NaN ; callbacks synchrones et mémoire empruntée. Aucun progrès
universel, RSS, autre plateforme ou audit global qualifié. Port physique parent,
observateurs/projections privés et constrainedPairBounds22 restent ouverts.
Prochaine action : vérifier la pente du temps d'entrée employée par la prédiction,
contre un oracle analytique puis les mêmes catalogues/caps. Les huit grands
exacts restent ouverts ; aucun ticket clos.
