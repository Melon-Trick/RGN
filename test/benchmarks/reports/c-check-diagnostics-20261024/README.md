# Diagnostics partagés des contrôles C — 24 octobre 2026

LINT-002. Les 75 occurrences de `fprintf` signalées dans les fixtures de
préparation/continuation venaient de deux macros `CHECK`. La règle est un audit
des fonctions listées, pas ici une preuve de corruption mémoire ;
[documentation Clang](https://clang.llvm.org/docs/analyzer/checkers.html#security-insecureapi-deprecatedorunsafebufferhandling-c).
Le principe déjà utilisé par la fixture de cohorte est maintenant partagé dans
`c_api_test_check.h` : concaténation de littéraux et un seul appel `fputs`.
Les deux macros de stringification locales de la cohorte sont retirées.

`CHECK` conserve l'évaluation unique de sa condition, `ok = 0` et `goto done`.
Le helper reçoit un stream emprunté et le texte déjà stringifié par l'appelant ;
le numéro de ligne reste celui de l'appel. Il écrit synchroniquement, sans
retenir ni fermer le stream. Aucun nouveau comportement du SDK, événement,
propriétaire de mouvement ou configuration. Les quatre dépendances directes
manquantes sont aussi déclarées : identités de domaine et types entiers.

Cinq catégories de qualification :

- **Analyse stricte.** Sur trois fixtures : 91 émissions/83 diagnostics uniques
  avant, puis 12 émissions/quatre diagnostics uniques après. Les 79 constats
  propres aux sources sont levés : 75 expansions de diagnostic et quatre imports.
  Les quatre avertissements `memset` des initialiseurs publics restent identiques
  dans les trois unités. Aucun filtre ou `NOLINT` ajouté ; les trois revues complètes
  restent en échec pour ces quatre points documentés. Le nouveau test passe sa
  revue complète sans diagnostic.
- **Contrat partagé.** Un test C11 permanent, indépendant des bibliothèques SDK,
  vérifie quatre cas : pourcentages conservés comme données, expression macro non
  développée, stream évalué une fois et texte vide. Les mêmes quatre cas passent
  en C++20 par OS. Un texte fourni par pointeur au lieu d'un littéral est refusé
  à la compilation par OS. Le test est raccordé au scope `bindings` existant.
- **Échecs réels.** Huit probes privés : avant/après de deux fixtures, sous chaque
  OS. Une condition à effet de bord est forcée fausse avant toute création native ;
  elle est évaluée une fois, produit le texte attendu avec sa ligne réelle,
  passe par le nettoyage et retourne 1. Le numéro change avec les imports ajoutés,
  pas le protocole de diagnostic ; CRLF est conservé brut et normalisé pour ce seul
  cadrage de texte Windows.
- **Consommateurs et outils.** Douze contrats avant puis treize après par OS,
  complétés par le rejeu ciblé du nouveau test après correction de son contrôle
  d'erreur I/O : 52 exécutions. Tous les consommateurs directs et le contrat CBS
  C++ transitif sont inclus. Les 17 tests de développement passent. Les deux
  archives natives et les deux bibliothèques C sont identiques avant/après du
  lot C, après le correctif Ground indépendant ; aucune nouvelle campagne FFM,
  Recast, benchmarks ou GUI n'est déduite de ce travail sur les tests.
- **Mémoire.** Memcheck sur le contrat de diagnostic, la préparation et la
  continuation : 9, 414 et 433 allocations/libérations, zéro erreur/fuite dans
  chaque processus. Les 1 018 241 octets alloués cumulativement ne sont pas un pic.

Le test reçoit son fichier de capture depuis CMake dans l'arbre de build. Il
évite `tmpfile`, dont l'implémentation Microsoft crée à la racine et peut demander
des droits administrateur : [référence Microsoft](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/tmpfile?view=msvc-170).
Les streams sont fermés et le fichier retiré avant la fin du test.

Les premiers builds ont révélé le dépassement du garde Ground, corrigé et poussé
séparément dans `eba5e5c3` ; leurs échecs sont conservés. Les premières sondes
d'échec forçaient une condition sans lire le fixture `world`, entraînant un refus
GCC pour variable inutilisée ; elles utilisent maintenant explicitement cette
valeur sans lancer l'API native, sans désactiver d'avertissement. Le test initial
utilisait `rewind`, dont l'échec n'était pas détecté ; il vérifie maintenant
`fseek`. Les deux diagnostics Clang intermédiaires sont retenus.

Les autres consommateurs gardent leurs contrôles. La production ne change pas :
ABI1.139, baseline164, budgets et refus inchangés. Le relevé global sur `8fea4def`
reste daté ; les quatre initialiseurs publics, autres copies C et le format du
callback piloté restent à traiter. LINT-002/ARCH-001/PLAN-001 restent ouverts,
ainsi que neuf grands refus Ground. 120 cases cochées/102 ouvertes, 11 tickets actifs.

[Qualification](qualification.json) · [Sources, commandes et preuves](evidence.zip) ·
[Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/c-check-diagnostics-20261024/verify.py --check-source
```
