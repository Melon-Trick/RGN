# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes.

### Action courante — P38b.3b — registre explicite dans les phases locales C/Java

#### Contexte et résultat visé

U25 exige que les extensions natives restent substituables dans toutes
les compositions physiques. Le [registre typé Java](docs/kernel.md#java-steering-registry)
et son [raccord au suivi admis](docs/kernel.md#java-following-registry)
utilisent déjà les fonctions et l'autorité C++ existantes. Les
[preuves ciblées](docs/build.md#java-following-registry) distinguent
préférences, admission, commandes et reçus. Le backlog global reste 17/22.

Le dernier écart du lot de registre concerne les phases locales de
SteeringPhase : le transport `steering_phase.cpp` choisit encore
`builtInSteeringRegistry()` dans ses deux helpers communs, à la
préparation et à la continuation. Les wrappers de profils, recettes
et programmes convergent vers ces helpers. La façade Java possède déjà
son owner NativeSteeringPhase, ses hosts et sa boucle physique : les
réutiliser sans nouveau runner ni protocole d'exécution parallèle.

#### Prochaine action concrète

1. Lire `steering_phase.cpp`, `steering_phase_host.h`, le builder C++
   de steering et `NativeSteeringPhase`. Établir si les fonctions du
   registre sont seulement empruntées au calcul ou retenues après la
   préparation. Documenter la durée nécessaire avant les signatures.
   Ne pas réutiliser automatiquement la rétention longue du suivi :
   une phase préparée peut ne conserver que des valeurs et son modèle.
2. Choisir des entrées C additives minimales couvrant préparation et
   continuation, y compris recette/programme/profil, avec le registre
   explicite. Paramétrer les mêmes helpers à la place des deux choix
   intégrés ; les anciennes signatures gardent leur comportement.
   Éviter une matrice de nouveaux wrappers par mode ou algorithme.
   Documenter rationale, alternatives, limites et trois sources
   indépendantes pertinentes avant l'implémentation de ce contrat.
3. Raccorder ces entrées à jextract, puis aux requêtes/terminaux Java
   de phase existants. Réutiliser NativeSteeringRegistry.Borrow,
   SteeringAlgorithmWire, les snapshots, crédits/scratch natifs et
   les sinks de callbacks existants. Les causes sont propres à l'appel.
   Ne pas rendre le registre ambiant ou le capturer dans une recette.
4. Qualifier trois à cinq catégories ciblées Windows/Linux : phase
   directe, recette/programme de profil, continuation jusqu'aux commandes
   et reçus ; garde de fermeture selon la détention réellement prouvée ;
   erreurs, réentrance/confinement, epochs et quotas ignorés. Conserver
   refus physiques, budgets d'origine et autorité engagée. Aucun faux
   succès ni renouvellement implicite pour obtenir une continuation.
5. Reconstruire les cibles réellement sélectionnées, notamment
   `rgn_java_steering_program_phase_contract` pour le filtre des phases.
   Utiliser les scopes de tools/test/DEVELOPMENT.md et les arbres/outils
   locaux. Pas de campagne globale. Formater le C++ possédé avec l'outil
   épinglé puis analyser le nommage des unités modifiées avec les bases
   de compilation existantes, en signalant les fichiers non analysés.
   Archiver preuves et limites dans docs/, commiter et pousser les unités
   cohérentes avant de remplacer ce bloc par la tâche suivante.

#### Contraintes et références

Le noyau conserve les calculs, validations d'axes et régulations. Java
fournit ses extensions hôtes et adapte les valeurs ; aucune copie d'un
mode intégré. Une sélection explicite fermée reste une erreur. Les
entrées historiques restent intégrées et l'ABI C demeure explicite.
Les allocations VM/hôtes gardent leur périmètre distinct. Les fonctions
ne doivent jamais survivre aux stubs qui les servent, ni être retenues
sans nécessité par un nouveau propriétaire.

L'architecture est déléguée : aucune approbation par étape pour ce
raccord convenu. Les trois travaux ci-dessous motivent la possession,
les contraintes FFM et les évolutions compatibles ; ils ne prouvent pas
l'implémentation. Compléter les sources si une décision dépasse ce cadre.
[C++ Core Guidelines, interfaces et RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii),
[Java 25 Linker, ABI et durée de vie des upcalls](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180, compatibilités de contrat](https://google.aip.dev/180).
