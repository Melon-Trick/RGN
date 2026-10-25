# Comparaison des routes Ground après raffinement et édition

STREAM-001 / REG-002, 25 octobre 2026, production `310a16d1` conservée.
Les six routes supplémentaires et les 45 différences de nombre d'actions sont
maintenant capturées et comparées sur les mêmes entrées Windows et Linux.
La case de **comparaison** de remaining est qualifiée dans ce corpus ; les
corrections de connectivité, les corps et l'exécution physique restent ouvertes.

## Cinq catégories de validation

1. **Corpus historique conservé.** Les six audits Linux complets du
   [correctif précédent](../ground-action-endpoints-20261025/README.md) comptent
   1 536 comparaisons avant/après édition, dans les deux sens. Le nouvel
   observateur rejoue les trois configurations contenant les écarts, soit
   768 comparaisons par OS. Les six résumés retrouvent les mêmes compteurs
   de succès, routes perdues/supplémentaires, actions et refus de support que
   les audits complets. Les 51 différences sont toutes conservées.
2. **Projection et connectivité.** Pour les six extras Dungeon, Dijkstra
   confirme le refus monolithique ; le graphe public retenu confirme des
   composants déconnectés. Quatre refus subsistent aussi aux endpoints de la
   route streamée. Après édition, les deux autres requêtes changent de
   projection et les endpoints streamés deviennent joignables dans le même
   monolithique. Cette séparation évite d'attribuer les six cas au funnel.
3. **Actions effectivement sélectionnées.** Les 45 paires de routes réussies
   gardent leurs différences de compte, de géométrie et de longueur. Les
   68 occurrences d'action par OS correspondent exactement à des liens publics
   attachés, avec leur sens ; l'identité dans la capture sélectionnée et le
   support des points passent aussi. Les catalogues de liens produits par les
   maillages diffèrent. Ces comptes ne démontrent pas une action perdue par
   l'assembleur ni une identité des routes entre deux graphes différents.
4. **Cordes XY exactes et oracle.** Les coordonnées JSON natives sont d'abord
   relues en binary32, puis converties en rationnels exacts. Sur les 96 routes
   réussies capturées par OS : **16 772 segments Linux et 16 774 Windows** sont
   entièrement couverts en XY par l'union de leurs triangles sélectionnés ;
   les 68 segments d'action sont exclus explicitement. L'oracle passe
   113 contrôles analytiques : couverture, trou connu, ordre/orientation,
   contacts/dégénérescence et décodage binary32, avec échelles/translations.
   L'union porte sur toutes les plages sélectionnées ; elle ne certifie pas
   la hauteur, un étage particulier, le corps balayé ou l'exécution hôte.
5. **Comparaison entre OS et lecture visuelle.** Les deux OS retrouvent les
   mêmes 51 différences et comptes d'actions. Deux variantes Undulating
   conservent un écart de longueur/coût de **0,0066833 m** : 79,5729294 Linux
   contre 79,5796127 Windows, avec endpoints identiques. Les deux segments
   continus supplémentaires Windows sont conservés. La parité binaire reste
   ouverte. Le graphique est généré depuis les captures natives et inspecté.

![Routes natives à une échelle XY commune](routes.png)

Bleu : monolithique ; orange : streaming ; pointillés : action explicite ;
croix : endpoint demandé. Les quatre panneaux gardent la même échelle XY,
avec origines locales indiquées. Les deux premiers n'ont pas de route
monolithique réussie à dessiner. Les tracés n'inventent pas de trajectoire physique.

## Reproduction et limites

```text
python test/benchmarks/reports/ground-route-comparison-20261025/verify.py --check-source
```

`evidence.zip` conserve les consommateurs C++, leurs transformations depuis la
fixture historique, commandes, journaux, captures, sources propriétaires et
empreintes. L'observateur omet explicitement la fixture physique ; sa concordance
avec les compteurs complets est contrôlée. Les SDK configurés sont réutilisés,
sans rebuild, nouveau seuil ou changement de production. Les anciens benchmarks,
ports et Memcheck restent ceux du correctif précédent, pas de nouveaux passages.

Le premier diagnostic utilisant les décimaux comme binary64 produisait de faux
trous ; son résultat invalide est conservé séparément. La relecture binary32
exacte corrige le consommateur. Le premier essai de graphe refuse Lazy Theta*,
hors de son contrat A*/Dijkstra ; le complément choisit Dijkstra explicitement
pour ce contrôle indépendant. Un ancien Matplotlib refusait le placement de
légende demandé ; le renderer est adapté à la version installée.

Les sources montrent des origines raster et des constructions locales de
régions/catalogues différentes. Leur contribution causale respective n'est
pas encore isolée. La prochaine action est une reproduction minimale des
différences de composant/projection, avec variations du repère raster et du
partitionnement, puis admission corporelle et exécution sur le monde autoritaire.
Les autres coutures, la physique, les neuf grands refus Ground et l'horloge
globale gardent leurs critères existants. Aucun ticket global n'est clos.

Après archivage et vérification des empreintes, 17 594 593 octets Windows
(154 fichiers) et 21 774 756 octets WSL (65 fichiers) de scratch fermé sont
retirés. Les SDK, caches et références actifs sont conservés. Les reçus et le
script borné sont dans `retirement.zip` ; ces volumes sont logiques et ne
revendiquent pas de contraction du VHD. Le renderer ponctuel reste dans ce rapport.
