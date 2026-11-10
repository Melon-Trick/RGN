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
agent/monde/but. U04/U07 conservent configuration commune/par profil et quotas
publics ; U20 garde mouvements et requêtes physiques chez l'hôte. Composer des
services réels, pas des callbacks opaques d'action ni une deuxième IA générale.

Les propriétaires documentaires décrivent le contrat présent :
[profil/suivi natifs](docs/kernel.md#native-profile-following-chain),
[requête](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[politique de reprise](docs/kernel.md#native-recovery-policy),
[suffixe engagé](docs/kernel.md#engaged-phase-retarget),
[décisions sourcées](docs/architecture.md#engaged-phase-retarget) et
[qualification ciblée](docs/build.md#engaged-phase-retarget).
Ces preuves ne ferment pas T172 ; remaining.md reste 17/22, avec cinq obligations
larges. Le grand chaînage complet, sa parité et le produit entier restent l'objectif.

### Action courante — P36c4 — redémarrage explicite et entrées conservées

#### Problème à résoudre

Après stop confirmé, reanchorFromStop réutilise la stratégie/session courante
avec observation fraîche, ancrage/connector, version et grant explicites. Une
stratégie sans départ mobile ou un remesh sans mapping peut exiger requiresRestart.
Le choix stopThenReplan ne doit pas devenir une promesse vide face à ce résultat.

La session possède sa configuration sélectionnée, souvent repair, pas
nécessairement la configuration principale du profil. Ce constat n'impose PAS
à lui seul de retenir le profil principal : un nouveau solveur avec la même
configuration de réparation ou une nouvelle requête native possédée peuvent
être la bonne composition. Auditer le vrai besoin avant d'ajouter un owner,
un snapshot dormant, un callback opaque de redémarrage ou une API de façade.

#### Prochaine action concrète

1. Lire Session/change/reanchorFromStop, NavigationBuilder/openSession,
   AgentPlanRequest/NavigationContext et les contrats des trois familles de
   sessions incrémentales. Cartographier les factories/registries effectivement
   détenues, snapshots de planning et monde courant, source/identités canoniques,
   profil principal/réparation, demandes et grants. Examiner aussi les hôtes
   Studio qui redémarrent déjà ; ne pas créer un troisième chemin de planning.
2. Distinguer nouvel épisode, nouveau départ dans le même graphe et nouveau
   problème sans mapping. Confronter les contrats de recherche et de propriété
   à au moins trois sources primaires indépendantes pertinentes ; documenter
   ici décision, alternatives, limites et coût avant code. Les algorithmes
   incrémentaux ne confèrent ni ancrage géométrique, ni mapping, ni autorité.
3. Définir la reprise explicite minimale dans les owners existants : preuve
   d'arrêt appliqué, observation fraîche, source/capacités requises, nouvelles
   versions/grants et plan préparé avant admission distincte. Ne pas remplacer
   une autorité engagée/inconnue, réutiliser ses grants ou choisir silencieusement
   une stratégie principale que la session n'a pas conservée. Une configuration
   déjà suffisante doit être partagée, pas clonée pour rendre l'API commode.
4. Implémenter et exposer un résultat réel : reprise lorsque les entrées sont
   disponibles, refus typé qui précise les entrées manquantes sinon. Aucun
   budget remis à zéro implicitement, boucle de retry, faux chemin ou succès
   produit fondé seulement sur un enum/struct ajouté. Un remesh incompatible
   garde son exigence de nouvelles identités et de nouveau problème.
5. Avant tests, définir trois à cinq catégories ciblées dans
   tools/test/DEVELOPMENT.md : entrées/versions/capacités, propriété et fermeture,
   exact/insuffisant, barrière stop/reçus/admission et parcours Ground/Volume.
   Réutiliser arbres et artefacts ; régressions directes seulement. Supprimer
   ensemble les chemins remplacés après audit de leurs consommateurs ; ne pas
   retirer un contrat encore utilisé pour réduire artificiellement la preuve.

#### Décision avant code — P36c4

L'audit trouve déjà la création de nouveaux solveurs dans NavigationBuilder,
la liaison d'un arrêt dans le chemin régional statique, et la préparation de
connector dans Session. Le manque est la composition de ces services pour une
nouvelle requête possédée. Aucun profil principal ou registry dormant ne sera
ajouté à chaque session, ni nouvelle machine d'état de planning.

- D1 : NavigationStop, valeur scellée et copiable, se capture seulement depuis
  MovementExecution::stopped(), avec sa révision d'exécution. NavigationSession
  expose la même capture après ses reçus. Aucun owner, callback ou grant retenu.
  La preuve décrit des faits passés ; elle ne dispense jamais d'observation fraîche
  ni d'admission atomique. Une observation libre ou un stop inconnu ne la produit pas.
- D2 : AgentPlanRequest.afterStop(optional<NavigationStop>, observation, connector)
  valide puis possède les seules métadonnées nécessaires, sans référence à
  l'ancien owner. Une absence explicite de preuve reste un refus, pas une demande
  ordinaire. from conserve le départ canonique du NOUVEAU problème ; si omis,
  afterStop choisit l'état arrêté. Le profil/contexte explicites sélectionnent le
  chemin statique ou réparable existant, sans fallback de stratégie caché.
- D3 : NavigationStopConnector remplace RegionalStopConnector (cinq consommateurs
  trouvés, aucun usage builds/CI/docs distinct). Partager les contrôles d'arrêt
  de l'ancien chemin régional ; supprimer le type spécifique remplacé. Monde
  plus récent : même corps/état observé, nouvelle version et connector explicite
  validé physiquement, même pour un ancrage identique. Un nouveau maillage/source
  utilise ses nouvelles identités, jamais les anciens ordinals ou un faux delta.
- D4 : le builder crée le plan/session existant avec ces entrées, nouvelles versions
  et grant explicite. Un connector est préparé sous les checks et scratch communs,
  puis assemblé par le noyau existant. L'admission reste séparée, liée à l'arrêt et
  à une identité d'exécution différente. Réparer ne renouvelle aucun grant.
  Le chemin static following accepte les départs arrêtés non régionaux et conserve
  les protections régionales existantes. Les modèles/permissions ne sont pas relâchés.
- D5 : l'arrêt validé et l'éventuel connector sont transmis à l'autorité existante
  seulement à l'admission. Aucun calcul/callback/actuation implicite dans la capture
  ou les setters. Les refus rendent les problèmes typés existants : invalidInput
  sans preuve/corps/connector valide, stale pour observation/monde, unsupported
  avec endpoint si connector requis absent, invalidSettings pour entrées de build
  manquantes. Une recherche nouvelle est réellement créée, sans simuler un épisode.

O(1) métadonnées de reprise et propriétaires partagés, aucune copie de geometry,
profil, graphe ou catalogue pour porter la preuve. Le coût du nouveau problème
reste celui des builders et quotas publics ; pic ancien+nouveau quand l'hôte les
conserve ensemble. Les grants/PMR et données hôte gardent leurs durées de vie.
Ne pas annoncer une continuité incrémentale ou un gain CPU à ce redémarrage.

Alternatives rejetées : retenir main/factories sans consommateur ; ressusciter un
solveur terminal ; modifier les identités d'un graphe remeshé ; pointer l'ancien
owner dans une requête différée ; écrire un second pipeline de recherche ou de
physique ; confondre un arrêt observé avec le droit d'engager un nouveau mouvement.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [Koenig et Likhachev, D* Lite, 2002](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) :
   réutilisation de recherche sous un problème et des changements définis ;
   aucune identité géométrique ou autorité motrice fournie par l'algorithme.
2. [C++ Core Guidelines R.34 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner) :
   partager les ressources effectivement détenues et expliciter leurs durées ;
   un snapshot immuable partagé ne crée pas d'autorité sur le corps.
3. [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   invariants de publication/refus ; garder la preuve et les inputs précédents
   jusqu'à publication cohérente. Aucun rollback d'effets physiques supposé.

Qualification avant tests : cinq catégories restart-{values,authority,journeys,
resources,epochs}. Corps/profil/contexte et fermeture des anciens owners, absence
ou refus de preuve, inconnus et admission distincte, arrêt hors ancrage/connectors,
LPA* nécessitant restart et nouveau contexte sans mapping Ground/Volume, limites
exactes/insuffisantes, anciennes observations/sources. Régressions directes de
reprise, contexte/agent, following et chemins régionaux modifiés ; deux OS,
arbres existants seulement. Le chaînage C/Java de ces entrées reste la suite.

#### Frontières et suite à conserver

- Le retarget natif opt-in garde endpoint/deadline et même autorité, mais ses
  limites de pose, passivité, événements, actuateur discret et protection
  coordonnée/régionale restent explicites. Ne pas désactiver ces garde-fous pour
  faire croire à une capacité universelle. Position/vitesse ne prouvent pas la
  continuité en accélération/jerk.
- Les tags de commande C/FFM/Java sont synchronisés ; cela ne prouve pas
  l'activation fluide de la politique en Java. Contexte, suivi/reprise natifs
  doivent ensuite exposer leurs mêmes capacités, quotas, callbacks, diagnostics
  et durées de vie en C/Java, sans algorithme dupliqué ni DSL seulement Java.
- Les mouvements hôte, sources Ground/Volume/mixtes, corps et configurations
  gardent leurs contrats communs. Les noms walk/jump/dash restent des données
  d'hôte. Une seule autorité physique ; planning, annulation et destruction ne
  sont jamais des reçus d'arrêt. Les PMR/programmes/callbacks gardent leurs durées.
- Commenter chaque optimisation : tailles, temps, mémoire temporaire/retenue,
  hypothèses et coûts exclus. Garder preuves comparables, pas une flamme seule.
  Ni profils/caches/SDK nouveaux implicites ni campagne générale pour une tranche.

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
