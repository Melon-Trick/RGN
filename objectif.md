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

Les contrats présents et leur qualification appartiennent à :
[profils/suivi C++](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé C++](docs/kernel.md#native-navigation-context),
[reprise](docs/kernel.md#native-recovery-policy),
[suffixe engagé](docs/kernel.md#engaged-phase-retarget),
[requête après arrêt](docs/kernel.md#explicit-navigation-restart),
[transport C](docs/build.md#native-context-transport),
[chaîne Java de contexte/requête](docs/build.md#java-native-context-chain) et
[ses décisions sourcées](docs/architecture.md#java-native-context-chain).
Le grand chaînage complet, sa parité et le produit entier restent l'objectif.
remaining.md reste 17/22 ; une tranche ne ferme pas les cinq obligations larges.

### Action courante — P36e1 — suivi/reprise du profil et diagnostics C/Java

#### Problème à résoudre

Les requêtes Java composent désormais les vrais owners C++ et les profils
résolus. La composition de profil dans navigation_profile.cpp ne raccorde pas
encore les nouveaux proxies C++ Following et Execution/recovery. Les entrées
Java following/settings et les sections C existantes ne prouvent pas à elles
seules la parité de ces sous-chaînes possédées. NavigationRecoverySettings et
les diagnostics recovery du kernel n'ont pas encore leur surface C/Java complète.

Il faut relier ces contrats, avec les mêmes origines/permissions, quotas,
seuils et réalisations physiques, sans ajouter un résolveur ou contrôleur Java.
L'arrêt/replanification ne doit pas devenir une promesse de déplacement tant
que ses entrées et la preuve d'arrêt ne sont pas exposées. afterStop et le
contexte mixte/orienté gardent leurs propres écarts à combler ; une sélection
fluide seule ne les ferme pas.

#### Prochaine action concrète

1. Auditer les proxies Following/Execution de NavigationProfileBuilder,
   profile_composition.cpp, les tables following/configuration et les origines/
   permissions, puis les encodeurs/owners C/Java correspondants. Cartographier
   les données déjà exposées et celles qui manquent : clés/poids/axes possédés,
   guideRecovery, enveloppe de reprise, afterDeviation/afterStaleInput,
   rejoinDuringPhase et diagnostics action/stopObserved/problème physique.
2. Examiner la surface de composition C actuelle avant d'ajouter un nouveau
   point d'entrée par option. Comparer extensions typées/entrée agrégée et
   compatibilité des DTO, propriétaires de setup, publication atomique et
   quotas. Éviter la prolifération de variantes ou l'ABI cassée implicitement.
   Conserver les consommateurs nécessaires ; ne supprimer des chemins qu'avec
   leurs migrations effectives dans builds/tests/scripts/docs.
3. Rechercher au moins trois sources primaires indépendantes pertinentes et
   écrire ici la décision avant code : protocole de remplacement/configuration,
   sûreté de mouvement et interop/ownership. Réutiliser les contrats décidés,
   pas un nouveau comportement importé d'un papier. Documenter alternatives,
   unités, coûts, capacités et limites sans nouvelle approbation d'architecture.
4. Transmettre les paramètres aux mêmes sous-chaînes/résolveurs C++. Séparer
   préférences/seuils comportementaux et tolérances physiques, garder sections
   atomiques et interdiction d'élargir une permission par simple coût. Clés/
   poids/tables vivent assez longtemps, sous limites publiques de setup/wire.
   Les profils publiés partagent leurs snapshots, pas l'état mutable d'un agent.
5. Exposer les résultats réels de reprise dans les rapports C/Java : décision,
   tentative et arrêt effectivement observé ne sont pas équivalents. Inconnu
   conserve la commande/autorité ; refus conserve son problème d'origine.
   Aucun nouveau grant, nouvelle recherche ou admission implicite. Une host
   capability absente reste un refus, pas un enum qui prétend la réaliser.
6. Ajouter les façades par famille, au-dessus des owners actuels. Une chaîne
   native doit être réellement exercée depuis Java sur contexte Ground/Volume,
   avec préparation et commandes/reçus, pas seulement inspectée dans des records.
   Les callbacks ont leurs scopes, racines fortes et erreurs conservées. Un
   builder consommé au premier terminal reste consommé, même après refus.
7. Avant tests, définir trois à cinq catégories pertinentes dans
   tools/test/DEVELOPMENT.md : valeurs/origines/permissions, ownership/lifetimes,
   parcours/reprise/arrêt, quotas exacts/insuffisants, versions/capacités/refus.
   Couvrir le chemin principal et réparable réellement modifiés, puis leurs
   seules régressions directes C++/C/JVM et layouts/ABI si changés, deux OS.
   Réutiliser les outils/arbre/paquet existants ; aucun banc Studio/Paper global.
8. Formatter C++ avec --write puis --check, format Java cohérent et types
   qualifiés seulement dans imports, auditer nommage des unités touchées avec
   bases existantes et annoncer branches non parsées. Commenter les coûts des
   optimisations à l'implémentation, conserver preuves comparables ; aucun gain
   CPU/RSS déduit d'un partage ou d'une flamme seule. Pas de copie SDK par retry.

#### Décision documentée avant implémentation — P36e1

Le raccord utilise `ComposeSections`/`ComposeSteering` et le lecteur de sections
existant : Following et Execution deviennent des additions natives autorisées.
Aucun endpoint par combinaison, résolveur ou contrôleur supplémentaire. Le bloc
Following fournit explicitement ses limites de candidats et de publication ;
le setup ajoute maximumFollowingWeights, indépendant du cap de capture hérité.
La chaîne native copie clé, poids et axes ; les sections capturées concurrentes
restent refusées par le builder. L'évitement Following n'a pas de setter dans
ce proxy : il reste un paramètre du même bloc natif, pas une nouvelle autorité.

La reprise est un champ optionnel **du bloc Execution entier**, dans les sections
profil et requête existantes, sous la permission Execution actuelle. L'absence
lors d'une substitution entière retire cette politique, conformément au résolveur
natif ; aucun merge caché. Distance en unités monde, vitesse en unités monde/s,
zéro littéral, continuations typées, booléens vérifiés. Le rapport transmet
l'option recovery (action et stopObserved), avec le problème original déjà
présent. Une décision stopThenReplan ne lance aucune nouvelle recherche.

Décision ABI : passer explicitement de 5 à **6**, avec reprise par valeur dans
RgnNavigationExecution et diagnostics dans RgnExecutionReport, et poids dans
les limites/statistiques de composition. Régénérer FFM et recompiler les
consommateurs ; le contrôle de version refuse une ancienne bibliothèque avant
les accès DTO. Alternatives rejetées : écrire dans reserved sans version
(ambiguïté), multiplier fonctions/getters par champ (surface et lectures non
atomiques), ajouter un second owner de politique. Ce SDK en refonte n'a pas
une compatibilité binaire de release à conserver ; aucune réussite ABI 5 n'est
revendiquée pour ces nouveaux layouts.

Sources indépendantes consultées le 10 novembre 2026 :
- [C++ Core Guidelines, R.1/R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii) :
  ressources possédées et partagées explicitement. Justifie le raccord aux owners
  et snapshots actuels, pas la validité d'une trajectoire ni un budget CPU.
- [ROS 2 Control, représentation de trajectoire](https://control.ros.org/rolling/doc/ros2_controllers/joint_trajectory_controller/doc/trajectory.html) :
  la continuité dépend des états/dérivées fournis et des capacités du contrôleur.
  Justifie la séparation réglage/prédiction/effet ; ne prouve ni notre arrêt
  appliqué, ni nos modèles hôtes, et aucun comportement ROS n'est importé.
- [Libabigail, overview](https://sourceware.org/libabigail/manual/libabigail-overview.html) :
  tailles/layouts des types exportés font partie de l'ABI. Justifie version
  explicite et probes C/FFM ; ce document concerne ELF et ne certifie pas PE.
  Nos probes sont donc exécutées séparément sur les deux OS.

Qualification prévue avant code : cinq catégories dans tools/test/DEVELOPMENT.md,
valeurs/origines/permissions ; ownership/copies ; parcours/reprise/reçus ; quotas
exacts et insuffisants ; versions/capacités/refus. Les unités C puis JVM seront
qualifiées séparément et archivées sans clore T172 ni les obligations globales.

#### Frontières à conserver

- C++ définit les chaînes et compose les algorithmes. Java transporte les valeurs
  et ressources, sans nouvelle politique de routing/recovery ou contrôle physique.
- Contexte partagé immuable ne signifie pas état d'agent partagé. Corps, modèle,
  source et monde/planning gardent leurs capacités/révisions. Les quotas de wire,
  capture, géométrie, calcul et exécution demeurent séparés, avec zéro explicite.
- Une seule autorité. Planning, annulation, fermeture et corps libre ne sont pas
  un reçu d'arrêt. Nouvelle admission et grants sont explicites ; jamais de reuse
  d'ordinals après remesh sans mapping, de retry ou de grant renouvelé implicitement.
- Les retargets poses/événements/passivité/coordination et évitement protégé gardent
  leurs refus. L'hôte Java ExecutionDriver refuse encore RETARGET : ne pas
  fabriquer son actuator. Le grand DSL, afterStop et les capacités non raccordées
  restent au périmètre. Walk/jump/dash sont des descriptions hôtes.
- Fermer plan/session, requête, contexte. Une fermeture refusée conserve les
  scopes de callbacks ; un wrapper natif ne prolonge pas automatiquement une
  arena JVM. Les remplacements de monde retirent l'ancien stub après publication,
  sans historique. Les références et fences existantes protègent ces durées.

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
