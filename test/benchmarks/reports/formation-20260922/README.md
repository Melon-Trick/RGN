# Affectation des formations — 22 septembre 2026

Implémentation `de40d67e`, base Git `1c13cb5a`, Windows ARM64 Release, LLVM MinGW 22. Les sources candidates
et les fixtures sont identifiées par SHA-256 dans `evidence.zip`.
[Contrat C++/C/Java](../../../../docs/formations.md).

## Résultats

- **171/171** contrats natifs fonctionnels, y compris éditeur, corpus et services
  antérieurs. **21/21** benchmarks historiques exécutés séparément, plafonds
  inchangés. Aucun gain de performance du nouveau solveur n'est revendiqué.
- **210** comparaisons contre une énumération exhaustive indépendante des
  appariements rectangulaires : coûts, paires interdites, capacités corporelles
  différentes et pénalité de réaffectation.
- **255** dispositions : cinq motifs générés, 1 à 17 agents, trois largeurs,
  repère orienté verticalement et origine éloignée. Capacités, séparation et
  largeur vérifiées. Chevron/colonne/chevron restaure les mêmes cibles et
  conserve les propriétaires lorsque la pénalité configurée le permet.
- Délais invalides, annulation préalable, délai expiré, quotas, cibles qui se
  chevauchent, largeur insuffisante, copie des coûts et cycle à exécution unique
  vérifiés. L'annulation native pendant calcul est rejouée via le contrat CBS,
  qui partage maintenant le même cycle de requête.
- **8/8** contrats formation/CBS dans le profil minimal sans Ground ni avoidance.
  Java complet et minimal passent, ainsi que Spotless, compilation stricte et
  Javadoc avec `-Werror`. ABI **1.74**, **443 fonctions**, **38 configurations**.
- Six unités C++ contrôlées avec clang-tidy : aucun diagnostic appartenant au
  projet après corrections. Schéma, 73 entrées de baseline numérique et mappings
  IDE vérifiés. Les avertissements historiques hors lot restent dans LINT-002.

## Terrain externe et oracle

Les graphes des triangles Recast `dungeon.obj` et `undulating.obj` utilisent
l'adjacence partagée avec les tests LPA*/CBS. Six agents et huit emplacements,
avant/après suppression de portails, dans les deux sens. Les coûts de la matrice
proviennent des flow fields natifs, puis les routes affectées sont vérifiées.
Chaque cas est comparé à l'énumération exhaustive des permutations des huit cibles.

| Terrain | Affectations complètes | Aucun appariement après édition |
| --- | ---: | ---: |
| dungeon | 3 | 1 |
| undulating | 2 | 2 |

Les cinq solutions contiennent 30 affectations vérifiées. Les trois refus sont
confirmés par l'oracle : les connexions supprimées rendent l'appariement impossible.
Ils ne sont pas remplacés par des cibles inaccessibles.

Une copie de production où les coûts fournis deviennent zéro échoue sur
`Hungarian differs from exhaustive oracle`. La copie mutante ne remplace pas
le solveur livré. Les premiers échecs de compilation, includes et documentation
sont également retenus ; un contrôle de format a réintroduit des balises Javadoc
sur une ligne, détectées puis corrigées avant le contrôle final.

## Duplication et limites

Audit AST contre toutes les sources possédées, revue de 22 fichiers concernés :
aucun groupe substantiel exactement identique et cinq ressemblances normalisées.
Les encodages d'agents Java transportent des layouts différents ; les wrappers
d'exécution C/Java convergent vers le même cycle natif et la sérialisation Java.
Les décodeurs d'enums contrôlent chacun leurs valeurs, et les blocs de tests
terminaux rapportent les erreurs de contrats distincts. La gestion du cycle,
l'exception d'interruption et la distance à précision élargie sont partagées
avec CBS. Trois fichiers ont des limites de parsing syntaxique C++/macros ;
ils sont compilés et contrôlés par clang-tidy. Ce scan ne démontre pas l'absence
globale de duplication sémantique ou de code mort.

Le service fournit des cibles, pas un déplacement physique du groupe. La largeur
est donnée par l'appelant ; les sphères de capacité vérifient uniquement les
cibles. Navigation fine, avoidance, réservations exécutées, dispersion/rassemblement
Engine/Studio et admission globale de mémoire restent ouverts. WSL étant bloqué,
aucune validation Linux de ce lot n'est annoncée. Les refus congestion/CBS antérieurs
restent conservés et ne sont pas clôturés par ce lot.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev -R 'beyond-the-stars\.(formation|mapf)' -V
ctest --test-dir build/Windows/native-dev -LE benchmark -j 2 --output-on-failure
ctest --test-dir build/Windows/native-dev -L benchmark --output-on-failure
bindings/java/gradlew.bat -p bindings/java spotlessCheck javadoc
bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot build/Windows/formation-java `
  -NativeLibrary build/Windows/native-dev/native/libbeyond_the_stars_c.dll `
  -AbiLayoutTool build/Windows/native-dev/native/tests/beyond-the-stars.java-abi-layout.exe
python tools/visualization/render_formation.py build/Windows/native-dev/formation-layouts.csv `
  build/formation-layouts.png
```

Image générée depuis le CSV natif puis inspectée, avec unités identiques entre
les panneaux. Les durées affichent une mesure par placement lors du test
fonctionnel ; elles ne constituent pas une comparaison de performances.

![Cibles natives de formation](layouts.png)
