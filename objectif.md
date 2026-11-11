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

### Action courante — P40c — Bindings Java incrémentaux complets

#### Contexte et résultat requis

U05/U07/U19/U25 demandent le même contrôle dans les chaînes C++ et Java, avec
calcul natif, stratégies enregistrables et budgets publics. Le [transport C par
couche](docs/kernel.md#repair-layer-transport) complète les services C de graphe,
batch, session, factory/délégation et capture. Le [protocole FFM généré](docs/build.md#incremental-search-ffm),
commit f5fb289bb, est qualifié ; son détail et ses preuves sont archivés dans docs/.
Le registre public, les captures et choix par couche Java restent à exposer.
P40/T172, le grand DSL et le backlog **17/22** restent ouverts.

#### Sous-lot courant P40c.2 — graphe, batch et session Java publique

Exposer dans rgn.navigation.search les contrats RevisableSearchGraph,
SearchChanges et IncrementalQuery. Réutiliser Availability/Context/Phase/Step/
Statistics/TransportLimits existants plutôt qu'un second vocabulaire. Les
records incrémentaux ajoutent requête initial/terminal/révision, limites de
scratch/changedStates, graph revision, épisode, travail total/grant, pending,
capacités et dispositions de mutation. Aucun nouveau solveur Java.

Décisions avant code, dans le périmètre délégué :

1. Le graphe fournit présence, arcs entrants/sortants gardant leur orientation
   d'origine et estimation pour deux IDs. Métadonnées révision/exhaustion et
   callbacks suivent les mêmes contrats que SearchSpace. Mutualiser leur
   confinement, cause d'erreur, encodage de révision et contexte scratch/travail
   existants ; garder les calculs de source et l'adaptation wire distincts.
2. SearchChanges possède un batch natif immutable partagé, créé depuis les IDs
   sous caps explicites (input count/bytes, retained bytes, work et wire). Les
   tris/déduplications sont natifs ; les refus ne publient aucun handle. Son
   accès/close reste confiné. Les updates natifs partagent/consomment le batch ;
   l'appelant peut fermer son handle après retour, pas pendant l'appel.
3. IncrementalQuery possède un handle et retient le graphe courant et ses stubs.
   update prépare une nouvelle arena/source, n'échange l'owner qu'après adoption
   native et libère sinon le candidat. Avant entrée, une erreur de conversion
   conserve les anciens compteurs/phase. Si l'appel natif lève après entrée,
   conserver les deux sources incertaines jusqu'à destruction ; aucun retry.
   Les mutations exigent révision et nouveau grant explicites. LPA* refuse
   moving-start ; aucun restart/replan/grant implicite pour masquer ce refus.
4. Lire et copier des valeurs possédées sous les mêmes caps wire/path/output.
   Réutiliser les conversions SearchWire ; copier la liste de résultats seulement
   après succès complet. Un refus conserve les sorties publiques vides. Les
   exceptions restent contenues dans chaque upcall et consultables après close.
5. Séparer interface publique, wire et ownership dans les familles existantes.
   La requête intégrée précède le raccord custom ; préparer ses owners pour le
   registre sans dupliquer le protocole statique ni ajouter de façade factice.
   Le lot suivant raccordera factory complète/délégation, capture puis clés
   commun/profil/requête et parcours physiques. Aucun de ces besoins n'est clos
   par les seuls graphes/sessions intégrés.

Alternatives écartées : copier les algorithmes en Java, réutiliser SearchSpace
sans arcs entrants ni révision de graphe, trier/copier chaque batch par session,
réouvrir une requête au changement de monde, fermer les stubs d'un graphe encore
retenu, ou exposer MemorySegment comme handle public. Les caps logiques ne
promettent pas de borne RSS/heap ni de délai de callback hôte. IDs/actions gardent
leurs bits uint64 ; longueurs/grants utilisent les longs Java non négatifs.

Sources primaires relues le 11 novembre (au moins trois travaux indépendants) :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/upcalls et exceptions),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(identités de graphe, état révisable et moving-start),
[guide OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)
(déclarations depuis header ; même écosystème qu'Oracle).
Les DTO/caps/lifetimes exacts sont nos déductions du code C et de ces sources,
pas des garanties apportées par un article à notre transport.

#### Validation attendue et prochaine action

Implémenter le graphe/batch/session intégrés en auditant SearchCallback,
SearchSourceWire, SearchWire et NativeSearchQuery avant extension. Compiler
Java main/bindingContract hors ligne avec les outils et sorties FFM existants.
Cinq catégories publiques ciblées : search, contracts, resources, ownership,
publication. Régressions directes : cinq IncrementalFfmContract, cinq
SearchQueryContract et cinq SearchFfmContract après mutualisation des callbacks.
Windows/Linux, mêmes arbres/bibliothèques ; pas de rebuild natif sans changement
C++, campagne globale, téléchargement ni copie de package. Inscrire le scope
dans tools/test/DEVELOPMENT.md avant les tests. Documenter résultats/limites dans
docs/, commiter l'unité puis remplacer ce sous-lot par le raccord custom suivant.
