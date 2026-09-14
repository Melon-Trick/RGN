# Traversée d'arête capturée — 14 septembre 2026

Le septième segment d'une boucle d'agent s'arrêtait au pas 1870 sur un terrain
plat : les deux positions étaient contenues dans le corridor, mais le segment
était refusé. La même arête était évaluée depuis deux origines opposées ; les
déterminants arrondis produisaient deux fractions de traversée légèrement différentes.

`clipSurfaceEdge` choisit une origine commune et rétablit le signe orienté.
La comparaison des intervalles reste stricte : aucun epsilon, agrandissement des
surfaces ou saut au-dessus d'un trou. Le calcul est partagé par la couverture et
le découpage des bords de l'union.

- Régression native issue des quatre triangles et des coordonnées réellement
  capturés. Les endpoints et le snapshot sont valides avant le correctif ; seule
  la traversée échoue. Les deux sens et les deux ordres de triangles passent après.
- Anciennes assertions de trous sub-échantillon, étages distincts et unions conservées.
- 90/90 contrats Linux, corpus Recast et modifications dans les deux sens compris.
- 21 benchmarks conservés du build Linux correspondant à `025a9538`, statiquement
  liés au moteur, comparés au candidat par `regression.core.parse_metrics` et
  `compare_metrics` avec les règles inchangées du profil `native-all` : 168 métriques
  non temporelles identiques ou conformes aux règles de ressources. Catalogue CTest
  conservé ; binaires et configurations identifiés par empreintes.
- Lint strict du correctif et du contrat natif : aucun diagnostic.

La campagne temporelle complète n'est pas relancée (REG-002). Cette comparaison
fonctionnelle ne constitue pas une approbation de performance. Les autres refus
de l'audit strict STREAM-001 restent ouverts ; leur ancien total n'est pas recalculé ici.

`validation.tar.gz` conserve le vrai rouge/vert, les logs Linux et la comparaison
des métriques. Les premiers diagnostics exploratoires de l'éditeur y sont distingués.
