# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).

## Tâche courante — T13 : catalogue commun de mouvements et profils

### Contexte et résultat attendu

Les [deux parcours Studio](docs/studio.md#volume-studio) consomment désormais les
mouvements déclaratifs, le builder commun et une autorité de séquence. Le
[résolveur existant](docs/kernel.md#navigation-composition) couvre les sections
navigation commun → profil → requête autorisée, avec provenance et révisions.
Les déclarations/capacités de mouvement restent assemblées séparément par le
consommateur : leur catalogue partagé, les différences entre profils et la
politique de publication/modification n'ont pas encore de contrat qualifié.

U03/U04/U19/U20 demandent que l'hôte décrive corps, mouvements et requêtes, puis
que RGN compose les services. Définir ce catalogue pour les mêmes services
Ground/Volume et leurs extensions, sans imposer les noms ni les champs de la
scène de démonstration au kernel. Permettre des données communes et des profils
particuliers sans partage d'état mutable entre agents. Le catalogue ne remplace
pas les requêtes physiques, la validation obligatoire ou le registre d'algorithmes.

Le résultat attendu est un contrat public revu avec l'utilisateur, puis une
implémentation qualifiée et consommée par les builders existants. Avant cette
revue, préparer une proposition concrète et ses exemples ; ne pas coder les
nouveaux choix publics encore indécis. Le travail global reste celui du backlog,
y compris les autres recherches, le motion, le multi-agent et les futurs bindings.

### Autorité et décisions de travail

- **D01 — Ordre et sécurité déjà approuvés.** Conserver D05 des contrats : commun
  → profil → surcharges de requête autorisées, valeurs effectives/provenance et
  révisions observables. Une requête ne confère pas une capacité absente. Ne pas
  redemander ces exigences ; distinguer leur réalisation des choix de fusion et
  de mise à jour du nouveau catalogue, qui restent à arbitrer.
- **D02 — Données et contrats existants.** Auditer MovementBuilder, MovementRegistry,
  MovementChoice, NavigationConfiguration et les consommateurs réels. Les données
  simples passent par l'interpréteur ; les extensions avancées gardent leur contrat
  de prédiction/validation. Aucun enum universel de comportements, factory nommée,
  property bag, second moteur ou option vers un service absent.
- **D03 — Revue avant nouveau contrat.** Comparer remplacement de collections,
  surcharges explicites par entrée et héritage avec sélection/exclusions. Exposer
  clairement effets sur les capacités, identités/révisions, profils partagés,
  mémoire, erreurs, durées de vie et calculs/exécutions déjà en cours. Distinguer
  les quatre principes retenus ci-dessous des détails encore proposés. Une
  politique n'est pas approuvée par sa seule présence ici. Les publications ne doivent
  pas muter un modèle actif ni transformer un coût en permission physique.
- **D04 — Sources avant choix.** Relire les fondements indépendants S69 (Spring
  configuration), S70 (ROS 2 paramètres) et S18 (C++ ownership/contrats), puis S03
  pour la frontière de validité hôte. Comparer leurs apports et limites pour les
  décisions proposées ; trois pages d'un même projet ne comptent pas trois fois.
  Ajouter une source primaire pertinente si une décision dépasse ces références.
  Catalogue : [sources et limites](docs/research/refoundation_sources.md).
- **D05 — Migration et preuves bornées.** Identifier les assemblages remplacés et
  retirer leurs copies/enregistrements avec les consommateurs. Tester seulement
  le nouveau composant et ses régressions directes selon
  [les scopes](tools/test/DEVELOPMENT.md). Réutiliser les arbres/SDK ; mesurer
  avant toute promesse de gain et garder FlameGraph pour les workloads pertinents.
  Ne pas toucher au steering utilisateur, à Foxglove ou aux licences.

### Audit des propriétaires existants

- `movement_builder.h` décrit une primitive sans nom de comportement ; le modèle
  construit est immuable. `MovementBuilder::build` alloue actuellement son
  interpréteur par make_shared, hors de la ressource PMR de la requête. Ce coût
  ne peut pas être annoncé couvert par un simple quota de table de catalogue.
- `movement_registry.h` / `registry.cpp` fournissent seulement add/find sur une
  map de modèles, sans remplacement ni quotas de catalogue ; ce n'est pas encore
  la configuration commune/profil ou une politique de publication.
- `MovementChoice` sépare modèle et génération (horizon/durées empruntées).
  Ground/Volume copient leurs options et gardent les modèles partagés. Un horizon
  de génération n'est pas la limite physique du modèle : leurs métriques peuvent
  différer, notamment spatial contre projection sur le plan de gravité.
- `NavigationConfigurationBuilder` résout déjà des sections typées entières,
  valide toutes les couches et refuse les surcharges interdites. NavigationPlan
  copie ce résultat ; MovementSequence et MovementExecution gardent leurs modèles
  et contrôlent leurs révisions. Réutiliser ces propriétaires.
- Studio assemble encore quatre emplacements nommés, leurs durées et les
  MovementChoice. Sa recherche reste commune ; ces assemblages et l'indexation
  d'affichage devront devenir des consommateurs du catalogue après approbation.
- Le [contrat d'entrée du builder avancé](docs/kernel.md#advanced-source-inputs)
  refuse source(...) avec movements(...) : une source opaque possède déjà ses
  modèles, même une sélection séparée vide ne peut pas la reconfigurer. P06 doit
  préserver ce refus et définir explicitement le raccord à une table résolue ;
  cette correction existante n'implémente pas le nouveau catalogue.
- L'[inventaire des sources actuelles](docs/kernel.md#movement-source-ownership-inventory)
  mesure leur partage de modèles et leur copie des options : avec A sources,
  V variantes et F couples modèle/durée, Volume retient O(A × (V + F)) options,
  en plus des modèles et du contrôle fixe. Les futurs quotas doivent distinguer
  ce coût des tables communes ; partager un profil ne l'efface pas. Le banc
  confirme les durées de vie et la préservation d'une source lors d'un échec de
  construction sœur, sans qualifier le catalogue ni la concurrence.

### Choix utilisateur acquis — sélection explicite

Réponse reçue dans T13 : **« Catalogue disponible + sélection explicite par
profil »**. Le catalogue décrit les possibilités disponibles ; un profil indique
sa liste active, éventuellement vide. Ajouter une entrée au catalogue ne modifie
pas cette liste. Une clé sélectionnée absente est refusée, jamais ignorée.
Cette décision précise U04 ; elle ne valide pas encore toute l'API proposée
ci-dessous. Aucun défaut de sélection « tous les mouvements » n'est proposé.

### Accord de principe et recommandations sourcées

L'utilisateur répond **« Cela me paraît bon, quelles sont tes recommandations
avec des sources »** aux quatre règles proposées : surcharges explicites par blocs,
requêtes limitées sans capacité physique ajoutée, nouvelles versions immuables
pour les prochaines demandes et interruption explicite, partage avec quotas et
refus des incompatibilités. Ces principes ne restent plus en attente de réponse.
La demande courante est leur justification et les recommandations techniques ;
elle n'approuve pas automatiquement tous les détails de P01–P06 ou leur syntaxe.

Les recommandations suivantes déclinent ces principes. Les sources établissent
les faits indiqués ; leur combinaison pour RGN reste notre synthèse, pas une
architecture imposée par trois documents externes.

| Recommandation | Trois fondements indépendants | Alternative et limite |
| --- | --- | --- |
| **R1 — Résolution typée avant publication.** Remplacer explicitement les sections choisies, valider l'ensemble, garder la provenance ; échec sans résultat partiel. | S69 : ordre et remplacement des listes ; S70 : groupes validés atomiquement ; S18 I.4 : interfaces typées. | Une fusion récursive réduit la saisie mais peut mélanger des contraintes physiques. Les blocs demandent parfois plus de données ; atomicité de configuration ne signifie pas atomicité du mouvement. |
| **R2 — Séparer préférence et permission.** Coûts/priorités orientent les mouvements autorisés ; corps, contacts et commandes restent validés par les services hôtes. Une extension opaque refuse une surcharge inconnue. | S03 : validation d'état/mouvement propre au problème ; S11 : filtres d'exclusion distincts des coûts ; S68 : bornes explicites d'actionnement. | Un grand coût n'interdit pas formellement un mouvement. Aucun de ces documents ne permet de déduire une physique depuis le nom d'une action ; une validation trop discrète peut manquer des collisions. |
| **R3 — Instantanés immuables et monde révisé.** Une nouvelle configuration sert aux prochaines demandes ; calcul/exécution gardent leurs données. Un changement réel du monde/capacité est traité par les gardes de validité et l'interruption existante. | S18 P.10 : immutabilité ; S55 : annulation acceptée puis terminée ; S03 : validité fournie par l'intégration. | Modifier le modèle en place invalide les calculs en cours. Garder les anciennes données ne prolonge pas leur validité physique ; demander l'annulation ne prouve pas que le corps est arrêté. |
| **R4 — Partage mesuré et propriétaires bornés.** Partager les modèles stables, garder les données par demande séparées et comptabiliser aussi les versions vivantes, contrôles et scratch. Construire hors de la boucle d'exécution autant que possible. | S18 R.20/R.21 : ownership et partage justifié ; S72 : préparation/allocation/bornes ; S73 : allocations regroupées et vie de l'arène. | Une copie complète simplifie certaines vies mais répète les modèles. Un pointeur partagé ne borne pas les octets, ne rend pas les callbacks thread-safe et ne remplace pas la mesure ; aucune arène/allocateur nouveau n'est sélectionné ici. |

Les références et leurs limites sont dans le [catalogue](docs/research/refoundation_sources.md).
R4 s'appuie aussi sur l'[inventaire mesuré](docs/kernel.md#movement-source-ownership-inventory)
du code actuel : les modèles sont partagés, mais chaque source copie encore ses
options. Ne pas annoncer une mémoire totale par agent en O(1). Les validations
restent les cinq catégories ci-dessous ; aucune nouvelle qualification produit
n'est tirée de cette relecture documentaire.

### Déclinaison technique proposée — détails à qualifier

**Autorisation de réalisation reçue.** Après présentation de R1–R4 avec trois
sources indépendantes chacune, l'utilisateur répond : « Aller ça me va inscrit le
et rerpenons l'objectif ». Mettre en œuvre ces recommandations et la sélection
explicite, sans nouvelle demande d'approbation de leurs principes. Les contrats
ci-dessous deviennent le cadre de réalisation ; qualifier leurs détails et ne
proposer de nouveau qu'un choix majeur sortant de ce cadre.

**Première unité de réalisation : catalogue immuable.** Un header/source dans
movement, avec entrées descriptives ou modèles hôtes opaques, noms extensibles,
durées possédées et révisions explicites. Le builder emprunte des spans d'entrées
et remplacements jusqu'à build ; pas de map de réglages globale. Une nouvelle
version reprend les entrées inchangées par référence, sans retenir l'ancien
répertoire. Lookup ordonné à la configuration, pas de noms dans l'expansion.
Le résolveur commun puis Studio consommeront ce propriétaire dans la même T13 ;
ce premier commit ne suffit pas à clore la tâche ou à retirer leurs anciens
consommateurs du registre avant migration.

**Ressources et vies de cette unité.** Limites publiques d'entrées, octets de clés,
durées et octets vivants, travail cumulé ; les copies et allocations transitoires
comptent. Les nouveaux modèles déclaratifs et leur contrôle partagé passent par
la ressource bornée. Un allocateur standard rebindable retient le propriétaire
du quota jusqu'à la destruction du dernier contrôle partagé, références faibles
comprises ; pas de pointeur sur un quota local détruit au retour du builder.
L'amont PMR fourni doit vivre jusqu'au dernier utilisateur. Les modèles opaques
restent possédés/comptabilisés par l'hôte ; leur nombre est inspectable. Les
entrées héritées restent à la charge de leur propriétaire d'allocation : un
amont borné commun couvre plusieurs versions, sans fausse somme des octets
locaux comme mémoire totale. Fondements R4/S18/S72/S73 ; pas de nouvel allocateur
de production ni de promesse de temps réel.

**Scopes de cette unité.** Cinq catégories catalogue : composition/lookup,
révisions/remplacement, vie/partage, refus/quotas, raccord aux services physiques.
Ajouter le consommateur de package et les cinq régressions mouvements puisque
l'allocation de l'interpréteur est réutilisée. Windows/Linux, mêmes cinq catégories
catalogue ASan/UBSan sous Linux ; aucun parcours Studio inchangé à relancer.

**P01 — Un catalogue et le résolveur de configuration existant.** Ajouter un
catalogue immuable de définitions nommées par l'hôte et de leurs options de
génération. Étendre NavigationConfigurationBuilder avec la sélection et les
surcharges de mouvements ; son résultat immuable conserve la navigation et
la table de mouvements résolue. NavigationBuilder consomme ce résultat, avec
les providers et l'autorité existants. Aucun nouveau gestionnaire d'agents,
résolveur de recherche ou module Gradle. Les possibilités de configuration
sont prises dans le même produit, pas dans un catalogue séparé par dimension.
Sources S69/S70/S18 : collections configurées, validation groupée et ownership.
Ces sources motivent la séparation ; la forme exacte est une proposition RGN.

**P02 — Surcharges typées et atomiques par entrée.** Pour les clés sélectionnées,
le profil hérite de la définition commune, puis peut remplacer explicitement :
la déclaration entière, son objectif coût/priorité, ou ses options de génération.
Pas de fusion récursive implicite des champs physiques, ni de mélange des
contacts/impulsions de deux déclarations. Une section absente hérite ; une valeur
présente, dont zéro si le contrat l'admet, conserve sa signification ordinaire.
Une liste vide de mouvements est explicite ; une liste de durées ne sert pas
de code caché pour désactiver une entrée. Toutes les données fournies sont validées,
y compris celles qu'une surcharge masquerait. Définition et objectif simultanés
pour la même entrée et dans la même couche d'override doivent être refusés comme
ambigus, pas dépendre de l'ordre
des setters. Le coût reste distinct de la validité physique.
Sources S69/S70/S18 pour les règles d'assemblage ; S68/S03/S18 pour le contrat
déclaratif et la validation hôte. Aucune dépendance Spring/ROS/MuJoCo n'est ajoutée.

**P03 — Extensions et requêtes.** Accepter la déclaration interprétable et un
MovementModel avancé sous le même propriétaire. Une extension opaque ne promet
pas des champs de configuration inconnus : elle accepte les options génériques
de génération ; modifier ses paramètres/coûts exige un nouveau modèle configuré
par l'hôte, sinon refus explicite. Pour cette première tranche, les requêtes
peuvent restreindre la sélection active et ses options de génération déjà résolues,
et remplacer un objectif déclaratif si la politique explicite l'autorise. Cet
objectif reste fini/non négatif, la priorité n'agit qu'à coût égal et toute
validation physique demeure obligatoire. Pour une extension opaque, cette
surcharge est refusée si son contrat ne la fournit pas, jamais ignorée. Les
requêtes ne remplacent ni modèle physique, déclaration, corps ou capacité ; les
surcharges de navigation existantes restent indépendantes. Pas de cache de modèles
par requête implicite : une variation de coût réellement matérialisée est bornée,
révisée et comptabilisée. L'heuristique nulle du raccord de mouvements actuel reste
valide pour ces coûts ; une autre borne doit déclarer ses hypothèses.
Sources S68/S03/S18 ; limites d'extension réelles, pas introspection arbitraire.

**P04 — Nouvel instantané pour les prochaines demandes.** Résoudre une nouvelle
version hors du calcul en cours, puis l'application choisit cet instantané pour
ses prochaines demandes. Un plan ou mouvement engagé conserve sa version et
ses modèles vivants. Une urgence demande explicitement l'interruption existante ;
le changement de données ne remplace pas l'arrêt physique. Une capacité réellement
perdue dans le monde est signalée par sa révision hôte et traitée par les gardes
existantes ; aucune ancienne validation ne vaut dans ce monde modifié.
Échec de résolution = ancien instantané conservé, sans publication partielle.
Pas de watcher de fichiers, cache global, bus par tick ou grant renouvelé.
Sources S18/S70/S03 ; S55 précise progression et annulation, mais compte avec
S70 comme un seul écosystème, pas une quatrième preuve indépendante.

**P05 — Partage, identités et ressources observables.** Partager les entrées et
modèles immuables inchangés ; conserver une table compacte de sélection par profil,
sans chaîne d'ancêtres qui retiendrait tous les catalogues précédents. Les noms
extensibles sont résolus à la configuration ; aucun enum de comportements ni
comparaison de clés dans l'expansion du solveur. Garder SourceRevision, les
révisions des déclarations/modèles et la provenance commun/profil/requête. Une
égalité de révision n'est jamais une preuve de validité. Les modèles différents
ne doivent pas recevoir un identifiant fabriqué par hash tronqué ou packing
non injectif ; l'identité hôte explicite et son domaine doivent rester cohérents.
Une extension modifiée sous révision figée viole son contrat, shared_ptr<const>
ne peut pas empêcher l'hôte de le violer par un autre alias.

Pour C entrées, M mouvements sélectionnés et A agents partageant un profil :
O(C) répertoire de catalogue, O(M) table par profil, O(1) référence à cette table
par agent. Ajouter les octets de clés, durées et modèles selon leurs propriétaires.
Les variantes modifiées ont leur propre stockage ; pas de promesse
O(1) pour toute la mémoire de l'agent. Les sources actuelles copient encore
leurs options par demande, la recherche garde ses états/file et la séquence ses
phases. Avec plusieurs versions vivantes, leurs répertoires/tables occupent de
la mémoire : un quota amont partagé doit pouvoir refuser la nouvelle construction,
sans détruire une version encore utilisée. Limites explicites sur entrées,
clés, durées, scratch et résidence ; allocations/refus et coûts des modèles et
contrôles affichés ou bornés, jamais implicitement comptés à zéro. Une ressource
locale au builder ne peut pas être retenue par un modèle qui lui survit.
Le contrat d'owner-thread/reentrance des modèles et requêtes hôtes reste applicable :
un profil immuable n'autorise pas à lui seul leur exécution concurrente.
Sources S18/S70/S69 pour ownership, vie et collections ; ces coûts asymptotiques
sont une analyse de la représentation proposée, pas des mesures de performance.

**P06 — Raccord et retrait.** NavigationBuilder reçoit les mouvements de la
configuration résolue ; les entrées brutes MovementChoice restent une composition
avancée explicite vers les mêmes services. Fournir les deux ensembles en même
temps est refusé. La provenance des mouvements devient inspectable avec celle de
la navigation, sans la recopier par nœud. Une source avancée doit consommer la table
effective et déclarer la révision appliquée ; ses propositions ne peuvent pas
substituer un autre modèle ou réintroduire une option retirée. Si ce contrat n'est
pas fourni, refuser ce raccord de profil plutôt que laisser ce réglage sans effet.
La composition brute avancée reste explicite et ne prétend pas avoir résolu un
profil de catalogue. Retirer MovementRegistry après migration
de ses vrais consommateurs vers le catalogue, sans façade de compatibilité morte.
Studio itère les entrées choisies au lieu d'imposer ses quatre emplacements à
l'API ; style/rendu restent chez ce consommateur. Un profil sélectionnant plusieurs
mouvements ne qualifie pas automatiquement une recherche hybride Ground/Volume.
Sources S18/S03/S68 ; partage des services approuvés, sans algorithme supplémentaire.

### Alternatives comparées

| Assemblage | Avantage | Limite / choix proposé |
| --- | --- | --- |
| Remplacer toute la collection à chaque profil | Règle simple et complète | Répète les déclarations communes ; garder le remplacement entier pour la sélection, pas forcer la recopie des modèles. |
| Fusion récursive par champ | Petites surcharges | Peut produire un mélange de contacts, contrôles et limites difficile à relire ; écartée. |
| Sélection explicite + remplacements typés par entrée | Données partagées, changements lisibles, pas d'activation par ajout | Principes retenus par l'utilisateur ; conflits, signatures et coûts réels à qualifier dans P01–P06. |
| Registre/configuration globale mutable | Accès simple depuis tout agent | Invalidation et durées de vie cachées ; écarté en faveur des instantanés possédés. |

Spring Boot distingue précisément remplacement des listes et fusion des maps
(S69) ; RGN ne reprend pas automatiquement cette fusion. ROS 2 propose validation
et groupes atomiques avec propriétaire et durée de vie (S70), sans prouver un
contrôle physique transactionnel. Les Core Guidelines motivent interfaces,
immutabilité et ownership (S18), sans garantir les quotas ou performances RGN.
OMPL laisse la validité du mouvement à l'intégration (S03) ; les données d'actionnement
MuJoCo ont une sémantique connue (S68), pas une compréhension universelle d'un nom.

### Deux exemples de surface C++ à reviewer

Pseudocode d'API **proposée, non implémentée**. Les descriptions, révisions,
durées, bornes, politiques et budgets proviennent de l'hôte ; les chaînes sont
ses noms, sans signification réservée dans le kernel. Les erreurs sont contrôlées
avant d'utiliser les résultats. La syntaxe exacte reste à arrêter avec la revue.

```cpp
auto available = MovementCatalogueBuilder(limits.catalogue, buildWork, memory)
    .add("marche", host.marche, host.marcheGeneration)
    .add("dash", host.dash, host.dashGeneration)
    .add("vol", host.vol, host.volGeneration)
    .build(revisions.catalogueV1);
if (!available.catalogue) return app.report(available.problem);

const std::array<std::string_view, 2> runnerMoves{"marche", "dash"};
const std::array<std::string_view, 1> flyerMoves{"vol"};
auto runner = NavigationConfigurationBuilder()
    .common(commonNavigation, revisions.common)
    .profile(runnerNavigation, revisions.runner)
    .movements(*available.catalogue, runnerMoves, runnerMovementOverrides)
    .requestPolicy(navigationPolicy)
    .movementRequestPolicy(movementPolicy)
    .resolve(revisions.runnerV1, limits.resolution, buildWork, memory);
auto flyer = NavigationConfigurationBuilder()
    .common(commonNavigation, revisions.common)
    .profile(flyerNavigation, revisions.flyer)
    .movements(*available.catalogue, flyerMoves, flyerMovementOverrides)
    .requestPolicy(navigationPolicy)
    .movementRequestPolicy(movementPolicy)
    .resolve(revisions.flyerV1, limits.resolution, buildWork, memory);
if (!runner.configuration) return app.report(runner.problem);
if (!flyer.configuration) return app.report(flyer.problem);
// Les mêmes NavigationBuilder / services consomment .configuration(...).
// Fournir corps, monde, provider, recherche et but selon leurs contrats existants.
```

Dans cet exemple, host.marche/dash/vol contiennent les définitions et révisions
des modèles ; aucune fabrique de comportement n'est demandée au kernel. Les
MovementOverrides proposées portent des sections entières, pas un dictionnaire
de paramètres d'extension inconnus.

```cpp
auto changed = MovementCatalogueBuilder(*available.catalogue,
        limits.catalogue, buildWork, memory)
    .replace("dash", host.updatedDash, host.updatedDashGeneration)
    .build(revisions.catalogueV2);
if (!changed.catalogue) return app.report(changed.problem);

auto next = NavigationConfigurationBuilder()
    .common(commonNavigation, revisions.common)
    .profile(runnerNavigationV2, revisions.runnerV2)
    .movements(*changed.catalogue, runnerMoves, runnerMovementOverridesV2)
    .requestPolicy(navigationPolicy)
    .movementRequestPolicy(movementPolicy)
    .resolve(revisions.runnerEffectiveV2, limits.resolution, buildWork, memory);
if (!next.configuration) return app.report(next.problem);
// L'application choisit next.configuration pour une PROCHAINE demande.
// L'exécution V1 garde ses modèles et son grant ; ni snap ni replan implicite.
// Si une interruption est requise maintenant : API déjà existante.
executionV1.requestInterruption();
// L'hôte doit encore effectuer et confirmer l'arrêt avant une autre autorité.
```

### Cinq catégories de validation à préciser avec le contrat

1. **Résolution** : commun/profil/requête, absence/zéro explicite, provenance,
   entrées inconnues, remplacements et exclusions définis sans fallback caché.
2. **Capacités** : même déclaration sur les services existants, corps/requêtes
   hôtes, refus physiques et surcharges incapables d'ajouter une permission.
3. **Révisions et vies** : partage immuable, édition, calcul/exécution actifs,
   invalidation et destruction dans l'ordre des propriétaires.
4. **Ressources** : quotas explicites, allocations refusées, stockage commun et
   par profil/agent, travail cumulé et absence de renouvellement implicite.
5. **Consommateurs** : builders/Studio migrés, chemins remplacés supprimés,
   package et régressions réellement touchés ; aucun algorithme absent annoncé.

### Prochaine action

Réaliser et qualifier le catalogue immuable décrit ci-dessus, puis le raccorder
au résolveur commun et migrer les consommateurs. L'accord R1–R4 est acquis ; ne
pas reposer ces questions. Garder T13 ouverte jusqu'à la résolution des profils,
des requêtes et la migration réelle, avec retrait des chemins remplacés.
Après qualification de cette tâche, documenter son résultat dans docs/ et remplacer
entièrement ce bloc par la suivante ; aucun journal de tâches terminées ici.
