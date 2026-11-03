# Validation pendant la conception de la refonte

Le moteur et les bindings anciens sont retirés. Le premier contrat de build C++
est disponible, sans navigation : `./gradlew :rgn-kernel:check` (Windows :
`gradlew.bat`). Ne pas exécuter les anciens scopes ou des binaires restés dans
un cache. Les arbres locaux et références Git ne sont pas effacés.
Le kernel compile sa géométrie et sa recherche partagée. Pour un lot recherche,
sélectionner seulement les cinq catégories A* et le contrat de package :
`./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.][ks]"` (Windows : wrapper `.bat`).
`^rgn[.]search-` sélectionne seulement les cinq catégories de recherche.
Le filtre est transmis à CTest avec refus d'une sélection vide. Éviter `|` dans
un argument au wrapper batch Windows sans échappement propre au shell.
Les graphes de contrat ne qualifient pas encore Ground/Volume ni les mouvements.
Voir [la portée](../../docs/kernel.md).

Backend Ground privé : `^rgn[.]backend-` sélectionne ses cinq catégories.
Pour le lot qui extrait la ressource mémoire partagée, utiliser
`./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.][bks]"` : backend,
régressions A* et package seulement (onze tests). Ces catégories ne qualifient
pas encore un builder public Ground ou une trajectoire physique.
Sous Linux/GCC ou Clang, la cible explicite `rgn.backend-sanitized` est exclue
du build par défaut. La construire dans l'arbre kernel existant avec CMake,
puis exécuter ses catégories `generation ownership aborts isolation contracts`
avec ASan/UBSan ; elle n'est pas enregistrée comme CTest avant compilation.
Conserver les erreurs initiales et les résultats finaux, sans nouveau SDK/tree.

Vérification ciblée de cette suppression, sans build, réseau ni rapport implicite :

```text
python tools/test/development.py --scope foundation --plan
python tools/test/development.py --scope foundation
```

Cinq catégories : retrait de l’ancien runtime, points d’entrée approuvés, identité des
matériaux conservés, liens des documents actifs et traçabilité des propositions.
La porte initiale de retrait est adaptée à l’organisation approuvée ; l’alias
`refoundation` est conservé pour rejouer les anciennes commandes documentaires.
Le manifeste de conservation sera remplacé explicitement lorsque des matériaux
seront portés, sans affaiblir leur protection contre les changements accidentels.
Le nettoyage Markdown explicitement demandé a son propre inventaire et instantané
`markdown-cleanup.json` ; le manifeste de retrait initial reste inchangé.

Contrats déjà existants du bootstrap FlameGraph, sous Linux/WSL uniquement :

```text
python3 tools/test/development.py --scope profiling-bootstrap --python-test test_analysis_bootstrap.py
```

Ces tests utilisent des outils factices, sans téléchargement ni installation.
Ils ne qualifient ni le fonctionnement de `perf` sur l’hôte, ni les performances
d’un nouveau moteur. Un skip Windows n’est pas une validation Linux.

Les futurs scopes seront ajoutés pour les composants effectivement implémentés.
Pas de sélection `auto`/`full`, pas de campagne des autres composants par défaut.

Studio : `./gradlew :rgn-studio:check` sélectionne ses trois contrats sans
affichage (réglages, aide, vendors). Son kernel producteur est une dépendance de
build, sans relancer les tests kernel. Les essais graphiques sont optés : voir
[la commande et ses limites](../../docs/studio.md#lancer-et-vérifier).
