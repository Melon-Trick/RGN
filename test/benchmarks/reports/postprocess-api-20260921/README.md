# Post-traitement partagé — 21 septembre 2026

ABI 1.67 : évaluation d’un segment, validation géométrique et transformation
autonome d’un chemin. Le binding appelle NavigationPathPostProcessor et partage
les sources spatiales retenues et le codec des politiques ; aucun algorithme recopié.
387 fonctions C, 27 familles de configuration. [Contrat](../../../../docs/path_post_processing.md).

Le probe de compilation échoue avec l’ABI 1.66 et passe avec 1.67. Les contrats
comparent C++/C, compteurs, géométrie dans les deux sens, monde édité/capturé,
refus des actions/topologies, ownership et erreurs de callbacks Java. L’erreur
initiale de compilation du test (Int3 ambigu) est conservée avec sa correction.

Windows complet : **171/172**, seul refus `benchmark-contract.ground-streaming` :
369,384 ms pour un plafond de 320 ms, pendant les campagnes simultanées. Contrat
nouveau 1/1, minimal ciblé 2/2, Java complet/minimal, Spotless et Javadoc réussis.
Linux ciblé : 5/5 ; Java complet réussi.

Une unique campagne isolée utilise le même binaire dans les trois rôles du
framework partagé : 8 paires, contrôles et 2 warmups, soit 26 mesures. Médianes
internes 207,987 / 209,0315 / 207,656 ms ; maximum 252,845 ms. Contrôles stables,
invariants et plafond inchangés. Ce diagnostic suggère une influence de la charge,
sans établir la cause du premier refus ni une amélioration avant/après. Il ne
remplace pas le résultat global 171/172. Le benchmark se lie à la bibliothèque
native, pas à la façade C modifiée ; aucun algorithme natif ni workload ne change.
REG-002 conserve les refus de chronométrage et l’historique 20/21.

Clang-tidy : quatre unités, zéro diagnostic final. Parité, schéma et classification
numérique vérifiés (65 candidats, deux nouveaux initialiseurs de résultats à zéro).
AST : 1 228 fichiers, 7 176 méthodes, 139 erreurs de parsing ; aucun groupe exact
substantiel production/support. Candidats normalisés : 45 C++, 60 Java.
PMD conserve 13 groupes exacts C++ historiques, zéro Java/support. jscpd conserve
trois groupes d’imports Java et son refus de seuil zéro. Pas de revendication
de zéro duplication ou de lint global propre ; LINT-002 reste ouvert.

[evidence.zip](evidence.zip) contient rapports, logs, scripts, probe avant/après,
manifestes SHA-256 et diagnostic temporel, avec les refus conservés.

[Bilan de clôture](closure.json) : 12 contrats d’architecture réussis dans cette
suite, garde de parité et liens de documentation vérifiés. Les neuf autres tickets
restent actifs ; les limitations de validation ne sont pas effacées.
