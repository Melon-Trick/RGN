# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16 : composition smoothing/steering dans les parcours

### Contexte et résultat attendu

U02/U04–U07/U16/U18–U22 demandent des services natifs composables derrière des
builders, des configurations/profils et des mouvements exécutables hôtes.
La [famille de recherches](docs/kernel.md#incremental-family), les
[owners planning/admission](docs/kernel.md#navigation-session), le
[premier steering](docs/kernel.md#steering-preferences) et les
[shortcuts physiques](docs/kernel.md#physical-shortcuts) sont réalisés dans leurs
scopes. Le [classement des 126 intentions](docs/navigation.md#steering-composition)
préserve la cible ; il ne signifie pas 126 algorithmes implémentés.

Lot actif T16c : faire consommer ces services par les propriétaires de planning/
admission et les parcours Studio existants. Le seul raccord synchrone
NavigationBuilder::smooth est utile mais ne termine pas cette composition.
Éviter de demander au consommateur d'extraire manuellement une séquence puis de
reconstituer un propriétaire de contrôle pour les parcours ordinaires.
Les décisions/résultats de T16a/T16b restent dans docs/, pas dans ce contexte.
Le tour précédent est un progrès vérifié : services et correctif physique poussés,
preuves ciblées et modèles hôtes exécutés ; aucun blocage externe identifié.

### Autorité et invariants

- Choix d'architecture délégués dans le produit convenu. Documenter avant code
  contexte, décision, alternatives, limites et au moins trois sources primaires
  indépendantes pertinentes. Réaliser sans validation étape par étape ; demander
  seulement une intention produit manquante ou un réel changement de périmètre.
- Travail seul sur main, préserver steering utilisateur/Foxglove/licences/fixtures,
  commits et push par unités validées. Le kernel reste indépendant du Studio,
  de Minecraft et des outils de profilage ; aucune dépendance GitHub de production.
- Même corps, monde/frame/unités, modèles et configurations immuables. Capacités,
  permissions sémantiques, vitesses, distances, poids, horizons et budgets sont
  publics et validés ; pas de réglage caché, catalogue métier ou nom de mouvement
  réservé au kernel. Les exemples appartiennent à l'hôte.
- Une MovementExecution existante conserve l'autorité. Un plan transformé ne
  remplace ni commande appliquée/reçu inconnu ni saut/dash engagé. Observer,
  réconcilier et interrompre restent physiques, indépendants du planning.
- La recherche conserve ses coûts/prefixes/IDs canoniques. Les propositions
  transformées ont leur révision/coût/rapport propres ; les permissions de
  jonctions sont liées à l'entrée exacte. Un remesh/non-canonical start ne
  réutilise pas un ancien ordinal. Pas de projection pour fabriquer un succès.
- Aucun effet depuis smoothing/steering. Une préférence n'est pas une trajectoire
  exécutable ; changer la vitesse d'un programme engagé reste interdit.
  Trajectoires/corps/contacts/dynamique passent par la préparation commune puis
  par l'admission et les forces hôtes existantes. ORCA a des hypothèses distinctes.
- Quotas et grants cumulatifs explicites, owners/PMR/programmes/requêtes conservés,
  callbacks sérialisés et non réentrants. Pas de géométrie/matrice de paires copiée
  par agent, framework concurrent ou historique illimité. Le contrôle des callbacks
  est coopératif, sans promesse de préemption ou de temps réel dur.
- Disque borné : arbres/SDK réutilisés, captures optées seulement, lieux possédés,
  limites et échecs disque plein explicites ; pas de rebuild/cache/rapport/runtime
  implicite. Placer les limites de capture après les opérations explicites de build.

### Décisions et travail à réaliser dans le lot courant

1. Inspecter NavigationPlan, NavigationSession, preparation/admit/transfert,
   SceneJourney, profils et schémas/catalogues de clés Studio. Choisir le raccord
   de transformation AVANT admission dans ces owners ; comparer appel explicite
   sur owner, stage configuré et extraction manuelle actuelle. Ne pas créer
   d'autre moteur, autorité, route ou registre de smoothing parallèle.
2. Définir transaction/provenance et limites : entrée prête, permission liée à sa
   révision, propriétaire monde/snapshot courant, résultat puis commit atomique,
   refus/cancel/stale et reçus conservés. Les rapports distinguent recherche et
   mouvement transformé. La réparation doit retirer la proposition obsolète,
   jamais effacer l'autorité déjà admise. Éviter un registre emprunté au build
   mais réutilisé après son retrait ; résoudre/copier/posséder seulement le
   nécessaire selon les vies réelles. Décision sourcée à écrire avant code.
3. Raccorder ensuite Studio à ce flux réel : déclarations et permissions hôtes
   explicites par profil, configurations et clés possédées par leurs catalogues,
   inspection du candidat et de son prix/révision, exécution du corps observé.
   Reprendre les parcours sol/vol/éditions/interruption et les refus réellement
   touchés. Une option ne doit annoncer qu'un service effectivement consommé.
4. Étudier la consommation du steering pour le suivi de parcours AVANT admission
   d'un mouvement compatible, avec requêtes/conditions hôtes et temporalité claire.
   Ne pas injecter une vitesse souhaitée dans une séquence déjà engagée, appeler
   « observé » un état futur supposé ou présenter une courbe comme une validation.
   Si ce raccord demande une nouvelle capacité physique, la décrire/qualifier
   explicitement, sans factory walk/jump/dash/flight dans le kernel.
5. Après ces raccords, auditer les critères T16 puis documenter/clore la première
   tranche composable seulement sur preuves. Garder les autres familles de
   smoothing/steering, 126 intentions, évitement, multi-agent, dimensions complètes,
   longue distance et bindings visibles au backlog global ; l'objectif ne se
   termine pas par la première démo.

### Décisions du lot owners T16c.1 — avant code

- D12 : appel synchrone `smooth` sur NavigationPlan/NavigationSession et vue
  empruntée `prepared` sur le plan statique, avec les configurations/monde/PMR
  existants. Registre, permissions et grant ne sont empruntés que pendant l'appel.
  Réutiliser le compilateur T16b ; pas d'autre contrôleur. S18/RAII et paramètres
  de possession, S03/validité hôte et S55/Actions sont trois sources indépendantes.
  Alternatives : stage automatique, qui demanderait de retenir son registre et
  ses permissions avant que les indices soient connus ; extraction manuelle,
  qui force le consommateur à reconstituer le flux ordinaire d'admission.
- D13 : préparation temporaire puis publication atomique sous garde du propriétaire.
  Refus/budget/allocation gardent l'ancienne proposition ; une permission liée à
  une autre entrée est aussi un refus, pas la preuve que l'owner a perdu son monde.
  Monde/source obsolète, cancel/réentrance invalident le planning selon ses règles,
  sans toucher l'autorité physique. Une proposition conservée n'est jamais une
  preuve de validité future ; l'admission physique garde ses contrôles.
  Le résultat distingue committed, problème et rapport de préparation ; le dernier
  rapport PUBLIÉ reste un snapshot, remis à zéro à la prochaine réparation.
  Marquer le commit avant de retirer l'ancien owner, puis revérifier les flags/
  epochs pour les callbacks de retrait. Réserver les crédits des scans de modèles
  avant publication ; total d'appel distinct du travail interne du compilateur.
  S87/Abrahams (garanties conditionnelles et fault injection), S18 (RAII), S03
  (validité) fondent la transaction ; S55 distingue arrêt demandé/terminé.
  Aucun rollback de crédits/effets hôtes ou garantie face à des callbacks non
  coopératifs. Pas d'historique de versions ni de cache ajouté par agent.
- D14 : les reports de recherche restent canoniques ; le report smoothing et
  les statistiques de séquence décrivent la proposition publiée. Un nouveau plan
  ou une réparation ne réutilise pas les indices de l'ancien ; l'autorité déjà
  admise et ses reçus restent isolés. S40/états/coûts, S03/mouvements et S55/Actions
  sont les trois fondements, avec S18 pour les vies. Après qualification des
  owners, migrer SceneJourney vers prepared/smooth/execution dans le flux existant,
  puis configurer les permissions hôtes et inspections utiles ; aucune option
  Studio n'annonce un service non consommé.

Cinq catégories ciblées : composition, transactions, autorité, ressources,
intégration ; SDK et scopes directs des owners. Les décisions propres aux
paramètres/format/présentation Studio seront écrites après inspection de leurs
propriétaires, avant code. Steering de suivi reste dans T16, sans mutation active.

### Sources, alternatives et limites à reconfronter

[Catalogue primaire](docs/research/refoundation_sources.md) : S01/Reynolds
(choix/steering/locomotion), S03/OMPL (état et mouvement valide), S18/Core Guidelines
(interfaces/ownership), S55/ROS actions (annulation versus terminaison physique),
S40 (états/actions/coûts), S52 (inclusion/raffinement), S72/S73/S74 (ressources/vies),
S82/Nav2 (préférence/observation), S83/Ruckig/S85/Kunz (trajectoire temporelle) et
S84/Detour (corridor/transitions). Compter les projets indépendants, pas leurs
pages ; compléter les sources si le choix précis n'est pas couvert.

Confronter explicitement transformation préparée versus mutation active,
registre local synchrone versus owner retenu, rollback de proposition versus
irréversibilité d'un effet physique, préférence de suivi versus réalisation
hôte. Ne pas déduire une garantie du succès d'un exemple ou d'une bibliothèque.

### Cinq catégories de qualification

1. Composition : owners/registries/builders réellement raccordés, choix par
   profil, rapports/revisions/coûts et jonctions obligatoires préservés.
2. Physique : vrais parcours Ground/Volume et corps observé, modèles non
   autorisés/impulsions, obstacle/dynamique/couverture, refus sans téléportation.
3. Autorité/vies : commande/reçu inconnu/interruption, cancel/stale/réentrance,
   retrait d'owners/PMR et aucune publication ou reprise partielle cachée.
4. Ressources/isolation : grants et allocations utiles, limites exactes,
   partage immuable, profils/agents intercalés sans état global mutable implicite.
5. Consommation : SDK installé et Studio dans le périmètre changé ; nouvelles
   inspections/réglages utilisés par l'exécution réelle, pas seulement un menu.

Fixer les scopes dans tools/test/DEVELOPMENT.md AVANT code : composant changé
et régressions directes seulement, trois à cinq catégories significatives par
lot, pas de campagne complète. Réutiliser les arbres et consommateurs existants.
Commenter les optimisations (tailles, temps/temporaire/retenu, hypothèses et coûts
exclus), conserver les mesures comparables ; FlameGraph opté/borné sur charge
réelle quand pertinent, sans promettre un gain d'après une seule capture.

### Prochaine action et sortie attendue

Terminer les preuves T16c.1, documenter les contrats/livraison dans docs/ et
commiter/pousser l'unité. Puis inspecter les paramètres/consommateurs Studio,
documenter leur raccord avant code et réaliser T16c.2 dans le même flux.
Continuer sans nouvelle demande d'accord d'architecture.
À la fin de T16 : contexte et résultats dans docs/, remaining.md sur preuves,
suppression des chemins/dossiers effectivement remplacés, commit/push cohérents,
puis remplacement complet du bloc de tâche par la suivante selon
[le cycle](docs/developpement.md). L'objectif global reste actif.
