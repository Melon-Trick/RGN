# Format du callback piloté

Qualification ciblée du **24 octobre 2026**, référence `3ce19bd0`, LINT-002.
Le callback de prédiction d'action du transport C refusait le format du dépôt
(lignes86–101 de la référence). La remise en forme concerne uniquement sa capture,
sa signature et l'indentation du corps. Aucun token, propriétaire, capture,
validation, publication, réglage ou résultat modifié.

Trois catégories :

1. Format du **fichier entier** refusé avant et accepté après par le formatter22
   installé ; revue Clang22 complète propre avant/après. Journaux et version conservés.
2. Tokens hors espaces identiques, chaînes littérales conservées. Objet du callback
   et archive native identiques par OS, bibliothèque C Linux identique. La DLL
   Windows rééditée diffère en identité brute ; aucune égalité de cette DLL revendiquée.
3. Quatre contrats avant/après Windows/Linux, soit16 exécutions : mouvement piloté,
   port API piloté, politique de mouvement C et cycle de vie des actions. Arbres
   configurés et `tools/test/development.py` réutilisés.

Preuves, sources, inventaires SHA256 et commandes sont dans `evidence.zip` :

```sh
python test/benchmarks/reports/driven-callback-format-20261024/verify.py --check-source
```

ABI1.139 et baseline164 conservés. L'identité de l'objet et des tokens permet de
réutiliser les qualifications fonctionnelles antérieures ; pas de nouveau parcours
Java FFM, Recast, GUI, mémoire ou performance. Aucun gain CPU ni scan statique
global annoncé. Les autres constats C++ restent ouverts ;remaining120 cochées,
102 ouvertes,11 tickets actifs.
