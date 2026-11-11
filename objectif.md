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

### Action courante — P39 — extensions des registres de recherche C/Java

#### Contexte et résultat visé

U05 et U25 imposent les stratégies enregistrables et les vrais bindings des
services natifs ; un enum Java de modes intégrés ne couvre pas ce contrat.
Le [tableau de couverture](docs/build.md#binding-contract-coverage) garde
cet écart ouvert. Le backlog reste **17/22** ; ne pas le réduire aux seuls
parcours déjà qualifiés. Les résultats du registre de steering sont archivés
avec leurs preuves dans [docs/](docs/build.md#java-registered-steering-phases).

État constaté avant choix : SearchRegistry::add retient une SearchFactory
qui crée un SearchQuery possédant son état. SearchSpace fournit evaluate,
expand et une énumération complète via SearchTransitionSink ; WorkContext
porte les crédits et ressources. IncrementalSearchRegistry crée une session
possédée sur des graphes immuables et révisables, avec updates, réancrage,
rapports et copie. Ce sont deux contrats différents, à composer sans les
confondre avec un callback de score ou une simple heuristique.

Le transport navigation_context.cpp construit encore ses registres intégrés
aux lignes de setup ; navigation.cpp possède aussi un SearchRegistry local.
Java SearchStrategy et IncrementalStrategy restent des ensembles fermés.
Le noyau possède déjà des contextes capturés et des owners de requêtes :
réutiliser leurs durées de vie au lieu d'ajouter un moteur ou runner Java.

#### Prochaine action concrète

1. Inventorier les créations et consommations des registres statiques et
   incrémentaux dans kernel, transport, contextes, profils et sessions.
   Lire SearchQuery/SearchSpace et les graphes revisables, la mémoire,
   les annulations et les copies avant de proposer un format C.
   Identifier les types d'état que l'extension doit posséder ; distinguer
   la durée du registre de celle d'une requête/session déjà créée.
2. Relire au moins trois sources primaires indépendantes pertinentes
   sur interfaces de solveurs, callbacks FFI et mises à jour incrémentales.
   Documenter dans ce fichier le contrat retenu, alternatives, limites,
   compatibilités et complexités avant code. Les trois références de base
   ci-dessous ne remplacent pas l'étude du contrat de recherche.
3. Exposer de vraies extensions substituables du registre C++ dans le
   transport et les chaînes existantes, puis leur façade Java typée.
   Un choix par clé doit rejoindre les mêmes providers et validations
   physiques. Pas de copie d'un algorithme intégré en Java, de second
   résolveur, d'unique callback de score présenté comme un solveur complet,
   de registre global ou de contournement d'admission.
4. Qualifier trois à cinq catégories du composant modifié et ses seules
   régressions directes sur Windows/Linux : création/recherche réelle,
   révisions/énumération complète, propriétaires/confinement/réentrance,
   crédits/mémoire, résultats et refus physiques. Les sessions gardent
   leurs snapshots, IDs et grants ; aucun remesh sans correspondance
   ne devient une réparation implicite. Consommer les arbres existants.
5. Mettre à jour tools/test/DEVELOPMENT.md avec le scope exact avant les
   validations ; formatter et auditer les unités C++ modifiées avec les
   bases existantes. Archiver les preuves dans docs/, commiter/pousser
   les unités cohérentes, puis remplacer cette action sans journal clos.

#### Contraintes et sources initiales

Architecture déléguée : pas de nouvelle demande d'approbation par étape.
Les données de mouvements restent chez l'hôte. Les sources de géométrie,
les programmes, la résolution de configuration et l'autorité observée
restent les mêmes propriétaires. Une factory doit transférer ou partager
ce que son query garde après la destruction du registre. La fermeture
ne peut supprimer des stubs encore appelables. Une exception ne traverse
jamais la frontière FFI ; les causes restent propres à l'opération.

Aucun choix de représentation du futur registre C n'est encore arrêté.
Les références ci-dessous donnent des contraintes, pas une implémentation
ou une preuve de sûreté des solveurs :

- [Core Guidelines, interfaces et RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  portée et possession des ressources, distinctes de leur simple accès.
- [Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI, durées des upcalls, confinement et exceptions à contenir.
- [Google AIP-180](https://google.aip.dev/180) : compatibilités source,
  transport et sémantique ; analogie à borner, car ses exemples sont réseau.
