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

Décision P38b.3b.2, avant façade Java : les quatre valeurs Request,
ProfileRequest, NextPhase et ProfileNextPhase portent une sélection
Optional<SteeringRegistry>, absente par défaut, et usingRegistry produit
une copie. Les anciens constructeurs délèguent au choix intégré ; les
transformations withIntent/withResponses conservent le choix explicite.
Les terminaux existants de recette/programme/profil restent les mêmes.
Le registre est emprunté pour l'opération complète et ses décodages,
puis libéré ; ni la phase ni la recette ne retiennent ses stubs.
Chaque continuation choisit son registre à nouveau. Un registre fermé
explicitement sélectionné reste une erreur, sans repli intégré.

Alternatives : surcharges de tous les terminaux (matrice répétée),
registre stocké sur la phase (durée inutile et choix implicite), wrapper
récursif autour de l'intent (mélange politique/observations). La valeur
optionnelle reprend le contrat du suivi Java, sans nouvelle autorité.
Limite de compatibilité : les anciens appels de constructeurs restent
disponibles, mais l'arité des record patterns change. RGN n'est pas une
release SDK stable ; documenter cette limite. Adapter un choix est O(1),
hors encodage des données, VM, calculs et physique. Les trois références
ci-dessous ont été relues : RAII pour la portée, Linker pour la durée
des stubs et la capture des exceptions, AIP-180 pour distinguer
compatibilités source, transport et sémantique. AIP-180 traite surtout
des APIs réseau ; son application aux records Java est une analogie,
pas une preuve de compatibilité binaire.

Décision P38b.3b.1, avant code : `NavigationBuilder::buildSteeringExecution`
et `continueSteeringExecution` utilisent le registre uniquement dans
`prepareSteeringPhase`. L'exécution conserve modèle/candidat/monde et
valeurs de configuration, pas les fonctions du registre. Emprunter donc
le handle pendant chaque appel complet ; aucune détention longue comme
dans le suivi. Une fermeture après préparation ne retire pas le modèle
physique ; une continuation choisit son registre explicitement.

Ajouter un record C de sélection de phase : registre, recette/programme
optionnels, composition/sélection/gardes ou source à la demande, réponses
fixes optionnelles. Quatre entrées additives couvrent préparer/continuer,
seul/sous profil. Elles empruntent les handles et délèguent aux deux
helpers partagés existants, paramétrés par la référence au registre.
La source d'observation moderne est retenue ; pas d'ajout du vieux tableau
de callbacks au nouveau record. Les anciens symboles restent intégrés.

Refuser les combinaisons incohérentes, pas les ignorer : exactement un
intent ; recette seulement avec composition ; programme explicite
seulement à l'ouverture autonome avec source ; aucun remplacement du
programme ou des réponses physiques en continuation/sous profil.
Les réponses non-programme sont limitées au spring déjà accepté.
Les profils/continuations gardent leurs choix possédés et leurs quotas.

Alternatives : matrice de wrappers par type de recette/mode (surface
répétée), registre ambiant (sélection cachée), capture persistante dans
la phase (dépendance inutile), mélange de deux inputs physiques dans
une seule entrée C (préconditions moins lisibles). Le record et son
adaptation sont O(1) ; conversion de clés, calcul, host/VM et physique
restent séparés, sans gain mesuré annoncé. ABI 11 ne change pas ses
records/signatures précédents. La génération de ce nouveau layout est
locale, puis sa façade Java sera qualifiée sur les appels réels.

Les trois travaux ci-dessous ont été relus pour cette décision : RAII
justifie la portée, Linker la correspondance ABI/durée des stubs, AIP-180
les ajouts sans changer les anciennes entrées. Ils ne prouvent ni les
comptes mémoire ni la sûreté des transitions : tests ciblés requis.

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
