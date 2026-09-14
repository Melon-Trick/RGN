# STREAM-001 — Contrat des projections et construction propre

Le contrat des sept variantes modifiées par `6051ec89` est maintenant couvert par
des assertions natives permanentes. Le comparateur historique n'est pas modifié.
Le découpage du provider corrige également un échec de configuration CMake propre.

## Construction et comportement

Une configuration fraîche de `6051ec89` refuse `ground_navigation_provider.cpp` :
605 lignes pour une limite de 600. L'ancien arbre de build incrémental n'avait pas
redéclenché ce contrôle dans le lot précédent. La façade et la durée de vie du
provider restent dans ce fichier ; l'algorithme et ses helpers privés sont déplacés
dans `ground_navigation_query.cpp`, enregistré dans le même module CMake.
Les blocs déplacés sont textuellement identiques (`extraction.json`). La limite
de taille, les workloads et les seuils de benchmark restent inchangés.

Le test `ground-streaming` reprend le terrain de 250 000 triangles, les paramètres
raster et de tuiles, le raffinement et l'édition locale du benchmark historique.
Il vérifie, dans les deux sens :

- l'admission d'une projection sur un bord proche, sans préférer le coin de tuile
  diagonalement plus distant pour raccourcir le trajet ;
- les statuts succès, partiel et budget dépassé pour les destinations couvertes ;
- le refus `noPath` dès qu'aucun provider ne couvre la destination, indépendamment
  du budget d'exploration, tout en conservant une frontière partielle sur demande.

Le même fichier de test est compilé contre les deux bibliothèques conservées :
les nouvelles assertions échouent contre `22556a5a` et passent contre `6051ec89`.
Les régressions antérieures de changement d'étage restent exécutées.
Il s'agit d'une validation explicite du changement de contrat, pas d'une exception
ajoutée au comparateur. Le détail des sept écarts et les captures avant/après
restent dans le [rapport du 11 septembre](../endpoint-projection-20260911/README.md).

## Vérifications du découpage

- Configuration CMake et build Release WSL ARM64 réussis ; 87 tests natifs passent,
  dont les contrats, tests d'architecture, corpus CTest et génération d'images.
- Les trois unités touchées passent clang-tidy avec les règles du dépôt.
- Les 29 captures natives restent identiques à `6051ec89` et à son archive du
  11 septembre : 2 199 314 octets, SHA-256
  `8507fbf6e361f7694a3b47bc82a5a86daec2003563bf65642f23510deb12206a`.
- Huit paires alternées avec un échauffement passent le comparateur streaming :
  médiane référence 282,061 ms, candidat 287,256 ms ; maximum candidat 289,155 ms.
  Les huit mesures candidat sont sous 320 ms et la limite relative de 10 % est
  respectée. Les mesures brutes et les empreintes sont dans `comparison.json`.

Les images des tests d'obstacles sont régénérées par CTest ; la vue 3D a été
inspectée après le rejeu.

![Maillage, obstacle et réouverture du corridor](obstacle-3d.png)

Cette série ne démontre aucun gain de vitesse ni la cause système des dépassements
du 11 septembre. Les résultats en échec restent archivés. La campagne complète
avec contrôles de référence reste à terminer avant d'annoncer une nouvelle
validation globale. Les six extras et 49 différences d'actions du corpus ainsi
que le `.btscase` absent restent hors du périmètre fermé.

## Rejouer

```sh
cmake --build build/Linux/native-performance --parallel 2
ctest --test-dir build/Linux/native-performance -E benchmark-contract --output-on-failure
```

Le test `ground-streaming` contient les nouvelles assertions. Pour comparer les
captures et les temps, utiliser `tools/test/compare_ground_streaming.py` avec les
deux bibliothèques et leurs headers correspondants, comme dans le rapport précédent.
La référence corrigée doit contenir `6051ec89` ; conserver l'ancienne référence
pour démontrer le défaut et ne pas faire passer son comportement erroné comme
une obligation d'égalité pour une correction fonctionnelle.
