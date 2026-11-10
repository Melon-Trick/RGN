# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 demandent de grands chaînages définis d'abord en C++, puis exposés par
de vrais bindings : corps hôte, mouvements sélectionnés, routing/réparation,
smoothing ordonné, steering multi-axes, évitement, reprise, limites et ouverture
d'un agent vers un but. U04/U07 imposent configurations communes/par profil et
ressources publiques ; U20 conserve les mouvements chez l'hôte. Les opérateurs
et conditions composent les services réels, sans seconde IA générale.

La composition doit détenir ses entrées jusqu'à résolution, respecter unités,
absence/zéro, versions, permissions et quotas. Le kernel calcule et valide ;
Java transporte et reflète ses capacités. Les familles/algorithms gardent leurs
implémentations. Aucun choix factice pour un service absent, modèle d'hôte
transformé en comportement du kernel ou nouvelle autorité concurrente.

Les preuves acquises et leurs limites sont dans les propriétaires documentaires :
[profils natifs](docs/kernel.md#native-profile-subchains),
[steering fluent natif](docs/build.md#native-profile-steering-subchain),
[programme natif possédé](docs/kernel.md#owned-steering-program),
[choix imposé par le profil](docs/kernel.md#profile-steering-program),
[parité des couches Java](docs/build.md#java-profile-steering-choice),
[transport de la recette choisie](docs/build.md#steering-selected-data-source) et
[phases programme publiques Java](docs/build.md#java-steering-program-phases).
Elles ne prouvent pas encore le grand DSL complet. L'[audit de couverture](docs/build.md#binding-contract-coverage)
et remaining.md restent l'état global ; compteur 17/22, sans case fermée par
la seule disponibilité d'un transport.

### Action courante — P36 — Ouverture native agent/monde/but et reprise

Contexte vérifié dans les headers : NavigationProfileBuilder compose routing,
smoothing et steering sur la résolution existante. NavigationBuilder possède
body/configuration/planning/search/providers et build/buildSession ;
NavigationSession conserve le planning et au plus une MovementExecution.
Ces owners doivent porter la composition demandée, sans seconde architecture.
Leur existence ne démontre pas encore une grande chaîne possédée cohérente.

Le produit visé reste la chaîne approuvée : profil configurable par familles,
puis navigation.agent(agentId).usingProfile(profile).in(world).goal(destination)
et ouverture explicite avec hôte/ressources. La syntaxe exacte doit suivre les
vrais contrats, pas devenir une façade vide. Java n'est pas la base du DSL.

#### Prochaine action concrète

1. Lire les implémentations/consommateurs de NavigationProfileBuilder,
   NavigationBuilder et NavigationSession ; cartographier corps, catalogue,
   providers Ground/Volume/source mixte, snapshots, but et réparations. Inspecter
   aussi les contrats de following/recovery et les chaînes Java rgn/dsl pour
   identifier ce qui est déjà composé et les lacunes effectives.
2. Définir avant code l'assemblage natif minimal qui exprime la chaîne entière,
   avec propriété des entrées, unicité de l'autorité, erreurs et fermeture.
   Comparer extension des builders existants et agrégat de valeurs typé ; ne pas
   créer un owner/framework parallèle ou une classe/header par preset.
3. Consigner ici chaque décision avec justification, alternatives, limitations et
   au moins trois travaux indépendants pertinents. Rechercher les pratiques
   primaires adaptées au point réel, sans demander une nouvelle approbation
   d'architecture déjà déléguée par l'utilisateur.
4. Implémenter une tranche native qui relie réellement profil/corps/monde/but
   aux owners existants. Définir son scope dans tools/test/DEVELOPMENT.md avant
   tests. Supprimer les chemins remplacés avec leurs consommateurs après audit
   builds/CI/scripts/docs/tests ; préserver les contrats encore consommés.
5. Exposer ensuite le même contrat C/Java, avec signatures/layouts/quotas,
   callbacks, inspections et durées de vie qualifiés. Une simple syntaxe fluide
   Java ne remplace pas la détention native ou la physique.

Requête, contexte durable et sous-chaîne de suivi sont archivés ci-dessous. Les
prochains choix de reprise globale partent des mêmes owners ; l'analyse et la
décision sourcée précèdent leur implémentation.

#### Unité courante — P36c2 — politique globale de reprise native

[Contexte capturé](docs/kernel.md#native-navigation-context) et
[suivi fluent natif](docs/kernel.md#native-profile-following-chain) composent maintenant
les owners existants. [Décisions/sources](docs/architecture.md#native-profile-following-chain)
et [preuves](docs/build.md#native-profile-following-chain) sont archivées.
Le profil possède ses clés/poids/axes et le cap de récupération de guide ; ni ce
cap ni les tests de jonction ne prouvent la politique globale demandée.

Point de départ vérifié : MovementExecution::canRecover n'essaie un pont qu'à
une jonction cohérente en temps/contact/hostState, sans régional/coordination/
boundary ni interruption déjà engagée. La préparation respecte modèles, fences,
événements, coût et physique. Aucune distance/erreur de vitesse ne distingue
universellement petit et grand écart. Une déviation refusée ou un monde périmé
passe par fail/interruption/reçus. NavigationSession::reanchorFromStop existe déjà,
avec état arrêté observé, ancrage canonique/connector et grant explicite.

Prochaine action concrète : lire ces chemins et leurs consommateurs avant de
choisir la représentation de politique. Séparer tolérances de validation physique,
conditions comportementales de reprise et preuves d'autorité. Cartographier les
cas supportés (jonction, suivi orienté/avoidance, phase en cours, monde périmé,
arrêt observé) vers les capacités réelles, sans faire croire qu'une tentative de
raccord bornée couvre toute perturbation. Consigner les lacunes nécessaires au
produit plutôt que les transformer en succès ou retirer leur périmètre.

Définir ensuite une politique native typée, détenue par le profil et sélectionnée
sur observations fraîches, qui compose les services réellement disponibles pour
rejoinPath/stopThenReplan/waitForObservation. Les seuils/durées/caps sont publics,
avec unités et absence/zéro distincts. Pas de seuil fondé implicitement sur les
tolérances physiques, pas de callback opaque d'action, deuxième autorité ou boucle
de retry indépendante du planning. Examiner une extension des limites de recovery
et un résultat de décision typé avant d'introduire un nouvel owner.

Invariants : tant que l'autorité est engagée ou inconnue, une politique ne peut
pas promettre une attente sans sûreté, remplacer l'exécution ou libérer le corps
sans reçu observé. Après stop, reprendre exige état frais, identité/capacités du
graphe, worlds cohérents et ressources fournies explicitement. Remesh sans mapping
requiert restart. Distinguer une replanification sur la session réparable d'un
redémarrage qui a besoin de nouveaux inputs ; ne pas fabriquer un grant, un
ancrage ou une configuration principale perdue. Auditer ce qui doit être retenu
par la session depuis le profil main/repair, sans cloner les tables par agent.

Avant code : décisions, justification, alternatives, limites et au moins trois
travaux primaires indépendants pertinents (suivi/contraintes physiques,
replanification et ownership/publication). Rechercher les sources pour le point
réel, et confronter leurs hypothèses aux modèles hôte. L'architecture reste
déléguée ; aucune validation étape par étape à demander à l'utilisateur.

Avant tests : trois à cinq catégories ciblées dans tools/test/DEVELOPMENT.md,
avec petites/grandes déviations, refus physique/monde périmé, propriété,
ressources exactes/insuffisantes et séquences stop/reçus/reprise sur Ground/Volume.
Conserver régressions directes seulement, arbres/paquets existants. Puis exposer
contexte/suivi/reprise en C/Java depuis le même contrat C++, avec leurs capacités,
quotas/callbacks/diagnostics. La nouvelle chaîne following n'est pas encore dans
la façade fluide C/Java ; l'entrée directe NavigationSections.Following reste
disponible. Le DSL complet T172 et le backlog global restent ouverts.

##### Décision d'implémentation P36c2 — politique d'exécution possédée

L'audit confirme que Session ne conserve que sa configuration sélectionnée
(repair si présente). Une reprise automatique de la stratégie principale serait
donc incorrecte. Cette unité raccorde la décision et l'arrêt aux owners existants ;
elle ne fabrique ni nouvelle recherche statique, ni ancrage, ni grant.

- D1 : NavigationRecoverySettings est une valeur optionnelle de
  MovementExecutionSettings, donc de la section execution existante. Un proxy
  natif execution(limites).recovery(politique).end() la copie dans le profil.
  Les permissions/provenances/versions restent celles de cette section entière,
  sans fusion implicite et sans table ou owner par règle. Une absence conserve
  le contrat existant ; une politique explicite sans enveloppe rejoin désactive
  les ponts ordinaires. Les deux erreurs maximales sont finies, non négatives,
  en unités monde et unités monde/seconde ; zéro est exact, jamais un défaut.
- D2 : à une jonction temporelle/contact/hostState admissible, l'enveloppe
  supplémentaire autorise seulement l'essai du pont existant. Un grand écart,
  une phase en cours, un mode sans pont ou un refus physique passe par le même
  fail/interruption. Les tolérances de mesure ne déterminent pas ces seuils.
  Aucun saut de fence, capacité orientée/coordonnée inventée ou obstacle ignoré.
- D3 : deux continuations typées, après déviation/refus du pont et après entrée
  périmée, choisissent stop, replan ou waitForObservation. ExecutionReport porte
  l'action sélectionnée et la preuve séparée stopObserved. Replan/attente sont
  des intentions après arrêt, pas une promesse de chemin ni une attente en marche.
  Reçu inconnu conserve la commande et l'autorité inconnue ; seule l'interruption
  appliquée, libre et physiquement arrêtée établit stopObserved. Le raccord appliqué
  efface son intention transitoire. Le problème physique d'origine reste visible.
- D4 : l'hôte conduit ensuite reanchorFromStop avec observation fraîche, ancrage/
  connector canonique, version et grant explicites. Les capacités manquantes
  restent requiresRestart. Garder les contrats existants évite un deuxième owner
  de reprise, une copie du graphe et une replanification à chaque observation.
  Les suites arrêt/session existantes sont des régressions directes ; ce lot
  ne ferme pas la reprise générique en milieu de phase, la rétention main/repair
  pour restart, ni l'exposition du nouveau chaînage en C/Java.

Alternatives rejetées : déduire les seuils des tolérances physiques ; callback
opaque qui effectue une action ; nouveau contrôleur de reprise ; redémarrage
automatique sans grant/source canonique ; nouvelle section de configuration
pour quelques valeurs déjà cohérentes avec execution. Temps/espace de décision
O(1), sans allocation ; le scan de W phases et la physique gardent leurs limites
et crédits existants, sans augmentation implicite. Pas de revendication de gain CPU.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [Coulter, Pure Pursuit, 1992, §4](https://publications.ri.cmu.edu/storage/publications/pub_files/pub3/coulter_r_craig_1992_1/coulter_r_craig_1992_1.pdf) :
   le lookahead influence la reprise et le suivi ; les limites dynamiques du
   véhicule ne sont pas couvertes par la seule construction géométrique. RGN
   conserve ses modèles hôte et n'en déduit aucun seuil universel.
2. [Fox, Burgard et Thrun, Dynamic Window, 1997, §3](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) :
   distinguer préférence, atteignabilité et possibilité d'arrêt. Le modèle
   synchro-drive de cette publication ne valide pas les mouvements génériques
   RGN ; l'arrêt confirmé reste une obligation du contrat de l'hôte.
3. [Koenig et Likhachev, D* Lite, 2002](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) :
   la réutilisation de recherche dépend des états et changements du problème.
   Elle ne fournit ni contrôle moteur, ni identité canonique après un remesh,
   ni autorité ; conserver les entrées explicites de reanchorFromStop.
4. [Abrahams, Exception Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   publication et refus doivent préserver des invariants définis. Une commande
   avec effets inconnus ne peut être annulée logiquement pour simuler un rollback.

Qualification prévue : cinq catégories recovery-policy-{configuration,junctions,
refusals,resources,authority}, incluant les valeurs natives/fluent et couches,
petit/grand écart Ground/Volume, refus physique et entrée périmée, travail exact/
insuffisant et absence d'allocation de décision, reçus inconnus/arrêt observé.
Rejouer les seuls contrats directs following/profil et stop/session concernés.

#### Invariants à conserver

- Entrées détenues : temporaires, profils, modèles, corps et versions du monde
  ne deviennent pas des références pendantes. Documenter les upstreams/contrats
  empruntés restants et leur concurrence. Aucun scan/copie de toutes les données
  inactives ou cache global implicite pour rendre le chaînage commode.
- Planning et monde observé restent distincts ; remesh sans identités impose
  un redémarrage explicite. Les mises à jour/observations ne sont pas réhorodatées.
- Une autorité de mouvement à la fois. Réparer/préférer ne donne pas admission,
  ne remplace pas une exécution engagée et ne renouvelle jamais son grant.
- Reprise petite/grande déviation et monde périmé doivent composer les services
  réels de following/replan/stop existants ; aucune règle comportementale cachée.
- Configuration commune/profil/requête, coût/permission, versions et diagnostics
  restent ceux de la résolution native. Corps/limites physiques ne sont jamais
  relâchés par un choix de stratégie ou un mouvement d'hôte.
- Durées de vie des scopes, stubs et buffers explicites en binding ; aucune
  exception à travers ABI. Tous les choix stratégiques restent C++.

#### Sources de départ à confronter au code

- [C++ Core Guidelines I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées, ownership, substitutions ; pas une syntaxe de DSL imposée.
- [WG21 range adaptor objects](https://eel.is/c++draft/range.adaptor.object) :
  composition/détention d'arguments comme alternative à examiner. Ne pas importer
  une API récente dans C++20 ni traiter une autorité comme une vue paresseuse.
- [Abrahams exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique, conservation des invariants et état après refus.
- [Oracle Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI, scopes et confinement des exceptions pour la façade ultérieure.

Ces références cadrent la comparaison, sans prouver une décision produit ou
sa performance. Compléter par les sources primaires des services réellement
modifiés ; trois pages d'un seul travail ne font pas trois sources indépendantes.

### Qualification et critères de fin de T172

Le périmètre reste corps/mouvements/domaines, recherche/réparation, smoothing,
steering/gardes, évitement/reprise, limites et agent/monde/but. Il faut de grands
chaînages possédés natifs puis Java, des couches/conditions cohérentes, les mêmes
configurations/provenances/permissions et des réalisations Ground/Volume prouvées.
Les conditions sélectionnent/préfèrent ; la faisabilité vient de la physique.
Les services absents restent explicitement absents, jamais des options factices.

Pour chaque comportement modifié, trois à cinq catégories pertinentes : valeurs/
composition, propriété/concurrence, validité/substituabilité, ressources exactes
puis insuffisantes, réalisation/continuation/arrêt observé. Tests ciblés du composant
et de ses régressions directes seulement. Réutiliser arbres Windows/Linux et
paquets, sans campagne générale ou copie SDK par retry. Commenter les optimisations
avec tailles d'entrée, temps/mémoire, hypothèses, garanties et coûts exclus ;
conserver des mesures comparables pour toute revendication de performance.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, actualiser l'audit/backlog sur preuves, commit/push conventionnels segmentés,
puis remplacer le bloc courant par la prochaine lacune réelle. Aucun journal de
tâches terminées dans ce fichier. Préserver steering utilisateur, licences,
FlameGraph, Studio et intégrations non concernées. Ne fermer aucune obligation
globale sur un seul lot de tests. L'objectif Codex reste actif.
