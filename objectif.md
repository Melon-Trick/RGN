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

#### Contexte et résultat visé

U05/U25 exigent les stratégies incrémentales personnalisées dans les mêmes
chaînes que les solveurs intégrés, définies en C++ puis exposées en Java.
Les contrats approuvés T15 gardent les IDs stables, changements immuables,
sessions isolées sous quotas et grants explicites. Les trois modes intégrés
LPA*/D* Lite/D* ne sont pas à réimplémenter dans les bindings.

Le [contrat statique par couche](docs/kernel.md#java-search-layers) est désormais
une dépendance qualifiée ; décisions, alternatives et résultats de P39.4b.2
sont archivés dans docs/architecture.md, docs/kernel.md et docs/build.md.
Ce socle n'expose pas le registre incrémental personnalisé. Le tableau de
[couverture](docs/build.md#binding-contract-coverage) et remaining.md gardent
cet écart, le catalogue autonome et les autres obligations du grand DSL.
Le compteur global reste **17/22** ; aucune fermeture globale n'est déduite.

#### État constaté et frontière à préserver

- modules/rgn-kernel/include/rgn/planning/incremental_search.h définit déjà
  IncrementalSearchRegistry, factories et sessions. search_graph.h possède
  le contrat du graphe révisable ; les propriétaires existants restent canoniques.
- transport/navigation_context.cpp::captureNavigationContext injecte encore
  un IncrementalSearchRegistry intégré systématique ; incremental_navigation.cpp
  crée aussi son registre intégré pour les entrées historiques. Aucun handle
  public de registre incrémental n'est trouvé dans l'en-tête C actuel.
- Java expose IncrementalStrategy et les sessions intégrées. Cette enum fermée
  ne remplace ni une clé ouverte ni une factory. Ne pas réutiliser le protocole
  statique si cela perd prédécesseurs, révisions, changements ou opérations
  de réparation/reanchor/refresh. Documenter les capacités non substituables.

#### Prochaine action concrète

1. Auditer incremental_search.h/search_graph.h, leurs implémentations et tests,
   NavigationBuilder/NavigationSession et leurs consommateurs C/Java. Inventorier
   les opérations, ownerships, unités/caps, identités et refus effectivement
   disponibles avant de choisir un DTO. Relire les sources primaires ; consigner
   décision, alternatives, limites et au moins trois travaux indépendants avant
   code. Aucune nouvelle approbation d'architecture n'est requise.
2. Définir puis implémenter le transport minimal complet du registre, de la
   factory/session et des vues nécessaires sur le graphe/changements. Réutiliser
   les sessions natives, les grants et PMR existants ; callbacks bornés et empruntés,
   retirement explicite, erreurs/causes séparées. Pas de copie de LPA*/D* Lite/D*,
   second moteur, propriété concurrente, fallback, reset de budget ou retry caché.
3. Générer les seuls symboles/layouts nécessaires avec les outils épinglés,
   exposer la façade Java et la rétention dans le contexte commun. Les profils
   restent des données ; les clés doivent rejoindre le résolveur canonique.
   Préserver les entrées intégrées et distinguer les permissions externes des
   grants internes de dérivation. Les graphes/snapshots ne deviennent pas du
   mouvement autorisé et un remesh sans mapping exige toujours un redémarrage.
4. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. Qualifier
   trois à cinq catégories utiles : composition/capacités et réparation réelle,
   contrats/révisions, ressources/tranches, ownership/confinement, publication
   atomique et refus physiques. Employer les drivers Ground/Volume/mixte
   existants et des factories réellement fonctionnelles, avec régressions directes
   seulement. Windows/Linux, mêmes arbres, pas de nouvelle campagne globale.
   Si C/C++ change : formatter épinglé write/check et naming ciblé, compdb existants,
   fichiers non parsés signalés. Ne pas annoncer un registre Java sur la seule
   base d'un transport C vert ou de callbacks qui ne font que refuser.
5. Archiver chaque unité cohérente dans docs/, commit/push segmentés, puis
   remplacer le bloc courant quand P40 est démontré complet. Ensuite poursuivre
   les autres écarts T172 et les cinq obligations globales sans réduire la cible.

#### Sources initiales à relire

- [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
  Arena/MemorySegment : un seul écosystème pour ABI, upcalls, scopes et confinement.
- [Boost Graph concepts](https://www.boost.org/doc/libs/latest/libs/graph/doc/graph_concepts.html) :
  interfaces graphe, stabilité et mutabilité, sans importer ses garanties dans RGN.
- [Koenig/Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) :
  modèle de réparation et hypothèses ; ce n'est pas une spécification FFM.
- [C++ Core Guidelines R.1/I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  ownership et contrats explicites ; analogie à qualifier à notre frontière.

Ces références orientent l'audit ; elles ne valent pas décision déjà qualifiée.

#### Contraintes et continuité

ABI 11 additive et contrats C++ autoritatifs. Runtime indépendant des hôtes,
Studio et profilage. Les mesures wire/PMR/VM/hôte ont des périmètres distincts ;
pas de promesse RSS déduite de bytes logiques. Configurations immuables, aucune
publication partielle et aucun renouvellement implicite d'une autorité engagée.
Conserver les refus latched et les causes de callback du bon propriétaire.
Réutiliser les arbres/outils/caches existants, borner les sorties explicitement
optées et ne pas créer de copie SDK sur échec. Aucun nouveau journal de dette.
L'édition utilisateur docs/edgn/steering.txt reste hors modifications et index.
