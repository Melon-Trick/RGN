# Régressions modulaires et inventaire complet — 11 septembre 2026

L'assemblage final passe sur WSL ARM64 / GCC 13.3 / Release. La référence native
est `9b09b57b` ; le candidat est basé sur `2d29a75f` avec ce lot d'outillage.
Le code C++ de production et les seuils historiques sont inchangés.

| Campagne réelle | Résultat |
| --- | --- |
| `native-all`, tests fonctionnels | 86/86 avant et 86/86 après, dont Recast et les tests visuels |
| `native-all`, contrats et comparaisons | 21/21 contrats ; 21 benchmarks en huit paires, 168 compteurs par paire |
| Catalogues avoidance | 4 scénarios smoke + 16 stress, chacun en huit paires, contrôles natifs et comparaisons conformes |
| Streaming | 29 variantes, 2 199 278 octets de routes identiques |
| Streaming candidat | Médiane 279,1995 ms ; maximum 292,232 ms ; 8/8 mesures sous 320 ms |
| `native-core`, modules Ground/avoidance désactivés | 65/65 tests par version ; 17/17 contrats et 17 benchmarks comparés |
| Garde-fou | 21/21 tests sous Windows et 21/21 sous WSL |
| Défauts compilés | Résultat natif altéré et ralentissement de 400 ms tous deux rejetés |

Les mesures alternent référence/candidat après chauffe. Toutes les médianes
respectent la politique commune (+10 % ou 5 ms de bruit de démarrage) et le
streaming conserve sa borne absolue. Ce lot démontre l'absence de régression
mesurée de l'assemblage ; il ne revendique pas de nouvelle optimisation native.

## Structure et couverture

Le moteur commun, l'adaptateur CMake/CTest, la validation des profils et les
comparaisons sont séparés. Un test dans un processus Python neuf confirme que
l'import du moteur ne charge ni Ground ni l'adaptateur de catalogues. Le rejeu
réel du profil core confirme son fonctionnement sans ces modules.

Les profils JSON héritent des valeurs communes, déclarent leurs commandes et
enregistrent une empreinte de leur configuration effective. Le nombre de paires,
les chauffes, les tolérances, les délais, les familles de tests, les options de
compilation et les règles de métriques sont configurables. Les options comparées
suivent aussi la configuration active lorsqu'un profil dérive vers Debug.

L'inventaire inclut maintenant `link-publication` dans les mesures avant/après,
en plus de son test CTest. Les deux catalogues du laboratoire utilisent leur
programme C++ existant, compilé contre chaque bibliothèque, sans exiger la GUI.
Ils vérifient déterminisme, progression, achèvement, pénétration et limites
spatiales ; leurs compteurs et empreintes finales sont comparés exactement.
Les graines omises sont résolues par le programme natif et la valeur effectivement
utilisée est comparée, sans recopier ses règles de valeurs par défaut en Python.

Une extension ne peut réutiliser une ancienne preuve : son JSON est invalidé
avant l'exécution et une approbation booléenne explicite est requise. Les tests
couvrent aussi les clés inconnues/dupliquées, les cycles d'héritage, les limites
invalides, les expirations, les métriques fonctionnelles classées à tort comme
temps et les variantes de commandes avec arguments.

## Preuves et commande

- [Synthèse et mesures par benchmark/scénario](validation.json).
- Rapports complets : [profil all](all.json.gz), [profil core](core.json.gz).
- [Défauts compilés rejetés](mutations.json).
- Tests du framework : [Windows](guard-tests-windows.txt), [WSL](guard-tests-wsl.txt).
- [Profils, architecture et commandes](../../../../tools/test/NATIVE_REGRESSION.md).

Les archives contiennent les profils résolus, leurs empreintes, les configurations
de compilation, les commandes et les mesures individuelles. Leurs empreintes de
décompression sont dans `validation.json`. Les logs, JUnit, résultats natifs des
catalogues et captures de routes sont conservés dans `build/modular-regression-final/`.
Les quatre PNG régénérés sont dans
`build/Linux/native-performance/visual-evidence/Release/` et inclus dans l'archive CI.

La matrice CI est configurée pour `native-all` et `native-core`, avec archivage
sur succès ou échec ; sa syntaxe YAML est validée. Les campagnes natives sont
validées localement sous WSL. L'exécution GitHub hébergée, la protection de branche
et le rejeu natif complet du profil core sous Windows ne sont pas revendiqués.
Le backend actuel est CMake/CTest ; les contrôles spécialisés fournis ciblent Linux.
