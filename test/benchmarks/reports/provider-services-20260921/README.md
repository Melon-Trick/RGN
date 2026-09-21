# Services des providers — 21 septembre 2026

Base `1505493b`, ABI 1.57. [Contrat](../../../../docs/provider_services.md).
`evidence.zip` contient journaux, layouts, XML, audits et manifeste SHA-256.

- Windows ARM64 Release LLVM MinGW : **161/161**, profil minimal **100/100**.
- Linux ARM64 Release GCC 13.3, éditeur headless : **137/137**.
- Suites Java 25 complètes Windows/Linux et minimal Windows : succès.
  Spotless et Javadoc strict passent après documentation des huit nouveaux statuts.
- Clang-tidy : huit unités propres. Quatre diagnostics d’includes corrigés,
  sans modifier les algorithmes. Rejeu ciblé final : quatre contrats passent.
- Parité : 309 entrées C et 17 familles ; huit statuts de recherche comparés
  entre C++, C et Java. Défauts numériques inchangés : 73 candidats.

Le test natif compare services C et C++ pour Ground, Surface, Volume et les deux
directions : métadonnées, capacités, quotas d’inspection, coût/endpoint/projection,
chemin facultatif et oracle. Java vérifie les générations modifiées, sources
fermées, refus du chemin périmé, absence de révision hôte, capacités inconnues et
consommation directe de l’oracle par les connexions guidées.

Les premiers essais sont conservés : include privé du test manquant, conversions
privées non exportées, layout émis plusieurs fois et deux attentes incorrectes.
Ground ne fournit pas un oracle direct sans les paramètres de MotionPlan ; la
révision de cache d’un provider immuable n’est pas sa génération de monde.
Les assertions finales suivent ces contrats C++ existants. La preuve de compilation
échoue avec l’ABI précédente et passe avec les nouvelles déclarations.

Audit AST : 1137 fichiers, 6521 méthodes, 130 fichiers avec erreurs de parsing ;
zéro clone exact substantiel de production/support. Candidats normalisés : C++41,
Java46. Le nouvel adaptateur de texte délègue au même helper que les noms de
planners et modèles ; ce rapprochement ne recopie plus le traitement des buffers.
PMD : 13 groupes exacts C++ historiques, zéro Java/support. jscpd conserve les
deux clones d’imports Java et son refus au seuil zéro ; rapports retenus.

Le rejeu inclut les corpus Recast et tests éditeur existants. Aucun solveur ni
seuil temporel modifié ; pas de nouvelle affirmation de performance. Le refus
comparatif antérieur 20/21 reste ouvert. ARCH-001 conserve les autres services
manquants identifiés dans l’inventaire ; ce lot ne signifie pas parité exhaustive.
