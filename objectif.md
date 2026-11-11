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

### Action courante — P42 — Catalogue de mouvements partagé dans les bindings

#### Contexte et résultat requis

U04 impose un catalogue commun disponible, puis une sélection explicite par
profil. U07/U19/U25 demandent partage borné, versions immuables, chaînes natives
et même contrôle depuis Java. Le [registre de smoothing C/Java et ses réglages](docs/kernel.md#java-smoothing-registry)
sont archivés avec leur audit et [34 validations ciblées](docs/build.md#java-smoothing-registry),
commit c0ebec531 poussé. La parité globale des bindings et le backlog **17/22**
restent ouverts ; le prochain écart constaté est le catalogue autonome.

#### Unité courante — P42a, audit et raccord C du catalogue existant

Constats du code courant, à approfondir avant signatures/code :

- modules/rgn-kernel/include/rgn/movement/movement_catalogue.h expose déjà
  MovementCatalogue (revision/find/entries/statistics) et MovementCatalogueBuilder
  (base/entries/replace/build). Le résultat possède clés/durations/modèles, partage
  les entrées inchangées sans retenir le répertoire de base. Les limites bornent
  nouvelles entrées/clés/durations/bytes et le PMR doit survivre aux références.
- MovementCatalogueInput combine clé, révision de modèle, description native OU
  modèle hôte possédé, et génération (distance/durations). Ne pas réduire cette
  surface aux prototypes CubicMovement ou à un nom de comportement.
- NavigationConfigurationBuilder.movements consomme déjà le catalogue et une
  sélection. Le contrat T13 de surcharges atomiques, coûts/permissions séparés,
  versions immuables et partage sous quotas est approuvé et ne doit pas être
  redessiné. Vérifier aussi les sélections/profils et leurs propriétaires natifs.
- navigation.h n'expose pas de propriétaire RgnMovementCatalogue autonome.
  NavigationProfile.Builder.movements Java transmet une liste plate par profil.
  navigation_profile.cpp convertit C entrées et S clés dans le scratch de setup,
  puis crée son catalogue avant résolution. Il ne faut pas créer une seconde
  implémentation de catalogue pour ajouter le binding.

Résultat visé de P42 : créer/versionner/inspecter un catalogue natif possédé,
sélectionner explicitement des mouvements et consommer cette même source dans
les profils C/Java avec les contrats de partage/permissions déjà natifs.
Ajouter un mouvement au disponible ne doit activer aucun profil implicitement.
Le DSL attendu catalogue.select(...) doit être une composition réelle du service,
pas un filtre Java ou un builder contenant des algorithmes/plans concurrents.

#### Audit et décisions avant implémentation

1. Lire movement_catalogue.h/.cpp, les profils et les règles de surcharge,
   NavigationConfigurationBuilder::movements, catalogue_tests/profile_tests,
   navigation_profile.cpp/NavigationProfileWire et NativeProfileBuilder.
   Relever les écarts réels des descriptions génériques, génération multi-durée,
   modèles hébergés, limites, statistiques, révisions et contrats de sélection.
2. Proposer les records/handles C additifs minimaux qui possèdent le catalogue
   C++ existant, son PMR et les modèles/callbacks nécessaires. Fixer ici avant
   code qui retient chaque référence, sous quel budget et jusqu'à quel destroy.
   Aucun nouveau module, propriétaire de mouvement ou moteur de résolution.
3. Comparer emprunt pendant setup et partage du catalogue publié dans les
   profils. Choisir d'après les lifetimes natifs, sans recopier ses données
   ni multiplier les owners pour simuler la détention. Préserver les contraintes
   owner-thread/PMR, y compris références faibles et callback models externes.
4. Les nouvelles versions doivent partager les entrées inchangées et refuser
   doublons/remplacements inconnus/révisions incompatibles atomiquement.
   Quotas/grants restent publics, comptages nouveaux/hérités distincts et
   pas de retry ou croissance cachée. Les plafonds PMR et bytes logiques ne
   doivent pas être confondus avec heap/RSS ou allocations hôtes.
5. Raccorder le catalogue au constructeur canonique de profils existant, sans
   dupliquer les branches de résolution ou normaliser des clés hôtes. Les
   anciennes listes restent un adaptateur vers ce service ; retirer toute
   conversion devenue inutile avec ses registrations/tests/docs.
6. P42a vise le socle C réel et ses consommateurs physiques ; génération FFM
   et façade fluide Java suivent dans P42b. Ne pas déclarer la parité globale
   ou P42 terminée sur les seuls handles C/stubs.

Relire au moins trois sources primaires indépendantes avant chaque choix nouveau,
avec alternatives/limitations et distinction exigences utilisateur/propositions :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI et callbacks),
[ROS 2 Parameter design](https://design.ros2.org/articles/ros_parameters.html)
(groupes cohérents et validation par le propriétaire), complétées par la
spécification primaire des memory_resource/shared_ptr pour le partage PMR si
nécessaire. Les DTO et priorités exactes viennent des contrats RGN existants.
L'autorisation de décider l'architecture dans ce produit reste acquise.

#### Validation et fin de l'unité

Fixer le scope effectif dans tools/test/DEVELOPMENT.md avant tests. Cinq catégories
significatives : versions/sélections/partage, contrats et refus atomiques,
ressources exactes, ownership/callbacks/PMR et publication/effets physiques sous
profils. Réutiliser les fixtures existantes Ground/Volume/mixte selon les entrées
touchées et leurs hypothèses ; ne pas inventer des IDs ou une physique universelle.
Choisir les régressions d'après les propriétaires modifiés, pas une campagne globale.

Construire dans les arbres CMake existants, format épinglé puis naming des seules
unités modifiées via les bases existantes, en signalant les non parsées. Aucun
nouveau build tree/SDK ou téléchargement implicite. Commenter toute optimisation
avec tailles, temps/mémoire, garanties/exclusions ; conserver des mesures comparables
avant de revendiquer un gain. Préserver FlameGraph, steering.txt et foxglove.

Archiver décisions/sources/limites/preuves dans docs/, commit/push de l'unité,
puis remplacer ce bloc par la suivante. L'objectif reste la refonte entière ;
ni T172 ni les obligations globales ne se ferment sur cette tranche.
