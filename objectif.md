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

#### Décision P39.1 — socle de requête statique, avant code

L'inventaire confirme deux contrats natifs distincts. Avant de transporter
les factories de SearchRegistry, exposer leur objet de résultat réel :
SearchQuery, son SearchSpace emprunté, WorkBudget original, avance par tranches,
annulation, rapport et copie atomique. Une requête C générique n'est pas un
moteur parallèle : elle possède ces mêmes objets natifs et les adapte.
Cette fondation ne qualifie ni l'enregistrement de factory, ni son raccord
aux contextes/profils, ni la façade Java ; P39 reste ouvert après ce socle.

Ajouter une description C de source (révision constante, evaluate, expand,
exhaustion), des DTO fermés préservant les statuts natifs, et un owner C de
requête. La stratégie est une clé bornée, pas un nouvel enum de choix. Les
services d'émission, crédits et scratch utilisent un jeton d'emprunt valide
uniquement dans le callback, sur son thread. Le scratch est un arena local
sur la ressource native déjà bornée ; sa destruction précède le retour au
solveur. Les refus ignorés restent latched. L'émission transmet le sink
natif, sans collecteur/graphe supplémentaire. Un second appel après refus
du sink est invalide ; une énumération tronquée n'autorise pas noPath.

L'owner garde la description et son userdata emprunté jusqu'à fermeture ;
le futur Java devra conserver leurs stubs/racines. Révision et exhaustion
restent des métadonnées constantes, non lançables comme recherches. Les
exceptions C++ dans les callbacks sont contenues. Aucun callback ne peut
réentrer une API d'owner ; ses seuls services synchrones sont autorisés.
Les statuts de résultat ne masquent pas frontier/state limits en noPath.

La copie de chemin est native puis convertie dans la mémoire du demandeur,
après succès complet. Un plafond explicite maximumOutputBytes borne son
staging distinct du workspace ; il n'agrandit aucun grant. Adaptation de
métadonnées O(1), encodage de K octets de clé O(K), copie de P étapes O(P)
temps et O(P) temporaire. Graphes hôtes, calcul/source, VM, metadata des
allocateurs et contrôleurs fixes restent distincts des comptes payload.
Aucun gain mesuré annoncé et aucune promesse de borne du temps d'un callback.

Alternatives : callback de score seul (ne représente pas SearchQuery),
réimplémentation Java d'A* (interdite), copie du graphe par requête (mémoire),
plan/navigation parallèle (propriétaires concurrents), vtable arbitraire
avant de disposer des sources/résultats transportables (contrat incomplet).
Le protocole de factory complet et l'incrémental seront raccordés à ces
propriétaires ; ne pas déclarer ces obligations closes par le socle direct.

Sources indépendantes relues pour cette décision :

- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  objet de solveur distinct de son problème, reprise de solve sur problème
  inchangé et terminaison explicite ; ses planners continus ne prouvent
  pas la sémantique de nos IDs/coûts discrets.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  distinction graphe/heuristique/visiteurs et exigences sur les coûts ;
  référence de contrat, aucune source ni dépendance reprise.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  layouts ABI, stubs valides pendant tout usage et exceptions contenues.
- [Koenig, Likhachev et Furcy, LPA*](https://idm-lab.org/bib/abstracts/Koen04a.html) :
  réutilisation d'état pour une série de problèmes proches ; motive la
  distinction avec le cycle statique, pas un nouveau solveur incrémental.

Validation du socle : cinq catégories C ciblées (search, validity,
resources, ownership, publication), plus les seuls contrats natifs
A*/Dijkstra existants comme régressions. Construire les cibles concernées
dans les arbres existants des deux OS. Ne pas lancer de campagne générale.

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
