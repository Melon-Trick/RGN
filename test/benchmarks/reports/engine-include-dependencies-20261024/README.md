# Dépendances directes Engine

Qualification ciblée du **24 octobre 2026**, référence `8d7fc31d`, LINT-002.
Trois unités refusaient la revue stricte :`cstddef` inutilisé dans la façade
agents et l'inspection Ground, `memory` inutilisé dans la queue de requêtes.
Ces trois inclusions sont retirées. Tous les autres octets hors fins de ligne
restent identiques ; aucune nouvelle suppression ni interface ajoutée.

Quatre catégories vérifiées :

1. **Dépendances propriétaires.** Les trois avertissements initiaux sont retenus
   avec leurs journaux complets. Une reconstruction exacte des sources confirme
   seulement trois retraits d'inclusions ; aucun corps, contrat ou propriété changé.
   Le format final des trois fichiers passe.
2. **Périmètre configuré.** Les **84 sources C++ Engine /84 recettes** passent
   maintenant la revue complète Clang22 sous Linux Release. Sources, headers
   publics/internes et configuration d'analyse restent stables pendant la lecture.
   Base de compilation filtrée, configuration, manifest et84 journaux sont retenus.
   Cela qualifie ce catalogue ; ni les autres configurations/headers système ni
   le reste du SDK/Studio/Java ne sont déclarés propres.
3. **Identité du code.** Les84 objets Engine par OS, soit168 objets comparés,
   ainsi que les deux archives natives restent identiques avant/après. La
   bibliothèque C Linux est aussi identique. La DLL Windows rééditée diffère en
   identité brute ; aucune égalité de cette DLL n'est revendiquée. Cette preuve
   conserve les comportements compilés sous les deux configurations testées,
   sans prétendre mesurer un gain de compilation ou de CPU.
4. **Consommateurs historiques.** Six contrats avant/après par OS, soit24
   exécutions :Engine, ordonnanceur de requêtes, streaming Ground, inspection C++,
   inspection C11 et publication asynchrone avec fautes d'allocation. Tous passent
   via `tools/test/development.py`, arbres configurés réutilisés.

Sources, reçus, recettes, manifestes et journaux sont dans `evidence.zip` :

```sh
python test/benchmarks/reports/engine-include-dependencies-20261024/verify.py --check-source
```

ABI1.139, défauts, budgets et baseline164 inchangés. Aucun nouveau test de mémoire,
FFM, Recast, performance ou GUI :l'identité des objets et archives permet de
réutiliser les qualifications antérieures, qui restent datées et limitées.
Une revue statique propre ne qualifie pas toute l'architecture Engine. Aucun
nouveau comptage natif global après l'inventaire8fea4def ;LINT-002/ARCH-001 restent
ouverts,remaining120 cochées/102 ouvertes et11 tickets actifs. Prochaine action :
contrats d'allocation et d'assertion Ground adaptés, puis autres constats C++.
