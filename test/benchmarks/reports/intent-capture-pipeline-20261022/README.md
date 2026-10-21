# Capture d'intentions : étapes cohésives et retour de développement

Référence `e41af27f903fdb17878cd3aa94f73fd4b7e0579a`. PLAN-001 / ARCH-001
partiels. Ce lot simplifie le propriétaire natif consommé par C++/C/Java et
Studio ; il n'ajoute pas de solution aux neuf grands refus Ground.

## Architecture obtenue

L'orchestrateur `captureIntentPreparation` composait validation, capacité worker,
allocation, copie des acteurs, revalidation et dérivation des premières commandes
dans son propre corps. Ces responsabilités restent dans **le même propriétaire
et le même fichier source**, sous des contrats privés explicites :

| Étape | Complexité cognitive Clang 22 | Responsabilité |
| --- | ---: | --- |
| `captureIntentPreparation` | 47 → 12 | Validation initiale, admission, composition et remise du propriétaire |
| `workerSourcesCapable` | 7 | Capacités avant l'allocation privée |
| `IntentPreparation::captureSources` | 19 | Graphe retenu et revalidation de ses sources |
| `IntentPreparation::captureControllerCommands` | 8 | Premières commandes privées puis revalidation physique |

Les anciens corps imbriqués sont retirés de l'orchestrateur, sans copie conservée.
Aucun nouveau fichier de production, wrapper public, algorithme Java, champ
retenu, réglage, défaut, ABI ou dispatch de stratégie n'est ajouté. La séquence
des observations, contrôles d'interruption, allocations et vérifications reste
la même. Une observation peut changer son support entre préflight et capture :
les deux contrôles de capacité sont conservés. La dérivation avance uniquement
les contrôleurs privés. Le propriétaire n'est remis qu'après son dernier contrôle.
Exécution et admission gardent leurs contrats distincts.

Cette diminution mesure la complexité d'une fonction, sans revendiquer une
réduction du travail algorithmique ni un gain CPU. Les appels/allocations et
libérations étrangers conservent leurs coûts. Le nombre d'acteurs, identifiants,
points et essais admissibles reste celui des contrats existants.

## Retour utile au développeur

Le catalogue existant possède maintenant `intent-preparation-core` : quatre
exécutables C++/C et quatre gardes. Il se compose avec `bindings`, sans recopier
une liste de cibles ou inventer un runner supplémentaire :

```sh
python tools/test/development.py --scope intent-preparation-core --build build/Windows/editor
python tools/test/development.py --scope intent-preparation-core --scope bindings --build build/Windows/editor --publication
```

Le [guide SDK](../../../../docs/sdk_development.md) décrit les propriétaires,
les étapes, les ports publics Java et les scopes. Java utilise toujours
`AvoidanceSystem.captureIntents`, `beginIntentStep` et `stepWithIntents` ; il
ne recopie pas la capture native. La boucle courte ne remplace pas Studio,
Recast ou les comparaisons de performances avant une livraison de comportement.

## Cinq catégories retenues

1. **Architecture et boucle de développement.** Six étapes Clang 22
   compilation/tidy/cognition référence/candidat passent. Chaque étape extraite
   reste sous 25. Le scope permanent passe 8/8 par OS, sans lancer Java une
   seconde fois ; les neuf tests du catalogue et de composition passent par OS.
   Retour observé : 2,77 s Windows ; 110,10 s WSL, dont 86,18 s de construction
   et vérifications. Ces durées de scopes différents ne mesurent pas un gain CPU
   du moteur et ne suppriment pas les coûts de métadonnées du build WSL.
2. **Contrats C++/C/Java et consommateurs Studio.** 26/26 CTests par OS, puis
   Gradle `check nativeTest build verifyPublication` passent. Le même graphe
   compile Java une fois et exécute toute la suite FFM. Les contrats existants
   couvrent capture/worker, libération sur le propriétaire, péremption,
   interruption, seuils mémoire exacts, premiers inputs corrigés, suffixes et
   publication. Les 24 variantes natives et les deux variantes C d'admission
   sont conservées. Le lot n'ajoute pas de test calquant les helpers extraits.
3. **Corpus et observations historiques.** Les trois corpus externes Recast
   `dungeon`, `undulating-walk` et `undulating-links`, mondes édités et deux
   sens, passent par OS. Les parcours Studio intent-step, stopping et worker
   passent sous leurs limites inchangées. Les 32 rapports historiques par OS
   conservent exactement leur scène avant filtrage et tous leurs faits hors les
   neuf champs de télémétrie CPU nommés dans `historical-comparison.json`.
   Aucune configuration ou limite de scène n'est exemptée.
4. **21 benchmarks Linux.** Les clients sont recompilés avec leur identité
   d'objet protégée et reliés aux deux SDK complets, sans substitution d'objet
   natif. Leurs contrats absolus passent ; 20 binaires sont identiques. Avoidance
   passe huit paires et huit témoins sous la règle inchangée 10 % ou 5 ms :
   médianes 60,139 → 60,837 ms, témoin 60,736 ms. Non-régression dans ce
   périmètre ; aucun gain CPU ni nouveau benchmark Windows revendiqué.
5. **Mémoire ciblée Linux.** Memcheck ne détecte aucune erreur/fuite sur le
   contrat natif et le transport C : 6 646 et 1 237 allocations sont libérées.
   Le même client natif relié au SDK complet de référence conserve exactement
   ses sorties, ses 6 646 allocations et ses 2 446 128 octets cumulés alloués.
   Aucun pic/RSS global, stockage Studio/Jolt ou budget transversal n'est qualifié.

Ces catégories qualifient l'extraction et son retour de développement. Elles ne
constituent ni audit global de modularité, ni session GUI interactive, ni progrès
des neuf grands cas Ground. Le propriétaire hôte du freinage initial et la reprise
collective restent à composer ; PLAN-001 / ARCH-001 restent partiels.

## Preuves et reproduction

`python test/benchmarks/reports/intent-capture-pipeline-20261022/verify.py --current`
contrôle l'archive, les tests, la revue, la mémoire, les comparaisons et les sources
actuelles. Sans `--current`, il vérifie la preuve datée. Les commandes complètes,
sources de référence, sélection des scopes et empreintes sont dans `evidence.zip`.

Les archives SDK complètes de référence sont conservées localement sous
`build/intent-capture-pipeline-20261022`, avec leurs empreintes. Les recettes,
sources de référence, journaux et audits retenus sont dans `evidence.zip`.
Les 64 rapports historiques complets avant le lot sont conservés localement dans
`reference-reports.zip` (environ 54 Mo), les candidats dans leurs builds configurés.
Ce sont des sorties historiques, pas de nouvelles exécutions de la référence.
Leur comparaison est distincte des comparatifs de SDK réexécutés.
