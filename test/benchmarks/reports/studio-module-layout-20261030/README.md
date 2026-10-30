# Module Studio sous modules/ — ARCH-001

Le 30 octobre 2026, les463 fichiers de `tools/editor` sont regroupés dans
`modules/rgn-studio`. Le graphe Gradle possède maintenant ses trois produits
sous `modules/`. CMake racine conserve explicitement le namespace **binaire**
`tools/editor` : caches, noms des exécutables et consommateurs réutilisés.
Les anciens dossiers sources ne portent aucun wrapper concurrent.

## Cinq catégories et périmètre

| Catégorie | Qualification retenue |
| --- | --- |
| Sources/contrats |319 entrées C/C++ possédées identiques en LF. Quinze headers générés ne changent que le commentaire de provenance ; `scene_io.cpp` ne change que l'include du lecteur OBJ existant, porté par son target CMake privé. Les31 fichiers authored/fixtures et les25 fichiers sous vendor, dont24 épinglés, restent intacts. Les lanceurs PS/Bash sont identiques octet par octet. |
| SDK/build |Les deux bibliothèques SDK, six champs d'outillage/cache et toutes leurs recettes sont strictement identiques par OS avant/après qualification. Recettes Studio équivalentes après seul rebasage source et ajout de l'include privé du helper OBJ. Gradle `projects :rgn-studio:assemble` passe réellement sous Windows, Ninja sans travail restant. Aucun nouveau SDK/arbre de retry. |
| Gardes/outils |48 tests Python sur six fichiers par OS, zéro skip : bridge Gradle, identités de revue, inventaire/roles, parité Java, scopes et identités produit. Les1083 IDs/décisions restent identiques ; occurrences physiques rebasées, sans nouveau scan global. Catalogues wire et baseline numérique164 inchangés en valeurs. Les sélecteurs réels Bash/PowerShell retrouvent les2094 mêmes inputs actuels sans formatter lancé. Deux renderers retrouvent leurs imports et passent `--help`. |
| Consommateurs natifs |Huit seuls CTests Windows/sept Linux : codecs acteur/scène, sérialisation, vendor, frontières et régressions du garde, launcher headless ; entrées GUI en plus sous Windows. Le launcher headless conserve arrivée, override utilisateur, plafond explicite, refus de qualité et de données, et protection des preuves existantes. Aucune campagne de cartes/CBS/Recast/performance ajoutée. |
| Application/stockage |Trois essais du vrai `run.ps1` déplacé passent : build existant depuis la racine, SkipBuild/import depuis un autre cwd avec espaces, refus d'un build absent. Deux captures natives1600×1000 inspectées ; PNG sans changement de pixels. Preuves archivées avant retrait des sorties du lot et de ses seuls `contracts-*`, préalablement absents. SDKs et références conservés. |

## Revue d'architecture et limites

Studio reste le consommateur du SDK : scène, acteurs, orchestration, persistance,
rapports et présentation gardent leurs propriétaires. Le graphe CMake choisit les
implémentations ; Gradle orchestre les produits. Le lecteur OBJ partagé reste
dans `tools/scene`, sans copie ni exposition dans l'API SDK. Les contrats Intent,
Candidate, Certificate, Admission et ExecutionAuthority, commandes/événements,
capacités, quotas et autorités ne changent pas. Aucun mode, défaut ou ABI ajouté.

Les déplacements de source ne deviennent pas un fallback d'inventaire : seule
la racine physique courante est lue, les anciens noms de revue sont des identités
stables. Les fragments et multiensembles d'occurrences restent authentifiés ;
changement d'implémentation et ajout/retrait d'occurrences restent soumis au garde.
Le correctif du sélecteur Bash Engine est un
[commit séparé](../engine-bash-format-owner-20261030/README.md), antérieur au commit
Studio. Il n'a modifié aucune entrée Studio entre le baseline et la qualification.

Les sources/générateurs, CI, documentation, imports des outils, attributs Git et
exclusions des dépendances épinglées suivent le nouveau propriétaire. Le code
upstream et ses instructions restent inchangés. Aucun rechargement IDE, CI distante,
GUI Linux/macOS ou qualification globale des scènes n'est revendiqué.
La rétention automatique Maven et des répétitions du garde headless reste ouverte
sous ARCH-001/PUB-001 ; ce lot applique une rétention explicite à ses propres sorties.
Les dettes de contacts/provenance physiques restent indépendantes de cette organisation.

## Preuves et reprise

`evidence.tar.xz` contient les inventaires avant/après, inputs modifiés, sources
avant les16 ajustements C/C++, recettes/outils/hashes SDK, résultats Python/CTest,
essais du launcher, résultats headless et contrôles de sélection/imports. Les images
[startup.png](startup.png) et [imported-scene.png](imported-scene.png) conservent les
pixels des captures natives. `contents.json` authentifie les membres de l'archive.
`storage.json` consigne les sorties retirées après vérification et les caches conservés.

```powershell
python -B test/benchmarks/reports/studio-module-layout-20261030/verify.py --check-source
```

Par défaut, le vérificateur contrôle les preuves archivées ; `--check-source`
exige les inputs de ce lot. Il ne qualifie pas de futurs changements.
Remaining128/222,11 tickets actifs : aucun périmètre global clos par les dossiers.
