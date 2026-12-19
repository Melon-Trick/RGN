# Retrait de l’ancien produit — 3 novembre 2026

Décision utilisateur : repartir de zéro, supprimer l’ancien moteur maintenant,
garder Studio/FlameGraph et définir ensemble architecture, support et bindings.
L'[ancien cahier des charges](https://github.com/Melon-Trick/RGN/blob/add744c82935bff27a5f5852b4f323439969cd96/cahier_des_charges.md) ne sélectionne pas une
nouvelle architecture et ne revendique aucune navigation implémentée.

`retirement.json` décrit la référence Git, les six déplacements de matériaux,
les volumes nominaux retirés et les huit groupes conservés. Les tailles sont
celles des blobs Git retirés, sans les déplacements : elles ne mesurent pas
la place de `.git`, les caches ou les blocs réellement libérés sur le disque.
L’historique n’est ni réécrit ni purgé ; aucun build/worktree de référence n’est
supprimé. Le petit scratch abandonné d’admission mono-agent est retiré.

Sur les 3 063 fichiers suivis des trois anciens modules produits, 2 588 fichiers
Engine/Java sont retirés, hors notices et CSV repris : **84,49 %**. Ce rapport
mesure des fichiers, pas des fonctionnalités ou un pourcentage de maturité.

Sources Engine, ABI, bindings Java, ancien laboratoire/benchmarks exécutables,
schéma/config générée, build Gradle/CMake et anciennes CI sont retirés ensemble.
Les gardes et runners propres à ces produits sont également retirés.
Les sources Studio sont déplacées, sans nouveaux lanceurs ni build actif.

Trois rapports historiques gardent des contre-exemples Ground et une investigation
CPU/mémoire. Les autres plans, rapports et renderers propres aux variantes
retirées sont consultables dans Git à `0558433dc`, sans archive supplémentaire.
Les liens/commandes de ces rapports historiques peuvent viser des éléments
supprimés : ils décrivent leur ancien état, pas une recette pour le nouveau moteur.

Vérifications locales : comparaison des matériaux déplacés aux blobs de référence
avec normalisation des fins de ligne textuelles ; identités des fixtures et de
Foxglove ; conservation exacte de l’édition locale utilisateur du steering.
Cette édition reste hors commit. Aucune compilation de navigation n’est pertinente
après la suppression explicitement acceptée du produit.

Rejeu structurel :

```text
python tools/test/development.py --scope refoundation
```

Les cinq catégories de contrôle ne constituent ni un test d’algorithme ni une
validation des performances du futur produit. Résultats d’exécution ciblés dans
`validation.txt` ; aucune exécution de CI distante déduite d’un passage local.

Le nettoyage Markdown ultérieur demandé par l’utilisateur est décrit dans
`markdown-cleanup.json` : liste exacte des documents retirés, référence Git et
nouvel instantané des matériaux. Les règles utiles sont regroupées dans
`AGENTS.md`, le suivi dans `remaining.md`, la provenance des fixtures dans leur
README et les recettes de visualisation dans le guide de profilage. Les sources,
données, licences et documents Foxglove sont conservés ; le manifeste initial
ci-dessus n’est pas réécrit.
