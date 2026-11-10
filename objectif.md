# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps hôte, mouvements sélectionnés, routing/réparation,
smoothing ordonné, steering/gardes/axes, évitement, reprise, limites et ouverture
agent/monde/but. U04/U07 gardent configuration commune/par profil et quotas
publics ; U20 garde mouvements et requêtes physiques chez l'hôte. Java expose
ces contrats natifs ; aucune navigation, décision physique ou stratégie copiée.

Les propriétaires documentaires décrivent le contrat présent :
[profils/suivi](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé C++](docs/kernel.md#native-navigation-context),
[reprise](docs/kernel.md#native-recovery-policy),
[suffixe engagé](docs/kernel.md#engaged-phase-retarget),
[requête après arrêt](docs/kernel.md#explicit-navigation-restart),
[owners de transport](docs/architecture.md#native-context-transport) et
[preuves C du contexte/requête](docs/build.md#native-context-transport).
Le grand chaînage complet, sa parité et le produit entier restent l'objectif.
remaining.md reste 17/22 ; une tranche ne ferme pas les cinq obligations larges.

### Action courante — P36d2 — chaîne Java des contextes/requêtes natifs

#### Problème à résoudre

Le kernel et le transport C ont de vrais NavigationContext/AgentPlanRequest
partageant le setup Ground/Volume. Le nouveau transport n'est pas encore inclus
par la génération FFM ni exposé par une façade Java. Il faut composer le profil,
le corps, les mondes courant/planning, le départ et le but dans ces mêmes owners,
puis ouvrir leurs plans/sessions existants, avec diagnostic et durée de vie exacts.
Ne pas présenter ces capacités comme livrées en Java avant leurs vrais tests JVM.

Le contexte C emprunte le sampler Ground pendant toutes ses dépendances, mais
classify Volume seulement pendant la création. La requête copie le profil natif
et les états, possède ses adaptateurs, emprunte les callbacks/user des mondes.
Le contexte refuse fermeture sous requête ; une requête refuse mutation/fermeture
sous plan dépendant. Les ouvertures répétées ont des grants et solveurs distincts.
Ces invariants protègent les futurs stubs ; aucun owner natif ne prolonge une
arena Java automatiquement. Les valeurs C++ restent l'autorité du DSL.

#### Prochaine action concrète

1. Auditer navigation_context.cpp, ses prototypes et les owners Java existants :
   NativePlan/NativeSession, ProfileAccess, HostCallbacks, limites de wire et
   arenas des autres owners. Définir une façade fluide organisée par famille,
   jamais des handles publics. Garder choix, configs, quotas et erreurs natifs.
   Le profil peut être fermé après usingProfile : le setter doit réellement
   transmettre/copier le snapshot C++, pas retenir son seul wrapper Java fermé.
2. Réexaminer au moins trois sources primaires indépendantes pertinentes avant
   code : ownership C++, FFM JDK25/Arena/Linker, publication après erreur. Les
   sources de P36d1 sont dans docs/architecture.md#native-context-transport ;
   confronter les détails JVM à la documentation réelle. Écrire ici décisions,
   alternatives, limites et coûts avant implémentation, sans nouvelle approbation.
3. Prévoir les racines Java fortes des ressources empruntées : un plan/session
   retient la requête/contexte tant que le natif peut appeler leurs stubs. Une
   fermeture refusée ne ferme aucune arena. Mauvais thread et callbacks ne
   doivent pas invalider un owner. Les erreurs de callbacks doivent remonter
   depuis sampler, planning et courant, sans contaminer les requêtes suivantes.
4. Borner le wire de setup/ouvrant séparément du payload natif. Les setters in/
   planning répétables ne doivent pas accumuler des stubs dans une arena jusqu'à
   destruction : préparer une acquisition remplaçante, la publier après succès C
   puis retirer l'ancienne, ou un mécanisme existant équivalent prouvé. Refus
   natif garde les anciennes entrées et libère les nouvelles acquisitions.
   Réutiliser les mécanismes techniques présents, pas un framework de leases.
5. Ajouter les signatures à la liste jextract et générer avec la distribution
   épinglée locale. Mettre à jour la sonde C/Java de layouts pour les nouveaux
   records/offsets ; vérifier version et refus ABI sans élargir le numéro pour
   des fonctions additives. Les layouts antérieurs restent inchangés.
6. Raccorder les deux terminaux statique/réparable aux NativePlan/NavigationSession
   existants, avec callbacks et rapports réellement natifs. Qualifier Ground et
   Volume, même profil et ses snapshots principal/réparation. Refuser les
   capacités pas encore exposées (orientation/afterStop du nouveau contexte)
   sans les simuler ou les retirer du backlog. Le contexte mixte reste à raccorder.
7. Avant tests, définir trois à cinq catégories JVM ciblées dans
   tools/test/DEVELOPMENT.md : valeurs/configuration, ressources/durées, parcours
   et reçus, budgets, refus/versions. Cas importants : profil fermé avant open,
   deux plans sur un setup, fermetures/mutations refusées, callbacks réentrants et
   exceptions, mauvais thread, setters répétés, erreur de wire, grant exact/moins
   un, arrivée Ground/Volume × plan/session par intégration des commandes natives.
   Rejouer les cinq C du contexte et les régressions directes seulement, deux OS.
8. Réutiliser les arbres, jextract et JDK existants, sans nouvelle copie SDK ni
   sortie disque de runtime. Formatter C++ --write puis --check ; format Java
   cohérent, imports seuls pour les types qualifiés ; auditer le nommage des unités
   changées et préciser les branches non parsées. Retirer les chemins réellement
   remplacés avec leurs consommateurs/builds/tests ; les APIs encore utilisées
   ne deviennent pas mortes par simple ajout d'un owner.

#### Décision avant code — P36d2

L'audit trouve NativePlan/NativeNavigationSession, ProfileAccess et les adaptateurs
GroundHostWire/VolumeHostWire déjà utilisés. Les réutiliser. Le seul allocator
borné actuel (SteeringWire) mélange aussi les clés/arbres de steering ; la nouvelle
conversion n'en dépendra pas pour un simple comptage de payload.

- D1 : contrats publics sous navigation.context : NavigationContext, requête
  AgentPlanRequest fluide et leurs valeurs de setup/monde/quota/rapport. Types de
  géométrie, profil, états et validateurs existants réutilisés ; implémentations
  sous internal.runtime.context et conversion sous internal.transport.context.
  Les records C sont générés depuis les signatures existantes, jamais recopiés.
- D2 : chaque setter appelle son owner C. usingProfile emprunte ProfileAccess,
  transmet le snapshot puis libère l'emprunt ; aucun wrapper de profil fermé
  retenu. in/planning préparent chacun une arena de stub remplaçante, publient
  seulement après succès C et ferment l'ancienne ; refus ferme la remplaçante.
  Deux emplacements au maximum, sans liste de stubs historiques ni GC comme protocole.
- D3 : un plan retient explicitement la requête Java ; celle-ci retient le
  contexte. La racine du plan est retirée seulement après destruction C réussie.
  Réutiliser NativePlan/NativeNavigationSession avec cette racine et le sink de
  callbacks existant. Le sink de requête a au plus un parent (sampler du contexte)
  pour remonter les exceptions et effacer les deux niveaux avant chaque appel.
  Le confinement et CallGuard C restent la barrière finale de réentrance ; une
  fermeture refusée garde toutes les arenas valides. Aucun second contrôleur.
- D4 : payload de conversion compté par un petit SegmentAllocator local à la
  famille, partagé par ses encodeurs contexte/requête. maximumWireBytes est public,
  distinct des quotas C natifs. Les octets logiques des records/arrays sont comptés,
  pas le padding/metadata VM ou la mémoire machine des stubs JDK. Le nombre de
  stubs retenus est structurellement borné ; les contrôles fixes de NativePlan/
  NativeNavigationSession gardent leur compte existant séparé. Zéro reste zéro.
- D5 : génération jextract locale épinglée, whitelist des nouvelles signatures,
  probe C/Java étendue aux tailles/alignements/offsets des nouveaux records. Pas
  de changement des layouts existants ni du numéro ABI pour ces seules additions.
  Les contextes orientés/mixtes et afterStop demeurent des écarts explicitement
  ouverts ; les nouveaux terminaux n'inventent aucune capacité manquante.

Temps/mémoire : O(T) encodage triangles ou O(V) variantes une fois au setup,
aucune copie de géométrie/profil par ouverture. Setters et racines O(1), au plus
ancien+nouveau stub lors d'un remplacement ; coûts d'upcall/JDK/host exclus et
aucune affirmation RSS/CPU. Les ouvertures exécutent les solveurs natifs sous
leurs grants explicites ; le payload Java ne relève pas le budget de recherche.

Alternatives écartées : mini-planner Java, conserver un wrapper de profil au lieu
du snapshot, arena globale, GC pour autoriser les callbacks, accumulation de
stubs à chaque setter, nouveau NativePlan/session, réutiliser les clés de steering
pour limiter des octets de géométrie. Les racines et scopes remplacent un nouveau
framework de leases, sans changer le protocole C de fermeture sous dépendance.

Sources primaires consultées le 10 novembre 2026 (trois travaux indépendants) :

1. [Oracle/OpenJDK, Arena JDK25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
   et [Linker JDK25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
   confinement, invalidation à close et durée des stubs upcall. Ces deux pages
   constituent une seule source ; elles ne bornent pas les allocations de RGN.
2. [C++ Core Guidelines R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner) :
   ownership effectivement partagé et distinction de pointeur emprunté ; un
   propriétaire C++ ne conserve pas automatiquement une arena Java.
3. [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   invariants conservés après refus et publication d'une acquisition remplaçante.
   Aucun rollback d'effet physique n'est déduit de ce principe.

Cinq catégories JVM avant tests : values, ownership, journeys, resources, epochs.
Les deux domaines et deux terminaux sont exercés ; ancienne et nouvelle API
NativePlan/session en régression directe, layout/ABI et cinq contrats C du contexte.
Pas de campagne globale Studio/Paper, ni nouveau paquet/copieur de SDK.

#### Frontières à conserver

- C++ définit les chaînes et compose les algorithmes. Java transporte les valeurs
  et ressources, sans nouvelle politique de routing/recovery ou contrôle physique.
- Contexte partagé immuable ne signifie pas état d'agent partagé. Source géométrique,
  corps, monde courant et snapshot gardent leurs capacités/révisions et leurs
  durées. Un monde publié par une session n'est pas un nouveau snapshot implicite.
- Une seule autorité. Planning, annulation, fermeture et corps libre ne sont pas
  un reçu d'arrêt. Nouvelle admission et grants sont explicites ; jamais de reuse
  d'ordinals après remesh sans mapping, de retry ou de grant renouvelé implicitement.
- Following/recovery/afterStop, capacités poses/événements/passivité/coordination
  et évitement protégé restent dans le produit et leurs contrats natifs. Un refus
  du transport actuel n'est pas leur qualification. Walk/jump/dash restent des
  descriptions hôtes, pas des comportements du kernel ou des algorithmes Java.
- Commenter chaque optimisation avec tailles, temps, mémoire temporaire/retenue,
  hypothèses et coûts exclus. Conserver preuves comparables ; aucun gain CPU/RSS
  déduit seulement du partage ou d'une flamme. Pas de campagne générale.

### Qualification et critères de fin de T172

Conserver tout le périmètre : corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Il faut
les grands chaînages possédés natifs, puis la parité Java, mêmes configurations/
provenances/permissions et réalisations physiques Ground/Volume. Un transport
ou une syntaxe ne qualifie pas un service absent ni toute une obligation globale.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, commiter/pousser conventionnellement par lots cohérents, puis remplacer
ce bloc par la prochaine lacune réelle. Aucun journal de tâches closes ici.
Préserver steering utilisateur, licences, FlameGraph et intégrations non concernées.
Architecture déléguée : poursuivre sans validation étape par étape, demander
seulement une intention produit manquante ou un vrai changement de périmètre.
L'objectif global reste actif tant que ses exigences complètes ne sont pas prouvées.
