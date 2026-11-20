# Objectif RGN

## Tâche courante — Qualification native des plateformes restantes

U30. La matrice couvre les consommateurs installés C++, C et JNI sous
Windows, Linux et macOS, sur x64 et ARM64. Les paquets Windows et Linux
x64 ont une preuve native. Linux ARM64 dispose d'une preuve d'exécution
sous émulation. Windows ARM64 dispose d'une preuve de compilation croisée
et d'exports. Les exécutions macOS Intel et Apple Silicon restent ouvertes.
[Matrice et preuves](docs/build.md#native-platform-matrix).

### Décisions de départ

- Réutiliser `tools/test/native_platform.py` et la même révision pour
  le SDK, le paquet C et le binding Java. Identifier le système et
  l'architecture du processus JDK, la cible du compilateur et le format
  du binaire chargé, puis conserver les résultats en documentation.
- Séparer dans la matrice les résultats de compilation croisée,
  d'émulation et d'exécution native. L'émulation peut exercer la liaison
  et les appelants de la cible. La mesure du matériel et le chargement
  par un processus natif demandent la plateforme correspondante.
- Exercer les consommateurs installés et les exports dans les mêmes
  catégories. Ajouter une image au JAR unique après la validation de
  la paire JDK et bibliothèque. Réutiliser les arbres de qualification
  par cible et le paquet commun.
  [CMake, sélection d'architecture macOS](https://cmake.org/cmake/help/latest/variable/CMAKE_OSX_ARCHITECTURES.html) ·
  [Microsoft, exécution et émulation sur ARM](https://learn.microsoft.com/en-us/windows/arm/apps-on-arm-x86-emulation) ·
  [Oracle, chargement et liaison JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#compiling-loading-and-linking-native-methods).

### Validation et prochaine action

Vérifier quels hôtes natifs ou runners existants peuvent exécuter les
bancs aux architectures requises. Les dernières tentatives macOS
documentées ont été arrêtées avant le build pour facturation ou plafond.
Utiliser un hôte disponible pour commencer par un consommateur C++,
un consommateur C, un appel du paquet JNI avec `-Xcheck:jni` et la
vérification des exports C et JNI sur chaque nouvelle paire.
