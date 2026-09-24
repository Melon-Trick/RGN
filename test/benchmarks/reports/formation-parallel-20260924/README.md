# Formations : calcul parallèle borné — 24 septembre 2026

Les coûts fins agents–places sont calculés avec le nombre de workers configuré
dans Engine. L'affectation et la publication restent sur le thread propriétaire ;
tous les workers terminent avant le retour. Le lanceur est partagé avec les lots
de chemins existants. Une erreur conserve les demandes et réservations actives.

Configuration : `NavigationEngineSettings{}.workers(2)` en C++, `worker_count`
dans la création C, `NavigationEngineConfig.defaults().withWorkers(2)` en Java.
L'ABI reste 1.89 ; aucune nouvelle disposition C n'est nécessaire.

## Comportement

- La nouvelle régression échoue contre l'implémentation série de `ba9903be`, puis
  passe avec 1, 2 et 4 workers. Elle observe le chevauchement réel des requêtes,
  le plafond de concurrence, l'affectation déterministe et la conservation du
  groupe après exception du provider. Elle vérifie aussi la fin de tous les workers.
- **214/214** contrats complets et **139/139** minimaux passent, dont les corpus
  Recast initial/édité et les deux directions, ainsi que les 21 contrats de benchmark.
- Java FFM/layout et Gradle `build verifyPublication` passent ; la navigation de
  formation Java emploie quatre workers. Les cinq unités C++ concernées passent
  clang-tidy. Le refus initial de lancement du script Java par PowerShell 5.1
  est conservé ; le script passe avec PowerShell 7.
- Parité : 461 entrées C, 44 configurations et trois tests de mutation passent.
  Aucun clone C++ détecté par jscpd ; les quatre blocs d'import Java connus
  maintiennent son refus du seuil zéro. Audit AST : 1 437 fichiers, 8 242 méthodes,
  159 fichiers avec erreurs de parsing, aucun corps substantiel exact dupliqué
  dans la production analysée. Cette limite empêche de certifier zéro duplication
  dans tout le dépôt. Le contrôle des racines IDE et `git diff --check` passent.

## Mesures contrôlées

Release Windows ARM64, même toolchain ; référence série `ba9903be`. Le framework
effectue huit paires alternées avec huit contrôles de référence. Chaque exécution
vérifie les huit scénarios, affectations et pas, ainsi que le hash des **positions
physiquement exécutées**. Le CSV est identique dans tous les passages.

| Mesure médiane | Série | Deux workers | Contrôle série |
| --- | ---: | ---: | ---: |
| Scénario complet | 6 888,22 ms | 6 170,26 ms | 6 916,28 ms |
| Affectation fine, 16 agents, aller | 1 695,70 ms | 1 515,51 ms | 1 700,04 ms |
| Affectation fine, 16 agents, retour | 1 698,64 ms | 1 519,77 ms | 1 703,77 ms |

Le scénario complet gagne **10,4 %** ; le contrôle temporel passe sans changer
les seuils. Un essai exploratoire à quatre workers n'améliore pas cette charge :
le défaut reste deux. Il ne constitue pas une seconde campagne statistique.
Les rapports contiennent commandes, hashes des binaires, politique et distributions.

Les 21 benchmarks historiques sont aussi comparés à la référence `50c48d7f` :
20 passent strictement. Le pipeline conserve le seul écart déjà expliqué par le
correctif Lazy Theta* : `short_repair_nodes` 123 → 115. Le refus strict est
conservé ; la revue séparée impose ces valeurs exactes et toutes les autres
métriques inchangées. Ses médianes 441,17 → 435,73 ms, contrôle 439,14 ms, passent.
Il ne s'agit pas d'un nouvel écart dû au parallélisme.

## Rejeu et limites

`beyond-the-stars.formation-parallel` vérifie le contrat. Le deuxième argument de
`beyond-the-stars.group-navigation` configure les workers ; le premier désigne
le CSV. `timings.py` attend l'exécutable série conservé sous
`build/formation-parallel/reference-group.exe` et le candidat de `native-dev`.
Les binaires et dépendances ne sont pas versionnés ; les reconstruire avec la
même configuration aux révisions indiquées avant de comparer.

La matrice reste complète et l'opération synchrone. Le nombre de workers borne
les consommateurs de cet appel, pas l'ensemble des threads du processus. Le
scratch concurrent peut augmenter ; l'admission partagée reste active. Le coût
de 1,52 s à 16 agents ne convient pas à une boucle d'affichage. Alternatives après
conflit, formation rigide en mouvement, Studio, actions/modèles réservés,
incrémental fin et GPU restent ouverts. Aucun ticket clos ; aucune exécution
WSL, macOS ou CLion revendiquée.
