# CBS : propositions locales de contact certifiées

PLAN-001 / ARCH-001, **11 octobre 2026**, parent `817b3a77`, ABI1.124.
Les dix catalogues bornés arrivent avec moins de contrôles facturés ; leurs
rapports complets restent identiques hors travail/conflits et durées.
**Les huit grands exacts atteignent encore le million, sans arrivée.**
Ce lot ne clôture ni PLAN-001 ni ARCH-001.

## Cinq catégories

1. **Architecture et substitution.** Contrat de propositions synchrones,
   deux stratégies dans leur souspackage Planning et calcul de corde partagé.
   La politique appartient au service de paire ; son repli premier-contact
   est emprunté. Deux injections possédées non copiables testent acceptation
   et refus. La composition native choisit les demi-routes ; les anciens appels
   de l’index conservent la corde globale. Conversion du temps par le service
   existant de l’index, certification des vrais segments et repli complet
   communs. Ancienne formule de corde dupliquée retirée. Aucun mode/ABI/Java
   nouveau ; les consommateurs Engine/C/Java/Studio partagent le solver natif.
2. **Géométrie.** 9 216 modèles face à l’énumération indépendante des segments,
   trois échelles, deux repères, horloges, délais/quanta et occupations finales.
   Les 24 variantes courbes déclinent la corde globale et réussissent la
   proposition locale certifiée. Un faux contact de corde doit rester clair.
   Deux mutants compilés puis refusés : proposition utilisée comme certificat
   et repli complet perdu. Le défaut global conserve exactement 9 216 traces
   face au header immuable du parent : présence, bits du temps, charges/replis.
   Limite conservée : les 9 216 modèles synthétiques déclinent aussi les
   raffinements ; travail186072→225144 (+21 %), aucune préférence universelle.
3. **Contrôle, mémoire et revue.** 27 préfixes interrompus, reprise déterministe,
   aucune allocation de requête et scratch des indices libéré. GCC13 strict,
   Clang22 ASan/UBSan/NDEBUG/leak detection, revue configurée et complexité≤17
   passent dans les unités de fixture/composition et nouveaux helpers.
   Quatre diagnostics initiaux du test de propriété sont retenus puis corrigés,
   sans assouplir les règles. `constrainedPairBounds` préexistant à22 reste
   sous ARCH-001 ; aucun scan global ni mesure de mémoire processus.
4. **Consommateurs et trajectoires.** `development.py` : bounds20, scale23,
   coordination39, avec Recast Dungeon/Undulating et catalogues2/4/8/16,
   gardes de packages, C/layout/imports, toute la suite Java FFM, Javadoc et
   publication locale. Six contrôles du sélecteur d’outillage. Premier refus
   Gradle sur accès au verrou du cache retenu, relance verte. Dix-huit scènes
   ouvrables Studio, réglages consommés inchangés, caps1M/4096/64MiB,
   1800 pas/120 s, ordre/profils/repère et deux sens. 216 arrivées bornées.
   Audit des corps balayés et de la cinématique des traces ; le runner indique
   `physics=not_simulated`, aucune qualification de physique hôte ou de GUI.
   Sa sortie3 est volontaire pour les bornés `succeeded` ; les huit exacts
   sortent1 après le refus du catalogue pendant la reconstruction.
5. **Performance et isolation.** Seul l’objet CBS change sur384 membres,
   383 payloads identiques. Benchmark navigation-engine historique inchangé,
   référence acceptée `fbf12659`, mêmes flags/baseline ; contrat absolu et
   comparatif contrôlé huit rounds passent, contrôles de référence dans les
   deux sens. Aucun gain CPU déclaré, aucun nouveau verdict pour les autres
   benchmarks. Les changements de conversion temporelle puis de formatage
   ont changé l’objet : campagnes préliminaires non transférées, dernier
   binaire reconstruit/rejoué. Sources, commandes, refus et sorties archivés,
   toutes les entrées ZIP vérifiées CRC/SHA. Figure native inspectée.

| Catalogue | Travail référence | Travail final | États final | Pic PMR octets | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 607 | 5383348 | 0 |
| catalog-24-volume-False-mixed-exact | 1000000 | 1000000 | 673 | 5922196 | 0 |
| catalog-24-volume-False-order-exact | 1000000 | 1000000 | 608 | 5385948 | 0 |
| catalog-24-volume-False-transform-exact | 1000000 | 1000000 | 613 | 5312388 | 0 |
| catalog-24-volume-True-exact | 1000000 | 1000000 | 538 | 5373244 | 0 |
| catalog-24-volume-True-mixed-exact | 1000000 | 1000000 | 465 | 5797916 | 0 |
| catalog-24-volume-True-order-exact | 1000000 | 1000000 | 531 | 5378604 | 0 |
| catalog-24-volume-True-transform-exact | 1000000 | 1000000 | 533 | 5376700 | 0 |
| catalog-12-volume-False-bounded_arrival | 210116 | 146691 | 67 | 2705012 | 12 |
| catalog-12-volume-True-bounded_arrival | 183449 | 154861 | 69 | 2702984 | 12 |
| catalog-24-volume-False-bounded_arrival | 674233 | 637713 | 226 | 5100928 | 24 |
| catalog-24-volume-False-mixed-bounded_arrival | 335577 | 327805 | 88 | 5588656 | 24 |
| catalog-24-volume-False-order-bounded_arrival | 459618 | 416250 | 106 | 5053984 | 24 |
| catalog-24-volume-False-transform-bounded_arrival | 468441 | 432816 | 113 | 4977408 | 24 |
| catalog-24-volume-True-bounded_arrival | 540969 | 507119 | 147 | 5077264 | 24 |
| catalog-24-volume-True-mixed-bounded_arrival | 423034 | 411708 | 115 | 5602384 | 24 |
| catalog-24-volume-True-order-bounded_arrival | 615297 | 590715 | 199 | 5107336 | 24 |
| catalog-24-volume-True-transform-bounded_arrival | 614357 | 591242 | 199 | 5106184 | 24 |

![Travail natif et arrivées](work.png)

Bleu : arrivée vérifiée ; rouge : quota atteint. Échelle commune, sans verdict
temporel tiré du nombre de contrôles. Les scènes et rapports complets sont
dans les preuves ; aucune exception de scène/coordonnées/ordre dans le code.

La [marge discrète du graphe payé](../cbs-discrete-cost-snapshot-20261010/README.md)
reste8,333 ms dans son seul modèle relâché. La rétention récente
[refusée](../cbs-recent-contact-20261010/README.md) reste hors production.
Prochaine action : mesurer un rejet spatial conservateur limité au temps commun
des trajectoires, en réutilisant l’index sans augmenter son payload. La
[distinction géométrie/annotations de PSIPP-CTC](https://omron-sinicx.github.io/PSIPP-CTC/)
reste une référence, sans transfert de solver, de garantie ou de gain publié.
Faisabilité du catalogue fini, caps et occupation terminale restent explicites ;
pas de garantie de progrès universel, de RSS, de jeu hôte ou d’autres plateformes.

[Mesures](measurements.json), [différences complètes](comparison.json),
[isolation](archive-isolation.json), [reçu](receipt.json), [entrées](final-inputs.json),
[preuves et refus](evidence.zip), [producteurs](producers.zip), [SHA](manifest.json).
Les producteurs privés dépendent des arbres Windows et références datées ;
ils complètent les scopes du runner de développement.
