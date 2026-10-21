# Retour de développement : résolution des includes natifs

PLAN-001 / ARCH-001. Le garde CMake résolvait les trois racines de propriété
pour chaque directive, même quand aucun fichier local ne correspondait à un
header système. Il ne tente désormais cette classification qu'après avoir
résolu un fichier. Le rejet des noms locaux/possédés manquants reste actif.

Sur un corpus figé de **9 894 occurrences réelles**, les résultats sont identiques
avant/après sur chaque plateforme : canonicalisations `REAL_PATH` **26 697 →
12 993**, comparaisons `RELATIVE_PATH` **7 667 → 7 667**, un index de basenames
dans chaque cas. Les 13 704 canonicalisations supprimées représentent 51,3 %
de ces opérations ; les sondages des candidats restent nécessaires.

Le corpus couvre les noms `rgn/...` et système des sources/headers sous
`native/include`, `internal` et `src`. Il exclut les basenames possédés qui
exigent une racine privée de cible ; les tests de frontière couvrent ces formes.
Ce corpus n'est pas une reproduction de toute la configuration CMake.

## Cinq catégories de vérification

1. **Rouge/vert.** Le nouveau contrat de coût échoue sur la référence sous
   Windows/Linux : trois canonicalisations inutiles pour `vector`. Il passe
   après correction. Les formes relatives, privées, vendor, publiques, framework
   et les refus de headers possédés manquants restent testés.
2. **Cycle de vie des chemins.** Le nouveau test retargete un lien de header
   privé vers un header public entre deux appels et observe la nouvelle propriété.
   Il passe sous Linux ; le poste Windows refuse la création de liens, donc ce
   test y est explicitement ignoré. Aucun cache persistant n'a été ajouté.
3. **Outillage et propriétaires.** `development.py --scope tools` découvre
   190 tests par OS : **187 exécutés, trois ignorés sur chacun**. Sous Windows,
   trois tests de liens sont ignorés ; sous Linux, trois tests propres à Windows.
   Les 48 configurations isolées du garde de propriété passent sur chaque OS,
   y compris les refus attendus de dépendances inversées et fuites privées.
4. **Corpus et opérations.** Référence/candidat produisent les mêmes classifications
   sur les 9 894 occurrences, sur chaque OS et entre OS après normalisation des
   fins de ligne. Les événements CMake `file` et leurs compteurs sont conservés.
   Observation instrumentée Windows : 28,062 s → 19,391 s ; un seul couple,
   donc aucune promesse de gain CPU robuste ou de compilation globale.
   Les durées Linux ne sont pas comparées : sorties de trace et concurrence
   diffèrent ; seuls résultats et opérations sont qualifiés.
5. **Arbres configurés et contrats natifs.** Le scope `framework-core` repasse
   dans les arbres Windows/editor et Linux/editor-headless, avec régénération
   CMake et ses gardes, puis ses deux contrats. Ce passage ciblé ne qualifie
   ni tout Studio, ni FFM, ni les benchmarks de navigation.

## Architecture et limites

Un seul contrat de résolution, aucune exemption de namespace, aucun changement
de C++/C/Java, d'ABI, de modes ou de défauts. Le commentaire près du changement
définit les tailles, les coûts, l'absence de cache et les exclusions. Les sources
de comportement restent inchangées ; aucune nouvelle campagne Recast/benchmarks
ni publication Java n'est revendiquée pour cette modification CMake.

Le [guide SDK](../../../../docs/sdk_development.md) relie les ports C++/Java,
la composition des scopes et la lecture des diagnostics de cohorte. Les entrées
à 16 paramètres et leur ownership restent à simplifier sur un consommateur réel.
Le coût Git/WSL et les autres sondages CMake ne sont pas résolus par ce lot ;
les 104 points ouverts de `remaining` ne deviennent pas clos.

Le rapport Linux `tools` conserve 497,045 s au total pour 42,483 s dans ses
étapes instrumentées : 454,562 s restent dans la préparation du runner hors
de ces étapes. Git a été observé en attente de métadonnées WSL à ce moment ;
aucune répartition CPU/I/O complète de cette durée n'est revendiquée.
Instrumenter cette préparation avant d'en supprimer ou déplacer les contrôles.

```sh
python -X utf8 test/benchmarks/reports/sdk-include-resolution-20261021/verify.py --current
```
