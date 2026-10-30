# Engine RGN

Ce module possède le SDK C++, le transport C et leurs tests. L'API Java et
Studio sont des consommateurs distincts ; aucune dépendance Gradle/JVM n'est
nécessaire pour installer le SDK avec CMake.

- `include/rgn` : contrats publics ; `internal/rgn` : contrats privés partagés.
- `src` : implémentations dans leurs fonctionnalités propriétaires.
- `cmake/modules.cmake` : graphe de compilation et frontières de packages.
- `tests`, `benchmarks`, `tools` : régressions, mesures et simulateur optionnel.

Configurer depuis la **racine du dépôt**, puis réutiliser l'arbre choisi :

```sh
cmake -S . -B <arbre> <options>
cmake --build <arbre> --target rgn_native rgn_c --parallel 2
cmake --install <arbre>/native --prefix <destination>
```

Le sous-arbre binaire `native/` est conservé pour les bibliothèques, probes et
consommateurs existants. Il ne contient pas une seconde copie des sources.
Le [guide Gradle](../../docs/gradle_build.md) décrit l'autre entrée de build ;
le [parcours SDK](../../docs/sdk_development.md), la
[carte des services](../../docs/frameworks.md) et les
[scopes ciblés](../../tools/test/DEVELOPMENT.md) décrivent les propriétaires à étendre.
Les réglages publics restent issus de [config](../../config/navigation.schema.json).
