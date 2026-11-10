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
