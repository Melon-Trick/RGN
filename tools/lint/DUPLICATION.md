# Audit de duplication

Les trois détecteurs sont complémentaires. Un résultat nul signifie uniquement
« aucun candidat avec ce périmètre, ce lexer et ces seuils ». Une égalité de nom
ou de corps ne prouve pas que deux contrats doivent être fusionnés.

## Rejouer

Depuis la racine du dépôt sous WSL, avec Python 3.12, Node et Java installés :

Sous Windows, `tools/lint/run_duplication_audit.ps1` est l'entrée PowerShell du même
audit jscpd. Les tests `test_*.py` sont découverts par `run_reviewed_duplication_audit.sh`.

```sh
bash tools/lint/run_duplication_audit.sh
python3 -m venv build/duplication-tools-venv
build/duplication-tools-venv/bin/python -m pip install -r tools/lint/requirements-duplication.txt
build/duplication-tools-venv/bin/python tools/lint/test_method_duplication.py
build/duplication-tools-venv/bin/python tools/lint/audit_method_duplication.py
build/duplication-tools-venv/bin/python tools/lint/run_cpd_audit.py \
  --pmd-home build/duplication-tools/pmd-bin-7.27.0
```

Extraire au préalable la distribution binaire officielle
[PMD 7.27.0](https://github.com/pmd/pmd/releases/tag/pmd_releases/7.27.0)
dans le répertoire indiqué. Le téléchargement du lot est identifié par son
SHA-256 dans le rapport de validation. Les scripts Python fonctionnent également
sous Windows avec les dépendances installées dans son interpréteur ; `--java`
permet de choisir l'exécutable et `--output` le répertoire des résultats.

- **jscpd 4.0.5** : runner historique et `.jscpd.json` inchangés, 12 lignes,
  100 tokens, seuil de duplication zéro. Il échoue lorsqu'il trouve un clone.
- **PMD CPD 7.27.0** : 100 tokens, passes exacte et avec identifiants/littéraux
  ignorés, C/C++ et Java séparés. Les résultats positifs (code CPD 4) sont
  conservés ; toute autre erreur, erreur lexicale ou couverture incomplète du
  manifeste fait échouer le runner. Celui-ci produit un inventaire, pas un
  badge « zéro » : consulter `summary.json` et les XML. La passe normalisée
  est volontairement très sensible et perd des différences de comportement.
- **Tree-sitter** : corps complets de fonctions, méthodes et constructeurs,
  signatures exclues, commentaires/espaces ignorés. Toutes les tailles sont
  conservées : vides, courtes (<30 tokens), autres. Les corps normalisés sont
  des candidats de revue. Les erreurs de parse et les hashes des sources sont
  visibles dans `report.json` ; une déclaration sans corps n'est pas une méthode
  analysée. C et C++ utilisent la grammaire C++, sans expansion des macros.

Les manifests Python utilisent `git ls-files --cached --others --exclude-standard`.
Ils couvrent les extensions C/C++/Java des sources natives, du SDK Java et de
Minecraft, avec les tests séparés. Le support (`native/tools`, `test/lab`,
`test/benchmarks`, `tools/rerun/src`, `tools/editor/{src,include,tests}`, `tools/scene`,
`platforms/minecraft/tools/editor`, `platforms/minecraft/buildSrc/src`) est
inventorié séparément. Les kernels intégrés sont inclus. Les dépendances sous
`test/integrations`, `tools/editor/vendor`, le clone de Codebase Memory, les sorties ignorées et les
langages de scripts ne font pas partie de ces manifests. Le runner jscpd ajoute
les sources propres à l'éditeur à son périmètre historique ; ses totaux ne sont
pas directement comparables à ceux des autres détecteurs.

La version Python Tree-sitter 0.26.0 a provoqué deux segfaults pendant le parcours
des tokens ARM64. La dépendance est fixée à 0.25.2, qui termine le même audit ;
aucun fichier n'a été exclu pour contourner ces plantages.

## Lecture des résultats

Lire le code et ses consommateurs avant de factoriser. Garder distincts les
adaptateurs typés, systèmes de coordonnées, constantes/tables et oracles de tests
qui ont des contrats différents. Une répétition algorithmique confirmée rejoint
son propriétaire existant ; ne pas créer un `utils` global pour rendre le score vert.
Codebase Memory peut aider à explorer les appels, mais ses erreurs de couverture
et de résolution empêchent de l'utiliser comme preuve d'absence de duplication.

[Audit du 10 septembre 2026](../../test/benchmarks/reports/duplication/README.md).

## Clôture et contrôle des décisions

[Clôture de DUP-001](../../test/benchmarks/reports/duplication-closure/README.md).
Le registre `duplication-review.json` conserve les décisions pour les occurrences
examinées, y compris les corps courts/vides, les tests et le support. Il ne déclare
pas que les candidats normalisés sont équivalents ni que le dépôt n'a plus aucune
répétition. Les décisions gardent les façades typées, schémas ABI, tables, oracles
et parcours dont les conventions diffèrent.

Installer le supplément compilateur avec
`pip install -r tools/lint/requirements-compiler-coverage.txt` dans le venv et
libclang 18 (`libclang-18-dev` sous Ubuntu 24.04). Puis :

```sh
cmake --preset native-dev -G Ninja -DBEYONDTHESTARS_NATIVE_INSTALL=OFF
bash tools/lint/run_reviewed_duplication_audit.sh
```

Le runner accepte `AUDIT_PYTHON`, `PMD_HOME`, `LIBCLANG_LIBRARY` et
`COMPILE_COMMANDS`, ainsi qu'un répertoire de sortie en premier argument.
Il exécute les tests des outils, Tree-sitter, le supplément libclang, les douze
passes CPD, le contrôle des décisions et le jscpd historique. La CI Source quality
utilise le même runner ; elle conserve les rapports même après un échec.

Libclang compile séparément tous les fichiers signalés par Tree-sitter avec les
racines d'inclusion du build et inventorie leurs corps. Les erreurs brutes restent
visibles. Ce contrôle couvre les branches actives de l'hôte C17/C++20 ; CPD couvre
aussi les branches inactives du texte source. Ce n'est ni une vérification du
linker, ni une preuve que toutes les expansions possibles de macros sont couvertes.
Les déclarations sans corps, fonctions supprimées/defaultées et listes
d'initialisation ne sont pas des corps de méthode dans ces inventaires.

Le garde-fou refuse les rapports périmés, fichiers omis, erreurs compilateur,
versions/seuils CPD modifiés, candidats nouveaux/modifiés et décisions devenues
obsolètes. Les identifiants incluent les fragments de toutes les occurrences ;
un déplacement de lignes seul ne change pas une décision. Certains groupes CPD
qui couvrent exactement les mêmes lignes sont réunis dans le registre, mais les
comptages et XML bruts restent disponibles.

Pour traiter un échec, lire les occurrences indiquées, corriger le doublon ou
justifier précisément le maintien de ses contrats, puis modifier explicitement
le registre. Aucun runner ne renouvelle automatiquement les approbations.
