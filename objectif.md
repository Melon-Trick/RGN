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
batch, session, factory/délégation et capture. La [façade publique directe](docs/build.md#public-incremental-query),
commit e32337bdd, consomme maintenant les graphes/batches et vrais solveurs
intégrés. Les [stubs FFM](docs/build.md#incremental-search-ffm) couvrent aussi le
registre et sa capture, mais une déclaration générée n'est pas leur façade.
Le registre public, les captures et choix par couche Java restent à exposer.
P40/T172, le grand DSL et le backlog **17/22** restent ouverts.

#### Sous-lot courant P40c.3 — registre/factory incrémentale Java complète

Consommer les propriétaires existants : IncrementalQuery/NativeIncrementalQuery,
RevisableSearchGraph/IncrementalGraphWire, SearchChanges/NativeSearchChanges,
SearchSourceCallbacks/SearchCallback, SearchWire/IncrementalWire et les services
C de incremental_registry.cpp. Le query owner intégré reste le même quand un
registre est sélectionné ; aucun solveur ou protocole parallèle Java.

Décisions et points d'audit avant code, dans le périmètre délégué :

1. Exposer IncrementalRegistry et IncrementalAlgorithm dans rgn.navigation.search,
   interface publique distincte de wire/ownership. Réutiliser les records de
   limites de registre/délégation et les snapshots statiques réellement communs.
   Ajouter seulement graph/request/limits, propres compteurs de pas/expansions/
   pending, capacité moving-start/refresh et résultat de mutation typé. Ne pas
   déduire les capacités d'une chaîne de caractères ou d'un backend enfant.
2. La factory fournit create/advance/mutate/copy/cancel/destroy avec un état
   distinct par session. Toute création partielle publiée est retirée une fois,
   même si son report échoue. Contenir Throwable dans chaque upcall ; conserver
   diagnostic par session et diagnostic de retirement séparés. Fermer un registre
   encore retenu refuse et conserve stubs/userdata ; aucune libération anticipée.
3. Le contexte emprunté réutilise SearchCallback pour travail/scratch/vues. Le
   workspace garde sa lease jusqu'au retirement ; le scratch expire au retour.
   Exposer présence/bornes/arcs orientés, index de changedState et remainingSteps
   via les services C, sans copie de graphe ou batch. Vues/sinks/consumers expirent
   et les références d'un callback parent sont suspendues pendant le callback
   consumer ; aucun contournement d'une requête récursive.
4. Exposer la délégation native complète (create/read/advance/mutate/copy/cancel/
   release) dans le même owner/grant/workspace/slice. Les mutations emploient les
   candidats du callback courant ; aucun open indépendant pour un enfant. Les
   compteurs propres excluent les délégués. Honorer l'adoption irréversible de
   l'enfant et les échecs terminaux C sans inventer rollback ou retry Java.
5. Auditer SearchAlgorithmWire.Slots/Diagnostic, son workspace/consumer/path sink
   et NativeSearchRegistry avant extension. Mutualiser les mécanismes génériques
   réellement communs (slots bornés, causes, leases/publication) au lieu de copier
   tout le protocole statique ou de caster des State incompatibles. Garder les
   calculs/adaptations des deux familles distincts. Pas de framework générique
   ajouté pour un simple helper, pas de façade public placeholder.
6. Raccorder le registre à NativeIncrementalQuery avec pin de callbacks et
   diagnostic effectif pour chaque opération/close ; la mutation conserve les
   règles de source candidate du propriétaire actuel. Une copie est complète
   ou vide sous les caps existants, y compris pour un résultat custom malformé.

Alternatives écartées : factory limitée à un enum ou au seul create, adaptation
Java recodant LPA*/D* Lite/D*, enfant à grant indépendant, tableaux de changements
copiés par callback, fermeture devinée après refus, compteurs propres incluant
les enfants, ou copie intégrale du runtime statique. Les caps logiques n'incluent
ni heap/RSS ni travail/allocations arbitraires de l'hôte ; ces limites doivent
rester explicites dans l'API et les rapports.

Sources primaires relues le 11 novembre (au moins trois travaux indépendants) :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/upcalls, exceptions et lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable et moving-start),
[guide OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)
(header unique ; même écosystème qu'Oracle).
Le protocole RGN est notre déduction de ces travaux et de l'audit du
[contrat C](docs/kernel.md#incremental-registry-transport), pas une garantie
apportée par une source aux callbacks ou quotas de notre code.

#### Validation attendue et prochaine action

Auditer les mécanismes statiques puis implémenter la factory/délégation et son
registre direct. Inscrire le scope dans tools/test/DEVELOPMENT.md avant tests.
Cinq catégories publiques : composition, contracts, resources, ownership,
publication. Exercer les vrais LPA*/D* Lite/D*, update/reanchor/refresh, enfants
imbriqués, mutation contradictoire, capabilities, slots/leases/token expirés,
grants exacts et copies invalides. Régressions directes : les cinq
IncrementalQueryContract, cinq IncrementalFfmContract, cinq SearchRegistryContract
et cinq SearchDelegationContract ; adapter seulement si un owner partagé
supplémentaire est effectivement modifié. Compiler Java hors ligne Windows/Linux
avec les mêmes outils/arbres/FFM et bibliothèques ; aucun rebuild natif sans
changement C++, campagne globale ou nouvelle copie SDK.

Après qualification : archiver contexte/choix/preuves/limites dans docs/,
commiter/pousser l'unité puis remplacer ce sous-lot. La capture du registre dans
les contextes Java, les clés commun/profil/requête et leurs parcours physiques
Ground/Volume/mixte restent requis pour P40c et constitueront la suite ; le
registre direct seul ne les ferme pas. Le noyau C++ reste la source du DSL.
