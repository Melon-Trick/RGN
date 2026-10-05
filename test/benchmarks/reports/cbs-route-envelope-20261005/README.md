# CBS : couverture complète des enveloppes de routes

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `fbe38016`.
`CbsRoutePairEnvelopeMinimum` parcourt toutes les paires des masques admis,
dans leur ordre canonique, sans coupure scalaire ou lecture de cache. Il compose
`CbsFixedPairObjectiveFloor`, qui réduit les corners dans l'objectif complet
injecté. Une paire inconnue sans enveloppe invalide la publication du minimum ;
seuls noPath exact ou corners certifiés hors fenêtre prouvent un domaine vide.
Le résultat ne représente ni un gain additif ni une solution réalisable.

## Cinq catégories validées

1. **Couverture et objectif indépendant** : **38 160 cas**, **163 860 départs
   faisables**, **64 800 paires**, **62 532 corners** ; fenêtres 2/4, les sept
   masques non vides de routes 0/2/63, tous minima des singletons, ambiguïtés
   à tick zéro selon le contrat existant, trous et indisponibilités unaires,
   bandes asymétriques/contacts supplémentaires/exclusion totale, exposants
   0/500/1000 et deux placements d'acteurs. L'énumération indépendante de routes
   et départs vérifie la borne contre un repli canonique à **64 termes**, avec
   coûts hétérogènes. Clang 22.1.8 Linux x86_64 et GCC 13.1.0 Windows x86_64,
   O2 strict sans fast-math, reproduisent exactement les mêmes comptes.
2. **Complétude et substitutions** : régression première enveloppe partielle
   1 / rayon 1000, seconde enveloppe 2 / rayon zéro. Le minimum complet vaut 2 ;
   un mutant coupant après la première paire échoue, version complète verte.
   Neuf variations de paire inconnue à chaque position et scalaire absent,
   partiel ou exact sans enveloppe : aucune borne publiée, parcours complet.
   Les scalaires seuls ne fabriquent jamais des options ou une composante.
   Masques uint64 complets : **4 096 paires** vides exactes, aucun appel d'objectif.
3. **Refus, ownership et stockage** : **1 888 préfixes** budget/cancel, tous les
   préfixes payés sur **149 cas échantillonnés** ; aucun résultat publié sur
   interruption. Le refus d'allocation de l'oracle est propagé. Toute la campagne
   finie et ses préfixes passent aussi avec `new`/`new[]` C++ ordinaires interdits.
   Ce garde ne prétend pas instrumenter tous les allocateurs ; les services
   possèdent seulement leurs résultats copiés et empruntent les ports synchrones.
   Aucun tableau de corners, géométrie, snapshot ou callback retenu.
4. **Anciens contrats et preuves conservées** : `development.py cbs-bounds`
   **11/11**, anciens tests et timeouts conservés. Les **1 054 entrées natives
   suivies** correspondent à main dans le laboratoire ; les cinq entrées du lot
   ont aussi leurs SHA individuels. Bibliothèque et **26 exécutables** comparés
   avant/après sont identiques, dont cinq anciens consommateurs, 20 benchmarks
   et runner Studio. La bibliothèque est exactement celle du lot fixe déjà
   qualifié. Recast18, coordination35, Java/publication, quatre Studio et
   comparatifs contrôlés gardent leurs [preuves datées](../cbs-fixed-route-envelope-20261005/README.md).
   Aucun nouveau rejeu large ni mesure CPU après cet ajout privé non raccordé.
5. **Architecture et conventions** : contrats distincts pour preuve, oracle,
   objectif complet et stratégie ; interprétation/réduction des corners **8**,
   traversée **11** (premier essai **15**). Fixture **16 maximum**, exécution
   **20 → 12** après extraction de l'admission. Deux unités strictes passent :
   standalone O2 et consommateur natif réel O3. L'ancien test
   `constrainedPairBounds` reste **22**, inchangé ; ce lot ne certifie pas
   l'architecture globale. Imports Java, IDE VCS, identité et diff propre passent.
   Le premier refus lint (imports directs du driver, catch vide du test) et son
   inventaire sont conservés ; aucune suppression de diagnostic pour passer.

## Limites et prochaine action

Le service toutes routes est qualifié dans ce périmètre, **pas encore raccordé
au moteur CBS**, qui garde ses coûts scalaires et slots de 64 octets. Il nécessite
un même snapshot/fenêtre, une admission payée par l'oracle et un objectif complet
monotone de coûts non négatifs finis dans l'ordre natif. Les corners peuvent
relaxer des trous unaires et d'autres contraintes ; ils ne constituent pas des
solutions globales faisables. Le nombre de paires peut atteindre 64 × 64 :
son admission et son coût dans le moteur restent à qualifier avant intégration.

Composer ces enveloppes dans une borne canonique du nœud complet sous les budgets
inchangés, puis rejouer les **six dépassements flottants** du matching et les
gardes Studio avant variantes/CPU. Ces défauts sont conservés du lot fixe,
sans nouveau rejeu ni correction ici. Ne pas sommer des bornes globales,
recopier la géométrie, muter une clé admise ou ajouter une tolérance de coupe.
Huit refus à 24, streaming en échec/inconclusif, Ground/modèles mixtes, mémoire,
GPU et autres plateformes restent ouverts ; aucune progression universelle,
nouvelle arrivée, amélioration CPU ou qualification globale annoncée.

![Couverture native du contrat fini](coverage.png)
Gris Clang22/Linux, vert GCC13/Windows ; axes communs par groupe,
comptes identiques. Les préfixes concernent les 149 cas échantillonnés.
[Résumé](summary.json), [gardes](guards.json), [manifest](manifest.json),
[sources, commandes, refus et reçus](evidence.zip).
Archive : 226,315 octets, SHA-256 `2531992616c5fa22aacd7d307a7fcbed503e92ab6ffcd73c5d2e78a23e145487`.
Les producteurs archivés utilisent les chemins et l'état du laboratoire
retenu ; restaurer les entrées avant reproduction.
