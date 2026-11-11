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
et le produit complet restent la cible. Le DSL existe en C++ ; les bindings
ne constituent pas un second moteur ni une copie des algorithmes.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context),
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le raccord incrémental Java dispose de son [audit de périmètre P40c](docs/kernel.md#java-incremental-parity-audit) ;
les [couches et leur provenance](docs/build.md#java-repair-layers) sont archivées,
commit ca65c289e poussé. Le grand DSL et les obligations globales restent ouverts.

### Action courante — P41 — Registre de smoothing extensible C/Java

#### Contexte et écart constaté

U05/U19/U25 exigent les mêmes services enregistrables et composables que le natif.
L'audit du code courant constate :

- modules/rgn-kernel/include/rgn/motion/smoothing.h expose déjà SmoothingRegistry,
  add(key, function), prepare et SmoothingPass. NavigationPlan/NavigationSession
  natifs prennent ce registre au terminal smooth. Les calculs et validations
  physiques appartiennent à ce service.
- ProfileSmoothing.then(String) peut déjà publier des clés natives ordonnées,
  doublons conservés. Ce choix ne crée pas l'implémentation correspondante.
- Le C expose les opérations de pass et un callback HOST par appel, avec
  rgnPlanSmoothWithHost/rgnSessionSmoothWithHost. Il n'expose pas un registre
  nommé de plusieurs stratégies. PlanSmoothing.Settings Java sélectionne des
  enums ; NavigationPlan/NavigationSession acceptent un seul SmoothingPass.Strategy.
- Le callback existant n'est donc pas une parité complète du registre C++.
  Le réutiliser, sans le présenter comme une famille déjà terminée.

#### Prochaine unité — P41a, audit et raccord natif du registre

Auditer smoothing.cpp, transport/plan_smoothing et SmoothingPassHandle/NativeSmoothing,
les terminaux de plans/sessions et leurs tests avant de fixer les signatures.
Retrouver les vrais fichiers par rg ; ne pas inventer un nouvel owner parallèle.
Relever les capacités publiques de pass, leurs différences éventuelles avec le
natif, les clés builtin/host et les chemins qui lisent une configuration résolue.

Décisions de direction dans le périmètre autorisé :

1. L'autorité reste le SmoothingRegistry C++ et ses essais physiquement préparés.
   Le transport convertit/retient, sans nouvel algorithme ou validation Java.
2. Composer des clés extensibles et plusieurs callbacks distincts dans l'ordre
   sélectionné. Préserver doublons, limites cumulées, entrées historiques et
   frontières protégées. Pas de mapping silencieux de toute clé vers HOST.
3. Réutiliser le token SmoothingPass et les mécanismes de garde existants.
   Rendre explicites owner/thread/lifetime/reentrancy et erreurs de callbacks.
   Aucun callback/handle conservé après retirement, grant renouvelé ou résultat
   partiellement publié après échec.
4. Les nouvelles capacités doivent être bornées par des quotas publics : clés,
   enregistrements, mémoire/work de conversion et callbacks. Ne pas copier un
   framework entier des recherches ; partager uniquement les mécanismes techniques
   réellement communs. Support n'accueille pas les algorithmes de smoothing.
5. Le contrat C++ smooth prend un registre par opération ; examiner ce chemin
   avant d'ajouter une capture au contexte. Une extension de capture doit avoir
   un besoin de propriété établi, pas suivre mécaniquement le schéma des solveurs.

Alternatives à comparer après audit : registre possédé réutilisable contre
collection temporaire par appel ; sélection explicite par clés contre adaptation
des enums existants ; état de callback par enregistrement contre singleton HOST.
Documenter les signatures, refus, coût/mémoire et limitations exacts ici avant
implémentation, puis dans docs/ après qualification. Ne pas ajouter un builder
qui promet des passes non exécutables ou un registre purement Java.

Sources primaires à relire pour ce nouveau contrat (travaux indépendants) :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/upcalls/lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(ownership/contrats),
[ROS 2 Parameter design](https://design.ros2.org/articles/ros_parameters.html)
(groupes cohérents et rejet par le propriétaire), complétés par les sources
primaires des courbes si leur validation/calcul doit évoluer. La politique RGN
vient de nos contrats, pas d'une prescription supposée de ces sources.

#### Validation et fin de l'unité

Fixer le scope effectif dans tools/test/DEVELOPMENT.md avant tests. Trois à cinq
catégories significatives : composition réelle de clés builtin/personnalisées,
contrats physiques et refus atomiques, ressources exactes, ownership/callbacks,
publication de plans/sessions et exécution. Réutiliser les fixtures qualifiées,
avec Ground/Volume/mixte quand les terminaux modifiés les touchent ; ne pas
rejouer toute la campagne. Choisir les régressions d'après les owners modifiés.
Pas de copie SDK, nouveau build tree, téléchargement ou rapport runtime implicite.

Si du C++ change, formater avec l'outil épinglé et vérifier le naming dans les
bases existantes sur les seules unités modifiées, en signalant les non parsées.
Conserver la preuve mesurée avant toute affirmation d'optimisation ; pas de
profil global pour une modification de DTO sans changement de calcul.

Archiver contexte/décisions/sources/validation dans docs/, commit/push de l'unité,
puis remplacer ce bloc par la prochaine unité restante. Ne fermer ni P41 sur
les seuls stubs, ni T172 ou l'objectif global sur une qualification ciblée.
