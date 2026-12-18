# RGN — Cahier des charges de la refonte

Version de travail du **5 novembre 2026**, à construire avec l’utilisateur.
Ce document distingue les exigences décidées des propositions à arbitrer.
Il ne certifie aucune fonctionnalité du futur moteur.

## 1. But et décisions utilisateur

RGN doit être un petit kernel de navigation multi-agent, générique vis-à-vis
du jeu et du moteur physique. Les premiers essais d’intégration seront dans
Minecraft. Le kernel reçoit la géométrie accessible, l’état observé des agents,
leurs objectifs et les mouvements que l’hôte sait réellement exécuter.

- **U01 — Repartir de zéro.** Supprimer maintenant l’ancien moteur et ses
  bindings ; suspendre les produits dépendants plutôt que conserver un runtime
  désactivé ou des API factices. Définir ensemble la nouvelle architecture,
  les règles de développement, le support et les bindings avant leur réalisation.
  Le 5 novembre, l'utilisateur délègue ensuite les choix techniques dans le
  produit convenu : les documenter avec au moins trois sources indépendantes
  pertinentes, alternatives et limites, puis les réaliser sans validation
  étape par étape. Demander seulement une intention produit manquante ou un
  changement de périmètre ; une nouvelle API n'impose pas une approbation.
- **U02 — Multi-agent.** Choisir des déplacements cohérents et naturels, avec
  une approche traditionnelle aussi simple que possible. Ce besoin ne désigne
  pas un éditeur d’arbres de comportement ni une IA de jeu générale.
  L'utilisateur réaffirme que chaque tranche doit préparer un multi-agent
  possible et facile à intégrer. La simplicité de composition future est un
  critère de conception immédiat, sans annoncer une coordination encore absente.
- **U03 — Mouvements hôtes.** Accepter des mouvements fournis par l’utilisateur :
  marche, saut, dash, wall-run ou autres modèles, avec coûts/priorités proposés.
  Leur faisabilité dépend du corps, de l’état, des capacités et de la géométrie.
- **U04 — Configurations.** Une configuration commune et des configurations
  différentes par profil doivent coexister. Aucun profil global imposé à tous.
  Les vitesses, distances, tolérances, poids, horizons et budgets sont publics,
  configurables et validés ; pas de réglages comportementaux cachés.
  Pour T13, l'utilisateur confirme : le catalogue commun fournit les mouvements
  disponibles et chaque profil sélectionne explicitement sa liste active. Ajouter
  un mouvement au catalogue ne l'active pas dans les autres profils.
  L'utilisateur approuve ensuite les recommandations sourcées : surcharges explicites
  par blocs, requêtes incapables d'ajouter une capacité physique, versions
  immuables pour les prochaines demandes avec interruption explicite, et
  partage sous quotas avec refus des réglages incompatibles. Sa réponse
  « Aller ça me va inscrit le et rerpenons l'objectif » autorise leur réalisation
  dans les propriétaires existants. Aucun nouveau moteur ou module n'en découle.
  Le contrat détaillé P01–P06 de T13 est ensuite explicitement confirmé :
  « Oui, implémente ce contrat ».
- **U05 — Familles extensibles.** Conserver le principe des registries pour la
  recherche statique, la recherche/réparation dynamique et incrémentale, le
  smoothing et le steering. Les algorithmes restent natifs, sans copie en Java.
  La couverture demandée inclut explicitement **Dijkstra, A*, LPA*, D* Lite et
  D***. Leur présence dans cette exigence ne signifie pas qu'ils sont implémentés.
  L'utilisateur approuve ensuite T15 P01–P08 : graphe révisable à identités
  stables, changements immuables partagés, sessions isolées bornées, LPA* d'abord,
  coûts nuls conservés avec départage structurel par nombre de transitions et
  raccord physique commun. Un remesh sans correspondance exige une nouvelle
  recherche explicite. Il demande de revérifier les sources de bonnes pratiques.
  Il approuve ensuite T15 P09–P12 : session possédant planning et unique autorité
  existante, composition dans le builder commun, snapshots possédés distincts du
  monde courant et quotas incrémentaux dans la configuration commune/profils.
- **U06 — Steering complet et composable.** Le [document utilisateur archivé](https://github.com/Melon-Trick/RGN/blob/6a492ecfc347a1b9636f717c672a273e97aa8b5d/docs/edgn/steering.txt)
  est une entrée du cahier des charges, pas une implémentation existante.
  Il inventorie 126 entrées et propose des axes combinables, notamment distance,
  mouvement tangentiel et orientation. Prévoir l’implémentation et le builder
  en C++ ; exposer ensuite les mêmes capacités aux bindings retenus.
- **U07 — Sobriété.** Faible mémoire, peu d’allocations et petit socle de code.
  La performance est un critère d'acceptation de chaque lot et du projet
  entier. Mesurer et optimiser les chemins dominants du noyau, des bindings
  Java/JNI et de Studio, y compris les volumes retenus par les outils de
  développement. Le nombre de fichiers ou de lignes reste un indicateur
  d'organisation.
- **U08 — Très longue distance.** Prévoir des destinations éloignées sans charger
  le monde entier ni détailler tout le déplacement dans la mémoire de chaque agent.
- **U09 — Studio et profilage.** Conserver les matériaux utiles de Studio,
  les fixtures et FlameGraph. Le futur moteur ne dépend pas de ces consommateurs.
- **U10 — Production et fichiers.** La reconstruction à partir de fichiers pour
  les tests Studio relève du mode développement. Aucune reconstruction de projet,
  compilation, collecte de rapports ou écriture persistante implicite en production.
  Préciser ensemble les mises à jour de navigation en mémoire et les données
  précompilées éventuellement fournies explicitement par l’application.
- **U11 — Justification.** Chaque choix de conception/algorithme proposé doit
  avoir au moins trois sources solides, avec apport, limites et alternatives.
  Une exigence utilisateur est tracée comme telle, sans inventer trois preuves
  scientifiques pour une préférence produit. Ne pas compter trois pages d’une
  même publication comme trois travaux indépendants.
- **U12 — Livraison.** Petits commits cohérents, titres classiques `docs`,
  `chore`, `feat`, `fix`, `perf`, etc. ; push des unités terminées. Supprimer les
  chemins remplacés et les dossiers devenus vides. Travailler avec un seul agent.
- **U13 — Pilotage.** L’objectif Codex suit [objectif.md](objectif.md). Chaque
  tâche y expose contexte et décisions ; après validation, documenter sa
  réalisation dans `docs/`, puis remplacer entièrement son contexte actif.
- **U14 — Revue préalable.** Proposer l’organisation C++ pour revue utilisateur
  avant de la réaliser. La préférence pour des sous-projets Gradle est confirmée ;
  [l’organisation détaillée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md) a ensuite été approuvée et sa
  réalisation autorisée. Les choix d’API et de bindings restent à qualifier.
  Le 5 novembre, il demande de ne plus solliciter une validation à chaque étape
  d'architecture : les décisions dans le périmètre convenu sont déléguées,
  fortement sourcées selon U11, expliquées et testées. Solliciter seulement une
  intention produit manquante ou un changement réel du périmètre.
- **U15 — Sources et diffusion.** Pas de dépendance de production à un projet
  GitHub externe, de sous-module ou de récupération de sources tierces pendant
  le build/runtime. Du code sélectionné peut être intégré et maintenu dans le
  dépôt après revue, avec révision, provenance, modifications et licence conservées.
  Phase closed source ; une ouverture ultérieure reste une possibilité, pas une
  décision de licence. Les droits du code et des notices existants sont conservés.
  La chaîne d’outils et les sources documentaires ne sont pas des bibliothèques
  de production ; leurs versions et installations restent explicites.
- **U16 — Reprise Studio.** Reprendre les bases utiles du Studio de test ancien,
  les adapter au nouveau kernel et requalifier ses scénarios. Conserver son
  intérêt pour l’édition, le rendu et le profilage sans réintroduire ses anciennes
  politiques de navigation ou afficher comme disponibles les capacités non portées.
- **U17 — Deux premiers parcours Studio.** L'utilisateur précise la première
  démonstration : mouvements basiques, dash et sauts entre plateformes au sol ;
  un second test permet de voler en évitant des objets dans l'espace. Qualifier
  Ground et Volume sur des scènes modifiables, sans confondre ce vol avec une
  navigation sur des surfaces superposées. Cette sélection ne retire pas les
  exigences multi-agent ou très longue distance du produit final.
- **U18 — Socle approuvé et unifié.** L'utilisateur approuve les
  [contrats Ground/Volume et mouvements](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md), avec un produit
  unifié : géométrie, ressources, recherche et résultats partagés, adaptations
  de domaine cohésives. Cette approbation autorise la réalisation ; elle ne
  certifie ni les futurs algorithmes ni leurs performances.
- **U19 — Builders C++ haut niveau.** L'utilisateur décrit le corps de l'agent,
  ses capacités/mouvements, son objectif, la géométrie/les requêtes hôtes, les
  configurations communes/profils et les stratégies de recherche, smoothing,
  steering, évitement/ORCA et coordination. RGN fournit les services et compose
  ces choix dans un kernel commun. L'utilisateur ne réécrit pas les algorithmes
  de navigation pour créer un agent ou ajouter une déclaration de mouvement.
- **U20 — Mouvements déclaratifs, pas comportements nommés du kernel.** Walk,
  jump, dash, vol ou wall-run sont des descriptions de l'utilisateur/hôte, avec
  conditions, phases/contrôles, limites et coûts. RGN interprète et compose des
  primitives génériques, puis interroge la géométrie/les contacts/la physique de
  l'hôte. L'utilisateur confirme « données + requêtes hôte », avec une extension
  de prédiction possible si un mouvement dépasse les primitives disponibles.
  Aucun nom de mouvement ne déclenche une branche dédiée dans le kernel ; retirer
  ses factories publiques walk/jump/dash/flight et leurs alias devenus inutiles.
  Studio fournit ses déclarations de démonstration. Une déclaration hors capacités
  est refusée explicitement ; le nom et quelques paramètres ne suffisent pas à
  déduire arbitrairement une physique inconnue.
- **U21 — Mondes 2D, 2,5D et 3D.** Même kernel et services de recherche/mouvement,
  avec providers et capacités adaptés : plan 2D, surfaces avec relief/niveaux et
  passages 2,5D, libre espace 3D. Déclarer repère, unités, corps et contraintes ;
  ne pas confondre dimension du monde, représentation et locomotion. Pas de copie
  des solveurs par dimension ni de projection implicite supprimant une dimension
  pertinente. Qualifier ces trois usages, y compris leurs transitions supportées.
- **U22 — Priorité à la frontière générique.** Le brainstorm global reste
  l'autorité ; une démonstration ne redéfinit pas le produit. Avant d'étendre les
  parcours, corriger l'API qui impose des modèles nommés du banc au kernel et
  matérialiser les builders et contrats de composition. Un service absent ne
  doit pas apparaître disponible par une option de builder factice.
- **U23 — Pilotage d'un joueur et anticipation du regard.** L'utilisateur
  distingue une locomotion qui avance dans son axe d'un joueur contrôlé
  par clavier et caméra. L'adaptateur joueur doit traduire le vecteur de
  déplacement en commandes directionnelles selon la vue et les touches
  configurées, dont ZQSD. Le regard anticipe les passages importants selon
  leur difficulté. Un saut complexe privilégie les repères utiles à
  l'appel ou à la réception. Les déplacements simples laissent davantage
  de liberté au regard. Garder la locomotion et la caméra composables
  et vérifier le mouvement effectivement réalisé. Le suivi adaptatif de
  l'allure et du regard s'active explicitement par profil.
- **U24 — Smoothing composable et extensible.** Un profil doit pouvoir
  chaîner des algorithmes de smoothing dans un ordre explicite, chacun
  étant utilisable seul ou dans une composition compatible. Catmull–Rom
  et la descente de gradient font partie du catalogue demandé. Les
  familles pertinentes pour la navigation sont sélectionnables selon
  le domaine, les capacités et les ressources. Les extensions utilisent
  le même contrat que les algorithmes natifs. Préserver les jonctions,
  événements et contraintes du corps, puis qualifier les passes seules
  et les compositions qui publient un mouvement.

- **U25 — DSL robotique fluent et bindings.** Le C++ définit la composition
  des profils, demandes et sessions. Les chaînes assemblent corps hôte,
  mouvements choisis, domaines, recherche et réparation, passes de
  lissage, steering, évitement, politiques de reprise et quotas.
  Prévoir des opérateurs de composition et des conditions sur les
  observations. Organiser le vocabulaire natif en catalogues par famille.
  Java expose une façade fluide et de véritables appels aux propriétaires
  natifs. La parité porte sur les choix, les réglages, les quotas, les
  callbacks de l'hôte, le pilotage et les diagnostics du contrat public C++.
  Pour une capacité avancée que la chaîne fluide ne couvre pas encore,
  documenter l'entrée Java directe ou inscrire l'écart au backlog. Chaque
  tranche se qualifie en C++ et en Java sur un hôte de test générique avant
  une intégration Minecraft. Une syntaxe textuelle peut être étudiée
  ultérieurement au-dessus du même contrat.
  Le 9 novembre, l’utilisateur réaffirme que le DSL doit être de base en
  C++ : Java expose ce contrat et ne le définit pas séparément.
  Le 13 novembre, l'utilisateur demande une méthode réellement maintenable
  pour plusieurs langages, notamment Rust, en citant la génération de RFUI.
  Réduire la ressaisie des signatures/conversions et faire découler les bindings
  du contrat C++ commun. Le choix d'un générateur reste une décision technique
  à documenter et qualifier ; cette demande ne valide pas un outil particulier.

- **U26 — Découverte des franchissements.** Proposer des liaisons à partir
  de la géométrie et des mouvements choisis par le profil. Montrer les
  propositions admises et les motifs physiques des refus dans Studio.
- **U27 — Sélection d'une destination.** Filtrer et comparer des positions
  candidates selon leur accessibilité physique, le coût de trajet et les
  observations fournies par l'application.
- **U28 — Trajet partiel explicite.** Autoriser par configuration un trajet
  vers un arrêt validé lorsque le but complet reste inaccessible. Exposer
  la destination originale, l'arrêt et la cause qui conditionne la reprise.
- **U29 — Préférences de corridor.** Exposer un choix typé entre temps de
  parcours et marge aux obstacles. En tenir compte pendant le choix de
  l'itinéraire, avec amélioration de sa trajectoire sous contrôle physique.
  Le DSL permet aussi à l'intégrateur de sélectionner son propre mode
  selon le contrat de la famille. Le catalogue des modes intégrés
  coexiste avec cette extension. Celle-ci conserve les validations,
  les révisions et les budgets du propriétaire qui l'exécute.
- **U30 — Portabilité du SDK.** Livrer le noyau C++ et les bindings C
  et Java/JNI pour Windows, Linux et macOS, en x64 et ARM64. Chaque
  couple doit compiler, installer et exécuter un consommateur natif.
  Studio reste un outil de développement hors de cette qualification.
  Indra consomme un seul JAR Java, avec les bibliothèques JNI assemblées
  par cible et sélectionnées au démarrage. La publication de développement
  remplace la version `1.0.0` dans Maven Local à chaque mise à jour.
- **U31 — Streaming régional par frame.** L'hôte fixe les enveloppes de
  travail du passage propriétaire, les plafonds de soumission et de
  publication et la mémoire du détail partagé. La recherche peut signaler
  le détail manquant sans attendre un worker. Le corridor détermine ce qui
  peut être préchargé. Une révision retirée ne peut plus être publiée.
- **U32 — Recherche any-angle.** Exposer Theta* et Lazy Theta* comme
  stratégies distinctes du registre natif et du DSL, en commençant par
  Volume. Chaque raccord publié doit être exécutable par le modèle de
  mouvement choisi pour le corps et la révision courante. La recherche
  et la validation partagent les quotas explicites de la requête.
- **U33 — Machine d'états et missions Robot.** Le DSL définit en C++ une
  machine d'états générique avec des états et transitions explicites,
  des événements et des faits typés, une mémoire par instance et des
  actions interrompables sous quotas. Il compose des conditions avec
  AND, OR, NOT et XOR et des décisions avec IF, THEN, ELSE IF et ELSE.
  Les observations indisponibles ont un traitement explicite.
  Le builder `Robot` raccorde les missions à l'hôte, aux profils et
  aux autorités existantes de RGN. La mission coordonne ses intentions.
  La navigation prépare, autorise et confirme chaque mouvement.
  Java expose le contrat natif et les mêmes résultats.

### Portée du brainstorm conservée

Les rappels de l'utilisateur sur les builders, les mouvements déclaratifs et les
dimensions précisent le brainstorm commun ; ils ne constituent pas un nouveau
produit à faire approuver à chaque tranche. Les exigences restent applicables
même quand un exemple Studio n'en exerce qu'une partie.

| Besoin convenu | Conséquence pour les réalisations | Exigences |
| --- | --- | --- |
| Un kernel qui compose les services | Builders haut niveau, contrats substituables et registries ; pas de moteur ou de solveur recopié par domaine. | U05, U18, U19 |
| L'hôte décrit les mouvements qu'il sait exécuter | Données et requêtes géométrie/contacts/physique ; pas de comportement réservé walk/jump/dash dans le kernel. Extension explicite si les primitives ne suffisent pas. | U03, U20 |
| Des déplacements naturels et configurables | Profils communs et particuliers ; recherche, réparation, smoothing, steering et évitement compatibles avec les capacités physiques. | U02, U04–U06, U19 |
| Plans, surfaces et espace libre | 2D, 2,5D et 3D partagent les services ; corps, repères et transitions supportées sont explicites. | U18, U21 |
| Un produit utilisable au-delà des démonstrations | Multi-agent, faible mémoire, très longue distance, Studio/profilage et futurs bindings demeurent au périmètre. | U02, U07–U10, U16–U19 |

Cette table relie les demandes ; elle ne déclare aucune capacité implémentée.
[remaining.md](remaining.md) porte leur avancement et [objectif.md](objectif.md)
la tranche en cours. Les choix techniques dans ce périmètre sont délégués selon
U14 ; seules une intention produit manquante ou une modification du périmètre
nécessitent un arbitrage utilisateur.

## 2. Propositions initiales et périmètre retenu

Les propositions suivantes synthétisent les sources. L'organisation T02 et les
[contrats T05](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md) ont depuis été approuvés dans leur périmètre ;
les autres arbitrages restent ouverts. Aucune publication ne valide à elle seule
l’architecture de RGN. Les références détaillées et leurs
limites sont dans le [dossier de recherche](tools/test/refoundation_sources.md).

| ID | Proposition, sans décision d’implémentation | Fondements distincts |
| --- | --- | --- |
| P01 | Séparer choix du trajet, validation des mouvements et suivi/steering, avec petits contrats substituables. | S01, S02, S03 |
| P02 | Distinguer contraintes physiques impératives et préférences/coûts configurables par profil. | S02, S04, S11 |
| P03 | Représenter un mouvement par ses conditions, une évolution prévue, sa durée et son état final ; revalider après modification. | S02, S03, S01 |
| P04 | Combiner navigation globale et évitement local compatible avec la locomotion ; traiter explicitement les blocages. | S01, S05, S10 |
| P05 | Partager le monde, borner les recherches et conserver seulement l’état incrémental utile, sans prétendre à une mémoire globale O(1). | S06, S07, S08 |
| P06 | Pour la longue distance : représentation globale compacte, détail local progressif et résidence contrôlée. | S09, S12, S13 |

Pipeline de discussion, **pas un nouveau framework à implémenter tel quel** :

```text
Objectif + état observé + configuration effective du profil
  → possibilités de déplacement et navigation globale
  → mouvements validés et chemin local
  → smoothing compatible
  → suivi / steering / évitement autorisé
  → commandes à l’hôte → observations réelles
```

Les cinq anciens rôles Intent/Candidate/Certificate/Admission/ExecutionAuthority
ne sont pas imposés comme structure de la refonte. Les obligations utiles
(validité, publication cohérente, propriétaire du mouvement) restent à exprimer
simplement ; aucun propriétaire, wrapper ou type n’est conservé par son seul nom.

## 3. Contrats fonctionnels à préciser

### Profils et configuration commune

L'ordre commun → profil → surcharges de requête autorisées est approuvé dans
[D05 des contrats de navigation](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md). Réaliser cette résolution,
préciser les règles de fusion, les paramètres surchargeables et le moment
d’application d’une modification.
Le résultat doit être observable : valeur effective, provenance et révision.
Deux agents peuvent partager un profil sans partager leur état mutable.
Les contraintes de sécurité ne deviennent pas négociables par un poids de coût.
Pour la première tranche, D05 retient le coût scalaire additif et la priorité
comme départage à coût égal. D'autres politiques demandent un arbitrage distinct.
Le [premier résolveur natif](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#navigation-composition) qualifie les
sections de navigation et leur provenance ; le catalogue commun des déclarations
de mouvements/capacités et sa politique de changement restent à préciser.

### Mouvements et exécution hôte

L'entrée habituelle est une déclaration produite par les builders C++, avec
requêtes hôtes ; un modèle programmé est une extension avancée, pas une obligation
pour déclarer chaque dash. Les conditions et phases sont explicites : leur
composition doit conserver l'état complet et la validité entre les jonctions.
Les noms des mouvements et leurs valeurs appartiennent à l'application. Le kernel
possède les interpréteurs/primitives et services réutilisables, pas un fichier de
logique par comportement de démonstration.

Décrire les entrées nécessaires : position, orientation, vitesse, corps, contacts,
capacités et ressources pertinentes. Une extension déclare préconditions,
prédiction bornée, coût, durée, terminaison, interruption et commandes exécutables.
La validation vérifie le mouvement du corps, pas seulement ses deux extrémités.
L’hôte applique la physique ; une prédiction n’est pas une garantie d’exécution.
Observer les écarts et définir leur conséquence : continuer, réparer, replanifier,
attendre ou refuser. Pas de téléportation ou de succès fabriqué pour masquer l’écart.

### Steering et smoothing

Classer les 126 entrées de [l'inventaire de steering](tools/test/steering_coverage.csv) en primitives, compositions,
objectifs de navigation et comportements relevant de l’application. Ne pas créer
126 implémentations indépendantes ni figer cet inventaire en enum géant.
La couverture de chaque entrée sera explicite : native, composée, hôte ou différée.
Définir les combinaisons translation/orientation, priorités et incompatibilités.
Une modification de courbe respecte contacts, transitions et dynamique ; un saut,
un dash engagé ou un wall-run n’accepte pas toute correction de vitesse ORCA.
Mesurer continuité, variations de vitesse/accélération et oscillations ;
« humain » nécessite aussi une appréciation visuelle, pas seulement un statut réussi.

### Multi-agent

Distinguer agents coopératifs, acteurs externes observés et obstacles statiques.
Un mob inconnu est pris en compte selon son observation et le modèle d’incertitude
retenu, sans supposer sa coopération. Définir le voisinage pertinent, la priorité,
l’attente et le traitement des passages étroits. ORCA est un candidat, pas une
preuve d’arrivée générale ; CBS n’est ni reconduit ni exigé dans cette refonte.
Documenter les hypothèses, cas non pris en charge et refus sous budget.

### Très longue distance

La destination peut être hors de la zone détaillée résidente. Définir les données
globales disponibles et distinguer trajet confirmé, corridor partiel, information
manquante et absence de chemin. Sans topologie disponible, ne pas promettre de
trouver un passage inconnu. Définir acquisition, anticipation, éviction et invalidation
des régions et liens ; borner mémoire et travail sans conserver toutes les étapes.
Traiter changements de profil, transitions de domaine et modifications lointaines.
Qualifier la précision des coordonnées éloignées et la continuité entre repères
sans choisir aujourd’hui une représentation numérique par habitude.
La distance cible, les dimensions de monde, les budgets et la qualité attendue
doivent être fixés ensemble avant toute revendication de performance.

## 4. Architecture, support et bindings — arbitrages ouverts

| Sujet | Questions à résoudre ensemble avant implémentation |
| --- | --- |
| Petit kernel C++ | Responsabilités minimales, dépendances autorisées, formes des contrats, ownership et modèle d’exécution ? |
| Support technique | Quels mécanismes réellement partagés : mémoire, erreurs, identités, tâches, diagnostics ? Préférer la bibliothèque standard ; extraire un helper lorsqu’un usage réel le justifie, sans méga-package `support`. |
| Extensions | Registrations natives et hôtes, cycle de vie, annulation, capacités, concurrence et coût des callbacks ? |
| Bindings Java | Frontière C ou autre transport, génération, gestion mémoire, exceptions, callbacks, batching et coût des traversées ? Pas de reprise automatique de l’ancienne ABI/FFM. |
| Génération | Quelle source d’autorité pour identifiants, configuration et ABI ? Quelles sorties générées et contrôles de dérive ? Outil à comparer avant sélection. |
| Build et organisation | Produits livrables et modules minimaux ; rôle de Gradle/CMake et support des plateformes à convenir. Ne pas réintroduire un module par helper. |
| Mondes | Partage des contrats Ground/Volume/Surface, propriétés spécifiques et stratégies de représentation réellement nécessaires à la première livraison ? |
| Studio | Quelles parties du rendu, de l’édition et du replay reprendre ? Nouveau raccord au kernel sans conserver sa logique de navigation ancienne. |

Le support et les bindings servent les contrats décidés ; ils ne dictent pas une
seconde implémentation des algorithmes. Le futur développement doit permettre
d’ajouter une stratégie sans modifier tous les consommateurs.

## 5. Ressources, mesures et critères d’acceptation

Chaque famille possède des limites publiques : travail, mémoire temporaire,
mémoire retenue et annulation. Distinguer mémoire du monde, par profil, par agent
et par recherche, ainsi que pic et régime établi. Les tailles des entrées et
coûts des callbacks font partie des mesures. Ne pas inventer ici des plafonds
universels ni augmenter des défauts pour faire passer une scène.

Prendre une référence reproductible avant la modification. À machine,
compilation optimisée, entrées, quotas et résultats comparables, mesurer la
latence médiane et de queue hors profilage, puis relever travail, allocations,
pic mémoire et mémoire retenue. Augmenter la taille ou le nombre d'agents
pour observer la croissance avec des entrées déclarées. Noter le nombre de
répétitions et la dispersion. Mesurer les traversées JNI et les temps de
frame Studio quand ces couches sont concernées.

Utiliser FlameGraph pour localiser les coûts CPU et les outils existants
pour isoler les allocations natives et JVM. L'amélioration se vérifie sur
la mesure répétée hors instrumentation. Pour une capacité nouvelle, établir
son coût sur un cas représentatif et vérifier aussi le chemin existant où
elle est désactivée. Corriger les régressions reproductibles et documenter
le coût nécessaire des nouvelles garanties. Conserver les résultats et les
commandes utiles. Les sorties de développement sont explicites et bornées.
[FlameGraph](https://www.brendangregg.com/flamegraphs.html) ·
[Google Benchmark, protocole de mesure](https://google.github.io/benchmark/user_guide.html) ·
[Oracle, Java Flight Recorder](https://docs.oracle.com/en/java/javase/25/troubleshoot/diagnostic-tools.html).

Chaque lot qualifie **trois à cinq catégories pertinentes**, avec variations
utiles, sans lancer les campagnes de composants non modifiés. Exemples à adapter :

- Profils : commun seul, surcharge valide, surcharge refusée, changement en cours.
- Mouvements : réalisable, impossible, source modifiée, interruption, écart hôte.
- Steering : primitives, axes composés, limites physiques, interaction locale,
  transitions ; apprécier aussi stabilité et qualité visuelle.
- Multi-agent : croisement, contre-flux, passage étroit, acteur non coopératif,
  insuffisance de budget ; distinguer sécurité et arrivée effective.
- Longue distance : régions absentes, chargement/éviction, modification lointaine,
  changement de repère, trajet aller/retour sous mémoire bornée.

Le corpus nouveau reprend des fixtures utiles et des cas externes ; les anciens
résultats ne qualifient pas le nouveau kernel. Une impossibilité ou un manque
de données reste un résultat explicite, pas un test à contourner.

## 6. Ordre de travail

1. Retirer l’ancien moteur, les bindings et les automatismes devenus obsolètes ;
   garder les matériaux de reprise utiles, leurs licences et leur statut explicite.
2. Arbitrer ensemble le noyau minimal, le support, les bindings, les profils et
   les objectifs mesurables. Documenter alternatives et trois sources par choix.
3. Réaliser une petite tranche verticale exécutable, choisie ensemble, avant
   d’élargir le catalogue ou d’intégrer tous les domaines.
4. Valider cette tranche sur l’hôte, dans Studio et sous profilage lorsque leurs
   nouveaux raccords existent ; enlever les références remplacées.

La suppression de l’ancien produit n’est pas une livraison du nouveau.
