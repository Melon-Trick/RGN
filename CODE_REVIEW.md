# Mandat permanent de revue et de refactorisation

Décision produit prioritaire du **3 novembre2026** : [V1 à agent unique](docs/v1_single_agent.md).
Les anciennes obligations de livraison multi-agent sont retirées, sans devenir
des réussites. Supprimer leur code et leurs consommateurs ; garder les contrats
individuels précis et les mécanismes génériques effectivement utilisés. Les cinq
contrats ci-dessous restent obligatoires pour la navigation individuelle. Les
descriptions collectives antérieures ne justifient plus de conserver du code V2.

Décision utilisateur du **29 septembre 2026**, suivie sous **ARCH-001**.
Ce document fixe les exigences du développement courant et de la remise en ordre
du projet. Il ne certifie pas que le code existant les respecte déjà.
Lire aussi [AGENTS.md](AGENTS.md), [convention.md](convention.md),
[tickets.md](tickets.md) et [remaining.md](remaining.md).

Les clés de formats persistés ont un catalogue propriétaire partagé par lecture
et écriture ; suivre le [contrat des clés Studio](modules/rgn-studio/serialization/README.md).
Les enums modélisent les ensembles fermés d'états/modes ; les noms de champs sont
des constantes du format. Préserver les noms sauvegardés ou prévoir leur migration,
y compris pour les champs dérivés de macros et les libellés utilisés comme clés.
Ne pas fermer un registre extensible ni mettre les messages/UI dans un enum global.

Le disque fait partie des ressources possédées : appliquer le
[cycle de vie du stockage](docs/storage_lifecycle.md) aux outils comme aux
consommateurs distribués. Aucun rapport/profil/cache persistant implicite dans
la navigation. Un writer activé explicitement possède une destination utilisateur,
des limites configurables de taille/rétention, un cycle de libération et un
résultat d'échec disque plein ; aucune suppression de fichiers hors de sa portée.
Une reconstruction après échec réutilise son arbre configuré et conserve le
diagnostic original, sans multiplier les SDK ni les copies de sources.

Le [graphe Gradle racine](docs/gradle_build.md) compose les produits Engine,
Java et Studio. CMake garde l'autorité du graphe natif et du SDK autonome ; les
tâches partagent l'adaptateur et le bail de compilation, sans recopier les sources
ou la politique des tests. Un module correspond à une frontière cohérente de
dépendances/livraison, pas à chaque helper ou fonctionnalité. Ne pas recréer de
build Gradle feuille indépendant. Les clean restent bornés aux sorties possédées ;
qualifier les déplacements physiques et leurs consommateurs dans un lot distinct.

## 1. Contrats obligatoires pour toutes les fonctionnalités

Toute implémentation de comportement dépend d'une **abstraction explicite**.
Les consommateurs utilisent ce contrat ; la composition choisit l'implémentation.
Cette règle s'applique aux fonctionnalités actuelles et futures : recherche,
edge cutting, lissage, steering, avoidance, modèles/actions, réservations,
incrémental, formations, CBS, calcul CPU/GPU, stockage, import et rendu.
Une famille peut accueillir autant d'implémentations que nécessaire sans grossir
un orchestrateur central ni recopier validation et orchestration.

Pour chaque famille, identifier séparément :

- **Contrat** : entrées, résultats, unités, invariants, capacités, erreurs,
  ownership, réentrance, annulation et budgets.
- **Implémentations** : un algorithme ou adaptateur par responsabilité, dans le
  souspackage propriétaire. Une composition d'algorithmes est elle-même nommée
  et satisfait un contrat ; elle n'est pas cachée derrière un mode ambigu.
- **Orchestration** : ordre d'exécution, validation commune, choix de stratégie,
  certification du résultat et publication atomique.
- **Composition** : dépendances injectées et enregistrement explicite ; aucun
  consommateur ne recherche ses dépendances dans un singleton global.
- **Contrats de test** : même suite comportementale pour les implémentations
  substituables, complétée par les propriétés propres à chaque algorithme.

Une interface C++ peut être un protocole abstrait, un concept, une politique à
signature contrôlée ou une table de fonctions typée. Le choix statique/dynamique
doit être motivé par le besoin d'extension, la durée de vie et les mesures.
Un enum, un header commun ou plusieurs fonctions homonymes ne constituent pas à
eux seuls une abstraction. Les types valeurs et helpers purs portent des
contrats de données/calcul ; ils n'exigent pas une hiérarchie virtuelle.
Ces formes réalisent l'exigence **interface-based**, elles ne la rendent pas
facultative. Les extensions runtime ont un port avec cycle de vie explicite.

Décision utilisateur du **22 octobre 2026** : appliquer abstraction, polymorphisme,
interchangeabilité et composition par fonctionnalité à **toutes** les familles,
quelle que soit leur nature. Une frontière de fonctionnalité décrit ses commandes
et événements typés : état constaté, proposition prête/refusée, invalidation,
publication ou révocation selon son contrat. L'événement rapporte un fait ; seule
une commande autorisée demande un effet. La composition câble les propriétaires
et adaptateurs explicitement, sans dépendance inversée du noyau vers Studio/Java.

Définir pour ces événements l'émetteur propriétaire, les données/provenances,
l'ordre de livraison, la durée de vie, la réentrance et le traitement d'erreur.
Une proposition prête reste privée ; une publication réussie précède son événement
de publication. Aucun abonné n'acquiert implicitement l'autorité, le droit de
réessayer ou de renouveler un budget. Réutiliser les résultats/transitions et ports
existants quand ils portent déjà ces faits. Le synchrone typé convient ; un bus
global, une file asynchrone ou un callback par calcul ne sont pas des prérequis.
Les types valeurs/helpers purs gardent leur contrat de données/calcul ; leur
fonctionnalité propriétaire porte les événements de cycle de vie. Tester au moins
deux producteurs/adaptateurs substituables sous la même suite contractuelle quand
la frontière est extraite, et conserver les tests des consommateurs réels.

Préférer les petits contrats cohérents aux interfaces énormes avec opérations
vides. Une implémentation refuse explicitement une capacité non prise en charge.
Ne pas imposer la sémantique Ground à Volume ou Surface sous prétexte d'unifier.

### SOLID obligatoire

Décision utilisateur du **29 octobre 2026** : SOLID est une obligation de
conception et de revue pour le C++, le transport C, Java, Studio et l’outillage
possédés par RGN, y compris leurs générateurs et sorties générées. Ce mandat
complète les conventions et les cinq contrats ci-dessous ; il ne les remplace pas.

| Principe | Application exigée dans RGN |
| --- | --- |
| **S — Responsabilité unique** | Chaque propriétaire porte une responsabilité cohérente et une raison de changer. Séparer calcul métier, orchestration, adaptation hôte, transport, persistance et présentation ; regrouper leurs helpers dans les souspackages de fonctionnalité. Le nombre de fichiers ou la taille seule ne prouve pas SRP. |
| **O — Ouvert à l’extension** | Ajouter une implémentation derrière le contrat propriétaire et son point de composition/enregistrement ; les consommateurs ne doivent pas multiplier les branches propres à l’algorithme. Réutiliser validation, budgets et noyaux communs. Une évolution nécessaire du contrat reste explicite, versionnée si publique et accompagnée de ses consommateurs. |
| **L — Substitution comportementale** | Une implémentation remplaçante respecte préconditions, résultats, unités, ownership, durée de vie, erreurs, événements, concurrence et crédits du même contrat ; elle ne renforce pas silencieusement les préconditions ni n’affaiblit les garanties. Les capacités partielles sont déclarées et refusées explicitement selon le contrat, sans fallback ou succès fictif. Vérifier les implémentations par des contrats comportementaux partagés et leurs régressions propres. |
| **I — Ségrégation des interfaces** | Chaque consommateur dépend des capacités dont il a besoin. Éviter les interfaces géantes imposant des opérations sans sens ou des méthodes vides aux implémentations. Découper selon des capacités et cycles de vie cohérents, sans fragmenter un protocole atomique ni créer une interface par méthode. |
| **D — Inversion des dépendances** | La politique métier dépend de contrats explicites possédés par sa fonctionnalité ou le framework commun. Les adaptateurs hôtes, FFM, C et Studio satisfont ces contrats ; la composition injecte les implémentations. Le noyau ne dépend pas de ces adaptateurs, d’un singleton ou d’un service locator pour choisir son comportement. |

Avant intégration, la revue du composant modifié nomme son propriétaire, son
contrat, ses consommateurs et son point de composition, puis vérifie ces cinq
principes. Pour une substitution, préciser les garanties communes et les
capacités non prises en charge ; une suite verte ne suffit pas à prouver LSP.
Corriger les violations introduites ou touchées par le lot. Les constats hérités
hors périmètre restent explicites sous ARCH-001 et le ticket propriétaire, avec
leur preuve et prochaine action ; aucun audit global n’est déduit de cette règle.

Les contrats statiques, concepts, tables de fonctions et ports dynamiques sont
acceptés selon le besoin d’extension, l’ownership et les contraintes de coût.
Les types valeurs et helpers purs conservent leurs contrats de données/calcul :
aucune hiérarchie virtuelle, allocation, classe intermédiaire ou émission
d’événement par appel n’est imposée. Réutiliser les propriétaires existants,
partager les noyaux et supprimer les chemins concurrents remplacés après
validation ; SOLID ne justifie ni prolifération de fichiers ni abstraction sans
consommateur ou besoin de substitution établi.

### Composition par cinq contrats

Décision utilisateur du **22 octobre 2026**, prioritaire pour poursuivre la
simplification sous ARCH-001/PLAN-001. La
[pipeline globale](docs/sdk_development.md#pipeline-globale-de-navigation-multi-agent)
fixe les règles de composition des propriétaires existants :

```text
Intent → provider de domaine → Candidate Preparation
       → Coordination & Admission → Execution Authority
       → Observe → Continue / Replan / Stop
```

La composition multi-agent est la couche haute de navigation. Elle consomme les
services individuels ; CBS est une stratégie de coordination derrière son contrat,
distincte du routage, de la préparation physique et de l'autorité d'exécution.
Le choix Ground/Volume/Surface dépend des capacités demandées et disponibles.
Leurs garanties restent propres au domaine ; une capacité manquante est refusée
explicitement. Ce cadre s'applique aux ports C++/C/Java et aux consommateurs Studio.

| Contrat obligatoire | Responsabilité et frontière |
| --- | --- |
| `Intent` | Décrire l'objectif, les capacités, les contraintes, les corps/dynamiques, les permissions et la configuration nécessaires. Identifier leurs propriétaires et durées de vie. Une intention locale de vitesse n'est pas automatiquement cet objectif de navigation. |
| `Candidate` | Préparer une proposition privée complète en retenant ses ressources et sources sous leurs budgets. Ne modifier ni monde publié, ni réservation active, ni contrôleur actif. La construction réussie n'autorise pas son exécution. |
| `Certificate` | Préciser les propriétés réellement vérifiées, leurs hypothèses, le domaine, les sources/générations et observations concernées ; préciser la portée temporelle, les marges, limites de qualité et conditions d'invalidation lorsqu'elles s'appliquent. Un résultat géométrique seul ne certifie pas la séparation collective. Le consommateur ne peut pas fabriquer une preuve par un booléen. |
| `Admission` | Revalider les sources, observations, permissions et ressources pertinentes, puis publier atomiquement tout le résultat ou conserver l'autorité précédente. Distinguer l'admission mémoire de l'autorisation de mouvement. Une préparation privée ou un certificat devenu périmé ne suffit pas à publier. |
| `ExecutionAuthority` | Posséder et faire avancer le mouvement autorisé, avec une seule autorité active par corps. Définir la frontière entre commande native et publication physique hôte ; empêcher la double intégration. Un transfert conserve l'ancienne autorité jusqu'à publication réussie du remplacement. |

Ces contrats sont **sémantiques** : chaque comportement doit expliquer comment
ils sont satisfaits par ses interfaces, valeurs et propriétaires existants.
Ils n'imposent ni cinq nouvelles classes, ni un type universel de certificat,
ni une seconde architecture parallèle à Engine. Choisir une interface statique
ou dynamique selon les règles de la section précédente. Ne pas ajouter un wrapper
qui renomme un propriétaire sans clarifier une frontière. Les certificats
géométriques, physiques et topologiques gardent leurs garanties distinctes.
Un appel public composite peut préparer, certifier puis admettre dans la même
opération synchrone, si ces frontières sont explicites et testées ; cinq rôles
ne signifient pas cinq appels obligatoires pour l'utilisateur du SDK.

Observer l'état réel avant de décider : continuer si l'autorisation reste valide,
replanifier lorsque nécessaire et explicitement autorisé, ou appliquer l'arrêt
sous son contrat physique. Conserver les crédits cumulés et les permissions
pendant ces transitions. Une observation n'autorise ni recherche systématique,
ni retry implicite, ni renouvellement de budget ; refuser une commande ne supprime
pas l'élan physique. Toute nouvelle préparation passe par les mêmes frontières.
L'observation/prévision disponible borne les garanties face aux acteurs externes.

**Contexte de tentative.** Capture, propositions, prévisions et admission partagent
le contexte pertinent : annulation, échéance absolue, horloge de coordination,
provenances et observations, crédits consommés et mémoire retenue. Les quotas
gardent leurs unités et portées explicites ; plusieurs plafonds locaux ne prouvent
pas une limite globale. Les crédits de travail d'un candidat refusé restent débités.
Libérer une allocation réellement détruite selon son contrat n'est pas rembourser
ce travail. Aucun étage ne réinitialise implicitement le contexte pour réessayer.

**Refus et reprise.** Conserver la cause typée disponible : géométrie, irréalisabilité
physique, conflit collectif, capacité absente, ressource épuisée, source/observation
périmée ou interruption. Une cause inconnue reste inconnue ; ne pas la déduire d'un
message, d'un compteur ou d'un statut générique pour autoriser un fallback.
Une autre proposition ou une recapture n'est possible que sous les permissions et
crédits applicables. Épuisement et interruption terminent la tentative concernée
avec leur refus explicite. Une reprise autorisée ne renouvelle pas ces crédits.

**Frontière hôte.** La publication interne RGN est atomique dans son périmètre.
L'application physique et son acquittement suivent le contrat de l'hôte ; aucune
transaction distribuée atomique avec un moteur externe n'est promise. Une erreur
après effet externe exige l'état de suspension, révocation ou resynchronisation
prévu par ce contrat ; ne pas annoncer un rollback externe qui n'existe pas.

**Orchestration minimale.** Un éventuel `CoordinationEpisode` doit répondre à un
manque reproduit dans le premier parcours vertical, après examen des propriétaires
existants. Commencer synchrone, sans file de jobs supplémentaire. Son seul rôle
serait la capture, le contexte de tentative, l'ordre des étapes et le transfert
d'autorité ; routage, physique et stratégies CBS restent dans leurs services.
Ne pas introduire de `UniversalNavigationPlan` fusionnant chemins, prévisions,
horaires et contrôleurs : partager identités, capacités et provenances suffit
lorsque leurs représentations et garanties diffèrent.

**Capacités composées.** Étendre la [matrice existante](docs/extensibility_audit.md#qualification-des-compositions)
à partir des capacités natives et de tests paramétrés sur les parcours complets.
Distinguer capacité déclarée, garantie qualifiée et combinaison non qualifiée ou
explicitement refusée. Les consommateurs C/Java/Studio utilisent les mêmes
décisions natives, sans recopier une liste de combinaisons ni ajouter de branche
par algorithme. Une matrice documentaire n'est pas un contrôle exécutable ; une
capacité de chaque brique séparée ne qualifie pas leur composition.

Avant de coder ou d'intégrer un lot de comportement :

1. Nommer le propriétaire existant de chacun des cinq rôles concernés, les
   entrées/sorties, les dépendances et la frontière modifiée. Indiquer les rôles
   inchangés ou non applicables avec leur justification ; ne pas imposer une
   admission collective à un helper numérique pur.
2. Reproduire le défaut et identifier l'invariant commun violé. Corriger dans
   son propriétaire ; ne pas ajouter de chemin par scène, nombre d'agents ou ordre
   d'entrée, ni de contournement dans chaque consommateur.
3. Migrer une tranche verticale bornée : contrat, implémentation, composition,
   transports exposés et consommateurs. Éviter la réécriture simultanée de tout
   le moteur ; conserver un état compilable et les contrats de compatibilité.
4. Qualifier trois à cinq catégories pertinentes de scénarios : succès et
   variations, refus/capacités/budgets, invalidation des sources/observations,
   atomicité/transfert d'autorité, consommateurs historiques et parité exposée.
   Répartir ces obligations selon le changement ; retenir les résultats négatifs
   et ne pas appeler un passage ciblé une qualification générale.
5. Découvrir puis retirer les chemins concurrents réellement remplacés, leurs
   références et dossiers devenus vides. Conserver les régressions utiles et les
   outils optionnels encore possédés. Mettre à jour la carte des frameworks et
   les limites sous ARCH-001 et le ticket fonctionnel, puis committer le lot validé.

Ce mandat est un critère de revue immédiat des nouveaux changements. Il ne
certifie pas rétroactivement tous les chaînages existants : leurs écarts restent
visibles dans le suivi et sont traités dans l'ordre des chantiers autorisés.
La priorité utilisateur actuelle est la **restructuration du code de production
avant toute nouvelle fonctionnalité** : suspendre nouveaux modes, API/comportements
publics et optimisations algorithmiques pendant ce chantier. Conserver séparément
les modifications fonctionnelles déjà préparées ; les extractions architecturales
préservent ordre, erreurs, budgets, ownership et compatibilité. Cette décision
remplace l'ancien ordre autorisant les fonctionnalités avant ARCH-001. Qualifier
d'abord les frontières d'une tranche Ground existante : deux routes
croisées, préparation physique, réservation CBS et exécution contrôlée, puis
fermeture d'un passage et reprise autorisée. Avant de déclarer le protocole
généralisé, qualifier trois parcours reproductibles : individuel simple,
coordination dense et replanification après perturbation. Chacun conserve ses
refus, budgets, sources, publication et autorité active. Reprendre ensuite les
captures des grands refus Ground ; ne pas attendre leur blocage pour examiner
une occupation collective initialement incompatible. Le périmètre CBS borné
accepté reste conservé ; l'ordre fonctionnel PLAN-001 reprend après cette
restructuration, sans déclarer ARCH-001 globalement conforme par un seul lot.

## 2. Responsabilités, patterns et complexité

### Règle permanente : une unité d'implémentation par mode

Décision utilisateur du **1er octobre 2026**, obligatoire pour toute famille
actuelle ou future : chaque algorithme, politique ou adaptateur sélectionnable
possède son fichier d'implémentation dans son souspackage propriétaire, derrière
un contrat partagé explicite. Cela couvre notamment recherche, incrémental,
lissage, edge cutting, steering, avoidance et backends de calcul.

Le catalogue central immuable sélectionne les stratégies intégrées. Un registre
typé avec ownership et durée de vie explicites permet les extensions runtime
quand elles sont nécessaires. Aucun dispatch métier ne doit se disperser dans
les consommateurs. Garder les moteurs communs, helpers, validations, objectifs,
budgets et certifications partagés ; ne pas recopier un moteur pour séparer ses
politiques. Les conversions de transport et transitions d'état ne sont pas, à
elles seules, des algorithmes à répartir en fichiers.

Lors d'un ajout, la revue contrôle l'unité d'implémentation, son enregistrement,
les gardes de catalogue, les contrats comportementaux et la régression du mode.
Les modes publics mettent aussi à jour les identités, chaînes de configuration
C++/C/Java et consommateurs Studio concernés. Ajouter une feature doit étendre
son contrat et sa composition sans imposer des branches spécifiques à travers
tous les consommateurs. Les écarts existants restent suivis sous ARCH-001.

### Responsabilités et complexité

Chaque optimisation doit porter un commentaire détaillé près de son implémentation :
tailles d'entrée, complexité en temps et mémoire auxiliaire/retenue (O(1), O(n), etc.),
conditions de validité, garanties conservées et coûts distincts des callbacks,
allocations et destructions. Distinguer changement asymptotique, constante réduite
et simple réorganisation ; les gains mesurés appartiennent aux preuves retenues.

Un module, une classe et une fonction ont chacun une responsabilité identifiable
et une raison cohérente de changer. Séparer calcul, I/O, sérialisation,
présentation, politique de choix et gestion de cycle de vie.
Les méthodes d'orchestration doivent se lire comme les étapes du cas d'usage.

Employer les patterns quand ils résolvent le problème observé : Strategy pour
les algorithmes interchangeables, Adapter pour les domaines et bindings,
composition explicite pour les pipelines, RAII pour les ressources,
machine à états pour les transitions, transaction pour publier un groupe.
Pas de pattern ajouté uniquement pour augmenter le nombre de classes.

Mesurer la complexité cognitive/cyclomatique, l'imbrication et le couplage.
Revoir les fonctions aux responsabilités mélangées avant de les découper.
Extraire une opération nommée avec pré/postconditions ; déplacer un gros bloc
dans une fonction `processInternal` ne corrige pas sa complexité.
Le reviewer établit des seuils motivés par famille et une référence initiale ;
un dépassement existant reste visible et toute nouvelle exception est justifiée.
Ne pas choisir les seuils pour obtenir artificiellement un rapport vert.

## 3. Souspackages et frontières de dépendances

Organiser par fonctionnalité et responsabilité. Interdire les répertoires ou
classes fourre-tout `utils`, `helpers`, `common`, `manager` sans périmètre défini.
Un helper nommé par son rôle peut vivre dans le souspackage qui le possède.
Les structures internes restent privées ; un chemin de fichier public fait
partie de la compatibilité à traiter.

Un dossier `support` doit préciser la couche et les consommateurs qu'il sert.
Réutiliser les propriétaires `framework` et `ffi/framework` pour leurs mécanismes
techniques respectifs ; garder les aides métier dans leur fonctionnalité et les
fixtures dans les tests. Voir [la carte du support natif](docs/frameworks.md#support-natif).
Un nom de dossier commun ne justifie ni une nouvelle couche ni un module Gradle.

Pour chaque module, documenter contrat public, parties privées et dépendances
autorisées. Matérialiser les frontières dans les cibles CMake, la visibilité des
headers et les packages Java ; vérifier automatiquement les cycles et imports
interdits. Déplacer des fichiers sans supprimer les dépendances croisées ne
suffit pas. Garder les tests avec un propriétaire identifiable.

## 4. Fondation technique et services internes partagés

Construire à partir des composants existants une fondation cohérente, avec des
interfaces étroites. **Centraliser une règle, pas tout l'état du projet.**

| Couche | Responsabilités | Dépendances interdites |
| --- | --- | --- |
| Fondation/kernel technique | Résultats typés, IDs, unités, précision numérique, ownership, vues mémoire, quotas | Algorithmes de navigation, Studio, JNI/FFM, GPU spécifique |
| Runtime | Exécuteurs, workers, annulation, échéances, budgets, diagnostics, cycle de vie des registres | UI, décisions de route ou de mouvement |
| Services de domaine partagés | Contrats de terrain/requête, prévision, certification, transactions et réservations spatio-temporelles | Implémentations concrètes sélectionnées par leurs consommateurs |
| Stratégies et adaptateurs | Algorithmes, représentations Ground/Surface/Volume, backends, I/O | Autres consommateurs et présentation |
| Composition et consommateurs | Engine, ABI C, Java, Studio GUI/headless | Réimplémentation des algorithmes natifs |

Cette table est une **cible de dépendances**, pas l'affirmation que ces packages
existent sous ces noms. Cartographier l'existant avant toute migration.
Les réservations de navigation appartiennent au domaine ; leurs primitives
techniques de temps, budget et atomicité peuvent être partagées par le runtime.
Un registre conserve son contrat métier typé, ses règles de concurrence et son
ownership ; pas de service locator universel ni de dépendances cachées.

Partager configuration, valeurs par défaut, validation, contrôle d'exécution,
erreurs et instrumentation au bon niveau. Préserver les snapshots immuables,
générations, durées de vie des callbacks et règles de verrouillage.
Documenter ordre des verrous, réentrance et moment de publication.
Ne jamais lancer un callback hôte sous verrou sans contrat explicite vérifié.

Créer ou compléter **autant de frameworks internes que nécessaire** pour rendre
ces règles réellement partagées. Ce travail fait partie de la correction, pas
d'une recommandation facultative. Pour chacun, identifier les consommateurs,
extraire le contrat, migrer les usages et retirer les mécanismes concurrents.
Les candidats prioritaires sont configuration/validation, contrôle d'exécution
et mémoire, catalogues de stratégies, certification/publication, transport ABI,
et orchestration de tests. Chaque framework a un propriétaire, des dépendances
autorisées, une API réduite et des tests de contrat. Mesurer son apport sur une
fonctionnalité réelle avant d'étendre sa portée ; ne pas créer un kernel monolithique.

## 5. Helpers, duplication et suppression

Créer autant de helpers **cohérents** que nécessaire pour nommer les opérations,
isoler les invariants et partager une véritable règle. Les garder locaux tant
que leur réutilisation n'exige pas un contrat plus large.

Auditer la duplication textuelle, structurelle et sémantique : validations,
conversions ABI, budgets, calculs géométriques, handling d'erreurs, états de
simulation et scripts de test. Une répétition syntaxique n'est pas forcément
une règle commune ; ne pas fusionner deux sémantiques indépendantes.
Refuser les copier-coller d'algorithmes, les variantes divergent par bugfix,
les dispatchs géants et les nouvelles suppressions de lint non motivées.

Avant toute suppression, rechercher les consommateurs CMake, CI, scripts,
exports ABI, callbacks, réflexion Java, plugins, documentation et profils
optionnels. L'absence d'appel direct ne démontre pas du code mort.
Conserver les tests de régression utiles et distinguer sources propriétaires,
dépendances vendored, génération et preuves de validation.

## 6. API, compatibilité et expérience du développeur

Les capacités publiques et configurations restent accessibles en C++, C ABI
et Java par les chaînes de configuration existantes. Un wrapper vide ou un enum
sans transport effectif ne satisfait pas la parité. Java ne recopie pas les
algorithmes natifs. En Java, les qualifications de types par package vont
uniquement dans les imports ; signatures, méthodes, annotations et Javadoc
utilisent des noms simples. Appliquer les précisions de [convention.md](convention.md).

Contrôler valeurs par défaut, identifiants stables, tailles/offsets ABI,
sérialisation, exceptions, libération et callbacks. Ne pas casser la compatibilité
en renommant les modes ou en déplaçant un header public sans migration prévue.
Studio et headless consomment les mêmes services : UI, persistance, rapports,
timeline et rendu doivent refléter les configurations réellement appliquées.
Les ajouts doivent pouvoir être compris à partir d'un exemple minimal et du
contrat de la fonctionnalité, sans lire tout Engine ou l'historique des tickets.

## 7. Outillage et preuves

Le reviewer peut installer et utiliser les outils nécessaires dans les limites
des permissions de la machine. Réutiliser d'abord les runners existants ; ajouter
des contrôles reproductibles avec versions/configurations documentées.
Ne pas transmettre le dépôt à un service tiers sans autorisation correspondante.

- Compilation/format/analyse : compilateurs configurés, clang-format,
  clang-tidy, analyse statique complémentaire ; inspections CLion si disponibles.
- Architecture : graphe de dépendances, cycles, frontières public/privé,
  imports Java et contrôles de contrats/registrations.
- Duplication/complexité : outils AST, jscpd/CPD et examen humain des candidats ;
  garder exclusions justifiées et périmètre exact du rapport.
- Sécurité d'exécution : sanitizers, détection de races et injections de fautes
  sur les plateformes compatibles ; un outil indisponible reste signalé.
- Comportement/performance : [development.py](tools/test/DEVELOPMENT.md),
  [framework de régression](tools/test/NATIVE_REGRESSION.md), anciens contrats,
  corpus externe Recast, mondes modifiés, deux directions, profils optionnels
  et Java/publication selon le lot.

Mesurer temps de build/test, allocations, mémoire et latences des chemins
critiques avant/après. Une abstraction ne doit pas ajouter des allocations ou
du dispatch dans une boucle chaude sans évaluation. Ne pas relancer une campagne
lourde inchangée pour un changement documentaire ; élargir selon le risque réel.
Préserver les échecs, les preuves négatives et les oracles indépendants.
Ne pas détendre les seuils ni supprimer des cas pour valider une refactorisation.

Chaque optimisation doit porter un commentaire détaillé près de son implémentation :
mécanisme, hypothèses et invariants conservés, variables de taille et complexités
en temps/mémoire avant et après. Distinguer réduction de constante et changement
asymptotique ; préciser les parcours, allocations et destructions exclus d'un coût
local annoncé en O(1). Les mesures datées et les limites appartiennent au rapport
de validation ; un commentaire de complexité ne constitue pas une mesure de gain.

### Interdiction du hard coding métier

Règle permanente du 12 octobre : les valeurs métier réglables sont choisies par
l’utilisateur via la configuration publique de leur fonctionnalité. Vitesses,
accélérations, tolérances, distances, poids, horizons et budgets ne sont ni imposés
par des littéraux dans les algorithmes, ni remplacés silencieusement par un consommateur.
Quand une valeur est omise, le défaut provient de `config/navigation.schema.json`
et de ses constantes générées C++/C/Java ; aucune copie manuelle dans une structure,
un builder, le transport, Studio ou la persistence. Préserver unités, validation
et choix explicites sur tout le parcours jusqu’à l’implémentation.

Les identités mathématiques et contraintes structurelles/ABI sont distinctes des
réglages : nommer et justifier les constantes techniques non triviales par leur contrat, sans
en faire une politique métier cachée. Les coordonnées et résultats attendus de
fixtures restent dans les tests. Le baseline d’audit numérique décrit la dette
existante ; l’étendre ne permet pas d’admettre de nouveaux réglages écrits à la main.
Toute migration conserve les choix utilisateur et vérifie les consommateurs
concernés ; une correction locale ne qualifie pas tout le projet.

### Corrections générales, sans surajustement aux scènes

Règle permanente du 1er octobre : corriger la cause partagée derrière son contrat,
pour le code existant comme pour les ajouts. Aucun nom de scène, coordonnée de
fixture, effectif, ordre d'acteurs ni verdict attendu ne sélectionne un traitement
de production. Les décisions proviennent des capacités, des observations, de la
géométrie et de la configuration publique ; un paramètre n'est pas une exception
cachée calibrée sur un seul rapport.

Retenir le test qui échoue avant correction, puis varier les dimensions pertinentes :
échelle, translation/rotation, ordre, corps/dynamique, topologie et domaine. Vérifier
les consommateurs historiques et les bornes de travail. Les transformations ne
préservent que les propriétés prévues par le contrat (la gravité, par exemple,
interdit de supposer toute rotation équivalente).

Séparer sécurité, progression et performance. Un arrêt certifié ne prouve pas
l'arrivée ; des scènes réussies ne prouvent pas une garantie universelle. Énoncer
les hypothèses de faisabilité, résultats de refus et budgets, et conserver les
contre-exemples sans augmenter leurs seuils pour annoncer la réussite.

## 8. Mission du reviewer et ordre de migration

1. Inventorier le code actuel et les travaux non commités ; établir les sources,
   configurations, métriques et limites réellement observées.
2. Revoir chaque lot actif des quatre chantiers PLAN-001 **avant intégration**.
   Son auteur corrige contrat, responsabilités et duplication de son lot.
3. Cartographier tout le projet : kernel/runtime, domaines/algorithmes, Engine,
   ABI, Java, Studio, tests et tooling. Produire une matrice de couverture.
4. Prioriser les risques de corruption, concurrence, dépendances cycliques,
   comportements dupliqués et points à forte fréquence de changement.
5. Migrer par tranches fonctionnelles : tests de caractérisation, contrat,
   extraction, consommateurs, suppression de l'ancien chemin, validation.
   Une tranche laisse le dépôt intégrable et l'API cohérente.
6. Ajouter les gardes architecturaux reproductibles pour empêcher le retour
   des défauts corrigés, puis étendre la revue aux autres modules.

Le coordinateur attribue les fichiers et arbitre les interfaces partagées.
Un reviewer peut corriger, mais ne modifie pas simultanément un fichier possédé
par un autre agent. Les builds partagés et l'intégration Git restent coordonnés.
Les quatre fonctionnalités demandées restent à terminer ; un découpage propre
ne remplace pas leurs critères fonctionnels, physiques ou de performance.

## 9. Livrables et critères d'acceptation

Chaque constat indique : fichier/symbole, problème concret, impact, preuve,
contrat cible, correction, consommateurs et validation. Distinguer anomalie
confirmée, candidat à examiner et choix de conception à discuter.
Les constats ouverts alimentent ARCH-001 et le ticket propriétaire ; éviter
un second historique de tickets clos ou un journal de progression sans fin.

Pour accepter un lot, vérifier :

- [ ] Revue [SOLID](#solid-obligatoire) explicite du composant : propriétaire,
      extension/composition, substitution, capacités requises et sens des dépendances.
- [ ] Contrats et implémentations séparés, consommateurs dépendant des interfaces.
- [ ] Responsabilités et souspackages cohérents ; frontières contrôlées.
- [ ] Règles communes partagées, anciens chemins redondants retirés après audit.
- [ ] API/ABI/Java et consommateurs concernés cohérents ; refus explicites.
- [ ] Tests de caractérisation/non-régression et outils pertinents exécutés.
- [ ] Performances et allocations vérifiées si le chemin critique change.
- [ ] Documentation actuelle, diagramme utile et décision motivée si structurante.
- [ ] Commit autonome validé sur `main`, suivi mis à jour, limites encore ouvertes.

Ces cases sont un modèle de revue, pas une déclaration de travail effectué.
Une fonction courte, un faible taux de clones ou une suite verte ne suffisent
pas isolément à conclure « architecture propre » ou « zéro dette ».

## 10. Référence et décisions propres au projet

Lire le [texte de Guillaume Dua](https://gist.github.com/GuillaumeDua/950695f99b23fb13a934ac88bf27d828),
consulté le 29 septembre 2026. Il traite surtout de dette technique et annonce
un texte sur la programmation par interfaces. Nous retenons l'entretien continu,
le découplage, la séparation technique/fonctionnel, la revue systématique et la
documentation des décisions. Les obligations détaillées et critères ci-dessus
sont ceux de **ce projet**, pas des citations ni une spécification prêtée à l'auteur.

Conserver les décisions structurantes sous forme courte : problème, options,
choix, conséquences et preuve. Une documentation de l'état courant doit permettre
à un développeur ou à une IA de reprendre un module sans reconstituer des milliers
de lignes de chronologie. Réviser les anciennes consignes contradictoires lors
de leur migration ; cette décision utilisateur prévaut sur les conseils antérieurs.
