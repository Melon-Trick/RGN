# Boucle de validation incrémentale — 25 septembre 2026

Windows ARM64, LLVM/MinGW Release, JDK 25. Les durées sont celles de la commande
locale, sans contrôle statistique de performance. Elles décrivent des périmètres
différents, pas une accélération de toute la suite par un facteur commun.

| Passage | Périmètre | Temps écoulé |
| --- | --- | --- |
| Ancienne campagne ABI 1.95 | 202 contrats natifs complets, hors compilation/Java | 315,10 s |
| Première boucle ciblée | Build incrémental, 9 CTest, Java FFM/check | 45,86 s |
| Même boucle, builds chauds | 9 CTest, Java FFM/check et publication | 13,18 s |
| Test natif modifié | Recompilation, 9 CTest, Java FFM/check et publication | 14,11 s |
| Framework | 62 tests Python, dont 6 nouveaux gardes de sélection | 9,11 s |

Les trois boucles ciblées et les 62 tests passent. Les rapports et logs sont
dans `initial/`, `warm/`, `rebuild/` et `tools/`. La comparaison historique complète
est conservée dans [le rapport précédent](../action-trajectories-20260925/README.md).
Le dernier passage reconstruit réellement le test d'action après correction
clang-tidy. Les builds CMake/Ninja et Gradle sont réutilisés ; aucun résultat de
test n'est mis en cache. La suite FFM s'exécute à chaque invocation.

La commande de développement construit uniquement les cibles du profil explicite.
Un seul graphe Gradle exécute check/nativeTest/publication : plus de second javac
via le runner autonome. La campagne temporelle complète reste inchangée et doit
être utilisée pour les modifications qui la nécessitent.

Les nouveaux gardes refusent un catalogue absent, désactivé ou dupliqué et un
JUnit incomplet/ignoré. Ils vérifient aussi les suppressions, renommages et fichiers
non suivis : la sélection automatique revient au périmètre complet en cas inconnu.
Les modifications des outils eux-mêmes ne s'auto-certifient pas avec un profil étroit.

Le premier essai des anciens tests Python échouait car CMake était absent du PATH
(`initial-missing-cmake.log`). Le runner transmet maintenant le CMake résolu aux
tests ; les 62 tests passent ensuite. Le premier essai des tests temporaires dans
le sandbox Windows a également rencontré une restriction d'accès ; leur exécution
avec les permissions du processus de validation passe. Aucun seuil n'a changé.

Les profils étroits ne couvrent pas les mondes externes, les replays Studio ni les
comparaisons contrôlées. Les nouvelles actions hôtes sont validées séparément.
REG-002 reste ouvert pour les anomalies d'horloge et pics historiques.
