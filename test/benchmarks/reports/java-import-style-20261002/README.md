# Types Java importés — 2 octobre 2026

Conformément à la demande utilisateur, la règle concerne Java uniquement :
les types qualifiés par leur package vont dans les imports, les usages prennent
le nom simple. Les déclarations de package/module et les types imbriqués à
partir d'un propriétaire importé gardent leur syntaxe nécessaire.

33 occurrences dans quatre fichiers sont corrigées : une référence dans le
test Engine piloté et 32 dans les liens/signatures Javadoc. Les types résolus
et l'API restent identiques. Les imports sont ordonnés par Spotless.
La règle est obligatoire dans `convention.md`, `AGENTS.md` et `CODE_REVIEW.md`.

Le garde lexical `tools/lint/check_java_imports.py` parcourt les sources main
et test. Il couvre les chaînes de packages, conserve les numéros de lignes,
ignore les chaînes/commentaires ordinaires et vérifie aussi Javadoc.
Il ne remplace pas la résolution de symboles du compilateur ; la règle de
revue reste applicable à tous les types. CTest et les scopes Java de
`development.py` l'exécutent automatiquement.

Validation sur Ubuntu x86_64, Clang 22 et JDK 25 :

- scope `bindings --publication` : sept contrats CTest, suite Java FFM complète,
  contrats Java, Spotless, Javadoc et publication Maven locale conformes ;
- scope `tools` : 142 tests exécutés, trois ignorés ;
- Windows : sept régressions lexicales conformes ;
- garde sur les sources propriétaires : aucune occurrence restante.

Le refus initial à 33 occurrences est conservé dans `audit-before.log`.
`evidence.zip` contient les commandes/sorties, les sources modifiées et le
contrôle testé. Rejeu :

```sh
python tools/lint/check_java_imports.py
python tools/test/development.py --scope bindings --build <build-configure> --publication
python tools/test/development.py --scope tools
```

Ce lot de lisibilité ne qualifie ni comportement natif global ni performances,
et ne ferme pas LINT-002 ou ARCH-001.
