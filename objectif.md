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
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P40 — Registre de réparation extensible C/Java

#### Lot courant — P40b — Factories et délégation natives

U05/U07/U25 demandent les stratégies incrémentales personnalisées dans les mêmes
chaînes C++ et Java, sous quotas. T15 conserve IDs stables, graphes/changements
immuables partagés, sessions isolées, grants explicites et refus de remesh sans
mapping. Les trois solveurs LPA*/D* Lite/D* existent ; ne pas les recopier.

Le [service C de sessions révisables](docs/kernel.md#incremental-query-transport)
est maintenant une dépendance qualifiée, commit c1344d2a2. Ses décisions,
alternatives/sources et preuves sont archivées dans docs/architecture.md,
docs/kernel.md et docs/build.md. Il expose graphes, batches et sessions intégrées,
pas encore les factories incrémentales personnalisées, leur délégation ou la
façade Java de cette surface. P40, T172 et le backlog **17/22** restent ouverts.
Le [statique par couche](docs/kernel.md#java-search-layers) garde son contrat.

#### État constaté et frontière à préserver

- planning/incremental_search.h définit IncrementalSearchRegistry::add/create,
  IncrementalSearchFactory et IncrementalSearchSession. planning/search_graph.h
  possède RevisableSearchGraph/SearchChangeSet. Les owners restent canoniques.
- transport/incremental_query.cpp possède le graphe C, les budgets d'épisodes
  et la session. Son Open choisit encore le registre intégré ; il ne faut pas
  recopier son protocole de grants dans une factory concurrente.
- transport/search_query.h/cpp possède SourceScope, tokens, travail/scratch et
  conversion des rapports partagés. search_registry.cpp/search_delegation.cpp
  exposent le statique : ne réutiliser que les mécanismes compatibles, sans
  rabattre graphe révisable/entrants/changements sur SearchSpace.
- captureNavigationContext injecte toujours un IncrementalSearchRegistry intégré,
  de même que les entrées historiques d'incremental_navigation.cpp. Java expose
  encore l'enum IncrementalStrategy. Les profils de données ne possèdent pas de
  callbacks ; les contextes/session doivent en conserver les vrais owners.

#### Prochaine action concrète

1. Auditer la factory/session C++, les vues nécessaires sur graphe/batch et les
   ponts de callbacks/délégation statiques. Documenter décision, alternatives,
   limites et au moins trois sources primaires indépendantes avant code. Contrat
   de création, rapport, advance, update, reanchor, refresh, cancel, copie et
   retirement explicite ; distinguer prévalidation refusée/épisode accepté
   échoué. Aucune nouvelle approbation d'architecture n'est requise.
2. Exposer le registre de factories et les vues synchrones du graphe/batch sous
   les WorkContext/PMR existants. Enregistrements, clés, callbacks, workspace,
   bytes temporaires/retirés et limites d'imbrication doivent être publics et
   vérifiables ; refus latched et causes par session. Toute réutilisation doit
   préserver l'identité, durée, capacité et orientation des arcs. Les méthodes
   non supportées restent RequiresRestart, jamais une réussite simulée.
3. Prévoir une vraie délégation vers LPA*/D* Lite/D* pour des factories Java
   composables sans réécrire les solveurs. Ne pas appeler rgnIncrementalOpen
   depuis la factory comme un enfant indépendant : cela créerait un autre
   budget/owner/compte de workspace. Conserver le même grant d'épisode, graphe,
   PMR et tranches ; pas de limite renouvelée, de retry ou fallback caché.
   Qualifier les chemins intégrés et personnalisés réellement réparables.
4. Injecter ensuite le registre sélectionné dans le contexte/builder commun,
   sans casser les entrées intégrées ni copier providers/graphes par agent.
   Les clés de réparation doivent rejoindre le résolveur canonique et les trois
   rôles de configuration, distincts du choix statique et des permissions
   externes. Ne jamais renouveler l'autorité de mouvement lors d'une réparation.
5. Générer les stubs/layouts strictement nécessaires et la façade Java complète
   de ce contrat : upcalls retenus, erreurs de session/retirement séparées,
   snapshots possédés et vues empruntées. Contrôler aussi le plafond du fichier
   d'arguments jextract Windows avec les groupes existants. Aucun algorithme
   natif ne doit être copié en Java ni une API factice annoncer une capacité.
6. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. Trois à cinq
   catégories : composition/réparation effective, contrats/capacités/révisions,
   ressources et tranches, ownership/confinement, publication atomique. Les lots
   de capture Java doivent employer les drivers physiques Ground/Volume/mixte
   existants jusqu'aux commandes/reçus et conserver les refus de collision.
   Régressions directes seulement, Windows/Linux, mêmes arbres/outils locaux.
   Si C/C++ change : formatter épinglé write/check et audit naming ciblé avec
   compdb existante, fichiers non parsés signalés. Une surface C verte n'annonce
   ni son binding Java ni ses consommateurs physiques terminés.
7. Archiver les unités cohérentes dans docs/, commit/push segmentés, puis
   remplacer le bloc courant quand P40 est démontré complet. Poursuivre les
   autres écarts T172 et les cinq obligations globales sans réduire la cible.

#### Sources initiales à relire et compléter

- [Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) :
  prédécesseurs/successeurs, réparation et hypothèses, pas une spécification FFM.
- [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
  Arena/MemorySegment : un seul écosystème pour ABI, upcalls, scopes et confinement.
- [C++ Core Guidelines R.1/I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  ownership/contrats explicites ; analogie à qualifier au transport C/Java.

Ces références et les archives statiques orientent l'audit ; elles ne prouvent
pas encore le contrat incrémental de factory/délégation à choisir.

#### Contraintes et continuité

ABI 11 additive, C++ autoritatif, runtime indépendant du Studio/profilage/hôte.
Distinguer work natif, grantWork, PMR/scratch, wire, VM/hôte/allocateur : aucune
promesse RSS déduite des bytes logiques. Budgets/refus/causes ne se partagent pas
implicitement entre agents. Conserver snapshots, changements et durée des
upcalls jusqu'au bon retirement. Pas de nouvelle copie SDK, campagne globale,
cache/profil runtime implicite ou document de dette parallèle.
L'édition utilisateur docs/edgn/steering.txt reste hors modifications et index.
