# Sonde CBS : supprimer une feuille déjà déclinée

**11 octobre 2026 — PLAN-001 / ARCH-001, référence `8b32195a`.**
La recherche locale parmi les voisins pouvait répéter la paire de segments
que la sonde primaire venait de décliner. La garde exclut uniquement cette
paire,au même délai/rayon ;les vues copiées conservent indice,horizon et hold,
les curseurs choisissent les extrémités sans changer leur géométrie immutable.
Tous les autres voisins restent dans leur ordre. Leur certification CCD et
leur charge sont conservées ;aucun crédit,cache nouveau ou lecture gratuite.

Le contrat sonde/factory et le parcours positif commun restent les mêmes.
Une garde locale dans l’implémentation existante ;aucun algorithme copié,
mode/ABI/Java ajouté. Sondes88/280 octets inchangées,aucune allocation.
Le prototype redondant de fusion des branches a été supprimé après découverte
de son [refus historique](../cbs-occupancy-20261002/README.md).

Cinq catégories vérifiées :

1. **Régression et variations.**12 régressions rouges sur l’ancien header,
   vertes avec la garde ;budget11 et absence vérifiée par énumération des
   segments. Trois échelles,deux repères,deux ordres. Comparaison bit à bit
   de4608 réponses locales avec l’implémentation historique figée :2438 requêtes
   évitent exactement un doublon,75444→73006 contrôles ;aucune réponse perdue.
   Quatre densités,requêtes fraîches et permutations sur sondes continuées.
2. **Géométrie et ressources.**36 croisements historiques/2268 bits certifiés
   face aux paires de segments,14 préfixes d’annulation,zéro allocation de
   requête et scratch libéré. Le mutant compilé supprimant aussi des voisins
   encore inconnus est refusé après ajout de36 croisements à densités asymétriques
   (2268 bits supplémentaires,échelles/repères/ordres variés). Sa survie initiale
   sur les densités égales est conservée :ces seules fixtures ne protégeaient
   pas les contacts partageant exactement un segment primaire. Le kernel CCD
   reste partagé/inchangé.
3. **Architecture et revue.**GCC13 strict,NDEBUG ;Clang22 ASan/UBSan/leaks,
   configured lint et cognitive≤17 des nouveaux contrôles/fixture et unité CBS.
   Refus initial d’imports conservé puis corrigé,sans suppression. Même factory
   centrale,propriétaires et ports ;un objet change sur384,383 identiques.
   Archive privée égale au build intégré ;exécutables égaux hors timestamp et
   checksum PE,mutation hors métadonnées refusée. constrainedPairBounds22,
   port physique parent et audit transversal restent ouverts.
4. **Consommateurs et catalogues.**development.py :bounds21,scale24,
   coordination40 avec Recast Dungeon/Undulating,mondes édités/deux sens,
   C/layout/packages/imports et Java FFM/Javadoc/publication locale.3456
   catalogues physiques face à l’oracle exhaustif :résultats,nœuds et PMR
   identiques,travail optimisé jamais augmenté.18 rapports Studio natifs complets,
   caps1M/4096/64MiB,1800 pas/120s :dix bornés216 arrivées avec mêmes états/PMR
   et champs fonctionnels hors travail/conflits/durées. Les huit exacts restent
   au million,zéro arrivée ;leurs écarts au préfixe sont conservés. Corps balayés
   et cinématique audités ;sorties3 volontaires des bornés réussis et1 des exacts.
   `physics=not_simulated` :aucune qualification GUI/physique hôte.
5. **Timing et provenance.**Navigation-engine historique,même workload,
   flags/baseline,seuils absolus et8 rounds alternés ;contrôles de référence
   dans les deux sens passants. Dispersion conservée,aucun gain CPU déclaré
   ni verdict global sur les21 benchmarks. Sources/commandes/sorties/refus
   et deux CSV3456 conservés ;CRC/SHA de toutes les entrées ZIP vérifiés.
   Figure native inspectée ;pas de RSS,autres plateformes ou garantie universelle.

| Catalogue | Travail référence | Livré | États livré | Pic PMR octets | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False-bounded_arrival | 145610 | 145547 | 67 | 2705012 | 12 |
| catalog-12-volume-True-bounded_arrival | 154086 | 154022 | 69 | 2702984 | 12 |
| catalog-24-volume-False-bounded_arrival | 634525 | 634384 | 226 | 5100928 | 24 |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 609 | 5384492 | 0 |
| catalog-24-volume-True-exact | 1000000 | 1000000 | 540 | 5375508 | 0 |
| catalog-24-volume-False-mixed-bounded_arrival | 326306 | 326221 | 88 | 5588656 | 24 |
| catalog-24-volume-False-mixed-exact | 1000000 | 1000000 | 675 | 5923340 | 0 |
| catalog-24-volume-False-order-bounded_arrival | 413861 | 413735 | 106 | 5053984 | 24 |
| catalog-24-volume-False-order-exact | 1000000 | 1000000 | 611 | 5387240 | 0 |
| catalog-24-volume-False-transform-bounded_arrival | 430538 | 430413 | 113 | 4977408 | 24 |
| catalog-24-volume-False-transform-exact | 1000000 | 1000000 | 616 | 5313680 | 0 |
| catalog-24-volume-True-bounded_arrival | 503829 | 503698 | 147 | 5077264 | 24 |
| catalog-24-volume-True-mixed-bounded_arrival | 410180 | 410113 | 115 | 5602384 | 24 |
| catalog-24-volume-True-mixed-exact | 1000000 | 1000000 | 466 | 5798056 | 0 |
| catalog-24-volume-True-order-bounded_arrival | 587597 | 587467 | 199 | 5107336 | 24 |
| catalog-24-volume-True-order-exact | 1000000 | 1000000 | 534 | 5382060 | 0 |
| catalog-24-volume-True-transform-bounded_arrival | 588080 | 587949 | 199 | 5106184 | 24 |
| catalog-24-volume-True-transform-exact | 1000000 | 1000000 | 538 | 5380224 | 0 |

![Contrôles et arrivées](work.png)

Bleu :arrivée vérifiée ;rouge :refus au quota. Échelle commune,sélection4/18 ;
ces comptes ne mesurent pas le temps CPU. Le gain est faible et ne résout pas
les huit grands exacts. [Ancrage au minimum rejeté](../cbs-center-following-rejected-20261011/README.md).
Prochaine action :vérifier la pente du temps d’entrée du contact utilisée par
la prédiction,contre un oracle analytique puis les mêmes catalogues/caps,
sans changer la certification des feuilles. Aucun ticket clos.
