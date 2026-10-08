# CBS : composition extérieure disjointe sûre, encore dominée

PLAN-001 / ARCH-001, 8 octobre 2026, produit `00bac230`.

**Les certificats extérieurs renforcent la projection, mais elle reste sous la
borne livrée dans les quatre grands cas.** Le gain utile reste nul ; le scan
ajoute 201 contrôles par tentative. Ce prototype reste privé.

## Cinq catégories de validation

1. **Composition certifiée et anciens lots.** Deux configurations, quatre builds
   chacune : Clang22/GCC13 Linux, GCC13 Windows, ASan/UBSan, NDEBUG. Par build,
   86 016 compositions sont bornées par un optimum énuméré indépendamment :
   2 048 graphes sur sept acteurs, partitions groupe/extérieur/liaisons croisées,
   14 permutations et trois échelles. Ce modèle de contraintes de couverture
   valide l’agrégation, pas toutes les géométries physiques. Vingt-et-une
   frontières : certificats absents/NoPath/normalisés/hors lattice/infinis/faibles,
   gain positif extérieur, résultats incomplets/couverture étrangère/doublons,
   sous-flux de retrait, cinq interruptions, PMR et host. Les deux séries18 432
   de projections, route63 et anciens768 graphes/288 optima/393216 identités
   restent passantes. Six configurations privées et trois factories passent.
2. **Architecture et exclusion.** Le calcul de borne est injecté via un contrat
   distinct du solve et de la sélection. Implémentations unaires/extérieures
   séparées, lecture readonly et appartenance séparées, composition centrale.
   Le parcours commun et son accumulateur d’objectif sont réutilisés ; aucun
   matching copié. Les trois participants sont exclus de tout certificat
   extérieur, les autres paires choisies restent disjointes. Certificat absent
   ou incompatible : seule la borne unaire connue est utilisée, aucune preuve
   de paire/cardinalité/NoPath inventée. Le mutant qui affaiblit l’exclusion
   compile puis échoue exactement sur le double comptage ; le code correct
   passe. C’est un mutant privé, pas un défaut ancien du produit. Strict des
   deux fixtures/headers ≤17 et unité native propre, sans suppression nouvelle.
   Refus initiaux de fixture limitée à un mode et de complexité21 conservés,
   puis garde fondée sur la capacité déclarée et génération partagée réparées.
3. **Dix-huit replays physiques.** Six contrôles, six projections relatives,
   six compositions extérieures : deux12 et quatre24, aller/retour, ordre,
   repère. Les contrôles reproduisent les champs historiques hors temps ;
   l’extraction de la borne unaire reproduit les six métriques du lot relatif.
   Tous respectent sécurité et caps originaux1 000 000/4 096/64MiB. Les deux12
   arrivent sans groupe. Les quatre24 calculent leur borne mais restent au
   million : aucun progrès d’arrivée revendiqué.
4. **Coût et domination conservés.** Même optimum conjoint et sept admissions
   privées sur chacun des24. La composition ajoute201 contrôles, sans crédit
   ni compteur remis à zéro. La borne devient117,66667280346155 à l’aller et
   118,76667286083102 au retour/ordre/repère, contre117,73333947360516,
   119,00000620633364 et119,13333954662085 dans le cas transformé. Écarts
   résiduels0,06666667014360428/0,23333334550261497/0,36666668578982353
   secondes d’objectif ; ce ne sont pas des temps CPU.
   Aucun optimum de l’agrégation extérieure générale n’est revendiqué : c’est
   un packing first-positive, pas une preuve d’impossibilité de tout progrès.
5. **Provenance et visualisation.** Les34 fichiers finaux correspondent aux
   copies de build, y compris la fixture. Référence Linux2c63cb3 vérifiée,
   headers main après les privés, ledgers working/Git séparés et CRC/SHA de
   l’archive vérifiés sur Windows/Linux et objets Git. Delta final de sources
   contre le rapport relatif retenu ; les producteurs initiaux et leurs refus
   sont distincts des sources finales faisant autorité. Figure du framework,
   axes communs, inspectée. Port de rapport16 copies scalaires sur pile, aucun
   record perdu ; mémoire totale/verrous externes/CPU/global non qualifiés.

| Cas | Tentative relative | Avec extérieurs | Surcoût | Admissions totales | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | 1 397 | 1 397 | 0 | 817 | 12 |
| 12 retour | 1 397 | 1 397 | 0 | 53 | 12 |
| 24 aller | 71 721 | 71 922 | 201 | 369 | 0 |
| 24 retour | 105 208 | 105 409 | 201 | 197 | 0 |
| 24 ordre | 103 855 | 104 056 | 201 | 207 | 0 |
| 24 repère | 102 908 | 103 109 | 201 | 227 | 0 |

![Composition disjointe payée](outside-group-comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Les barres sont les comptes
totaux natifs, pas une comparaison temporelle. Le tableau isole les tentatives.

## Décision et suite

Ne pas activer cette composition. Quantifier les certificats payés des trois
paires du groupe choisi et comparer leur borne commune à l’optimum conjoint,
sous le même snapshot et la même preuve. Distinguer un groupe peu informatif,
une absence de certificat et la perte due à la composition extérieure ; aucun
coût manquant ne devient gratuitement un conflit ou une dépendance. Ne changer
la sélection ou l’agrégation qu’après cette mesure, derrière leurs contrats.
Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf)
distinguent collisions courantes et dépendances d’alternatives ; aucune de
leurs mesures de vitesse n’est transférée à RGN.

Capacité relative : masques canoniques, horizon fini, objectif d’arrivée préparée
et admission temporelle du même snapshot. Différences parentes/identités
éliminées explicitement non supportées. Les quatre autres grands cas, Recast,
Java, GUI et timings contrôlés ne sont pas rejoués. Node88/104, entrées64/56 et
ABI1.122 produit inchangés ; exact large conserve huit refus historiques et le
borné ses arrivées datées. Aucun ticket clos, aucune qualification globale.
[Lot relatif](../cbs-relative-projected-group-20261008/README.md).

Sources finales, delta, producteurs, scènes et refus dans evidence.zip ;
binaires privés sous build avec SHA. Aucun seuil ni ancien test supprimé.
