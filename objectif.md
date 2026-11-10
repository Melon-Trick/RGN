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
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations publiques commune/par profil et ressources bornées. U20 garde
les descriptions de mouvements et requêtes physiques chez l'hôte. Java compose
et transporte ces contrats, sans algorithme ni autorité copiés.

Les contrats actuels et leurs preuves sont dans :
[profil C++](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[suivi/reprise C/Java](docs/build.md#profile-following-recovery-bindings),
[afterStop possédé](docs/build.md#owned-stop-restart-binding) et
[assemblage commun typé](docs/build.md#common-profile-assembly), avec
[ses décisions sourcées](docs/architecture.md#common-profile-assembly).
Le grand DSL complet reste la cible ; une unité ne ferme ni T172 ni le backlog
17/22 et ses cinq obligations globales. Ne pas réduire le produit aux témoins.

### Action courante — P36f — composition des sources du contexte natif

#### Problème à résoudre

Les contextes C/Java n'exposent que les setups Ground et Volume séparés. La
façade peut ouvrir autrement des plans mixtes/orientés, mais ces ouvertures
ne suffisent pas à la parité du grand chaînage autonome contexte.agent(...).
Le kernel capture déjà des providers/registries possédés et copie les spans
bornés ; il faut déterminer ses capacités réelles pour composer des sources
mixtes et une physique orientée avant d'étendre le transport. Une possibilité
de stockage dans le prototype n'est pas la preuve d'un terminal fonctionnel.
Les modèles hôtes non exposés dans les profils restent une obligation distincte,
à auditer ensemble pour éviter de figer un nouveau setup incompatible.

#### État constaté dans les sources

- NavigationBuilder::capture (src/navigation/context.cpp) garde son prototype,
  partage les owners de géométrie/monde/registries et copie variantes/choix/durées
  sous NavigationContextLimits. Les inputs empruntés sont refusés. Les terminaux
  existants gardent préparation, admission et unique autorité.
- navigation_context.cpp côté transport possède ContextData et AgentData ;
  rgnNavigationContextGround/Volume réutilisent les décodeurs de géométrie puis
  le même capture. Pas d'entrée mixte dans ce setup.
- La publication du monde d'une requête transporte seulement validation de phase,
  gravité et révision vers HostWorld. Il faut auditer les callbacks de pose,
  ancres et observations requis par les ouvertures orientées existantes ; ne
  pas présenter cette absence comme une limitation physique du kernel.
- NavigationContext.java fournit les records Ground/Volume et deux fabriques.
  Les chemins openMixed/open*WithOrientation existent ailleurs dans le profil,
  avec leurs propres données de setup. Auditer les propriétaires communs avant
  de dupliquer ou supprimer quoi que ce soit.

Ces constats ne décident pas encore un nouveau DTO, layout ABI, builder ni
suppression d'API. Il faut relire les implémentations et consommateurs complets.

#### Prochaine action concrète

1. Auditer d'abord les builders, sources, capture et terminaux C++ : combinaison
   Ground/Volume, frames, queries de pose, anchors, choix résolus, révisions,
   corps composés et domaines 2D/2,5D/3D. Établir les lacunes natives et celles du
   transport, avec les tests déjà présents. Partir du DSL C++, jamais d'une option
   Java dont le kernel manquerait. Maintenir planning et monde courant distincts.
2. Étudier au moins trois sources primaires indépendantes pertinentes, puis
   inscrire ici contrat choisi, alternatives, limites, coûts et raisons AVANT
   code. Comparer composition des providers sous le contexte existant avec
   duplication des setups spécialisés ; vérifier ownership et substitution.
   La décision technique est déléguée, sans nouvelle validation étape par étape.
3. Faire évoluer le plus haut contrat C++ réellement manquant, puis transporter
   ces mêmes services en C/Java. Réutiliser providers, monde, registres, préparation,
   quotas et autorité existants. Aucun second moteur, résolveur, graphe de configs,
   fabrique par mouvement hôte ou owner parallèle de navigation.
4. Avant retrait d'entrée, trouver builds/CI/scripts/docs/tests et migrer les
   consommateurs vivants. Les callbacks gardent leurs racines/lifetimes ; échec
   atomique, thread/réentrance/fermeture et capacités non supportées sont explicites.
   Un refus ne réessaie pas, ne relâche pas la physique et ne renouvelle pas un grant.
5. Définir trois à cinq catégories significatives avant tests dans
   tools/test/DEVELOPMENT.md : valeurs/frames, ownership/callbacks, ressources,
   validité/capacités/révisions et parcours physiques mixtes/orientés concernés,
   statiques/réparables selon la capacité réelle. Tester seulement ce composant
   et ses régressions directes, sur les deux OS. Pas de Studio/Paper global.
6. Formatter C++ --write puis --check ; Java lisible et types qualifiés seulement
   dans imports. Audit nommage avec bases existantes et fichiers non parsés
   explicites. Commenter toute optimisation avec tailles, temps/mémoire,
   hypothèses et exclusions ; ne pas annoncer de gain sans mesure comparable.
7. Réutiliser builds et outils ; pas de package/SDK/cache par essai. Garder
   erreurs disque et outputs opt-in bornés, vérifier les chemins canoniques avant
   suppression. Ne jamais modifier l'édition utilisateur steering, Foxglove,
   licences ou inputs utiles de Studio/FlameGraph.

#### Décision avant code — qualification native orientée P36f1a

L'audit confirme que ground(...) et volume(...) sont exclusifs dans le builder,
et qu'une source avancée avec profil résolu est refusée avant callbacks. Le
mixed du binding construit lui-même ses enfants et JoinedMovementSource,
puis utilise une configuration sans sélection de mouvements. Porter cette
procédure en Java ou retirer le refus source/catalogue ne résout pas le contrat
manquant. La préparation mixte native avec sélection de profil reste ouverte ;
aucun nouveau factory/provider public n'est choisi sans audit de ses permissions.

Pour l'orientation, les contrats natifs existent déjà : MovementWorld.samplePose,
SteeringFollowingWorld et le contexte possédé. La première étape vérifie le vrai
chaînage capturé C++, sur la physique orientée existante, avant toute option C/Java.
Le témoin doit construire le profil et la requête, retirer capture/builder locaux,
puis préparer/admettre/exécuter le même guide, avec planning/current distincts.
Trois nouvelles catégories : corps avec/sans appui × statique/D* Lite, capacités
et quotas de suivi sans effet, révisions/réparation/autorité engagée. Les cinq
contrats existants de contexte couvrent directement capture/ownership/limites.
On réutilise le fixture physique OrbitHost/ArcSource et ses balayages de corps,
pas une fausse validation prête ni un deuxième calcul de steering. ArcSource est
une source avancée de test, pas les providers générés Recast/SVO ; ces derniers
et leur raccord orienté C/Java ne sont pas qualifiés par ces trois catégories.

Le choix est une preuve de composition, pas un nouvel algorithme ou framework.
Les seules variantes de fixture sélectionnent le terminal et le support hôte ;
aucun réglage runtime n'est ajouté. Les paramètres de capture du témoin sont
explicites et les mêmes crédits servent jusqu'au terminal, sans renouvellement.
Le passage C/Java viendra ensuite via les mêmes worlds possédés, sans collecter
les callbacks dans un profil ni confondre pose de planning et observation live.
Alternatives rejetées : exposer seulement un flag Java (capacité non démontrée),
recopier l'orientation dans le contexte (deux moteurs), supprimer le garde
source/profil pour faire passer le mixed (permissions non garanties).

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) : setup commun,
  queries et validation spécifique à l'hôte, propriété des ressources. Appuie la
  composition plutôt que la copie ; n'impose pas notre confinement de thread.
- [MoveIt PlanningScene](https://moveit.picknik.ai/main/api/html/classplanning__scene_1_1PlanningScene.html) :
  modèle/géométrie/état de la scène distincts et partage du modèle, sans copie
  automatique du monde courant dans une requête de planning.
- [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) : query
  séparée du navmesh, limites explicites et recherche par tranches. N'apporte
  aucune garantie sur une pose orientée ou les mouvements hôtes de RGN.
- [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  durée de vie/thread des callbacks et segments pour le futur raccord ; un owner
  natif conservé ne suffit pas à maintenir un stub FFM dont l'arène est fermée.

La preuve de trajectoire reste discrète sous le modèle déclaré et les bornes de
son validateur ; aucune complétude continue ou performance globale n'est annoncée.
Pas de dépendance externe ni nouveau code de ces projets intégré.

#### Frontières à conserver

- Le DSL est d'abord C++, Java en expose les contrats et propriétaires.
- Une seule autorité : planning/annulation/fermeture n'est pas un arrêt appliqué.
  UNKNOWN garde la commande ; aucune re-soumission d'effet ni remplacement caché.
- afterStop utilise une preuve native scellée, une nouvelle demande et admission
  explicites. Un diagnostic seul ne remplace pas cette preuve ; remesh sans mapping
  exige restart, pas réutilisation d'anciens IDs.
- Le transport actuel n'a pas encore les callbacks orientés du contexte et
  ExecutionDriver refuse RETARGET. Conserver ces refus jusqu'à implémentation
  et qualification du contrat effectif ; ne pas les faire disparaître du backlog.
- Les ressources capture, conversion, wire, géométrie, calcul et publication
  restent distinctes. Les tables partagées ne deviennent pas des copies par agent.

### Qualification et critères de fin de T172

Conserver tout le périmètre : corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Il faut
les grands chaînages possédés natifs, puis la parité Java, mêmes configurations,
provenances/permissions et réalisations physiques Ground/Volume. Une syntaxe
ou un transport ne qualifie pas un service absent ni toute une obligation globale.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, commiter/pousser conventionnellement par lots cohérents, puis remplacer
entièrement ce bloc par la prochaine lacune réelle. Aucun journal de tâches closes
ici. L'objectif global reste actif tant que ses exigences complètes restent ouvertes.
