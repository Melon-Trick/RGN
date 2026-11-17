# Architecture RGN approuvée — T02

L’utilisateur a revu l’organisation détaillée puis autorisé sa réalisation le
3 novembre 2026 : « niveau archi c’est très bien tu peux commencer ».
Il demande aussi de reprendre les bases de l’ancien Studio de test et de les
adapter au nouveau kernel, sans restaurer l’ancienne navigation.

## Portée de l’accord

Noyau C++, trois produits Gradle, propriétaires internes par fonctionnalité,
support générique distinct du transport et compilation native possédée par CMake.
Les dossiers sont créés avec leur contenu utile. Les bindings, modèles physiques,
algorithmes retenus et objectifs chiffrés ne sont pas décidés par cet accord.

La proposition sourcée ci-dessous devient le cadre d’organisation. Elle ne
certifie pas une implémentation. La reprise du Studio sera qualifiée par tranches :
fenêtre/rendu/édition puis inspection des résultats des nouvelles interfaces.
Ses anciens runners CBS, réservations et contrôleurs ne sont pas des dépendances.

## Décisions et alternatives examinées

### P-L — Recommandation de langage : C++ pour le noyau

**Pourquoi.** Le kernel et ses modèles/builder natifs étaient déjà envisagés
en C++. Recast/Detour et RVO2 offrent des références C++ directement lisibles,
dont des parties pourraient être revues et adaptées localement. Cette raison
reste valable après suppression de notre ancien moteur ; elle ne justifie pas
de conserver son code ni d’ajouter une dépendance à ces bibliothèques.

**Alternative réelle.** Rust apporte des vérifications d’ownership à la compilation,
sans ramasse-miettes. C++ ne fournit pas la même garantie ; il demande ownership
explicite, RAII et vérifications adaptées. Rust pourrait convenir à un kernel
entièrement réécrit. Réutiliser des éléments C++ dans cette option introduirait
une frontière supplémentaire ou un effort de portage à maintenir et qualifier.
Le faible pic mémoire et les performances des algorithmes restent à mesurer
dans les deux langages : aucun gain automatique n’est affirmé.

**Choix retenu.** Un seul langage de kernel, C++, sans mélange Rust/C++
dans cette première tranche. Standard C++, compilateurs et options à arrêter
après revue de l’organisation et inspection des plateformes nécessaires.
Fondements : **S18, S19, S21, S22** ; frontière de l’alternative : **S20, S23**.

### P-O — Trois produits Gradle, responsabilités dans le noyau

Arborescence cible indicative ; créer un dossier seulement avec du contenu utile :

```text
settings.gradle.kts
build.gradle.kts
modules/
  rgn-kernel/
    build.gradle.kts
    CMakeLists.txt
    include/rgn/                 API C++ réellement publique
    src/
      support/                   mécanismes techniques partagés
      world/
        ground/
        volume/
        surface/
        streaming/
      movement/                  capacités et modèles de mouvements exécutables
      planning/
        search/
        incremental/
        hierarchy/
      motion/
        smoothing/
        steering/
        avoidance/
      navigation/                composition et suivi des agents
    tests/
  rgn-java-bindings/
    build.gradle.kts
    src/main/java/               package Java à définir
    src/main/cpp/                seulement si le transport choisi l’exige
      transport/
      support/
    src/test/java/
  rgn-studio/
    build.gradle.kts             consommateur natif du kernel
    src/
    tests/
docs/                            réalisations, décisions et sources
tools/
  profiling/
  visualization/
  test/
test/fixtures/                   corpus réutilisables, hors produits
  legacy-studio/                 données de portage de l'ancien éditeur
platform-test/
  minecraft/                     banc Paper/Fabric, consommateur du binding compilé
```

**Pourquoi.** Trois frontières de livraison, sans sous-projet Gradle par algorithme,
helper ou mécanisme support. Une API publique limitée ; les headers privés
restent près des `.cpp`, sans troisième arborescence `internal/` miroir.
Les six zones `src/` sont des propriétaires de responsabilités, pas six frameworks
ni six bibliothèques à reconstruire indépendamment. La première tranche ne doit
pas créer des modules Java/Studio vides pour faire apparaître trois produits.
Les sous-dossiers détaillent les familles déjà proposées, sans sélectionner
d’algorithmes ni imposer des domaines implémentés immédiatement. Le nom du
package Java et les sous-packages de son API seront revus avec les bindings.

Les bancs hôte sous `platform-test/` consomment les produits compilés.
Le banc Minecraft utilise le JAR du binding et ses propres scripts,
sources et dépendances Paper/Fabric. Cette frontière permet de lancer
le banc à la demande et de vérifier le même artefact qu'un consommateur.
Un source set supplémentaire dans le module de livraison rapprocherait
le montage du test de l'implémentation du binding. Un sous-projet Gradle
pour ce banc ajouterait un projet au graphe alors que son lanceur gère
déjà les dépendances et ressources isolées.
[Gradle, frontières des sous-projets](https://docs.gradle.org/current/userguide/multi_project_builds.html) ·
[Apache Maven, disposition des sources](https://maven.apache.org/guides/introduction/introduction-to-the-standard-directory-layout.html) ·
[Python, résolution des chemins avec pathlib](https://docs.python.org/3/library/pathlib.html).
Les dossiers `transport`/`support` natifs Java sont conditionnels au transport ;
ils ne justifient pas un pont JNI si FFM est finalement choisi. Cette précision
d’organisation reprend les mêmes fondements **S18, S21, S03**, sans créer de code.

**Frontières.** `movement` décrit et valide les possibilités physiques ;
`planning` choisit une suite de possibilités, sans exécuter l’hôte ; `motion`
prépare/suit ce trajet avec ses stratégies ; `navigation` observe, compose,
publie les commandes et suit leur résultat. L’hôte garde l’exécution physique.
Les implémentations ne rappellent pas le propriétaire de navigation pour obtenir
leurs dépendances. Les types de résultats sont partagés par contrat, sans cycle
entre recherche et steering. Le graphe d’objets précis reste à définir avec l’API.

**Extensibilité.** Les familles recherche/incrémental/smoothing/steering/évitement
ont chacune un contrat propriétaire et un registre de stratégies. Une stratégie
garde un propriétaire cohésif ; ses calculs communs ne sont pas dupliqués.
Les politiques A*/Dijkstra partagent ainsi une seule implémentation statique
privée, plutôt que des fichiers alias sans responsabilité propre. Les modèles
hôtes sont enregistrés via un contrat de mouvement, pas copiés dans chaque moteur
de recherche. Aucun enum géant ni orchestrateur avec une branche par algorithme.

**Lisibilité des stratégies.** La question utilisateur du 5 novembre précise
le besoin : retrouver un mode de steering ou un algorithme sans parcourir toute
sa famille. Retenir un `.cpp` nommé par implémentation concrète dans le sous-dossier
`algorithms/` de sa famille (`motion/steering`, `motion/smoothing`, `planning/search`,
`planning/incremental`). Les mécanismes partagés vont dans `detail/` ; registres
et composition restent à la racine de la famille. Les registres composent les implémentations ; ils ne
contiennent pas leurs calculs. Les headers publics restent les contrats de la
famille ; les déclarations privées partagées restent près des sources.

Cette granularité suit la responsabilité réelle : une composition peut avoir
son fichier si elle possède une logique propre, mais chaque alias, préréglage ou
clé de registre ne demande pas un fichier. A*/Dijkstra conservent le noyau
best-first partagé ; LPA*/D* Lite peuvent partager leurs mécanismes cohérents,
tandis que la récurrence originale de D* doit rester identifiable. Budgets,
validation, coûts, files de priorité et protocole de session ne sont pas recopiés
par algorithme. Aucun nouveau module Gradle ou header public par mode.

Fondements relus : S18/Core Guidelines SF et I (interfaces/dépendances),
S91/Google File Names et Names and Order of Includes (fichiers repérables),
S92/Boost.Graph (algorithmes nommés sur contrats génériques partagés). Trois
travaux indépendants ; aucun n'impose exactement cette arborescence. Il s'agit
de notre synthèse, pas d'une norme universelle. Alternative écartée : fichier
monolithique par famille ; autre excès écarté : fichier qui ne fait que renommer
une fabrique. Le découpage change les dépendances de compilation : rebuild et
régressions directes de chaque famille avant de déclarer la migration réalisée.
Les migrations initiales motion et incrémentale sont décrites ci-dessous.
Le rappel utilisateur D54 impose aussi deux fichiers réels A*/Dijkstra : leurs
calculs de classement sont séparés, le backend best-first reste partagé.
L'ancienne exception qui les gardait ensemble est retirée.

**Rappel du brainstorm le 4 novembre : builders et composition.** La surface
habituelle est constituée de builders C++ haut niveau : corps/géométrie, requêtes
hôtes, déclarations de mouvements, configuration et sélection des services.
Le kernel interprète et compose des primitives, recherche, smoothing, steering,
évitement/ORCA et coordination selon leurs capacités réelles. Les noms walk/jump/
dash appartiennent aux déclarations hôtes ; les factories nommées du prototype
ont été [retirées au profit du premier builder déclaratif](kernel.md#declarative-movement).
Les callbacks de modèle restent une extension avancée, pas le passage
obligatoire pour ajouter une déclaration simple. Aucun nouvel orchestrateur
parallèle : ces builders composent les propriétaires déjà approuvés.
Exigences utilisateur U19/U20/U22 ; mécanismes et limites S18/S03/S01, données et
actionnement S68. Une description n'invente pas une physique hors des primitives
et requêtes disponibles. Contrats détaillés à rendre concrets, puis qualifier.

Les mondes 2D, 2,5D et 3D utilisent le même noyau ; les providers et capacités
portent les différences de représentation. La recherche opère sur leurs états et
transitions, sans recopier les algorithmes par dimension. Exigence U21 ; séparation
S03/S21/S36, sans prétendre que les seuls tests Ground coplanaires prouvent le 2,5D.

**Longue distance.** Résidence et révisions dans `world`, navigation globale
hiérarchique et réparation dans `planning`, détail utile seulement autour du
parcours exécutable. Représentation, précision et quotas restent à discuter.
Le multi-agent compose ces services et les observations locales ; aucun dossier
CBS ou nouvelle stratégie de coordination exacte n’est créé par anticipation.

**Préparation multi-agent réaffirmée par l'utilisateur.** Chaque tranche est
évaluée aussi comme un service composable par une coordination supérieure :
monde/profils immuables partagés, espace de recherche possédé par demande ou
future session, résultats et refus révisionnés, capacités physiques explicites,
commandes sous une seule autorité par corps. La coordination ne doit pas être
recopiée dans Ground, Volume ou chaque algorithme. S18/S03/S01 pour ownership,
validité et séparation choix/locomotion ; S05 complète l'évitement local et ses
hypothèses. Ces fondements motivent la frontière, pas une API de coordination
déjà approuvée ou implémentée.

Le futur raccord doit traiter corps/observations, temps et durée de validité,
vies/révisions des résultats, annulation et limites par agent et partagées.
Une réparation incrémentale ne doit pas partager accidentellement son état entre
deux agents ; une stratégie immuable ne rend pas ses callbacks réentrants.
Intercaler deux requêtes sur le thread propriétaire est déjà testable ; cela ne
qualifie ni une simulation multi-agent, ni des callbacks parallèles. ORCA ne
remplace pas la validation des mouvements arbitraires ou une admission coordonnée.
Les nouveaux contrats de ces familles seront proposés et qualifiés avant
utilisation, sans bus global, modules vides ou retour de l'ancien CBS.

**Alternative écartée dans la proposition.** Modules Gradle par fonctionnalité
ou trois arbres publics/privés/implémentation miroirs : davantage de frontières
à maintenir sans besoin de livraison indépendant démontré.
Fondements : **S18, S21, S03** ; pipeline/locomotion : **S01, S02, S03**.

### P-S — Support technique distinct du support de binding

`rgn-kernel/src/support` ne contient que les mécanismes techniques effectivement
partagés : ressources, identités, diagnostics ou calculs communs justifiés.
Préférer la bibliothèque standard ; ne pas recréer conteneurs, allocateur, bus
d’événements ou scheduler sans besoin démontré. Les budgets et réglages métier
gardent leur propriétaire public, pas des constantes cachées dans le support.

Le support installé expose `rgn/support/quota_resource.h` pour que les
fournisseurs hôtes composent leurs plafonds avec les ressources PMR du noyau.
`QuotaResource` conserve son identité ; l'amont doit lui survivre, et le quota
doit survivre aux allocations qui en dépendent. Les compteurs ne comprennent
que les octets PMR demandés. Les drapeaux mémorisent un refus local ou une
exception de l'amont ; un plafond parent peut donc être la cause d'une
exception vue par un enfant. Le partage entre threads exige une synchronisation
externe. Le [raccord des baux Studio](studio.md#studio-regional-native-course)
emploie cette composition sans second allocateur de quota.

Les utilitaires JNI/FFM, conversions, buffers et callbacks vivent du côté du
transport. L’inspection locale de RFUI montre justement de nombreux helpers JNI
dans son support natif : retenir cette cohésion, pas placer du JNI dans notre
kernel. Aucun support n’héberge du pathfinding ou du steering.

**Bindings encore ouverts.** JNI et FFM/génération seront comparés selon JDK,
durées de vie, callbacks, batching, erreurs et coût mesuré. Une éventuelle façade
C générique reste indépendante de Java ; les helpers propres à JNI appartiennent
à l’adaptateur Java. Aucune ABI ou signature n’est arrêtée dans cette tâche.
Alternative écartée : une grosse bibliothèque `support` publique imposée à tous
ou une seconde implémentation des algorithmes en Java.
Fondements : **S18, S03, S24** ; alternatives transport : **S18, S24, S25**.

### P-B — Gradle compose, CMake possède la compilation native

Un point d’entrée Gradle avec sous-projets ; CMake décrit une seule fois les
sources/cibles C++, et Gradle pilote ce graphe pour kernel/Studio. Java et sa
publication restent du côté Gradle. Le kernel pourrait aussi être compilé et
consommé par CMake sans obliger un utilisateur C++ à installer Gradle.

**Pourquoi.** Garder l’ergonomie demandée tout en évitant deux graphes natifs
concurrents. Réutiliser les outils et arbres configurés ; pas de copie du SDK
par essai. Le backend, les versions et les conventions de sortie/clean seront
qualifiés dans la tâche de build ; aucun changement de toolchain n’est présumé.

**Alternative.** Le plugin `cpp-library` de Gradle est une option réelle de build
C++ direct. Il évite un adaptateur CMake, mais ferait porter à Gradle le graphe
natif et demanderait une autre solution si l’on conserve aussi un SDK CMake.
Ne pas déduire de cette comparaison une performance de compilation mesurée.
Fondements distincts : **S15, S16, S17** ; alternative documentée : **S29**.

### Contraintes déjà décidées par l’utilisateur

- Le code de production ne dépend pas d’un projet GitHub distant. Pas de
  sous-module ou de récupération de sources pendant son build/runtime.
- Une reprise locale de code demande revue, provenance, révision, modifications
  et licence conservées. Les sources documentaires ci-dessus ne sont pas des
  dépendances ; aucun code tiers nouveau n’est intégré dans cette proposition.
- Phase closed source ; ouverture future non décidée. Le dépôt est privé.
  Les licences existantes restent intactes ; celle du nouveau code doit être
  définie avant sa première réalisation. Textes pertinents : **S26, S27, S28**.
- FlameGraph, fixtures et matériaux Studio restent conservés. Profilage CPU
  et mémoire ciblé lorsque les exécutables nouveaux existent.

Les sources **S01–S29** et leurs limites figurent dans le
[dossier de recherche](research/refoundation_sources.md). Les groupes
de références motivent une synthèse ; ils ne prouvent pas que cet arbre serait
universellement optimal. RFUI est une observation locale complémentaire, sans
copie de code ni ajout de dépendance.


## Validation et limites de T02

Proposition présentée dans la conversation, y compris sur téléphone, puis accord
explicite de l’utilisateur. Les cinq contrôles documentaires et de conservation
passaient avant implémentation ; aucune compilation ou performance n’en est déduite.
Les références S01–S29 sont dans [le dossier de recherche](research/refoundation_sources.md).
Le contrat de réalisation du socle et ses validations est désormais dans
[la tâche courante](../objectif.md).

## Rangement des implémentations motion — D33

**Contexte.** Après application du formateur, l'utilisateur demande des fichiers
repérables par mode/algorithme. steering.cpp mélangeait calculs des trois modes,
registre et régulation ; smoothing.cpp contenait le choix glouton et le service
physique partagé. S18/S91/S92 et les alternatives ci-dessus fondent le découpage.

**Réalisation.** Les sources privées deviennent :

```text
motion/
  steering/
    registry.cpp             mélange, régulation, crédits, erreurs et extensions
    builtins.h               déclarations internes des calculs
    algorithms/
      stop.cpp               préférence nulle
      seek.cpp               vitesse de croisière vers la cible
      arrive.cpp             ralentissement entre les rayons configurés
      flee.cpp               éloignement
      match_velocity.cpp     adaptation de vitesse
      pursue.cpp             poursuite composée
      evade.cpp              fuite prédictive composée
      maintain_range.cpp     régulation relative
      maintain_band.cpp      régulation de bande
    detail/
      target_geometry.h      offset/distance partagés, sans mode
      prediction.h           anticipation partagée
      range_correction.h     correction radiale commune
  smoothing/
    registry.cpp             pass physique, autorisations, ressources et publication
    builtins.h               déclaration interne de la stratégie
    algorithms/
      greedy_shortcut.cpp    ordre des essais de raccourcis
```

Les sous-dossiers et les modes ajoutés ensuite reflètent D54 ; les preuves D33
restent attachées à son rangement initial et à ses trois premiers modes.
Chaque fichier de stratégie porte un calcul réel, pas un alias de fabrique.
Le booléen towards(arrival) est retiré : seek et arrive possèdent leur règle de
vitesse, sans recopier le contrôle géométrique. Le mélange/accélération et le
pass de smoothing restent uniques. Les headers publics, clés, paramètres,
budgets, callbacks et propriété des résultats sont conservés. CMake possède la
même liste pour le produit et les objets instrumentés ; les deux anciens .cpp
sont supprimés. Six objets compilés orphelins des deux anciens chemins ont été
retirés dans les arbres possédés, après fin des builds, sans nettoyage récursif.

**Validation.** [Preuve bornée](evidence/motion-layout.zip), 13 130 octets,
base `d1fa03ee0` : 22 CTests par OS, dix catégories ASan/UBSan Linux, deux
consommateurs de SDK installé, 21 logs et pilote exact. Les cinq catégories
steering et smoothing couvrent composition, validité, ressources, configuration
et intégration physique ; les régressions directes propriétaires/suivi passent.
Les corps de evaluate/prepare partagés sont conservés, les headers publics sont
inchangés et aucun header privé n'est installé. Formateur idempotent : 139 sources
sélectionnées, zéro modification restante ; cinq contrôles de fondation passent.

**Limites et suite.** Aucun algorithme nouveau, gain CPU/mémoire, test graphique
ou qualification de solveur n'est annoncé. Les preuves historiques restent
attachées à leur commit malgré les chemins/lignes déplacés. Séparer ensuite les
récurrences incrémentales du protocole de session, en conservant les mécanismes
communs : ce bloc est ensuite qualifié dans D34 ci-dessous. Le raccord Studio
reste décrit dans objectif.md.

## Rangement des recherches incrémentales — D34

**Contexte et choix.** L'utilisateur demande un fichier par algorithme réel.
L'ancien planning/search/incremental.cpp regroupait trois stratégies et leur
protocole de session. Conserver ce protocole plutôt que trois copies, mais rendre
les règles de recherche repérables. S66/S08 (un même groupe de travaux) décrit
le lien LPA*/D* Lite ; S67/Stentz décrit une récurrence originale différente ;
S18/Core Guidelines T/SF motive les interfaces et la sélection statique.
S91/S92 complètent le rangement : trois groupes indépendants au minimum, sans
prétendre que les papiers prouvent notre adaptation aux coûts nuls ou le CRTP.

**Réalisation.** Les algorithmes concrets sont sous planning/incremental :

```text
incremental/
  algorithms/
    lpa_star.cpp        sens avant, borne terminale et invariance de la borne
    d_star_lite.cpp     sens arrière et borne relative au départ mobile
    d_star.cpp          NEW/OPEN/CLOSED, INSERT/MODIFY/PROCESS-STATE propres
  detail/
    consistent.h       équations g/rhs, clés et incidences communes LPA*/D* Lite
    session.h          snapshots, crédits/PMR, callbacks, copie, tas et records
  registry.cpp          sélection des trois implémentations
  builtins.h            déclarations privées pour cette composition
source_status.h         une conversion partagée des erreurs source
```

Le protocole commun appelle les hooks des classes finales par CRTP privé,
fixés à la construction. L'interface publique IncrementalSearchSession reste
polymorphe ; aucun nouvel appel virtuel de stratégie, allocation séparée,
graphe inverse ou configuration comportementale n'est ajouté. Le mode enum
retenu dans chaque session est retiré. Les records originaux restent plus petits
que les records cohérents ; des static_assert vérifient que les classes finales
n'ajoutent pas de stockage au propriétaire dont la taille est rapportée.
Les branches de calcul des trois algorithmes ne sont pas déplacées ensemble
dans un nouveau header monolithique : D* reste dans son .cpp, les seules équations
effectivement communes restent dans consistent.h, le protocole dans session.h.

Le registre statique conserve A*/Dijkstra et leur moteur best-first ; le registre
incrémental ne dépend plus de leurs fabriques. source_status.h possède l'unique
conversion, extraite sans changement de table. CMake et les objets instrumentés
consomment la même liste. L'ancienne source incrémentale est supprimée, ainsi
que trois objets orphelins dans les arbres possédés après fin des builds.
Headers publics, clés, quotas et propriétaires des résultats restent inchangés.

**Qualification.** [Preuve bornée](evidence/incremental-layout.zip), 39 508 octets,
base `db4419385` : baseline puis version découpée, 33 CTests par OS, 20 catégories
ASan/UBSan Linux et deux consommateurs de SDK installé. Les cinq catégories de
chaque solveur couvrent réparation, mises à jour, ressources et composition,
avec départ mobile pour D* Lite/D*. Treize catégories du propriétaire haut
niveau, graphe physique/raccord réparé et invalidation statique sont les seules
régressions supplémentaires. Pas de campagne des providers ou du desktop.

Les douze comparaisons de sorties sont strictement identiques : sondes de
ressources des trois stratégies et huit répétitions de quatre parcours physiques
Ground/Volume pour chacune, sur chaque OS. Dans ces sondes, tailles de contrôle
(528 octets), crédits, allocations et pics PMR ne changent pas. Les parcours
conservent planning/exécution/physique/pas observés ; aucun plafond n'est relâché.
Le manifest contient les empreintes des sources, les 59 logs et le pilote exact.
Formateur : 146 sources, zéro modification restante. Aucun header privé installé.

**Coûts et limites.** La sélection statique instancie davantage de types : les
archives Debug augmentent de 37 318 638 à 43 781 646 octets sous Windows, et de
31 071 458 à 35 931 688 sous Linux. Ces tailles incluent code, métadonnées et
informations de debug ; elles ne mesurent ni RSS, ni texte Release déployé.
Ce rangement n'est pas une optimisation CPU/mémoire annoncée. Les mesures
identiques portent sur les corpus finis cités, pas tous les graphes ou remeshs.
Pas de nouveau solveur, de multi-agent ou de qualification graphique déduit.
Le raccord Studio du suivi commun reprend ensuite dans le lot T16d.4.

## Séparation des stratégies et de leur backend — D54

**Contexte utilisateur.** Le rappel du 5 novembre impose un fichier par
implémentation concrète et un sous-package dédié, pour ne pas mélanger modes,
registre et backend. L'exception A*/Dijkstra précédente était trop large :
mutualiser leur moteur ne dispensait pas de rendre leurs calculs repérables.
Les tableaux ci-dessus reflètent les chemins actuels ; les preuves historiques
restent liées aux commits dont elles mesuraient le rangement initial.

```text
planning/
  search/
    registry.cpp, builtins.h
    algorithms/a_star.cpp, algorithms/dijkstra.cpp
    detail/best_first.cpp, detail/best_first.h
    changes.cpp, ground_space.cpp, volume_space.cpp
  incremental/
    registry.cpp, builtins.h
    algorithms/lpa_star.cpp, algorithms/d_star_lite.cpp, algorithms/d_star.cpp
    detail/session.h, detail/consistent.h
motion/
  steering/
    registry.cpp, builtins.h
    algorithms/              les neuf modes nommés ci-dessus
    detail/                  géométrie, prédiction et correction communes
  smoothing/
    registry.cpp, builtins.h
    algorithms/greedy_shortcut.cpp
  avoidance/
    neighborhood.cpp, builtins.h
    algorithms/bvh_neighbors.cpp
```

A* possède le classement exact g+h dans a_star.cpp ; Dijkstra possède le
classement g dans dijkstra.cpp, sans additionner la borne. Une fonction native
immutable sélectionne ce calcul dans l'unique backend best-first. Elle ne capture
pas d'état, n'alloue rien et reste fixée pendant la requête. L'appel indirect par
relaxation a un coût constant supplémentaire hors arithmétique ; aucun gain CPU
n'est affirmé. Heap, coûts exacts, réouvertures, crédits, erreurs et résultats
demeurent communs. Le builder de voisinage compose le BVH depuis sa racine,
sans exposer ses records privés. Pas de nouveau header public ou clé de registre.

Alternatives écartées : recopier les solveurs, instancier tout le propriétaire
statique par stratégie, ou ne déplacer que des alias de factories. Les
[Core Guidelines SF/I](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-source),
[ISO dcl.fct](https://eel.is/c++draft/dcl.fct) et
[CMake target_sources](https://cmake.org/cmake/help/latest/command/target_sources.html)
sont trois sources indépendantes pour les frontières/dépendances, contrats de
fonctions et propriété des unités compilées. Le layout est une exigence locale
de l'utilisateur ; ces sources ne le prescrivent pas et ne prouvent pas le code.

Vingt fichiers déplacés, cinq nouveaux fichiers privés utiles. Pour dix-huit
déplacements, calculs strictement identiques après retrait des includes/espaces ;
les deux adaptations fonctionnelles sont le classement statique séparé et la
composition du builder de voisinage. Un même source list CMake sert le kernel
normal et instrumenté. Anciens chemins retirés, includes résolus avec les chemins
réels du compilateur, aucune nouvelle racine vide. Aucun header public modifié.

Qualification ciblée : **51 CTests par OS**, cinq catégories pour chacune des
dix stratégies/familles testées, plus package ; **50 catégories ASan/UBSan Linux**.
SDK existants et consommateurs installés passent ; desktop Windows relinké/help
vérifié. Formatage : 166 fichiers conformes. Clang-tidy vérifie les 18 unités
déplacées/nouvelles et leurs headers dans les configurations normale/instrumentée.
Contrôle best-first : 392 octets sur les deux OS, comme dans la sonde T14 ; les
probes et limites des familles déplacées passent sans quota relâché. Aucune
qualification générale de providers, physique Studio, ORCA ou performance déduite.

Quarante-cinq anciens objets compilés devenus inutiles sont supprimés dans les
seuls CMakeFiles concernés après vérification des chemins canoniques :
46 066 245 octets libérés. Les arbres courants restent incrémentaux ; aucun SDK,
arbre utilisateur, upstream, référence ou édition de steering supprimé.

[Manifest, contexte D54, contrôles et logs](evidence/algorithm-packages.zip) :
49 102 octets, base `60c0bdf12`, 74 membres, SHA256
`8042fa7eebd2368a0ee8fe87a605d52c2f7930f147d43def22291ebd5930288a`.
Le build reste sans travail après retrait des objets obsolètes sur les deux OS.
Ce rangement est terminé ; la tranche suivante porte sur l'évitement réel.


<a id="java-family-packages"></a>

## Organisation Java par familles — T172 P13

L'utilisateur demande de sortir du package racine fourre-tout. Inventaire :
64 fichiers directement dans rgn, dont 16 convertisseurs Wire ; quatre chaînes
séparées sous dsl. Les accès package-private entre familles imposent d'extraire
les mécanismes communs avant leurs déplacements. Le travail se fait dans
l'unique module rgn-java-bindings, sans algorithme concurrent en Java.

Cible de rangement (migration progressive, pas état déjà réalisé) :

- navigation : propriétaires communs, puis ground, volume, mixed, regional,
  profile et execution selon leurs contrats de durée de vie.
- movement : déclarations/configurations de mouvements hôtes.
- motion/steering, motion/smoothing, motion/avoidance, motion/controls :
  façades des familles natives, avec composition distincte du transport.
- coordination : populations, groupes, admissions et reçus coordonnés.
- dsl : chaînages publics dérivés du C++, sans interpréteur autonome.
- internal/ffm : layouts/downcalls générés par jextract.
- internal/runtime : chargement ABI et mécanismes de propriété partagés.
- internal/transport : conversions communes, puis adaptations par famille.

Première unité : loader/statuts/valeurs communes extraits, contrôles directionnels
migrés avec leurs consommateurs. Le reste du rangement et l'extraction des types
communs encore imbriqués dans GroundRequest restent ouverts. Pas d'alias de
compatibilité inutile pour les chemins migrés ; pas d'accès rendu public au
protocole de plan pour faire compiler un déplacement.

Trois références indépendantes :
[JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html),
[Spring Modulith fundamentals](https://docs.spring.io/spring-modulith/reference/fundamentals.html),
[Gradle Java Library](https://docs.gradle.org/current/userguide/java_library_plugin.html).
Elles éclairent visibilité, frontières fonctionnelles et graphe de bibliothèque.
Aucune dépendance Spring, nouvelle dépendance Gradle ou promesse de confinement
JPMS n'est introduite. Sur classpath, internal marque le contrat non supporté,
sans restriction d'accès JVM garantie.

P14 précise les valeurs communes : rgn.geometry contient Vec3/Bounds/Triangle,
rgn.movement contient State, rgn.support contient Revision et le Status du
protocole partagé. Ce dernier package ne reçoit ni recherche, ni orchestration,
ni implémentation de navigation. Les valeurs ne dépendent ni de Ground, ni du
transport FFM. Cette migration retire les anciens types imbriqués, sans alias ;
elle conserve les composantes et laisse le codage ABI dans internal/transport.


P15 range le smoothing : contrats PlanSmoothing et SmoothingPass sous
rgn.motion.smoothing ; conversions et implémentation du borrow sous
rgn.internal.transport.smoothing. Le contrat de pass expose uniquement des
capacités, ses records de valeurs et le callback hôte. L'implémentation privée
au package conserve token/arène/thread ; l'hôte ne reçoit aucun constructeur
de token ni méthode de fermeture de l'autorité. Les calculs restent natifs.
Les opérations et leur consommation de grant sont conservées.

Contact et MovementPhase rejoignent movement avec un unique codec MovementWire.
Ils décrivent la réalisation physique dans tous les domaines, sans dépendre
du planner Ground. CallbackStatus ne possède pas de plan : il reçoit une faute
et encode le travail borné pour l'owner existant. BindingFailures centralise
la fabrication du diagnostic de quota ; PlanningException garde temporairement
son propriétaire historique Ground. Le seul constructeur ajouté à son API
construit un diagnostic, pas une capability. Aucun accès au protocole Plan
n'est élargi. Cette dépendance diagnostique et les autres déclarations de
mouvement sont à reprendre avec la famille navigation, sans deuxième owner.

Alternatives et limites : interface de pass plutôt que classe publique exposant
FFM ; pas de lambdas de décodage injectées pour contourner les packages, de
protocole copié ni d'alias périmé. Les noms binaires changent et nécessitent
recompilation ; l'ABI C 4 est conservée. Sous classpath, internal reste une
convention, pas une frontière JVM. Soixante et un fichiers demeurent à la
racine : steering, navigation et coordination ne sont pas déjà migrés.

Trois sources indépendantes revérifiées : JLS/Arena (Oracle, liens ci-dessus et
[durée de vie FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)),
Spring Modulith (frontières fonctionnelles, lien ci-dessus),
[SWIG Java memory management](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(distinction proxy/ownership natif). Elles motivent la séparation et les borrows,
sans prescrire ces packages ni les quotas RGN. Aucune dépendance ajoutée.


P16 sépare la composition steering : Steering, SteeringGuard et le contrat
SteeringRecipe sont sous motion/steering. SteeringWire et NativeSteeringRecipe
sont sous internal/transport/steering. L'implémentation native est l'unique objet
propriétaire derrière l'interface de recette, sans wrapper ou map globale.
Elle conserve création/inspection/cleanup, thread et close explicite ; un
contrat Java implémenté ailleurs ne crée pas de capability native. Le raccord
interne refuse cette substitution avant callbacks/publication.

L'inspection des gardes porte sur des valeurs immuables, avec tailles cached et
branches non modifiables ; aucun View alloué par noeud, pointeur, setter ou
interpréteur Java. Les constantes des vingt-quatre issues et leur fallback OTHER
appartiennent au codec unique. Le transport et ses méthodes techniques sont
accessibles aux adaptateurs via le package interne conventionnel ; les signatures
du contrat public de recette ne contiennent ni MemorySegment ni token.

SteeringPhase conserve encore l'owner physique historique et ses consommateurs.
Ses terminaux de préparation deviennent publics avec des données Request/Host/
Boundary/recette ; ils réutilisent les mêmes validations et protocole. Les
méthodes handle/enterNative/adoptExecution du plan restent fermées.
SteeringTargets, service sans état, a un constructeur public ; cibles, modes et
snapshot d'évitement attendent leur lot cohérent. Le constructeur public de
diagnostic ExecutionException ne donne aucune autorité. Ces ouvertures portent
sur des opérations métier/diagnostics ; elles ne remplacent pas l'encapsulation
des handles. Le rangement de la famille physique entière reste ouvert.

Alternatives : exposer les champs raw (rejet), map objet->handle (rétention),
réflexion friend (framework custom), wrapper supplémentaire, ou deuxième
préparation (duplication). Le cast interne contrôlé d'une interface vers son
owner ne change pas les grants. Sous classpath, internal n'est pas une frontière
JVM ; ce lot n'ajoute pas JPMS ou de dépendance. Changement de noms binaires Java,
ABI C 4 conservée. Cinquante-sept fichiers sont encore directement dans rgn.

Sources indépendantes revérifiées :
[JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
(visibilité/imports),
[SWIG Java memory management](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(proxy/ownership explicite),
[Core Guidelines I.11/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i11-never-transfer-ownership-by-a-raw-pointer-t-or-reference-t)
(ne pas déduire un transfert de propriété d'un pointeur nu).
Ces sources motivent les frontières, pas les noms de packages ou les quotas RGN.
Le runner ciblé SteeringComposition réutilise les assertions existantes sans
lancer les campagnes Following/OrientedFollowing/formation de SteeringJava.


P17 range les cibles et modes : SteeringTargets reste le service commun de
motion/steering ; FieldSteering, QueueSteering, SectionSteering, SideSteering,
TrafficSteering, YieldSteering et Flock sont sous motion/steering/modes.
Ces façades n'effectuent pas les calculs des modes natifs. TargetWire possède
les lecteurs/rapports/arènes de résolution partagés, sans méthode FFM exposée
dans SteeringTargets pour contourner le sous-package. Le champ observé partagé
par FieldSteering et DestinationField est encodé une fois dans SteeringWire.

Observation rejoint movement : body, source, version, time, state et owner sont
des valeurs physiques datées partagées par steering, populations et exécution.
Les noms/ordre/types des champs sont conservés. MovementWire reprend les deux
conversions existantes ; ExecutionWire délègue, sans codec par champ ou par
domaine. Le flag owner absent reste distinct de la révision zéro. Cette donnée
hôte ne possède pas l'autorité de mouvement qu'elle décrit.

AvoidanceSnapshot et AvoidanceTrace sont sous motion/avoidance. Le snapshot est
un contrat dont NativeAvoidanceSnapshot constitue l'unique objet propriétaire :
construction, copie native, cleanup, thread et fermeture sont conservés.
Le transfert Java reste temporaire ; aucun acteur/list/arène Java n'est retenu,
aucun wrapper par consommateur. Le cast interne contrôlé refuse une instance
externe avant appel natif, et garde les refus de thread/fermeture. La trace
reste une vérification sous contrat d'observation/publication hôte, sans seconde
autorité. GroupWire rejoint internal/transport/coordination ; il contient
préflights, acteurs, epochs, rapports et callback de bornes, sans planHandle.

Les interfaces de preuves GroupStart/GroupStop et leur metadata historique
restent à organiser avec les propriétaires d'exécution. Leurs contrôles
planHandle ne sont pas rendus publics. Les corps des sept modes, opérations
de cibles, codecs, snapshot et protocoles physiques sont conservés par
comparaison normalisée ; le rangement ne change ni budget ni coût natif.

Alternatives : dupliquer Observation ou le codec de champ, helper par champ,
map globale de snapshots, wrappers de durée de vie supplémentaires, accès
raw public, ou fusion steering/ORCA/admission. Les mécanismes communs et
un seul owner évitent ces écarts. Les noms binaires Java changent et exigent
recompilation ; ABI C 4 et algorithmes C++ conservés. internal reste conventionnel
en classpath, sans garantie JPMS. Quarante-six fichiers demeurent dans rgn ;
navigation, phase physique, following, déclarations et coordination restent à
migrer avant de reprendre la composition durable des profils.

Sources primaires indépendantes revérifiées :
[Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/)
(préférences de steering distinctes de locomotion/choix de haut niveau),
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(durée de vie/thread de la mémoire temporaire),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(proxy/objet possédé/emprunt). Elles motivent les frontières et lifetimes,
pas les noms de dossiers, nos quotas ou une garantie universelle de collision.


P18 sépare les propriétaires publics : navigation.NavigationPlan (rapport,
diagnostic et plan) et navigation/execution.MovementExecution (données et
opérations observées). Les anciens types GroundPlanner.Plan/Report/
PlanningException/HostCallbacks et GroundExecution sont retirés, sans alias.
NativePlan et NativeExecution déplacent les deux objets existants sous
internal/runtime/navigation : pas de façade ou propriétaire supplémentaire.
MovementExecution n'est pas Closeable ; son scope Plan/Session/Phase conserve
la fermeture. Une implémentation Java externe ne constitue pas une capability
native : le raccord vérifie les types avant référence native/adoption.

Leurs opérations fréquentes conservent les accès directs privés dans le même
package, sans nouvel objet par propose/acknowledge. PlanAccess fournit les
scopes inter-familles : borrow exclusif réutilise enter/leave et reset d'erreur,
read vérifie thread/lifetime sans entrer en exécution ni effacer la faute.
Un scope fermé ou utilisé depuis un autre thread est refusé ; une lecture ne
retient pas le propriétaire fermé. Cette abstraction ajoute O(1) objet Java
temporaire par scope inter-familles ; elle ne prouve pas une taille JVM/latence,
et ne participe pas aux octets wire ou grants natifs. Aucun gain CPU revendiqué.

HostCallbacks garde une unique faute et les mêmes adapters/arènes, sous
internal/transport/navigation. NativePlan.open conserve le transfert/cleanup,
le cas retainNoPath et les erreurs du propriétaire existant. PlanWire reçoit les
diagnostics partagés. Les enums publics sont purs ; ExecutionWire garde les six
catalogues fermés et leurs 38 associations C explicites. L'ordinal indexe le
tableau Java et n'est jamais envoyé comme code C. Décodage O(S), stockage
retenu O(S) pour S valeurs, sans objet par décodage.

motion/following.PathFollowing contient les réglages/résultats ; FollowingWire
possède le guide, les conversions et l'admission. Cette dernière utilise le scope
déjà entré par Plan/Session, sans second borrow réentrant. La sérialisation
coordonnée partagée rejoint ExecutionWire ; les modèles purs de permis vont
sous coordination.PhaseCoordination. Les références de peers sont vérifiées par
NativeExecution ; aucune méthode handle/enter/leave n'est ouverte sur les
contrats publics. Les diagnostics restent des valeurs, sans autorité.

Alternatives : propriétaires/wrappers supplémentaires, exposition raw sur les
contrats, map globale, réflexion friend, ou nouvel adaptateur par opération du
hot path. Le contrat + owner interne et try-with-resources expriment une même
propriété sans moteur parallèle. Les noms binaires Java changent et exigent
recompilation ; ABI C 4, algorithmes, budgets et politiques physiques restent
inchangés. internal reste une convention de classpath, pas une garantie JPMS.

Trois sources primaires indépendantes revérifiées :
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(thread et durée de vie),
[SWIG Java memory management](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(proxy/owner/emprunt),
[Core Guidelines R.1/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(portée/RAII et propriété explicite). Ces sources motivent le contrôle de
ressources, pas nos noms, quotas, reçus ou une garantie universelle de collision.

Quarante-deux fichiers restent directement dans rgn. La migration de
SteeringPhase/OrientedFollowing, des déclarations de mouvement et des autres
familles reste ouverte ; la possession des recettes par profil attend toujours
la fin de cette priorité d'organisation.


P19 range les déclarations partagées dans movement : CubicMovement,
MovementMetric, EndpointSupport, SampledMovement et SampledMovementStep.
Elles remplacent les cinq types imbriqués sous GroundRequest et
GroundSequenceRequest, sans alias. Les noms, types, ordre des composantes,
unités et validation du plafond de trace sont conservés. CubicMovement nomme
l'interpréteur borné déjà disponible ; il ne prétend pas couvrir toutes les
extensions MovementModel C++ ou les comportements fournis par l'hôte.

MovementWire possède les trois écritures natives et les cinq associations
C explicites des deux enums, désormais purs. GroundWire délègue ; il n'existe
pas de sérialiseur concurrent par domaine ou champ. VolumeRequest.Move
conserve son enveloppe de domaine et sa limite de contrôle physique, en
contenant la déclaration commune. Le sampled est emprunté pendant prepare
et copié dans le plan natif ; aucune copie Java supplémentaire de la liste.
Ce rangement conserve les balayages complets par tick et la même validation
physique. Les corps des 43 autres consommateurs ne changent que par imports
et identifiants de types, vérifiés par comparaison lexicale.

Alternatives : rester sous Ground (dépendance fausse), dupliquer les modèles
par domaine (divergence), conserver des alias dépréciés, ou inventer un DTO
universel (nouveau contrat). Le contrat existant et son codec commun répondent
au rangement sans seconde interprétation Java. Les noms binaires changent :
recompilation nécessaire, C/ABI 4 inchangé. Les réglages de domaine et les
façades physiques attendent leur propre migration ; 42 fichiers restent dans rgn.

Sources indépendantes revérifiées :
[JLS 25, packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
(appartenance/imports, sans prescrire les noms),
[Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(contrats typés/responsabilités, rapprochés du MovementBuilder C++ existant),
[Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/)
(locomotion distincte de préférence de steering, sans prouver une physique
universelle). Les sources locales movement_builder.h/sampled_movement.h
fixent l'interprétation disponible ; aucun algorithme ajouté en Java.


P20 sépare les façades physiques : motion/steering.SteeringPhase devient
le contrat typé, NativeSteeringPhase déplace l'objet existant sous
internal/transport/steering. Il conserve les quatre champs, l'unique
plan/exécution, ses grants et les mêmes scopes PlanAccess. Les factories
publiques typées délèguent ; prepareProfile et ses entrées FFM restent internes.
Aucun nouveau propriétaire ou wrapper intermédiaire par phase.

Trajectory est un contrat read-only sample/bounds ; NativeTrajectory conserve
le token, le thread, les deux buffers et l'expiration dans finally. Même objet
par callback ; le validator retenu réutilise ses deux buffers fixes. Ni handle,
token, arène ou MemorySegment dans l'API publique, y compris ses records et
callbacks imbriqués. Les données, diagnostics et règles de validation sont
conservés. Les opérations complètes de l'owner et les deux requêtes de
trajectoire sont comparées à leurs corps d'origine.

OrientedFollowing range ses valeurs/callbacks sous motion/following et
OrientedFollowingWire garde conversions/adapters sous internal/transport.
Le raccord utilise le validator commun et les mêmes lifetimes snapshot/live.
NavigationOptions est une valeur sous navigation ; son codec est possédé par
internal/transport/navigation. Les conversions communes GeometryWire/
MovementWire remplacent les délégations GroundWire, sans moteur de domaine
dans la phase. Les 26 consommateurs ne changent que de types/imports/dispatch.
Les trois racines et leurs classes imbriquées binaires sont retirées, sans alias.

Alternatives : déplacer les fourre-tout intacts, conserver des façades racine,
ajouter wrappers/maps de handles ou dupliquer les callbacks/algorithmes Java.
Le contrat + owner interne conserve le protocole et ses allocations existantes,
sans annoncer de gain CPU/mémoire JVM. Noms binaires changés, recompilation
requise ; internal demeure une convention en classpath, pas une garantie JPMS.
C/ABI 4 et algorithmes natifs inchangés. Trente-neuf fichiers restent dans rgn.

Sources indépendantes revérifiées :
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(confinement, fermeture, mémoire expirée),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(proxy propriétaire/emprunt et références retenues, sans reprendre finalizers/JNI),
[Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/)
(préférence distincte de réalisation physique).
Ces sources motivent les frontières et lifetimes ; elles ne prouvent pas nos
quotas, collision ou résultats de test. Les providers/profils, régions,
coordination et autres codecs historiques restent à organiser.


P21 place GroupStart/GroupStop et PermitProtection sous coordination, en
séparant contrats et transport. Les groupes conservent leurs Member et
vérifications typées ; GroupWire contient uniquement conversion/preuve de
départ ou d'arrêt. PermitProtection est un contrat, avec State/Report purs ;
NativePermitProtection conserve l'unique enregistrement existant, six buffers,
handle/arène/thread et toutes ses opérations. Quatre codes d'état C sont
décodés explicitement dans cet owner, sans ordinal transmis ni tableau par
lecture. Aucun wrapper, grant ou propriétaire supplémentaire.

L'audit des usages corrige une propriété auparavant fausse : l'évitement
local empruntait ses données communes à GroupStart/GroupStop. Actor,
Metadata (ancien Snapshot) et Separation appartiennent à AvoidanceSnapshot ;
SeparationProof possède ProofEpoch/ProofLimits/Limits/Report et le contrat
BoundsQuery/BoundsResult. Les coordonnées, champs/ordre/unités, validations
et diagnostics sont conservés. Aucun record dupliqué ou alias de compatibilité.

SeparationWire possède codecs, préflights, acteurs, résultats et callback de
bornes partagés sous internal/transport/avoidance. AvoidanceTrace expose ses
données/vérifications typées et y délègue le transport. GroupWire réutilise ce
socle. L'évitement public et son adaptation n'importent plus coordination :
l'assemblage supérieur dépend des populations/preuves communes. Les formats
C historiquement nommés Group restent identiques ; leurs noms ne prescrivent
pas un propriétaire Java de haut niveau.

Les corps complets des preuves groupées, des conversions et de la trace,
ainsi que les opérations/ressources/lifetimes des owners snapshot et protection,
sont conservés par comparaison normalisée. Les publications atomiques restent
à l'hôte ; un résultat READY ne remplace ni les contrôles de physique ni les
reçus des autorités individuelles. Fermeture engagée peut toujours être refusée.

Alternatives : déplacer les fourre-tout intacts, garder l'évitement dépendant
du groupe, dupliquer DTO/codecs, module common global, factory par overload,
map de handles ou wrappers d'owners. Les propriétaires réels et les mécanismes
de famille partagés expriment la propriété sans nouveau framework. Noms
binaires Java changés, recompilation requise ; internal reste conventionnel
en classpath, sans JPMS. ABI C 4 et C++ inchangés ; aucun gain CPU/JVM annoncé.
Trente-six fichiers restent à la racine ; profils/providers/demandes/régions
et la composition durable des recettes restent à traiter.

Sources primaires indépendantes revérifiées :
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(confinement/fermeture/expiration),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(propriétaire/emprunt et références, sans finalizer/JNI),
[Core Guidelines I.4/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(contrat typé et propriété explicite, comparés au noyau existant).
[JLS 25](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
complète visibilité/packages. Ces sources motivent les responsabilités et
durées de vie ; elles ne prouvent ni nos quotas ni la sécurité universelle.


P22 range NavigationRequest, NavigationSections et MovementRequest sous
navigation/configuration. Le dernier est un composite de résolution (rapport
et limites de navigation, permissions, catalogue/profil), pas une primitive
physique à placer dans movement. Les valeurs, copies immuables, absence/zéro,
validations et provenance sont conservés ; résolution et physique restent
natives. Aucun second moteur de permission ou héritage implicite Java.

Les quatre codecs/rapports sont sous internal/transport/configuration.
Seuls les raccords techniques nécessaires aux profils sont accessibles dans
internal ; helpers et ReportBudget restent privés. Les conversions communes
utilisent GeometryWire, ancien délégué de GroundWire. Les inspections restent
bornées en octets copiés et les résultats indépendants de la durée du handle.

SearchStrategy et IncrementalStrategy sont sous navigation/search : les choix
communs ne sont plus imbriqués dans GroundRequest/NavigationSession.
SearchWire possède leurs cinq associations C. Ces enums décrivent le format C
fermé actuel, pas toutes les stratégies extensibles du registre natif.
Issue/Section des demandes sont purs ; leurs codecs possèdent explicitement
13 diagnostics et 11 bits. Aucun ordinal transmis comme code C. Les trois
origines déjà explicites gardent leur décodeur, y compris refus d'un code inconnu.

Comparaison normalisée : corps complets des trois contrats/constructeurs/
copies/builders et des quatre codecs/rapports/budgets conservés sous les
migrations typées ; 29 associations C déplacées vérifiées. Les corps de 41
autres consommateurs changent uniquement de types/imports/dispatch, avec
retrait des deux anciens enums. Aucun algorithme, grant ou owner ajouté.
Les contrats publics de configuration n'importent ni domaines, session ou FFM.

Alternatives : composite sous movement dépendant de navigation, DTO dupliqués
par domaine, choix génériques sous Ground/Session, enum public couplé au FFM,
alias dépréciés ou nouvelle résolution Java. Les contrats et codecs possédés
par la famille répondent aux usages existants. Noms binaires changés :
recompilation nécessaire ; ABI C 4 et C++ inchangés, internal conventionnel
sans JPMS. Aucun gain de temps CPU/JVM revendiqué ; 29 fichiers restent dans rgn.

Trois sources indépendantes revérifiées :
[JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
(appartenance/imports/visibilité),
[Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(interfaces typées et responsabilités cohérentes, confrontées au noyau existant),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(données copiées distinctes des owners/emprunts, sans JNI/finalizers).
Ces sources motivent les frontières et durées de vie ; ni noms de dossiers,
quotas RGN ou collision universelle ne sont prouvés par elles.


P23 sépare NavigationProfile sous navigation/profile : interface, six records
et interface Builder. NativeNavigationProfile sous internal/runtime/profile
conserve l'unique objet propriétaire et les rapports copiés. Son builder privé
reprend les champs et douze méthodes existants, sans DTO/copieur par champ,
getter technique public ou wrapper de profil supplémentaire. Métadonnées
possédées restent consultables après fermeture ; parent/enfant et profil/plan
gardent leurs durées de vie indépendantes.

Les ouvertures réelles vont aux planners existants, via openResolvedProfile/
openResolvedProfileSession typés. Le profil garde ses commodités ; les helpers
raw de sessions ne sont pas élargis. NavigationProfileWire est sous
internal/transport/profile pour les descripteurs communs ; le descripteur
Volume appartient à VolumeWire. Providers et sessions restent à ranger dans
leur lot, sans nouveau fichier de façade racine.

ProfileAccess.Borrow est un raccord interne spécialisé : implémentation native,
thread et fermeture contrôlés ; pin exclusif pendant encodage Java, ouverture/
résolution et callbacks. Close et seconde opération refusés avant effet ; un
thread tiers ne peut ni lire ni relâcher le scope. Le borrow expire en
try-with-resources et ne possède pas la ressource. Ce pin évite de retenir un
pointeur dont la fermeture serait acceptée pendant la lecture d'une collection
hôte avant l'appel C.

Le refus réentrant préserve la forme de l'API : Preparation/Diagnostics et
phase absente pour la préparation steering, PlanningException pour
résolution/close. Travail zéro quand aucun appel natif n'a eu lieu ; aucune
préférence/donnée native fabriquée. Les autres erreurs et callbacks conservent
leurs chemins. Résolutions et préparations utilisent la même garde, sans
nouveau grant/retry. Un objet Java O(1) temporaire par scope et un flag par
profil, sans map ; coût VM distinct des crédits/octets natifs, sans gain
CPU/RSS annoncé.

Six records, constructeur/état/builder, résolution racine/requête et cleanup,
budgets des rapports, ouvertures Ground/Volume et descripteurs sont comparés
à leurs corps d'origine sous les raccords/scopes. Dix-neuf autres corps de
consommateurs ne changent que d'imports/types ; la limite du fixture steering
est rendue accessible au nouveau test, sans changement de valeur.

Alternatives : helpers FFM dans le contrat, owner laissé à la racine,
wrappers/maps, DTO/getters par champ, friend générique ou nouveau protocole.
Contrats typés, providers existants et borrow spécialisé donnent un seul owner.
Noms binaires changés, recompilation requise ; internal conventionnel en
classpath sans JPMS. C/ABI 4 et C++ inchangés ; 27 fichiers restent dans rgn.

Trois sources indépendantes revérifiées :
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(durée de vie/confinement/fermeture ; ressource C opaque à contrôler séparément),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(propriétaire/emprunt et pointeurs pendants, sans reprendre JNI/finalizers),
[Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(ressource par portée et contrat explicite, confrontés au noyau).
Ces sources motivent propriété/scopes, pas quotas ou collision universelle.

### Préparation commune et graphes hôtes — T172 P24

Les réglages physiques du profil commun et de Volume dépendaient encore de
GroundSequenceRequest. La requête de séquence n'emploie pourtant aucun mesh ;
le C++ possède déjà MovementSequenceRequest/MovementSequenceLimits/MovementChecks
sous movement. Ce lot range les bindings de ces opérations existantes :
movement/preparation possède MovementSequenceRequest avec Phase,
PreparationSettings (quatre valeurs) et PreparationLimits (huit quotas).
navigation/search possède SampledSearchRequest et Node/Edge/Limits.

Composantes, ordre, surcharge sans sampledMoves, diagnostic des quotas négatifs
et emprunt des listes pendant prepare/open sont conservés. Les plans gardent
leurs copies natives après l'appel ; aucun List.copyOf ou contrôle nouveau
n'est ajouté au transport. L'indexation cubic puis sampled reste identique.

PreparationWire interne possède descripteur commun, phases, préflight des pas
échantillonnés et copie des modèles/pas. SampledSearchWire interne possède le
descripteur de recherche et l'encodage des noeuds/arêtes ; il réutilise le
descripteur physique. MovementWire reçoit tableau des modèles cubiques et
contrôle de cardinalité commun. GroundWire perd ces méthodes, sans wrappers
ou aliases ; ses autres conversions de domaine sont conservées.
RgnGroundInput et les fonctions C historiques conservent leur nom/ABI 4.
Les terminaux génériques et GroundHost restent encore dans les providers :
ce lot ne prétend pas avoir terminé la migration des propriétaires.

Les parcours restent O(V+E) pour le graphe, O(M+S) pour M modèles et S pas,
avec O(1) état local hors buffers d'arène et copies natives bornées existants.
Aucun owner/handle/algorithme ni allocation par élément supplémentaire ;
aucun gain CPU/RSS ou budget natif réduit annoncé. Le message de cardinalité
historique est conservé. Les sources publiques migrées sont sans FFM ; les
codecs restent internes conventionnels en classpath, sans sécurité JPMS.

Alternatives : réglages sous Ground ou imbriqués sous une séquence, copies
par domaine, alias obsolètes, nouveau service/framework de préparation.
Les valeurs communes nommées évitent ces faux propriétaires sans changer
les comportements. Recompilation Java requise, anciens noms binaires retirés.
[Qualification ciblée et limites](build.md#java-preparation-family).

Trois sources primaires indépendantes revérifiées :
[JLS 25 packages/imports](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
(cohésion/visibilité/imports),
[Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(contrats typés et responsabilités, confrontés aux types C++ existants),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(valeurs empruntées et copies/owners ; sans reprendre JNI/finalizers).
Ces textes motivent les frontières, pas nos noms, quotas ou une nouvelle
garantie physique. 25 fichiers restent directement sous rgn.

### Validation physique et requêtes de domaine — T172 P25

GroundHost possédait Validator/AnchorValidator/Validation, utilisés aussi par
Volume, profils, sessions et régions. Le C++ sépare déjà GroundStateSampler
de MovementWorld ; le binding n'a pas à imposer un sampler de polygone à une
validation physique. MovementValidator sous movement porte validate de phase
et son record Validation(status, work). AnchorValidator sous movement porte
validate de l'état exact et réutilise ce résultat. Aucun nouveau contrat de
monde prétendant couvrir des possibilités non exposées par l'ABI.

GroundHost sous navigation/ground et VolumeHost sous navigation/volume
étendent ce rôle commun. Ils possèdent respectivement sample/Sampler/Sample
et classify/Classifier/Region/Classification ; validate n'est pas dupliqué.
Les cinq Region sont des données Java pures, utilisables avant load, sans
codes FFM/ordinal dans la façade. Les anciens types et classes imbriquées à
la racine sont supprimés avec tous leurs consommateurs, sans aliases.

HostCallbacks reste l'unique collecteur de faute d'un owner natif et porte
les upcalls validator/anchor. preparationHost y assemble seulement validate
dans le descripteur ABI historique RgnGroundHost. GroundHostWire dans le
transport/ground possède l'assemblage Ground et les upcalls sample ;
VolumeHostWire dans le transport/volume reprend host/classifier/classify
et les cinq associations C explicites. Aucun sink d'erreur supplémentaire.
Leur code conserve statuts, crédits, propagation des exceptions et arènes.

La session conserve sampler dans l'arène d'appel, validator snapshot dans
snapshot et validator live dans lifetime. Ces contrats publics restent
confinés au thread propriétaire et empruntés selon les owners existants.
Ni fermeture/transfert implicite ni nouvelle autorité. prepare de séquence
accepte MovementValidator et fournit seulement validate : l'entrée C
existante vérifie seulement ce callback. Ses modèles, quotas et plan ne
changent pas. Les terminaux de préparation demeurent provisoirement dans
GroundPlanner ; leur rangement reste à faire, sans wrapper de compatibilité.

Alternatives : validation sous Ground, copies par domaine, superinterface
exigeant un sampler pour toute phase, nouveau World/framework, enum couplée
au natif. Les contrats de rôle et codecs séparés évitent ces dépendances.
L'adaptation reste O(1) par callback, hors calcul hôte et buffers fixes de
conversion existants. Aucun owner/map/stockage nouveau, aucun gain CPU/RSS
annoncé. Recompilation Java requise, ABI 4/C++ inchangés ; internal est une
convention classpath, sans confinement JPMS. 23 fichiers restent sous rgn.

Trois références primaires indépendantes revérifiées :
[JLS 25 interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html)
(sous-typage et méthode fonctionnelle héritée),
[Core Guidelines I.4/I.25/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(rôles substituables et responsabilités confrontés au noyau),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(emprunt/rétention/propriétaires sans reprendre JNI/finalizers).
[Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
précise upcalls/arènes/exception à la frontière ; même organisme que la JLS,
non compté comme source indépendante. Ces textes motivent les frontières,
pas nos noms, quotas ou une garantie physique nouvelle.
[Contrôles ciblés et limites](build.md#java-host-validation-contracts).

### Entrées des providers et préparation commune — T172 P26

GroundRequest, VolumeRequest et MixedRequest sont dans navigation/ground,
volume et mixed. Attempt/AttemptLimits appartiennent à GroundRequest :
la configuration d'une tentative ne dépend plus du propriétaire de profil
GroundProfileHandle. NamedMove/SetupLimits restent à ce profil spécialisé,
encore consommé. L'audit de production trouve un appel de from et les
fixtures en utilisent aussi ; la même factory de conversion est conservée,
publique dans le record déplacé, sans recopier sa logique. Champs, ordre,
validations, listes empruntées/copiées et valeurs sont conservés.

GroundWire/GroundProfileWire appartiennent à internal/transport/ground,
VolumeWire à internal/transport/volume. Les douze forwards de valeurs communes
sont retirés ; leurs consommateurs emploient GeometryWire/MovementWire/PlanWire.
Le mesh et son encodage restent à Ground ; les six codes d'axe sont explicites
dans son codec. Up est une valeur publique pure, utilisable avant load.
Les seules visibilités techniques élargies concernent internal ; aucun
constructeur de session/pointeur/FFM n'est ajouté aux contrats publics.

MovementPreparation sous movement/preparation est le contrat de préparation
de séquence et recherche de graphe fini hôte. Sa factory load(Path) sélectionne
NativeMovementPreparation, stateless sous internal/runtime/preparation,
après le chargeur commun. Les corps réels des deux terminaux, de leur helper,
des callbacks, quotas et appels C viennent de GroundPlanner, sans délégation
à une copie obsolète. Le même NativePlan possède les résultats/ressources ;
ni wrapper par appel, DTO intermédiaire, map ou nouvel owner natif.
Le contrat et ses types imbriqués restent sans FFM. Les anciens terminaux
sont supprimés et leurs consommateurs exécutent les mêmes scénarios.

Les constructeurs/factories des sessions partagent encore le package des
providers. Les déplacer en rendant ces signatures raw publiques est rejeté.
La prochaine étape sépare les contrats/owners des sessions et leurs résultats
communs encore sous GroundSession, puis permet de ranger les providers.
MixedProfileWire reste aussi ouvert : il contient encore ouverture et codec.
Ces accès existants ne deviennent pas une architecture cible approuvée.

Alternatives : étendre l'API raw des sessions, forwards de valeurs par domaine,
requêtes dépendant d'un owner, codecs en API publique supportée, wrappers des
anciens terminaux ou second moteur. Données, contrats et opérations internes
réutilisent le noyau unifié. Une implémentation Java O(1) par load sans budget
propre ; parcours/copies O(V+E), O(M+S), O(1) état local hors buffers et copies
natives bornés identiques. Aucun gain CPU/RSS annoncé. Recompilation Java
requise, ABI 4/C++ inchangés, internal classpath conventionnel sans JPMS.
17 fichiers restent directement sous rgn.

Trois références primaires indépendantes revérifiées :
[JLS 25 packages](https://docs.oracle.com/javase/specs/jls/se25/html/jls-7.html)
(imports/visibilité/cohésion, sans module Gradle par package),
[Core Guidelines I.4/SF](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed)
(contrats typés et responsabilités, confrontés au noyau),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(données d'entrée, propriétaire/emprunts sans adopter JNI/finalizers).
Ces textes éclairent les frontières, pas nos noms, quotas ou une garantie
physique nouvelle. [Qualification ciblée](build.md#java-provider-inputs).

### Contrats et propriétaires de sessions — T172 P27

NavigationSession sous navigation/session est une interface avec les 25
signatures publiques existantes et onze types communs : six anciens records
plus Change/Report/Disposition/Repair/Admission déplacés de GroundSession.
Ces résultats de réparation concernent aussi Volume et Mixed. GroundSession
sous navigation/ground étend le contrat et garde Input ; MixedSession sous
navigation/mixed garde Crossing/Ports et ports(). Champs, ordre, validations,
zéro versus absence et fermeture sans exception checked nouvelle sont conservés.
Disposition est pur avant load ; ses six codes C sont décodés explicitement
dans SessionWire interne, avec le même diagnostic inconnu, sans ordinal.

NativeNavigationSession sous internal/runtime/session reprend le même état,
les 25 méthodes, helpers, buffers, factories et cleanup. NativeGroundSession/
NativeMixedSession reprennent les deux implémentations concrètes, avec le
même objet d'état et aucune façade de délégation. Les interfaces publiques
ne possèdent ni constructeur, arène ni pointeur ; les constructeurs/factories
raw nécessaires aux planners sont seulement dans les classes internal.
SessionWire appartient à internal/transport/session ; entrées de domaine et
conversions communes restent explicites, sans nouveau pipeline ou owner.

PlanAccess garde thread, scopes, faute et une unique MovementExecution.
Le snapshot initial est possédé ; staged ferme sur refus/exception, l'ancien
snapshot ferme seulement après committed. Le callback live reste dans
lifetime. Close tente le plan avant snapshot : un refus de fermeture du plan
ne libère pas son snapshot. Aucun grant, budget, reçu ou renouvellement
modifié. Ports garde sa lecture de métadonnées immuables après fermeture.
La réflexion de test vise le champ privé du propriétaire interne réel,
sans nouveau hook public ni changement de critère de durée de vie.

Alternatives : constructeurs raw publics des contrats, classe publique avec
FFM, wrapper/owner en plus, données/protocoles copiés par domaine ou map.
Les interfaces et mêmes objets internes évitent ces voies. Pas d'objet ou
protocole par opération supplémentaire ; mêmes parcours/buffers bornés.
Six codes en O(1) sans table par appel, hors initialisation FFM ; aucun gain
CPU/RSS annoncé. Recompilation Java requise, ABI 4/C++ inchangés, internal
conventionnel en classpath sans JPMS. Les anciennes racines sont supprimées.
Treize fichiers restent directement sous rgn ; le déplacement des providers,
les flux encore dans MixedProfileWire et les régions/champ restent ouverts.

Trois sources primaires indépendantes revérifiées :
[JLS 25 interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html)
(contrats sans état et héritage),
[Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(ressources/propriétaires par portée et contrats typés),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(propriété/emprunt/rétention sans adopter JNI/finalizers).
[Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
précise confinement/fermeture ; même organisme que la JLS, pas une source
indépendante. Ces textes motivent les frontières, pas nos noms, quotas ou
une garantie physique nouvelle. [Qualification ciblée](build.md#java-session-ownership).

### Providers et ouverture des profils — T172 P28

GroundPlanner/VolumePlanner/MixedPlanner sont des interfaces sous leur famille
navigation, avec les signatures d'instance existantes (14/9/4) et SessionInput
Volume. load(Path) conserve NativeLibrary et sélectionne un Native*Planner
stateless sous internal/runtime/planning : un objet par load, aucune façade
par appel. Les six terminaux techniques typed openResolvedProfile/Session
servent le propriétaire de profil commun/tests ; ils appartiennent aux
implémentations internes, sans wrappers statiques dans les contrats publics.

GroundProfileHandle est aussi un contrat sous navigation/ground, avec ses
deux records et quatre méthodes. Le DSL GroundProfile/GroundNavigation et des
fixtures le consomment encore. Le retirer sans parité de configuration/quotas
avec le profil commun supprimerait un service utilisé ; il est conservé.
NativeGroundProfileHandle possède le même handle, état, résolveur, defaults,
cleanup et setupWork copié lisible après close. Aucun nouvel owner ou map.

Un défaut de durée de vie est corrigé : avant C, une collection hôte pouvait
fermer le profil pendant l'encodage. Un reproducer sûr interrompt toujours
size après tentative de close et avant C ; il échouait sur l'ancien code.
Le nouveau flag opening encadre tout open en try/finally, avant lecture des
listes et jusqu'au retour natif. Thread vérifié en premier, close/open réentrants
refusés REENTRANT/work zéro, flag libéré sur succès/refus/exception. Pas de
GroundProfileAccess, objet par ouverture, reset ou nouveau grant.
La garde est liée à l'ouverture : les validations du plan après son retour
ne nécessitent plus le profil. Le test ferme le profil puis termine le plan.

MixedWire dans internal/transport/mixed possède host/frame/port/input. Son
encodeur de champs Volume est partagé par les requêtes directes et profils,
sans DTO/interface public. MixedProfileWire est un codec pur dans cette famille :
les deux ouvertures réelles sont intégrées aux deux terminaux existants de
NativeMixedPlanner sous le même ProfileAccess.Borrow et les mêmes factories
NativeSession. Arènes, clés, frames, erreurs, quotas et appels C sont conservés.
Pas d'ouverture de ressource conservée dans Wire ou de pipeline concurrent.

Alternatives : façades concrètes racine, suppression immédiate du profil,
wrappers par overload, pointeurs dans les contrats, map/bus/owner pour le pin,
transport mêlé aux ouvertures. Les contrats et mêmes objets internes séparent
ces responsabilités. Recompilation requise, anciens types/terminaux supprimés
sans alias ; internal conventionnel en classpath sans JPMS. ABI 4/C++ inchangés.
Même travail natif et tableaux bornés ; un booléen retenu par profil spécialisé,
gestion O(1) hors encodage/calcul hôte/natif, sans allocation par ouverture.
Aucun gain CPU/RSS annoncé. Huit fichiers restent à la racine : régions/champ.

Trois références primaires indépendantes revérifiées :
[JLS 25 interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html)
(contrats de rôle et sélection sans état parallèle),
[Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriétaire/durée de vie et contrats typés),
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(emprunt/référence pendante sans reprendre JNI/finalizers).
[Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
contrôle les segments, pas la destruction d'un objet C opaque ; même organisme
que la JLS, non compté indépendamment. Ces textes motivent les frontières,
pas nos noms, quotas ou une nouvelle garantie physique.
[Preuves ciblées](build.md#java-provider-ownership).

### Régions et champ de destination — T172 P29

Décision P29 retenue avant code (9 novembre 2026) :

- navigation/regional possède RegionalGeometry et RegionalRefinement (données,
  contrats Provider et résultat fermant son plan), ainsi que les interfaces
  RegionalRoute et RegionalWorld. navigation/field possède DestinationField
  et ses huit records publics. Les factories existantes sélectionnent le
  même objet natif concret, sans second owner ou wrapper par appel.
- Les trois owners actuels deviennent NativeRegionalRoute/NativeRegionalWorld
  sous internal/runtime/regional et NativeDestinationField sous
  internal/runtime/field. Les trois codecs vont dans internal/transport/regional.
  Seuls leurs points d'entrée nécessaires deviennent publics dans internal.
  Arènes, callbacks, partage/références, copies, grants, statuts et cleanup
  restent ceux des owners actuels ; aucun changement C++/ABI.
- Un monde fourni au backend natif doit être un NativeRegionalWorld :
  conversion interne typée, null refusé comme avant, implémentation étrangère
  refusée avant pointeur/callback. Les interfaces restent substituables pour
  les consommateurs Java, sans promettre une interopérabilité de handles.
  Pas de map, emprunt alloué ou protocole de durée de vie supplémentaire.
- Audit de réentrance : le champ possède déjà une garde partagée par ses
  aliases. La route protège ses opérations et les collections régionales
  sont lues dans les upcalls protégés par C. L'ouverture du monde ne lit pas
  de collection hôte. Ne pas ajouter un pin sans défaut démontré. Garder les
  refus de fermeture du monde retenu par un plan et l'unique autorité.
- Tous les consommateurs Java réels sont des tests de binding ; aucun
  adaptateur Minecraft/Studio ne consomme ces huit types aujourd'hui.
  Migrer imports et contrôles API/JAR ensemble ; supprimer les anciennes
  classes sans alias. Recompilation des utilisateurs requise.

Alternatives : garder des façades concrètes à la racine, ajouter un owner
par façade, copier les données Ground/Volume dans une API régionale parallèle,
exposer des segments ou supprimer les services encore utilisés. Les contrats
et mêmes objets internes évitent ces doublons. internal reste une convention
classpath, pas une isolation JPMS. Le rangement ne qualifie ni une navigation
illimitée ni le DSL global ; aucun gain CPU/mémoire annoncé.

Sources primaires indépendantes revérifiées :
[JLS 25, interfaces](https://docs.oracle.com/javase/specs/jls/se25/html/jls-9.html)
(contrat sans état d'instance),
[Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriétaire explicite et interface typée),
[SWIG, Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
(références natives et durée de vie des objets liés, sans adopter JNI/finalizer).
[Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
complète l'analyse des scopes/threads ; même organisme que la JLS, pas une
quatrième source indépendante. Ces références motivent la séparation,
pas les noms des dossiers ou une nouvelle garantie physique.

Qualification : six tâches ciblées distinctes passent sur Windows et Linux,
directes et paquet. Audit des trois owners/factories/cleanup, des trois codecs,
des deux holders purs, de 29 signatures publiques et des 25 records route/champ.
Les huit anciennes familles et toutes leurs classes imbriquées sont absentes
des deux JAR. Aucun fichier Java ne reste directement sous rgn. Les autres
familles, le DSL et les implémentations natives C++ gardent leurs propriétaires.
[Preuves et limites](build.md#java-regional-field-ownership).

### Choix de steering des profils dans les bindings — T172 P30

Le C++ définit la section et son application physique. Cette unité expose
ce contrat ; les paramètres et branches Java ne constituent pas un second
moteur de décision ou un DSL distinct faisant autorité.

Décision P30 — mapping C/Java instruit avant code :

- Étendre les mêmes sections typées avec la recette, sa permission et ses
  origines/axes inspectés. RgnNavigationProfileOptions reçoit une configuration
  de profil optionnelle (sections existantes + caps explicites de longueur,
  candidats following et mémoire following). Même grant/inputBytes du setup,
  même résolveur : pas de profil intermédiaire ou nouveau terminal Create.
  Cette couche profile peut remplacer les valeurs communes existantes.
- Java expose Builder.configuration(NavigationSections, ConfigurationLimits).
  steering et steeringRecipe se configurent ainsi sans following fictif.
  Les sections de création conservent les capacités de leur décodeur :
  incremental se règle par repair ; axes orientés/évitement liés à un frame
  requièrent le contexte d'orientation existant. Refuser explicitement les
  entrées non supportées, jamais les ignorer. Le DSL complet reste plus large.
- Absence de recette hérite ; pas de clear implicite. Le builder conserve une
  référence Java, la recette native reste ouverte jusqu'à resolve. Le profil
  copie ensuite son handle partagé C++ ; recette/profil sources peuvent fermer
  avant effet. Les snapshots inspectés copient leurs clés sous la limite du
  rapport et restent lisibles après fermeture.
- Pin de l'owner existant NativeSteeringRecipe avant toute lecture de données
  hôtes jusqu'au retour natif. Scope temporaire, pas nouveau propriétaire C,
  map ou payload copié ; O(1) objet Java par emprunt, flag restauré sur tous
  les retours. Recette fermée/étrangère/mauvais thread refusée ; close/opération
  imbriquée refusée pendant l'encodage et les callbacks. Appliquer le même
  scope aux terminaux ad hoc existants qui transportent ce handle.
- Copier la recette dans le décodeur C interne sous le CallGuard déjà acquis,
  après contrôle thread/handle. La copie immuable ne réutilise pas l'entrée
  publique qui refuse justement une réentrance sous ce guard. Les entrées
  publiques conservent leurs contrôles. Aucun pointeur C brut dans l'API Java.
- Une entrée ad hoc portant une autre recette n'altère pas un profil déjà
  configuré : refus explicite si les deux sélections coexistent, avant bind/
  callback. Sans sélection détenue, les services ad hoc restent disponibles.
  Le codec partage l'overlay de clés existant pour décoder les inputs courants ;
  il ne bind pas une seconde fois la recette configurée. Le noyau garde son
  binding unique sous le grant courant ; préférences et admission séparées.
- Les records C changent de layout : ABI 5, génération FFM et probe du même
  en-tête, rejet des anciennes bibliothèques. Recompiler consommateurs/produits
  dans les arbres existants ; pas d'alias binaire, stub ou SDK neuf par essai.
  Retirer les anciennes signatures Java internes et adapter leurs consommateurs.

Alternatives écartées : CreateWithRecipe séparé, publication puis patch,
following obligatoire, capture d'un handle sans pin, reconstruction de recette
depuis une copie Java des axes, grant supplémentaire pour les sections.
Le raccord retenu conserve résolution atomique et stockage partagé natifs.
Les builders ne possèdent pas encore toutes les ressources du futur DSL
robotique ; la recette doit rester ouverte jusqu'au terminal de résolution.

Sources indépendantes revérifiées :
[WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) pour le partage,
[Arena Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
pour scopes/thread et les limites de leur sécurité sur les handles opaques,
[SWIG Java ownership](https://www.swig.org/Doc4.3/Java.html#Java_memory_management)
pour la rétention des objets natifs liés, sans reprendre JNI/finalizers.
[ROS 2 paramètres](https://design.ros2.org/articles/ros_parameters.html)
complète la résolution atomique/autorité de refus. Ces références ne prouvent
ni nos layouts ABI, quotas ou garanties physiques ; les probes/tests le feront.


Le décodeur C partage l'overlay existant ; seule la préparation du noyau bind
le choix configuré. L'entrée ad hoc conserve son bind pour les profils sans
sélection détenue ; sa coexistence avec une sélection fixe est refusée.
Les scopes Java conservent les types d'erreurs des opérations existantes :
rapports REENTRANT en composition/préparation/continuation, PlanningException
en résolution, ExecutionException sur close. Pas de callback/encodage relancé.

Qualification : [preuve C/FFM/Java et limites](build.md#profile-steering-recipe-binding).
Le socle natif common/profile/request existe ; le binding historique compose
une couche profil typée sur son setup commun partiel, puis une requête.
Ce résultat ne remplace pas les grands builders C++ possédés ou leur future
parité complète. Les recettes des builders Java restent ouvertes jusqu'au
terminal resolve ; après résolution, leur fermeture est indépendante.

<a id="native-profile-composition"></a>
## Composition de profil détenue par le kernel — T172 P31a

Contexte : le DSL demandé est défini en C++, puis reflété par les bindings.
L'audit suivant décrit l'état AVANT cette tranche, afin de distinguer les
services existants de la syntaxe d'assemblage encore manquante.


| Portion demandée | Contrat C++ actuel / propriétaire | Entrées et lacune constatée |
| --- | --- | --- |
| Corps et géométrie hôte | MovementBody, MovementWorld, MovementObservation | Le corps est une identité hôte, pas une hitbox copiée dans un profil. NavigationBuilder retient soit une référence, soit un shared_ptr de monde. Les observations appartiennent à la demande. |
| Catalogue / sélection | MovementCatalogue, NavigationConfigurationBuilder::movements | Le catalogue publié partage ses entrées immuables. Les setters synchrones empruntent les listes jusqu’au terminal ; capture fige maintenant clés, overrides et durées dans un input natif partagé. MovementGeneration reste une vue dans le record synchrone. |
| Common / profile / request | NavigationSettings, NavigationOverrides, NavigationConfiguration | Le résolveur possède les valeurs publiées, les tables following/mouvements et la recette. base capture son snapshot. common/profile/request restent empruntés par les setters synchrones ; capture détient désormais leurs clés/poids/axes et valeurs jusqu’au resolve ultérieur. |
| Recherche / réparation | SearchRegistry, IncrementalSearchRegistry, NavigationSession | NavigationBuilder::search sélectionne une famille et efface l'autre. Les deux familles lisent values().strategy. NavigationProfileBuilder et NavigationProfile::request assemblent maintenant les snapshots statique/réparation au kernel ; le vocabulaire fluent de routing reste à fournir. |
| Domaines / but | GroundMesh, Volume, MovementSource, AgentPlanRequest | Ground et Volume ont des surcharges partagées ; variantes Volume et choix restent empruntés avant construction. source() avancé est exclusif d'une sélection catalogue. Le source mixte utilise les services communs, pas ground().volume() qui se remplacent. |
| Smoothing ordonné | SmoothingSettings / SmoothingRegistry / smooth | Les clés de passes sont possédées par des strings/vector. Les permissions portent la révision exacte de la proposition et sont fournies au moment d'opérer ; elles ne sont pas une permission générale persistante du profil. |
| Steering / conditions | SteeringRecipe, SteeringGuards, SteeringSelection | Recette et gardes partagent leurs programmes sous quotas. Les choix conditionnels/observations restent des vues d'appel ; la configuration durable ne possède actuellement que la recette fixe. |
| Following / avoidance | NavigationFollowingSettings, PathFollowingBuilder, AvoidancePhaseSettings | Les poids et clés orientées sont des vues dans les records synchrones ; capture les détient avant resolve, qui publie sa table possédée. Les voisins/frame/certificats sont des observations d'appel, pas de la configuration à figer dans le profil. |
| Reprise / longue distance | MovementExecution, NavigationSession, guideRecovery, regional route | Rejointure et arrêt observé ont des services réels ; il n'existe pas encore de builder unique recovery(). Une nouvelle recherche ne remplace jamais une autorité engagée ni son grant. |
| Agent / session | NavigationBuilder::open/buildSession | Le plan/session partage la configuration et retient les sources construites. NavigationBuilder capture maintenant le snapshot résolu ; les registres restent empruntés. Les durées de vie PMR/hôte restent explicites au-delà du terminal. |

La façade Java NavigationProfile.Builder crée un setup commun partiel,
une couche typée de profil puis les demandes, en délégant désormais aux
propriétaires natifs du profil et de ses requêtes. La capture d'entrées non
résolues est native ; elle n'est pas encore exposée dans C/Java. Le vocabulaire
fluent complet doit être construit depuis ces contrats C++, puis reflété dans
les bindings sans seconde logique de composition.

La paire statique/réparation dispose maintenant d'un propriétaire C++ :
NavigationProfileBuilder capture des valeurs déjà résolues et produit un
NavigationProfile de deux snapshots au plus. Le résultat ne porte aucun
monde, observation, registre ou corps actif. La dérivation réutilise
NavigationConfigurationBuilder ; les tables mouvements/following et recettes
restent partagées, avec leur upstream explicite. Les fonctions de calcul
restent dans leurs familles, pas dans ce propriétaire de composition.

Les révisions statique et de réparation sont valides et distinctes. Une
configuration issue d'une demande ne devient pas un profil réutilisable.
La politique de base autorise explicitement stratégie et ressources
incrémentales ; le builder ne l'élargit jamais. Les limites de build bornent
la dérivation de réparation ; le snapshot statique garde son contrat de
résolution d'origine. Aucun grant n'est retenu ou recréé automatiquement.

Le builder de setup est sérialisé et non copiable/non déplaçable ; son
résultat contient des valeurs copiables/déplaçables. Les entrées par valeur
survivent aux temporaires. Toute erreur de dérivation ou réentrance refuse
le résultat entier. Construire un profil ne prépare/applique aucun mouvement.
Le coût supplémentaire fixe du terminal est débité du grant fourni.

Alternative retenue : valeurs possédées et résolution existante, plutôt
qu'un arbre d'expressions général ou une chaîne de callbacks. Les gardes
ont déjà un programme borné approprié à leur rôle ; elles ne justifient
pas une deuxième machine d'exécution. Une unique strategy mutable entre
recherche statique et réparation ne préserverait pas les demandes ouvertes.
Introduire deux nouvelles clés dans chaque ancien snapshot toucherait
aussi leurs origines et permissions ; les deux snapshots réutilisent ici
les contrats opérationnels existants sous un seul résultat de profil.

Cette première tranche ne capture PAS encore les couches common/profile/
request non résolues. Les copies de records/string/vector standard ne
rentrent pas dans les compteurs PMR des tables : pas de plafond agrégé
exact de mémoire du profil revendiqué. La capture bornée des sous-chaînes,
gardes durables, ouverture d'agent et grande syntaxe utilisateur restent
dans T172. Une façade Java seule ne peut pas fermer ces obligations.

Sources primaires indépendantes revérifiées le 9 novembre :
- [C++ Core Guidelines, ownership et transfert](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) :
  valeurs, RAII et distinction des références empruntées ; appui au contrat
  de capture, sans spécifier nos quotas ou notre API.
- [Eigen, pièges des expressions et temporaires](https://libeigen.gitlab.io/eigen/docs-nightly/TopicPitfalls.html) :
  une expression paresseuse peut garder une référence expirée. Comparaison
  des mécanismes, sans dépendance ou reprise d'algorithme Eigen.
- [ROS 2, conception des paramètres](https://design.ros2.org/articles/ros_parameters.html) :
  propriétaire identifié et validation atomique des groupes. Source de
  conception, pas preuve d'une réalisation de notre profil.
- [Standard C++, memory_resource](https://eel.is/c++draft/mem.res) :
  ressource d'allocation/désallocation et contrat de durée de vie ; le
  partage des données n'allonge pas la vie d'un upstream emprunté.
- [Boost.Parameter, catégories d'arguments](https://www.boost.org/doc/libs/latest/libs/parameter/doc/html/index.html) :
  entrée, transfert et forwarding sont des choix différents de la syntaxe
  nommée. RGN n'ajoute ni Boost ni un framework d'expressions.

Contrat : [profil natif](kernel.md#native-profile-composition).
Qualification native : [contrôles ciblés](build.md#native-profile-composition).
Le transport C utilise désormais ce builder pour la création initiale ;
il convertit les paramètres et transfère les résultats dans ses owners
existants. Son ancien bloc de dérivation initiale est supprimé. Les grants
externes de demande restent distincts des permissions de préparation interne.
La résolution couplée des demandes, encore dans le transport après P31a,
rejoint le même propriétaire en [P31b](#native-profile-requests). Le grand
chaînage de sous-expressions non résolues reste distinct de ces terminaux.

<a id="native-profile-requests"></a>
## Demandes couplées du profil natif — T172 P31b

Contexte : la création initiale est native, mais les demandes statique et
incrémentale étaient encore assemblées dans le transport. U25 exige le
contrat C++ comme source de la composition ; U04/U07 imposent permissions,
versions et ressources explicites. Les mécanismes réalisés ci-dessous
réutilisent les propriétaires et résolveurs existants.


Audit de départ : resolveProfileRequest convertit les sections, résout la demande
statique depuis parent.configuration, puis dérive la demande incrémentale
depuis cette MÊME base originale. Il remplace seulement stratégie/ressources
de réparation et réduit les plafonds du second par la résidence nouvelle du
premier. Les rapports recalculent actuellement ces totaux côté transport.
RgnNavigationProfile sépare encore configuration et unique_ptr de réparation,
bien que le kernel fournisse maintenant un seul résultat NavigationProfile.

Contrat et choix réalisés :
- NavigationProfile expose une opération synchrone request. Son
  entrée typée référence les NavigationOverrides et les éventuels mouvements
  seulement pendant l'appel. Elle porte la révision statique et, si le profil
  a une réparation, une NavigationRepairRequest : révision et éventuelle
  NavigationRepairOverride (clé et ressources ensemble). Absence d'override
  hérite de la sélection de réparation du profil ; une valeur zéro reste zéro.
  configuration.incremental n'est pas un deuxième canal ambigu de sélection :
  le nouveau contrat emploie le rôle repair pour cette section.
- Une entrée de demande n'est jamais une nouvelle base de profil. Révisions
  valides, fraîches vis-à-vis des deux snapshots, distinctes entre elles ;
  requête de réparation requise exactement quand le profil en possède une.
  Les permissions du résolveur restent effectives, sans élargissement.
- Résoudre deux fois depuis la même configuration statique originale, sous le
  même grant, puis publier un seul résultat NavigationProfileBuild. Échec du
  deuxième : destruction des temporaires, cause imbriquée préservée, aucune
  publication partielle. Pas de requête imbriquée via une base déjà dérivée.
- Pour chaque famille de tables, avec B le plafond fourni : résidence r1 et
  pic p1 du premier ; plafond restant B-r1 du second. Vérifier r1 <= B avant
  soustraction. Total r1+r2 ; pic max(p1, r1+p2), avec additions bornées par B.
  Les blocs hérités partagés ne constituent pas une nouvelle allocation.
  Le résultat expose les quatre totaux de tables publiées, calculés au kernel ;
  zéro sur échec signifie absence de tables publiées, pas absence de coût.
  Ressource de quota survivante par résolution, upstream durable ; pas de
  QuotaResource scratch capturée par un résultat retourné.
- RgnNavigationProfile conserve directement const NavigationProfile au lieu
  de deux champs et d'une allocation unique_ptr de réparation. Métadonnées
  thread/frame/autorisations externes restent dans le transport. Celui-ci
  conserve la validation des bits wire et conversions hôte ; il délègue
  fraîcheur, héritage, ordre, plafonds combinés et totaux au propriétaire natif.
  Aucune nouvelle ABI publique ni copie supplémentaire d'un profil parent.
  Mesure du layout MinGW x64 dans une sonde temporaire nettoyée :
  sizeof(NavigationConfiguration)=1456, sizeof(NavigationProfile)=2920 avec
  optional inline, handle partagé=16 octets. Pour ne pas doubler la réserve
  inline de chaque profil statique, le snapshot de réparation est détenu
  par shared_ptr<const NavigationConfiguration>, alloué seulement si présent.
  Cette solution transitoire de P31b est remplacée par le partage du snapshot
  lui-même en [P31c1](#shared-navigation-configuration) : repair redevient un optional
  de petit handle, sans second contrôle.
  Sa copie partage une valeur immuable ; les tables restent partagées comme
  auparavant. Alternative unique_ptr : ne permet pas la copie du résultat
  sans recopie profonde des settings. Limite : contrôle partagé/allocation
  standard hors compteurs PMR, pas de gain RSS total déduit de sizeof ;
  les profils avec réparation paient ce contrôle supplémentaire. La capture durable sous quotas reste à traiter pour ces allocations standard également.
  Un validRequestRevisions natif partagé permet aussi au transport son
  précontrôle avant conversion, sans recopier les comparaisons de révision ;
  request revérifie le même contrat avant toute résolution.
- request est une opération constante sans état de query/autorité partagé :
  vues et profil restent inchangés pendant l'appel, PMR/grant fournis par appel.
  Le CallGuard du transport continue à refuser sa réentrance ; aucune extension
  native n'est autorisée à muter les entrées depuis un callback. Les requêtes
  distinctes gardent des états isolés, sous upstream/global quotas appropriés,
  sans ajouter un verrou mutable commun au profil.
- Limites : ce terminal synchrone n'est pas encore la capture durable des
  sous-chaînes non résolues. Les allocations standard de settings sont toujours
  distinctes des compteurs PMR ; corps actif, mondes et autorité ne sont pas
  détenus par le profil. Pas de gain CPU/RSS revendiqué.

Alternatives : garder deux résolutions dans le binding laisserait la sémantique
C++ incomplète. Faire de la demande statique la base de réparation contournerait
le contrat de provenance et empilerait les couches. Un unique quota scratch
local commun ne doit pas survivre par des pointeurs de tables. Un moteur de
transaction générique ou un event bus n'est pas requis pour deux résultats
locaux et un déplacement final.

Sources primaires indépendantes revérifiées :
- [David Abrahams, Exception-Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  résultat transactionnel et garanties conditionnées aux contrats des composants.
  Appui au tout-ou-rien des résultats, sans rembourser les crédits déjà consommés ;
  aucune dépendance Boost n'est introduite.
- [ROS 2, Parameter API design](https://design.ros2.org/articles/ros_parameters.html) :
  propriétaire de configuration et validation de groupes atomiques. Document de
  conception, pas une preuve de cette implémentation ni de nos bornes mémoire.
- [WG21, memory_resource](https://eel.is/c++draft/mem.res) :
  allocation/désallocation via la bonne ressource et durée de vie des upstreams ;
  la formule de pic est notre déduction pour deux résolutions séquentielles,
  à prouver par des compteurs/fautes ciblés, pas un théorème fourni par ce texte.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) et
  [C++ Core Guidelines R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) :
  propriété partagée explicite et durée de vie du snapshot, avec la garantie
  transactionnelle décrite par Abrahams ci-dessus. Ces sources ne promettent
  ni une taille ABI particulière ni un allocateur rendu thread-safe.
- [LLVM Programmer's Manual, Error handling](https://llvm.org/docs/ProgrammersManual.html#error-handling) :
  erreurs typées inspectables, propagation explicite et ownership des résultats.
  RGN conserve ses ConfigurationStatus/movementIssue, sans importer LLVM.


La sonde x64 MinGW finale mesure sizeof(NavigationProfile)=1472, contre
2920 avant le snapshot de réparation partagé ; sizeof(NavigationConfiguration)
reste 1456. Il s'agit de réserve inline du type, sans heap ni RSS. La réparation
active alloue son snapshot et contrôle partagé standard ; ce coût n'est pas
un bloc PMR de table. Aucune baisse de mémoire totale d'un processus déduite
de ces seuls sizeof. Sonde temporaire nettoyée, pas d'outil installé.

[Contrat et exemple](kernel.md#native-profile-requests) ;
[qualification native/C/Java](build.md#native-profile-requests).
Les grandes sous-chaînes possédées et leur mémoire agrégée restent dans T172.


<a id="shared-navigation-configuration"></a>
## Capture des snapshots natifs — T172 P31c1

U25 impose le DSL natif avant sa façade Java. Cette unité corrige le stockage
et deux captures existantes ; elle ne remplace pas les sous-chaînes restantes
par un DSL de configurations déjà résolues. Décision consignée avant code :

Audit : NavigationConfiguration copie actuellement tous les records/strings/
vecteurs de settings dans chaque profil, builder de profil, plan et session.
Les tables mouvements/following et la recette sont déjà partagées. Le résolveur
navigation prépare les valeurs/following, puis le résolveur mouvement complète
la même proposition. NavigationBuilder::configuration et le setter base du
résolveur ne retiennent qu'une adresse ; une configuration temporaire peut
donc disparaître avant l'opération. sansMovements est une projection explicite
qui doit réellement abandonner le propriétaire de la table de mouvements.

Choix P31c1 :
- Un seul stockage privé pour l'état résolu complet de NavigationConfiguration,
  publié par shared_ptr<const State>. Ses getters conservent leurs contrats ;
  l'acquisition d'une copie est O(1), sans copie de clés/passes et sans allocation.
  La dernière libération peut détruire O(S+M+F) données/handles : ne pas l'annoncer
  O(1). Les états de query, observations et autorités restent hors du stockage.
- Construire un draft mutable privé dans le résolveur et ne produire le handle
  constant qu'après ses étapes navigation ET mouvements. Aucun const_cast,
  écriture dans un état partagé publié ou nouveau moteur de résolution.
- Le contrôle/état fixe utilise l'upstream durable de resolve quand il est
  fourni ; le terminal historique sans ressource utilise new_delete_resource.
  L'upstream doit désormais survivre à toutes les copies même sans tables.
  Les plafonds/compteurs de TABLES existants ne deviennent pas des compteurs
  du snapshot entier. Les allocations standard des strings/vector et leur
  travail de copie restent une dette explicite de capture non résolue.
- Les moves du handle restent utilisables comme les copies (partage constant),
  sans vue nulle après move. Les vues empruntent le stockage retenu ; aucun
  pointeur ne doit être utilisé après disparition de son dernier propriétaire.
  Remplacement d'un owner : swap du handle complet avant retraite de l'ancien,
  car le deleter/upstream peut rappeler le programme. Les setters capturant
  un owner gardent leur garde busy pendant cette retraite et refusent les
  opérations imbriquées ; un lecteur ne doit pas voir un handle partiellement assigné.
- withoutMovementSelection crée explicitement un nouvel état sur le même
  upstream, conserve les autres valeurs/owners, efface vraiment table,
  politique, provenance et statistiques de mouvements. Coût O(S), pas de
  copie paresseuse cachée ni de lien vers un parent conservant la table.
- NavigationBuilder::configuration et NavigationConfigurationBuilder::base
  capturent par valeur ce petit handle dans un optional, y compris les temporaires.
  Copier/déplacer ces builders conserve donc le propriétaire du snapshot ;
  leurs AUTRES entrées empruntées ne sont pas déclarées possédées par ce changement.
  Les paramètres peuvent rester const& : le setter copie le handle dans son
  stockage, sans la seconde acquisition atomique d'un paramètre par valeur
  dont le move préserve lui-même le propriétaire source.
- Le wrapper partagé de réparation de P31b devient redondant une fois que le
  snapshot lui-même partage son état : revenir à optional<NavigationConfiguration>
  dans NavigationProfile, retirer sa seconde allocation/indirection et adapter
  son unique consommateur C. Ce n'est pas une deuxième stratégie de stockage.
- Vérifier les consommateurs de l'ABI C++ privée : rebuild des cibles concernées
  des produits natifs, binding et Studio si nécessaire. L'ABI C opaque 5 ne change
  pas. Ne pas lancer un binaire consommant un nouvel archive avec un ancien header.

Alternatives : partager les seules tables laisserait les copies de settings ;
partager seulement NavigationSettings laisserait encore un gros record par agent ;
un pointeur emprunté ou une copie à l'écriture conserverait les ambiguïtés de durée
de vie/mutation. Ne pas fabriquer une abstraction de données publique parallèle.

Sources primaires indépendantes revérifiées :
- [Qt, Implicit Sharing](https://doc.qt.io/qt-6/implicit-sharing.html) : comparer
  copies profondes et partage de bloc. Nous retenons le partage IMMUABLE et une
  projection explicitement coûteuse, pas Qt ni son détachement implicite COW.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) et
  [memory_resource](https://eel.is/c++draft/mem.res) : propriété, dernier owner,
  allocateur et upstream. Les deux pages comptent comme UNE œuvre ; elles ne
  rendent pas les callbacks/PMR thread-safe et ne définissent pas nos quotas.
- [David Abrahams, Exception-Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  préparation locale puis résultat tout-ou-rien, sous contrats d'allocation/
  destruction. Référence de conception, aucune dépendance Boost.
  Ensemble : trois œuvres indépendantes, sans promesse CPU/RSS déduite des sources.

Le setter de NavigationProfileBuilder garde aussi son protocole busy pendant
la retraite d'un ancien snapshot. Les requêtes et résolveurs ne publient aucun
draft mutable : navigation puis mouvements complètent le même état local,
converti une seule fois en propriétaire constant. Le transport C inspecte
l'optional de réparation du même profil natif ; aucune logique ajoutée au Java.

Limites conservées : construire une nouvelle révision copie/valide encore les
settings standard ; seule l'acquisition d'un snapshot existant est O(1).
Libération du dernier owner, callbacks d'allocateur/modèle et synchronisation
de ressource ne sont pas O(1) garantis. Une ressource fournie reste vivante
jusqu'au dernier snapshot, même si ses compteurs de tables sont nuls.
Cette unité change le layout C++ et exige de reconstruire ses consommateurs ;
elle ne change ni l'ABI C opaque 5, ni le protocole d'autorité.

[Contrat et exemple](kernel.md#shared-navigation-configuration) ;
[mesures, FlameGraphs et qualification ciblée](build.md#shared-navigation-configuration).
Les données common/profile/request non résolues, clés, passes et choix empruntés
restent à capturer sous limites de travail/mémoire au moment de leur acquisition.


<a id="captured-navigation-input"></a>
## Entrées durables de configuration C++ — T172 P31c2

Audit des données : strategy, smoothing.strategy/chain et following.selection.strategy
sont des strings/vecteurs standard possédés par les records d'entrée ; leurs
copies allouent. following.weights et les trois clés oriented sont empruntés.
MovementGeneration emprunte durations ; sélections et MovementOverride empruntent
clés/listes/durées. MovementDescription et les limites sont fixes ; les extensions
MovementModel, SteeringRecipe, MovementCatalogue et le snapshot base ont déjà
des owners partageables. Corps, monde, observations et registres ne sont pas ici.

Choix :
- Ajouter capture(limits, work, upstream) au builder existant. Elle produit une
  NavigationConfigurationInput immuable stockable, qui détient toutes les
  couches/common/profile/request et listes actuellement fournies. Les emprunts
  doivent être valides JUSQU'À capture ; capture ne répare pas un temporaire
  déjà détruit. Une expression fluide peut appeler capture dans la même expression.
- Pas de second résolveur : input.resolve recompose un builder local puis invoque
  resolve existant. Capture vérifie uniquement formes/ressources de copie ;
  permissions, révisions, validité physique et modèles restent au terminal.
  Une capture ready n'est donc ni une configuration validée ni une admission.
- Données variables capturées dans des conteneurs PMR, état/contrôle sous
  QuotaResource + SharedResourceAllocator existants. Coquilles des records
  ne copient que leurs champs fixes, avec strings/vecteurs standard VIDES.
  Catalogue/base/recette/modèles sont partagés, sans chaîne de parents ajoutée.
- Limites publiques cumulées sur TOUTES les couches capturées : octets de clés,
  passes (stratégie simple comprise), poids, items de mouvements (sélections
  et patches), durées, octets vivants/pic alloués au nouveau stockage. Vérifier
  les nombres et charger le grant avant reserve/copie/parcours. Zéro reste zéro.
  Le contrôle de QuotaResource est upstream-owned et rapporté séparément,
  comme pour les propriétaires existants ; un upstream borné couvre ce coût.
- Temps O(K+P+W+M+D), stockage retenu O(K+P+W+M+D) plus état fixe, pour caractères,
  passes, poids, items et durées. Captures copiées en O(1) par partage immuable.
  Les ressources externes héritées et coûts allocateur/modèles sont exclus.
  Dernière libération non annoncée O(1), upstream vivant jusqu'au dernier owner.
- Au terminal, matérialiser les strings/vecteurs standard attendus par le
  résolveur actuel dans des temporaires locaux, en chargeant chaque caractère/
  élément AVANT copie. Ils sont bornés en taille logique par la capture mais
  restent hors de son compteur PMR : capacité/métadonnées standard et publication
  finale ne sont PAS un plafond de mémoire agrégé du moteur. Dette explicite,
  pas une mesure RSS ni un claim d'optimisation ; partager des vues de résolution
  pourra éliminer cette adaptation après preuve, sans dupliquer les validations.
- Préparation locale puis publication constante seulement au succès complet.
  Échec : source intacte, aucun input partiel, crédits consommés non remboursés.
  Garde busy du builder pendant capture, y compris callbacks d'allocateur ;
  faute réentrante ou grant épuisé refusés avant publication. Les terminaux
  d'un input constant ont leurs états locaux et ressources explicitement fournis.
- Les setters synchrones existants restent disponibles ; le DSL durable doit
  utiliser la capture avant de laisser disparaître les entrées. Aucun DSL Java
  concurrent et aucun nouveau comportement de navigation. Smoothing/gardes,
  agent/monde/but et opérateurs restent dans le grand chaînage T172.

Alternatives : copies directes des records laissent les spans empruntés et des
allocations standard avant contrôle. Capturer des lambdas par référence prolonge
l'ambiguïté. Un arbre d'expressions général ne résout pas ces owners et n'est pas
requis pour ces couches fixes. Une réécriture immédiate de tous les records publics
en types PMR casserait leurs consommateurs et leurs agrégats sans preuve de parité.
Une adaptation privée de données réutilise la résolution canonique ; ne pas la
présenter comme la fin des limites de publication/capture du produit entier.

Sources primaires indépendantes revérifiées :
- [Abseil, Strings Library](https://abseil.io/docs/cpp/guides/strings) :
  une vue ne possède pas ses caractères et ne prolonge pas un temporaire ;
  appuie la capture réelle, sans ajouter Abseil au produit.
- [WG21, memory_resource et polymorphic_allocator](https://eel.is/c++draft/mem.res) :
  ressource d'allocation/désallocation et propagation aux conteneurs PMR.
  La source ne définit ni nos compteurs ni nos quotas et ne rend pas le PMR
  thread-safe. Réutiliser les adaptateurs existants, pas un nouvel allocateur.
- [David Abrahams, Exception-Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication tout-ou-rien et injection à chaque allocation ; garantie conditionnée
  aux contrats des destructeurs/allocateurs et entrées immuables. Pas de Boost.

Le contrat réalisé est [NavigationConfigurationInput](kernel.md#captured-navigation-input).
Les champs fixes sont adaptés explicitement depuis NavigationSettings/Overrides ;
toute évolution de ces records doit revoir ces adaptations et leurs tests de parité.
Les statistiques de capture comptent les unités admises même en cas d'échec ;
residentBytes reste nul sans publication, peakBytes conserve le pic temporaire
demandé observé et quotaControlBytes distingue le propriétaire du quota.
Les allocations des blocs hérités ne sont pas recomptées comme stockage nouveau.

La couche native est la source du contrat. C/Java ne possèdent pas encore de
terminal de capture de ces entrées non résolues ; leurs profils résolus continuent
à appeler les propriétaires existants. Les noms de tâches, temporaires et variantes
de fixtures ne deviennent pas des comportements du kernel.

[Qualification ciblée et limites](build.md#captured-navigation-input).


<a id="native-profile-subchains"></a>
## Sous-chaînes natives du profil — T172 P32

Audit : les registres portent déjà les vrais calculs. SmoothingSettings possède
une sélection/chaîne standard ; son validateur et SmoothingRegistry garantissent
ordre, ressources et réalisation. NavigationProfileBuilder assemble déjà le
statique et la réparation ; NavigationConfigurationInput possède les données
hôtes mais ne peut pas encore recevoir la couche fluide d'un nouveau profil.
Le seul consommateur externe du layout de NavigationProfileBuilder est le
transport C navigation_profile.cpp ; Studio n'utilise pas ce builder.

Choix :
- Enrichir NavigationProfileBuilder, sans second moteur ni classe par preset.
  Un constructeur de composition reçoit un input commun capturé, les révisions
  de profil/effective, limites, grant de setup et upstream durables.
  routing().search(key, SearchLimits).repair(key, resources, revision).end()
  et smoothing(settings).then(key).then(key).end() écrivent dans SON stockage.
  Les proxies de famille empruntent ce builder, sans données/autorité autonome ;
  le builder doit leur survivre. Les proxies retournent leurs enchaînements
  par valeur (un seul owner emprunté), pour ne pas rendre une référence vers
  un proxy temporaire. Les getters sont qualifiés & et leur surcharge
  && est supprimée : l’appel direct sur un parent temporaire est refusé.
  Le propriétaire de ce mode doit donc être nommé jusqu'au terminal. Les clés
  sont copiées immédiatement sous quota,
  y compris depuis des temporaires. Un profil publié ne retient aucun proxy/grant.
- Cette syntaxe end() est un choix local de composition pour un seul owner, pas
  une norme prescrite par les sources. Les valeurs publiées restent celles du
  profil natif. Pas d'AST/callback général ou d'interpréteur supplémentaire.
  Les opérateurs/conditions et le grand agent/monde/but restent dans T172.
- L'input de composition accepte un common capturé (catalogue et sélection
  possibles). Le [complément natif suivant](#captured-profile-completion) permet
  une couche profil capturée de même révision, complétée par blocs disjoints ;
  base/requête restent refusées. Une seule couche profil passe au résolveur,
  sans masquer les sections existantes. L'entrée resolve publique garde ses
  trois couches ; le raccord de profil reste privé aux owners.
- La recherche et les passes héritent si la sous-chaîne n'est pas utilisée ;
  chaque search remplace sa section entière, chaque repair sa paire clé/ressources,
  then ajoute une passe dans l'ordre, doublons conservés. Une seconde déclaration
  smoothing est refusée : pas de suppression ou concaténation implicite de section. Une déclaration
  smoothing exige settings sans sélection préalable et un maximumPasses explicite ;
  zéro passe après sa sélection est invalide. Pas de defaults comportementaux.
  Pas de consultation/création de solveur au setup : les clés restent extensibles
  et l'absence d'un plugin est refusée par le registre au moment réel d'utilisation.
- Un seul nouveau bloc privé PMR, avec QuotaResource/SharedResourceAllocator
  existants : limite de caractères pour recherche/réparation/passes cumulées,
  limite de passes et octets vivants/pic, contrôle de quota rapporté séparément.
  Les settings copiés au setup sont fixes, leurs strings/vector restent vides.
  Partager l'adaptation fixe du smoothing avec la capture existante.
  Changer une clé remplace ses caractères dans la somme ; croissance et
  capacité réelles restent dans la limite d'allocation.
- Setup : O(K+P) en caractères/passages ajoutés et O(K+P) mémoire plus état fixe.
  Régler une clé remplaçante charge tous ses nouveaux caractères, pas seulement
  la différence. Grant chargé AVANT copie/croissance ; faute latching, garde
  busy et refus des réentrances. Le grant setup survit au premier build, qui
  scelle ce mode de builder (même en échec), sans retry ou renouvellement caché.
  Le mode historique configuration(snapshot)/repair garde son contrat existant.
  Mélanger un setter historique et le nouveau mode est refusé explicitement.
- Build matérialise les clés/passes vers les records canoniques sous SON grant
  explicite, ajoute la couche native de profil, puis reprend l'assemblage existant
  de réparation. Les permissions de stratégie/incrémental ne sont pas accordées
  implicitement. Réserver les tables du second résultat avec le restant après le
  premier et réutiliser le calcul de pic/totaux existant ; aucune publication
  partielle. Source, grant et les réglages standard gardent leurs contrats.
- Les capacités/métadonnées standard de matérialisation/publication, blocs
  hérités et coûts allocateurs restent hors du compteur PMR de setup. Ce n'est
  ni une borne RSS agrégée, ni un gain CPU annoncé. Dernière libération non O(1).
  Les profils/sessions et phases physiques continuent d'utiliser les owners actuels.
- Le layout du builder C++ change : rebuild du transport et de ses témoins C/JVM
  directs/paquet avant exécution ; ABI C opaque inchangée, pas de génération FFM.
  Aucun Studio/Paper qualifié par cette tranche ; Java ne définit aucun DSL nouveau.

Alternatives : plusieurs sous-builders propriétaires dupliqueraient états/quotas
pour deux familles simples ; des clés empruntées ou copiées dans std::string avant
limites perdraient la garantie d'acquisition. Réécrire les solveurs ou ajouter des
alias par algorithme serait hors besoin. Un arbre d'expressions et des callbacks
peuvent servir aux opérateurs futurs, mais ne remplacent pas l'ownership des données.
Le coût est une syntaxe de retour end() et une durée de vie explicite des proxies ;
ne pas les annoncer comme des sous-expressions autonomes stockables.

Sources primaires indépendantes revérifiées :
- [Nav2 Smoother Server](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/configuring_smoother_server/)
  et [Simple Smoother](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/smoother_plugins/configuring_simple_smoother/) :
  plugins C++ partageant les ressources ; un smoothing géométrique peut casser
  une faisabilité cinématique. RGN garde sa réalisation physique obligatoire.
  Deux pages d'UN même projet, aucune dépendance Nav2 ajoutée.
- [OMPL PathSimplifier](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) :
  plusieurs opérations de simplification, chacune avec validité et limites,
  raccourcissement distinct du lissage. Appui à l'ordre explicite dans le même
  service ; ni preuve de nos mouvements déclarés ni autorisation de retirer leurs tests.
- [WG21 memory_resource](https://eel.is/c++draft/mem.res) :
  allocation et propagation PMR, owner de ressource durable. N'impose ni end(),
  ni nos unités de travail ; ne rend pas les callbacks/allocateurs thread-safe.
  [WG21 ref-qualifiers](https://eel.is/c++draft/over.match.funcs#general-4) précise les ref-qualifiers
  utilisés pour refuser les parents temporaires ; même œuvre, pas une source indépendante de plus.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  préparation puis publication tout-ou-rien et fautes à chaque allocation.
  Les crédits ne sont pas remboursés ; aucun Boost ajouté.

Réalisation : profile_composition.cpp détient l'assemblage borné, les proxies
et l'adaptation des sections ; profile.cpp garde l'unique assemblage de snapshots
et le calcul de résidence/pic combinés. La capture et cette composition partagent
copySmoothingParameters sous motion/smoothing/detail/, sans déplacer les calculs
concrets de leurs familles/algorithms/. Aucun algorithme ajouté au transport.

Le nouveau mode du builder est scellé au premier terminal. Ses données de setup
restent dans le quota jusqu'à destruction du builder ; le profil publié possède
ses propres snapshots et ne retient ni builder/proxy ni grant. Un proxy copié
emprunte toujours le même parent : l'interdiction de l'appel direct sur un rvalue
n'est pas un borrow checker et ne dispense pas de respecter sa durée de vie.

Les statistiques de setup sont distinctes des tables publiées. La matérialisation
standard et le stockage hérité restent hors de ces deux compteurs spécialisés :
aucune borne mémoire globale ou économie RSS ne s'en déduit. Les booléens de
lifecycle et bornes nulles ne sont pas des réglages de comportement implicites.

[API et exemple complet de la tranche](kernel.md#native-profile-subchains) ;
[preuves ciblées et écarts de binding](build.md#native-profile-subchains).


<a id="captured-profile-completion"></a>

## Compléter le profil capturé dans le builder natif — T172 P33

L'audit du transport confirme douze sections natives : strategy, search, checks,
sequence, execution, path, incremental, steering, smoothing, following,
steeringAvoidance et steeringRecipe. Les options communes et la couche profil
restent distinctes ; la réparation possède sa révision et son snapshot. Les
catalogues/sélections ont déjà leur capture bornée. Le transport ne doit pas
transformer une section de profil en réglage commun pour satisfaire le builder.

Premier complément nécessaire : le constructeur composé accepte aussi un input
capturé common + profile, seulement lorsque sa révision profil correspond
exactement à celle du constructeur. Ses sous-chaînes complètent cette UNIQUE
couche avec des sections disjointes. Deux déclarations du même bloc sont une
erreur, même si leurs valeurs paraissent égales : pas de priorité implicite,
fusion récursive ou valeur invalide masquée. Base, requête et movementRequest
restent refusés. L'ancien cas de refus pour deux révisions de profil reste refusé.
Les origines communes/profil et les permissions de requête restent celles du
résolveur canonique. Une absence hérite ; zéro est conservé.

L'assemblage privé transfère les sections déjà possédées, sans nouveau catalogue
de sections ni propriétaire. Les douze champs typés sont parcourus une fois sous
le grant de résolution : O(F), F fixé par NavigationOverrides, et O(1) mémoire
auxiliaire ; capture/adaptation des clés, passes, poids et publication gardent
leurs coûts et plafonds distincts. Les snapshots ne retiennent pas le grant.
Les PMR et modèles partagés gardent leurs durées de vie existantes. Aucun ABI C
ni layout public n'est ajouté dans ce premier complément ; le raccord C/Java
suivant devra publier des quotas de capture/composition explicites, sans inventer
de plafonds dérivés cachés à partir du nombre de sections.

Alternatives écartées : rabattre les surcharges dans common perd les origines ;
laisser C/Java fusionner créerait une deuxième sémantique ; conserver un snapshot
déjà résolu comme base du nouveau constructeur masque le rôle et ne transmet pas
les entrées capturées ; une priorité last-wins entre deux déclarations du même
profil rend les erreurs dépendantes de l'ordre d'adaptation. La complétion
disjointe est un choix RGN, pas une règle universelle des sources suivantes.

Trois travaux primaires indépendants revérifiés pour ce raccord :

- [C++ Core Guidelines, I.1/I.4/I.5 et R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés, préconditions explicites et propriété gérée par les ressources.
  Motive le même record natif et le refus explicite des collisions ; ne prescrit
  ni nos révisions ni la stratégie de fusion choisie.
- [OMPL, Planner, setup/checkValidity/setProblemDefinition](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  distingue paramètres, problème, préparation et recherche ; changer un problème
  peut exiger de vider l'état. Motive la conservation des rôles et validations
  du propriétaire existant ; OMPL n'apporte pas nos quotas ou profils immuables.
- [Oracle Java 25, Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  portée temporelle, fermeture et confinement des segments. Le prochain binding
  doit capturer avant fermeture et respecter les propriétaires ; une référence
  Java ou un proxy fluent ne prolonge pas automatiquement un pointeur C. Cette
  source ne définit pas la composition des sections natives.

Réalisation : resolveProfile reçoit la couche composée par valeur puis la transfère
au même résolveur privé. completeProfile déplace les seules sections absentes
dans un brouillon local ; la publication canonique garde toutes ses validations.
[Qualification et limites](build.md#captured-profile-completion).


<a id="native-profile-composition-transport"></a>

## Transport des sous-chaînes natives de profil — T172 P33

Le descriptor distingue common et effective de input.profile : le C++ possède
ces trois révisions et le transport ne doit pas les confondre. Aucun fallback à
la révision profil. Comme dans le propriétaire C++, common est une provenance
opaque qui peut être nulle ; profile/effective et la réparation sont des versions
publiées valides. Les demandes conservent la provenance et refusent de réutiliser
la révision effective déjà publiée. Ne pas ajouter un validateur divergent dans C.

Premier raccord : ajouter rgnNavigationProfileCompose, appel C synchrone vers le
constructeur composé existant. Il réutilise les entrées catalogue/options/sections
et la publication de profils ; pas d'owner C mutable supplémentaire. Les fonctions
existantes restent utilisées par leurs consommateurs et ne sont pas du code mort.
Le nouveau descriptor distingue recherche (clé + limites), réparation (clé,
ressources, révision) et smoothing (paramètres fixes + clés ordonnées). Absence
hérite ; une sélection vide ou une collision dans la couche profil est refusée.
Les clés extensibles restent des bytes explicites, jamais un enum de stratégies.
Les déclarations communes et les sections capturées ne sont pas fusionnées dans C.

Publier séparément les plafonds NavigationCaptureLimits et
NavigationCompositionLimits, plus la longueur maximale de clé de résolution.
input.work couvre conversion/capture/setup/résolution ; input.inputBytes borne
le stockage temporaire C, capture et composition ensemble via son QuotaResource.
Les quotas internes de capture/setup partagent cet upstream local ; tous leurs
owners sont détruits avant son retour. Les snapshots/tables utilisent l'upstream
durable existant et ne retiennent ni scratch, pointeur C, grant ou builder. Les
recettes empruntées restent protégées par leurs owners existants pendant l'appel.
Les statistiques distinguent conversion agrégée, capture, composition et tables ;
exposer tous les compteurs natifs de capture/composition (y compris collections
et contrôles de quota), les quatre compteurs de tables et l'issue mouvement,
en réutilisant le mapping existant plutôt qu'en perdant le diagnostic détaillé.
les capacités standard de publication et métadonnées durables ne deviennent pas
une promesse RSS. Aucun plafond implicite dérivé de la taille d'une fixture.

Le smoothing réutilise son record de paramètres. Dans cette entrée, strategies
et strategyCount doivent être nuls ; les clés viennent de la sélection ordonnée.
maximumConfigurationBytes borne les records de clés wire et leurs bytes avant
parcours ; les paramètres gradient/natural gardent le même décodage partagé.
Pas de fausse passe pour contourner la validation existante. options.repair et
la réparation de composition sont exclusifs ; une réparation commune est traduite
par la même sous-chaîne native. La permission interne de dérivation ne donne pas
de permission externe de requête.

API additive : conserver les layouts/entrées ABI 5 existants ; nouveaux records
et nouvelle fonction, sans les insérer dans un struct existant. Une ancienne
bibliothèque ABI 5 ne promet pas ce nouveau symbole ; pas de fallback silencieux.
Ajouter l'entrée au filtre jextract et vérifier sa génération et ses layouts.
La façade Java restera à raccorder après cette unité C ; ne pas la déclarer
qualifiée par une génération FFM seule.

Alternatives : un handle de builder C ajouterait destruction, état partiel et
pins persistants sans besoin pour ce setup data-only ; fusionner les sections
dans Java/C créerait une deuxième sémantique ; modifier les layouts existants
forcerait une rupture de tous leurs consommateurs ; limiter les clés aux enums
existants perdrait le contrat extensible natif. L'appel synchrone reste O(C+S+K+P)
de conversion pour C mouvements, S sélections, K caractères et P passes, auxquels
s'ajoutent les coûts déjà chargés par les builders ; pas d'optimisation CPU annoncée.

Sources primaires indépendantes revérifiées :

- [C++ Core Guidelines I.26 et I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i26-if-you-want-a-cross-compiler-abi-use-a-c-style-subset) :
  frontière C explicite, sans conteneur STL ni exception exportée. Ne prescrit
  pas notre version ABI ou nos unités de quota.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
  et [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  layouts natifs, portées, confinement et responsabilité des pointeurs étrangers.
  Motive l'appel borné à l'arène et les layouts générés ; deux pages d'un même
  travail, pas deux sources indépendantes.
- [David Abrahams, Exception-Safety in Generic Components](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants et publication tout-ou-rien en cas de faute. Le grant consommé n'est
  pas remboursé ; aucune dépendance Boost ajoutée.
- [WG21 memory_resource](https://eel.is/c++draft/mem.res) :
  contrat de ressource et durée de vie de l'allocateur utilisé par les conteneurs.
  Le quota et la distinction scratch/durable restent notre responsabilité.

Le décodeur fixe du smoothing est partagé avec les entrées historiques ;
aucune passe fictive ni calcul Java ajouté. Le mapping détaillé movementIssue
est partagé avec les requêtes existantes. L’enveloppe du quota temporaire
classe son propre dépassement en memoryLimit, même si une ressource imbriquée
avait signalé allocationFailure. Les erreurs de création de recherche gardent
unknownStrategy/allocateur/callback distincts au transport. Le filtre clang-tidy
vise maintenant le nom actuel rgn-java-bindings pour ses headers.

[Preuves ciblées, layouts et limites de façade](build.md#native-profile-composition-transport).


<a id="java-profile-subchains"></a>

## Sous-chaînes Java du profil natif — T172 P33

Le C++ possède le vocabulaire et les calculs. La façade ci-dessous adapte les
contrats Routing/Smoothing de NavigationProfileBuilder via le transport C
existant ; elle ne choisit pas une architecture Java concurrente.

### Décision instruite avant implémentation

Réutiliser le builder et le propriétaire de profil existants. Une nouvelle
fabrique profile(ProfileComposition.Settings) fournit révisions, SetupLimits,
CaptureLimits, StagingLimits et plafond wire AVANT acquisition. Les setters
existants restent le commun ; routing()/smoothing(parameters) sont des proxies
de profil, end() revient au même parent. Les contrats de famille résident dans
navigation/search et motion/smoothing ; les implémentations sous internal/runtime,
les codecs sous internal/transport. Pas de calcul de navigation en Java.

Extraire le builder imbriqué de NativeNavigationProfile dans sa propre classe
interne, sans nouveau moteur ou protocole de résolution. Le mode historique
conserve ses consommateurs et sa résolution réutilisable. Le mode composé est
confiné, AutoCloseable, scellé au premier terminal ou à une faute de setup ;
resolve(catalogueRevision) reprend les révisions/grants fournis initialement.
L'ancien terminal ne peut pas substituer d'autres révisions/grants dans ce mode.
Une faute/requête réentrante ferme la composition ; close libère son acquisition.

Acquérir une recette par copie partagée native indépendante lors de configuration,
avant de publier le nouvel état et retirer la précédente. La capture JNI
partage le `SteeringRecipe` C++ immuable via `NativeChoice`. Elle coûte O(1)
hors allocateur/refcount et borne la taille du handle. Le [lot
C71](build.md#steering-recipe-shortcuts-retirement) retire l'ancienne entrée C.
Pas de pin conservé sur l'objet utilisateur ; celui-ci peut être fermé après le
setter. Le builder détient au plus un handle capturé, libéré après résolution,
faute ou close. Le payload est existant et partagé ; contrôle standard/VM exclu
des quotas spécialisés, comme pour les autres handles. Pas de GC comme contrat
de fermeture. Une recette étrangère ou déjà fermée ne devient pas une capacité.

Écarter la reconstruction à partir de axes() : cette inspection survit à close,
mais n'est pas une acquisition native et dupliquerait le payload/validation.
Écarter le pin persistant qui empêcherait close sur l'objet utilisateur. Écarter
un handle C mutable de builder : les données Java détenues et l'appel terminal
synchrone suffisent. Les profils publiés restent des propriétaires indépendants.

Les chaînes acceptent clés String extensibles ET enums intégrés déjà publics.
Un export C de lecture rgnNavigationBuiltinKey renvoie les clés des catalogues
C++ pour les familles statique/incrémentale/smoothing ; ne pas recopier leurs
identifiants en constantes Java. Les enums sont stockés jusqu'au terminal,
sans requérir un chargement natif pendant un setup purement en données. Les
String sont immuables, les listes sont capturées sous plafonds avant croissance ;
les clés littérales comptent en UTF-8 avec le même validateur wire. Les passes
gardent ordre/doublons. Les plafonds VM logiques et les plafonds PMR natifs restent
distincts : les enums n'ajoutent pas de caractères JVM et toutes les clés natives
restent comptées/validées au terminal C++.

Employer un SegmentAllocator borné commun pour TOUS les buffers wire du mode
composé ; les sous-codecs conservent aussi leurs propres plafonds. Généraliser
les paramètres Arena en SegmentAllocator uniquement pour l'encodage sans callback.
Le lifetime des callbacks continue à utiliser Arena. Les grants natifs couvrent
la création C ; coûts de capture/encodage JVM explicitement séparés. Aucune
publication de profil ou commande pendant les appels fluent. Exposer rapports
de capture/setup/tables et cause mouvement, succès ou refus natif, sans annoncer
une mesure RSS globale. Étendre PlanningException sans perdre ses rapports existants.

Trois travaux primaires indépendants revérifiés :

- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) : copies et
  dernier propriétaire ; motive le partage natif plutôt que la reconstruction.
  Ne rend pas les modèles, ressources et callbacks arbitrairement thread-safe.
- [Oracle Java 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  portées et confinement des segments. L'arène wire est locale au terminal,
  pas le propriétaire d'un snapshot publié ; la fermeture des handles reste explicite.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  acquisition avant publication et invariants sous faute. Les crédits ne sont
  pas remboursés, une composition fermée n'est pas réessayée implicitement.

Ces sources cadrent durée de vie et publication, pas une syntaxe DSL imposée.
Qualifier cinq catégories : ordre/couches et données, acquisition/fermetures/
threads, permissions/versions, quotas/refus/erreurs/réentrance, réalisation
Ground/Volume et demandes sous le même propriétaire. Portée avant tests dans
tools/test/DEVELOPMENT.md ; ABI additive sans nouveau layout, génération FFM
et régressions directes seulement. T172 et ses autres chaînes restent ouvertes.


[Preuves ciblées et limites](build.md#java-profile-subchains). Les autres
portions du grand DSL restent dans objectif.md et le backlog global.


<a id="native-profile-steering-subchain"></a>

## Sous-chaîne native de steering du profil — T172 P34

### Décision instruite avant code

Audit source : NavigationSettings/Overrides possèdent déjà steering,
steeringRecipe et steeringAvoidance. NavigationConfigurationInput::resolveProfile
assemble des blocs disjoints dans la même couche. Le storage privé
ProfileComposition ne possède actuellement que routing/réparation/smoothing.
SteeringSettings et AvoidancePhaseSettings sont des valeurs fixes ; SteeringRecipe
est une poignée immuable partagée. SteeringGuards possède le programme, mais
SteeringSelection emprunte encore ses choix/observations et son view de gardes.
Cette dernière vue n'est pas un programme de profil durable.

Réaliser d'abord le raccord natif des trois blocs existants par
builder.steering(settings).recipe(recipe).avoidance(settings).end().build(...).
Proxy par valeur dans NavigationProfileBuilder, même parent nommé, accès rvalue
interdit comme routing/smoothing. Settings est déclaré une seule fois ; recette
et évitement peuvent être remplacés avant terminal. Les setters copient leurs
valeurs/poignées immédiatement sous la garde et le grant de composition existants.
Pas de nouveau registre, résolveur, protocole d'autorité ou fichier d'alias.

Le storage PMR conserve au plus une valeur de chaque bloc ; sa taille fixe est
comptée dans maximumBytes. Aucun nouveau caractère de clé n'est copié par recipe :
son payload existant et son upstream gardent leur durée de vie et leurs compteurs
propres. Chaque mutation et adaptation terminale consomme un crédit structurel ;
O(1) temps/stockage nouveau hors refcount, allocateur et retrait du payload partagé.
Le terminal passe ces trois blocs à resolveProfile, qui refuse les collisions
avec la capture, même si les valeurs sont égales, et conserve origines/politiques.
Les validateurs natifs existants restent seuls responsables des valeurs physiques.

Alternatives écartées : ajouter un second builder de profils (protocole dupliqué),
reconstruire les axes de recette (copie/pas de nouvelle capacité), conserver des
références de settings (dangling), ou recopier ces valeurs dans Java avant leur
contrat C++. Persister SteeringSelection tel quel est aussi exclu : il contient
des spans/pointeurs sur observations courantes. Les gardes durables restent à
composer ensuite avec leurs propriétaires ; ce premier raccord ne les prétend pas
réalisées et ne clôt ni P34 ni T172. La faisabilité/admission demeure observée.

Quatre travaux indépendants revérifiés avant code :
- [C++ Core Guidelines I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  types de rôle et détention explicite ; motive le proxy typé sans nouveau moteur.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) :
  copie du propriétaire partagé, pas duplication du payload. Ne possède pas
  automatiquement la ressource upstream utilisée par un objet alloué en PMR.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants et publication sous faute. Le grant consommé n'est pas remboursé ;
  les callbacks d'allocateur/désallocation restent couverts par la garde existante.
- [Craig Reynolds, Steering Behaviors, GDC 1999](https://www.red3d.com/cwr/steer/gdc99/) :
  distinction sélection, steering et locomotion. Motive les observations par appel
  et la validation physique séparée ; ne prouve pas notre sûreté ni un algorithme ORCA.

Portée préalable : étendre les cinq catégories navigation-profile-fluent dans
le témoin existant : valeurs/couches, propriété/temporaires, permissions/collisions,
ressources/réentrance et consommateurs physiques Ground/Volume. Régressions
profil/capture et steering-recette directement concernées, deux OS/arbre réutilisé.
Aucun nouveau binding/ABI avant qualification native ; publier ensuite le même
contrat, sans l'annoncer déjà couvert par les tests Java P33.

Le stockage fixe est inclus dans le bloc PMR de composition existant : pas
d'allocation ni propriétaire supplémentaire pour chaque setter. Le témoin
routing/smoothing garde ses cinq allocations setup mais son bloc fixe grandit
de 344 octets (pic 556 vers 900 sur ce témoin x64). C'est un coût temporaire
de construction, pas une allocation par nœud de recherche ni par tick d'agent.
Une allocation différée séparée économiserait ces valeurs absentes au prix d'un
second bloc/protocole de retrait ; cette unité conserve le mécanisme fixe sous
quota et documente son coût. Aucun gain CPU/RSS n'est déduit de ce choix.

La qualification de cette unité native et ses limites sont dans
[le propriétaire des preuves](build.md#native-profile-steering-subchain).


<a id="fluent-profile-sections-binding"></a>

## Un transport commun pour les ajouts de profil — T172 P34

### Décision instruite avant code

Les DTO C RgnNavigationSections, décodeurs et rapports existent déjà. Leurs
champs steering/steeringRecipe/steeringAvoidance représentent exactement les
valeurs/poignée de la sous-chaîne native qualifiée. Les options.configuration
représentent cependant une entrée capturée : y rabattre les nouveaux setters
fusionnerait deux déclarations de la même couche avant leur contrôle natif.
Cela perdrait collisions, phases de quota/travail et diagnostics.

Ajouter une seule entrée additive rgnNavigationProfileComposeSections, qui reprend
la signature Compose et reçoit en plus un RgnNavigationSections optionnel pour
les ajouts fluents. Réutiliser le même createProfile/resolve/composeProfile ;
Compose historique délègue avec absence d'ajouts, reste réel et utilisé. Aucun
nouveau layout, numéro d'ABI, opcode universel ou fonction C par setter.
Le masque requestedSections existant refuse explicitement les familles d'ajouts
pas encore raccordées ; actuellement seuls les trois blocs steering sont admis.
Une recette/évitement fourni sans déclaration de settings est invalide, comme
le proxy C++. Un pointeur nul ou ensemble vide ajoute zéro bloc.

Décoder avec readNavigationSections existant, ses crédits et contexte de frame,
puis appeler builder.steering/settings/recipe/avoidance natifs AVANT le terminal.
Aucune fusion des ajouts dans l'input capturé : resolveProfile reste seul arbitre
des collisions/origines/politiques et des valeurs physiques. Les quotas existants
capture/setup/PMR agrégé/travail/publication restent distincts et inchangés ;
les clés de recettes préconstruites restent partagées, pas de nouvelle table.

Java ajoute ProfileSteering dans motion/steering et steering(SteeringSettings)
sur le builder existant. Réutiliser les records NavigationSections.SteeringSettings
et Avoidance, les codecs existants et ProfileCompositionState ; pas de calcul
ou résolveur Java. Les valeurs sont capturées par setter, settings déclaré une
fois, puis recipe/avoidance remplaçables avant terminal. La recette est acquise
par share natif avant publication, comme configuration ; son utilisateur peut
fermer immédiatement. Deux rôles fixes, au plus un handle capturé et un handle
fluent, y compris si leurs déclarations entrent en collision ensuite. Ce plafond
structurel borne les contrôles fixes hors payloads/VM ; pas de liste de recettes.

Le terminal emprunte les deux capacités jusqu'à retour, sous la même garde.
Close/faute/terminal tentent de libérer toutes les acquisitions ; une fermeture
refusée conserve son propriétaire pour close explicite et ne masque pas la cause
initiale. Encodeur d'ajouts = NavigationSectionsWire, sur le SegmentAllocator
agrégé existant ; absence = aucun buffer d'ajouts. Le nouveau symbole manque
explicitement sur une ancienne bibliothèque : aucun fallback de comportement.

Alternatives écartées : modifier la taille d'un struct ABI 5 existant, donner un
sens caché aux champs reserved, merger en Java avant validation, doubler le
transport par famille, ou persister des vues de gardes/observations. Cette unité
n'expose pas des gardes durables non encore natives.

Trois travaux indépendants revérifiés :
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
  et [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  signatures ABI, symboles et portées des buffers. Un seul travail FFM, pas deux
  sources indépendantes ; ne garantit pas la durée de vie d'un handle C opaque.
- [WG21 shared_ptr](https://eel.is/c++draft/util.smartptr.shared) :
  plusieurs propriétaires d'un payload immuable, ressource upstream distincte ;
  justifie l'acquisition indépendante des deux rôles sans duplication des clés.
- [David Abrahams, Exception-Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  acquisition avant publication, retrait de toutes les ressources sous faute,
  invariants préservés ; aucun crédit remboursé ou grant renouvelé implicitement.

Étendre les cinq catégories C section-request/profile-steering et Java
ProfileCompositionContract : valeurs/couches, propriété/fermeture, permissions/
collisions, quotas/erreurs/réentrance, réalisation Ground/Volume. Générer FFM sur
les deux OS, réutiliser les paquets et régressions directement concernées ; pas
de nouveau SDK/campagne kernel/Studio/Paper ni affirmation sur les gardes durables.

Sans ajouts, Java continue d'appeler Compose ; avec ajouts, il utilise
ComposeSections. Ce choix découle des données demandées, pas d'une tentative
sur un nouveau symbole suivie d'un fallback si absent. Les DTO/layouts ABI 5
restent identiques. Le C++ est la définition de la sous-chaîne ; la façade Java
ne calcule aucune préférence, projection ORCA, garde ou admissibilité physique.

[Qualification, durées de vie et exclusions](build.md#fluent-profile-sections-binding).

<a id="owned-steering-program"></a>
### Programme conditionnel natif de steering — T172 P35a

Contexte du 10 novembre 2026, U06/U19/U25 : gardes et recettes possèdent déjà
leurs payloads, mais SteeringSelection emprunte ses compositions/observations.
La conserver dans un profil ne constituerait pas un programme durable.
SteeringProgram compose les deux propriétaires immuables existants et une table
PMR bornée de handles de recettes, puis réutilise le sélecteur et le binder.
Aucun deuxième évaluateur, graphe d'agent, registre ou protocole d'autorité.

La construction publie une fois ; première erreur conservée, réentrance incluse.
Une recette par racine, ordre conservé et fallback explicite. Les entrées fraîches
ont la même cardinalité ; seuls les records de la branche choisie sont liés.
Le refus choisi conserve son index et n'autorise aucune tentative secondaire.
Les inspections rendent des propriétaires partagés plutôt que des vues de
temporaires. Tous les upstreams hérités survivent aux derniers propriétaires ;
chaque appel utilise son grant, sans partager un état mutable d'agent.

Alternatives écartées : stocker les vues laisserait des emprunts pendants ;
copier toutes les clés/gardes par agent gonflerait la mémoire ; lier toutes les
branches imposerait leurs observations et O(C) gros records par appel ; générer
les branches par callbacks introduirait un protocole de contrôle supplémentaire.
Le coût assumé est un bloc partagé/table O(C), hors gardes/recettes héritées.
Bind conserve la validation O(N) du sélecteur et copie un snapshot O(1), sans
allocation ; aucun gain CPU/RSS revendiqué. Le raccord profil/permissions et
la façade C/Java sont les étapes suivantes, pas une propriété acquise ici.

Quatre travaux primaires indépendants revérifiés avant code le 10 novembre :

- [WG21, shared_ptr](https://eel.is/c++draft/util.smartptr.shared) : partage et
  dernier propriétaire ; aucune détention implicite d'une ressource upstream.
- [Stroustrup/Sutter, Core Guidelines I.4 et R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  ownership et contrats typés ; notre grammaire bornée reste une décision RGN.
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : séparer choix,
  steering et locomotion ; sélectionner n'est pas prouver la faisabilité.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique et injection des échecs ; les ressources consommées ne
  sont pas remboursées et les exceptions sont traduites dans nos statuts.

[Contrat C++](kernel.md#owned-steering-program),
[preuves et exclusions](build.md#owned-steering-program).

<a id="profile-steering-program"></a>
### Un choix natif pour recette et programme — T172 P35b

Décision du 10 novembre, U06/U19/U25 : remplacer le douzième champ natif
steeringRecipe par steeringChoice, optional de variant recette/programme, avec
une permission et une origine uniques. Les couches remplacent le bloc entier,
l'absence hérite et le résolveur/capture/complétion gardent leurs propriétaires.
Le proxy fluent recipe/program partage le choix avant publication. Les sources
et leurs consommateurs migrent ensemble ; aucun alias source obsolète conservé.

Un treizième champ de programme créerait deux permissions/origines et des clears
entre types, ou des états contradictoires. Garder le nom recette pour le variant
serait trompeur. Des méthodes/protocoles d'exécution doublés risqueraient de
diverger ; les mêmes méthodes prennent donc un SteeringRequest typé (composition
ou table d'observations), sans nouvel owner. Seul le programme configuré décide
la branche ; le résultat conserve son index et l'autorité existante son grant.
Le coût assumé : taille fixe du variant et métadonnée de clé maximale, mesurés
dans les fixtures, hors payloads hérités. Cette dernière évite une traversée O(C)
des recettes avant le grant de résolution ; acquisition et preflight O(1).

Le C ABI 5 garde ses layouts/symboles de recette fixe : convertisseurs explicites
vers le nouveau choix, inspection non représentable refusée. Aucune capacité
programme ni sélection cachée/fallback Java n'en découle. Le contrat du programme
C/Java reste la suite à définir depuis le contrat natif qualifié.

Sources primaires indépendantes revérifiées avant code :

- [WG21, variant](https://eel.is/c++draft/variant) : alternative typée et durée
  de vie ; ne définit ni nos permissions ni les garanties physiques.
  Le [texte C++20 N4861](https://timsong-cpp.github.io/cppwp/n4861/variant.ctor)
  précise les exceptions de copie ; le trait noexcept du variant n'est pas
  imposé comme dans le draft courant. Le code vérifie les copies non levantes
  de chaque alternative au lieu d'exiger ce trait du conteneur C++20.
- [Stroustrup/Sutter, Core Guidelines I.4/Con](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés/immutables ; une métadonnée dérivée n'ajoute pas de second owner.
- [Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) : séparer choix,
  steering et locomotion ; choisir ne prouve pas l'admissibilité physique.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique, invariants et injection ; aucun remboursement implicite
  du travail consommé ni renouvellement d'autorité.

[Contrat natif](kernel.md#profile-steering-program),
[preuves ciblées et exclusions](build.md#profile-steering-program).

<a id="steering-observation-acquisition"></a>
### Acquisition native après sélection — T172 P35c1

Audit du 10 novembre, U06/U19/U25 : les gardes Java sont des arbres de données
immuables. Le C reçoit leur forêt empruntée ; decodePhaseComposition sélectionne
une fois avant de décoder sa branche. Ce fonctionnement ad hoc ne peut être
réutilisé tel quel pour un programme imposé par le profil : celui-ci doit décider
dans son chemin canonique, sans refaire la sélection ni accepter un index hôte.

Choix : `SteeringObservationSource`, rôle C++ d'acquisition synchrone, retourne
un binding possédé obtenu avec la recette choisie. `SteeringProgramQuery` ajoute
sa cardinalité et une référence au source aux entrées fraîches existantes ; le
choix immuable et les owners de configuration/exécution restent identiques.
La même sélection charge ses nœuds, réserve un crédit de dispatch, acquiert une
branche, contrôle l'identité de son payload et publie son snapshot. Un pin local
maintient le programme si ses autres owners sont retirés pendant le callback.

Décoder toutes les branches demanderait des données inutilisées et O(C) records.
Sélectionner au transport puis au kernel doublerait travail et protocole. Un
index/certificat choisi à l'extérieur ajouterait une frontière de confiance.
Un callback retournant une composition empruntée pourrait rendre des pointeurs
vers son stack ; le binding possédé existant évite ce nouveau type d'observation.
Aucun AST/framework parallèle ou source de décision hôte n'est nécessaire.

Le coût assumé est un dispatch virtuel et un pin de partage par bind, O(1) en
mémoire temporaire, hors refcounts et acquisition propre. Le programme ne possède
pas le source ni ses upstreams. Chaque source/grant est sérialisé ou distinct ;
pas de réentrance de son propre acquire. Les owners existants refusent toujours
leur réentrance et conservent l'autorité. Le kernel vérifie l'épuisement latched
et rapporte la consommation réelle, traduit les exceptions et refuse les formes/
statuts/recettes étrangers. Aucun retry, retimestamp, nouvelle allocation de clés
ou seconde tentative physique. Un callback qui ignore volontairement le contrat
de travail/mémoire n'est pas rendu intrinsèquement borné par cette interface.

Sources primaires indépendantes revérifiées avant code :

- [WG21 N4861, virtual functions](https://timsong-cpp.github.io/cppwp/n4861/class.virtual) :
  substitution d'un rôle ; budgets et durée de vie demeurent des obligations RGN.
- [Stroustrup/Sutter, I.4 et F.53](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrat typé et absence de références échappant à leur durée de vie.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants de callbacks et refus atomique, sans remboursement de crédits.
- [Oracle 25, Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  downcalls/upcalls et ABI ; le futur transport devra préserver scopes/pins et
  contenir ses erreurs. Cela ne prouve aucun programme Java déjà implémenté.

La première qualification concerne le contrat natif et les consommateurs C/Java
existants reconstruits ; wire, handles du programme et façade Java restent à
définir/qualifier. [Contrat](kernel.md#steering-observation-acquisition),
[preuves](build.md#steering-observation-acquisition).


<a id="steering-program-transport"></a>
## Programme de steering : owner C et acquisition — T172 P35c2a


Audit : les handles de recette portent déjà owner-thread/share/close et les
rapports de sélection conservent index/hasBranch. Le C des gardes ne possède
que des descripteurs empruntés ; le convertisseur de steering.cpp et le builder
natif doivent rester les seuls traducteur et validateur. Le source natif acquis
existe, mais ne possède encore aucun adaptateur C. U06/U19/U25 exigent ce raccord.

Décision : owner opaque RgnSteeringProgram, créé avec forêt de RgnSteeringGuardNode
et tableau de handles de recettes (dernier = fallback). Quotas distincts pour
conversion temporaire, gardes possédées, choix possédés, cardinalité/profondeur
et grant. Rapports distinguent ces payloads, contrôleurs et handle ; recettes
héritées exclues. Inspect retourne compteurs, axes d'un choix et copie d'un
nœud, share un nouveau handle partageant le payload, close sur son thread.
Nouveaux symboles/types seulement : aucun layout ABI 5 existant ne change.

Le convertisseur de nœuds est partagé avec la sélection C actuelle. Ajouter au
builder C++ une capture forest(span, conditions), propriétaire immédiate dans
ses quotas, permise sur builder vide. Le terminal garde l'unique validation
structurelle complète ; ne pas recopier son parcours dans le transport.
Coût O(N) copie/validation et O(N) stockage, work débité avant copie ; erreurs
et réentrance conservent le premier refus. La conversion C possède son propre
buffer O(N), retiré après capture, sans AST parallèle ni pointeur persistant.

Dans ce lot historique, `RgnSteeringProgramObservations` fournit count, callback
et contexte. Cette variante est [retirée en C49](build.md#steering-program-observation-c-abi-retirement).
Le callback
reçoit l'index choisi et le crédit restant, remplit un ExtendedComposition et
retourne le couple status/issue de steering ainsi que son coût externe déclaré.
Les pointeurs de données restent valides jusqu'au retour du downcall. L'adaptateur
C dérive de SteeringObservationSource, réserve son crédit de conversion, appelle
une fois, débite spent même au refus/exception, décode cette seule composition
et bind la recette reçue. Aucun callback Java de décision, resélection, index
fourni par l'appelant ou retry. Le coût déclaré externe reste une obligation de
l'hôte, pas une mesure automatique de son CPU ; dépassement/exhaustion refusés.

Le nouveau Compose réutilise call/evaluate/writePreference et le rapport
RgnSteeringSelectionReport : index préservé même au refus avant epoch, mêmes
settings/spring/quotas, mêmes calculs C++. Il ne crée aucune autorité physique.
Les status/issue du callback se lisent depuis le catalogue reportStatus existant,
sans seconde taxonomie ; couple inconnu refusé. CallGuard et thread contrôlés
avant mutation des sorties en réentrance. Le callback ne peut détruire l'owner
actif via le C. C++ garde le pin de payload et le snapshot possédé existants.

Alternatives : champs réservés/agrandissement silencieux ABI exclus ; registre
ou arbre de gardes dupliqué exclu ; import ordinal réinterprété sans conversion
C/C++ exclu ; refaire tous les builders dans Java ou décoder les branches inactives
exclu. Le helper de capture et le convertisseur partagé sont des mécanismes
communs, sans algorithme/owner d'exécution supplémentaire. Travail O(N+C) au
setup, payload O(N+C) hors recettes héritées ; runtime une sélection O(N), une
acquisition et O(K) caractères décodés/liés, scratch propre O(1) hors source/registre.

Sources primaires indépendantes revérifiées avant code le 10 novembre :
- [WG21 N4861, span](https://timsong-cpp.github.io/cppwp/n4861/views.span) : vue
  empruntée ; la capture et les upstreams doivent être possédés explicitement.
- [Stroustrup/Sutter I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés ; aucune implication de layout compatible C/C++.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique, injection et invariants ; crédits non remboursés.
- [Oracle 25, Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI, upcalls et scopes ; génération/layouts réels obligatoires avant façade.

Le protocole est réalisé dans transport/steering_program.cpp, adaptateur du
programme C++ et de SteeringObservationSource. Le convertisseur de gardes
commun reste dans steering.cpp ; l'export Compose consomme le même
call/evaluate/writePreference que les préférences existantes. Aucun calcul
ou sélection n'est ajouté en Java. Les callbacks ne donnent qu'une observation
de la branche fournie par le kernel, et non une décision de branche.

Limites de cette tranche : préférence standalone seulement. Le profil C conserve
sa recette fixe ; la façade publique Java du programme, sa composition dans les
couches/profils et le raccord physique acquis C/Java restent ouverts dans P35c2.
Une sonde FFM générée exerce réellement downcalls/upcall ; ce n'est pas une
façade DSL terminée. [Contrat](kernel.md#steering-program-transport),
[preuves et coûts](build.md#steering-program-transport).


<a id="profile-steering-choice-transport"></a>
## Choix de programme dans les profils C — T172 P35c2b


Deux DTO nouveaux, aucun layout ABI 5 modifié : RgnSteeringChoice contient les
deux pointeurs typés recipe/program, exactement un présent. Le pointeur vers ce
DTO est optionnel : absence hérite, record vide ou double refuse. Il ne possède
rien après l'appel ; le lecteur partage immédiatement l'alternative native.
RgnNavigationSteeringLayers contient commonSettings, common, profile et
composition. Le réglage commun explicite remplace le bloc steering dérivé de
l'ancien following, pas un mélange de champs ; ses autres paramètres sont
inchangés. Les choix se résolvent common puis profil, composition séparée comme
la sous-chaîne native. Le profil capturé peut hériter des settings communs.
Un choix de composition exige les settings de cette sous-chaîne, comme la
recette actuelle. Même couche avec steeringRecipe historique et nouveau choix :
collision refusée, même si les pointeurs désignent les mêmes clés.

ComposeSteering ajoute layers au parcours ComposeSections partagé ; l'ancien
export délègue avec layers absent. common/profile/composition entrent dans le
même NavigationConfigurationBuilder/NavigationProfileBuilder sous les grants,
caps et révisions existants. Le convertisseur readNavigationSections reçoit un
choix optionnel ; requestedSections lui associe le bit historique recette,
qui désigne déjà steeringChoice dans les origines/permissions natives. Aucun
nouveau privilège ni évaluation de garde au setup.

ResolveSectionsWithChoice ajoute le choix à la requête du même résolveur.
L'autorisation externe est contrôlée avant conversion, puis la permission native
contrôle le remplacement entier. Le même snapshot de réparation et ses règles
de révision restent obligatoires. Absence ne supprime pas un choix existant.

InspectSectionsWithChoice retourne les scalaires/vues existants et exactement
un handle recette/programme possédé si la section existe ; leurs anciens
Destroy/Share suffisent. Les clés empruntées des scalaires restent liées au
profil ; le nouveau handle partagé lui survit. La création d'un handle fixe est
O(1), hors refcount/allocateur et coût de destruction du dernier propriétaire.
L'ancien InspectSections conserve sa capacité limitée à une recette et refuse
un programme AVANT de remplir la sortie. Les nouvelles sorties ne se publient
qu'après acquisition réussie ; réentrance laisse toutes les sorties intactes.
Pas d'owner générique, de second résolveur ou de registre de handles.

Mécanismes réutilisés : copyRecipe/copyChoice sous CallGuard existant ; un helper
par owner publie un handle de valeur et sert aussi à son Share public. Quatre
rôles fixes : O(1) conversion/état local, aucun parcours des C choix ou N gardes ;
les validations/captures/résolutions natives facturent leur coût séparément.
Les caps héritées bornent tables/keys ; handles et payloads déjà hérités restent
exclus comme auparavant. Contrôler que les anciens consommateurs de phase
refusent le programme au lieu de le traiter comme un choix libre. L'acquisition
physique du programme C sera la suite, pas annoncée par ce lot de configuration.

Alternatives : modifier/réinterpréter l'ABI existante exclu ; void* avec tag
exclu au profit de pointeurs typés ; trois owners concurrents ou une factory
par preset exclus ; nouvelle permission programme exclue car le choix natif est
une section entière. Un DTO contenant deux pointeurs autorise des états invalides
en C : ils sont refusés explicitement, le kernel conserve son variant typé.

Sources primaires indépendantes revérifiées le 10 novembre avant code :
- [WG21 N4861 variant](https://timsong-cpp.github.io/cppwp/n4861/variant) :
  alternative unique et durée de vie détenue ; pas un layout wire C.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  interfaces typées, responsabilités et ownership explicites ; ne prescrit pas
  les noms d'exports ou permissions RGN.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique et invariants au refus ; le grant déjà dépensé subsiste.
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  signatures/layouts ABI et durées de vie ; jextract et sondes réelles obligatoires.


Le raccord est implémenté dans les propriétaires de profils/sections/requêtes
existants. Aucun module ou owner de configuration supplémentaire n'est créé.
L'inspection partage un handle des owners recette/programme déjà disponibles ;
le même writer de scalaires sert aux deux entrypoints. Les anciennes phases
à composition isolée refusent le profil programme, avant locomotion/validation.

La façade Java et l'acquisition physique C/Java du programme sont encore
ouvertes. Une sonde FFM de création/requête/inspection n'est pas le chaînage
Java public ni une qualification de déplacement programme via C.
[Contrat](kernel.md#profile-steering-choice-transport),
[preuves ciblées et limites](build.md#profile-steering-choice-transport).


<a id="steering-program-phase-transport"></a>
## Programme physique acquis via C — T172 P35c2c


Quatre exports additifs : ProgramPreparePhase standalone (handle fourni),
ProfilePrepareSteeringProgramPhase (choix configuré uniquement), puis
ProgramContinuePhase et ProgramContinueProfilePhase (choix déjà retenu, aucun
nouveau handle). Même RgnPlan, SteeringHostWorld, callbacks, rapports et grant.
Aucun layout ABI 5 existant ne change. Une continuation ne peut remplacer le
programme ni revenir à une recette libre.

Le standalone doit fixer ses settings AVANT l'acquisition. Nouveau DTO
RgnSteeringResponseSettings : pointeurs spring, planeResponseTime,
rendezvousResponseTime, complétant les champs existants du SteeringInput.
Le profil conserve ses settings résolus ; la continuation ses settings retenus.
L'extension de composition d'une branche ne peut changer ces réponses physiques.
ProgramObservations reçoit optionnellement le SteeringSettings attendu et
vérifie les réponses avant son bind. Le helper de comparaison actuel est partagé
avec les phases fixes. Les préférences standalone existantes gardent leur
contrat ; seule la nouvelle phase programme impose sa configuration préalable.

prepare/continue acceptent en interne le source programme en alternative aux
intents existants. Les entrées simples gardent leur décodage. La branche programme
crée le même ProgramObservations, passe SteeringProgramQuery directement au
NavigationBuilder, et laisse le programme configuré sélectionner/bind une seule
fois sous le même grant. Pas de sélection en transport, pré-bind puis injection
d'une composition libre ou resélection pour copier les diagnostics.

La résolution du standalone programme dépense elle aussi le grant de phase,
sans appeler le résolveur de commodité à budget séparé. Sa limite de validation
des clés est dérivée des métadonnées immuables déjà possédées (clé structurelle
de routing et maximum des recettes) ; chaque clé acquise continue à respecter
le maximumKeyBytes public du SteeringInput dans le décodeur. Pas d'augmentation
du grant, copie de clés ou parcours des branches pour calculer cette limite.

Le standalone partage son programme dans sa configuration avant appel natif.
La continuation conserve cette configuration déjà immuable ; profil, handles,
callbacks et DTO sources peuvent être fermés après chaque downcall. Le binding
possède les observations nécessaires ensuite ; le source/context et tous les
pointeurs wire restent vivants jusqu'au retour du downcall. Pas de source stocké
dans l'exécution. Corps/certificats/observations/permis restent ceux du propriétaire
existant, sans substitution d'autorité, reset de grant ou retry caché.

writePreparation écrit les diagnostics si epoch, branche OU configuration présents ; copie
l'index natif dans le rapport sélectionné même au refus avant epoch. Une erreur
du source a un coût réel et reste un refus de la branche choisie. En continuation,
le refus du builder natif doit produire son arrêt/proposal habituel sur le même
owner, sans le reconstruire. Le refus positionne interruptionRequested ;
l'émission de la commande Stop reste un Propose explicite, suivi du reçu d'arrêt
observé. Ne pas ajouter de Propose implicite dans le transport de continuation. Absence de descripteur reste un input invalide ;
descripteur avec callback absent passe par la query et son refus contrôlé.

Les nouveaux wrappers contrôlent busy avant toute mutation de sortie. Anciennes
entrées et leurs règles restent compatibles. Les callbacks physiques sont
retirés après l'appel, avec le mécanisme existant. Un monde publié périmé est
refusé avant acquisition ; une preuve hôte d'une autre révision refuse la phase.
Le monde C est sérialisé et sa révision change via PublishWorld hors appel actif ;
ne pas annoncer un observateur de monde hôte implicite pendant acquire.

Complexités propres : adaptation source/variant O(1) temps/état, aucun tableau
de branches ni second parcours de N gardes/C recettes. Le coût O(N+K) de sélection/
décodage, le travail externe déclaré, la validation physique et ses allocations
restent débités par leurs mécanismes existants. Retenir une configuration partage
ses payloads, hors coût fixe du holder et copies de settings déjà existants.

Alternatives exclues : pré-bind avant le builder physique (dédouble sélection/
contourne son contrat), source/owner parallèle, copie de programmes par phase,
settings physiques dérivés silencieusement de la branche, remplacement du handle
en continuation, réutilisation de réservés ABI ou réinitialisation des crédits.
Le petit DTO de réponses complète un trou du wire existant ; il ne duplique pas
les vitesses/caps du SteeringInput ni le bloc complet du profil.

Sources primaires indépendantes revérifiées le 10 novembre avant code :
- [WG21 N4861 variant](https://timsong-cpp.github.io/cppwp/n4861/variant) :
  alternative typée/durée de vie ; la query reste l'alternative du contrat natif.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  propriétaires et interfaces explicites ; pas d'autorité concurrente.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants et publication atomique ; dépenses déjà faites non remboursées.
- [Oracle 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI/scopes/upcalls et exceptions contenues ; vérifier génération et appels réels.


Le raccord est implémenté dans les préparations/continuations existantes.
La comparaison des réponses est partagée avec le source de données ; le kernel
n'est pas modifié. Les réglages statiques précèdent le choix de branche,
l'acquisition est unique et le propriétaire d'exécution conserve ses crédits.
Une révision de permis plus récente est obligatoire en transition retenue.
Un refus demande l'interruption ; Propose et reçu d'arrêt restent explicites.

[Contrat](kernel.md#steering-program-phase-transport),
[preuves et limites](build.md#steering-program-phase-transport).
La façade publique Java reste à réaliser ; des downcalls FFM réels ne l'achèvent pas.


<a id="java-steering-program-owner"></a>
## Programme de steering Java possédé — T172 P35c2d1

P35c2d entier reste owner/couches/chaînes/physique ; cette unité fournit un vrai
programme Java utilisable en préférence avant de migrer ses consommateurs.
SteeringProgram vit dans motion/steering, NativeSteeringProgram possède ses
handles dans internal/transport/steering et SteeringProgramWire encode ses appels.
Aucun algorithme, évaluation de garde, FFM public ou nouvelle autorité Java.

Le builder apparie guard/recipe en données et compose les deux builders natifs
déjà disponibles (capture de forêt puis programme). when/otherwise acquièrent
immédiatement une recette partagée native ; fermer la source ne détruit pas
l'entrée capturée. Limites publiques gardes/choix/octets conversion/wire/travail,
même grant de setup pour acquisition et capture puis Create C. Snapshot Java
immuable d'axes/gardes, inspection valide après close et partage du programme
sans reconstruire ses recettes. Les sources originales restent indépendantes.

Le builder est AutoCloseable car il possède des captures natives avant build.
Succès terminal : programme indépendant puis captures libérées immédiatement.
Échec/abandon : close explicite sur le même thread ; une fermeture réentrante
refusée conserve les captures encore possédées pour fermeture après l'appel,
sans file globale de cleanup ni Cleaner sur un thread étranger. Le premier
refus de setup est conservé ; pas de retry implicite ou grant réinitialisé.
Montrer try-with-resources dans les exemples/tests.

Les données par branche viennent d'ObservationSource.acquire(Acquisition).
Acquisition est une vue limitée au callback/thread : index choisi, axes possédés
et crédit externe restant, avec consume. Ce crédit déclare le coût hôte, pas une
mesure CPU. Un dépassement ignoré par le source empoisonne le débit envoyé au C,
donc le grant natif refuse quand même. spent est envoyé aussi au refus/exception.
Le source retourne observations ou status/issue ; la recette est imposée en C++.

SteeringProgramWire reçoit le même SteeringWire borné pendant tout le downcall,
encode seulement la composition choisie et garde les buffers jusqu'au retour.
Toutes les exceptions d'upcall sont contenues. Evaluation conserve rapport natif,
branche et cause optionnelle sans pointeur emprunté. Les règles C de couple
status/issue inconnu restent autoritaires. Réutiliser le catalogue d'issues
existant dans les deux sens, pas un second catalogue.

La forêt de gardes est encodée par un helper commun extrait de guardSelection :
parcours itératif O(N), état transitoire O(D), pas d'évaluation Java ni tableau
d'observations inactives. Setup Java conserve O(C) captures/snapshots et les
expressions immuables bornées ; les VM headers/refcounts/allocateurs sont exclus
des octets wire/payload et documentés. Travail de setup adapté facturé avant
capture et transmis en restant au C ; encoding VM runtime reste hors crédits
natifs, borné par les limites wire/clés comme les codecs existants.

Alternatives : garder des handles empruntés jusqu'à build exclu ; copie de clés
reconstruisant des recettes exclue ; Cleaner/thread GC exclu pour owner-thread ;
décoder toutes les branches ou choisir en Java exclu ; façade sans calcul natif
ou méthodes physiques factices exclues. Les interfaces de profils/phases seront
raccordées ensuite dans P35c2d, sans prétendre ce contrôle déjà public.

Sources primaires indépendantes revérifiées le 10 novembre avant code :
- [Oracle 25 Linker et scopes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI et exceptions contenues dans les upcalls ; [AutoCloseable](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/AutoCloseable.html)
  précise le retrait explicite. Ces pages forment un même travail documentaire.
- [Stroustrup/Sutter I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed) :
  contrats typés et propriétaires, pas d'équivalent Java à un propriétaire emprunté.
- [Abrahams, exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  publication atomique, refus et libération des captures sans rembourser les crédits.

La réalisation suit ce découpage : un contrat public de famille, un owner/setup
natif et un codec d'acquisition. La forêt Java est une valeur immuable capturée
par référence bornée ; son encodage et sa validation native ont lieu au terminal.
La capture immédiate d'une recette est un vrai partage de handle, sans recopier
ses clés. La publication native précède la libération des captures ; le retrait
réentrant refusé conserve leur ownership pour close hors callback.

Une réservation échouée n'est pas un crédit consommé : WorkBudget conserve
used et mémorise exhaustion. La façade n'affiche donc pas artificiellement le
plafond comme travail effectué. L'overdraw du source envoie UINT64_MAX au C
pour que ce même propriétaire refuse, même si consume(false) est ignoré.
Les refus de caps structurels utilisent le même couple MEMORY_LIMIT/TERM_LIMIT
que le transport ; les erreurs de thread/usage d'owner sont des exceptions typées.
La fermeture explicite est requise ; aucun Cleaner ne tente un retrait étranger.

[Contrat et exemple](kernel.md#java-steering-program-owner),
[preuves et limites](build.md#java-steering-program-owner).
Cette unité ne remplace pas les raccords de profils ou d'autorité physique Java.


<a id="java-profile-steering-choice"></a>
## Choix complet dans les profils Java — T172 P35c2d2

SteeringChoice est l'alternative fermée de famille C++ : les interfaces existantes
SteeringRecipe et SteeringProgram en sont les deux branches Java non sealed.
Aucun wrapper propriétaire supplémentaire ; les implémentations étrangères
restent incapables de fabriquer un handle natif. NavigationSections contient
Optional<SteeringChoice>, son rapport une inspection typée Recipe/Program de
valeurs. Le bit Java STEERING_CHOICE garde son code ABI historique ; migrer les
consommateurs au nouveau champ sans un accessor qui oublierait les programmes.
Les setters recipe/program restent les noms explicites des deux alternatives.

Un helper interne unique partage/pin/encode cette alternative par ses owners
existants. La composition capture trois rôles fixes : common, profil capturé,
steering fluent. commonSteering(settings, choice) configure le vrai common C++ ;
la sous-chaîne steering(settings).program(value) configure le profil natif.
Les sections simples restent des données empruntées jusqu'au terminal, comme
le contrat existant ; les builders propriétaires capturent leurs handles.

L'inspection C retourne une capability temporaire possédée ; le rapport en copie
les valeurs puis la détruit même au refus. Pas d'adoption durable inutile, copie
de clés recréant une recette ou résolution d'origines en Java. Le lecteur de
programme utilise Info/Choice/Guard et un parcours itératif de données O(C+N+K),
O(D) pile transitoire et O(C+N+K) snapshot. La limite maximumReportBytes existante
additionne désormais les records de programme aux clés/doubles ; utiliser les
tailles ABI de chaque record inspecté comme unités explicites, hors objets VM,
stub/contrôles fixes et allocations héritées. La profondeur/les comptes sont
bornés par ce plafond avant allocation. Ajouter maximumSteeringInspectionWork
aux Limits de sections et steeringInspectionWork au rapport : un crédit par
record programme Info/Choice/Guard copié, partagé entre snapshots principal et
réparation. Ces crédits de copie Java sont distincts du grant de résolution
natif ; aucun reset de celui-ci. Mettre à jour les appels avec des caps explicites,
pas un overload injectant un défaut caché.

Le C ComposeSteering exige actuellement un DTO de composition même pour le
builder configuré sans sous-chaînes. Ne pas fabriquer capture/révisions/quotas
pour masquer cette lacune. Étendre son cas composition==null uniquement à
layers.profile avec options.configuration, sans common/composition/additions ;
réutiliser le createProfile/resolve existant et son grant input.work. Aucun
nouvel export/layout/FFM ou nouveau résolveur. Les anciens exports restent
compatibles ; les nouveaux consommateurs Java utilisent le choix entier.
Les settings communs et les sous-chaînes exigent toujours le terminal composé.

Alternatives exclues : deux Optional indépendants recette/programme ; recettes
reconstruites à partir des snapshots ; sélection/résolution Java ; inspection
récursive non bornée ; budgets fabriqués pour convertir un builder configuré
en builder composé ; laisser un terminal public accepter des programmes puis
les perdre ou les refuser uniquement faute de transport. Retirer uniquement
les codecs/branches remplacés, pas les exports ABI encore consommés en C.

Sources primaires revérifiées avant code le 10 novembre : Oracle 25 Linker,
Stroustrup/Sutter I.4/ressources et Abrahams exception safety, liens ci-dessus.
Respectivement : scopes ABI/contenu des callbacks ; alternatives typées et owners ;
publication/retrait atomiques. Leurs trois travaux ne définissent pas nos quotas,
qui sont une décision explicite ci-dessus, ni une autorité Java concurrente.


Le raccord utilise les mêmes trois owners de famille, le même résolveur natif
et les snapshots C inspectés. Le terminal configuré est maintenant lui aussi
propriétaire : premier resolve terminal, libération des captures après succès,
close explicite si abandonné ou retrait réentrant refusé. Il n'est plus réutilisable
après ce terminal. Chaque capture utilise un partage natif ; le contrôle de
transfert du mode configuré est borné à la taille structurelle d'un pointeur,
les entrées du terminal restant sous les caps explicites existants.

Les anciens paramètres de recette fixe, devenus toujours null dans les codecs
Java de sections/composition, sont retirés avec leurs appelants. Le C ABI conserve
ses exports et champs historiques encore utilisés par ses consommateurs ; le bit
Java STEERING_CHOICE représente exactement son choix entier. Pas de nouvel export,
layout, génération FFM, règle de fusion ou unité d'algorithme Java.

Le helper refuse une implémentation de programme étrangère avant d'appeler share ;
une interface publique n'est pas un pouvoir de fabriquer une capability native.
Les captures common/profil/sous-chaîne ont des handles indépendants mais partagent
leurs payloads immuables. Un close réentrant refusé conserve chaque owner encore
présent pour close hors callback, sans Cleaner ou liste globale de retraite.

Le codec n'alloue son descripteur de couches que lorsqu'un choix est présent :
adaptation O(1) sur trois rôles fixes, aucune traversée de N gardes/C recettes ni
32 octets de wire supplémentaires pour un choix absent. Les coûts de résolution,
validation et retraite native et les objets VM sont distincts. Les rapports de
programme, eux, inspectent explicitement tous les choix et gardes sous leurs caps ;
cela ne change pas l'acquisition runtime de la seule branche choisie.

Le formateur Java local 22.1.8 transforme à tort non-sealed en opérateur arithmétique.
Deux déclarations sont donc protégées par une directive étroite ; les autres lignes
restent formatées. Les littéraux ne sont pas réécrits. Un garde espaces seuls ne
prouve pas la grammaire Java : les compilations JDK 25 restent obligatoires.

[Contrat](kernel.md#java-profile-steering-choice),
[qualification et limites](build.md#java-profile-steering-choice).
Préparation/continuation programme Java et DSL global restent les travaux suivants.


<a id="steering-selected-data-source"></a>
## Données du choix de steering — T172 P35c2d3a

Contexte : SteeringObservationSource C++ reçoit déjà la recette choisie, alors
que l'ancien callback C ne transmettait que branche et crédits. Copier le
programme entier pour chaque phase Java aurait ajouté une forêt et des tables
sans nécessité. Le kernel et son sélecteur ne changent pas.

Décision : RgnSteeringDataSource (user/acquire) et RgnAcquireSteeringData donnent
au callback la vue RgnSteeringRecipeInfo de la recette réellement reçue par
l'adaptateur natif. Cinq exports Source additifs partagent les opérations de
préférence, préparation et continuation existantes. ProgramSource est une
alternative fermée absent/ancien/nouveau descripteur ; les consommateurs C
anciens conservent leur cardinalité et leurs signatures ABI 5. Aucun champ
réservé détourné, nouvel owner d'exécution ou getter réentrant.

La vue recette ne vit que pendant l'acquisition. Sorties/contexte vivent jusqu'au
retour du downcall ; SteeringProgramWire conserve la même arène/wire. Java copie
les six axes seulement si Acquisition.recipe est demandé : O(K) temps et octets
logiques pour K octets de clés choisies, copie mémorisée dans ce scope. Les caps
maximumKeyBytes/maximumWireBytes s'appliquent avant allocation ; refus mémorisé
même si le callback intercepte l'exception. Débit hôte conservé au refus, toutes
les exceptions d'upcall contenues. Les objets VM/stubs fixes ne sont pas une
mesure RSS, ni les crédits une mesure CPU. L'adaptation native est O(1), état
fixe/six axes, sans allocation de métadonnées ou scan des choix inactifs.

Alternatives exclues : TLS/current-recipe getter (état implicite et réentrance),
cache/inspection de la forêt entière (O(N+C), versions et quotas supplémentaires),
rupture ABI alors qu'un ajout suffit. Les anciens exports restent consommés et
qualifiés ; les garder ne constitue pas un moteur concurrent.

Trois travaux indépendants revérifiés le 10 novembre 2026 :
[Oracle Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour l'ABI, les scopes et le confinement des exceptions ;
[WG21 variant](https://eel.is/c++draft/variant) pour les alternatives détenues ;
[Abrahams](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html)
pour invariants/publication au refus. Ces sources soutiennent le transport,
pas une nouvelle stratégie de navigation. Les API physiques publiques Java
restent la prochaine unité de P35c2d3.


<a id="java-steering-program-phases"></a>
## Phases acquises et intent typé Java — T172 P35c2d3b

Contexte : le C++ possède SteeringRequest/SteeringProgramQuery et les opérations
physiques ; leur source C/FFM choisi est qualifié. Java doit refléter cette
composition, sans interpréter les gardes ni créer une seconde exécution.

Décision : SteeringPhase.Intent est une alternative fermée Direct/Selected/
Guarded/Acquired, détenue par Request, ProfileRequest, NextPhase et
ProfileNextPhase. Les anciens constructeurs exactement-un et leurs accesseurs
sont des adaptateurs vers ce seul stockage. Aucun quatrième paramètre nullable,
composition vide ou famille parallèle de requêtes programme. Changement des
composants des records : compatibilité source des signatures existantes,
aucune compatibilité binaire promise pour ce SDK en refonte.

Acquired fournit l'ObservationSource emprunté durant l'appel synchrone. Le
programme standalone est explicite à l'ouverture et pinné avant l'encodage ;
profil et continuation utilisent le choix configuré/retenu natif. La phase ne
conserve pas le callback d'acquisition ; chaque continuation fournit des données
fraîches, sous le grant restant. Même NativeSteeringPhase/NavigationPlan/
MovementExecution, callbacks hôte, vérifications de frontier et permis.

ResponseSettings rassemble spring/plane/rendezvous pour l'ouverture standalone
du programme. withSpring préserve les deux autres réponses. Elles sont copiées
par la préparation native et deviennent fixes pour les branches/continuations ;
les observations ne peuvent pas les remplacer. Les profils utilisent leurs
réponses résolues. Une réponse non utilisée par une ancienne ouverture directe
est explicitement refusée au lieu d'être ignorée.

SteeringProgramWire est partagé entre préférence, ouverture et continuation.
Exceptions d'acquisition contenues puis transmises au même HostCallbacks que les
exceptions physiques. Erreur retournée et exception gardent leurs mécanismes
existants ; diagnostics de préférence/branche peuvent précéder l'epoch. Une
préparation native de continuation refusée demande une interruption sans effet
implicite ; Propose produit Stop, autorité UNKNOWN tant que le reçu est en
attente, puis FREE après observation. La décision Java ne change aucun protocole.

Alternatives/limites : aucun cache de forêt ou inspection par phase, aucun
sélecteur Java ni nouvelle classe par branche, pas de renouvellement du grant.
Les anciens constructeurs restent consommés. Les scopes Java et propriétaires
ont leurs coûts fixes ; le wire ne prétend pas mesurer RSS/CPU/VM. Le DSL global
reste à composer à partir de ces contrats C++, pas à définir seulement en Java.

Trois travaux indépendants confrontés au code :
[C++ Core Guidelines I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed),
[Oracle Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Abrahams](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html).
Ils cadrent typage/ownership, scopes/ABI et invariants/publication au refus ;
aucun de ces travaux ne définit notre syntaxe robotique.


<a id="native-agent-request"></a>
## Requête native possédée — T172 P36a

Contexte : AgentPlanRequest ne possédait que body/from/goal, alors que les chaînes
Java portent déjà profile/world. U19/U25 imposent la définition du DSL en C++.
NavigationBuilder possède les providers et NavigationSession la réparation et
au plus une autorité existante ; créer une façade de runtime concurrente serait
une régression d'architecture.

Décision : usingProfile capture les deux snapshots immuables de NavigationProfile,
in retient le monde courant, planning retient un snapshot distinct pour session.
Les extrémités et le corps restent des valeurs. Capture O(1) par partage, sans
copie de géométrie/table. PMR et modèles externes gardent leurs contraintes ;
setters sérialisés, les mondes partagés ne deviennent pas thread-safe par magie.
Le remplacement du profil pinne l'ancien couple jusqu'à publication des deux
nouveaux membres, puis retire les anciens owners sans état intermédiaire visible.

builder.open sélectionne configuration et retourne le NavigationPlan existant.
builder.openSession sélectionne repair, ou une configuration principale déjà
incrémentale, et retourne NavigationSession. Pas d'auto-détection opaque d'un
owner, de registre par défaut, de nouveau grant ou d'admission à l'ouverture.
Un profil statique sans repair refuse la session. planning explicite est refusé
par le terminal statique qui ne saurait utiliser ce monde séparé ; null reste
une entrée invalide, jamais un retour aux valeurs du builder.

Un AgentScope local garde le builder d'origine, copie son état fixe et applique
les entrées détenues à cette copie avant de déléguer à build/buildSession. Les
pins temporaires sont retirés avant le dernier contrôle ; la réentrance du
builder original refuse la publication du résultat, sans remboursement/retry.
Aucun résultat ne garde une référence à ce builder temporaire. Les overloads
empruntés des providers/registries conservent leur durée de vie explicite ; les
overloads possédés existants retiennent leurs sources dans le résultat.

Alternatives exclues : nouvel objet runtime/autorité, requête durable stockant
une copie non capturée des spans du builder, union plan/session imposée aux
consommateurs, résolution Java ou table de configuration copiée par agent.
Le terminal request.open autonome n'est pas annoncé par ce lot : la capture
complète de providers/registries et la politique globale de reprise restent
P36, puis leur parité C/Java. Le profil ne devient pas une permission de
reconfigurer un MovementSource avancé qui possède déjà ses transitions.

Trois travaux primaires indépendants revérifiés avant code le 10 novembre :
[C++ Core Guidelines I.4 et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed),
[WG21 range adaptor objects](https://eel.is/c++draft/range.adaptor.object)
(détention des arguments liés, comparaison sans import d'une API récente),
[Abrahams exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html)
(publication/invariants au refus). Ces références étayent propriété/composition,
pas une stratégie de navigation ou une preuve de performance.


<a id="native-navigation-context"></a>
## Contexte natif capturé — T172 P36b

Contexte : la requête possède son profil et ses mondes, mais stocker un builder
à spans empruntés dans une chaîne durable créerait des références pendantes.
NavigationContext est donc une valeur de setup immuable partagée, sans graphe,
solveur, scheduling ou autorité. Elle se construit par NavigationBuilder.capture.

La capture copie une seule fois M choix de mouvements, D durées et V variants
Volume sous NavigationContextLimits : maximumChoices, maximumDurations,
maximumVariants et maximumBytes. Les autres sections sont des handles de
configuration/monde/provider. Les registries doivent être possédés explicitement :
search(shared static) ou search(shared incremental) conserve la sélection
exclusive historique ; repair(shared incremental) ajoute la famille de réparation
sans remplacer la famille statique. Une entrée présente mais empruntée est
refusée avant travail/allocation, pas clonée ou renommée propriétaire.

Le stockage PMR utilise le QuotaResource et SharedResourceAllocator existants :
le contrôle de shared_ptr conserve la ressource jusqu'à son dernier weak owner.
Le prototype est détruit avant les tables auxquelles ses spans se réfèrent.
Publication atomique du contexte, travail consommé conservé au refus, aucun IO.
Le remplacement de registries publie les deux pointeurs/owners avant retrait
sous garde : leurs destructeurs ne voient pas un demi-couple de familles.

NavigationContext.agent produit la même AgentPlanRequest. Les terminaux autonomes
open/openSession pinent le contexte, copient son prototype fixe dans un builder
local et délèguent aux opérations P36a. Aucun busy/fault, solveur ou grant mutable
n'est partagé entre requêtes. Aucune table/registry/géométrie n'est copiée par
agent. Les résultats conservent leurs inputs réels selon leurs contrats natifs ;
les factories doivent toujours transférer le contexte nécessaire à leurs queries.
Le contexte entier n'est pas retenu artificiellement par un résultat autonome.

Complexités : O(M+D+V) temps/payload à la capture, 1+M+D+V crédits logiques,
O(1) état/handles par requête et par adaptation d'ouverture. Le payload du contexte
inclut son allocation de contrôle et les tables ; QuotaResource/son contrôle,
registres, géométrie, configurations, modèles hôte et metadata upstream hérités
restent séparés. Ces bornes ne mesurent ni RSS ni CPU. Les snapshots/durées copiés
n'enlèvent pas les règles de concurrence : registries, hôte et PMR doivent être
stables/sérialisés selon leurs contrats. shared/const ne crée pas cette garantie.

Alternatives exclues : clonage de registry par agent, closures retenant des
références invisibles, copie permanente des mondes, nouveau runtime/autorité,
requêtes gardant un builder non capturé. Les overloads empruntés encore consommés
restent valides pour leurs usages synchrones. Capturer une source avancée ne
donne pas permission de lui imposer un catalogue de transitions ; son refus
existant reste intact. Reprise globale et parité C/Java restent dans P36.

Trois travaux primaires indépendants revérifiés avant code le 10 novembre :
[C++ Core Guidelines R.34/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r34-take-a-shared_ptrwidget-parameter-to-express-shared-ownership),
[WG21 allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create),
[Abrahams exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html).
Ils cadrent le partage, l'allocator rebind/conservé et les invariants/publication,
pas un nouveau choix de solveur ou une certification de concurrence hôte.


<a id="native-profile-following-chain"></a>
## Suivi possédé dans le profil C++ — T172 P36c1

Contexte : le profil fluent possède routing/smoothing/steering ; following et
les réglages de récupération de guide existaient dans le résolveur et les owners
physiques mais sans sous-chaîne native. L'audit distingue leur portée : le raccord
de guide s'applique à une jonction cohérente en temps/contact/hostState, sous
phases/coût/modèles/fences et préparation physique. Il ne définit pas une distance
universelle de petite déviation ou une politique globale de replanification.

Décision : following(parameters, maximumPolicyBytes) retourne la sous-chaîne
linear(key), weights(span), axes(PathSteeringAxes), guideRecovery(maximumPhases),
end. parameters.strategy est vide ; la sous-chaîne possède les clés
et poids, chaque composant variable étant déclaré une fois. Elle complète la
section following entière dans resolveProfile existant. La validation d'ordre,
capacité, axes, permissions et physique n'est ni copiée ni relâchée.

Un FollowingComposition est créé sur le PMR du setup seulement quand demandé.
Le bloc principal garde un handle de 16 octets sur les plateformes testées, pas
un jeu de clés/vecteurs vide pour chaque profil. Clés/poids utilisent le même
quota/SharedResourceAllocator et le même garde que les autres sous-chaînes.
Le remplacement d'une clé bornée est mutualisé avec routing. Les poids sont
ceux du PathFollowingBuilder : mélange entre préférence de steering et vitesse
du guide, candidats ordonnés strictement décroissants dans [0,1], pas coûts de
mouvement ou priorités d'agents. Aucune observation n'est stockée dans ce profil.

maximumFollowingWeights est ajouté à la fin des limites C++ : zéro pour les
anciens agrégats trois champs, sans effet sur leur following hérité du common.
Le compteur est ajouté aux statistiques C++. Les records/signatures C/FFM
existants restent identiques ; le bloc de composition natif plus grand impose
sa requalification de ressources, pas un changement implicite de l'ABI C.
L'adaptation finale charge la copie de la clé linéaire et emprunte axes/poids
au setup pinné seulement jusqu'au résolveur synchrone, qui possède ses nouvelles
tables et partage celles-ci avec repair. Setup O(K+W) pour K octets de clés et
W poids, mémoire bornée et état de contrôle séparé ; table native permanente,
allocations standard de transit, héritages/metadata et coûts de callbacks ne
sont pas une mesure RSS/CPU du PMR de setup.

Alternatives exclues : nouvelle policy/algorithme de suivi, callbacks d'action
opaques, spans de consommateurs conservés dans des profils durables, helper par
preset, nom recovery prétendant résoudre de grandes déviations ou un monde périmé.
guideRecovery expose exactement le cap existant : récupération non prise en
charge avec avoidance/oriented, régional/coordination ou boundary protégé selon
les contrats actuels. Refus/interruption/reçus existants restent obligatoires.
Les politiques globales et la façade fluide C/Java restent P36.

Sources primaires indépendantes revérifiées avant code :
[C++ Core Guidelines I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed),
[WG21 allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create),
[Abrahams](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html)
pour typage/propriété/allocator/publication ;
[Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) pour distinguer sélection,
steering et locomotion. Aucune formule ou implémentation n'en est importée ici.
L'URL mem.poly.allocator inaccessible n'est pas comptée comme travail consulté.

<a id="native-recovery-policy"></a>
## Politique native de reprise possédée — P36c2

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

<a id="engaged-phase-retarget"></a>
## Remplacement borné du suffixe engagé — P36c3

- D1 : ajouter rejoinDuringPhase, faux sans opt-in, à NavigationRecoverySettings.
  La section execution du profil reste propriétaire. Réutiliser l'échantillon de
  comparaison pour l'enveloppe position/vitesse, à l'instant confirmé, sans second
  sampling pour classer, seuil caché ou renouvellement du budget.
- D2 : commande retarget distincte de transition : begin contient l'ancien elapsed,
  end=0, owner/modèle/corps/endpoint complet inchangés, durée restante exactement.
  Préparer physiquement depuis l'état observé, sans sauter de phase/fence/événement.
- D3 : capacité pure O(1) MovementModel::permitsRetarget(active,elapsed,replacement),
  refusée par défaut. L'interpréteur stateless sans transfert impulsionnel, takeoff
  ou pose peut l'attester ; modèle opaque/discret/pose reste opt-in. Ajouter
  MovementPhasePolicy::permitRetarget refusé par défaut. Following partage sa
  recherche de modèles autorisés, sans franchir de jonction. Le target vérifie
  cette opération à l'application ou refuse avant effets ; le profil ne lui
  confère pas une capacité d'actuation.
- D4 : seul le reçu appliqué remplace le candidat et décale son origine locale ;
  movementIndex/deadline restent inchangés. Inconnu conserve candidat précédent,
  commande et autorité inconnue, sans resubmit ; refus conserve l'ancien mouvement
  et demande stop. Une interruption pendant le reçu vise le mouvement réellement
  appliqué ensuite. Une erreur après effets ne peut prétendre annuler les effets.
- D5 : ForceHost réutilise ses forces/contrôles existants pour cette transaction,
  sans seconde physique ni nouvelle impulsion initiale. Refuser régional/coordonné/
  local/groupe, passivité, pose, contacts ou modèles non supportés. Ajouter le kind
  aux catalogues de transport et à l'enum Java, sans changer les layouts C. L'option
  de profil reste native jusqu'au raccord fluent C/Java ; pas d'activation implicite.

Calcul dans algorithms/phase_retarget.cpp, mécanismes partagés dans detail/ et
mêmes owners. Une tentative, espace retenu O(1), scratch physique borné ; permission
indexée O(log M), hors coûts modèle/monde comptés au même grant. Pas de copie du
guide/recherche. Continuité depuis position/vitesse observées, pas promesse de
continuité en accélération/jerk que les modèles actuels ne décrivent pas tous.

Alternatives rejetées : élargir silencieusement transition ; publier avant reçu ;
inférer la capacité d'un nom ou des seuls endpoints d'un modèle opaque ; recalculer
tout le chemin ; nouveau contrôleur de reprise. Les capacités absentes gardent le
repli arrêt, sans les retirer du périmètre restant.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [ROS 2 Control, Trajectory Replacement, rolling](https://control.ros.org/master/doc/ros2_controllers/joint_trajectory_controller/doc/trajectory.html#trajectory-replacement) :
   ancrage temporel et préfixe exécuté. Documentation de développement, sans
   garantie sur les contacts/corps RGN ; aucune dépendance ROS ajoutée.
2. [Berscheid et Kröger, RSS 2021](https://arxiv.org/pdf/2105.04830) : génération
   depuis l'état courant sous contraintes. Son modèle accélération/jerk n'est pas
   importé ; aucune optimalité ou régularité d'ordre trois revendiquée.
3. [Fox, Burgard et Thrun, 1997](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) :
   atteignabilité, préférence et repli physique restent distincts. Le modèle
   synchro-drive ne valide pas les mouvements génériques RGN.
4. [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   invariants de publication/refus ; validation et effets inconnus ne sont pas
   un rollback de l'autorité.

<a id="explicit-navigation-restart"></a>
## Redémarrage depuis un arrêt confirmé — P36c4

U19/U25 imposent les chaînes natives C++ avant leur transport Java. La reprise
réparable existante peut renvoyer requiresRestart : LPA* ne déplace pas son départ,
et un remesh sans mapping ne conserve pas les identités de l'ancien graphe.
Le raccord ajoute une entrée à la requête native possédée, sans retenir un profil
principal dormant dans chaque session ni créer un troisième planner.

### Décision enregistrée avant implémentation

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

[Contrat natif](kernel.md#explicit-navigation-restart) et
[qualification ciblée](build.md#explicit-navigation-restart). La façade C/Java de
cette nouvelle entrée reste à raccorder ; la composition est définie en C++.

<a id="native-context-transport"></a>
## Transport des contextes et requêtes natifs — P36d1

U19/U25 gardent le DSL au C++. La façade ne peut partager le setup natif si
chaque ouverture reconstruit ses géométries. Le raccord utilise NavigationContext
et AgentPlanRequest déjà qualifiés, avec les RgnPlan, grants et autorités du
transport existant. La façade fluide JVM reste une tranche suivante à qualifier.

### Décision enregistrée avant code

L'audit confirme un sampler Ground et des géométries déjà partageables dans le
kernel. Les entrées historiques créent encore mesh/SVO et registries par tentative.
RgnPlan possède les grants, rapports et autorités utilisés par C/Java ; les réutiliser.
Le transport de profils appelle déjà agent(...), sans contexte autonome capturé.

- D1 : exposer un owner C du NavigationContext existant, créé depuis géométrie
  Ground ou Volume et registries natives partagées. Un type d'entrée Ground
  géométrique ne contiendra pas de réglages de navigation ni d'endpoints fantômes.
  Réutiliser les builders de géométrie actuels et leurs quotas ; capture native
  sous ses limites publiques, conversion sous inputBytes et grant de setup.
  Le sampler Ground reste emprunté jusqu'à destruction du contexte et de ses
  dépendants. Le classify Volume n'est emprunté que pendant le build synchrone.
- D2 : exposer un owner C de AgentPlanRequest créé par context.agent(body).
  usingProfile copie le vrai snapshot natif ; in/planning créent les adaptateurs
  hôte possédés ; from/goal copient les valeurs. Aucune logique de routing,
  physique ou sélection de profil n'est réécrite. Les terminaux appellent open /
  openSession natifs et publient les RgnPlan existants, sans deuxième autorité. Les
  erreurs de création incrémentale conservent leur statut natif (notamment clé
  inconnue), avec une traduction commune aux anciens et nouveaux terminaux.
- D3 : conserver un pin technique de setup dans les plans. Le contexte refuse
  destruction tant qu'une requête le retient ; la requête refuse destruction
  et mutation pendant la vie d'un plan dépendant. Cela protège les callbacks
  empruntés et autorise une future façade FFM avec arenas confinées explicites.
  Les ouvertures répétées restent permises, chaque grant/solveur distinct.
  Même confinement owner-thread et garde CallGuard non réentrante que le binding.
  Ne pas prétendre que cette restriction de transport est imposée au C++ natif.
- D4 : monde courant et snapshot sont deux entrées explicites à révision/gravité/
  validation propres. Le sampler ne sert pas de validateur physique implicite.
  Les profils orientés exigent leurs callbacks supplémentaires : ce premier
  raccord les refuse explicitement, sans les rétrograder vers un profil linéaire.
  Following/recovery/afterStop et orientation seront exposés ensuite avec leurs
  contrats natifs, sans déclarer la parité terminée par ces nouveaux handles.
- D5 : ajouter uniquement des records/signatures C ; aucun layout existant modifié.
  Les générateurs FFM incluront ces signatures lors du raccord JVM. La première
  qualification C exerce les vrais owners natifs ; elle ne prouve pas la façade
  Java tant que son chaînage/arenas n'est pas implémenté et testé.

Coûts : O(T) conversion Ground, O(V) variantes Volume, sous quotas explicites,
plus builders de géométrie et capture native O(M+D+V). Les contextes de ce
transport reçoivent les mouvements via profils, donc M=D=0 à la capture. O(1)
contrôles et références supplémentaires par requête/plan ; pas de copie de
mesh/SVO/registry/profil par ouverture. Solveurs, callbacks, allocations de
contrôle/allocateur et payload géométrique gardent leurs comptes distincts.
Aucune revendication CPU/RSS sans comparaison mesurée.

Alternatives écartées : contextes temporaires reconstruits à chaque ouverture ;
propriétaires de monde concurrents ; requête Java seule gardant des wrappers de
profils fermables avant le terminal ; libérer des stubs encore appelables ;
compteur global de handles ou GC comme protocole de sécurité ; nouvelles copies
SDK/graphes pour rendre le test simple. La fermeture différée automatique pourra
être comparée plus tard, avec leases bornés prouvés, sans affaiblir ces durées.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [C++ Core Guidelines R.34 et règles de ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner) :
   ownership partagé explicite et durée des pointeurs empruntés. Ne choisit pas
   les quotas ni les capacités de navigation RGN.
2. [Oracle, Arena, JDK 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
   confinement et invalidation des segments à la fermeture ; un owner C++ ne
   prolonge pas automatiquement l'arena des upcalls. Pas d'arena globale implicite.
3. [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   publication atomique d'owners et invariants après refus/échec. Aucune promesse
   de rollback physique ni de thread safety de callbacks externes.

Avant tests : cinq catégories C context-values, context-ownership,
context-journeys, context-resources, context-epochs. Ground/Volume, snapshot de
profil après fermeture, deux plans partageant le setup, mutation/fermeture et
réentrance/thread, véritables préparations/exécution, budgets exacts/insuffisants,
versions/callbacks refusés. Régressions C Ground/Volume et sessions directement
concernées ; la façade JVM conserve ses propres catégories ultérieures.

Les contrôles fixes de géométrie sont reportés séparément de leur payload
retenu : un SVO uniforme a légitimement zéro table dynamique, sans être un monde
à coût mémoire nul. Les deux instantanés du profil et les adaptateurs de monde
sont partagés/copieurs de valeurs pour les rapports ; le choix de planification
et sa validation restent ceux de AgentPlanRequest.
[Contrat, commandes et preuves ciblées](build.md#native-context-transport).

<a id="java-native-context-chain"></a>
## Façade Java des contextes et requêtes C++ — P36d2

Le transport du contexte possède déjà les vrais owners du kernel. U19/U25 demandent
leur exposition fluide en Java, avec les mêmes snapshots, quotas, erreurs et
mondes courant/planning. La façade doit protéger les callbacks empruntés sans
copier la navigation, ni transformer une arena en propriétaire natif implicite.

### Décision enregistrée avant code

L'audit trouve NativePlan/NativeNavigationSession, ProfileAccess et les adaptateurs
GroundHostWire/VolumeHostWire déjà utilisés. Les réutiliser. Le seul allocator
borné actuel (SteeringWire) mélange aussi les clés/arbres de steering ; la nouvelle
conversion n'en dépendra pas pour un simple comptage de payload.

- D1 : contrats publics sous navigation.context : NavigationContext, requête
  AgentPlanRequest fluide et leurs valeurs de setup/monde/quota/rapport. Types de
  géométrie, profil, états et validateurs existants réutilisés ; implémentations
  sous internal.runtime.context et conversion sous internal.transport.context.
  Les records C sont générés depuis les signatures existantes, jamais recopiés.
- D2 : chaque setter appelle son owner C. usingProfile emprunte ProfileAccess,
  transmet le snapshot puis libère l'emprunt ; aucun wrapper de profil fermé
  retenu. in/planning préparent chacun une arena de stub remplaçante, publient
  seulement après succès C et ferment l'ancienne ; refus ferme la remplaçante.
  Deux emplacements au maximum, sans liste de stubs historiques ni GC comme protocole.
- D3 : un plan retient explicitement la requête Java ; celle-ci retient le
  contexte. La racine du plan est retirée seulement après destruction C réussie.
  Réutiliser NativePlan/NativeNavigationSession avec cette racine et le sink de
  callbacks existant. Une reachabilityFence de la racine termine les scopes
  d’appel pour empêcher son retrait anticipé par le JIT. Le sink de requête a au plus un parent (sampler du contexte)
  pour remonter les exceptions et effacer les deux niveaux avant chaque appel.
  Le confinement et CallGuard C restent la barrière finale de réentrance ; une
  fermeture refusée garde toutes les arenas valides. Aucun second contrôleur.
- D4 : payload de conversion compté par un petit SegmentAllocator local à la
  famille, partagé par ses encodeurs contexte/requête. maximumWireBytes est public,
  distinct des quotas C natifs. Les octets logiques des records/arrays sont comptés,
  pas le padding/metadata VM ou la mémoire machine des stubs JDK. Le nombre de
  stubs retenus est structurellement borné ; les contrôles fixes de NativePlan/
  NativeNavigationSession gardent leur compte existant séparé. Zéro reste zéro.
- D5 : génération jextract locale épinglée, whitelist des nouvelles signatures,
  probe C/Java étendue aux tailles/alignements/offsets des nouveaux records. Pas
  de changement des layouts existants ni du numéro ABI pour ces seules additions.
  Les contextes orientés/mixtes et afterStop demeurent des écarts explicitement
  ouverts ; les nouveaux terminaux n'inventent aucune capacité manquante.

Temps/mémoire : O(T) encodage triangles ou O(V) variantes une fois au setup,
aucune copie de géométrie/profil par ouverture. Setters et racines O(1), au plus
ancien+nouveau stub lors d'un remplacement ; coûts d'upcall/JDK/host exclus et
aucune affirmation RSS/CPU. Les ouvertures exécutent les solveurs natifs sous
leurs grants explicites ; le payload Java ne relève pas le budget de recherche.

Alternatives écartées : mini-planner Java, conserver un wrapper de profil au lieu
du snapshot, arena globale, GC pour autoriser les callbacks, accumulation de
stubs à chaque setter, nouveau NativePlan/session, réutiliser les clés de steering
pour limiter des octets de géométrie. Les racines et scopes remplacent un nouveau
framework de leases, sans changer le protocole C de fermeture sous dépendance.

Sources primaires consultées le 10 novembre 2026 (trois travaux indépendants) :

1. [Oracle/OpenJDK, Arena JDK25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
   et [Linker JDK25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
   confinement, invalidation à close et durée des stubs upcall. La
   [Reference.reachabilityFence JDK25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/ref/Reference.html#reachabilityFence(java.lang.Object))
   fonde la conservation explicite de la racine pendant l'appel. Ces deux pages
   constituent une seule source ; elles ne bornent pas les allocations de RGN.
2. [C++ Core Guidelines R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner) :
   ownership effectivement partagé et distinction de pointeur emprunté ; un
   propriétaire C++ ne conserve pas automatiquement une arena Java.
3. [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
   invariants conservés après refus et publication d'une acquisition remplaçante.
   Aucun rollback d'effet physique n'est déduit de ce principe.

Cinq catégories JVM avant tests : values, ownership, journeys, resources, epochs.
Les deux domaines et deux terminaux sont exercés ; ancienne et nouvelle API
NativePlan/session en régression directe, layout/ABI et cinq contrats C du contexte.
Pas de campagne globale Studio/Paper, ni nouveau paquet/copieur de SDK.

La qualification directe retrouve deux fixtures antérieures incompatibles avec
le contrat existant du builder consommé au premier terminal : GroundSessionContract
réutilisait un builder après refus de budget ; VolumeContract le mutait après
resolve. NativeProfileBuilder est resté inchangé. Les fixtures créent désormais
un nouveau builder explicite, conservent WORK_LIMIT et les refus physiques,
et vérifient aussi le refus de réutilisation du builder consommé.
[Contrat, exemple et preuves ciblées](build.md#java-native-context-chain).


<a id="profile-following-recovery-bindings"></a>
## Suivi et reprise des profils C/Java — P36e1

U19/U25 demandent des chaînes définies par le C++, puis des bindings complets.
Le problème était un raccord manquant de Following/Execution dans le transport,
pas un algorithme absent à réimplémenter en Java. Les owners et le résolveur
C++ existants demeurent l'unique autorité ; les façades par famille acquièrent
les valeurs de setup et les encodeurs convertissent seulement les données.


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


La réalisation conserve les deux anciens overloads Java de réglages communs ;
les overloads ProfileFollowing.Parameters et NavigationSections.Execution sont
les sous-chaînes du profil, comme leurs homologues C++. StagingLimits à trois
arguments conserve la sémantique zéro nouveau poids ; son quatrième argument
est explicite pour le nouveau choix. Les Java Lists sont copiées après le cap
public, les chaînes restent immuables, puis le builder natif possède ses clés,
poids et axes sous PMR. Aucun état d'agent ni callback n'entre dans le profil.

Les axes orientés gardent leurs restrictions natives : sans stratégie linéaire,
lookAheadDistance et maximumLookAheadPhases valent zéro, aucun pont de reprise ;
les combinaisons incompatibles sont refusées. Le contexte C/Java sans callbacks
orientés refuse toujours ce profil. Ces refus sont testés, pas remplacés par des
promesses de capacité. Le test Java d'actionneur refuse RETARGET ; le kernel
conserve UNSUPPORTED comme problème d'origine et réalise l'arrêt demandé.

`stopObserved` est un diagnostic transmis depuis le reçu natif, pas un jeton
Java permettant de fabriquer une preuve pour afterStop. Les nouveaux blocs
couvrent profil et requêtes autorisées ; l'entrée commune historique n'expose
pas encore la politique de reprise complète. Ne pas attribuer une provenance
commune à un choix de profil. afterStop, cette entrée commune, le contexte
mixte/orienté et le reste du grand DSL gardent leurs écarts propres.
[Qualification ciblée](build.md#profile-following-recovery-bindings).


<a id="owned-stop-restart-binding"></a>
## Preuve d'arrêt possédée et requête C/Java — P36e2

U19/U25 demandent la même composition native dans les bindings. Le kernel
possédait déjà NavigationStop/AgentPlanRequest.afterStop ; un rapport de reprise
ou l'ancien reanchorFromStop ne représentait pas une nouvelle requête possédée.
Le raccord expose ce contrat, sans restaurer d'autorité ni replanifier implicitement.


Preuve C opaque, immuable et confinée au thread, contenant NavigationStop par
valeur et aucune racine vers ancien plan/session/monde/callback. La capture part
du véritable owner d'exécution C++ (session ou exécution statique), renvoie ABSENT
avant un arrêt prouvé et publie une info par valeur (observation, ancienne identité,
bytes du owner). MaximumBytes borne sizeof(owner) avant allocation ; contrôles
allocateur/VM restent exclus. Java possède le handle et une info copiée, ferme
explicitement ; l'ancienne façade d'exécution ne doit pas être retenue par la preuve.
Un booléen ou une implémentation Java étrangère ne crée pas une preuve native.

Le setter afterStop emprunte cette preuve puis copie sa valeur dans le véritable
AgentPlanRequest. L'absence explicite transmet nullopt : le kernel conserve son
problème et refuse l'ouverture, jamais un redémarrage ordinaire silencieux.
La preuve peut être fermée dès ce setter. Données mal formées/owner invalide,
réentrance, mauvais thread ou ressources insuffisantes refusent avant publication.
La validité physique/canonique et les révisions restent vérifiées à l'ouverture
et à l'admission, comme en C++. Aucune exécution ni grant nouveau dans le setter.

Connector : référence explicite à un modèle déjà résolu dans un profil hôte,
choisi par clé et durée. Partager le modèle sélectionné dans NavigationStopConnector,
puis ne retenir ni handle de profil ni catalogue/ancien plan. Cela réutilise les
modèles et leur préparateur commun, sans factory spécifique cubic/dash/jump ni
copie d'algorithme Java. Le contrat accepte les modèles que le profil peut
réellement contenir ; l'ajout futur d'autres modèles au catalogue ne requiert
pas une nouvelle famille d'endpoints afterStop. Les modèles opaques non encore
exposables dans les profils C/Java demeurent un écart global, pas une capacité
inventée par ce setter. Les IDs d'état hôte gardent leur durée de vie externe.

Lookup sérialisé sous maximumWork/maximumKeyBytes explicites, avec rapport de
setup travail/status et wire côté Java. Pour M modèles et K octets de clé :
O(M + M*K) pire cas chargé, O(1) temporaire et un partage modèle retenu ; chaque
comparaison de longueur coûte un crédit et les comparaisons de contenu chargent
K crédits avant lecture. Une unité finale charge la publication de la copie.
Pas d'index permanent supplémentaire pour ce setup froid. Unknown key =>
UNSUPPORTED, aucun scan au-delà du grant, aucun retry/renouvellement automatique.
MaximumWireBytes de la requête borne records et clé encodée ; le profil/proof
sont empruntés via leurs gardes existantes et ne restent pas racines JVM après appel.

Alternatives : DTO de preuve réinscriptible rejeté (permet de fabriquer les faits),
ancien plan retenu rejeté (rétention/autorité inutiles), modèle cubic dédié rejeté
(rétrécit le contrat et double ses factories), owner public de modèle supplémentaire
non retenu ici (le profil possède déjà cette ressource), index par agent rejeté
(coût retenu pour un lookup de setup). Trois fonctions C additives : capture,
destruction, afterStop ; nouveaux records seulement, layouts ABI 6 existants
inchangés. FFM et probes sont régénérés/vérifiés sur chaque OS.

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [ROS 2 Actions](https://design.ros2.org/articles/actions.html) distingue demande,
  exécution/canceling et états terminaux. Appuie la séparation requête/résultat ;
  n'est pas une preuve de freinage physique. Notre preuve dépend exclusivement
  des reçus et invariants du kernel, pas d'un état ROS ou d'un booléen Java.
- [C++ Core Guidelines R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner)
  rend le partage de propriété explicite. Appuie la copie de faits et le partage
  du modèle déjà résolu, pas le maintien d'une exécution ou d'un catalogue entier.
  Ne garantit ni source fraîche ni respect des contraintes de mouvement.
- [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  définit durée de vie et confinement des segments. Appuie arènes temporaires,
  copie de métadonnées et fermeture explicite des handles ; une portée JVM ne
  certifie pas un reçu ni la propriété physique d'un corps.

Cinq catégories définies avant tests dans tools/test/DEVELOPMENT.md. Les refus
et limites sont aussi des preuves ; aucune déclaration de DSL/produit complet
ne découle d'une façade ajoutée.


La réalisation expose NavigationStop via MovementExecution.stopped(limits), y
compris la façade d'exécution de session. Info est une copie immutable inspectable
après fermeture ; le handle demeure confiné. afterStop emprunte la preuve et le
profil du connector à travers leurs gardes puis ne garde que les valeurs natives.
Une preuve Java étrangère/fermée est refusée, son Info ne la remplace pas.
La portée d'un callback n'est jamais transférée depuis l'ancien plan.

Le préflight Java borne les caractères avant de mesurer l'UTF-8, puis distingue
format invalide et quota de clé/wire insuffisant. Il conserve le diagnostic C
MEMORY_LIMIT pour un dépassement, sans changer les codecs des autres services.
Le dernier SetupReport décrit un appel C ; un refus de préflight ne remplace pas
ce résultat précédent. READY signifie setup copié, pas validation/admission.
La publication de la preuve ne commence qu'après construction de son Optional
Java ; une erreur avant publication retire son handle C.

Le connector utilise un modèle sélectionné dans un profil explicite, avec sa
propre durée, pas un span de durées emprunté à son catalogue. Le profil peut
fermer après le setter ; les modèles hôtes externes non exposés dans les profils
C/Java restent à raccorder, comme les contextes mixtes/orientés et l'entrée
commune complète de reprise. Cette preuve ne résout pas ces écarts.
[Qualification et limites](build.md#owned-stop-restart-binding).


<a id="common-profile-assembly"></a>
## Assemblage unique et valeurs communes typées — T172 P36e3

Le 10 novembre 2026, U04/U07/U19/U25 conduisent à exposer la configuration
commune complète déjà possédée par le C++. Les anciens champs d'entrée ne
transportaient pas la reprise commune ; commonSteering ne couvrait qu'un cas.
Le DSL, ses propriétaires et la résolution restent natifs. Java représente
les données et les appels, sans priorité, solveur ou autorité copiés.

**Décision.** Une entrée C rgnNavigationProfileAssemble reçoit un agrégat de
setup : entrées/catalogue/sélection, options/politique, composition, valeurs
communes typées, additions de composition et trois rôles de choix steering.
Les trois anciens Compose/ComposeSections/ComposeSteering et le DTO spécialisé
RgnNavigationSteeringLayers sont retirés avec leurs consommateurs. ABI **7**
explicite ; aucune compatibilité ABI 6 implicite. Les fabriques Create/Resolve
C encore consommées restent ; les cinq Create sans appelant Java quittent la
whitelist FFM. Aucun SDK ancien n'est publié comme nouveau produit.

Java common(NavigationSections, ConfigurationLimits) remplace entièrement la
sélection commune précédente dans l'owner de composition existant. Il acquiert
le partage natif du choix avant publication puis retire l'ancien choix ; les
valeurs sont immuables. La fermeture de la source n'invalide pas le partage.
Cette entrée est disponible en mode composé, comme l'ancien commonSteering.
Les blocs typés présents remplacent leurs données legacy du même bloc commun,
indépendamment de l'ordre des setters. Les blocs absents conservent ces entrées.
Le décodeur legacy ne lit donc pas les morceaux effectivement remplacés.

L'adaptation C++ construit UNE NavigationSettings commune, puis appelle le vrai
NavigationConfigurationBuilder.common et sa capture/résolution. Ce n'est pas
une quatrième couche : les véritables couches common/profile/request gardent
leurs validations, origines et permissions, même lorsqu'une valeur est masquée
par une couche ultérieure. L'ancien Following regroupait steering et following ;
le décodeur peut désormais ignorer l'un sans ignorer l'autre.

strategy et incremental communs sont exclusifs. incremental décrit la famille
et les ressources communes, sans créer de réparation. Routing.repair possède
toujours famille/révision/ressources de sa vue ; une vue statique nécessite une
stratégie statique compatible explicitement sélectionnée. Le moteur ne fabrique
ni algorithme manquant, ni capacité physique, ni callback depuis le profil.

**Ressources.** Assembly et ProfileComposition.Settings rendent explicites les
caps globaux maximumFollowingCandidates/maximumFollowingBytes. Chaque rôle garde
ses bornes de conversion et son cap de publication. Le résolveur natif valide
toutes les couches sous le cap global ; la publication utilise le minimum du cap
global et du cap du bloc choisi. Zéro reste littéral. Les quotas capture, staging,
wire et mémoire de politique sont distincts, sans maximum inféré ni nouveau grant.
K caractères, W poids et P passes : adaptation/capture O(K+W+P), DTO de rôles fixes
O(1), payloads possédés bornés. VM/allocations standard, modèles et hôte restent
hors compteurs PMR. Aucun gain CPU/RSS n'est revendiqué.

**Alternatives et limites.** Un endpoint par champ multiplie les variantes ; un
résolveur Java ou un nouveau owner duplique le kernel ; élargir un layout sans
version casse silencieusement l'ABI ; conserver les wrappers sans appelant ajoute
du code mort. Les contextes mixtes/orientés et les modèles hôtes non exposés
restent des écarts du grand DSL. Ce lot ne les déclare pas disponibles.

Sources primaires indépendantes, consultées le 10 novembre 2026 :
- [ROS 2 Parameter API design](https://design.ros2.org/articles/ros_parameters.html) :
  groupes atomiques, validation et propriété ; conception, pas preuve de notre code.
- [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants, acquisition/publication et absence de fuite ; aucun rollback fictif
  d'un effet physique déjà publié.
- [C++ Core Guidelines R.1/R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii) :
  RAII et partage explicite ; ni physique ni quotas ne sont prouvés par un owner.
- [Libabigail overview](https://sourceware.org/libabigail/manual/libabigail-overview.html) :
  symboles/layouts font partie de l'ABI ; ELF seulement, d'où probes PE séparées.

**Génération possédée.** Le task FFM remplace seulement son répertoire par OS,
après vérification canonique des parents et de chaque répertoire avant descente,
y compris les jonctions Windows. Le parcours ne suit pas les liens et supprime
en post-ordre. F entrées, profondeur D : O(F) visites, O(D) état, sans tri/liste
globale ; coûts filesystem/hôte exclus. Les erreurs restent fatales et aucune
source retirée ne doit survivre à une génération réussie. Cela ne protège pas
d'une mutation concurrente hostile du filesystem. Les API de parcours/erreurs
sont décrites par [Files.walkFileTree, JDK 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/Files.html).
Aucun autre build/cache, aucune écriture runtime ni nouvelle copie SDK.

La première qualification Windows échoue dans libclang avec TEMP/TMP du sandbox ;
le même outil/header/arguments réussit avec le scratch possédé. java.io.tmpdir
ne règle pas les bibliothèques natives. Le task donne donc aussi TEMP/TMP à son
enfant jextract Windows, sans modifier l'environnement global. Cette observation
locale ne prouve pas que tous les incidents libclang ont cette cause.
[Clang, temporaires](https://clang.llvm.org/docs/CommandGuide/clang.html),
[Microsoft GetTempPathW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-gettemppathw)
et [Gradle Exec.environment](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.Exec.html)
étayent la séparation des environnements et le mécanisme choisi.

[Qualification et limites](build.md#common-profile-assembly).


<a id="oriented-native-context"></a>
## Contexte orienté natif avant transport — T172 P36f1a

L'audit du 10 novembre 2026 distingue deux écarts de T172/U19/U20/U25.
NavigationBuilder.ground et volume sont exclusifs ; le setter retire l'autre
provider. Une source avancée refuse un profil avec sélection de mouvements
résolue. Le mixed du binding construit les enfants et JoinedMovementSource,
puis ouvre avec une configuration sans sélection de mouvements. Ce n'est pas
la composition mixte générique du grand DSL natif. Retirer le refus ou recopier
cette orchestration en Java contournerait le contrat manquant de permissions,
modèles résolus et préparation par corps/requête. Ce point reste ouvert.

En revanche, MovementWorld.samplePose, SteeringFollowingWorld et la propriété
capturée existent en C++. La décision est de qualifier leur composition avant
le raccord des callbacks C/Java. Aucun nouveau framework, algorithme, owner ou
flag Java n'est requis pour cela. Les sources avancées sans catalogue gardent
leur contrat ; ces témoins ne prouvent pas le cas catalogue/source composé.

Le fixture physique OrbitHost/ArcSource passe maintenant par capture puis
context.agent(...).usingProfile(...).in(...).from(...).goal(...). Le contexte et
le builder locaux sont retirés avant open/openSession ; la requête locale est
retirée avant advance/admission/exécution. Les registries sont possédés et les
mêmes crédits continuent jusqu'au terminal. La physique, le suivi, les validations
de corps tournant et l'autorité sont ceux des propriétaires existants.
Les cas couvrent corps avec/sans appui, statique/D* Lite, capacité du monde live,
quota nul, reanchor, révision du guide et frame périmée après engagement.
ArcSource est un graphe de test avancé : cela ne qualifie pas les providers
générés Recast/SVO, le mixed ou leur transport orienté.

Alternatives rejetées : une option C/Java sans preuve du contrat C++, une copie
locale du calcul orienté, ou un garde source/catalogue supprimé pour faire passer
une démo. Prochaine étape : porter les services de monde déjà prouvés dans les
owners de requête existants, avec planning/current distincts et callbacks vivants.
La préparation mixte native demande toujours un contrat explicite de modèles
sélectionnés et de sources préparées pour la requête, pas un modèle arbitraire
qui évite le profil. Aucun choix de factory public n'est encore imposé par cet audit.

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) : composition
  setup/query, propriété et validité spécifique à l'hôte ; pas un contrat de thread RGN.
- [MoveIt PlanningScene](https://moveit.picknik.ai/main/api/html/classplanning__scene_1_1PlanningScene.html) :
  séparation modèle partagé, géométrie et état du monde de planning ; ne justifie
  pas une copie implicite du live dans un snapshot.
- [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) : query
  séparée du navmesh, recherche par tranches et limites ; aucune preuve sur nos poses.
- [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  durée de vie/thread des callbacks du futur raccord. Un owner C++ vivant ne
  suffit pas à conserver un stub FFM dont l'arène est fermée.

[Preuves et limites](build.md#oriented-native-context).


<a id="oriented-context-world-transport"></a>
## Services orientés du monde de requête C — T172 P36f1b

Après la [qualification native](#oriented-native-context), le transport réutilise
AgentData, AgentPlanRequest et HostWorld. RgnAgentWorldBindings contient l'entrée
de monde existante et, exclusivement, un binding complet de suivi/pose live ou
un sampler de pose de snapshot. rgnAgentRequestBindWorld reçoit le rôle fermé
current/planning. Les entrées In/Planning vivantes partagent ce décodeur avec
services absents. Aucun algorithme, owner de navigation ou callback de profil ajouté.

Tous les champs sont validés avant publication. Le prochain HostWorld et ses
copies de descripteurs sont configurés, puis publiés dans la requête native et
son adapter ; l'ancien reste détenu jusqu'à la fin de cette publication. Échec
préserve l'ancien monde. Les callbacks/user sont empruntés jusqu'à la fin des
dépendants. Le garde de requête existant refuse mutation/fermeture sous dépendants
et réentrance. Adapter trois descripteurs fixes coûte O(1) temps/état ; pendant
remplacement, ancien et nouveau coexistent pour ce rôle. L'autre rôle garde son
monde. Allocations standard/contrôles, PMR et travail hôte sont distincts ; aucun
appel de sampler, observation ou actuation n'a lieu dans le setter.

usingProfile copie le snapshot et son frame metadata, sans callback ; le handle
source peut être fermé. L'ancien refus systématique du profil orienté disparaît.
Les ouvertures vérifient désormais les besoins après tous les setters : live
sans suivi/pose = unsupported ; frame différent = stale ; session sans sampler
planning = unsupported. Ces refus précèdent les callbacks de source/physique.
Le frame revient à zéro quand un profil ordinaire remplace le profil orienté.
Des services supplémentaires ne sélectionnent pas de comportement absent du profil.
Le snapshot garde son contrat de révision de monde/modèle ; on ne lui invente
pas une frame d'observation live. Un prédicat HostWorld vérifie sa capacité de
pose sans exécuter le callback.

ABI 7 additif : DTO/symbole nouveaux, aucun layout existant élargi. Les anciennes
entrées C restent consommées ; pas de prétendue compatibilité avec une ancienne
bibliothèque version 7 sans le nouveau symbole. Le nouveau binding FFM et la
façade Java orientée demeurent une étape ouverte, avec leurs probes propres.

Alternatives écartées : un endpoint par champ, extension silencieuse d'un ancien
layout, worlds globaux, fusion planning/live, callback porté par le profil ou
calcul orienté Java. L'owner courant donne déjà publication, durée de vie et
séparation des effets ; un second protocole les dupliquerait.

Sources primaires indépendantes consultées le 10 novembre 2026 :
[OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) pour composition,
propriété et validation hôte ; [MoveIt PlanningScene](https://moveit.picknik.ai/main/api/html/classplanning__scene_1_1PlanningScene.html)
pour modèle partagé et état de scène distinct ; [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html)
pour données partagées et queries bornées. Elles motivent les frontières, sans
prouver nos callbacks ni nos quotas. [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
rappelle pourquoi le prochain raccord Java doit retenir les arènes de chaque
rôle, même si les owners C++ restent vivants.

[Qualification C et régressions Java existantes](build.md#oriented-context-world-transport).


<a id="java-oriented-context-worlds"></a>
## Façade Java des mondes orientés — T172 P36f1c

U19/U25 gardent le DSL et les services en C++. Après le contrat natif puis son
binding C, World expose deux options exclusives : OrientedFollowing.Binding
pour suivi/pose live et OrientedFollowing.PoseSampler pour le snapshot. Le
constructeur à trois champs conserve l'absence structurelle de ces services.
Le profil, ses choix et les callbacks de monde restent des propriétaires distincts.

NativeAgentPlanRequest.world appelle rgnAgentRequestBindWorld pour les deux rôles,
y compris sans service orienté. Payload, HostCallbacks et les deux arènes
current/planning existantes sont réutilisés. Les stubs sont préparés dans staged ;
refus retire seulement staged et conserve l'ancien monde. Succès publie l'arène
puis retire l'ancienne du rôle. Un dépendant ou une réentrée empêche la mutation
sans libérer les callbacks. Aucun historique, nouveau resolver ou calcul de pose Java.

Le writer partagé de Binding accepte SegmentAllocator au lieu d'exiger Arena.
Son descripteur passe ainsi par le Payload agrégé ; ses buffers de callbacks
restent sous son propre plafond. Le sampler de snapshot utilise le même protocole.
Le setup comporte un nombre fixe de rôles/descripteurs : O(1) adaptation et état,
ancien/nouveau simultanés pour le rôle remplacé, l'autre monde conservé. Contrôles
fixes JDK/native, VM, PMR et travail hôte sont distincts. Ce ne sont pas des chiffres
RSS et aucun gain CPU n'est annoncé.

La whitelist contient le nouveau DTO/symbole et les constantes de rôle. In/Planning
quittent FFM après migration de leurs appelants Java ; leurs exports C vivants
restent dans le même décodeur. ABI 7 additif, probe du nouveau layout et régénération
sur deux OS. Le numéro 7 seul ne prouve pas la présence du nouveau symbole dans
une bibliothèque ancienne. Aucun ancien package n'est présenté comme produit nouveau.

Les contrôles de capacité/frame restent natifs et différés à l'ouverture, après
composition des setters. La source du profil peut être fermée. Un profil ordinaire
qui remplace l'orienté retire ses besoins ; un service supplémentaire de monde
n'ajoute pas une capacité physique au profil. Planning et live ne sont pas fusionnés.

Alternatives rejetées : callbacks dans le profil ou un world global, copie de
physique/suivi Java, endpoint par champ, arènes retirées à la fermeture d'un handle
encore utilisé, ou allocation dans Arena qui contournerait le Payload agrégé.
Les fixtures réutilisent le host/integrateur orienté existant ; les helpers sont
partagés sans recopier leurs calculs.

Sources primaires indépendantes, consultées le 10 novembre 2026 :
- [OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) : setup partagé,
  query et validité propre à l'hôte ; ne prescrit pas notre confinement de thread.
- [MoveIt PlanningScene](https://moveit.picknik.ai/main/api/html/classplanning__scene_1_1PlanningScene.html) :
  modèle partagé et état de scène distinct, sans actualisation automatique du snapshot.
- JDK 25 [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  et [Linker.upcallStub](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html#upcallStub(java.lang.invoke.MethodHandle,java.lang.foreign.FunctionDescriptor,java.lang.foreign.Arena,java.lang.foreign.Linker.Option...)) :
  durée de vie du stub sous son arène et confinement ; les upcalls réutilisés
  interceptent les exceptions et les rendent en statuts/causes, sans exception
  échappée vers C. Ces deux pages sont un même travail, pas deux sources indépendantes.
- [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) : données
  partagées et query bornée ; référence de séparation, pas preuve de pose ou d'admission.

[Qualification ciblée et limites](build.md#java-oriented-context-worlds).

<a id="native-volume-ports"></a>
## Ports Volume arbitraires pour la composition native — T172 P36f2a

L'audit confirme un prérequis réel : la géométrie VolumeSearchSpace réserve deux
ancres dirigées (0 sans prédécesseur, 1 sans successeur), reprises dans l'encodage
VolumeMovementSource. Répéter ce graphe par paire de ports multiplierait sources,
requêtes et identités ; accepter seulement deux ports figerait le DSL sur la démo.

Choix technique délégué : étendre les mêmes générateurs avec un mode de table
immuable d'ancres exactes. Chaque ancre est un sommet ordinaire, entrant/sortant,
connecté aux autres ancres de sa feuille et au centre de cette feuille ; les centres
restent liés par les faces. La surcharge native reçoit les états complets, les IDs
d'ancres initial/terminal explicites, variantes et choix déjà résolus. Les ancres
occupent [0,A), les centres A+cellId*V+variant. Aucun merge, snap, entrée/sortie ou
mouvement hôte implicite. La surcharge historique départ/arrivée garde son graphe
dirigé et ses IDs/actions. Même noyau de faces, même génération des propositions,
même validation physique ; pas de solveur ou protocole supplémentaire.

La table physique et ses positions géométriques sont copiées sous le quota retenu
existant ; work cumulé pour chaque élément, pas de cache par cellule/paire. La
vue géométrique emprunte ses positions immuables et reste interne à cet owner.
Les scans de ports sont O(A), les résolutions locales ajoutent la profondeur du
provider ; les propositions conservent scratch/stride/caps explicites. Les IDs
restent valides pour cette table/révision uniquement : modification/reclassement
exige une nouvelle source, jamais une réparation silencieuse d'ordinaux.

Alternatives écartées : une source par paire (duplication et intégration des
transferts difficile), une matrice de liens préconstruite O(A²) (mémoire), ou un
nouveau provider générique avant de corriger le générateur réel (API sans chemin
concret). Aucun gain de performance chiffré annoncé : le scan linéaire borné est
le compromis initial, à profiler si les véritables nombres de ports le justifient.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [Detour, dtOffMeshConnection](https://recastnav.com/structdtOffMeshConnection.html)
   représente des connexions utilisateur par endpoints et identité. Cela appuie des
   ports explicites, sans importer ses floats/rayons ni prétendre qu'un lien prouve
   un mouvement physique RGN.
2. [OMPL, PlannerData](https://ompl.kavrakilab.org/classompl_1_1base_1_1PlannerData.html)
   sépare sommets, marquages départ/but et arêtes entrantes/sortantes, et explicite
   l'ownership des états. Ses indices peuvent changer après édition : RGN garde
   donc ici des tables immuables et n'adopte pas ces indices mutables pour réparer.
3. [Koenig, Likhachev, Furcy, Lifelong Planning A*](https://www.cs.cmu.edu/~maxim/files/aij04.pdf)
   définit prédécesseurs/successeurs et mise à jour des coûts du même graphe.
   Cela motive l'équivalence exacte des propositions incoming/outgoing ; ce
   papier ne justifie ni l'inversion des contrôles physiques ni un remesh sans mapping.

Le mode géométrique reçoit un record VolumeSearchPorts (positions empruntées et
ID de but) avec une arité distincte du constructeur historique. Cela évite
l'ambiguïté des anciennes coordonnées initialisées par {}. La surcharge physique
reçoit une table d'états et des IDs explicites ; elle copie les positions requises
par cette vue dans le même quota. Les anciens constructeurs/overloads ne passent
pas par un changement de topologie implicite.

Ce prérequis ne donne pas à une source avancée la permission d'ignorer une
sélection de catalogue. La préparation commune sous le profil résolu puis la
migration de l'orchestration mixed C restent ouvertes. Aucun nouveau contrat
factory/provider n'est choisi par cette extension.

[Contrat natif](kernel.md#native-volume-ports),
[qualification ciblée](build.md#native-volume-ports).

<a id="native-source-composition"></a>
## Préparation commune des sources natives — T172 P36f2b

Définir NavigationSourceComposition comme un input typé de NavigationBuilder,
sans factory de graphe opaque : domaines Ground/Volume possédés et optionnels,
rôles de mouvements par clés, ports exacts, transferts dirigés entre domaines,
frame du Volume, domaines des deux endpoints et quotas de tables explicites.
composition(input) remplace les sélections ground/volume/source ; ces setters
la remplacent aussi. Les spans restent empruntés jusqu'à build/capture comme
les inputs actuels ; capture copie leurs tables/clés une fois sous son quota,
puis partage le setup entre requêtes. Pas d'événement ou owner d'exécution nouveau.

Un unique prepareSource privé génère les sources des deux terminaux. Il reprend
également les branches Ground/Volume existantes, leur petit root d'ownership et
leurs IDs historiques ; supprimer le Proposals local à Session et l'orchestration
dupliquée correspondante. Le nouveau chemin résout ses clés contre la configuration
effective conservée par le plan/session. Une source avancée reste refusée sous
catalogue ; aucune utilisation de withoutMovementSelection dans ce chemin.

Pour les corps, GroundSamplerProvider::acquire(body, WorkContext&) est un petit
contrat hôte : une acquisition explicite par ouverture, retournant un sampler
possédé dont la politique/révision couvre le corps demandé. Il peut partager un
sampler compatible ou en produire un autre, ou refuser ; aucune table kernel
par instance d'agent ni déduction d'une physique inconnue. L'hôte garde ses données
synchronisées/immuables selon le contrat owner-thread. Les providers/inputs sont
retenus par les sources possédées ; validation physique inchangée et toujours
nécessaire. Les anciens ground() préliés gardent leur contrat de lifetime/corps.

Chaque port possède un domaine et un état dans le repère canonique de son enfant :
Ground fournit déjà ses états physiques dans le repère commun via son sampler,
Volume les fournit dans son repère local. Le choix explicite des domaines initial
et terminal donne ce même sens aux états from/goal de la requête composée. Le
join existant les transporte une seule fois vers le repère commun ; les endpoints
physiques du plan/session sont ceux transportés, sans inverse/forward approximatif
ni comparaison à des coordonnées locales comme si elles étaient mondiales. Les
bounds d'erreur de position/vitesse et exigences de rotation restent ceux du join.
Un afterStop sans from explicite ne peut interpréter son observation commune comme
un état local Volume : refuser ce cas ; avec from local explicite, le connector
et l'arrêt restent vérifiés dans le repère commun. Pas de snap ou faux arrêt.

Les ancres de requête précèdent les ports dans chaque enfant. Un seul domaine
utilisé ne fabrique aucune ancre/faux lien dans l'autre ; réutiliser la vue simple
du join. Deux domaines utilisent son join réparable et un index incoming trié.
La topologie, les IDs taggés et l'ordre des tables sont fixes pour cette source ;
profils/corps/frames/ports modifiés impliquent nouvelle source/révision et restart,
sans mapping deviné. Pas de solveur par domaine, matrice de connexions ou retry.

Les révisions des modèles utilisés doivent encore correspondre aux entrées
résolues après l'acquisition hôte et avant publication ; ne pas adopter une
mutation de modèle opaque entre sélection et génération. Réutiliser la lookup
bornée plutôt qu'un cache de versions/owner parallèle. Cela ne rend pas autorisée
la mutation ultérieure de modèles publiés, qui restent immuables par contrat.

Les rôles refusent clés absentes/non sélectionnées et doublons de modèles. Un
transfert référence deux ports de domaines différents et une clé résolue ; sa
durée appartient aux durées résolues. Le maximumDistance de génération filtre
les propositions automatiques, comme aujourd'hui ; un lien explicite est une
proposition utilisateur distincte, pas la preuve d'une capacité physique. Son
modèle sélectionné, sa cinématique, ses endpoints et la validation du corps restent
obligatoires. Ne pas transformer ce horizon de génération en limite physique cachée.
La session expose en lecture les IDs immuables des ports déclarés, dans l'ordre
des inputs, tant qu'elle vit. Le publisher peut ainsi décrire les endpoints de
transferts réellement modifiés sans deviner des IDs privés. Cette vue n'est ni
un delta complet automatique pour une modification géométrique quelconque ni
un droit de muter la source ; le publisher reste responsable de toutes les
incidences affectées. Pas de méthode refresh de session inventée pour contourner
le contrat update/snapshot/changes/grant existant.

La sélection vide ne reçoit aucun modèle par défaut et les références interdites
ne disparaissent pas silencieusement. Les overrides sont ceux déjà résolus.

Les tables de ports/transferts/clés ont des limites publiques de nombres, d'octets
retenus et de scratch ; le cap retenu agrège tables du join et payloads des enfants,
qui gardent leurs caps de génération additionnels. Le rapport natif donne séparément
pics retenu/scratch et work de composition, sans les confondre avec le RSS.
Pas de copie de géométrie/registry par requête. Charge cumulative des éléments,
comparaisons/tri et callbacks ; mémoire des callbacks bornée par leur WorkContext,
contrôles standard/upstreams déclarés séparément. Erreurs explicites, pas de source
partielle publiée, nettoyage RAII et latch de réentrance du builder préservé.

Alternatives écartées : continuer l'assemblage C (DSL natif incomplet), accepter
une factory opaque qui promettrait seulement appliquer le profil (pas de contrôle
central de sélection/overrides), dupliquer par terminal ou mouvement hôte, ou
préparer toutes les paires de ports/corps (mémoire/identités). Une fabrique générale
de graphes et des domaines arbitraires au-delà des providers existants ne sont
pas nécessaires pour ce raccord. Les extensions existantes restent explicites ;
les contrats de leurs capacités non exposées demeurent au backlog.

Sources primaires indépendantes relues le 10 novembre 2026 :

1. [OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) sépare setup,
   requête, états/contrôles et validité spécifique au problème. Motive le partage
   des inputs et l'acquisition hôte ; ne prescrit ni notre factory ni nos quotas.
2. [MoveIt Planning Scene](https://moveit.picknik.ai/main/doc/examples/planning_scene/planning_scene_tutorial.html)
   relie modèle du robot, état et contrôles de collision/contraintes. Motive un
   sampler adapté au corps et une validation distincte de la connectivité ; ce
   tutoriel n'est pas une preuve de sûreté continue pour RGN.
3. [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) sépare
   navmesh, query et filtre ; [off-mesh connections](https://recastnav.com/structdtOffMeshConnection.html)
   donne des endpoints utilisateur explicites. Même projet, une source indépendante,
   pas deux ; ses floats, rayons et objectifs ne sont pas repris.
4. [Lifelong Planning A*](https://www.cs.cmu.edu/~maxim/files/aij04.pdf) réutilise
   les informations du même graphe après modifications déclarées. Motive les
   incidences entrantes originales et IDs stables, sans inverser les contrôles
   physiques ni légitimer un remesh sans mapping.

Les révisions de planning et du monde courant doivent être cohérentes avant
préparation physique ; un sampler partagé doit conserver sa propre politique
immuable. Ce sont trois propriétaires distincts, même si une scène immuable peut
partager leurs données. Le fixture de réparation ne doit pas mettre à jour le
sampler en mutant le monde live, ni présenter un ancien snapshot comme courant.

[Contrat de composition](kernel.md#native-source-composition),
[qualification et limites](build.md#native-source-composition).

<a id="profile-composition-transport"></a>
## Transport des profils mixtes par le DSL natif — T172 P36f2c

U19/U25 imposent le même service C++ aux bindings ; U04 conserve sélection et
surcharges du profil, U07 borne les ressources. Les ouvertures mixed à profil,
statiques et sessions, convertissent désormais leurs deux ports wire en quatre
ancres natives (Ground départ, Volume départ, Volume arrivée, Ground arrivée)
et deux transferts dirigés 0→1 et 2→3. Le témoin C++ de parité consomme aussi
NavigationBuilder::composition, sans construire un graphe parallèle.

Le transport ne sélectionne plus les modèles, durées et rôles de cette branche :
les vues de clés sont décodées sous inputBytes, puis la préparation native utilise
le profil complet. withoutMovementSelection et RevisableMixedSource disparaissent
de cette branche. La protection du lissage manuel conserve seulement les owners
de deux modèles déjà validés par l'ouverture, avec lookup de métadonnées chargé.
Elle ne déduit pas un transfert à partir d'un booléen support et n'assemble rien.

Le premier passage Java détecte un refus trop tardif de clés invalides : les
providers ont déjà été construits. Le contrat de refus avant callbacks est conservé.
checkNavigationSourceSelection réutilise les contrôles de forme/clés, select,
lookup et durées du service natif, sous quotas/grant. Il ne demande pas encore
les owners de géométrie/sampler et ne certifie ni endpoints, frames, physique ou
admission. Aucun résultat retenu, cache compilé ou autre owner. La préparation
revalide ensuite les modèles après les callbacks et avant publication.

Le sampler possédé, lié au corps demandé, garde sample seulement et sa révision
immuable. Le provider refuse un autre corps. Il ne référence pas le RgnPlan et
reste distinct du validator live et du snapshot remplaçable. Les géométries passent
de unique_ptr à shared_ptr sans copie. Les IDs des ports de réparation viennent
de sourcePorts(), jamais d'un calcul C des IDs privés des enfants. Tables et IDs
ne changent pas au cours de cette source ; les changements de géométrie restent
la responsabilité du publisher, sans delta automatique prétendu.

Pour le DTO historique à deux transferts, le cap natif agrégé est explicitement
sourceBytes Ground + sourceBytes Volume + inputBytes Ground ; toute addition qui
déborde est refusée avant construction. Les deux caps enfants restent appliqués.
Le scratch commun est sourceScratchBytes Volume ; aucun fallback ni cap accru
après échec. Les tailles structurelles sont quatre ports/deux transferts, le cap
de références est la somme des rôles et deux liens, les octets de clés viennent
de inputBytes. Le préflight borne aussi les représentations converties. Cette
adaptation de plafonds existants ne donne pas un quota général nouveau à Java :
la future surface générale doit exposer les limites natives directement.

Alternatives écartées : laisser la sélection dans C ou Java, retirer le catalogue,
inventer les IDs de réparation, emprunter le monde live comme sampler, supprimer
le test de refus précoce, ou faire un cache de validation qui survivrait aux
callbacks. Garder les services natifs et adapter seulement leurs représentations.
La surface raw sans profil reste active tant que sa normalisation catalogue n'est
pas migrée ; son petit join est encore utilisé, donc n'est pas du code mort.
La surface générale à ports arbitraires/contexte reste au backlog avec la parité
complète Java et les modèles hôtes non exposés.

Trois sources primaires indépendantes consultées le 10 novembre 2026 :

1. [C++ Core Guidelines I.26, R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
   motivent une frontière C et la propriété RAII derrière celle-ci, pas nos handles
   particuliers ni leurs plafonds.
2. [SEI CERT ERR59-CPP](https://wiki.sei.cmu.edu/confluence/spaces/flyingpdf/pdfpageexport.action?pageId=88046406)
   motive le transport d'erreurs avant une frontière d'exécution incompatible,
   sans garantir un comportement correct des callbacks étrangers.
3. [SWIG, C target](https://www.swig.org/Doc4.3/C.html) décrit les conversions et
   wrappers C/C++ avec erreurs traduites. Ni SWIG, ni son état global d'exception,
   ni de nouveaux wrappers C++ concurrents ne sont introduits.

OMPL, MoveIt, Detour et LPA* restent les motivations de
[la préparation native commune](#native-source-composition), distinctes de ces
références de binding ; elles ne constituent pas des preuves de notre code.
[Contrat](kernel.md#profile-composition-transport),
[validation ciblée et limites](build.md#profile-composition-transport).

<a id="raw-composition-transport"></a>
## Entrées mixtes sans profil sur le service commun — T172 P36f2d

U04/U07/U19/U20/U25 imposent un seul kernel avec configurations et ressources
explicites, mouvements hôtes et bindings issus du C++. Les entrées raw historiques
sont conservées comme adaptations de données : descriptions reçues → catalogue et
configuration natifs possédés → même openComposition que les entrées à profil →
précontrôle puis NavigationBuilder::composition. MixedSource/MixedPort/MixedPorts,
join et les appels de génération Ground/Volume sont retirés du transport mixte.
Le fichier et ses registrations restent utiles pour les API C/Java existantes.

Les références privées sont les ordinaux décimaux des descriptions : rôles Ground,
rôles Volume, départ et arrivée. Aucun nom d'action réservé ni mouvement par défaut.
Les clés/durées sont possédées par les propriétaires natifs après ouverture. Le
sampler reste lié au corps et indépendant des validators live/snapshot, sans copie
de géométrie ni protocole d'autorité ajouté.

movementBuilder::description valide/canonise les données. Un index temporaire trié
par révision/ordinal partage un modèle immuable seulement pour des descriptions
canoniques exactement égales. Même identité/révision et descriptions différentes :
refus. Les records natifs ont une égalité typée, sans memcmp/padding ou epsilon.
Le catalogue garde son garde de conflits entre objets différents ; aucune révision
n'est fabriquée dans la production. Les générations sont propres aux références.

La conversion utilise des vecteurs PMR réservés sous inputBytes. Le préflight
borne séparément wire et payloads convertis, avec clés/ordres/descriptions/vues,
triangles, variantes et ports/liens fixes. N références et D octets de clés :
O(N log N + D) travail chargé, O(N+D) temporaire ; tri interrompu à l'épuisement
sans stable_sort à buffer non borné. Les lignes/sort indices sont libérés avant
la préparation de géométrie. Catalogue et résolution ont chacun leur cap local
inputBytes, sous propriétaires natifs et upstream new_delete survivant aux plans.
Ces trois plafonds locaux ne sont pas un plafond RSS global. Contrôles standards,
metadata d'allocateur et au plus movementChoices modèles de taille structurelle
restent déclarés séparément. Aucun PMR de pile n'est retenu par la configuration.
Les géométries/sources ont leurs caps additionnels, et la composition conserve la
somme vérifiée des deux sourceBytes et inputBytes avec scratch Volume.

GDB a identifié une ancienne ambiguïté du fixture de lissage : (4,1) décrivait à
la fois un transfert et un modèle Volume de limites/support différents. L'entrée
ambiguë devient un refus explicite avant callbacks. Le parcours valide utilise
Volume (5,2) pour ses limites de lissage modifiées, aussi dans Java. Les refus de
lisser avec le transfert, les caps et protections physiques restent exercés.
Ne pas contourner un garde de production pour conserver une identité incohérente.

L'audit révèle aussi un cas à conserver : plusieurs générations distinctes du
même modèle dans un rôle. Le select natif accepte maintenant ces choix séparés,
avec IDs/ordinaux propres ; il refuse le même modèle + même maximumDistance + même
liste ordonnée de durées. Ne jamais fusionner horizon maximal et liste de durées,
ce qui créerait des couples non fournis. R références, M entrées, K octets et D
durées : O(R*M*K + R²*D) comparaisons chargées, O(R) scratch. Aucun cache retenu.
Ce calcul commun sert au précontrôle et à la préparation. Il remplace la règle
antérieure plus stricte qui refusait tout modèle répété dans un rôle.

Sources primaires indépendantes relues le 10 novembre 2026 :

1. [SWIG C target](https://www.swig.org/Doc4.3/C.html) motive la conversion des
   inputs et la délégation C→C++, sans solveur dans le binding.
2. [C++ Core Guidelines R.1/I.26](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
   motive RAII et frontière ABI, sans prescrire nos valeurs de plafond.
3. [Boost.Flyweight key/value](https://www.boost.org/doc/libs/master/libs/flyweight/doc/tutorial/key_value.html)
   motive le partage d'une valeur immuable pour une identité ; pas de Boost,
   factory statique ou cache global introduit. Partage local à la normalisation.
4. [SEI CERT ERR59-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/exceptions-and-error-handling-err/err59-cpp/)
   motive les erreurs traduites avant la frontière d'exécution incompatible.

Pour les générations : Boost motive le modèle partagé,
[OMPL StatePropagator](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html)
relie contrôle et durée, et [NetworkX MultiDiGraph](https://networkx.org/documentation/stable/reference/classes/multidigraph.html)
conserve des arêtes dirigées parallèles avec leurs clés/attributs. Ces trois
références motivent par inférence la séparation modèle/génération/arête, sans
prouver nos coûts ou notre validation physique. Aucune dépendance ajoutée.

Alternatives écartées : continuer le join C, recopier la physique en Java, fabriquer
une révision par référence, accepter des objets incohérents dans le catalogue,
refuser les générations déjà représentables, former leur produit cartésien ou
augmenter un cap après échec. La surface générale à ports arbitraires/contexte et
les modèles hôtes non exposés restent au backlog.
[Contrat](kernel.md#raw-composition-transport),
[validation et limites](build.md#raw-composition-transport).

<a id="captured-source-composition-binding"></a>
## Composition capturée C/Java — T172 P36f3

U19/U25 demandent les chaînages d'abord en C++ et leur véritable parité Java ;
U03/U20 laissent les mouvements et la physique chez l'hôte. Le contexte capturé
natif compose déjà Ground/Volume, ports et transferts arbitraires sous profil
résolu. Le transport historique mixte à deux liens ne suffit pas à l'exposer.

Le raccord réutilise ContextData/AgentData/Plan, NavigationBuilder::composition,
capture et AgentPlanRequest. Les tables, clés et variantes sont copiées une fois
par le capture natif ; conversion C et wire Java sont temporaires, sous leurs
caps distincts. Geometry, registries et providers restent partagés. Aucun
constructeur de graphe, solveur, cache d'agents ou exécuteur supplémentaire dans
le binding. Les six limites de source sont transmises littéralement ; pas de
constantes 4/2 ni de somme des plafonds héritée du DTO mixte historique.

Le sampler historique renvoie un état sans corps. Le nouveau provider acquiert
une révision de politique immuable pour le corps demandé, puis remplit un lot
d'états sous capacité explicite. Le token n'est ni une adresse ni un handle de
ressource acquise. L'hôte conserve ses politiques et leur sémantique pendant les
dérivés ; aucun callback release ou cache global n'est requis. Le proxy natif
possède le couple corps/politique, appelle les fonctions empruntées et applique
les budgets/validations communs. maximumStatesPerSample et maximumConversionBytes
bornent le buffer temporaire PMR ; zéro est un plafond réel. Compte excessif,
flags incomplets, token invalide et exceptions deviennent des refus explicites,
jamais une troncature annoncée READY. Les coûts/contrôles standards et les
allocations du host ne sont pas inclus dans le payload PMR mesuré.

La fermeture C/Java conserve le contrat existant : contexte/requête refusent de
fermer tant qu'un dérivé les utilise. Une tentative refusée ne ferme donc pas
l'Arena des upcalls. Le scope de classification Volume est synchrone ; seul le
provider Ground est retenu. Les politiques d'échantillonnage, le planning snapshot
et le monde courant restent distincts. Réparation et nouveau profil ne remplacent
jamais une autorité engagée. Les IDs de ports viennent de NavigationSession,
qualifiés par la source et dans l'ordre déclaré, sans inférence des IDs enfants.

Java ajoute NavigationSourceComposition sous navigation/context et
GroundSamplingProvider sous navigation/ground. Il réutilise les DTO de géométrie
et le record Frame existants ; MixedWire accepte désormais un SegmentAllocator
pour compter aussi ce frame dans le wire borné. Les méthodes publiques de
statistiques et de copie des ports lisent le même owner natif. Pas d'algorithme
ou de résolution de profil recopié en Java. Les listes de setup restent stables
pendant la création synchrone ; les listes de résultats du host restent stables
pendant leur callback. La configuration publiée est détenue par le capture.

ABI **8** : les anciens layouts restent intacts, mais la nouvelle surface exige
symboles/callbacks supplémentaires. Le loader compare rgnAbiCurrent ; le bump
rejette une ancienne bibliothèque avant navigation. Header, manifests jextract,
probes C/FFM et mismatch sont changés ensemble. Les installations locales
JDK25/jextract et les builds existants sont réutilisés, sans téléchargement.

Sources primaires indépendantes relues le 10 novembre 2026 :

1. [JDK25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
   et [Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
   sont une même source indépendante : portée, confinement et durée de vie des
   stubs, aucune exception traversant un upcall.
2. [C++ Core Guidelines R.1 et I.26](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
   motivent RAII, propriété explicite et frontière C ; elles ne prescrivent pas
   nos DTO, nos caps ou notre numéro d'ABI.
3. [SEI CERT ERR59-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/exceptions-and-error-handling-err/err59-cpp/)
   motive la traduction d'erreurs avant une frontière d'exécution incompatible.

Alternatives rejetées : sampler lié au premier corps, un état imposé par point,
factory de graphes, cache de politiques par agent, Arena globale, fermeture
prématurée des callbacks, réécriture de l'ancien layout et nouveau backend Java.
Les limites de modèle/capacité du kernel restent applicables. Ce raccord ne
prouve ni tous les modèles hôtes C/Java, ni le DSL complet, ni le produit entier.
[Contrat](kernel.md#captured-source-composition-binding) ;
[validation ciblée](build.md#captured-source-composition-binding).

<a id="profile-gravity-transfer-binding"></a>
## Transferts sous gravité dans les profils C et Java

L’assemblage actuel possède déjà la sélection, les permissions et la copie du
modèle par le catalogue C++. Ajouter une entrée C d’assemblage qui emprunte
une table de transferts indexée par entrée du catalogue. Les indices sont
strictement croissants et le nombre de transferts est borné par le nombre
d’entrées. Une entrée absente conserve la sémantique actuelle. Les quatre
intervalles de doubles deviennent le GravityTransfer du MovementDescription
avant sa publication dans le catalogue. Les refus d’intervalles, les impulsions
et les limites physiques relèvent de l’interpréteur natif existant.

L’entrée historique délègue au même assemblage avec une table vide. Cette
représentation préserve la taille et le pas des tableaux d’assemblage de profil.
La table est parcourue en O(C + T) pour C entrées et T transferts, sans index
ni copie intermédiaire. Le transport débite T crédits et réserve les octets de
la table dans inputBytes avant la conversion. Java alloue uniquement les T
records sous le plafond wire et préserve les constructeurs de NamedMove. Le
catalogue ne conserve ni pointeur wire ni callback pour ces valeurs. Les deux
caps restent locaux et excluent les métadonnées d’allocateur et les objets du host.

Élargir RgnNamedProfileMove changerait le pas de tableau des anciens appelants.
Une table dense de pointeurs ajouterait un coût aux entrées sans transfert et
multiplierait les emprunts. Un handle avec callbacks répond aux extensions
opaques et demanderait un contrat distinct de propriété, de révision et de
capacités. Le transfert déclaratif existant se décrit intégralement par valeur.
Le binding passe à ABI 9 selon sa vérification exacte au chargement. L’ancien
symbole d’assemblage reste exporté et ses données gardent leur layout.

L’audit a aussi identifié deux effets natifs absents du transport. La validation
hôte et la commande embarquent déjà le même RgnPhase. Ajouter à ce record les
vecteurs initialVelocityChange et terminalVelocityChange du MovementProgram.
Le candidat conserve ses états canoniques. L’actuateur applique ces changements
aux extrémités conformément à la commande et les reçus restent contrôlés par
l’autorité native. Utiliser une API de lecture séparée obligerait les validateurs
à retrouver un candidat pendant le callback, avant publication d’un plan.
Le layout de RgnPhase et des records qui le contiennent change sous ABI 9.
Les clients C doivent être recompilés. Ajouter les probes des records affectés.
La conversion copie deux vecteurs en temps et espace constant.

- Les C++ Core Guidelines I.26 motivent une frontière C avec des valeurs
  définies explicitement. [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i26-if-you-want-a-cross-compiler-abi-use-a-c-style-subset)
- Le Linker FFM exige des layouts correspondant à l’ABI réelle, dont la taille,
  l’alignement et le padding des records. [Documentation JDK 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
- Le modèle LLP64 distingue la largeur des pointeurs de celle des entiers C.
  Les indices ont une largeur explicite et les probes couvrent les deux OS.
  [Modèles de données Windows](https://learn.microsoft.com/en-us/windows/win32/winprog64/abstract-data-models)
- LaValle sépare les contraintes de vitesse, l’état dynamique et les lois de
  contrôle. Le transport conserve la distinction native entre vitesse aux
  extrémités et changement de vitesse. [Planning Algorithms, chapitre 13](https://lavalle.pl/planning/ch13.pdf)

[Contrat du transport](kernel.md#profile-gravity-transfer-binding) et [validation](build.md#profile-gravity-transfer-binding).

<a id="host-movement-model-binding"></a>
## Modèles de mouvement hôtes dans les profils C et Java

Le profil, ses instantanés et les plans possèdent déjà des références natives
au modèle du catalogue. Le transport crée un handle de modèle révisé avec
un seul `shared_ptr<const MovementModel>`. Le catalogue partage ce pointeur.
Le handle appartient à son thread et sa destruction échoue tant qu’un dérivé
retient le modèle. La fermeture Java libère les stubs seulement après succès
natif. Les opérations déjà protégées par `CallGuard` refusent la réentrance.
Un handle C emprunté sans garde laisserait la durée de vie hors contrôle du
transport. Une Arena globale ou automatique dissocierait la fermeture Java
de la possession native. Ce contrat demande une fermeture explicite dans
l’ordre des dépendances et conserve les limites de thread actuelles.

- Le brouillon ISO décrit `use_count` et précise sa limite en présence de
  concurrence. Le contrôle intervient sur le thread propriétaire du binding.
  [Brouillon ISO C++](https://eel.is/c++draft/util.smartptr.shared.obs)
- Les C++ Core Guidelines R.34 motivent le partage explicite du même modèle
  par les propriétaires dérivés. [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r34-take-a-shared_ptrwidget-parameter-to-express-shared-ownership)
- FFM lie la durée des stubs à l’Arena et impose de capturer toute exception
  dans un upcall. Le modèle Java confine l’Arena et traduit les exceptions.
  [JDK 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)

La prédiction prend la requête et la gravité. Le sampling et les bornes lisent
la phase, sa source, son corps, la priorité et le jeton opaque. Les enveloppes
couvrent l’intervalle complet sous le contrat du modèle. Le noyau contrôle
les extrémités, les bornes et la validation physique par l’hôte. Un modèle
choisit une translation passive et peut fournir un prédicat d’avance pur
et constant. Les [capacités avancées](#host-movement-capabilities-binding)
complètent ce lot. Les callbacks interprètent un programme
stable sous sa révision et n’ont aucun effet d’actuation. Déduire une courbe
exacte d’échantillons ou remettre des pointeurs internes au host introduirait
respectivement une preuve invalide ou une durée d’emprunt non contrôlée.

- Le propagateur OMPL sépare le modèle de contrôle et ses capacités du
  planificateur qui le consomme. [OMPL StatePropagator](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html)
- LaValle décrit la propagation depuis l’état et les contraintes dynamiques
  selon le temps. [Planning Algorithms, chapitre 13](https://lavalle.pl/planning/ch13.pdf)
- FCL sépare les requêtes de collision continue des requêtes ponctuelles. Le
  contrat RGN conserve l’enveloppe et la validation sur l’intervalle complet.
  [FCL](https://github.com/flexible-collision-library/fcl)

Une table C clairsemée et ordonnée associe les modèles aux lignes du catalogue.
Elle complète les transferts déclaratifs dans l’assembleur commun. Une ligne
hôte fournit sa clé, son handle et ses paramètres de génération. L’assemblage
refuse les indices répétés et les conflits de définition. Les anciens symboles
restent disponibles. Le jeton du programme est ajouté à la phase, y compris
pour les validateurs et commandes. Le changement des layouts imbriqués passe
sous ABI 10 avec probes. Une table dense ou un second catalogue dupliqueraient
le stockage ou la résolution. Une lecture séparée du jeton ne suffirait pas
aux callbacks qui valident avant publication du plan.

La création consomme un plafond d’octets natifs pour les deux objets fixes.
La conversion facture une unité par dispatch et les crédits rapportés par le
callback. Les enregistrements locaux sont de taille fixe et les réponses
malformées sont refusées. Le stockage du host et les métadonnées de VM ou
d’allocateur restent hors de ces compteurs. Le plafond d’entrée couvre les
tables plus le scratch C, avec parcours O(C + T + M) pour C lignes, T transferts
et M modèles. Java alloue uniquement les lignes hôtes et transferts présents
sous le plafond wire. Les appels Java déclaratifs gardent leur taille wire.
Le parcours ne crée aucune copie de programme par modèle.
Les unités, structures et capacités sont des valeurs du contrat C. Les détails
de taille et d’alignement suivent le modèle de données de la plateforme.
[C++ Core Guidelines I.26](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i26-if-you-want-a-cross-compiler-abi-use-a-c-style-subset),
[JDK 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) et
[modèles de données Windows](https://learn.microsoft.com/en-us/windows/win32/winprog64/abstract-data-models).

[Contrat](kernel.md#host-movement-model-binding) et [validation](build.md#host-movement-model-binding).

<a id="host-movement-capabilities-binding"></a>
## Référence cubique et reciblage des modèles hôtes


- Le modèle atteste quatre contrôles Bézier en offsets depuis la position
  initiale, dans les axes de la requête et en temps normalisé sur la durée.
  Le transport refuse une sortie partielle, non finie ou dont les deux
  extrémités diffèrent du zéro et du déplacement de la requête. Les tangentes,
  les bornes et les effets demeurent sous le contrat du modèle. Ajuster une
  courbe à des échantillons ne prouve pas une référence exacte. Le lissage
  conserve ses essais physiques et sa comparaison de références.
  [Séquin, interpolation, tangentes et invariance affine](https://people.eecs.berkeley.edu/~sequin/CS284/LEC98/L3.htm).
- Le reciblage reçoit les deux candidats et le temps écoulé dans la phase
  active. Cela transporte corps, programme, état, durée et révisions par les
  valeurs déjà partagées. Un accord confirme la sémantique du modèle, y
  compris ses événements internes. Le noyau vérifie le suffixe physique,
  préserve les événements explicites et attend le reçu de la même autorité.
  Déduire la permission d’une référence cubique ou d’un jeton identique
  laisserait les événements internes et les contraintes d’actuateur inconnus.
  [OMPL, propagation temporisée et capacité distincte de steering](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html).
- Deux callbacks optionnels dans la définition immuable du propriétaire
  suffisent. Les deux requêtes natives sont déjà pures et en O(1). Les
  conversions portent sur un nombre fixe de vecteurs et de candidats, sans
  allocation native supplémentaire ni stockage par phase. Les contrôles et
  booléens sont copiés. L’absence, une exception ou une réponse invalide
  refusent la capacité. Le temps de calcul du host reste sous son contrat
  constant. Une table ou une extension mutable de capacités ajouterait
  stockage, recherche et publication sans besoin de changement à chaud.
- En Java, la création existante reste disponible. Une surcharge reçoit
  les capacités explicites et n’alloue que leurs stubs demandés, dans
  l’Arena du modèle. ABI 11 versionne le layout de la définition C.
  Les phases et les autres records gardent leur layout de l’ABI 10.
  Générer les signatures via jextract et contrôler tailles et offsets.
  [Oracle, Linker JDK 25, layouts et durée des upcalls](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html).

[Contrat](kernel.md#host-movement-capabilities-binding) et [validation](build.md#host-movement-capabilities-binding).

<a id="agent-endpoint-domains"></a>
## Extrémités typées dans le contexte partagé


La composition du profil utilise déjà `routing().search(...).repair(...).end()`,
`smoothing(...).then(...).end()`, `steering(...).program(...).end()` et
`execution(...).recovery(...).end()`. Le corps est celui de la requête.
Le catalogue et les programmes conditionnels sont capturés avant le profil.
Le contexte possède les providers, les ports, les transferts et leur cadre.
Avant ce lot, il fixait aussi les domaines des deux extrémités de chaque
demande. Deux agents qui utilisaient les mêmes providers avec des extrémités
dans des domaines différents devaient donc dupliquer la capture. Les choix
de domaines autorisés en route et le vocabulaire de composition des
expressions restent des sujets distincts de cette première action.

- Associer le domaine et l’état dans chaque setter `from`/`goal` du contrat
  natif. La surcharge sans domaine revient au défaut du contexte. Refuser
  un domaine absent avant génération ou appel hôte. Les providers et la
  politique du profil restent partagés. Le tag utilise les domaines déjà
  publics. Il ne déduit pas le cadre d’une position ou d’un contact.
  [OMPL, état et but appartenant à la demande](https://ompl.kavrakilab.org/classompl_1_1base_1_1ProblemDefinition.html).
- Garder la résolution des ancres et la conversion dans la préparation de
  source existante. En composition, Ground est déjà dans le repère commun
  et Volume reste local jusqu’au join. Une origine d’arrêt observée reste
  en repère commun. Une reprise vers une ancre Volume requiert l’ancre
  locale explicite quand le contrat de reprise la demande.
  [Detour, références d’extrémité explicites dans la requête](https://recastnav.com/classdtNavMeshQuery.html),
  [ROS, pose et repère explicite](https://raw.githubusercontent.com/ros2/common_interfaces/rolling/geometry_msgs/msg/PoseStamped.msg).
- Modifier la copie de travail bornée de la composition à l’ouverture.
  Aucun port, provider ou registre n’est recopié. Le coût supplémentaire
  est O(1) en travail et stockage pour deux tags. Un contexte par paire
  dupliquerait les tables et les quotas. Déduire le domaine ou convertir
  dans le binding ajouterait une résolution divergente. Un provider direct
  Ground ou Volume accepte seulement son propre tag. Une source opaque
  ne déclare pas ce vocabulaire et refuse une demande taguée.
- Exposer les mêmes surcharges Java et deux symboles C additifs. ABI 11
  conserve les layouts publics et les anciens symboles. Les nouveaux
  appels nécessitent la bibliothèque qui les exporte. Les valeurs sont
  copiées sous le plafond wire existant et la mutation garde les contrôles
  de propriétaire, de dépendances et de réentrance.
  [Oracle, Linker FFM et signatures](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html).

[Contrat](kernel.md#agent-endpoint-domains) et [validation](build.md#agent-endpoint-domains).

<a id="profile-routing-domains"></a>
## Domaines de routage du profil


- Le profil expose `routing().domains(...)`. Un ensemble fermé représente
  Ground, Volume ou les deux. La configuration commune permet les deux
  par défaut. Un profil peut réduire la politique commune, une demande
  hérite du profil. Le résolveur conserve l'origine et la politique dans
  les configurations statique et réparable. Un coût élevé laisserait une
  arête traversable. La permission est donc un filtre de source avant la
  génération et la vérification du corps reste obligatoire.
  [Detour sépare filtre et coût](https://recastnav.com/classdtQueryFilter.html).
- Les deux extrémités sont contrôlées avant l'acquisition des providers.
  En composition restreinte, seuls les ports du domaine permis deviennent
  des ancres. Les transferts inter-domaines sont alors inactifs. La sortie
  de ports contient le sous-ensemble actif dans l'ordre de déclaration.
  Les IDs sont opaques, stables dans la source d'une session. Changer de
  politique demande une nouvelle ouverture et une nouvelle révision de
  source. Un filtre après génération conserverait les coûts de construction
  et les appels hôtes exclus. La validation structurelle du contexte
  continue de contrôler toutes les déclarations et leurs quotas.
  [Boost.Graph documente une vue filtrée et la portée des identités](https://www.boost.org/doc/libs/latest/libs/graph/doc/html/graph/adaptors/filtered_graph.html).
- Le chemin commun de préparation applique le même filtre au statique et
  à la session. Le préflight résout les clés et durées actives seulement.
  Un provider direct Ground ou Volume applique la même règle. Une source
  opaque ou régionale est refusée avec une restriction mono-domaine car
  son contrat ne prouve pas le domaine. La politique par défaut conserve
  leur usage historique. Cette sélection de providers ne remplace ni
  la validation physique ni le routage régional.
  [Nav2 distingue graphe de route et planification en espace libre](https://ros-navigation.github.io/mkdocs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/route_server/configuring_route_server/).

Les deux terminaux conservent les mêmes modèles de mouvement et solveurs.


### Transport

Ajouter un assemblage C qui passe les ensembles commun et profil par
valeur au résolveur existant. Zéro sur le fil signifie absence du bloc,
et les valeurs publiques représentent uniquement les ensembles non vides.
Lire la politique effective depuis le propriétaire du profil. Les layouts
ABI 11 et les anciens symboles restent valides. Ajouter un champ aux
records existants imposerait une recompilation binaire sans gain sur ces
deux scalaires. Java conserve la syntaxe `routing().domains(...)` et une
sélection commune optionnelle. Le binding encode la valeur et laisse
le résolveur vérifier l'autorisation et produire le diagnostic.
Le contrat historique de session mixte, [retiré en P46](build.md#legacy-c-ffm-retired),
exigeait quatre IDs nommés. Il refusait un profil mono-domaine avant acquisition.
Le contexte général et la session directe acceptent le profil restreint.
[Oracle, Linker et ABI](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html).

[Contrat](kernel.md#profile-routing-domains) et [validation](build.md#profile-routing-domains).

<a id="mixed-fluent-chain"></a>
## T172 P37c1 — parcours fluide mixte

Le témoin réunit les builders publics autour des providers et modèles
déclarés de l’hôte existant. Garder l’hôte responsable de l’intégration
des commandes permet d’exercer la preuve de mouvement jusqu’au reçu.
La propagation d’un contrôle à partir d’un état est une frontière
comparable dans [OMPL](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html).

Préparation, lissage, publication et admission conservent des appels
distincts avec leurs révisions et grants. Une opération opaque qui
les regrouperait empêcherait l’hôte d’autoriser précisément la
publication et l’exécution. Les étapes du pipeline sont comparables
aux [actions Nav2](https://docs.nav2.org/rolling/getting_started/nav2_behavior_trees/detailed_behavior_tree_walkthrough/detailed_behavior_tree_walkthrough/).
L’arrêt observé reste un résultat d’exécution et se distingue de sa
demande, selon une frontière comparable aux [actions ROS 2](https://design.ros2.org/articles/actions.html).

Le témoin exerce les deux recettes du programme du profil sans lui
attribuer la préférence du suivi. Le suivi prend aujourd’hui une clé
linéaire ou des axes orientés. Les passes de lissage sont contrôlées
par le nombre de passes et la publication sous autorisation. La
qualité géométrique comparative relève des contrats des algorithmes.
[Parcours](kernel.md#mixed-fluent-chain) et [preuves](build.md#mixed-fluent-chain).

<a id="conditional-guide-following"></a>
## T172 P37c2a — translation conditionnelle du guide natif

Le choix explicite du programme dans le bloc de suivi réutilise la
sélection de steering résolue du profil. Une clé fixe simultanée ou
une recette locale unique à la place du programme serait ambiguë et
est refusée. La séparation du contrôleur de suivi et du plan est
comparable à celle du [contrat Nav2](https://docs.nav2.org/jazzy/tutorials/plugin_tutorials/writing_new_controller_plugin/writing_new_controller_plugin/).

Le point visé par le guide et l’état observé suffisent aux recettes de
translation compatibles. L’orientation indépendante conserve sa
source hôte. Une phase locale concurrente créerait une deuxième
autorité, alors que le choix ne change que la préférence au sein du
suivi. Cette frontière suit la séparation entre steering et locomotion
chez [Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.html).
La préférence choisie précède la projection d’évitement et les essais
physiques. Une préférence recalculée après projection risquerait
d’annuler une contrainte de la solution [ORCA](https://github.com/snape/RVO2/blob/main/README.md).

Avec C recettes et B caractères de clés, l’admission facture O(C+B)
travail, en plus des comparaisons du registre ordonné. Le stockage
propre est O(1) au-delà de celui du suivi existant. Les N nœuds du
programme sont évalués en O(N) travail et O(1) stockage temporaire
par décision. Une seule recette lie le point. Les coûts du registre,
de la physique et des callbacks s’ajoutent. Les fenêtres régionales
refusent les politiques de suivi obligatoires selon leur contrat actuel.
[Contrat](kernel.md#conditional-guide-following).

<a id="conditional-guide-following-binding"></a>
## T172 P37c2b — transport du choix de suivi

Le C reçoit le choix par couche dans l’assemblage et par une valeur
explicite dans la demande. Le décodeur applique le même champ natif.
La capture conserve cette valeur avec les réglages, les axes et les
poids. Le résolveur vérifie les permissions, puis exige que le choix
de steering effectif soit un programme. L’inspection lit la valeur
dans le snapshot demandé.

Les nouveaux symboles ABI 11 gardent les dispositions allouées par
les anciens clients. Étendre ces structures imposerait une lecture
au-delà d’une ancienne allocation. Encoder le choix dans une clé
sentinelle mélangerait le mode de sélection avec le registre. Le
transport ne reconstruit ni les gardes ni les recettes. Il transmet
des valeurs scalaires en O(1) temps et stockage, hors conversion et
résolution existantes.
[Linux, nouvelle entrée compatible](https://kernel.org/doc/html/v6.9/driver-api/ioctl.html),
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention?view=msvc-170),
[Oracle, descripteurs FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html).
[Validation](build.md#conditional-guide-following-binding).

<a id="guide-program-host-observations"></a>
## T172 P37c3a — acquisition de la recette de translation

Le guide donne un point et une durée. L’état du corps vient du reçu
et de l’observation courante. Le monde orienté donne la pose, la
cible de regard et, le cas échéant, la prédiction du corps. Une
source de recette admise par l’hôte apporte les données typées
manquantes après la sélection de la branche. Cette frontière est
comparable au contrôleur recevant plan et état dans
[Nav2](https://ros-navigation.github.io/mkdocs.nav2.org/rolling/tutorials/plugin_tutorials/writing_new_controller_plugin/writing_new_controller_plugin/).

Attribuer un mouvement à un point du guide fabriquerait une
observation. Interroger tous les axes avant la sélection mêlerait
les durées de vie de la pose et de la translation et consommerait
du travail pour les branches inactives. Chaque requête porte son
repère et son temps, comme les entrées qualifiées des requêtes
[tf2](https://index.ros.org/p/tf2/). Le résultat est une préférence
soumise à l’évitement et à la préparation du mouvement, selon la
frontière steering et locomotion de
[Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.html).

Le noyau partage un propriétaire de source et conserve O(1) données
de liaison par décision. Une traversée des gardes et une acquisition
s’ajoutent au suivi, avec le même grant et le même scratch.
Le travail du registre et de l’hôte est distinct. Les contrôles de
repère aux frontières de décision et de publication utilisent O(1)
métadonnées. Le plafond terminal est contrôlé après projection et
après résolution de pose. Le profil ne renouvelle aucun grant.
[Contrat](kernel.md#guide-program-host-observations).

<a id="guide-program-host-binding"></a>
## T172 P37c3b — durée de vie de la source de suivi

L’entrée C additionnelle transmet une source optionnelle à
l’admission existante. Elle copie le descripteur et partage la source
avec le suivi natif. La requête et les clés de recette restent des vues
empruntées pendant le callback. Le noyau conserve la sélection,
l’époque, le contrôle des axes et l’autorité. Le décodeur existant lie
la composition sous le même grant. La source C reste valide jusqu’au
remplacement confirmé ou à la destruction du plan ou de la session.

Java possède une arène confinée par source admise. Il transfère cette
arène après lecture du bit natif de publication, avant de décoder le
rapport. Un refus libère la source candidate et conserve le propriétaire
précédent. La fermeture intervient après la destruction native.
L’arène d’appel à l’admission expirerait avant le premier suivi.
Une arène de plan pour tous les résultats accumulerait les données
au fil des jonctions. Le portage retient une seule arène d’observation
bornée par source, renouvelée après le décodage synchrone.
[Oracle, durée de vie des arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
[Rustonomicon, retrait des callbacks avant destruction](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks),
[Microsoft, conservation et déconnexion du callback](https://learn.microsoft.com/en-us/windows/win32/com/using-iconnectionpoint).

La traduction du descripteur et de l’état observé utilise O(1) contrôle
et stockage. Les crédits de l’hôte et les octets des clés et du
payload sélectionné sont facturés séparément. Le chemin d’admission
sans source conserve son symbole et ses dispositions ABI.
[Contrats](build.md#guide-program-host-binding).

<a id="guide-program-facing"></a>
## Regard conditionnel dans le suivi fluent

T172 P37c4 applique U19/U25 au regard sélectionné par une recette du
profil. Le programme possédé choisit la branche et acquiert ses données
via `PathSteeringProgramSource`. L'admission inspecte toutes les recettes
et vérifie le service de pose live, ses limites et son repère si une
branche possède un axe angulaire. Le regard indépendant du suivi et le
regard du programme sont deux choix exclusifs pour ce même propriétaire.

Le registre calcule ensemble les préférences linéaire et angulaire de
la branche. Le suivi copie l'observation de pose liée dans sa preuve
existante, projette la vitesse sous les contraintes d'évitement, puis
appelle le résolveur et le validateur de pose existants. Ce raccord
découle de la séparation steering/locomotion de Reynolds. Relire la pose
après la liaison remplacerait l'observation qualifiée de la recette.
Une phase de regard autonome ajouterait une autre autorité de mouvement.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.html).

Le repère et l'instant de l'observation angulaire doivent correspondre
à ceux de l'agent et de la source admise. Le repère de pose est relu aux
frontières physiques. Ce contrôle applique la cohérence des repères
datés décrite par tf2. Les services de pose et la source du programme
restent possédés selon les contrats d'admission existants.
[ROS 2, tf2 et repères datés](https://github.com/ros2/ros2_documentation/blob/rolling/source/ROS-Framework/interfaces/About-Tf2/About-Tf2.rst).

ORCA contraint la translation avant la résolution de pose. La vitesse
retournée doit conserver cette contrainte et le plafond terminal. La
préférence angulaire et les trajectoires du corps passent ensuite par
les preuves physiques du mouvement réellement préparé.
[van den Berg et al., ORCA](https://gamma.cs.unc.edu/ORCA/).

Une recette sans translation conserve la vitesse terminale du guide.
Une recette sans regard conserve sa pose terminale, sous validation
orientée. Les jonctions protégées conservent leur pose canonique et
n'acquièrent aucune branche. Une rotation incompatible avec la jonction
finale peut être refusée et conduire à l'arrêt observé. Le raccord
n'ajoute pas de pont de reprise aux politiques orientées.

`poseFromWorld` décrit une capacité du modèle indépendamment du choix
de regard. Les préconditions C/Java qui imposaient une politique de
regard fixe à sa création sont retirées. Le profil peut ainsi porter
le programme conditionnel. L'ouverture et la préparation vérifient
toujours les services du monde live et du snapshot réellement fournis.
Les champs ABI 11 et les callbacks d'observation existants suffisent.

Pour C recettes et B octets de clés, l'inspection facture O(C+B)
crédits et conserve O(1) valeurs locales, hors comparaisons du registre.
La copie de pose ajoute O(1) données à la liaison existante. Les essais
de poids, le calcul des stratégies et la physique conservent leurs
quotas et coûts propres. Ce lot ne mesure pas de gain de performance.
[Contrat](kernel.md#guide-program-facing).

<a id="native-dsl-delivery-audit"></a>
## Audit des chaînes et des extensions de bindings

T172 P37c5 relit les déclarations publiques C++/C/Java du socle
`9eff595b7` et leurs consommateurs. Le programme de profil, les
sources capturées, les modèles hôtes, le suivi/reprise et les mondes
orientés sont maintenant reliés aux demandes ordinaires. Le tableau
T168 contenait encore des limites levées par ces raccords. Il est
réconcilié dans [la couverture des contrats](build.md#binding-contract-coverage).
L'[usage du DSL natif et Java](kernel.md#native-dsl-usage) donne la
correspondance avec l'exemple demandé et les consommateurs compilés.

Les interfaces et leurs propriétaires donnent le périmètre de l'audit.
Les noms similaires et une compilation isolée ne prouvent pas la
durée de vie d'un callback ou la substituabilité d'un calcul. Ce choix
découle des interfaces explicites et des règles d'ownership du C++.
[C++ Core Guidelines I.1 et R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit).

Les entrées avancées gardent une portée et une fermeture explicites.
Les ressources natives et les stubs FFM restent valides jusqu'au
dernier consommateur selon le contrat de chaque owner. Une vue Java
de données n'expose pas à elle seule une factory de calcul native.
[Java 25 Arena, durée de vie et confinement](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

L'audit compare choix, données transportées et effets observés.
L'absence d'une inscription dans un registre natif constitue un écart
de capacité. Les services directs déjà exposés sont nommés avec leurs
limites. Cette comparaison reprend les dimensions source, transport
et sémantique d'AIP-180, avec les contraintes propres à l'ABI C.
[Google AIP-180](https://google.aip.dev/180).

Un second tableau de parité autonome créerait une autre référence à
maintenir. Les corrections sont intégrées au tableau existant et au
backlog global. Les capacités natives absentes des bindings gardent
ce point ouvert. Les registres C++ personnalisés de recherche,
réparation, steering et smoothing, ainsi que le catalogue Java
autonome, font partie des écarts concrets encore relevés.
[Qualification ciblée](build.md#native-dsl-delivery-audit).

<a id="c-steering-registry"></a>
## Registre de steering possédé dans le transport C

T172 P38a expose l'owner C du `SteeringRegistry` existant. Les clés,
axes, callbacks de calcul et validations s'inscrivent dans ce registre.
Le noyau conserve sa sélection, son contrôle d'axes, sa régulation et
la validation physique ultérieure. Les fonctions additives conservent
ABI 11 et les dispositions publiques antérieures.

Le registre est injecté explicitement dans l'évaluation, la création
et la composition des recettes, la composition des programmes et
l'admission du suivi. La recette possède ses clés et données. Elle ne
possède pas le registre. Les programmes conservent leurs recettes selon
leur contrat existant. Un registre implicite choisi par état ambiant
changerait le sens d'un appel selon son contexte d'exécution. Un registre
attaché à la recette changerait son rôle natif de données immuables.
[C++ Core Guidelines, interfaces et RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii).

L'owner C partage son état avec le registre retenu par le suivi. Les
alias `shared_ptr` gardent le même contrôle et le même registre. La
fermeture refuse tant qu'un consommateur le retient, y compris après
l'arrivée si le plan conserve encore sa politique. L'appelant conserve
le stockage des callbacks et de leur contexte jusqu'à la fermeture
réussie. La façade Java devra conserver ses stubs pendant cette même
durée. Les vues de données ne dépassent pas le callback.
[Java 25 Linker, ABI et durée de vie des upcalls](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html).

Les signatures historiques utilisent toujours leur registre intégré.
Les fonctions avec registre réutilisent les mêmes convertisseurs,
binders et préparations. Les nouveaux descripteurs représentent les
paramètres de `SteeringInput` et `SteeringSettings` effectivement reçus
par le calcul, avec leurs options et variantes. Les anciens records
conservent leurs champs, tailles et alignements.
[Google AIP-180, compatibilités de contrat](https://google.aip.dev/180).

Les limites d'inscription portent sur N clés personnalisées et B
octets, sous un budget de setup cumulatif. Le registre retient O(N+B)
stockage standard supplémentaire. Les modes intégrés ont leur coût
fixe de construction. Contrôles standard, coûts d'allocation et
configuration capturée de l'hôte restent hors de ces compteurs. Le
rapport expose nombre de clés, octets de clés, crédits et taille du
handle. Il ne mesure pas un total RSS.

Chaque validation ou calcul reçoit un token temporaire donnant accès
au même `WorkContext`. Consommation de crédits et allocation de scratch
utilisent ses ressources natives. Les épuisements restent effectifs
même si le callback les ignore. Le token est invalidé au retour et sur
exception. Le contrôle thread-local de cette portée ne sélectionne
aucun registre. Un callback ne peut détruire ou réentrer son registre.
La validation reste requise pour une contribution à poids nul.

Le transfert de records est O(1) en temps et stockage local. L'ajout
d'une clé de K octets facture K octets et une opération, avec
O(log(R+N)) comparaisons de carte pouvant chacune lire O(K) caractères,
pour R modes intégrés. Les calculs de l'hôte et la physique gardent
leurs coûts et contrats distincts. Le lot ne revendique pas de gain
de performance mesuré.

La [façade Java personnalisée](#java-steering-registry) et les
[phases locales](#java-registered-steering-phases) sont raccordées
et qualifiées séparément de cette fondation. Les [preuves C et régressions Java](build.md#c-steering-registry)
qualifient cette fondation. [Contrat et entrées](kernel.md#c-steering-registry).

<a id="steering-registry-ffm"></a>
## Génération FFM du registre de steering — T172 P38b.1

Le raccord conserve le propriétaire et les quotas C++/C. La sélection
jextract existante inclut ses treize fonctions, huit records, le callback
`RgnSteeringAlgorithm` et les six axes. Les produits générés restent
locaux ; aucune seconde description manuelle des layouts n'est ajoutée.
ABI 11 et les signatures antérieures restent inchangées.

Un contrat de transport Java appelle réellement l'inscription (clé C
par valeur), l'évaluation, les compositions d'axes et de recette et les
services de crédits/scratch depuis les upcalls. Ses arènes confinées
conservent les stubs jusqu'à la destruction du registre C. Il contient
tout `Throwable` avant le retour C. Ce harnais ne remplace pas la future
façade publique et ne prouve pas encore sa rétention par le suivi.

Alternatives écartées : layouts manuels (deux contrats à maintenir),
génération sans sélection (surface non maîtrisée), tests C seuls
(aucune traversée FFM). Les sources indépendantes relues le 11 novembre
2026 motivent ces choix, sans servir de preuve du code :

- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
  décrit les signatures, layouts propres à l'ABI et upcalls. Les
  dispositions sont générées pour chaque plateforme ; leurs appels
  réels restent nécessaires pour valider le raccord.
- [C++ Core Guidelines, RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
  motive la durée de vie explicite et le nettoyage en cas d'erreur.
  Ce principe ne démontre pas le confinement FFM, exercé séparément.
- [Google AIP-180](https://google.aip.dev/180) distingue compatibilités
  source, transport et sémantique. Nous ajoutons les symboles sans
  changer les anciennes signatures. Ses règles orientées API/protobuf
  ne prouvent pas une ABI C.

[Preuves et limites du lot](build.md#steering-registry-ffm).

<a id="java-steering-registry"></a>
## Façade typée du registre de steering — T172 P38b.2

U25 impose une extension Java des contrats natifs, sans copie des modes
intégrés. `SteeringRegistry` et le rôle `SteeringAlgorithm` appartiennent
à la famille publique de steering. `NativeSteeringRegistry` possède le
handle et les stubs ; `SteeringAlgorithmWire` décode les vues C. Calcul
et validation sont distincts : le validateur optionnel ne peut publier
de préférence. Les snapshots typés réutilisent les valeurs existantes,
avec les options et les six variantes de drive du contrat C++.

La façade compose les contributions, axes, recettes et programmes par
les mêmes entrées natives. Le terminal `SteeringRecipe.Builder.build(registry)`
valide les clés personnalisées sans capturer le registre. Le programme
réutilise l'acquisition existante de sa seule branche choisie. Son
résultat conserve la cause d'acquisition ou de calcul, en plus des
diagnostics et de l'index natifs. Les anciennes surcharges gardent les
modes intégrés. Le codec des contributions est partagé ; le nombre
capturé sert à la fois à l'allocation, à l'itération contrôlée et à l'appel C.

Les limites de setup, de transport de setup et de lecture par callback
sont explicites. La lecture compte les octets des layouts visités,
avant leur lecture, pas les objets VM. Les stubs, l'allocateur et l'état
hôte restent hors de ce compte. Deux slots techniques crédits/pointeur
sont réservés une fois par callback et réutilisés. Le scratch est un
`MemorySegment` natif borné, associé à l'arène confinée du callback,
invalidé au retour. Les records copiés restent lisibles après celui-ci.
Aucun pointeur de record ni jeton C n'est exposé par le contrat public.

Une inscription prépare ses stubs et réserve la capacité Java avant
l'ajout C. Après publication, elle retient le candidat avant de décoder
les diagnostics. Le tableau de rétention utilise `ArrayList(0)` :
`ensureCapacity(1)` réserve alors aussi la première entrée, contrairement
au constructeur de capacité par défaut d'OpenJDK 25. Un refus ferme le
candidat. Une fermeture du registre ne libère les stubs qu'après
destruction C réussie. Les opérations sont confinées et les emprunts
synchrones refusent la fermeture/réentrance pendant les callbacks.

Pour N inscriptions, la rétention Java est O(N), l'ajout au tableau
O(1) amorti/O(N) en croissance, indépendamment des coûts du registre C,
des stubs et du calcul hôte. La conversion de métadonnées est O(1) en
temps et snapshots temporaires, car le schéma est fixe. Aucun gain de
performance mesuré n'est annoncé.

Alternatives écartées : calculs intégrés dupliqués en Java (viole U25),
entrées opaques (perte des capacités natives), durées globales/GC pour
les stubs (pas de fermeture déterministe), `ByteBuffer` seul pour le
scratch (limite à 2 Gio), wrapper mémoire maison (double l'API standard).
Sources indépendantes relues avant code :

- [C++ Core Guidelines, RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  possession et nettoyage ; ce principe ne prouve pas la fermeture FFM.
- [Oracle Java 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  et [MemorySegment](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html) :
  confinement et bornes spatiales/temporelles. La portée invalidée ne
  protège pas contre un hôte forgeant volontairement un alias non sûr
  avec les opérations FFM restreintes.
- [Google AIP-180](https://google.aip.dev/180) : surcharges et préservation
  des anciennes sémantiques ; ses règles protobuf ne démontrent pas l'ABI C.

La réservation du tableau a aussi été confrontée au
[source OpenJDK 25 d'ArrayList](https://raw.githubusercontent.com/openjdk/jdk/jdk-25-ga/src/java.base/share/classes/java/util/ArrayList.java).
Il appartient au même écosystème que la documentation Oracle et ne
compte pas comme une quatrième source indépendante.

L'[injection dans le suivi](#java-following-registry) est maintenant raccordée.
Les [phases physiques locales](#java-registered-steering-phases) sont
raccordées séparément. Le résultat de composition reste une préférence,
sans publication de mouvement. [Contrat](kernel.md#java-steering-registry),
[preuves ciblées](build.md#java-steering-registry).

<a id="java-following-registry"></a>
## Registre Java retenu par le suivi — T172 P38b.3a

U25 exige d'utiliser les extensions jusque dans les commandes physiques,
pas seulement dans les préférences isolées. `PathFollowing.Request`
ajoute une sélection optionnelle de registre et `usingRegistry`, copie
immuable. Les constructeurs à six et sept arguments restent disponibles.
Le record gagne toutefois un composant : les usages de réflexion ou de
record patterns à arité fixe doivent s'adapter. ABI C 11 inchangé.

`FollowingWire.admit` emprunte la sélection explicite et appelle le
transport natif existant, sans nouveau moteur. Sur le bit committed,
`NativePlan` adopte ensemble la source et le registre avant tout décodage
Java susceptible d'échouer. Sur refus, il garde les anciennes racines.
Le candidat non publié ferme seulement ses stubs techniques ; ni le
plan ni la source ne ferment le registre partagé du consommateur.

Chaque appel protégé du plan utilise le `Borrow` du registre existant,
remet sa cause à zéro et la consulte avant de libérer cette portée.
L'emprunt précède l'effacement des diagnostics : une réentrée d'un
autre plan sur le même registre ne peut effacer l'erreur active. Une
admission au même registre réutilise cette portée ; un candidat différent
est emprunté séparément jusqu'au retour C. Les erreurs des callbacks
hôtes continuent de passer par le sink du plan. Aucun registre ambiant,
thread-local de sélection ou graphe de sinks n'est ajouté.

Le réancrage ne retire pas l'ancienne politique : C la conserve jusqu'à
la nouvelle admission. Une admission de session sans suivi autorisée
retire aussi les deux racines Java par le même helper, après le bit C
et avant décodage. Un programme de suivi requis conserve son refus de
cette admission ; aucun contournement de sa physique. Il n'est pas
nécessaire de tolérer un handle fermé encore employé comme dépendance.
Une sélection explicite fermée reste une erreur. Après destruction C
du plan, les racines Java sont retirées et la fermeture du registre
devient possible quand aucun autre plan ne le retient.

Les références retenues prennent O(1) de stockage par plan ; un appel
ajoute O(1) de contrôle temporaire. L'admission peut tenir à la fois
l'ancien et le nouveau registre sous ces mêmes limites fixes. VM,
stubs, transfert de permissions et calculs hôtes gardent leurs coûts
distincts ; aucun gain de performance mesuré n'est annoncé.

Alternatives écartées : registre/stub global (sélection implicite et
causes croisées), sinks hôtes chaînés et mutables (nouvelle dépendance
transverse), fermeture du registre avec chaque plan (interdit son
partage), capture par recette (mélange données et fonctions), retrait
dès réparation (la politique native n'est pas encore remplacée).
Sources indépendantes relues avant l'implémentation :

- [Core Guidelines, RAII et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  portée des emprunts et possession explicite, sans démontrer le protocole C.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  les upcalls restent valides pendant tout usage natif ; confinement et
  exceptions doivent être vérifiés au raccord.
- [Google AIP-180](https://google.aip.dev/180) : préserver les anciennes
  surcharges et sémantiques ; ses règles protobuf ne prouvent ni l'ABI
  C ni la compatibilité des record patterns.

Le partage Java est séquentiel sur le thread propriétaire, sans promesse
d'appels concurrents depuis plusieurs threads. Les mêmes fonctions C++
et l'unique autorité native produisent les commandes et valident les
reçus. Les [phases physiques locales](#java-registered-steering-phases)
sont qualifiées dans un raccord distinct.
[Contrat](kernel.md#java-following-registry), [preuves](build.md#java-following-registry).


<a id="c-registered-steering-phases"></a>
## Registre explicite des phases physiques C — T172 P38b.3b

Raccord historique retiré en [C50](build.md#steering-program-phase-c-abi-retirement).
Les parcours de programme et de registre explicite sont exercés sur le paquet JNI.

U25 demande de substituer les fonctions de steering natives dans les mêmes
services physiques. Les deux helpers de steering_phase.cpp reçoivent maintenant
le registre explicite ; préparation/continuation sous profil les réutilisent.
Le calcul demeure dans NavigationBuilder::prepareSteeringPhase. Les entrées
historiques choisissent toujours le registre intégré.

RgnSteeringPhaseIntent rassemble huit pointeurs empruntés : registre,
recette/programme optionnels, composition/sélection/gardes ou source, réponses
fixes optionnelles. Quatre entrées additives couvrent ouvrir/continuer,
seul/sous profil. Exactement un intent est requis ; le programme explicite
n'est accepté qu'à l'ouverture autonome avec source. Une recette exige des
observations directes. Profils et continuations conservent leurs choix physiques.
Les réponses standalone sans programme sont limitées au spring existant.

La phase préparée conserve les valeurs et le modèle, pas le registre : son
emprunt couvre l'opération complète uniquement. Fermer le registre après ce
calcul ne détruit pas l'exécution ; la continuation choisit de nouveau ses
fonctions. Cette portée diffère du suivi admis, qui retient sa politique.
Réentrance refusée avant de toucher les inputs/outputs ; confinement,
quotas d'origine et autorité observée restent ceux des propriétaires existants.
L'adaptation de ces vues est O(1), hors clés/données, calcul et physique.

Alternatives écartées : wrappers par mode (matrice de surface), registre
ambiant (choix caché), registre capturé durablement par phase (dépendance
inutile), combinaison de deux inputs physiques dans une seule signature
(préconditions peu lisibles). Aucune promesse de gain mesuré. ABI 11 conserve
ses anciens records et signatures ; le nouveau record ne les agrandit pas.

Trois sources indépendantes relues avant implémentation :

- [C++ Core Guidelines, R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  emprunt borné par les opérations, sans prouver le protocole d'exécution.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  correspondance ABI et stubs vivants durant tout usage natif ; le raccord
  de façade Java reste à qualifier séparément du contrat C.
- [Google AIP-180](https://google.aip.dev/180) : distinguer compatibilités
  source, transport et sémantique. Ses exemples réseau ne prouvent pas l'ABI C.

[Contrat](kernel.md#c-registered-steering-phases),
[preuves ciblées](build.md#c-registered-steering-phases).


<a id="java-registered-steering-phases"></a>
## Façade Java des phases enregistrées — T172 P38b.3b

U25 conserve les vrais services C++ derrière les compositions. Request,
ProfileRequest, NextPhase et ProfileNextPhase ajoutent Optional<SteeringRegistry>
et usingRegistry, avec anciens constructeurs conservés. withIntent/withResponses
préservent le choix. Les terminaux de recette/programme/profil ne changent pas.
Une sélection explicite fermée échoue ; l'absence garde les fonctions intégrées.
Limite source : l'arité des record patterns change, même si les anciens appels
de constructeurs restent disponibles. RGN n'est pas une release SDK stable.

NativeSteeringPhase emprunte NativeSteeringRegistry.Borrow durant encodage,
appel C, récupération des causes et décodage/publication Java. Il ne garde
aucune racine de registre sur l'exécution. Une continuation sélectionne ses
fonctions explicitement et consomme le grant retenu. Le nouveau record C est
généré par jextract ; aucun mode, algorithme, resolver physique ou protocole
de reçus n'est recopié en Java. Les causes d'acquisition et calcul rejoignent
le sink existant ; elles sont remises à zéro seulement après emprunt réussi.

L'adaptation de sélection est O(1) temporaire, hors données encodées, objets
VM/stubs, calculs hôtes et physique. Les allocations scratch du callback sont
soumises au quota natif et expirent à son retour ; la VM garde son périmètre.
Alternatives : surcharges de chaque terminal (matrice), registre stocké sur
la phase (durée inutile), wrapper récursif d'intent (mélange fonctions/données).
Le choix optionnel suit celui de PathFollowing sans en copier la rétention.

Trois sources indépendantes relues avant code :
[C++ Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
pour la portée de l'emprunt,
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour la durée des upcalls et les exceptions à contenir,
[Google AIP-180](https://google.aip.dev/180) pour distinguer compatibilités.
La troisième source traite surtout de transport réseau : analogie de méthode,
pas preuve de compatibilité binaire des records. Les sources ne prouvent pas
la sûreté physique, qualifiée par les tests ciblés.
[Contrat](kernel.md#java-registered-steering-phases),
[preuves et limites](build.md#java-registered-steering-phases).


<a id="static-search-query-transport"></a>
## Contrat commun de requête statique C — T172 P39.1

U05/U25 demandent de vrais solveurs enregistrables, pas seulement une
heuristique configurable. L'inventaire relève SearchFactory/SearchQuery d'une
part et IncrementalSearchFactory/IncrementalSearchSession d'autre part.
Le transport doit préserver leurs états et cycles de vie distincts.

Première fondation : RgnSearchQuery possède le SearchQuery natif, le WorkBudget
original, un adaptateur SearchSpace, la ressource de staging des sorties et
son thread. La description de source C et ses callbacks sont copiés ; userdata
et les stubs éventuels restent empruntés jusqu'à la fermeture. L'ouverture
choisit une clé bornée dans le registre intégré existant, puis publie le
query sans lancer son evaluate/expand. Aucun algorithme, graphe, plan de
navigation ou autorité de mouvement n'est ajouté au transport.

Avancer, annuler, lire le rapport et copier le chemin utilisent ces mêmes
objets. Les codes fermés préservent états/frontière/mémoire/travail et les
refus de source ; des static_assert protègent chaque correspondance. Ces
enums ne constituent pas un catalogue de stratégies extensibles. ABI 11
conserve ses anciens records ; les nouveaux types et symboles sont additifs.

La source fournit revision, evaluate, expand et exhaustion. Les deux
métadonnées sont constantes et non lançables comme recherches. Un jeton
synchronise émission dans le sink natif, crédits et scratch du callback.
L'arena de scratch s'appuie sur la ressource bornée du solveur et meurt au
retour du callback. Un épuisement ignoré reste refusé. Pas de graphe ou
collecteur de voisins supplémentaire. Ready après expand promet une
énumération complète ; une source partielle refuse MissingData plutôt que
prouver NoPath. Le callback reste coopératif : aucun cap de temps mural.

La sortie est copiée d'abord par SearchQuery puis convertie seulement après
succès complet. Un plafond maximumOutputBytes borne le staging distinct du
workspace. Pour P étapes, O(P) temps et O(P) temporaire ; pour K octets de clé,
O(K) setup. Métadonnées de vue O(1), hors contention du générateur de jetons.
Calculs et données hôtes, VM, allocations
techniques et contrôleurs fixes restent des périmètres séparés. Aucun gain
mesuré annoncé. La copie conserve le grant initial, sans retry ni croissance.

Alternatives écartées : callback de score assimilé à un solveur complet,
A* Java dupliqué, graphe copié par requête, second runner de navigation,
vtable de factory avant d'avoir un résultat/source transportables. La
fondation n'exposait pas les factories personnalisées ni leurs sources
natives empruntées : elles sont raccordées dans le [lot suivant](#static-search-registry-transport).
La façade Java reste une obligation ouverte.

Quatre sources indépendantes relues avant code :

- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  objet de solveur, problème distinct et continuation sur problème inchangé ;
  les planners continus ne prouvent pas nos contrats d'IDs/coûts discrets.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  graphe, heuristique, visiteurs et poids non négatifs ; aucun code repris.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI et stubs valides pendant tout usage, exceptions contenues.
- [Koenig, Likhachev et Furcy, LPA*](https://idm-lab.org/bib/abstracts/Koen04a.html) :
  réutilisation d'état entre problèmes proches ; justifie de ne pas rabattre
  la réparation incrémentale sur une recherche statique relancée.

[Entrées et limites](kernel.md#static-search-query-transport),
[qualification](build.md#static-search-query-transport).


<a id="static-search-registry-transport"></a>
## Factories de recherche complètes en C — T172 P39.2

U05/U25 imposent de substituer un solveur complet dans le même SearchRegistry,
pas de renommer une heuristique en factory. Le registre C possède le registre
natif, ses clés immuables, un grant de setup et la durée de vie de ses callbacks.
Un SearchFactory natif produit AlgorithmQuery, adaptateur de SearchQuery :
create, advance, copy, cancel et destroy sont des opérations distinctes.
Aucun A*/Dijkstra ni graphe n'est recopié dans le transport.

create/advance fournissent des snapshots de rapport. report() noexcept lit
uniquement le cache natif, sans upcall VM. Les états déjà préparés ou une
solution réellement calculée pendant create sont visibles. Ready depuis
OpenWithRegistry signifie owner publié, pas forcément recherche réussie :
le rapport peut aussi porter un refus terminal de create. Un userdata partiel
nonnull est détruit même après exception/refus. Chaque requête possède son
contexte ; les fonctions sont copiées et leurs racines restent retenues.

Le même owner RgnSearchQuery ouvre les modes intégrés ou une clé personnalisée
par rgnSearchOpenWithRegistry. Une référence partagée au registre couvre son
usage et les requêtes d'extension comptent leur propre détention. La fermeture
C refuse AuthorityUnresolved tant qu'un consommateur reste vivant. Aucun
registre ambiant. Une factory C++ native peut toujours transférer/partager ce
qu'elle garde ; le transport C protège les stubs jusqu'à leur dernière utilisation.

Les helpers evaluate/expand/exhaustion empruntent le SearchSpace natif par jeton.
Les scopes de crédits/scratch du socle direct sont partagés. Le consommateur
reçoit un jeton distinct, sans source récursive, avec accès au même workspace.
Pas de table de voisins ni copie du graphe. Une avance ne peut pas dépasser
sa tranche d'expansions. Source/refus/révision et erreurs ignorées restent latched.
Un payload refusé n'est pas relu comme une heuristique valide.
Le jeton d'algorithme et son scratch sont retirés au retour du callback,
avant les vérifications natives susceptibles de rappeler des métadonnées hôtes.
Le contrôle du but utilise un emprunt interne distinct ; exhaustion protège
également la source contre une entrée récursive.

Le workspace monotone est propre à la requête et borné par maximumBytes ; le
scratch local et le staging du wrapper partagent ce plafond. Ses blocs vivent
jusqu'après destroy ; réutiliser les allocations, sans free individuel ni
renouvellement. Le staging du propriétaire C conserve son cap de sortie distinct.
Les contrôleurs fixes, entrées de registre, metadata d'allocateur et VM/hôte
restent des périmètres séparés. Les tailles de contrôleurs publiées ne sont pas
un RSS total. Le compteur interne staleEntries est fourni cumulativement par
l'extension ; travail, source, expansions, émissions et mémoire sont natifs.

Métadonnées O(1), hors contention de génération du jeton et coûts hôtes.
Énumérer D voisins : O(D) temps, aucun stockage de voisins dans l'adaptateur.
Copier P étapes : O(P) temps et staging borné O(P), plus copie hôte et évaluation
du but. N factories/K octets de clés : O(N+K) stockage standard, lookup hash
moyen O(K), pire O((N+R)*K) pour R modes intégrés fixes. Aucun gain mesuré annoncé.
Le wrapper vérifie statuts, révision, bornes états/file, coût fini, forme du
chemin et but terminal ; il ne prouve pas l'optimalité ni chaque arc arbitraire.
La source/coûts restent un contrat et l'admission physique native reste obligatoire.

destroy est nonthrowing. Une violation C++ est contenue et incrémente
retirementFailures, lisible avant fermeture du registre, sans rejouer une
destruction déjà partielle. Le binding VM devra contenir aussi ses exceptions
et garder sa cause après publication de la fermeture native.

Alternatives écartées : plugin C++ binaire lié au compilateur, callback de score
incomplet, rapport VM dans noexcept, mémoire opaque supposée gratuite, graphe
copié ou registre global. Trois sources indépendantes relues avant code :
[OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html)
pour objet/problème et terminaison,
[Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html)
pour les rôles source/heuristique/visiteur,
[Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour ABI, exceptions et durée des upcalls. Ces sources ne prouvent pas notre
protocole ; à la revue, le [draft C++ monotonic_buffer_resource](https://eel.is/c++draft/mem.res.monotonic.buffer)
confirme la libération groupée et l'absence de free individuel. Aucun code repris.
[Contrat](kernel.md#static-search-registry-transport),
[preuves et limites](build.md#static-search-registry-transport).

<a id="navigation-search-registry"></a>
## Registre statique capturé et clés de profil — T172 P39.3

U05/U25 demandent les stratégies extensibles dans les mêmes chaînes natives
et bindings. L'ouverture directe C des factories ne suffisait pas : le helper
de capture installait toujours les modes intégrés, et les sections de profil
convertissaient seulement un enum. Le builder C++ possédait déjà les contrats
nécessaires. Aucun nouveau moteur ou résolveur n'est ajouté.

Les trois créations additives Ground/Volume/Composition WithSearchRegistry
acquièrent shareRegistry avant leur garde d'entrée, puis délèguent aux mêmes
helpers de préparation/capture. Le contexte conserve l'alias partagé au vrai
SearchRegistry ; demandes et plans conservent leurs propriétaires existants.
Le registre refuse sa fermeture tant qu'il reste retenu. Les anciennes entrées
gardent les modes intégrés. Pas de copie du graphe ou du registre par agent.

RgnNavigationProfileComposition.search portait déjà une clé extensible : son
raccord routing().search est conservé. AssembleWithSearchKeys ajoute seulement
les deux rôles common/profile, et ResolveSectionsWithSearchKey le rôle request,
dans le lecteur de sections canonique. Descripteurs, caps de clé, crédits,
provenance et permissions continuent d'appartenir à leur couche. Enum et clé
simultanés sont refusés ; une clé n'est pas un bloc incremental. Le droit
externe STRATEGY est vérifié avant la lecture d'une surcharge. La résolution
statique conserve la stratégie de réparation distincte. Les profils possèdent
des valeurs, jamais les fonctions d'un solveur. Une clé inconnue ne sélectionne
pas un autre algorithme.

Les entrées restent additives sous ABI 11 : aucun ancien record n'est agrandi.
Alternatives rejetées : un second format de profil, un registre global, un
registre capturé dans le profil, mutation du contexte ou enum par extension.
Partager la sélection est O(1), hors allocation et destruction du dernier
owner ; copier K octets de clé est O(K) temps/stockage sous caps. Ce ne sont
ni un quota mémoire total ni un gain CPU mesuré.

Le premier parcours mixte a révélé une faute de la garde commune : une garde
interne retirait le booléen de l'appel extérieur. CallGuard conserve maintenant
son état précédent et le restaure au destructeur, avec copie interdite.
L'appel public réentrant reste refusé ; les scopes internes imbriqués ne
confèrent aucune permission. O(1) temps et stockage par scope, sans compteur
à borner ni allocation. Retirer les gardes du registre aurait affaibli ses
utilisations directes. La même assertion de refus dans le validateur du
parcours mixte couvre désormais cette imbrication réelle.

Sources indépendantes relues : [Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
pour les propriétaires/scopes RAII,
[Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour les durées des upcalls et leurs appels natifs imbriqués,
[Google AIP-180](https://google.aip.dev/180) pour distinguer compatibilités de
source, transport et sémantique (analogie réseau, pas une preuve d'ABI C).
La correction de garde utilise aussi le principe de restauration et de
non-copie des [Boost.IO State Savers](https://www.boost.org/doc/libs/latest/libs/io/doc/html/io.html),
sans dépendance Boost ni reprise de code. Ces sources motivent les choix ;
les tests C doivent prouver les propriétaires et commandes physiques réels.

Le passage du test de contexte à C++ requiert le runtime du compilateur pour
son exécutable. Une relance CTest sans PATH MinGW s'est bloquée au chargement ;
objdump confirme ses imports libgcc_s_seh-1.dll et libstdc++-6.dll. Les tests
Windows/MinGW reçoivent désormais le répertoire du compilateur configuré via
ENVIRONMENT_MODIFICATION. Pas de modification du PATH utilisateur, de copie
de DLL ou de liaison statique supplémentaire par exécutable. Cette règle
concerne CTest ; un lancement direct garde le contrat de son lanceur. Sources
indépendantes : [CMake 3.23](https://cmake.org/cmake/help/v3.23/prop_test/ENVIRONMENT_MODIFICATION.html),
[Microsoft DLL search order](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order),
[GCC Link Options](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html).

Limites : le transport ne prouve pas l'optimalité d'une extension arbitraire.
Source, coûts, candidats, validation du corps et admission restent obligatoires.
La façade Java des factories et la réparation personnalisée demeurent ouvertes.
[Contrat](kernel.md#navigation-search-registry),
[qualification ciblée](build.md#navigation-search-registry).

<a id="static-search-ffm"></a>
## Recherche statique : génération FFM complète — T172 P39.4a

U05/U25 imposent les mêmes extensions et quotas natifs en Java. Avant de
composer une façade publique, qualifier les layouts/downcalls/upcalls produits
depuis navigation.h. Les listes jextract existantes sélectionnent les 24 entrées
Search* et leurs choix de contexte/clés de profil, les records et les dix types
de callback. Les statuts sont des ensembles fermés du header ; les stratégies
restent des clés extensibles. L'ABI 11 et les fonctions natives ne changent pas.

Les sources générées restent sous build, produites par l'outil jextract/JDK 25
local. Le fichier d'arguments existant reste borné par son cap public. Pas de
layout, FunctionDescriptor, lookup de symbole ou wrapper natif écrit à la main.
Alternatives écartées : générer tout le header sans sélection (surface/stockage
plus grands), maintenir une FFI manuelle (second contrat), construire une façade
sur un protocole non vérifié. Pour S symboles, O(S) arguments de génération sous
plafond ; aucune optimisation runtime ni taille mémoire globale revendiquée.

Le banc fournit un graphe depuis Java et appelle les vrais A*/Dijkstra natifs.
Sa factory personnalisée est un témoin de protocole limité à un arc entre une
racine non-but et un but ; elle refuse les graphes plus généraux. Elle ne copie
pas de solveur Java. Le query state opaque vit dans le workspace natif et les
stubs dans les arenas du banc, fermées après la destruction native. Aucun état
de query dans un registre global VM. Les exceptions des upcalls sont contenues
et leur cause reste observable. Le protocole conserve les jetons synchrones,
scratch/workspace et crédits d'origine, la copie atomique et les refus natifs.

Une première compilation n'avait pas inclus le nouveau banc dans contractSources,
liste explicite du source set : un lancement JVM l'a détecté. L'entrée est ajoutée
avec les cinq tâches et leur dépendance dans check, puis recompilée et exécutée.
Le premier scénario de factory tentait aussi volontairement une réentrée de
source depuis le consommateur : le refus invalide correctement le calcul.
Ce cas négatif est séparé du scénario réussi, sans modifier le contrôle natif.

Sources relues avant code : [OpenJDK jextract Guide](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)
pour génération/sélection/stubs ;
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour ABI, arenas, upcalls et exceptions. Ces deux références du même écosystème
ne comptent pas comme deux travaux indépendants. Les deux autres travaux sont
[OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html)
pour séparer problème, état et terminaison, et
[Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html)
pour graphe/coût/heuristique/visiteur. Aucun ne prouve notre ABI ; le guide courant
n'est pas une promesse d'API pour tout futur jextract. L'outil local 25 et les
tests sur les deux OS portent cette preuve ciblée. Aucun code externe repris.

La façade publique typée et la rétention Java du registre dans les contextes
restent à réaliser. Les appels de créateurs/couches à arguments invalides
vérifient leur liaison, sans qualifier un parcours physique Java enregistré.
[Contrat et limites](kernel.md#static-search-ffm),
[qualification](build.md#static-search-ffm).

<a id="public-static-query"></a>
## Source et recherche statique typées Java — T172 P39.4b.1

U05/U25 demandent le contrôle natif depuis Java. SearchSpace et SearchQuery
reprennent les rôles des headers C++ : source discrète hôte avec révision,
évaluation, voisins et complétude ; query possédé avec lecture, tranches,
annulation, copie et fermeture explicites. Les DTOs publics restent dans
navigation/search, les conversions dans transport/search et l'owner dans
runtime/search. SearchWire conserve ses anciens raccourcis d'enums et ajoute
les conversions de valeurs, sans nouvelle recherche ni dépendance au steering.

Le statut d'opération et la phase native sont distincts. Un refus Java de
transport avant entrée préserve le snapshot, les crédits et la phase native.
Les IDs/actions passent par leurs bits long, y compris négatifs et zéro ; les
coûts/priorités gardent le sens C++. READY d'exhaustion permet NoPath uniquement
dans le modèle discret déclaré. Les heuristiques et coûts restent validés
nativement ; MissingData ne transforme pas un NaN inapplicable en mauvaise
heuristique. La clé extensible String est copiée en UTF-8 borné, sans tableau
intermédiaire. Cette entrée utilise le registre intégré ; elle ne simule pas
une factory publique personnalisée encore absente.

Request sépare les limites états/file/octets, grant initial, taille de clé,
staging natif, wire Java, bytes visités d'évaluation/expansion et nombre d'étapes
copiables. Aucun défaut comportemental caché. La mémoire de métadonnées de
révision constante est chargée au setup ; les stubs/objets VM/metadata des arenas
ne sont pas un quota d'octets natifs. Les refus de wire ignorés dans un callback
restent latched à son retour. Les refus scratch/crédits restent natifs.

Une arena confinée par callback borne Context/Sink et leurs segments scratch.
Ses deux slots scalaires et son slot de transition sont réutilisés ; pas
d'arena ni de liste de voisins par transition. Les stubs et la source restent
vivants jusqu'après la destruction C. Après close réussi, la source est libérée
de l'owner Java ; seule la cause d'échec conservée peut subsister. Le mauvais
thread et la réentrance refusent avant de libérer quoi que ce soit. Les exceptions
VM restent contenues, y compris les métadonnées : une révision nulle est renvoyée
au refus natif, et sa cause est conservée. Cette cause reste lisible après close.

La copie vérifie caps et réserve la liste privée avant le débit natif. Elle
publie seulement après toutes les conversions, via une vue non modifiable sur
la liste privée qui ne sera plus mutée ; aucune seconde copie du tableau Java.
O(P) temps/stockage pour P étapes, O(1) wrapper, hors VM/allocateur et travail du
solveur. Encoder K caractères coûte O(K), énumérer D voisins O(D) avec O(1) slots
transport. Ce ne sont ni un quota RSS ni une promesse de CPU du solveur.

Alternatives écartées : copier/matérialiser la source par query, n'exposer que
des pointeurs bruts, confondre refus de transport et état du solveur, quota
implicite ou couplage au wire d'une autre famille. Sources indépendantes relues
avant code : [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
et [MemorySegment](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
pour scopes/confinement (un seul écosystème),
[OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html)
pour problème/état/terminaison, et
[Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html)
pour source/coût/heuristique/visiteur. Les headers RGN imposent le contrat réel ;
ces références ne prouvent pas son implémentation ni sa FFI.

Le banc sampled existant reçoit une entrée main ciblée, réutilisant son run,
pour éviter de relancer tout GroundContract comme régression de SearchWire.
Registre/factory publics, rétention dans les contextes et parcours physiques
personnalisés restent ouverts. [Contrat](kernel.md#public-static-query),
[qualification](build.md#public-static-query).

<a id="public-static-registry"></a>
## Registre et factories statiques Java — T172 P39.4b.2a

U05/U25 demandent les extensions des mêmes propriétaires natifs. SearchRegistry
possède le registre C et les arenas de stubs ; SearchAlgorithm décrit factory,
State et snapshots. La variante sélectionnée réutilise NativeSearchQuery,
ses inputs/source/staging/grant et conserve le registre et son diagnostic.
create/advance copient un snapshot dans le cache C ; read n'appelle pas Java.
copy remplit le staging C par un sink séquentiel borné, puis garde la validation
et la publication atomique natives. Aucun solveur intégré n'est recopié en Java.

Chaque définition possède sa HashMap d'états, sous un compteur de slots VM
partagé par le registre. Un bloc du workspace fournit l'identité opaque ; ses
clés stockées restent immuables. Une sonde de lookup réutilisée évite la boxe
d'une adresse à chaque avance/copie/retirement. Callbacks sérialisés et garde
native interdisent la réentrée ; aucun état n'est global. Q états donnent O(Q)
racines, lookup moyen O(1), pire O(Q), hors VM/hôte/allocateur. Croissance à la
demande et relâchement de la table vide ; pas de préallocation au maximumStates.
Le compteur borne le nombre d'états Java, pas leurs octets ni les queries intégrés.

Slot, racines et lease sont préparés avant publication du userdata C. La
factory est appelée ensuite, puis son State est installé avant report. Refus
ou exception après publication laisse C déclencher destroy une fois. Avant
publication, le bridge retire lui-même le slot et son éventuelle entrée.
State.close s'exécute avant fermeture de la lease des alias workspace, puis
C libère le pool. Le retirement de la lease précède la maintenance de table,
pour ne pas laisser un segment vivant sur du stockage C déjà libéré.

SearchCallback/SearchWire sont partagés. Le contexte parent est suspendu
pendant la vue de source ; le consommateur obtient un Workspace sans récursion
de source. Slots techniques et budget wire sont partagés avec le parent. Pas
d'arena systématique par voisin : un consommateur demandant du scratch crée
seulement alors sa propre arena, nécessaire à l'expiration avant retour C.
Le workspace garde la lease de query. Context et sink expirent au retour ;
les refus ignorés de wire ou de ressources natives ne deviennent pas succès.

Les causes sont propres à leur query. Destroy void contient toute exception
VM, la conserve et incrémente un compteur Java séparé de retirementFailures C++.
Aucune nouvelle destruction après échec. Les causes restent inspectables après
fermeture. Capacité du tableau de stubs réservée avant inscription C ; fermeture
native réussie avant libération des stubs. Les queries gardent les racines
jusqu'après les downcalls, avec fences de reachability. Le premier test de close
réentrant a révélé un précontrôle Java de slots qui masquait Reentrant par
AuthorityUnresolved : il est retiré, C garde l'ordre réentrance/thread/rétention.

Alternatives rejetées : états/registre globaux, table préallouée, rapport VM
dans le cache noexcept, segments sans lease, destruction/retry automatique,
ou second owner de query. Sources indépendantes relues avant code :
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
et [Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour scopes/stubs/upcalls (un seul écosystème),
[Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
pour retirement par scope (analogie C++), et
[OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html)
pour problème/état/terminaison distincts. Les headers/tests RGN imposent le
contrat effectif. Aucun gain CPU ni quota heap/RSS complet revendiqué.

Cette unité porte l'entrée directe. La sélection par les contextes/profils,
leurs racines Java et leurs parcours physiques personnalisés restent requis.
[Contrat](kernel.md#public-static-registry), [preuves](build.md#public-static-registry).

<a id="captured-java-search-registry"></a>
## Registre Java dans les contextes capturés — T172 P39.4b.2b

Contexte constaté : les trois créateurs C possèdent déjà leurs alias du registre,
et le plan Java retient sa demande, qui retient son contexte. Ajouter des
surcharges Java sélectionnant SearchRegistry sur Ground/Volume/Composition ;
conserver une racine forte dans NativeNavigationContext jusqu'au destroy C
réussi. Réutiliser les créateurs C WithSearchRegistry, sans copie du registre,
nouvelle table de callbacks ou nouveau propriétaire de plan. La fermeture du
registre reste décidée par le C (réentrance avant dépendants vivants).

Chaque ouverture emprunte le registre et crée son Diagnostic avant l'appel C.
Un HostCallbacks propre au plan consulte ce Diagnostic en plus de ses erreurs
hôtes et de celles des callbacks capturés. Ses resets n'effacent pas la cause
terminale de la query ; un autre plan reçoit un autre Diagnostic. La session
réutilise exactement ce mécanisme, même si son solveur incrémental ne consomme
pas la factory statique. Coût technique : O(1) racines par contexte/plan et
profondeur fixe de consultation des erreurs ; calculs/VM/stubs restent séparés.

Premier essai ciblé : les trajets intégrés passent ; le test create rappelle
que SearchRegistry::create publie un objet query dont le snapshot peut déjà
être en échec. Le plan est initialement planning et propage cet état au premier
advance (navigation.cpp, create puis Plan::advance). Ne pas confondre cela avec
une création différée. Les tests observent donc aussi ce premier advance.
Le plan conserve registre et Diagnostic et emprunte ce même couple pendant ses
opérations natives, comme pour son registre de suivi : callbacks d'avance/copie,
retirement et réentrance partagent ainsi le propriétaire sélectionné.
Acquérir les deux emprunts avant de réinitialiser les erreurs, et libérer le
premier si le second est refusé.

Alternatives écartées : recopier les factories par agent (mémoire et états
divergents), cause globale du registre (contamination entre queries), attacher
les stubs aux profils (valeurs transformées en propriétaires de callbacks),
retirement par GC (durée native non maîtrisée). Un registre explicitement null
est une erreur ; les anciennes surcharges gardent les modes intégrés.

Audit de composition : SearchRegistry::create C++ accepte source/work/ressource
et permet un décorateur du solveur natif. SearchAlgorithm.Context Java ne
fournit pas encore cette délégation ; le downcall public SearchQuery.open
depuis l'upcall est à juste titre refusé par CallGuard. Ne pas modifier cette
garde. Le service de délégation reste à concevoir/implémenter après ce raccord
de durée ; aucune fixture à un arc ni parcours avec solveur intégré ne ferme
les parcours physiques avec factory Java personnalisée.

Sources primaires relues le 11 novembre (trois travaux indépendants) :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour durée des stubs et confinement des upcalls (aucune exception VM sortante) ;
[C++ Core Guidelines R.1/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
pour propriété RAII et partage explicite (analogie, pas preuve du GC Java) ;
[OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html)
pour problème partagé/état de solveur/clear séparés (pas une prescription ABI).
L'isolement des diagnostics et la composition des owners sont nos choix déduits
de ces contraintes ; ces sources ne prouvent pas notre implémentation.


[Contrat](kernel.md#captured-java-search-registry), [validation ciblée](build.md#captured-java-search-registry).

<a id="native-search-delegation"></a>
## Délégation bornée des recherches — T172 P39.4b.2c

Le transport du registre sélectionné possède une création additive WithDelegation
avec maximumQueries, maximumDepth et maximumKeyBytes explicites. L'ancien
Create conserve zéro délégation. La factory pourra créer/lire/avancer/copier/
annuler un enfant par son token courant, dans le même SearchRegistry (modes
intégrés ET personnalisés). Pas de second Open public ni garde affaiblie.

AlgorithmQuery possède les enfants jusqu'à son retirement. IDs de borrowToken
uniques, vérifiés dans le propriétaire, jamais pointeurs hôtes ni IDs réutilisés.
Les limites nombre/profondeur appartiennent à la racine et couvrent tout l'arbre ;
la profondeur est transmise seulement pendant create par une frame RAII interne.
Les enfants partagent exactement SearchSpace et WorkBudget. Leurs ressources PMR
remontent au QuotaResource parent, sans nouvelle enveloppe globale. Chaque enfant
reçoit des caps explicites <= ceux du parent ; les réservations de capacités
états/file des frères sont disjointes et ne sont pas renouvelées par cancel.
Les rapports hôtes doivent couvrir au moins les états/files des enfants encore
possédés ; la mémoire native et les compteurs de travail restent autoritatifs.
Les contrôles hors PMR restent séparés et sont bornés par maximumQueries.

Un composant SearchDelegation privé, membre du seul AlgorithmQuery, regroupe
les enfants et leurs services dans search_delegation.h/.cpp : responsabilité
distincte du registre, pointeur de scope typé, pas un second owner public.
Une liste PMR évite l'invalidation des owners pendant croissance ; Q enfants :
O(Q) recherche de handle et O(Q) stockage des contrôles de liste sous quota,
aucune table globale. Les agrégats états/file/contrôles sont mis à jour aux
mutations pour garder report et sa validation en O(1), sans callback hôte.
Les capacités sont réservées explicitement à create ;
pas de rééquilibrage implicite d'un portfolio. Les enfants sont détruits après
State.destroy parent, avant son workspace ; pas de destruction manuelle d'un
handle pendant qu'un State hôte peut encore le référencer. Copie avec staging
PMR et publication atomique. Les statistiques de visites/expansions sont
propagées par différences, l'avance cumulée reste sous la tranche parent.
La frame transmet aussi la tranche d'expansions restante aux factories
initialisées pendant une avance : un create eager ne peut contourner la tranche.
La copie ne crée pas d'enfant et n'autorise aucune expansion ; c'est une
restitution bornée, pas une seconde recherche. Ces invariants structurels ne
renouvellent pas les quotas publics. Les refus de ressources, état/clé invalide,
profondeur et révision sont latched
sur le scope parent même si le callback ignore le code. Un enfant noPath ou
cancelled ne force pas une annulation de toute la composition.

Alternatives écartées : limiter les enfants aux builtins (composabilité moindre),
réouvrir une requête publique (réentrance/grants/owners concurrents), état global
ou handles libres (durées non vérifiables), partager seulement les plafonds sans
ressource/budget communs (multiplication des ressources), partition dynamique
des capacités (changement transversal du noyau best-first injustifié ici).
Limites assumées : sérialisation, nombre/profondeur et partition explicites,
coûts hôtes/VM hors PMR, pas de parallélisme de portfolios, ni promesse de parité
avec tout code C++ arbitraire. La façade Java et les parcours restent requis.

Sources primaires relues le 11 novembre (quatre travaux indépendants) :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(upcalls confinés et exceptions contenues),
[Core Guidelines R.1/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriété RAII explicite),
[OMPL AnytimePathShortening](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1AnytimePathShortening.html)
(composition de planners réels partageant le problème ; ses threads/budgets ne
sont pas notre modèle), [draft C++ memory_resource](https://eel.is/c++draft/mem.res.class)
(délégation d'allocation/désallocation). Les quotas, tokens et partitions sont
nos choix déduits ; ces textes ne prouvent ni notre protocole ni ses bornes.


[Contrat](kernel.md#native-search-delegation), [preuves ciblées](build.md#native-search-delegation).

<a id="java-search-delegation"></a>
## Façade Java des recherches déléguées — T172 P39.4b.2d

Ajouter SearchRegistry.create(Limits, DelegationLimits) : trois limites natives
explicites (créations/profondeur/clé). Garder create(Limits) désactivé, les slots
VM séparés et le même NativeSearchRegistry. Générer six fonctions et un record,
sans nouvel ABI ni remplacement du transport existant.

SearchAlgorithm.Context.delegate(key, limits) produit une vue Delegate, pas un
State/AutoCloseable. C possède l'enfant jusqu'au retirement parent ; State.cancel
et close n'ont pas de token et ne doivent pas inventer un free. La vue expose
snapshot immuable déjà obtenu, read/advance/copy/cancel sous le Context actif du
même Entry. L'identité Entry, son thread et sa lease refusent vues/contextes
étrangers ou expirés ; un snapshot de valeurs peut être retenu après retirement.
Les upcalls imbriqués suspendent le contexte Java parent via pause/resume avant
le downcall. Les enfants personnalisés consomment les slots VM du registre et
partagent le diagnostic de la query racine, sans contaminer une autre query.
NativeSearchQuery emprunte lui aussi le même registre/Diagnostic pendant ses
opérations (déjà le cas de NativePlan), car un enfant peut être créé à advance.
Acquisition dans la frontière de refus existante : une réentrée inter-query
rend le rapport Reentrant sans perdre le snapshot ni changer le diagnostic.

Les slots report/id/count/limits sont réutilisés dans le callback ; chaque
visite et buffer est chargée au Payload existant. Clés UTF-8 bornées avant
allocation. Copie C complète vers staging borné avant émission au PathSink ;
aucune expansion/création en copie. Un sink qui interrompt arrête l'émission ;
la publication finale reste celle du parent C. Un flag de sérialisation reste
acquis jusqu'à la fin de l'émission au sink, pas seulement pendant le downcall :
la garde C ne couvre pas cette conversion Java après retour. Une copie imbriquée
ne peut donc écraser le buffer réutilisé ; allouer un nouveau buffer par réentrée
ajouterait rétention et récursion. Les refus de wire demeurent
latched même si le host les ignore. O(1) contrôles par vue/callback ; O(P) staging
et DTO pour P pas, hors VM/hôte et calculs natifs déjà bornés par C. Pas de graphe,
ranking, budget ni algorithme Java supplémentaire.

Alternatives écartées : faire de Delegate un State propriétaire (cancel/close
sans token, durées ambiguës), rouvrir SearchQuery (réentrance/nouveaux grants),
regroupement global des vues (rétention/confinement), recopier A*/Dijkstra en
Java pour les tests. La vue est interne à une query : pas de partage entre
parents, de parallélisme de portfolios ou de promesse d'extensions C++ arbitraires.
Les clés par couche gardent leur qualification propre ; les parcours physiques
de ce lot sont documentés dans les preuves ci-dessous.

Sources primaires relues le 11 novembre, trois travaux indépendants :
[Oracle MemorySegment 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
(bornes temporelles/spatiales, confinement ; avec Linker/Arena un seul écosystème),
[Core Guidelines R.1/R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriété explicite, analogie C++ et non preuve de GC),
[OMPL AnytimePathShortening](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1AnytimePathShortening.html)
(composition de planners existants, pas notre modèle de threads/budget).
Identité Entry, quotas wire et vue empruntée sont nos choix déduits, qualifiés
dans le lot ciblé ci-dessous.


[Contrat](kernel.md#java-search-delegation), [preuves ciblées](build.md#java-search-delegation).

<a id="java-search-layers"></a>
## Clés de recherche Java par couche — T172 P39.4b.2e

U04/U05/U25 demandent les mêmes stratégies extensibles dans les couches commune,
profil et requête, avec configuration immuable, permissions et quotas. Le
registre et les factories déléguées existent déjà ; ce lot expose les entrées
C canoniques au lieu d'ajouter un résolveur Java.

NavigationSections conserve strategy (enum intégré) et ajoute strategyKey
optionnel en dernier composant. L'ancien constructeur à dix composants délègue
avec Optional.empty ; le builder propose strategy(String) et strategy(enum),
chacun remplaçant l'autre. La représentation canonique refuse les deux à la fois.
Ne pas convertir une clé arbitraire en enum ou construire un catalogue Java.
Configuration.strategy et ses origines sont déjà des valeurs copiées depuis C.

NavigationSectionsWire encode les clés via SearchWire.Payload, borné par les
bytes wire restants avant scan/allocation UTF-8. La limite de clé native reste
celle du descripteur de couche/résolution ; une clé hors cap conserve MemoryLimit
natif. Assembler les clés commune/profil avec AssembleWithSearchKeys et tous
les modèles/transferts/domaines/programmes existants ; requête via
ResolveSectionsWithSearchKey. L'ancien chemin reste pour les sections sans clé,
sans nouveau résolveur ni propriétaire de callbacks.

Pour préserver le refus STRATEGY avant lecture d'une clé invalide/surdimensionnée,
NativeNavigationProfile conserve le bit externe écrit au C à sa création, copié
aux snapshots dérivés. Il sert UNIQUEMENT d'indication d'encodage : sans ce bit,
la clé reste un descripteur présent vide ; C refuse via sa politique autoritative
avant de la lire. Aucun droit accordé ou refus décidé par ce cache Java, aucun
second appel/probe ni nouveau grant. Si les contrôles wire eux-mêmes ne tiennent
pas dans leur cap, la prévalidation wire conserve son refus. Les permissions
internes de dérivation du repair ne sont jamais assimilées aux droits externes.

Alternatives écartées : remplacer le type de strategy (rupture des consommateurs),
une classe/interface par clé (catalogue ouvert), recopier la résolution Java,
toujours encoder avant permission (mauvais ordre de refus), probe de résolution
avec seconde tentative (travail/grant ambigu), ajouter un getter C de permission
pour recopier une valeur immuable déjà écrite par le seul owner Java.
La précédence et la physique restent celles du C++ : commune < profil < requête,
choix statique sans remplacement implicite de la stratégie de réparation.

Sources primaires relues le 11 novembre, trois travaux indépendants :
[JLS 25 records](https://docs.oracle.com/javase/specs/jls/se25/html/jls-8.html#jls-8.10)
(composants et constructeurs, pas une preuve de notre compatibilité native),
[Core Guidelines I.6/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i6-prefer-expects-for-expressing-preconditions)
(préconditions/propriété explicites ; analogie pour la frontière Java/C),
[Boost.Program_options](https://www.boost.org/doc/libs/latest/doc/html/program_options/tutorial.html)
(valeurs multi-sources et résolution séparées ; sa précédence n'est pas celle
approuvée pour RGN). Les choix de record, cache d'encodage et codec sont déduits
pour nos contrats ; les tests devront en prouver les effets et limitations.

L'audit des consommateurs a aussi supprimé quatre constructeurs privés de
NativeNavigationProfile qui n'étaient que des relais devenus inutiles. Le même
constructeur reçoit rapports et bit externe. En mode historique, le writer des
sections de profil emprunte maintenant le writer parent : les descripteurs et
clés partagent réellement le cap wire avec le catalogue. Les contrôles externes
historiquement exclus restent distincts ; aucune promesse sur le RSS/VM/hôte.

La dérivation conserve le bit externe sans autoriser les requêtes imbriquées :
le contrat natif validRequestRevisions refuse toujours un profil déjà issu d'une
requête. Les tests le constatent ; aucun contournement ou nouveau grant.
Les clés personnalisées sélectionnent une factory, jamais une autorité. Un
programme de steering configuré exige son admission de suivi ; une admission
brute refusée n'est pas une raison de retirer le programme du test.

[Contrat et usage](kernel.md#java-search-layers),
[preuves ciblées et limites](build.md#java-search-layers).

<a id="incremental-query-transport"></a>
## Sessions incrémentales C et changements partagés — T172 P40a

U05/U07/U25 demandent l'extension incrémentale sous quotas, exposée depuis les
mêmes algorithmes C++. L'audit de P40 constate le registre C++ existant, mais
aucune surface C directe de graphe/session révisable à fournir aux factories.
Le service ci-dessous est une unité de cette migration ; P40 reste ouvert.

Le C reçoit d'abord un vrai service de session incrémentale : description de
RevisableSearchGraph (presence, arcs orientés entrants/sortants, estimate,
revision/exhaustion), SearchChangeSet partagé et session propriétaire native.
Open sélectionne les solveurs intégrés du registre existant ; add/factories,
délégation et raccord dans les chaînes restent les étapes suivantes de P40,
pas des fonctions factices. Le service est consommable en C, sans autorité de
mouvement ; ses tests discrets ne qualifient pas des parcours physiques.

Réutiliser SourceScope et ses services work/scratch/token. Ajouter seulement
un sink d'arcs distinct, sans convertir un arc entrant en mouvement inverse.
Les refus de services restent latched ; metadata invalides/exceptions ne peuvent
produire Found/NoPath. Tous les callbacks et userdata vivent jusqu'à la fin des
sessions qui retiennent leur snapshot ; ils restent owner-thread/non réentrants.
Graphes, batches et grants ne sont pas recopiés par tranche.

Les changements passent par le builder C++ canonique, triés/dédupliqués et
immuables ; l'entrée borne le nombre original, les bytes de conversion et les
bytes du builder séparément. Un handle de batch partage ses données entre
updates et ne garde pas les IDs de l'appelant. La conversion uint64 -> SearchState
emploie une copie bornée plutôt qu'un reinterpret_cast aux durées/type aliasées.
Les omissions de changements sont la responsabilité du publisher, pas vérifiables
sans scan complet du graphe. Pas de scan implicite ni remesh ordinal.

La session possède le WorkBudget de l'épisode accepté. update/reanchor/refresh
créent le candidat explicite et ne remplacent l'ancien grant que sur accepted ;
une prévalidation refusée garde l'ancien état. Les crédits utilisés par le candidat
refusé sont rapportés, jamais réinjectés. Le nouveau snapshot/grant n'est publié
qu'après l'acceptation native. Le rapport reprend les compteurs natifs, sans
addition/reconstitution Java. Copie sous staging borné avant toute écriture ;
petit buffer sans écriture/crédit. Exceptions contenues, refus latched et retraite
avant destruction des grants/upstreams. Read ne fait pas avancer la recherche.

Alternatives écartées : graphe reconstruit depuis SearchSpace (perte des entrants,
IDs et changements), simple enum Java supplémentaire, copie du solveur, graphes
copiés par agent, second propriétaire de session ou conversion non bornée.
Un handle de graphe autonome n'est pas nécessaire à ce premier service : le
snapshot immuable est détenu par shared_ptr à l'intérieur de la session ; la
façade Java devra garder ses upcalls selon ce même owner.

Sources primaires relues le 11 novembre :
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(prédécesseurs/successeurs, réparation ; nos coûts exacts/grants sont plus précis),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/lifetime et exceptions des futurs upcalls),
[Core Guidelines R.1/I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(ownership explicite). Trois travaux indépendants, pas une preuve du transport.
Le lien Boost latest a renvoyé 404 ; aucune décision ne s'appuie sur cette page
non lue. Ces choix sont des déductions adaptées aux contrats T15 approuvés.

Le rapport distingue les compteurs natifs (search.statistics.work, totalWork)
et grantWork, utilisation réelle du grant accepté, incluant sa préparation C.
Un preflight refusé rapporte le travail du candidat sans changer grantWork de
l'épisode courant. Accepted autorise l'adoption de l'épisode, pas une arrivée :
il faut lire current.search.status, avancer puis copier/valider séparément.
Les tailles transportControlBytes sont les sizeof logiques des contrôles, hors
blocs de partage, allocateur et stockage hôte. Les caps natifs ne bornent pas le
RSS complet. Les calculs et les coûts exacts demeurent dans les solveurs natifs.

Une exception imprévue pendant une mutation rend la façade terminale ; elle
conserve ancien grant et candidat tant que le noyau peut encore les emprunter,
jusqu'à destruction de la session. Pas d'inférence sur l'acceptation ni de retry.
Un refus normal du preflight garde sa publication et n'est pas transformé en
exception terminale ; une erreur des metadata du candidat ne contamine pas
l'ancien snapshot. Le coût d'un refus reste observable dans son rapport.

La conversion commune SearchReport -> RgnSearchReport a été extraite du
transport statique pour les deux services. SourceScope possède un sink d'arcs
optionnel ; aucun nouveau système de tokens, scratch ou crédits concurrent.
Le service ne fournit pas encore d'inscription de factory incrémentale C,
de délégation ni de façade Java de cette nouvelle surface.
[Contrat](kernel.md#incremental-query-transport),
[preuves ciblées](build.md#incremental-query-transport).

<a id="incremental-registry-transport"></a>
## Factories incrémentales et délégation C — T172 P40b.1

U05/U07/U25 demandent les mêmes extensions incrémentales en C++ et dans les
bindings, avec vrai calcul natif et ressources explicites. Le service P40a
expose déjà les sessions intégrées. Ce lot compose son registre C++ au moyen
d'un adaptateur de callbacks, sans autre plan/session ni algorithme dupliqué.

Exposer un registre C qui compose IncrementalSearchRegistry, puis des factories
create/advance/mutate/copy/cancel/destroy. report est un snapshot natif cached,
comme le statique ; mutate distingue update/reanchor/refresh et capacités de
start mobile/refresh. Les vues synchrones graphe/batch empruntent SourceScope,
work/scratch/workspace existants ; aucun pointeur natif n'est exporté à Java.
Enregistrement/clé/travail du registre, créations cumulées/profondeur/clé des
enfants et limites d'états/file/bytes sont publics. Aucun algo recopié.

Les enfants ont des IDs opaques locaux, une liste bornée dans le PMR parent,
et le même graph/request/grant. Leurs réservations d'états/file se partitionnent
dans le plafond parent ; tout leur payload/scratch passe par le quota parent.
Le callback a aussi son scratch borné distinct. Les tailles de contrôles et le
stockage VM/hôte restent séparés. La somme des tranches DEMANDÉES aux enfants
est réservée avant appel et bornée par la tranche parent, y compris création
imbriquée. Réserver la demande plutôt que reconstruire les pas depuis expansions
évite d'oublier dirty/anchor/stale ; cela peut sous-utiliser une tranche finie,
sans renouvellement ni compte optimiste. Les arcs restent orientés à l'origine.

Une mutation externe est prévalidée avant callback : état/revisions/ancres,
compatibilité du domaine, batch complet borné et grant explicite. L'état opaque
hôte doit respecter son refus atomique. Si un enfant existant adopte le candidat
ou est détruit, l'opération devient irréversible : un parent qui refuse ensuite
est adopté en échec terminal CallbackFailure, pas annoncé comme rollback. Sur
acceptation, retirer les enfants encore liés à l'ancien grant avant retour ;
sur refus réversible, retirer ceux créés sous le candidat. Sur contradiction,
retirer les enfants incompatibles et publier l'épisode terminal : aucun enfant
ne doit emprunter un grant que le propriétaire C++ peut légitimement détruire.
Cette règle n'ajoute aucun grant et s'applique aux imbrications. Une exception,
un résultat mal formé ou un refus de service ignoré après entrée dans mutate
ne prouvent pas un rollback de l'état opaque : ils adoptent l'épisode terminal.
Un refus normal explicite Ready + Refused garde la garantie forte promise par
le callback. Les enfants portent aussi un numéro d'épisode local, car un
appelant C++ peut réutiliser le même WorkBudget cumulatif : une adresse ne
prouve pas l'adoption. Le snapshot déclare les pas/pops propres cumulatifs par épisode (hors enfants)
et les IDs de batch encore propres en attente. Le pont vérifie les deltas de pas
contre le reste de tranche, additionne les pops propres aux mesures des enfants
et agrège les pending IDs sans overflow. Cela garde visibles les algorithmes
hôtes sans copier leurs calculs ni compter deux fois leurs enfants.
Les contextes d'advance gardent leur tranche locale ;
seuls les constructeurs imbriqués héritent directement de la tranche active. Les callbacks
ne peuvent muter/créer/avancer des enfants depuis copy, ni réentrer leur source.

Copie sous staging PMR borné, validation forme/ancres/coûts et publication
atomique ; ce contrôle ne prouve pas l'optimalité d'une extension ni la physique.
Le registre garde les callbacks jusqu'au retirement ; la session retient son
registre sans cycle (capture faible des factories). Erreurs terminales/cancel et
retirement sont contenus et comptés, sans retry, causes globales ou réouverture.

Alternatives écartées : rouvrir le service C dans la factory (nouveau budget),
laisser vivre un enfant sur l'ancien grant (dangling), garder indéfiniment une
histoire de grants, déduire les pas uniquement des expansions, ne proposer qu'un
alias vers un solveur, ou limiter structurellement chaque parent à un seul enfant.
Les listes/IDs et les règles d'adoption restent un mécanisme privé de l'adaptateur,
pas une nouvelle architecture de plan/session ou de coordination multi-agent.

Sources primaires relues le 11 novembre, trois travaux indépendants :
[Core Guidelines R.1/I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriété et contrats, pas une transaction RGN déjà prouvée),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(upcalls/lifetime/exceptions, un seul écosystème),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(maintien des informations entre recherches, prédécesseurs/successeurs ; pas
notre protocole de grants). Les choix de quotas, réservation de tranche et
commit terminal sont nos déductions à qualifier. La page Boost d'exception
safety a échoué d'accès et ne sert pas de source validée.

DelegateRelease est une opération du propriétaire actif, pas un handle de
session libre : elle retire un enfant, libère ses réservations et invalide son
ID. Une destruction sous l'ancien épisode pendant mutate rend ce changement
irréversible. Le compteur de créations cumulées n'est jamais remboursé. Les
IDs proviennent du même générateur process-wide de tokens, sans collision
entre parents ou réutilisation après destruction. L'upcall de destruction est
appelé une fois, y compris après create partiel ; les erreurs sont contenues,
comptées et font échouer une libération explicite, sans retry.

Les compteurs propres déclarés par une extension sont des obligations de son
implémentation, pas des mesures de CPU : deltas monotones, pops <= pas,
pas <= tranche restante et travail réellement consommé dans le callback,
pending propres <= batch. Les sourceCalls/generated/work sont mesurés par le
pont ; les pops des enfants viennent de leurs rapports natifs. Le pending
agrégé compte les travaux encore portés par les propriétaires, pas la
cardinalité dédupliquée du batch commun. Les additions sont vérifiées.

Réserver les tranches demandées reste conservateur ; une tranche inutilisée
par un enfant n'est pas rendue implicitement au parent. Seuls les constructeurs
imbriqués héritent directement du reste actif. advance/copy/mutate ont leur
propre contexte de tranche, empêchant une double réservation lors d'un advance
appelé depuis un constructeur. L'identité d'épisode distingue l'adoption même
quand le C++ utilise un WorkBudget cumulatif à adresse stable ; le service C
P40a continue de posséder un nouveau candidat explicite par mutation.

La mémoire retenue du parent porte aussi les enfants et leurs temporaires ;
le scratch propre du callback est séparé. Les contrôles standard/refcounts,
stack, userdata et VM ne sont pas un RSS plafonné. Le fournisseur respecte
les IDs sémantiques, les bornes et la complétude ; la forme d'un chemin ne
prouve ni l'optimalité d'une extension ni sa faisabilité physique. Le depth
cap est logique ; les callbacks restent soumis aux ressources de leur hôte.

Les fixtures graphe/session/batch sont partagées dans le support des deux
contrats de test ; aucun calcul de recherche n'y est réimplémenté. Le writer
IncrementalSearchReport est partagé entre service et délégation. Aucun de
ces contrats privés n'est un second moteur ou un nouveau catalogue de valeurs.
[Contrat](kernel.md#incremental-registry-transport),
[preuves et limites](build.md#incremental-registry-transport).

<a id="captured-incremental-registry"></a>
## Sélection des registres de navigation — T172 P40b.2, capture

U05/U07/U25 exigent la même composition extensible dans le builder natif et
ses bindings. RgnNavigationRegistries sélectionne indépendamment search et
repair pour les captures Ground/Volume/composition. Un descripteur absent est
invalide ; chaque champ nul choisit explicitement les intégrés. Les handles
présents sont vérifiés sur leur thread avant la géométrie. Les anciens créateurs
et layouts ABI 11 restent inchangés. Les nouvelles entrées rejoignent les mêmes
helpers et le même NavigationBuilder::search/repair, pas une seconde navigation.

Les shared_ptr aliasés retiennent les registres canoniques et leurs callbacks
pour le contexte, ses requêtes et ses plans. Le protocole existant refuse de
fermer le handle tant que cet emprunt existe : le pointeur userdata C n'est pas
une propriété dont on pourrait inventer la durée de vie. Après destruction des
derniers consommateurs, le handle peut être fermé. Les contrôles de partage
restent distincts des quotas de payload, sans copie par agent. Les profils
restent des valeurs sans callback et la réparation conserve la même autorité.

Alternatives écartées : handle brut retenu, réouverture du service incrémental
direct avec budget indépendant, restauration de l'ancien moteur, copie de
registre par agent, ou fermeture anticipée qui supposerait l'hôte encore vivant.
La sélection d'un registre n'autorise aucune clé absente et ne prouve pas à elle
seule l'optimalité d'une extension ni la faisabilité d'un mouvement.

Trois travaux indépendants relus le 11 novembre motivent ces déductions :
[Core Guidelines R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(propriété/emprunts),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI et durée des upcalls),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable, changements orientés, hypothèses de recherche).
Aucune de ces sources ne spécifie notre ABI ou ne prouve notre implémentation.
Les clés de réparation par couche et la façade Java restent le travail P40b.2
suivant. [Contrat](kernel.md#captured-incremental-registry).

<a id="native-repair-layers"></a>
## Choix de réparation par couche en C++ — T172 P40b.2b.1

Compléter NavigationProfileBuilder, propriétaire existant des deux snapshots :
commonRepair choisit une déclaration commune, repair la surcharge de profil.
Routing expose les deux rôles ; leurs clés sont possédées/copied sous les mêmes
quotas de composition, agrégées avec search/smoothing. Absence hérite ; la
remise d'une déclaration remplace tout clé/ressources/révision. Chaque déclaration
fournie est validée, même si elle sera surchargée. Le choix profil prime le commun,
puis NavigationProfile::request applique son override existant sous les mêmes
permissions. Aucune sélection ne change la recherche statique.

Ajouter NavigationRepairProvenance (origin + revision de la déclaration choisie)
au profil publié. Il décrit le choix externe, pas le request technique employé
pour dériver repair par NavigationConfigurationBuilder. Une requête héritée
conserve cette provenance ; un override explicite devient request à sa propre
révision repair. Un profil agrégé manuellement sans cette information garde
une provenance absente : ne pas inventer une origine. Aucun nouveau propriétaire
de recherche, registre ou copie de clé n'est ajouté dans cette métadonnée.

Le build conserve la dérivation existante, les deux quotas de tables et les
permissions strategy/incremental. Les champs d'origine historiques du snapshot
restent inchangés ; le transport additif exposera ensuite cette nouvelle donnée.
La priorité est calculée seulement par le builder natif, pas dans le binding.
La validation du commun surchargé contrôle clé/révision avant publication et
charge son examen ; zéros de ressources restent littéraux. Le fluent capture
et charge aussi les clés surchargées dans le PMR de setup existant.

Alternatives : ajouter une deuxième politique repair à chaque NavigationSettings
et propager cette copie dans tous les consommateurs/captures, ou construire un
nouveau résolveur de couches. Le propriétaire ProfileBuilder possède déjà ces
choix et leur request : l'étendre garde une responsabilité cohésive et évite les
deux chemins concurrents. La provenance est séparée car réécrire les origines
internes serait trompeur. Les sources ci-dessous motivent ces déductions locales,
sans prescrire les noms de notre API ni la physique de navigation.

Trois sources indépendantes relues le 11 novembre :
[Spring Boot, external configuration](https://docs.spring.io/spring-boot/reference/features/external-config.html)
(priorité explicite des couches, sans reprendre son chargement de fichiers),
[ROS 2, Parameter API design](https://design.ros2.org/articles/ros_parameters.html)
(document de conception : validation/refus et groupes atomiques, pas une preuve
que tous ces détails sont implémentés dans ROS),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats précis et ownership). Ces choix n'introduisent ni configuration runtime
mutable, ni event bus, IO ou dépendance à ces frameworks.

Valider ce socle natif avant son transport : cinq catégories valeurs/priorités,
contrats/permissions, ressources, lifetime et vrais solveurs/réparation. Les
parcours C Ground/Volume/mixte par couche restent requis ensuite : les tests
natifs de ce sous-lot ne les annoncent pas terminés.

La sélection ajoute une métadonnée O(1) par valeur de profil, sans propriétaire
ou clé supplémentaire. Les snapshots conservent leurs tables immuables partagées.
Le helper privé routeKey, devenu un relais à branche morte, est supprimé ; les
setters utilisent directement la capture de clé commune. Le transport C par
couche et sa façade Java restent ouverts. [Contrat](kernel.md#native-repair-layers).

<a id="repair-layer-transport"></a>
## Transport des choix de réparation — T172 P40b.2b.2

RgnNavigationRepairLayers porte deux RgnNavigationRepairSelection empruntées,
common/profile, et maximumKeyBytes, plafond agrégé des caractères des nouvelles
clés. Toutes sont bornées/chargées avant copie. En composition les caps setup et
maximumStrategyKeyBytes restent aussi applicables. Sans composition, le cap
public des nouvelles réparations fournit la borne de résolution manquante de
ce rôle ; chaque autre section garde son propre contrôle de conversion. Aucune
allocation non bornée ou inférence d'un cap depuis des caractères non validés.
AssembleWithRepairLayers complète AssembleWithSearchKeys via le même helper ;
chaque sélection rejoint son setter natif. Les anciens appels passent null.
Le commun peut coexister avec un profil historique ; deux déclarations de profil
concurrentes sont invalides, y compris valeurs égales. Le record vide hérite.

RgnNavigationRepairOverride porte clé/scratch/changedStates, sans seconde révision :
NavigationRequest.repairRevision reste l'unique révision de publication requête.
ResolveSectionsWithStrategies reçoit séparément la clé statique et cet override.
Le bit externe rgnProfileRequestIncremental autorise le bloc repair entier,
comme l'ancien bloc enum incremental ; STRATEGY ne l'autorise pas. Les deux
choix peuvent être présents ensemble. Vérifier bits puis ambiguïté avec le
bloc legacy, présence d'un repair parent et révisions avant lecture de la clé.
Le cap existant maximumStrategyKeyBytes borne sa conversion/résolution.

InspectRepairChoice renvoie la nouvelle provenance native (origin + révision de
la déclaration), distincte des anciennes origines de sections. Une provenance
absente renvoie Unsupported avec output vidé, jamais une origine déduite.
Aucun callback/grant/registre dans ces valeurs et aucune autorité remplacée.
Les coûts des chaînes de caractères standard de conversion sont bornés par les
caps wire, mais restent distincts des compteurs PMR de setup/publication.

Alternatives écartées : changer un layout, sélectionner le gagnant dans C,
réutiliser la clé statique pour repair, ajouter une révision de requête ambiguë,
ou donner automatiquement le droit externe par les permissions internes.
Trois travaux indépendants ont été relus le 11 novembre :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [conception ROS 2 des paramètres](https://design.ros2.org/articles/ros_parameters.html) : ils motivent contrats typés,
ABI/lifetimes et groupes atomiques ; ces layouts/caps/bits sont nos déductions
fondées aussi sur l'audit du code RGN, pas des prescriptions de ces sources.

Sans composition, la résolution prend au moins le cap public de ces nouvelles
réparations ; les autres clés restent prévalidées par leurs descripteurs d'origine.
En composition, maximumStrategyKeyBytes n'est jamais augmenté par cette option.
Les snapshots publiés sont construits par les mêmes owners natifs et gardent les
permissions externes du profil C. Les fixtures testent trois clés/factories
réelles sur les providers existants, sans copier les calculs de recherche.
[Contrat](kernel.md#repair-layer-transport).

<a id="incremental-search-ffm"></a>
## Génération incrémentale FFM — T172 P40c.1

U05/U07/U19/U25 imposent des bindings complets des services natifs, sans second
solveur Java. Le 11 novembre, la sélection jextract du header C unique ajoute
36 fonctions, 20 records, sept typedefs de callback et 20 constantes. Les vues
et descripteurs restent générés ; aucun offset/layout parallèle n'est écrit à
la main. Le générateur conserve son plafond de 65 536 octets d'arguments :
60 981 Windows, 60 950 Linux. Il utilise les JDK/jextract 25 locaux et les mêmes
arbres Gradle. Aucune dépendance distante ni copie supplémentaire de SDK.

Alternatives écartées : réécrire les layouts ou calculs en Java, relever le cap
pour éviter l'audit, séparer artificiellement les moteurs ou annoncer une façade
publique après les seuls stubs. Le contrat brut exerce les vrais solveurs,
mutations, délégations et refus ; les callbacks contiennent Throwable et leur
arena survit aux sessions. Les cinq catégories sont accessibles par
`testIncrementalFfm{Search,Contracts,Resources,Ownership,Publication}Java`, avec
les autres contrats dans check. La qualification du lot utilise directement
les classes compilées et les bibliothèques natives déjà qualifiées pour éviter
un rebuild natif sans changement C++.

Sources relues le 11 novembre, au moins trois travaux indépendants :
[guide OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)
(filtres et dépendances),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, durée des upcalls et exceptions à contenir ; même écosystème),
[Core Guidelines I.1/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats et ownership),
[D* Lite de Koenig/Likhachev](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable, distinct du transport). Ce choix et les limites RGN sont nos
déductions ; ces sources ne prouvent pas nos quotas, layouts ou résultats.

Les records de capture/profil sont générés et leurs descripteurs sont appelés
avec entrée invalide. Cela ne qualifie ni leurs parcours Java physiques ni le
registre incrémental public, encore à exposer. [Contrat](kernel.md#incremental-search-ffm),
[preuves ciblées](build.md#incremental-search-ffm).

<a id="public-incremental-query"></a>
## Graphe et session incrémentale Java — T172 P40c.2

U05/U07/U19/U25 demandent un accès complet aux services natifs, avec les mêmes
owners et ressources. Le 11 novembre, RevisableSearchGraph, SearchChanges et
IncrementalQuery rejoignent rgn.navigation.search. Availability, Context,
Phase, Step, Statistics, TransportLimits et SearchException restent ceux de la
recherche existante. Les nouveaux records portent uniquement les concepts
incrémentaux : anchors/requête, limites scratch/changedStates, graphe/épisode,
travail total/grant, pending et dispositions de mutation.

SearchSourceCallbacks mutualise les métadonnées, le confinement et la première
cause d'erreur des sources statiques/révisables. SearchCallback conserve le
mécanisme unique de token, travail, scratch, views et plafonds visités. La source
incrémentale adapte seulement presence/estimate/arcs ; aucun algorithme Java.
Interfaces publiques, adaptation wire et ownership natif gardent leurs familles.

SearchChanges possède un batch C immutable. L'entrée IDs est copiée sous caps
avant le tri/dedup natif. Un borrow confiné protège l'appel update et sa durée ;
le batch peut être fermé après retour, avant fin de recherche. Les sessions
partagent son stockage natif, sans copie de graphe par agent. Les quotas wire,
input, retained et travail restent distincts des allocations/metadata VM.

Une mutation construit un candidat et ses stubs dans une arena distincte. Seule
l'adoption native remplace le graphe courant ; une conversion/refus de preflight
ne ferme pas le courant. Une exception après entrée native garde les deux
sources incertaines jusqu'à destruction et n'autorise ensuite que close : aucune
adoption devinée, retry ou troisième source incertaine. Les mutations normales
conservent les statuts/dispositions distincts du C. Les copies ne publient une
liste possédée qu'après succès complet, sous caps wire/path/output existants.

Alternatives écartées : graphe sans arcs entrants, deuxième protocole de
callbacks, tri Java par session, nouveau solveur Java, restart implicite,
fermeture prématurée de stubs ou handles MemorySegment publics. Les registres
custom/captures/couches Java restent requis dans P40c ; ce lot intégré ne les
remplace pas et ne qualifie pas une autorité physique.

Sources relues avant code le 11 novembre, au moins trois travaux indépendants :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf),
[guide jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)
(même écosystème qu'Oracle). Elles motivent ABI/lifetimes, ownership et état
révisable ; les DTO/caps et ce protocole RGN sont nos déductions du contrat C,
pas une garantie fournie par un article. [Contrat](kernel.md#public-incremental-query),
[preuves](build.md#public-incremental-query).

<a id="incremental-consumer-workspace"></a>
## Workspace du consommateur incrémental — T172 P40c.3

Le raccord de la factory Java révèle un écart du transport natif : le consumer
d'arcs statique héritait du workspace parent, celui de l'incrémental recevait
seulement le travail/scratch. Le 11 novembre, son SourceScope transmet désormais
le même pointeur de ressource workspace. Aucun owner, quota, grant ou algorithme
supplémentaire ; les scopes consommateurs ne deviennent pas des callbacks de
progression/délégation. L'allocation reste bornée par le parent, la mémoire
persiste jusqu'au retirement de ce parent.

L'alternative réduisant le consommateur Java au seul scratch aurait masqué une
incohérence de substitution des services natifs. Le scope ajoute O(1) temps et
stockage de pointeur ; coûts d'allocation/hôte exclus. Le contrat C existant
vérifie allocation/lecture, le raccord Java vérifie aussi les durées de vie.

Sources relues le 11 novembre :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(durée des vues étrangères),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état persistant de session). Le pointeur exact, ses quotas et la correction sont
nos déductions du code RGN, pas une garantie de ces travaux. [Preuves](build.md#incremental-consumer-workspace).

<a id="incremental-cancel-publication"></a>
## Annuler une publication incrémentale — T172 P40c.3

Le raccord Java compare cancel aux sessions intégrées : le callback personnalisé
ignorait l'annulation après Found/NoPath et conservait donc un résultat réparable.
Le 11 novembre, CallbackSession annule aussi ces deux états sains, en plus de
InProgress. Une première annulation invoque l'hôte, retire chemin/coût et rend
l'épisode terminal ; une répétition ou un échec terminal n'invoque plus cet hôte.
Une erreur de cancel reste CallbackFailure et ne permet aucune copie/reprise.
Le dispatch/invalidation est O(1), hors coût du callback et du teardown hôtes.

L'alternative conservant seulement un test pending aurait masqué l'incohérence
avec les solveurs intégrés. L'attente Java après Found est rétablie et le contrat
C couvre aussi NoPath. Aucun budget nouveau, mutation silencieuse ou owner.
Les sources de [Core Guidelines I.1/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf),
relues le 11 novembre, motivent cohérence des contrats, frontière de callbacks
et état révisable. L'annulation exacte RGN résulte du code/contrat, pas d'une
prescription de ces travaux. [Preuves](build.md#incremental-cancel-publication).

<a id="public-incremental-registry"></a>
## Factory incrémentale Java complète — T172 P40c.3

U05/U07/U19/U25 demandent l'extensibilité native et sa parité Java. Le 11 novembre,
IncrementalRegistry et IncrementalAlgorithm exposent create/advance/mutate/copy/
cancel/close, capacités explicites moving-start/refresh et délégation native
create/read/advance/mutate/copy/cancel/release. Le query owner direct reste
NativeIncrementalQuery ; aucune copie Java des trois solveurs ni open enfant à
grant indépendant. Les nouvelles signatures consomment les records communs de
limites/rapport de registre, workspace/path sink et snapshot de recherche.

L'audit extrait deux mécanismes partagés : SearchCallbackState pour les slots,
entrées typées AutoCloseable, adresses, leases, diagnostic et sink ;
NativeRegistryOwner pour setup, quotas, stubs, reports, confinement et fermeture.
Les registres concrets gardent leurs hooks C et leur Borrow typé ; les adapters
statiques/incrémentaux gardent leurs calculs de source/mutation distincts. Aucun
cast de State incompatible, framework de solveur ou protocole de fermeture copié.
Les anciennes classes imbriquées remplacées sont retirées, y compris des sorties
compilées vérifiées Windows/Linux. Les imports de diagnostic des plans changent
de propriétaire technique, sans nouveau chemin de capture.

Chaque session retient le registre et son diagnostic, active le même diagnostic
pendant ses opérations et conserve ses callbacks jusqu'au retirement natif.
Le registre encore retenu refuse close en gardant ses arenas. Un état retourné
est retiré une fois, même si report échoue ; les erreurs d'upcall/retirement sont
contenues, séparées et comptées. Le host doit fournir un état distinct par
session et respecter ses propres garanties algorithmiques ; le bridge ne prouve
pas l'optimalité d'une factory arbitraire.

Workspace persiste jusqu'au retirement, scratch/vue/context/consumer expirent à
leur retour. Le parent est suspendu pendant le consumer ; les aliases enfants
n'acceptent que le contexte vivant de leur parent. L'identité de graphe, les
changed IDs et les tranches passent par les services natifs, sans batch/graph
copié à chaque callback. La délégation reste occupée pendant toute émission du
path sink. Un enfant ayant adopté ne peut être annulé par un refus contradictoire
Java : le natif impose alors un épisode adopté en échec terminal.

Alternatives rejetées : dupliquer les owners, exposer seulement un enum/create,
recalculer les solveurs en Java, créer un grant enfant, inférer les capacités
par clé, caster un State statique ou libérer des stubs après close refusé. Les
caps logiques excluent heap/RSS, metadata FFM/VM, objets et temps hôtes. Les
correctifs [workspace consumer](#incremental-consumer-workspace) et
[cancel après publication](#incremental-cancel-publication) restent des unités
natives distinctes ; les attentes Java ne sont pas réduites pour les contourner.

Sources primaires relues avant code le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf).
Elles motivent frontière de callbacks, ownership et état révisable. Le découpage,
les DTO et les quotas RGN sont nos déductions du code et des contrats, pas des
garanties de ces articles. Le registre direct ne qualifie pas encore sa capture
Java, ses couches ni de nouveaux parcours physiques.
[Contrat](kernel.md#public-incremental-registry), [preuves](build.md#public-incremental-registry).

<a id="captured-java-incremental-registry"></a>
## Capture du registre incrémental Java — T172 P40c.4

U05/U07/U19/U25 exigent les mêmes services dans le grand chaînage C++ et Java.
Le 11 novembre, NavigationContext accepte deux sélections distinctes SearchRegistry
et IncrementalRegistry pour Ground, Volume et composition générale. Les anciens
overloads forwardent au même helper ; les nouveaux ont une arité supérieure,
sans ambiguïté pour les anciens appels null. Un rôle null choisit explicitement
son registre intégré. ProfileRouting.repair(String, ressources, revision), déjà
présent, choisit le backend custom ; aucune nouvelle logique de sélection Java.

Les captures utilisent désormais toutes les trois entrées C WithRegistries et
le record FFM généré RgnNavigationRegistries. Les anciens branchements Java
intégré/WithSearchRegistry sont remplacés ; les entrées C historiques restent
pour leurs consommateurs ABI, sans seconde implémentation Java. Le record est
chargé au plafond wire existant, sans hausse implicite de quota.

NavigationRegistryBindings réunit seulement les deux références et un diagnostic :
aucun handle, refcount ou owner natif supplémentaire. Un diagnostic distinct par
open est conservé par NativePlan, y compris pour NativeNavigationSession. Les
scopes empruntent les racines typées existantes, libèrent la première si la
seconde refuse et ne réinitialisent pas la cause d'une opération déjà active.
Les suppliers HostCallbacks ne capturent que le diagnostic, pour ne pas retenir
les deux racines après retirement du plan. Setup, fork et emprunt coûtent O(1)
en références/contrôles pour deux rôles fixes ; VM/arenas/hôte et calculs natifs
restent hors de cette borne. Aucun graphe/factory copié par agent.

NativePlan reste le seul owner de plan/exécution ; ses opérations et close
empruntent aussi le registre de réparation qui peut rappeler la factory. Le close
protège ces racines sans ouvrir un nouveau protocole de steering. Le natif refuse
toujours context.close avec descendants et request.close avec plan vivant :
les callbacks restent utilisables après refus. L'hypothèse de tâche promettant
une fermeture réussie du contexte racine pendant ses descendants était erronée ;
aucun transfert d'arenas ou refcount Java concurrent ne la simule.

Alternatives rejetées : singleton de registre, duplication d'owners/graph builder,
factory clonée par plan, signature de même arité ambiguë, fermeture d'arenas après
refus, diagnostic global ou validation uniquement par backend intégré. Les
réparations restent propositions, sans remplacement d'autorité ou nouveau grant.
Les couches common/request de réparation Java et leur provenance restent ouvertes.

Sources primaires relues avant code le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, upcalls et lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(ownership et contrats),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable distinct de l'exécution). Les DTO, pins et scopes exacts sont nos
déductions du code RGN, pas une garantie de ces travaux.
[Contrat](kernel.md#captured-java-incremental-registry),
[preuves ciblées](build.md#captured-java-incremental-registry).


<a id="java-repair-layers"></a>
## Réparation Java par couche — T172 P40c.5

U04/U05/U07/U19/U25 imposent la même composition que le C++ : choix commun,
profil et requête, quotas publics et provenance externe. Le 11 novembre, le
transport ABI 11 expose déjà AssembleWithRepairLayers, ResolveSectionsWithStrategies
et InspectRepairChoice ; les bibliothèques et stubs générés sont réutilisés.

RepairSelection (clé/scratch/changedStates/révision) complète RepairSettings
historique. commonRepair sélectionne le commun ; repair(RepairSelection) le
profil, et routing().repair garde ses signatures existantes. Les nouvelles clés
littérales partagent le compteur staging avec recherche/réparation/smoothing.
Hors composition, setup.keyBytes borne la conversion des nouvelles déclarations.
Les deux déclarations sont encodées : le natif valide aussi le commun surchargé.
La révision n'est pas une preuve de validité à la construction du DTO.

NavigationSections.Repair est un bloc requête atomique sans deuxième révision :
NavigationRequest.repairRevision reste la seule révision. Les constructeurs
historiques de sections sont conservés ; deux formes concurrentes incremental
et repair sont refusées, et le bloc request-only dans common/configuration n'est
jamais ignoré. Les hints immuables de permissions servent seulement à exposer
un descripteur présent mais vide quand INCREMENTAL est interdit : aucune lecture
ou conversion de sa clé. Le natif refuse ensuite sous sa politique externe.
STRATEGY n'accorde pas INCREMENTAL. Tous les encodages partagent le même cap wire.

Un seul assemblage C reçoit extensions, politiques, recherche et réparations,
au lieu de choisir une entrée native par combinaison de champs. Les contrôles
supplémentaires, quand nécessaires, sont comptés dans wire ; aucun plafond n'est
augmenté implicitement. RepairChoice copie seulement origine/révision natives,
sans nouvelle autorité/handle. Le cache changedStates destiné aux callbacks est
retrouvé par cette origine native, pas par une deuxième résolution de priorité.
Un snapshot hérité conserve son choix ; un override devient REQUEST. Une racine
sans réparation refuse sa création par requête (UNSUPPORTED). L'inspection sans
provenance reste vide. Les clés sont qualifiées par longueur, donc un NUL interne
est conservé ; chaîne vide et UTF-16 invalide restent refusés.

Alternatives écartées : fusionner clés statique/incrémentale, dupliquer le catalogue
builtin en Java, écraser le commun avant validation, dériver la provenance des
origines techniques repair, multiplier les branches d'assemblage ou relâcher
les caps pour le portage. Les DTO/permissions exacts sont le contrat RGN.
Les caps logiques n'incluent pas heap/RSS, metadata FFM ou allocations hôtes.

Sources primaires indépendantes relues avant code :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(layouts, upcalls, lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats et ownership),
[ROS 2 Parameter design](https://design.ros2.org/articles/ros_parameters.html)
(groupes atomiques et rejet par leur propriétaire), ainsi que
[D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état incrémental distinct de l'exécution).
[Contrat](kernel.md#java-repair-layers), [preuves](build.md#java-repair-layers).


<a id="smoothing-registry-transport"></a>
## Registre de smoothing réutilisable C — T172 P41a

U05/U19/U25 demandent des services enregistrables et composables venant du C++.
Le registre natif possède déjà plusieurs fonctions nommées et ses essais physiques.
Le transport historique ajoutait seulement HOST dans une table locale à smooth ;
il ne suffisait pas pour les clés extensibles publiées par ProfileSmoothing.

Exposer un RgnSmoothingRegistry owner-thread, create/add/inspect/destroy. Chaque
add copie la clé et le couple callback/user et enregistre une vraie fonction
auprès du SmoothingRegistry existant. L'hôte conserve ses objets/stubs jusqu'au
destroy réussi. Aucun remplacement, suppression ou capture automatique dans
NavigationContext. PlanSmoothWithRegistry et SessionSmoothWithRegistry empruntent
le même registre pour l'appel synchrone. Le natif reste propriétaire des essais,
quotas, séquences et publications. Aucun algorithme de courbe ajouté ou dupliqué.

Les bornes publiques limitent N enregistrements, K octets de clés, bytes logiques
et crédits de setup cumulatifs. logicalBytes compte pour chaque clé les records
std::string/SmoothingFunction, sa longueur et le terminateur. Il exclut les nœuds
std::map, l'allocateur, les entrées intégrées et les payloads hôtes : ce n'est pas
un compteur PMR/RSS. N/K bornent structurellement leur croissance en O(N+K).
L'examen d'un add charge une unité puis K crédits ; doublon/refus ne renouvelle
pas le grant et ne publie pas un nouvel enregistrement. La construction consomme
un crédit ; elle ne facture pas les allocations fixes des quatre builtins.

Le callback réutilise le même token SmoothingPass et le même WorkContext que HOST.
Il ne déclare que son travail hors opérations déjà facturées. Les gardes refusent
add/inspect/destroy imbriqués et les appels d'un autre thread ; le token expire
au retour du callback. Un échec de passe ou de budget ne publie pas de séquence.
La sélection est celle du profil : les doublons et l'ordre restent significatifs.

Alternatives écartées : table temporaire copiée pour chaque smooth, capture de
contexte sans besoin de lifetime, tout router vers HOST, importer la machinerie
de sessions/factories de recherche pour des passes synchrones, ou annoncer un
plafond RSS à partir d'un compteur logique. Le chemin historique construit son
registre local seulement s'il n'en reçoit aucun ; tous les calculs rejoignent
le même terminal canonique. Anciennes signatures/layouts et ABI 11 conservés.

Sources primaires indépendantes relues avant code le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/upcalls/lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(ownership explicite),
[ROS 2 Parameter design](https://design.ros2.org/articles/ros_parameters.html)
(groupes cohérents et rejet par leur propriétaire). Les scopes, compteurs et
priorités RGN sont nos déductions du code, pas une prescription de ces travaux.
La façade Java et les informations complètes de réglages d'une passe restent
à raccorder/auditer dans P41b ; ce lot ne clôt ni P41 ni T172.
[Contrat](kernel.md#smoothing-registry-transport),
[preuves](build.md#smoothing-registry-transport).


<a id="java-smoothing-registry"></a>
## Façade Java du registre de smoothing — T172 P41b

U05/U19/U25 demandent la composition à clés et le contrôle des passes natifs.
P41a fournit déjà le registre C owner-thread, emprunté pendant smooth. P41b ajoute
les stubs générés, les réglages de passe et sa façade Java, sans second moteur.

Réutiliser RgnNavigationSmoothingInfo pour les paramètres scalaires. Son unique
codec smoothingInfo sert maintenant les rapports de sections et le token de passe.
SmoothingPassSettings/Key donnent scalaires et clés indexées immuables, sous le
même crédit de lecture et la même durée de vie. Les vues C n'allouent pas de
snapshot variable et ne donnent aucun quota de conversion fictif :
maximumConfigurationBytes n'est pas un champ de SmoothingSettings C++.

En Java, PlanSmoothing.Configuration devient l'unique record de ces valeurs,
consommé par rapports et callbacks. Le record dupliqué NavigationSections.Smoothing,
qui n'avait qu'un constructeur consommateur interne, est retiré avec son import.
SmoothingPass.configuration(InspectionLimits) copie les valeurs sous caps explicites
passes/clés UTF-8/wire ; pas de valeur partielle sur refus. Les clés restent
ordonnées avec doublons, gradient/natural restent des optionnels typés. Une
vérification de borne inférieure précède l'allocation des références : chaque clé
native valide contient au moins un octet. Temps O(P+K), valeurs retenues O(P+K),
temporaire O(max taille de clé) plus les contrôles FFM fixes ; metadata VM exclue.

SmoothingRegistry expose ses limites de setup, add/inspect/close et rapports natifs.
NativeSmoothingRegistry réserve la liste d'arenas avant publication C, retient un
stub par callback accepté et ferme tout candidat refusé. Les pointeurs/user hôtes
restent vivants jusqu'au destroy natif réussi. Un refus de close/add imbriqué ou
de thread ne ferme aucune arena et ne réinitialise pas les compteurs observés.
Le compteur logicalBytes garde exactement les exclusions de P41a.

Le sink d'exception est installé dans un emprunt pour l'opération de plan courante,
pas un last-error global du registre. L'emprunt précède enterNative/clearFailure :
une réentrée refusée par un autre plan ne peut pas effacer le diagnostic en cours.
Les callbacks HOST et enregistrés partagent SmoothingWire.callback et
SmoothingPassHandle. Les terminaux smoothWithRegistry (statique/session) rejoignent
l'unique NativePlan ; aucun owner de navigation ou capture de contexte ajouté.

Alternatives rejetées : snapshot C alloué, second gestionnaire de passe, enum fermé
pour clés extensibles, DTO de configuration dupliqué, sink global, surcharge
ambiguë Strategy/Registry avec null, nouveau RgnNative ou cap jextract augmenté.
Les calculs et validations physiques restent dans le registre C++.

Sources primaires indépendantes relues avant code le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, upcalls, arenas),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats et ownership),
[ROS 2 Parameter design](https://design.ros2.org/articles/ros_parameters.html)
(lecture cohérente et rejet par le propriétaire). Les signatures et budgets RGN
sont nos déductions du code ; aucun nouvel algorithme de smoothing de ces travaux
n'est importé. [Contrat](kernel.md#java-smoothing-registry),
[preuves ciblées](build.md#java-smoothing-registry).


<a id="movement-catalogue-transport"></a>
## Catalogue de mouvements possédé dans le transport — T172 P42a

U04/U07/U19/U25 exigent une disponibilité commune immuable, une sélection
explicite par profil et le même contrôle depuis les bindings. Le catalogue C++
et le résolveur T13 existent déjà ; les anciennes listes C reconstruisaient un
catalogue pendant chaque setup. P42a expose leur propriétaire réel, sans ajouter
un résolveur, une sémantique de mouvement ou un moteur Java.

Create reçoit base facultative, ajouts/remplacements, révision et caps publics
entrées/clés/durées/payload/conversion/work. Une ligne contient une description
native complète ou un modèle hôte exclusifs, avec génération multi-durée.
readMovementDefinition adapte les champs vers le constructeur natif existant ;
les clés ne désignent aucun comportement réservé. Les règles de révision restent
celles du catalogue, sans monotonie supplémentaire. Les profils conservent leurs
propres exigences de provenance et refusent un catalogue différent.

Le PMR amont est new_delete_resource, de durée de vie processus. Les allocateurs
natifs retiennent leurs contrôles de quota jusqu'à la dernière référence, y
compris faible. Share copie le catalogue en O(1) et alloue seulement un handle
fixe ; une version dérivée partage les entrées inchangées sans chaîne de
répertoires ancêtres. Le profil retient sa sélection, pas tout le disponible.
Un modèle hôte retenu empêche son destroy, protégeant les futurs stubs Java.
Les opérations et la récupération sont confinées au thread propriétaire.

AssembleWithCatalogue rejoint l'unique assemblage de profils. Les anciennes
listes restent compatibles et leurs conversions ne sont pas exécutées pour un
catalogue possédé. L'appel refuse deux catalogues concurrents. Le nombre de
durées sélectionnées a son cap explicite ; il n'est pas déduit du nombre
d'entrées. Les surcharges profil peuvent remplacer une définition au setup ;
les surcharges de requête gardent leurs permissions plus restreintes. Le lecteur
objectif/génération est partagé entre ces chemins. InspectMovements lit le
snapshot racine directement : dériver une requête produit des compteurs de
partage hérités et ne mesure pas les allocations originales de son parent.

Les lectures C empruntent clés/durées au handle ; transfer pointe dans le record
de sortie lui-même, à rebasing explicite si celui-ci est copié. Les rapports
distinguent travail natif/total, peak de conversion, payload natif et handle fixe.
Ils décrivent le build tenté, même si l'allocation finale du handle échoue.
Les plafonds par nouvelle version excluent payload hérité/hôte et metadata
d'allocateur ; ils ne bornent ni toutes les versions simultanées ni heap/RSS.

Alternatives rejetées : copie du catalogue par profil, PMR local, rétention des
ancêtres, résolution Java, inférence de comportement par clé, quota de durées
implicite ou extension des droits de requête. Sources primaires indépendantes
relues avant code et lors de l'audit :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(interfaces/ownership),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/lifetimes) et le draft ISO C++
[memory_resource](https://eel.is/c++draft/mem.res)/[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(un seul travail indépendant pour ces deux sections). Les choix de quotas et
la sélection sont ceux de RGN, pas une prescription de ces sources.
[Contrat](kernel.md#movement-catalogue-transport),
[preuves et limites](build.md#movement-catalogue-transport).


<a id="movement-catalogue-ffm"></a>
## Protocole FFM du catalogue — T172 P42b1

U19/U25 demandent le même propriétaire C++ depuis Java. Les neuf records et huit
fonctions P42a sont ajoutés à la whitelist de l'unique RgnNative généré par OS.
Les listes complètes sont celles de navigation.h ; aucune nouvelle structure de
catalogue Java, table de résolution ou signature FFM manuscrite. L'ancien ABI 11
et ses records ne changent pas.

Le probe C profile_layout ajoute taille, alignement et offset représentatif des
neuf records. NativeAbiContract les compare aux layouts générés, puis vérifie
le refus d'une bibliothèque incompatible. MovementCatalogueFfmContract appelle
les huit fonctions réellement : clé passée par valeur, pointeurs imbriqués,
génération multi-durée, transfert dans le record de sortie, partage, quotas et
publication d'un profil avec surcharge. Le transport reste le propriétaire de
ses refus ; ce banc ne remplace ni l'API publique ni la physique d'exécution.

Le fichier d'arguments jextract reste sous son cap de 65 536 octets : 62 812 sur
Windows, 62 781 sur Linux. Aucun découpage concurrent de RgnNative, téléchargement
ou augmentation de quota. La source du banc est inscrite explicitement dans
bindingContract, hors des tests généraux. Linux utilise le cache de projet WSL
existant pour ne pas partager le cache Windows ; un échec I/O du mauvais cache
n'est pas traité comme un échec de l'algorithme.

Alternatives rejetées : handles/fonctions Java écrits à la main, présence d'un
stub prise pour une preuve de signature, simple succès de compilation, cap
jextract augmenté ou nouveau build tree. Sources et raisons restent celles du
[contrat C](#movement-catalogue-transport) : Core Guidelines, Oracle Linker et
draft ISO C++, trois travaux indépendants relus avant ce raccord. La façade
publique avec sélection et détention des callbacks reste P42b2.
[Contrat](kernel.md#movement-catalogue-ffm),
[preuves](build.md#movement-catalogue-ffm).


<a id="java-movement-catalogue"></a>
## Catalogue public Java et sélection de profil — T172 P42b2

U04/U07/U19/U25 demandent disponibilité commune, sélection explicite, versions
partagées et même contrôle depuis Java. MovementCatalogue est regroupé dans
rgn.movement.catalogue ; NativeMovementCatalogue/NativeMovementSelection gèrent
les handles, MovementCatalogueWire les valeurs. Les algorithmes et règles T13
restent dans les propriétaires C++ existants. La façade n'a ni répertoire Java
de modèles, ni résolveur, ni registre concurrent.

Les records Description et Definition (Declared/Hosted avec révision explicite)
séparent physique et Generation multi-durée. La description couvre les champs
natifs, dont accélération de contrôle facultative, pose et transfert sous gravité.
EntryInfo est un snapshot possédé ; un modèle externe y est identifié comme tel,
sans fabriquer un nouvel owner à partir d'un pointeur. Le programme déclaratif
reste le segment cubique natif ; les modèles hôtes sont son extension réelle.
Patch réutilise MovementRequest.Patch et ajoute seulement la définition de setup.
Le codec objectif/génération est commun ; les permissions restent natives.

create/derive/share/inspect/entry/find rejoignent les fonctions C qualifiées.
Build/Read ont des résultats optionnels, Report distingue refus de conversion
sans statistiques et tentative native avec statistiques. Les révisions ne sont
pas rendues artificiellement monotones. Une capacité de clé insuffisante renvoie
MemoryLimit ; syntaxe invalide et permission refusée gardent leurs diagnostics.
Le profil peut inspecter directement sa MovementRequest.Configuration racine.

select(limits, keys...) ou select(keys, patches, limits) acquiert une part native
indépendante et copie les données sous caps. movements(selection) acquiert sa
propre part ; fermer le catalogue ou la sélection caller avant resolve n'invalide
pas ce setup. Le builder libère cette part à remplacement, abandon, échec ou
terminal. Le profil publié retient les seules entrées sélectionnées. La sélection
vide active zéro mouvement ; ajouter au disponible ne change aucun ancien profil.
L'assemblage unique WithCatalogue consomme cette part ; les anciennes listes
passent encore par ce même assemblage, sans conversion exécutée de liste pour
le chemin catalogue possédé.

Les modèles hôtes restent caller-owned, à fermer après leurs dépendants. Les
arenas confinées des stubs ont une durée de vie manuelle ; le GC ne les ferme
pas. Le destroy natif refuse tant qu'un catalogue/profil/programme retient le
modèle et ce refus conserve ses stubs. Aucun Cleaner inter-thread, répertoire
Java d'ancêtres ou récupération automatique fictive. Les emprunts empêchent
fermeture/réentrée ; un refus ne remplace ni handle ni callback actif.

Limits sépare version native, conversion, work et wire ; InspectionLimits borne
clés/durées/copie, SelectionLimits borne chaque liste de clés/patches, chaque clé,
les durées des patches et les durées sélectionnées au terminal. Son cap wire
s'applique à chaque opération de setup/share. Les caps du catalogue portent sur
le disponible total, ceux du profil sur sa sélection. Le payload wire ne compte
pas les headers/boxing Java, metadata d'allocateur ou padding d'arena ; ce n'est
ni heap/RSS, ni un plafond agrégé de versions. Les records caller possèdent leurs
listes avant le build ; ces allocations de données d'entrée sont distinctes.

Pour N références, un préflight O(1) des records wire minimum précède la capture
O(N). Les lignes écrivent Generation directement dans leurs champs inline, sans
N records temporaires inutiles. Une lecture de K octets de clé et D durées coûte
O(K+D), valeurs copiées O(K+D) ; les durées sont chargées avant leurs références
Java, sans allouer un buffer natif vide de sens pour compter ces octets. Aucun
gain CPU/heap mesuré n'est revendiqué par ces réductions structurelles.

Alternatives rejetées : déplacement implicite du caller vers le builder, copie
du catalogue par profil, physique/génération confondues, snapshots empruntés,
définition dans une requête non fiable ou augmentation cachée des caps.
Sources primaires indépendantes relues avant code :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
Oracle [Linker/upcallStub](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(un travail), et le draft ISO C++
[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)/[memory_resource](https://eel.is/c++draft/mem.res)
(un travail). Les types, quotas et choix RGN sont nos déductions, pas une
prescription universelle de ces trois travaux.
[Usage et limites](kernel.md#java-movement-catalogue),
[preuves ciblées](build.md#java-movement-catalogue).


<a id="generic-destination-table"></a>
## Table de destination générique et champ physique — T172 P43a

L'audit U19/U25 a constaté un écart réel : destination_field.h construit une
table depuis tout RevisableSearchGraph, indépendante du graphe après publication,
avec statistiques de traversal complètes. La façade T167 ne construisait que
Ground/Volume et omettait ces compteurs. L'inventaire initial de 62 headers
publics ne certifie pas leur parité ; cette unité corrige cette seule famille.

Le solveur C++ est inchangé. Le transport partage maintenant CallbackGraph,
extrait de incremental_query.cpp avec son SourceScope, ses tokens et ses refus.
Pas de deuxième adaptateur de graphe ou de reverse Dijkstra. build/inspect
additifs utilisent l'unique RgnDestinationField et deux records nouveaux,
RgnDestinationTableInput/Report ; les anciens layouts et ABI 11 restent identiques.
RgnSearchStatistics et son codec sont communs aux rapports de recherche/table.

Le graphe et ses callbacks sont empruntés pendant le build synchrone uniquement.
Le résultat natif possède sa table compacte sous l'amont new_delete_resource de
durée de vie processus, sans graphe, géométrie, source physique ou autorité.
Les callbacks Java passent par IncrementalGraphWire dans une arena temporaire,
fermée avant retour du résultat. Un graphe incomplet/périmé/invalide ou un quota
épuisé ne publie aucune table. Les arcs entrants gardent leur orientation et leur
action originales ; ce ne sont pas des programmes physiques inversés.

DestinationTable expose build, lookup, share et statistiques ; DestinationField
l'étend avec source physique/state/follow. NativeDestinationTable porte l'unique
lifetime/share/read/close Java, extrait du propriétaire physique existant.
NativeDestinationField est sa spécialisation ; sa création d'alias polymorphe
conserve le rôle physique et les callbacks jusqu'au dernier alias. La table
générique n'a aucun callback de graphe dans ce lifetime. Les appels C state/follow
sans source refusent Unsupported ; aucun état/world/body n'est inventé depuis
un identifiant. Les refus de réentrée précèdent l'écriture des outputs.

Les records Memory/ReadLimits/Step/Lookup passent dans le contrat commun et les
imports des consommateurs compilés sont migrés, sans alias vide ni protocole
dupliqué. C'est une migration de sources Java de la refonte, pas une promesse
de compatibilité binaire avec un ancien JAR. Les anciennes classes imbriquées
ne restent pas dans les sorties compilées Windows/Linux.

Input borne états/frontière/bytes du parcours et de la sortie ensemble, work,
wire et octets visités des callbacks. Lookup reçoit son grant séparé. Les
statistiques natives sont celles de la tentative : traversal conserve son propre
snapshot de recherche, pas une mémoire de recherche toujours résidente après
build. La table rapporte son payload et contrôle ; ownerBytes indique le contrôle
C fixe, distinct des alias supplémentaires, des stubs et metadata VM/allocateur.
Les compteurs ne bornent pas heap/RSS ou toutes les versions détenues. Les
constructeurs physiques gardent leurs quotas source/géométrie existants.

Les lectures/statistiques et la création d'alias n'ont qu'un nombre fixe de
records wire et contrôles locaux O(1). Le lookup natif garde sa recherche
O(log V) chargée pour V entrées, sans appel au graphe ou allocation par agent.
Aucun gain CPU/heap n'est revendiqué pour ce raccord ; les calculs du champ
et leurs hypothèses restent ceux du service C++ déjà qualifié.

Alternatives rejetées : algorithme/adaptateur recopié, deuxième table C, graphe
ou stubs retenus après build, préférence physique factice, PMR local, anciens
layouts modifiés, deux propriétaires Java concurrents ou budgets renouvelés.
Sources primaires relues avant code :
[Core Guidelines R.1/I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii),
[Oracle Linker/upcallStub](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[draft ISO memory_resource](https://eel.is/c++draft/mem.res).
Ces trois travaux motivent interfaces/ownership/lifetimes ; les signatures et
quotas sont nos déductions du contrat RGN, pas une prescription universelle.
[Usage](kernel.md#generic-destination-table),
[preuves et limites](build.md#generic-destination-table).

<a id="geometry-source-parity"></a>
## Audit des sources capturées — T172 P43b

Contexte : U19/U25 imposent un DSL défini en C++ et sa parité fonctionnelle
Java. Le socle 1acce0559 fournit bien des contextes Ground/Volume partagés ;
absence d'un handle Java par classe native ne signifie pas absence de service.
Inversement, réutiliser un contexte n'expose pas les opérations de lecture ou
injection de ses ressources, ni une source physique hôte personnalisée.
L'[audit des six headers world et consommateurs](kernel.md#geometry-source-parity)
sépare les capacités prouvées, les formes équivalentes et les opérations manquantes.

Priorité : raccorder MovementSource au NavigationContext existant. Ce contrat
natif décrit les états physiques, propositions et modèles reproductibles ; les
callbacks de recherche abstraite ne le remplacent pas. Le catalogue immuable
existant peut retenir les modèles partagés et donner une table d'indices sous
sa version. Le profil ne reconfigure pas une source avancée ; les refus natifs
et la préparation commune restent applicables. L'adaptateur du transport ne
devient ni un nouveau générateur, ni un solveur, ni un exécuteur.

Le résolveur des profils du transport sélectionne aujourd'hui des mouvements
inconditionnellement. Le raccord nécessite aussi un terminal explicite sans
sélection résolue, tel que le contrat natif l'autorise déjà ; supprimer la
sélection d'un profil existant en cachette contournerait la validation. Ce mode
réutilisera le résolveur commun et gardera les anciens terminaux inchangés.

Alternatives écartées : exiger un owner public par classe native multiplie
les lifetimes sans démontrer une capacité ; renvoyer seulement des coûts perd
la préparation physique ; forcer Ground/Volume prive l'hôte de sa topologie ;
faire sortir un pointeur temporaire de modèle d'un upcall compromet sa rétention.
L'index de catalogue est propre à sa version, et les opérations avancées de
lecture/partage géométrique restent à exposer séparément. Le contrat additif
et les cinq catégories de correction sont consignés avant code dans objectif.md.

Sources indépendantes relues le 11 novembre :
[Oracle Linker 25, upcallStub](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
exige layouts exacts, arena vivante et gestion des exceptions dans l'upcall ;
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks)
distingue callbacks synchrones/asynchrones et règles d'unwinding ;
[CPython ctypes, callbacks](https://docs.python.org/3/library/ctypes.html#callback-functions)
explicite la rétention nécessaire des objets callbacks utilisés par C.
Ces sources appuient les contraintes de frontière et de durée de vie. La
composition par les propriétaires RGN est une déduction de l'audit local,
non une architecture prétendument prescrite par ces documentations.

<a id="host-physical-source-transport"></a>
## Source physique hôte et profil sans sélection — T172 P43b1

U19/U25 demandent la même composition du C++ vers Java. L'audit P43b confirme
que les contextes Ground/Volume ne remplacent pas MovementSource : une source
physique propose états, modèles et requêtes reproductibles, pas seulement des
coûts. Le profil C/Java imposait en outre une sélection de mouvements résolue,
que le kernel refuse sur une source possédant déjà ses propositions.

Décisions réalisées dans le transport C :

- rgnNavigationProfileAssembleForSource réutilise assembleProfile/resolve et le
  NavigationConfigurationBuilder existant. Ce terminal explicite ne résout
  aucun catalogue de mouvements, y compris vide. Il refuse les pointeurs,
  compteurs, révision catalogue et permissions de mouvement concurrents.
  Les anciens terminaux conservent leur sélection et leurs règles de validation.
- rgnNavigationContextSource copie les callbacks fixes et partage un catalogue
  natif immuable. Le modèle d'une transition est un index dans son répertoire
  trié ; cet index n'est stable que sous cette version. Le catalogue fournit
  les modèles et leur durée de vie, sans générer de voisins ni filtrer les
  durées que la source fournit explicitement. Le modèle et la préparation
  physique conservent leurs propres limites de faisabilité.
- L'adaptateur implémente seulement MovementSource et passe par
  NavigationBuilder::source/capture. Aucun nouveau solveur, graphe recopié,
  protocole d'exécution ou owner public de source n'est ajouté. Le même contexte
  retient ses callbacks avec demandes/plans/sessions. Le catalogue C d'origine
  peut être fermé ; ses données immuables restent partagées par l'adaptateur.
- Les callbacks de calcul partagent SourceScope : rgnSearchRemaining/Consume/
  ScratchAllocate sont les mêmes services temporaires. Une émission physique
  acquiert le modèle avant retour, garde les 64 bits des IDs et ne renouvelle
  aucune quota. Un sink actif refuse sa réémission depuis un validateur aval ;
  les erreurs/quotas ignorés sont latched. Les tokens expirent au retour et
  restent sur leur thread. Métadonnées cohérentes, constantes et nonthrowing.
  Une métadonnée invalide/exceptionnelle conserve un défaut de source : une
  série de sentinelles zéro ne constitue pas une vue valide et ne déclenche
  pas de retry. Le contexte défectueux doit être remplacé explicitement.

Contrat conservé : les états hôtes sont canoniques, chaque transition reproduit
les mêmes modèles/from/target/action/requête sous révision ; le corps et le
mouvement passent par la préparation commune. presence/incoming absents restent
unsupported ; exhaustion absent garde le ready natif du problème fini déclaré.
Pour une session, revisions.source est la révision réelle de la source hôte ;
un numéro destiné à une source générée ne convient pas. Après réparation,
les snapshots de planning et la publication du monde courant restent distincts.

Une séquence statique préparée possède ses modèles et ne réinterroge plus le
graphe de recherche à l'admission. Un changement de topologie seule n'est pas
un changement du monde physique ; ce transport n'invente pas un refus ajouté
à la sémantique native. Toute capacité physique reste validée dans le monde
courant. Les userdata des anciens snapshots restent immuables jusqu'à leur retraite.

Alternatives et limites : [audit](#geometry-source-parity), plutôt que fabriquer
une source Ground/Volume, retourner des pointeurs de modèles temporaires, ou
supprimer les mouvements d'un profil existant. Le transport ne borne pas le
stockage propre à l'hôte et ne certifie pas une physique arbitraire. Les comptes
séparent capture, contrôles fixes, catalogue, allocateur et hôte. ABI 11 et
anciens layouts inchangés ; nouveaux exports/records additifs. Génération FFM,
layouts des nouveaux records et façade Java ne sont pas qualifiés par ce lot C.

Trois sources indépendantes relues pour le contrat avant implémentation :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(layouts, arenas et exceptions d'upcall),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks)
(thread des callbacks synchrones et unwind),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions)
(rétention des objets callbacks). Elles justifient les contraintes de frontière ;
la composition par catalogue/contexte découle de l'audit des propriétaires RGN.
[Contrat d'utilisation](kernel.md#host-physical-source-transport),
[qualification et exclusions](build.md#host-physical-source-transport).

<a id="host-physical-source-ffm"></a>
## Protocole FFM de la source physique — T172 P43b2a

Contexte U19/U25 : le contrat C de P43b1 possède déjà la source physique et le
profil sans sélection. La façade Java ne peut se fonder sur des layouts écrits
à la main ou sur la seule présence des noms de fonctions. Ce lot génère depuis
le même en-tête et vérifie réellement le passage C/JVM, avant la façade publique.

Décisions : trois exports sélectionnés (AssembleForSource, ContextSource, Emit),
quatre records et trois typedefs de callbacks nouveaux. Les typedefs de
métadonnées et présence déjà exposés restent les mêmes. Le probe C compare
sizeof/alignement et tous les offsets des quatre records. Le lecteur JVM exige
la longueur exacte prévue pour chaque ligne ; les anciens records gardent leur
contrôle strict, sans rendre libre le nombre de champs. ABI 11 inchangé.

Les fixtures JVM possèdent leurs arenas jusqu'à la destruction native acceptée
des dépendants. Elles interposent un catch dans chaque upcall, plutôt que laisser
une exception traverser le retour C. Cas important : revision renvoie une valeur
par l'ABI, sans code de transport. Une exception Java traitée par ce callback
fournit une sentinelle zéro, rejetée INVALID par la source, et sa cause reste
dans la fixture Java. Le callback state dispose d'un RgnStatus et renvoie
CALLBACK_FAILURE. Cette différence doit rester visible dans les diagnostics de
la future façade ; aucun retour zéro n'est déclaré source cohérente.

Alternatives : recopier des tailles numériques masquerait les ABI ; sonder des
pointeurs nuls ne testerait pas les callbacks ou les modèles ; restaurer un vieux
binding de monde pour le test créerait un chemin concurrent au BindWorld actuel.
Le test consomme donc le catalogue public existant et le binding de monde complet,
puis les nouveaux exports réels. Aucun code de production C/C++ ou algorithme
Java n'est ajouté dans ce lot. Les stubs générés restent dans build, pas dans Git.

Sources primaires indépendantes reconsultées le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(exactitude des signatures/layouts, arenas et exceptions d'upcall),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks)
(callbacks synchrones sur leur thread et unwind),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions)
(rétention des références de callbacks utilisés par C).
Elles motivent la discipline de frontière, pas un vocabulaire de navigation ou
une dépendance supplémentaire. La composition par les propriétaires RGN reste
celle de P43b1. [Résultats et limites](build.md#host-physical-source-ffm).


<a id="java-source-profile"></a>
## Profil Java pour source physique — T172 P43b2b1

U03/U20 conservent mouvements et topologie chez l'hôte ; U19/U25 demandent le
même chaînage natif et ses bindings. Le terminal public resolveForSource utilise
le builder et le résolveur Java/C existants, en sélectionnant explicitement
rgnNavigationProfileAssembleForSource. Le profil simple reçoit révision/grants ;
le composé conserve ceux de sa factory. Les captures, sections, choix de
steering, réparation et retraite suivent les propriétaires actuels.

Le mode source n'est pas déduit d'un tableau vide : catalogue, sélection et
révision de catalogue sont absents du wire ; tout setter de mouvements,
y compris vide, refuse. Les permissions de modification de mouvements sont
refusées par le résolveur natif. Les anciennes résolutions gardent leur
sélection requise. Alternative écartée : un autre builder/résolveur, ou retirer
silencieusement les mouvements d'un profil pour le faire accepter au contexte.

La fixture physique FFM est partagée avec le consommateur du terminal public,
sans second générateur de transitions. Un accès emprunté au profil suffit à
capturer la demande native ; il ne transfère pas le handle. Le plan Java et
l'autorité existants pilotent ensuite des effets/reçus observés. Aucun modèle,
algorithme, stub C ni ABI nouveau n'est nécessaire. Coût supplémentaire du
choix de terminal : O(1) temps/état, hors encodage des sections, résolution
native, stubs et mémoire VM déjà comptés selon leurs contrats.

Sources primaires indépendantes reconsultées le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions).
Elles étayent signatures exactes, lifetime, thread et absence d'unwind à la
frontière ; le contrat de navigation vient des propriétaires C++/C approuvés.
Ce portage ne démontre pas encore NavigationContext.source public ni les
callbacks/diagnostics Java de cette future façade.
[Contrat](kernel.md#java-source-profile), [validation](build.md#java-source-profile).


<a id="host-physical-source-java"></a>
## Façade Java de source physique — T172 P43b2b2

U03/U20 conservent la topologie physique et les mouvements chez l'hôte ; U19/U25
exigent un seul produit natif et ses bindings. MovementSource décrit les états
canoniques, transitions et recherches d'action. Ses DTO réutilisent State,
HostMovementModel.Request, SearchSpace.Context et Availability. Les IDs/actions
restent des longs opaques, sans conversion en indice Java. Seul model désigne
l'indice du catalogue immuable trié, conformément au contrat C approuvé.

NavigationContext.Source groupe callbacks, catalogue, bornes et quota explicite
de staging. Les trois variantes source réutilisent NativeNavigationContext.create
et les deux owners de registres. SourceSetup retire son record d'entrée après
capture ; seul son diagnostic de révision persiste via HostCallbacks. Le C garde
le catalogue/modèles partagés. Il n'y a ni copie de catalogue, ni répertoire ou
historique Java de modèles. Les HostMovementModel restent caller-owned : les
instances et leurs callbacks doivent rester vivants/ouverts jusqu'à la retraite
des dépendants. Une fermeture refusée conserve l'arena du modèle.

Le codec physique spécialise le scope SearchCallback existant : mêmes crédits,
scratch, expiry et latch de staging. Pour E offres, encodage/visites O(E), un seul
slot de transition réutilisé par callback, mémoire de transport temporaire O(1).
Le tableau de callbacks est copié par le C ; ses stubs et sa révision sont dans
l'arena du contexte. Le wire compte aussi les octets de cette révision retenue.
Ces coûts excluent modèles/host, contrôles JDK, objets VM et travail natif. Les
presets de génération du catalogue ne filtrent pas une proposition de l'hôte.

Les capacités presence/incoming absentes répondent UNSUPPORTED. Exhaustion READY
par défaut reprend la déclaration native de problème fini complet ; un hôte
incomplet doit la surcharger. Une exception de révision renvoie zéro, que le C
rejette INVALID et latch ; son premier Throwable persiste sans nouvel upcall.
Les erreurs de calcul passent par le sink transitoire. Un témoin à deux demandes
a exposé la perte d'une cause terminale après remise à zéro par une autre demande :
NativePlan garde désormais son premier Throwable terminal et son statut, O(1),
sans stack copiée ni historique global. La seconde demande reste indépendante.

Alternatives écartées : conserver toutes les lambdas Setup (retenant des triangles
consommés synchroniquement), recopier crédits/scratch, déduire une capacité d'un
null, ou convertir la source en Ground/Volume. La composition existante suffit.
Les algorithmes restent C++ ; aucune autorité ni résolution concurrente n'est ajoutée.

Trois sources primaires indépendantes reconsultées le 11 novembre :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(signatures, stubs, arenas et confinement des exceptions),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks)
(thread synchrone/lifetimes et unwind),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions)
(racines de callbacks conservées pendant leur usage par C).
Ces sources étayent la frontière, les contrats de navigation viennent du C++/C.
[API et limites](kernel.md#host-physical-source-java),
[validation ciblée](build.md#host-physical-source-java).


<a id="episode-planning-diagnostics"></a>
## Diagnostic d'une préparation et de son épisode — T172 P43b2b3

Le témoin physique a montré une limite du premier fence local : après recherche
trouvée et échec describe, le kernel permet une réparation explicite. Le nouveau
planning peut échouer avec une autre cause sous le même statut CALLBACK_FAILURE.
Un Throwable conservé pour toute la vie du handle masquait alors cette cause.

Le central repairResult de NativeNavigationSession adopte désormais le rapport
et le diagnostic via PlanAccess exclusif seulement si le C rapporte committed.
Ce chemin sert repair, reanchor et reanchorFromStop. NativePlan retire la cause
de l'ancien épisode, puis conserve le premier défaut terminal de la préparation
courante, y compris celui déjà retourné par une adoption commise. Un refus avant
commit garde la préparation et sa cause. Les causes de métadonnées persistantes
du contexte, l'autorité, les budgets et la publication live restent indépendants.

Adoption et mémorisation : O(1) temps/état, réutilisation des rapports/Throwable
existants, aucune table par épisode ou copie de stack. Stockage VM/Throwable
hôte et calcul natif exclus. Effacer à chaque tentative perdrait l'ancien défaut
sur refus ; effacer à chaque advance reproduirait la perte entre demandes.
L'événement de commit du propriétaire natif est la frontière de durée de vie.

Trois sources primaires de frontière reconsultées dans ce lot :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions).
Elles étayent lifetimes et confinement FFI ; la notion d'épisode/commit vient du
contrat C++/RgnRepairReport existant. Aucun algorithme ou protocole C ne change.
[Preuves et scope](build.md#episode-planning-diagnostics).


<a id="complete-planar-controls"></a>
## Résultat planaire complet dans les bindings — T172 P43c

U23/U25 demandent une commande relative au regard et les contrats natifs complets.
Le calcul selectPlanarControls existait ; le transport perdait son repère et
confondait invalidView/invalidInput/invalidSettings. Le nouvel export
rgnSelectPlanarControlsDetailed transporte selection, axes, forward/right.
Les tags C nommés sont indépendants des ordinaux C++ ; Unavailable distingue
un wire refusé avant calcul des cinq résultats algorithmiques. RgnStatus garde
READY/ABSENT/INVALID. Le kernel reste l'unique propriétaire du classement des
actions, de la projection et de la construction du repère.

Extension additive de l'ABI 11 : aucun ancien struct, tag ou export n'est changé.
RgnPlanarControlSelection est un nouveau DTO ; l'ancien export reste une
projection utilisée par le contrat C actif, avec un appel au chemin détaillé.
Pas de deuxième calcul ou owner. Les bibliothèques antérieures sans nouvel
export échouent au lookup FFM ; aucun fallback ne prétend fournir le détail.
Le résultat de refus est nettoyé, padding inclus. Neutral conserve le frame nul
du kernel, même si le regard était valide : aucun repère n'est inventé en Java.

PlanarControls.Selection expose Detail et Frame en plus des accesseurs existants.
Le code FFM est dans internal.transport.controls.PlanarControlsWire, la façade
publique n'importe plus les DTO générés. Aucun consommateur recensé ne construit
Selection ; pas de constructeur rétrocompatible qui fabriquerait un diagnostic.
Les consommateurs Minecraft ne recalculent pas la sélection. Leurs actions,
fraîcheur, refus et remise au neutre conservent leur contrat hors serveur.

Coût : un calcul natif existant et une projection fixe O(1), sans heap ni état
retenu côté C. Le wire Java alloue les deux DTO fixes, puis retourne ses records ;
le coût VM/arena et l'observation/application hôte sont séparés, pas une promesse
RSS ou d'absence d'allocations Java. Alternatives écartées : agrandir l'ancien
struct, supprimer un export actif, perdre les erreurs dans INVALID, ou copier
normalisation/classement en Java. Le choix est délégué, fondé sur les propriétaires
existants et trois sources primaires indépendantes consultées dans le lot :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(layouts/signatures et ABI),
[Microsoft, export de DLL](https://learn.microsoft.com/en-us/cpp/build/exporting-from-a-dll?view=msvc-170)
(points d'entrée exportés),
[GCC, conventions de génération](https://gcc.gnu.org/onlinedocs/gcc/Code-Gen-Options.html)
(structs, enums et incompatibilités de conventions).
[Contrat](kernel.md#complete-planar-controls), [preuves](build.md#complete-planar-controls).

<a id="exact-placement-rotations"></a>
## Rotation commune des placements — T172 P43d

U09/U19/U25 demandent la précision, des services natifs communs et des bindings
fidèles. Le quaternion seul de l'ABI 11 ne représente pas explicitement les
permutations exactes déjà disponibles dans CardinalRotation. Décision déléguée
du 12 novembre : Rotation.Cardinal/Quaternion Java décrivent les deux formes ;
PlacementRotation porte cette déclaration et les bornes publiques de round-trip
position/vitesse. Le même codec et le même decoder C++ servent les placements
mixtes, les compositions de sources et les régions. Les images des axes locaux
positifs sont exprimées dans le repère parent ; le kernel vérifie leur orientation.

Migration coordonnée ABI **12** : RgnRotationInput possède un tag nommé, trois
axes nommés et un quaternion, avec champs inactifs nuls. RgnPlacementRotation
remplace RgnMixedFrame ; le protocole ne réinterprète pas silencieusement les
champs d'un ancien struct. Les consommateurs actifs et la génération migrent
ensemble ; Java refuse l'ancienne bibliothèque avant navigation, les clients C
doivent recompiler et vérifier la version. Aucun alias obsolète ni ancien export
de placement concurrent conservé. Le constructeur quaternion à quatre arguments
de PlacementRotation est une entrée active, pas une validation Java de substitution.

Les opérations inspect/rotate/unrotate sont des appels natifs synchrones sur des
valeurs fixes, sans handle, historique ou cache par rotation. Decoder et calcul
natif ont un coût O(1) en temps et pile ; le quaternion direct reconstruit sa petite
matrice, les placements gardent leur valeur native décodée une fois. Les records,
arenas, coûts VM/FFM et traitements hôtes sont distincts. Les entrées non finies
et formats inconnus sont refusés ; un débordement de sortie ne publie pas de valeur.
La permutation exacte n'annule pas les erreurs d'une translation ou d'un quaternion.

Alternatives : conserver uniquement les quaternions perdrait la représentation
exacte ; ajouter des formats ABI 11 parallèles maintiendrait plusieurs conversions
pour la même donnée dans ce prototype non publié ; calculer en Java dupliquerait
le kernel. La migration est un choix RGN, pas une obligation de ces sources.
Trois références indépendantes reconsultées : [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour signatures, layouts et padding, [Microsoft, exports de DLL](https://learn.microsoft.com/en-us/cpp/build/exporting-from-a-dll?view=msvc-170)
pour les points d'entrée publics, et [GCC, conventions de génération](https://gcc.gnu.org/onlinedocs/gcc/Code-Gen-Options.html)
pour les conventions binaires et leur incompatibilité possible. Les garanties
mathématiques restent celles des headers natifs lus et de leur qualification,
pas de ces documents de frontière. [Contrat](kernel.md#exact-placement-rotations),
[preuves et portée](build.md#exact-placement-rotations).

<a id="jextract-argument-preflight"></a>
## Précontrôle de génération avant extension géométrique — T172 P43e

L'extension des bindings approche le cap de fichier d'arguments. Décision : garder
la sélection exacte et le cap public 65536, supprimer les deux guillemets des seuls
tokens ASCII simples (lettres/chiffres et _ . / : = -), garder l'échappement existant
pour les autres tokens ASCII. NUL/non-ASCII sont refusés dans le catalogue. Pour
B caractères/N tokens, temps et mémoire encodée O(B+N), aucune promesse de gain
CPU/RSS runtime. Les chemins ne font pas partie du catalogue : ils passent comme
arguments directs, en nombre fixe, sans shell. Module/main au début du @file ;
les launchers observés transmettent littéralement un @file placé après le main.

Le probe réel révèle que Windows Cp1252 ne décode pas notre @file UTF-8 comme
Linux et perd aussi le CJK direct. Les chemins directs doivent donc être
représentables dans native.encoding et sans NUL, vérifiés avant effacement de
la génération précédente. Aucune conversion avec remplacement, changement de
locale ou simulation de support Unicode complet du launcher externe. Les données
UTF-8 de RGN ne passent pas par ce chemin d'outillage et gardent leur contrat.

La vérification de taille et l'écriture du fichier d'arguments précèdent le
retrait des sources générées. Un refus de précontrôle conserve le dernier
contenu ; une panne ultérieure de jextract peut encore laisser une génération
incomplète. Pas de copie de secours ou cache supplémentaire pour masquer cela.
Alternatives écartées : augmenter le plafond, filtrer les exports ou convertir
des chemins non représentables en caractères de remplacement.

Trois références indépendantes consultées : [Oracle java25 @files](https://docs.oracle.com/en/java/javase/25/docs/specs/man/java.html#java-command-line-argument-files)
définit leur grammaire/encodage ; [Gradle Exec](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.Exec.html)
décrit arguments et exécutable distincts (page courante 9.9.1, vérification locale
avec notre wrapper 9.7.1) ; [Microsoft CreateProcessW](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-createprocessw)
documente la frontière de lancement Windows et ses limites de longueur. Cette
dernière ne garantit pas le décodage de l'application Java elle-même : le probe
conserve les témoins de cette limite. [Preuves](build.md#jextract-argument-preflight).

<a id="geometry-resource-transport"></a>
## Ressources géométriques C — première tranche de T172 P43e

Décision déléguée du 12 novembre : séparer construction, inspection et capture
dans un contexte. RgnGroundMesh/RgnVolume retiennent un shared_ptr<const ...>
natif sur leur owner-thread. Le même décodeur Ground et les builders existants
Recast/SparseVolume construisent la représentation ; pas d'algorithme recopié
dans le transport. Le upstream new_delete_resource reste durable. Un contexte
retient la valeur, avec sampler/variantes/source et registres propres ; fermer
le handle géométrique n'invalide pas ses consommateurs.

Les lectures de topologie copient des pages bornées plutôt que prêter des spans
susceptibles de survivre à leur owner. N éléments : O(N) travail/sortie caller,
O(1) pile native et aucun curseur conservé. Le travail est précontrôlé avant
écriture. Inspect retourne frame/settings effectifs/révision/statistiques, pas
les tableaux quantifiés Recast. Reuse reste explicitement opt-in, par le seul
buildWithTopologyReuse existant : le résident est un hint vérifié, jamais une
preuve de correspondance ordinale d'un remesh arbitraire.

Volume délègue locate/cell/visit/classify, sous les mêmes crédits et scratch que
le backend. Les références de cellules portent la révision ; un autre token
refuse stale. Les résultats gardent statut générique et détail de la famille
native, avec hasCell/hasRegion explicites. Le visitor emprunte une cellule et
participe au travail ; annulation, refus de travail et erreur callback restent
distingués du résultat natif de traversée interrompue. Le statut de retour fait
autorité, le fence de réentrance précède toute écriture des sorties.

ABI **13** : anciens layouts conservés, nouveaux exports/types sondés ; le
contrôle existant rejette l'ancienne bibliothèque avant navigation. Deux nouveaux
terminaux de contexte consomment ces valeurs via le capture existant, sans seconde
famille d'owners. Les constructeurs depuis données restent réellement utilisés.
Le payload accessible partagé se compte une fois au propriétaire géométrique ;
conversion, contrôle fixe, capture par contexte, allocations hôtes et RSS ont des
coûts distincts. Les compteurs fixes n'incluent pas le contrôle std::shared_ptr
ou les en-têtes d'allocateur dépendant de l'implémentation.

Trois sources indépendantes reconsultées : [Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
(partage et alternative owner unique), [Oracle MemorySegment 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
(bornes/lifetime/confinement) et [Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html)
(metadata/quantification). Les garanties spécifiques de queries/reuse et de
validation physique restent celles des contrats natifs locaux. Alternatives
écartées : copie par agent/contexte, champs silencieusement ignorés, cache global,
body déduit de son ID, contrôleur de lifetime parallèle ou budget renouvelé.

Portée : ressources construites par les deux backends intégrés et contextes
simples C. Façades Java de rôle, compositions mixtes partageant ces ressources et
imports personnalisés restent ouverts ; leurs callbacks persistants exigent un
owner/lease réel et des quotas conservés. Le build Volume suppose que l'hôte
honore sa révision fournie ou refuse stale pendant classification. Aucun support
de publication/reprise arbitraire n'est déduit de ce transport.
[Contrat](kernel.md#geometry-resource-transport), [preuves](build.md#geometry-resource-transport).

<a id="java-geometry-resources"></a>
## Façades Java des ressources — T172 P43e

Décision déléguée du 12 novembre : interfaces GroundMesh et VolumeGeometry dans
leurs familles geometry.ground/volume, implémentations internal.runtime.geometry,
codecs internal.transport.geometry. VolumeGeometry distingue la ressource du DTO
historique NavigationContext.Volume sans alias ou qualification dans les méthodes.
La façade expose les services C++ ; aucun parcours, collision ou remesh en Java.

Ground conserve trois choix explicites : build ordinaire, buildReusable demandant
la rétention d'un témoin sous les quotas existants, buildReusing avec un résident
obligatoire. Un résident sans témoin ou non admissible entraîne le build normal
du même backend, pas un retry ou une promesse d'identité ordinale. Les résultats
exposent topologyReused. Le témoin n'est pas garanti quand sa rétention ne tient
pas dans le grant ; pas de cache caché pour rendre le test vert.

Pages bornées avant allocation, métadonnées et résultats immuables copiés ; aucun
MemorySegment natif prêté au public. Volume consomme le classifier dans une arena
de build, puis toutes les queries délèguent au volume possédé. Visitor synchrone
et coopératif, cause d'exception conservée, arrêt et refus distingués. Les mêmes
codecs géométrie/source/variantes servent les contextes historiques et nouveaux.
GeometryHandle partage seulement la mécanique de borrow confiné et close entre
les deux rôles ; les owners natifs ne sont pas remplacés. Les contextes capturent
leurs shared_ptr et leurs callbacks propres, sans retenir la façade géométrique.

Alternatives écartées : reconstruction par contexte, copie complète du tree en
Java, spans hors arena, champs de source/placement ignorés, close via GC et
algorithmes dupliqués. Coûts : O(N) wire/copie pour N éléments de page, O(1) borrow
et conversion d'une cellule offerte ; parcours/build et scratch selon le backend.
VM/allocateur/callback hôte/RSS séparés des bytes wire ; résultats conservés par
l'hôte hors rétention native. Les implémentations externes ne deviennent pas
injectables par le seul fait d'implémenter l'interface : leur raccord reste ouvert.

Trois sources indépendantes reconsultées avant code :
[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
pour le partage explicite et son alternative owner unique,
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
pour confinement/libération déterministe, et
[Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html)
pour les unités/topologie, sans confondre stockage quantifié amont et doubles RGN.
Les garanties spécifiques viennent des headers/owners locaux.
[Contrat](kernel.md#java-geometry-resources), [qualification](build.md#java-geometry-resources).

<a id="shared-composition-geometry"></a>
## Géométrie partagée dans la composition — T172 P43e

Décision déléguée du 12 novembre : conserver les exports et le décodeur/capture
mixtes existants. Chaque domaine sélectionne Construct ou Resident, indépendamment
de ses paramètres de source et placement. Les quatre combinaisons sont prises en
charge ; aucune composition concurrente réservée aux ressources n'est ajoutée.
NavigationGroundDomain/NavigationVolumeDomain possèdent déjà les shared_ptr natifs.

ABI **14** : RgnGroundMeshSource et RgnVolumeGeometrySource ont un tag fermé nommé.
La branche inactive doit être entièrement nulle/zéro ; elle est refusée plutôt
qu'ignorée. Structure à tag plutôt qu'union C pour simplifier le contrôle FFM,
sur le modèle du descripteur de rotation existant. Les deux DTO de domaines sont
migrés, tous leurs offsets sont sondés. Les consommateurs C doivent recompiler ;
Java refuse une bibliothèque ABI 13 avant navigation.

RgnVolumeGeometryInput ne contient que géométrie/révision et caps de build.
RgnVolumeSourceLimits et translation/rotation restent propres au domaine, sans
réglages de build ou classifier factices pour un résident. Le travail et la
conversion utilisent le grant cumulatif du contexte, sans renouvellement local.
Le décodeur sans callback valide/capture les owners résidents sur leur thread ;
builders, samplers et capture sont ensuite sous l'unique fence d'appel natif.

Java utilise les choix scellés GroundBuild/GroundResource et VolumeBuild/
VolumeResource. Les constructeurs depuis NavigationContext.Ground/Volume restent
des conversions explicites ; leurs anciens getters setup() n'ont pas de faux
remplacement sur un résident. Le writer retient les borrows existants jusqu'au
retour C, y compris pendant le build de l'autre domaine. Il libère ces borrows
sur succès/refus ; le contexte conserve les valeurs natives et ses callbacks,
sans retenir une façade géométrique ou une arena d'appel fermée.

Deux résidents : O(1) partage d'owners, aucune copie/parcours du mesh/tree.
P ports, T transferts, R références, K bytes de clés et V variantes : conversion
O(P+T+R+K+V), tables temporaires bornées ; payload préexistant, contrôles std,
allocations hôtes/VM, builds et RSS séparés. Les compteurs de géométrie accessible
ne doivent pas être additionnés par contexte comme de nouvelles allocations.

Trois sources indépendantes reconsultées avant code :
[Core Guidelines, unions avec discriminant et ownership](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines),
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
[Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html).
Elles étayent les contrats de sélection, lifetime/confinement et metadata/unités ;
elles ne certifient ni notre ABI ni la physique. Les garanties précises viennent
des headers et propriétaires locaux. Alternatives écartées : autre moteur/export,
reconstruction par contexte, champs ignorés, source factice, budget renouvelé.
Limites : backends intégrés, accès confiné, callbacks coopératifs, imports externes
et autres opérations unitaires encore ouverts.
[Contrat](kernel.md#shared-composition-geometry), [preuves](build.md#shared-composition-geometry).

<a id="host-ground-topology-import"></a>
## Import Ground possédé — T172 P43e

U09/U19/U25 : un hôte possédant déjà une topologie n'a pas à la rasteriser à
nouveau. Le service importGroundMesh appartient au noyau world/ground et retourne
le GroundMesh existant. Il valide la structure puis possède une copie des trois
tables en doubles locaux ; contextes et agents partagent ce résultat immuable.
Les entrées doivent rester stables pendant l'appel synchrone ; l'upstream natif
doit survivre au résultat et ne pas lancer lors des désallocations.

Décision : contrôler révision, frame/settings, coordonnées et centres finis,
indices, spans d'au moins trois corners, borne déclarée de vertices par polygone
et arêtes non nulles à longueur représentable. Vérifier aussi local→world→local
contre maximumInputError ; une perte excessive est un refus PrecisionLoss.
Les doubles locaux ne sont jamais corrigés, quantifiés ou renumérotés.
Les spans peuvent se chevaucher ; l'adjacency peut être dirigée. Il n'existe pas
de garantie nouvelle de convexité, manifold, intérieur, pente ou clearance.
Le sampler par corps et les modèles/validateurs physiques restent obligatoires.
GroundSettings::valid factorise les règles générales préexistantes ; le backend
Recast conserve ses contraintes de format propres, sans les imposer à l'import.

Sources indépendantes reconsultées le 12 novembre :
[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
pour le partage de propriété,
[rcPolyMesh](https://recastnav.com/structrcPolyMesh.html) pour distinguer topologie
et coordonnées de grille Recast,
[Boost.Geometry is_valid](https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html)
pour distinguer contrôle structurel et validité OGC, potentiellement quadratique.
Ces références motivent le choix, sans certifier notre implémentation. Aucun
code Boost ni nouvelle dépendance n'est intégré.

Alternatives écartées : emprunt durable de tableaux Java, rasterisation avec
perte de précision, copie par contexte/agent, ou validation OGC implicite.
Pour V/P/C records et E corners parcourus dans les spans, temps O(V+P+C+E),
payload retenu O(V+P+C), contrôle de validation O(1) ; E peut dépasser C avec
des spans partagés. Travail cumulatif et quotas de tables/payload sont publics.
Allocateur, contrôle fixe, hôte et RSS restent distincts. Le transport C effectue
sa conversion temporaire sous inputBytes/work ; Java encode sous maximumWireBytes.
Les compteurs voxel inspectés restent nuls puisqu'aucune rasterisation n'a lieu.

ABI 15 ajoute un export et deux DTO, sans changer les layouts précédents.
La façade GroundMesh.importTopology et les contextes simples/mixtes réutilisent
les owners et terminaux de ressources existants. L'adaptation d'une autre
implémentation Volume et les opérations unitaires de géométrie restent ouvertes.
[Contrat](kernel.md#host-ground-topology-import), [qualification](build.md#host-ground-topology-import).

<a id="host-volume-transport"></a>
## Volume externe par le transport C — T172 P43e

U09/U19/U25 demandent un Volume fourni par l'hôte sans reconstruction SVO.
Le noyau possède déjà cette interface substituable : l'adaptateur HostVolume vit
dans transport/geometry/host_volume.cpp, implémente ce rôle et conserve seulement
un descripteur fixe. Les queries et les contextes capturent le même shared_ptr.
Le producteur fournit revision/locate/cell/classify/visit ; il garantit la
partition, la complétude et la sémantique du domaine sous révision. Aucun contrôle
local de réponse ne peut prouver la géométrie d'un producteur mensonger.

Choix de propriété : confinement explicite et Destroy refusé tant que des
captures possèdent le Volume externe, comme les modèles hôtes existants.
Le producteur conserve user/stubs/arena après un refus ; il les libère seulement
après succès. Les ressources construites sans callbacks persistants gardent la
fermeture indépendante de leur handle. La façade Java du producteur devra garder
ses stubs et être fortement retenue par les contextes : elle reste à implémenter.
Alternatives écartées : prêt nu après fermeture, global arena, cleaner sans thread
défini, copie par agent, ou reconstruction SVO. Une lease de release au dernier
shared_ptr serait possible, mais demande un autre protocole de thread/lifetime.

Sources indépendantes reconsultées le 12 novembre :
[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
pour la propriété partagée,
[Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
pour durée de vie et confinement des segments/stubs,
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
pour séparer échange C et libération des ressources du producteur. Aucune
implémentation Arrow ni dépendance n'est reprise. Ces sources motivent le
protocole, pas une certification du code RGN. Les invariants de requête viennent
aussi des usages relus dans VolumeSearchSpace et VolumeMovementSource.

ABI 16 sépare storageKind et declaredExternalBytes des allocations natives.
Les comptes géométriques sont déclarés par l'hôte ; les compteurs de build et de
payload alloué d'entrée doivent être nuls. Le résultat expose le contrôle fixe
mesuré, sans attribuer la mémoire du producteur aux allocations du contexte.
Quatre méthodes complètes réutilisent SourceScope et ses crédits/scratch. Le cap
scratch effectif est le minimum du provider et de la méthode ; locate utilise
le cap du provider puisque son contrat natif n'a pas de paramètre scratch propre.
Chaque frontière d'offre/visiteur comptabilise son travail, sans budget renouvelé.
Un arrêt, un refus work/scratch ignoré ou une cellule offerte invalide restent
mémorisés. Les tokens cessent de fonctionner à la sortie du callback.

Valider booléens, branches inactives, révision, bounds/cellules/profondeurs,
présence, inclusion du point et intersection des offres. fullyKnown interdit
Unknown/MixedUnknown ; il ne signifie jamais Free. Révision observée avant/après,
fenv nearest et erreurs typées restent exigés. Les doubles locaux sont préservés ;
ce contrat n'introduit pas une tolérance de round-trip Volume inexistante.
Temps de glue O(1) par query hors provider, O(K) pour K offres, contrôle retenu
O(1), scratch borné et libéré à la sortie. Coûts provider/allocateur/VM et RSS
restent distincts ; aucune préemption du temps de callback.

[Contrat](kernel.md#host-volume-transport), [preuves et portée](build.md#host-volume-transport).

<a id="java-volume-provider"></a>
## Provider Volume Java et capture de callbacks — T172 P43e

U09/U19/U25 : VolumeGeometry.attach expose le provider réel au contrat C existant,
sans conversion en SVO. VolumeProvider porte révision, quatre queries, trois
résultats typés et un sink. ProviderLimits sépare contrôle natif, scratch et wire
de création/callback. Les cellules, régions, comptes et métadonnées passent par
le codec de famille ; l'hôte garde sa représentation et garantit sa partition.
Le kernel reste l'autorité de navigation et des validations observables.
Le rapport conserve aussi requiredControlBytes sur refus, distinct des allocations
publiées nulles ; 0 signifie que ce besoin natif n'a pas été observé. Le constructeur
précédent des rapports de build est conservé pour les consommateurs existants.

QueryContext appartient à support et conserve les trois opérations techniques
de crédit/scratch. SearchSpace.Context l'étend ; un callback Volume réutilise
SearchCallback et les mêmes tokens natifs. Aucun nouveau protocole d'expiration
ou d'ownership et aucune duplication d'algorithme. Les offres utilisent un slot
réutilisé : O(K) encodage/bytes visités pour K offres, O(1) contrôle retenu hors
provider, VM, Throwable et allocations natives. Wire et scratch ont des quotas
séparés ; une accumulation de données hôtes ne devient pas de la mémoire mesurée.

NativeVolume possède l'arena des stubs externes jusqu'au succès Destroy. Le refus
avec des captures vivantes laisse handle et callbacks utilisables. Les contextes
simples et mixtes gardent une référence forte au seul owner externe ; les plans
et sessions retiennent déjà leur contexte. Après destruction native du contexte,
sa référence forte est retirée. Le build classique garde son classifier temporaire
et sa fermeture indépendante. Pas d'arena globale, cleaner ou copie par agent.

Les diagnostics réutilisent HostCallbacks : une cause transitoire est réinitialisée
après acquisition du borrow ; une cause metadata reste disponible si le garde
natif a mémorisé l'invalidité. Les hooks de root capturent seulement des diagnostics,
jamais le provider ou l'arena. La profondeur des parents n'augmente pas. Le diagnostic
garde aussi un compteur d'entrées : la metadata imbriquée
reste autorisée, un reset pendant un callback refuse REENTRANT avant de toucher
sa cause. Le refus entre deux demandes est donc protégé même sans registre custom.
Les plans conservent leur cause terminale par épisode existant ; une demande sœur peut
effacer le transitoire sans changer l'exception déjà retournée.

Sources indépendantes reconsultées :
[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Elles motivent partage, stubs/retours de struct et libération explicite. Aucun
code Arrow repris. Alternatives écartées : copie d'arbre, façade sans rétention,
nouveau callback framework, supplier capturant tout le provider ou fermeture
de stubs après refus. Les sources ne prouvent ni la géométrie hôte ni notre code.

La présence des résultats doit survivre au codec : une région absente sur READY
ou présente sur refus utilise le sentinel uint32 invalide du protocole existant.
La valeur zéro d'un buffer ne peut donc pas fabriquer Free. Le natif refuse les
branches malformées ; aucun calcul de géométrie n'est reproduit en Java.
Le contrat reste confiné, coopératif et sans préemption du temps de callback.
[Contrat](kernel.md#java-volume-provider), [validation ciblée](build.md#java-volume-provider).

<a id="native-geometry-values"></a>
## Valeurs géométriques natives en Java — T172 P43f

Le raccord conserve les calculs C++ : Vec3 (dix opérations), Aabb (six),
GroundFrame sous six axes, GroundSettings::valid et les helpers valid/direction
des contrôles planaires. Les lectures de composantes et Triangle restent des
données. Les builds/imports/providers, rotations et captures existants gardent
leurs propriétaires ; aucun autre moteur mathématique n'est créé en Java.

Six exports synchrones, deux familles de tags fermées et deux résultats fixes
séparent erreur de protocole, absence optionnelle native et valeur présente,
même fausse ou non finie. Un export par opérateur fragmenterait la surface ;
un dispatcher extensible universel confondrait les rôles. Le batch est différé
jusqu'à un besoin mesuré, sans prétendre que le downcall d'un scalaire est gratuit.
Travail/stack natifs O(1), aucun handle/cache/heap natif ; Java ferme son arena
confinée après chaque appel. L'allocation FFM/VM reste un coût distinct ; aucun
benchmark global ni garantie de latence n'est déduit de cette borne.

Les choix s'appuient sur trois travaux indépendants consultés :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour les ABI/layouts et appels FFM,
[draft C++ expr.eq](https://eel.is/c++draft/expr.eq) pour les opérateurs natifs,
[PBRT Bounding Boxes](https://www.pbr-book.org/4ed/Geometry_and_Transformations/Bounding_Boxes)
pour l'usage et les limites des enveloppes. PBRT réordonne ses corners ; RGN
conserve au contraire son refus natif des bornes inversées. Aucun code repris.
[Oracle Record](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/Record.html)
complète la même source Oracle : equals/hashCode Java restent ceux des records,
et sameCoordinates expose séparément == C++ (+0 == -0, NaN != NaN).

Les valeurs IEEE autorisées ne sont pas filtrées. unit/toLocal/toWorld gardent
leurs absences, classify distingue le point invalide et les enveloppes incluent
le touching sans certifier un solide ou un mouvement. Les méthodes exigeant
Aabb refusent un record Bounds invalide. Les entrées actives C sont capturées
avant effacement de sortie ; les champs/pointeurs inactifs doivent être nuls.
Les paramètres Ground partagent la conversion des douze champs avec l'import.
Les directions planaires conservent les axes entiers natifs et leur règle de
diagonale, sans clamp de transport. ABI 17, anciens layouts inchangés, nouveaux
records entièrement probés ; cap jextract inchangé. Les sources motivent ces
choix, elles ne prouvent pas notre implémentation.
[Contrat](kernel.md#native-geometry-values), [qualification](build.md#native-geometry-values).

<a id="jextract-record-selection"></a>
## Sélection unique des records FFM — T172 P44a

L'audit mouvements révèle des raccords encore manquants ; leurs nouvelles API
ne doivent pas être bloquées par des filtres dupliqués. Le catalogue jextract
de 65151 octets ne laissait que 385 octets sous le cap de 65536. Huit listes
sélectionnaient à la fois les tags et leurs typedefs de même nom ; quatre
callbacks étaient de plus rangés dans les listes de structs.

Décision : sélectionner une fois chacun des **381 tags**, et conserver
explicitement les **60 typedefs** de callbacks/opaques/alias, dont les quatre
callbacks déplacés RgnAcquireSteeringData, RgnAcquireSteeringObservation,
RgnFollowingProgramFrame et RgnAcquireFollowingProgram. Les **357 fonctions**
et **372 constantes** restent sélectionnées. Aucun changement de C/ABI/runtime,
pas de parsing C artisanal dans le build ni de téléchargement de sources.

Trois sources indépendantes consultées :
[OpenJDK jextract Guide](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)
pour filtres distincts de tags/typedefs et génération des alias,
[WG14 N1570 §6.7.8](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)
pour la différence entre un alias de type et un type nouveau,
[Gradle incremental build](https://docs.gradle.org/current/userguide/incremental_build.html)
pour les entrées/sorties et le saut d'une génération inchangée. La documentation
Gradle courante expose ces principes ; le comportement local est vérifié avec
le wrapper 9.7.1 du dépôt. Ces textes ne prouvent pas à eux seuls l'effet des
filtres de notre version de jextract : les noms et SHA256 des **441 Java générés
de chaque OS** sont comparés intégralement à la baseline en mémoire.

Alternatives écartées : relever le cap, retirer des API pour gagner de la place,
sélectionner tout le header sans catalogue ou ajouter un générateur maison.
Une alias de nom différent n'est pas couverte par la seule sélection du tag et
doit rester explicite. Le compteur des filtres n'est pas un compteur d'API
publiques Java, ni une preuve de leur qualification fonctionnelle.

Le fichier d'arguments mesure **49497 octets** par OS, soit **15654 octets**
en moins et **16039 octets** de marge sous le cap inchangé. Construction des
sélecteurs O(R) pour R records, même ordre de complexité et moins de données
encodées ; aucune promesse de vitesse Clang/FFM ou de RAM déduite de ces octets.
Les sorties et outils réutilisent leurs emplacements possédés ; les empreintes
ne créent ni archive, ni SDK, ni copie du généré sur le PC.
[Validation](build.md#jextract-record-selection), [audit des écarts](kernel.md#movement-binding-parity).


<a id="shared-physical-trajectory"></a>
## Trajectoire physique empruntée commune — T172 P44b

U03/U04/U19/U25 demandent que Java consomme les vrais modèles C++ et puisse
valider leur mouvement complet. L'ancien callback RgnValidatePhase transmettait
seulement phase et enveloppe globale. Le sample/bounds du steering fournissait
un précédent utile, mais sa mécanique locale ne devait pas être dupliquée.

Décision : ABI 18 avec token explicite dans RgnValidatePhase ; TrajectoryScope
commun dans transport/movement, composé avec SourceScope. Pas de handle conservé,
registre ou copie de modèle/trajectoire. Les exports steering toujours consommés
délèguent au même scope ; leur ancienne implémentation locale est retirée.
La query suspend le token exposé pendant les appels de modèle/pose. Le contexte
partage crédits et scratch ; erreurs de ressource/cohérence ignorées par l'hôte
restent latched avant acceptation de READY. InvalidInput/invalidSettings,
missingData et phaseLimit sont aussi terminaux ; seuls refused/unsupported
restent des diagnostics géométriques non terminaux. La cause d'un refus PMR
est conservée par le [petit correctif de support](kernel.md#quota-failure-cause).

Java garde MovementValidator pour les validateurs d'enveloppe et ajoute le rôle
fonctionnel WithTrajectory, sans arena de query pour les consommateurs historiques.
Sa vue typée MovementTrajectory expose source/modèle/corps/durée, sample complet
avec contact/support, bounds d'intervalle et checkAnchorBoundary. Le scope interne
ferme ses slots/scratch ; la vue n'est pas closeable et refuse après retour,
hors thread ou pendant une query. Pas de token brut dans l'API publique Java.
Le travail déclaré par le callback représente seulement son travail supplémentaire,
car les queries ont déjà consommé le grant natif. Aucun reset ou double comptage.

Les trois nouveaux records sont fixes, avec détails MovementStatus et diagnostics
de refus/couverture distincts du statut wire projeté. Un sample/bounds n'a de valeur
que READY ; un check peut conserver son diagnostic en refus. La frontière ne porte
que sur le point de référence, jamais sur le corps, ses contacts ou une autorité.
Le validateur hôte reste responsable de sa preuve physique sur tout le mouvement.

Sources primaires indépendantes consultées avant code :
[OMPL, State/Motion validity](https://ompl.kavrakilab.org/stateValidation.html)
sépare validité d'état et mouvement et rappelle le rôle de la géométrie hôte ;
[Oracle, MemorySegment 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
définit confinement et lifetime ; [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
fournit un exemple de frontière ABI avec ownership explicite ;
[Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
justifie la libération par scope. Aucun code, défaut AllValid ou dépendance à ces
bibliothèques n'est repris. Ces textes motivent les choix, les tests vérifient RGN.

Alternatives écartées : échantillonner/copier en Java, handle persistant, accès
ambiant à une trajectoire courante, second framework de callbacks ou validation
réduite aux endpoints. Scope/slots O(1) hors travail des queries, VM et allocations
hôtes ; pas de croissance de slots par query. La frontière native peut demander
O(2^D) queries et O(D) scratch sous quotas existants. Les callbacks restent
coopératifs, sans préemption des allocations ou du temps hôte. Aucun gain de
latence/RSS revendiqué. [Qualification](build.md#shared-physical-trajectory).


<a id="retained-movement-engagement-transport"></a>
## Engagement observé conservé, transport C — T172 P44c

U02/U03/U04/U19/U25 demandent les services natifs dans les bindings, avec
ressources et propriétaires explicites. MovementEngagement conserve déjà un
candidat/programme et son modèle partagé, observation appliquée et numéro de reçu.
Sa copie n'étend pas l'autorité et ses bounds ne promettent pas des effets futurs.
Les consommateurs coordination/trace utilisent déjà executionEngagement ; le
nouvel owner C appelle ce même helper, sans nouveau protocole de mouvement.

Décision ABI 19 : opaque RgnMovementEngagement, capture/inspection/bounds/destruction,
deux records fixes. Capture absente : ABSENT et sorties nulles. Cap de capture
sur sizeof(owner), hors allocateur et stockage du modèle déjà partagé ; query
avec work/scratch explicites, détail MovementStatus exact, présence de bounds,
travail consommé et pic PMR. remaining et bounds viennent du noyau, sans calcul
recopié. Le scope et le thread sont vérifiés avec le CallGuard existant. Le code
partagé des tags détail/refus/couverture quitte trajectory.cpp pour movement/wire.

Capture/inspect ont un coût O(1) hors allocateur, owner de taille fixe et une
référence partagée. La query garde les coûts du modèle et de l'hôte ; aucun coût
constant global promis, aucun budget d'exécution renouvelé. Pas de plan, graphe,
géométrie, cache, table globale ou IO dans la capture. Le C respecte la durée de
vie hôte du C++ : callbacks et données de programme externes restent à maintenir.
La destruction C accepte NULL ; un pointeur non nul détruit ne peut plus servir.

Sources primaires indépendantes relues avant implémentation :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) pour le modèle
partagé et la destruction par le dernier owner ;
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour ABI/stubs et leur arena ; [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
pour une responsabilité de libération explicite entre runtimes sans importer
la bibliothèque. Ces sources motivent la frontière ; le code et les tests RGN
prouvent seulement les garanties ci-dessous.

Alternatives écartées : DTO sans modèle, token emprunté après callback, copie
profonde ou rétention du plan entier, cache global de captures. Un shared_ptr C++
ne conserve pas à lui seul une arena Java. Cette unité C ne ferme donc pas la
façade Java ni P44c : la conservation minimale des stubs hôtes doit être résolue
et qualifiée avant de proposer une capture Java survivant au plan.
[Résultats et limites](build.md#retained-movement-engagement-transport).


<a id="java-movement-engagement"></a>
## Rétention minimale de l'engagement Java — T172 P44c

U02/U03/U04/U19/U25 : Java doit interroger le même snapshot natif après fermeture
du plan. Le shared_ptr C++ garde le modèle, pas son arena FFM. Retenir NativePlan
ou ses entrées géométriques pour cette dépendance serait un couplage inutile.
L'audit des modèles entrants du bridge trouve Interpreter/PoseInterpreter,
SampledModel et HostMovement. Les bounds déclaratifs/échantillonnés sont autonomes ;
PoseInterpreter n'appelle pas son sampler pour ces bounds. Le modèle hôte utilise
ses stubs et doit donc garder leur owner Java.

Décision ABI 20 : MovementEngagement.model() prête le modèle en lecture au bridge ;
RgnHostMovementDefinition reçoit un crochet technique optionnel borrowCallbacks.
rgnEngagementBorrowCallbacks appelle ce crochet pour le modèle hôte sélectionné,
avec CallGuard/thread existants. ABSENT classe un modèle natif autonome ; un hôte
sans crochet refuse UNSUPPORTED. Un crochet hôte qui renvoie ABSENT est refusé
CALLBACK_FAILURE. Ce prêt n'est pas une query de physique et ne modifie ni revision,
ni mouvement, ni autorité. Le contrat C de durée de vie hôte reste explicite.

Le stub Java du modèle publie sa propre racine dans un scope synchrone borné :
un ThreadLocal privé, au plus une racine, refus de scope imbriqué et remove en
close/finally. READY sans racine ou ABSENT avec racine est une incohérence refusée.
La capture Java garde ensuite directement le NativeHostMovementModel sélectionné,
pas le scope de collecte. Aucun registre global de modèles, arena globale,
Cleaner d'autorité, parcours parallèle des catalogues ou copie de géométrie.
Les objets que l'utilisateur capture lui-même dans ses callbacks peuvent rester
vivants avec son modèle : aucune limite de RSS ou de mémoire transitive déduite.

La façade indépendante s'obtient depuis MovementExecution.engagement(Limits).
Info est une copie de faits, consultable après close ; bounds utilise le modèle
natif et des QueryLimits explicites. Les slots FFM fixes sont réutilisés, bornés
à la création, sans buffer croissant par query. Fermeture explicite/idempotente,
thread propriétaire, garde de réentrance et nettoyage avant publication sur erreur.
Le close du modèle utilisateur reste refusé tant qu'une capture native le partage.
Les crédits de query ne renouvellent jamais le grant d'exécution. Le
[catalogue MovementStatus](kernel.md#java-movement-status) est partagé, sans enum
par façade ni calcul natif recopié en Java.

Sources primaires indépendantes relues avant code :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) sur propriété
partagée/libération ; [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
sur stubs liés à une arena ; [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
sur responsabilité de release entre runtimes. [Oracle ThreadLocal 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/ThreadLocal.html)
précise la référence conservée par le thread, d'où le remove obligatoire dans ce
scope court. Ces sources motivent la frontière, pas une preuve de nos callbacks.

Alternatives écartées : retenir tout le plan/monde, demander des racines que
l'utilisateur devrait deviner, accumuler des tables Java par catalogue/profil,
sonder la physique pour capturer une dépendance ou ajouter un effet à revision().
Le mécanisme ajoute O(1) contrôle/racine par modèle et capture, hors VM/allocateur,
coûts des callbacks et ressources du modèle. Aucun gain de vitesse/RAM revendiqué.
Une nouvelle famille de modèles entrant au bridge devra revoir cette classification
et ses dépendances ; aucun transfert de pointeur C++ arbitraire n'est inventé.
[Qualification ciblée](build.md#java-movement-engagement).


<a id="shared-movement-model-owner"></a>
## Propriétaire de modèle commun — T172 P44d

La préparation indépendante doit recevoir tout MovementModel, pas une nouvelle
hiérarchie de comportements du binding. Le propriétaire opaque auparavant nommé
RgnHostMovementModel contenait déjà le thread et un shared_ptr<const MovementModel>.
Il devient RgnMovementModel, sans alias ancien. La factory de callbacks reste
rgnHostMovementModelCreate ; rgnMovementModelDestroy est commune. Le noyau C++ et
ses modèles ne changent pas. ABI 21 oblige les consommateurs C à recompiler et
à remplacer le nom opaque et celui de destruction ; les anciens artefacts ne
sont pas présentés comme compatibles.

Le catalogue fournit une capture du seul modèle sélectionné. La recherche de clé
réutilise find, sans copie du directory, de la clé ou des durées. La création de
trace réutilise convertSampledMove et makeSampledMovement avec scratch PMR fourni,
crédits cumulés et caps distincts pour conversion, modèle/trace et handle. La
probe inspecte tous les champs du nouveau RgnMovementModelReport. Work décrit
la création de trace, conversionPeakBytes son scratch ; handleBytes n'est pas
la taille transitive du modèle, un compteur RSS ou les métadonnées de l'allocateur.
Le constructeur de catalogue conserve les quotas et diagnostics qui lui sont propres.

Deux captures doivent pouvoir libérer leurs références indépendamment. Le refus
use_count != 1 reste donc réservé à l'owner initial des callbacks hôtes : celui-ci
protège une arena externe, tandis que les autres handles ne possèdent pas ces
stubs. Généraliser ce refus à toutes les captures produirait un blocage mutuel.
Le prêt de callbacks existant rend la capsule initiale accessible à la future
façade générique Java ; aucun registre global ni table de racines du monde.
Le C impose toujours à son appelant la durée de vie des callbacks/programmes.
Les callbacks restent synchrones, coopératifs et sur le thread propriétaire.

Sources primaires indépendantes relues : le
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) définit partage
et destruction finale ; [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
lie la validité des stubs à leur arena et décrit les layouts ABI ;
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
illustre un contrat explicite de libération entre runtimes. Aucun protocole Arrow
n'est repris. Ces références motivent la propriété, sans prouver notre code ni
rendre shared_ptr concurrent ou capable de conserver seul un objet Java.

Alternatives écartées : deux familles de handles de modèle, alias host déprécié,
rétention du catalogue entier pour une capture, duplication du convertisseur de
traces ou nouvelle factory déclarative sans quota isolé. Le catalogue existant
construit déjà les interpréteurs sous quota. Le champ historique hosted signifie
ici modèle fourni par l'hôte, interprété ou programmé ; il ne nomme pas un algo.

Complexité : capture O(K log C) en lookup pour clé de K octets et C entrées,
O(1) nouveau stockage ; conversion de S ticks O(S) temps/scratch et copie native
O(S) retenue sous son propre cap. Les commentaires d'implémentation excluent
références antérieures, allocator/VM et callbacks. Aucun gain de performance n'est
déduit de cette généralisation. Elle ne clôt pas préparation générique, endpoints,
statistiques de séquence ni façade Java ; ces raccords restent dans P44d.


<a id="generic-movement-preparation"></a>
## Préparation C générique et endpoints — T172 P44d

Le terminal rgnPrepareMovementSequence consomme les modèles communs et des phases
choisissant objectif général, état explicite ou query d'endpoint. Son input ne
porte aucun paramètre mesh/Volume : états complets, corps, révisions, gravité,
tolérances, pas et quotas explicites. Le sampler de pose optionnel réutilise
RgnSnapshotPoseHost et HostWorld.samplePose pour les déclarations poseFromWorld.
Son absence conserve le refus natif pour un changement d'identité non réalisable.
Aucun modèle de jeu, générateur ou solveur n'est ajouté au transport.

Le helper prepareMovementSequence délègue à MovementSequenceBuilder avec le monde,
checks et grant du RgnPlan existant. L'ancien terminal de séquence déclarée délègue
le même appel après son décodage. Le nouveau terminal possède l'adaptateur de queries
avant la séquence/exécution dans l'ordre des membres ; leur destruction précède
celle du provider. L'exécution reçoit ce provider et relit sa révision lors de la
proposition/admission effective. Geler la révision ou libérer le provider après
prepare masquerait les changements ou invaliderait les callbacks.

Le descripteur de callbacks est copié ; ses données/stubs restent possédés par
l'hôte et vivants à travers plan/exécution. Une révision invalide/exception avant
préparation refuse le dispatch. Une incohérence ultérieure produit le refus stale
du kernel ; le transport ne prétend pas reconstruire une cause que le contrat
C++ de revision() ne représente pas. Le callback resolve reçoit un contexte fixe,
query ID et SourceScope existant : crédits, scratch et échecs ignorés utilisent
le même mécanisme que les autres callbacks. Aucun registre global parallèle.
Le statut de dispatch est distinct du MovementStatus/refusal/état du résultat.

Le rapport copie les statistiques natives, y compris le nombre de phases déjà
préparées et les pics d'une tentative refusée. Source/query, coût et durée de
séquence ne sont renseignés qu'avec une séquence ; aucune sortie partielle n'est
présentée comme un trajet préparé. Le total de travail inclut conversion et kernel,
le compteur work natif conserve sa portée. Conversion PMR et octets fixes plan/
adaptateur/sampler sont distincts des quotas scratch/retenu natifs. Le rapport
reste consultable après transfert à l'autorité, sans validation ou nouveau crédit.
Les anciens entry points qui ne le produisent pas répondent ABSENT à cette inspection.

ABI 22 : les records/exports sont additifs, mais le loader strict doit refuser une
ancienne bibliothèque sans ces capacités avant tout appel. Cette version évite
une seconde négociation de fonctionnalités pendant la refonte. Probes de tous
les nouveaux champs et FFM restent coordonnées. La lecture de probe déduit sa
borne des colonnes attendues, largeur décimale uint64 et fins de ligne : elle ne
relève pas un budget runtime pour accepter davantage de navigation.

Sources primaires indépendantes relues : [draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
pour partage/libération ; [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour durée de vie des stubs/confinement et layouts ;
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
pour responsabilités de libération entre runtimes. Aucune copie du protocole Arrow
ou algorithme nouveau n'en découle. Ces sources motivent l'ownership ; les tests
restent nécessaires pour nos commandes, erreurs, révisions et limites.

Alternatives écartées : branche uniquement host, world/query libérés après prepare,
révision figée, second chemin de préparation/admission et catalogue entier gardé
pour un modèle. Conversion de P phases O(P) temps/scratch PMR, références natives
partagées plutôt que handles C retenus ; coût du kernel, callbacks, programmes
externes et allocator séparés. Pas de promesse de préemption de callback, RSS,
GC Java, performance nouvelle ou physique de pose universelle.

Ce lot C reste un raccord du kernel. La façade Java générique doit encore fournir
ses contrats publics et racines de callbacks/queries après fermeture des entrées.
La préparation individuelle et ses diagnostics doivent être audités avant clôture
de la parité movement ; une séquence ne prouve pas seule la totalité de cette API.


La lecture du diagnostic ABI doit aussi vider le pipe pendant l'exécution de la
probe : attendre sa fin avant de lire bloque sur un petit buffer Windows. Un
lecteur virtuel borné et la même échéance de 30 secondes évitent ce blocage ;
dépassement/timeout tue le seul enfant et ferme les flux. Aucun fichier ou flux
non borné. Sources indépendantes : [Oracle Process 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/Process.html),
[Microsoft redirection de pipes](https://learn.microsoft.com/en-us/windows/win32/procthread/creating-a-child-process-with-redirected-input-and-output)
et [Python subprocess](https://docs.python.org/3/library/subprocess.html) décrivent
les buffers limités et la nécessité de les lire avant/pendant l'attente. Il s'agit
d'un correctif du test de transport, sans budget runtime relevé.


<a id="java-generic-movement-preparation"></a>
## Préparation générique Java — T172 P44d

U03/U04/U19/U25 : MovementModel est le contrat commun des modèles natifs ;
HostMovementModel le spécialise. NativeMovementModel centralise le protocole
thread/arena/borrow/close, sans seconde autorité. Le catalogue capture un modèle
par clé ; la factory sampled appelle makeSampledMovement via le C existant.
Info copie révision, détail et compteurs ; le cap de handle n'inclut pas le
stockage transitif partagé, l'hôte, la VM ou l'allocateur.

MovementPreparation.Request compose phases, targets objectif/état/query, contexte
physique, limites et sampler de pose existant. Report conserve tous les facts
natifs ; Result distingue plan, refus et cause hôte. NativePlan.open reste le seul
owner. Son inspection preparation copie les facts même après transfert à
MovementExecution ; ses octets wire décrivent cette inspection, pas l'ouverture.
Le terminal historique reste une commodité du helper de préparation C++ commun.
MovementRefusal remplace le catalogue imbriqué dans MovementTrajectory : codec
partagé, tags explicites et aucun alias ou calcul physique Java.

Pour P phases : O(P) copies de références/writes et O(P) slots de roots retenus,
après contrôle du compte et de la borne wire ; les modèles et coûts externes
sont séparés. Chaque slot retient la capsule hôte initiale, jamais uniquement un
wrapper dont close vide la racine. Le modèle hôte refuse de fermer ses stubs tant
que le C a des dépendants ; les captures ordinaires se ferment indépendamment.
Le collecteur de prêt emploie PlanningException commun, adapté par l'engagement.
Les échecs passent par le finally de NativePlan, sans plan partiel publié.

EndpointQueries conserve son epoch live. Un seul slot Revision persistant sert
aux métadonnées sous confinement/non-réentrance : O(1) mémoire retenue par lecture,
hors stubs/VM/captures hôtes. Resolve copie son contexte puis réutilise
SearchCallback/QueryContext pour crédits et scratch ; le scope expire au retour.
HostCallbacks conserve les causes. Une exception de métadonnées donne une révision
invalide avec cause, pas un succès inventé. Le sampler de pose réutilise
OrientedFollowingWire ; aucune physique parallèle n'est ajoutée.

Sources indépendantes relues avant code : [draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Elles motivent partage, durée de vie des stubs et release explicite ; le protocole
Arrow n'est pas copié. Alternatives écartées : doubles owners, catalogue entier
retenu, seule racine vidée, slot alloué à chaque lecture, registry/arena globale,
ou générateur Java. Host coopératif et allocations externes restent des limites.
L'[audit movement](kernel.md#movement-binding-parity) garde préparation individuelle,
modèles avancés, insertion de modèles communs et résultats de monde ouverts.
[Qualification ciblée](build.md#java-generic-movement-preparation), pas tout le DSL.


<a id="prepared-movement-transport"></a>
## Candidat individuel et monde physique live — T172 P44e

L'audit U03/U04/U19/U25 distingue préparation/échantillonnage individuels de la
préparation d'une séquence et de samplePending. MovementCandidate copie ses données
mais emprunte modèle/monde. Le HostWorld historique projette la validation et
conserve un epoch fixe ; il ne suffit pas pour les diagnostics/cohérence live.

RgnPreparedMovement conserve le vrai candidat et le MovementModel partagé,
plus les descripteurs copiés d'un adaptateur MovementWorld. Les callbacks et leurs
programmes restent hôte-owned jusqu'à destruction. Aucune géométrie, plan, grant,
commande ou autorité n'est retenu. Prepare appelle prepareMovement puis publie
atomiquement ; inspect copie les facts, sample appelle sampleMovement, avec grants
explicites par tentative et monde courant. Une mutation refuse STALE ; un sample
n'est pas une nouvelle validation corporelle ni une autorisation d'exécuter.

RgnMovementWorldHost lit révision/gravité en O(1) pur ; sa validation retourne le
RgnMovementCheck complet sous TrajectoryScope/SourceScope existants. Dispatch,
statut physique, refus, couverture et source restent distincts. Le check observé
est conservé dans les facts même en cas de refus natif. Les valeurs malformées ou
erreurs ignorées ne deviennent pas READY. La pose réutilise sampleHostPose et une
copie de SnapshotPoseHost. Les codecs candidat/sample sont partagés dans
movement/wire avec modèles hôtes et trajectoires ; leur copie dupliquée disparaît.

Un diagnostic de métadonnées est latched pour l'appel ; le prochain sample
explicitement demandé repart avec ce diagnostic vide et ses propres grants,
sans renouveler un crédit d'exécution ou masquer un epoch changé. L'épuisement
travail/mémoire garde sa priorité. Le handle initial hôte refuse close pendant ses
dépendants ; les captures ordinaires se ferment indépendamment. BorrowCallbacks
réutilise le prêt existant pour la future façade Java, sans registry globale.

Temps/stockage propres O(1) par capture/inspection/libération et taille fixe du
propriétaire/adaptateur rapportée ; calculs natifs/hôtes, allocation, modèle partagé,
captures et metadata allocateur exclus. Scratch reste local à la tentative. ABI
23, quatre records nouveaux avec probes complètes ; aucun algorithme C++ réécrit.

Sources indépendantes relues avant code : [draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
et [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Elles motivent partage, stubs/layouts et release explicite ; aucun protocole Arrow
ou code externe repris. Alternatives écartées : séquence déguisée en candidat,
candidat fabriqué depuis DTO, epoch figé, nouvelle autorité/tokens ou physique Java.
Limites : monde coopératif, géométrie/physique hôte, capacités avancées et façades
restantes de l'[audit](kernel.md#movement-binding-parity). [Qualification](build.md#prepared-movement-transport).


<a id="java-prepared-movement"></a>
## Candidat individuel Java et monde physique — T172 P44e

U03/U04/U19/U25 : MovementPreparation prépare un PreparedMovement natif avec
son modèle commun, sa requête, ses contrôles et limites explicites. Ce terminal
ne fabrique pas une séquence pour remplacer une opération individuelle. Il
inspecte et échantillonne le vrai candidat C++ avant admission, sans créer d'autorité.
Les erreurs wire préalables donnent UNAVAILABLE et zéro statistique native ; les
rapports natifs conservent les vrais detail/refusal/stats et le check effectivement
reçu, distinct d'un succès de préparation. Chaque sample a ses grants explicites.

Request/Candidate/Sample rejoignent MovementModel au lieu de rester sous le modèle
hôte ; le Sample identique de MovementTrajectory disparaît. MovementCoverage est
le catalogue fermé partagé avec le monde, comme MovementRefusal. Codecs communs
pour requête/candidat/sample/coverage/check dans MovementWire, tags explicites sans
ordinal ni alias de compatibilité. Les consommateurs sources/callbacks migrent
ensemble ; les consommateurs Java doivent recompiler après ces changements de
noms binaires. Le contrat C/FFM reste ABI 23.

MovementWorld expose metadata live source/gravité, Check riche sur candidat et
MovementTrajectory, et le PoseSampler existant optionnel. L'hôte reste responsable
du corps/pose/contact/actuation et de sa géométrie. Les outputs metadata C sont
écrits immédiatement, sans slot persistant alloué à chaque lecture. Le callback de
validation réutilise TrajectoryCall et son QueryContext natif ; son nouveau cap
explicite inclut les slots et vues empruntées candidat/check. Le constructeur
historique conserve son cap structurel exact. Scopes/scratch expirent au retour,
erreurs ignorées latched, aucun pointeur C livré à l'hôte.

NativePreparedMovement possède un handle et son arena de stubs ; le C possède le
candidat, modèle partagé et copies des descripteurs. La capsule initiale du modèle
hôte est conservée séparément du wrapper de capture qui peut se fermer. Le modèle
hôte initial refuse close pendant ses dépendants. Les wire buffers sont temporaires
et plafonnés ; rapport/statistiques copiés ne retiennent pas l'owner. Création,
inspection, sampling et destruction sont confinés/non réentrants et nettoient les
ressources sur refus. Sampling ne recertifie pas le corps et ne publie aucune commande.

Les callbacks predict/sample/bounds du modèle hôte conservent désormais une cause
bornée dans HostCallbacks, protégée par enter/leave. Le candidat compose ce seul
diagnostic avec ses callbacks monde via les hooks existants ; ces hooks retiennent
le sink, pas un provider ou une arena. Reset avant une nouvelle opération inactive,
jamais pendant un callback ; la cause copiée du résultat survit à l'opération.
Les capacités optionnelles conservent leur déclin. Le [correctif de metadata C](build.md#movement-world-metadata-failure)
évite qu'un callback secondaire masque une erreur de provenance initiale/tardive.

Coût propre O(1) objets/refs/slots par appel, sans croissance de metadata retenue ;
modèles, physique hôte, allocations, VM et captures externes exclus. Caps distincts
native handle, wire/callback, scratch et travail ; aucun graphe/plan copié ou
budget d'exécution renouvelé. Sources indépendantes relues avant code :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) et
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Elles motivent stubs/layouts, partage et release, sans code externe repris.
Alternatives écartées : DTO hôte ou Sample dupliqués, statut seul sans check,
nouveau protocole de trajectoire/quotas, wrapper vidé comme unique racine,
metadata allouée à chaque lecture et calcul physique Java. Limites restantes dans
l'[audit](kernel.md#movement-binding-parity) ; [qualification ciblée](build.md#java-prepared-movement).

La sélection Java du PoseSampler précède l'encodage et possède sa frontière d'erreur :
une exception hôte (y compris PlanningException) rend CALLBACK_FAILURE avec cause
originale et UNAVAILABLE/statistiques nulles, car le natif n'a pas été appelé.
Elle ne peut être absorbée par le catch de quota wire. Les mêmes finally ferment
arena/prêt de modèle ; le sampler copié rejoint ensuite les stubs existants.

<a id="movement-snapshot-callback-loans"></a>
## Prêts de modèles des snapshots — préalable T172 P44f

Les insertions Java de modèles communs exigent de conserver les capsules initiales
de callbacks, même après fermeture des wrappers de capture. Le résolveur natif
reste seul propriétaire de la sélection : ses configurations ne conservent pas
le catalogue complet. Un profil peut détenir une configuration principale et
une configuration de réparation distincte.

Trois exports ABI **24** donnent accès aux slots réellement possédés : prêt par
index d'entrée de catalogue, compte des modèles de profil, prêt par index aplati
configuration puis réparation. Ordre stable pour le snapshot ; doublons de racine
possibles. Chaque opération coûte O(1) temps/stack propres, sans allocation de
table, clone de modèle ou nouvelle autorité. Le callback hôte et les coûts VM
restent exclus. Le prêt réutilise borrowHostMovementCallbacks et CallGuard.

ABSENT désigne un modèle sans callbacks, UNSUPPORTED un hôte sans hook, INVALID
un index hors snapshot. Mauvais thread et réentrance sont refusés. Un prêt ne
change pas les compteurs de recherche et ne renouvelle aucun grant. La future
capture Java parcourt N slots sous quota et conserve H racines distinctes,
H <= N ; elle ne doit ni reproduire les remplacements du résolveur ni retenir
un ancien catalogue/builder pour masquer une durée de vie manquante.

Alternatives écartées : map Java clé-modèle, captures intermédiaires par clé,
catalogue complet retenu et visiteur natif alloué. Sources indépendantes relues :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Aucun code externe repris. Elles motivent ownership/stubs/release ; les tests
qualifient nos index et refus. Aucun record ajouté, cap jextract inchangé.
Ce préalable ne généralise pas encore Hosted/HostedMove et ne ferme pas la parité.

<a id="java-shared-model-insertion"></a>
## Insertion Java commune et capsules retenues — T172 P44f

U03/U04/U19/U25 : Hosted et HostedMove acceptent désormais MovementModel,
y compris déclaration capturée et trace échantillonnée. Les codecs utilisent
le handle C commun ; un modèle réinséré demeure opaque aux surcharges de
sa description. Pas de physique Java ou de définition reconstruite.

NativeMovementModel collecte les capsules initiales avec les prêts de slots
natifs. READY exige une vraie capsule ; ABSENT n'en fournit aucune ; les autres
statuts et les incohérences refusent la publication. Le compte est contrôlé
avant visite/allocation Java. N slots déjà bornés par les caps natifs, H capsules
distinctes : temps attendu O(N), temporaire/retenu O(H), H <= N. IdentityHashMap
évite equals/hashCode hôtes ; la liste finale est immuable. Coûts VM/allocateur,
stubs/hôtes et calculs natifs exclus ; metadata distinctes des crédits algorithmiques.

Le catalogue capture ses vrais slots après succès C. derive recapture le
résultat natif et retire les anciennes racines remplacées ; share réutilise
la liste en O(1). Le profil et chaque configuration de requête capturent les
seuls modèles sélectionnés dans leurs snapshots principal et de réparation.
Le prêt ProfileAccess transmet ces listes aux plans/sessions Ground/Volume/mixte
et aux phases locales de steering, dans le retainedInputs déjà existant.
Un wrapper de capture ou un profil fermé ne constitue jamais l'unique racine.
Les fermetures libèrent les références après destruction native réussie ; une
capture refusée détruit l'owner C non publié via ses finally existants.

Le contexte MovementSource détient le catalogue disponible natif : ses
propositions peuvent utiliser chaque entrée, même non sélectionnée par un profil.
Il conserve donc le snapshot de capsules disponible. SourceSetup transfère ce
seul snapshot puis le vide ; son diagnostic conservé ne garde pas l'ancien
catalogue ou les tables de setup. Les requêtes adoptent les snapshots de profil
et de connecteur après succès C seulement. Les plans/sessions prennent leurs
propres références immuables au moment d'open, en O(1), avec les scopes de monde
et diagnostics déjà possédés. Le connecteur conserve le snapshot sélectionné de
son profil de configuration ; ce lot n'en prétend pas un filtrage par modèle
unique. Aucun tableau de géométrie, profil Java fermé ou builder ajouté comme racine.

Alternatives écartées : wrappers vidés, registry globale, map Java clé-modèle,
ancien catalogue complet pour un profil, modèle cloné ou résolution des patches
Java. Sources indépendantes relues avant code : [draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Le choix d'identité s'appuie aussi sur [IdentityHashMap](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/util/IdentityHashMap.html).
Aucun code externe repris ; aucune propriété de quotas/lifetimes déduite de ces
seuls textes. Limites : confinement, coopération hôte, trace discrète, pas de
nouvelle permission physique ou autorité. Les autres écarts de l'audit restent ouverts.

<a id="host-model-physical-context"></a>
## Contextes physiques des modèles hôtes — T172 P44g

U03/U04/U19/U25 : predict/sample/bounds Java reçoivent QueryContext sur le vrai
WorkContext natif. ABI **25** remplace available/used des trois callbacks C par
le token existant. Result Java ne porte plus work ; chaque callback consomme
explicitement ses crédits. Les délégations ne re-déclarent pas un travail déjà
consommé. Un dispatch natif est facturé séparément, une seule fois. Fixtures et
consommateurs compilés migrent ensemble ; aucun ancien overload conservé.

ModelScope est un emprunt stack au-dessus de search_wire::SourceScope : mêmes
remaining/consume/scratch, latch et token, aucun nouveau registre ou allocator.
Les tokens parent/trajectoire sont masqués pendant les callbacks imbriqués.
Les allocations scratch natives retournent au propriétaire au retour ; les vues
Java confinées expirent simultanément. Le ModelCall Java réutilise SearchCallback
et des slots fixes alloués au besoin ; son cap structurel découle des layouts,
aucun réglage comportemental caché. Les scopes techniques ne donnent ni source,
workspace ni délégation de recherche au modèle.

Le champ C evaluateInWorld optionnel utilise la signature evaluate existante.
Sans ce hook, le fallback appelle evaluate avec le même grant et sans prêt monde.
Java expose sampleInWorld et son fallback sample. Deux exports, sans nouveau
record, observent les metadata et samplePose du modèle/candidat courant. La source
est contrôlée avant/après la query ; temps invalide, mutation et erreurs fatales
sont mémorisés même si le modèle ignore le refus. UNSUPPORTED pose reste un déclin.
Le token du modèle est suspendu pendant les queries de monde. Aucune autorité
ni validation de corps n'est fabriquée par un sample réussi.

MovementWorld.View Java expose metadata/samplePose pendant ce seul callback.
Elle n'autorise pas validation récursive, préparation ou actuation. Le monde
propriétaire certifie le corps après les calculs du modèle. C++ garde son
MovementWorld complet ; la vue Java ne prétend pas accepter une trajectoire
arbitraire fabriquée en Java pour une validation depuis sampleInWorld. Les queries
spécifiques de géométrie restent des services hôtes explicites.

Coûts propres O(1) stack/slots par callback/query, sans croissance retenue ; N
octets scratch et B blocs restent sous le grant existant, libération O(B).
Coûts d'allocator, conversions, physique hôte et VM exclus. Alternatives écartées :
contexte Java simulé, seconde facturation Result.work + consume, nouveau registre
ou monde possédé, validation récursive. Sources indépendantes relues avant code :
[draft C++ memory_resource](https://eel.is/c++draft/mem.res),
[Oracle Arena/FFM 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Aucun code tiers repris. Ces textes motivent allocation, expiration et ownership ;
les tests prouvent nos refus/lifetimes. [Qualification](build.md#host-model-physical-context).
Sampler indépendant du builder et checks historiques restent dans l'audit.

<a id="jni-binding-refoundation"></a>
## Refonte du transport Java — T172 P45

**Contexte et statut.** L'utilisateur autorise la reconstruction du binding et
propose JNI. JNI direct vers les contrats C++ est retenu pour la refonte après
la [preuve ciblée](build.md#jni-movement-foundation). Le [premier raccord public](build.md#jni-public-values)
migre valeurs et chargement ; les autres familles restent FFM/ABI25 dans la même
bibliothèque. La parité globale et le remplacement complet restent ouverts.
Le DSL natif, les algorithmes et les exigences de parité
restent les mêmes. Une ABI C générique n'est pas une exigence U25.

**Constat local.** NativeMovementModel conserve une racine HostMovementModel ;
NativeHostMovementModel possède la collecte ThreadLocal de ces racines. Côté C,
borrowHostMovementCallbacks reconnaît le type concret HostMovement. Cette
spécialisation complique l'ajout d'un sampler indépendant et se propage aux
consommateurs. C'est une dette de notre conception, pas une incapacité de FFM.
Le nombre de fichiers seul ne permet pas de juger l'architecture.

**Organisation cible.** Dans l'unique module rgn-java-bindings :

```text
src/main/cpp/jni/
  support/                 références JNI, appels, erreurs, conversions communes
  movement/                adaptateurs des contrats de mouvement C++
  planning/                recherche et réparation natives
  motion/                  smoothing, steering, avoidance natifs
  navigation/              profils, demandes, plans et sessions natifs
src/main/java/rgn/
  <familles publiques>/    valeurs typées et DSL, aucun algorithme recopié
  internal/jni/
    support/              fermeture, confinement et vues d'appel communes
    <familles>/           déclarations native et délégation seulement
```

Créer ces dossiers avec leur contenu utile. Les adaptateurs traduisent les
contrats ; ils ne refont pas les résolveurs ou la navigation. Un propriétaire
natif partagé retient l'adaptateur du callback, qui retient sa référence Java.
Fermer un handle d'entrée ne détruit pas les captures natives encore vivantes.
Les emprunts n'ajoutent aucune autorité et n'échappent pas à l'appel.

**Fondements et alternatives.** Trois travaux indépendants étayent cette synthèse :

- [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
  documente les appels depuis C++, les références globales libérées explicitement,
  les références locales et JNIEnv confinés, ainsi que les exceptions. Cela
  permet de placer la rétention Java auprès de l'objet C++ réellement capturé.
- [Draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) définit
  la destruction au dernier propriétaire. Cette propriété sert notre rétention
  native ; elle ne collecte pas les cycles entre les deux runtimes.
- [SWIG Java](https://www.swig.org/Doc4.4/Java.html) illustre proxies, shared_ptr
  et callbacks virtuels/directors, avec coûts, propriété et exceptions à traiter.
  Générer du JNI est possible ; cela ne génère pas automatiquement notre DSL
  idiomatique, nos quotas ou nos contrats de capture.

[JavaCPP](https://bytedeco.org/javacpp/apidocs/org/bytedeco/javacpp/package-summary.html)
illustre une autre génération JNI avec runtime Pointer/Deallocator/PointerScope.
L'adopter ajouterait un runtime ; ce n'est pas retenu par défaut. SWIG demanderait
aussi de qualifier les conversions de nos types C++ et les politiques de vie.
Pour la preuve, [javac -h](https://docs.oracle.com/en/java/javase/25/docs/specs/man/javac.html)
génère seulement les signatures, et les adaptateurs sont écrits explicitement.
Ne pas construire un générateur maison pour éviter cette revue.

Conserver [FFM Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
serait viable en corrigeant la rétention actuelle ; il apporte les downcalls et
upcalls sur ABI supportée. Pour notre API C++ riche, JNI direct permet d'éviter
notre projection C publique intermédiaire côté Java. C'est une hypothèse de
réduction de maintenance, pas une preuve de meilleures performances.

**Invariants.** Références JNI gérées par RAII ; pas de JNIEnv transporté entre
threads. Erreur Java originale conservée après nettoyage natif ; aucune exception
C++ ne traverse JNI. Les scopes transmettent les vrais crédits/scratch et gardent
les refus latched. Aucun pointeur ou buffer natif périmé exposé au consommateur.
Close déterministe, confinement/réentrance explicites ; les cycles Java/native
restent possibles si le callback capture son propriétaire et doivent être traités
par la politique de fermeture. Pas de promesse de collecte automatique.

**Passage à la migration.** Une preuve ciblée doit préparer/échantillonner un
vrai MovementBuilder avec sampler Java partagé et qualifier cinq catégories :
valeurs/replay, ownership, refus/causes, ressources, scopes/threads. Elle reste
hors livraison publique. Ensuite migrer par famille complète, retirer chaque
ancien chemin et ses registrations ensemble. Aucun backend sélectionnable en
production pour conserver indéfiniment les deux implémentations. L'ABI C ne sera
supprimée qu'après audit builds/CI/scripts/tests/consommateurs. Mesurer traversées,
allocations et mémoire avant toute affirmation de gain ; aucune mesure nouvelle
ou qualification complète n'est revendiquée ici.

**Résultat P45.** La preuve appelle directement MovementBuilder, prepareMovement
et sampleMovement avec le même sampler Java partagé après fermeture des handles
d'entrée. Cinq catégories passent sur chacun des deux OS sous -Xcheck:jni.
Elle reste dans les tests : ce résultat autorise la migration, sans transformer
la fixture en API publique. Les accès scratch par JNI par octet ne sont pas un
choix de production. Quotas retenus de factory, cycles, nettoyage hors thread,
packaging et consommateurs publics restent à qualifier pendant la migration.

<a id="jni-common-support"></a>
### Fermeture des dépendances et support commun — P46

L'audit des références aux prêts/racines trouve onze fichiers Java directs :
NativeMovementModel, NativeHostMovementModel, NativeMovementEngagement,
NativePreparedMovement, NativeGenericPreparation, NativeMovementCatalogue,
NativeNavigationProfile, ProfileAccess, NativeNavigationContext,
NativeAgentPlanRequest et MovementCatalogueWire. Les valeurs natives correspondantes
sont capturées dans les modèles/candidats, catalogues/profils, contextes/agents,
plans/sessions et engagements. Remplacer seulement le handle de modèle demanderait
un prêt RgnMovementModel temporaire dans tous ces chemins. Cette passerelle
n'est pas ajoutée : construire le support commun, puis migrer cette fermeture.
L'audit transitif inclut aussi les helpers Vec3/Bounds/rotations, actuellement
raccordés à GeometryOperations/FFM, et le propriétaire de chargement de bibliothèque.
Les calculs restent C++. Un callback doit pouvoir appeler une opération de valeur
pure : le garde d'exception JNI est commun, la barrière de réentrance s'applique
aux opérations propriétaires. Une valeur n'ouvre pas un second Call et ne remplace
ni le scope courant ni son premier diagnostic. Ce cas est vérifié dans le banc.

Le support JNI possède appels/erreurs, références globales et scopes de ressources ;
aucun statut ou calcul de mouvement n'y entre. Les frames locales sont bornées
par appel ; le Throwable original remonte dans la frame parente avant nettoyage.
Les références globales gardent JavaVM et obtiennent JNIEnv sur le thread courant ;
un thread de nettoyage natif peut être attaché temporairement comme daemon et
détaché uniquement s'il a été attaché ici. La VM doit survivre aux références.
Un échec d'attachement dans un destructeur est fatal : aucune fausse libération.
Cela ne permet pas de dispatcher les callbacks métier sur des workers arbitraires.

QueryContext garde ses MemorySegment : allocation native empruntée, Arena Java
confinée fermée avant libération C++. Aucune copie/codec C ou invocation Linker,
aucune traversée JNI par octet ; les API mémoire FFM restent utilisées pour les
accès vérifiés. Les refus natifs restent mémorisés même si l'hôte intercepte leur
exception technique ; une autre exception Java conserve son identité. Pas de
nouvelle surface scratch publique à maintenir. Les scopes natifs sont locaux au
thread avec identités non réutilisées et suspension explicite pour une query
imbriquée ; il n'y a pas de registre de sessions/callbacks global extensible.

Alternatives : Java roots par consumer, référence locale conservée, buffer brut
non invalidable, nouvelle API de wrappers ou JNI par accès. Fondements indépendants :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft C++ PMR](https://eel.is/c++draft/mem.res),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
[Invocation JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/invocation.html)
et [MemorySegment/Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
précisent ces mécanismes sans constituer deux autres sources indépendantes.
Le support est d'abord consommé par le banc réel, avec retrait de son ancien
protocole dupliqué ; il n'expose pas un second backend public pendant la migration.

**Réalisation.** Call/LocalFrame, GlobalReference et QueryScope vivent dans
src/main/cpp/jni/support ; NativeOwner et NativeQueryContext dans l'équivalent
Java. Le banc consomme ces propriétaires réels et a supprimé ses Entry, Reference,
Scope, Context et Scratch spécifiques. Les statuts métier restent dans l'adaptateur
de mouvement, pas dans support. Le chargement/publication des peers et la fermeture
publique complète du graphe restent à migrer. [Qualification ciblée](build.md#jni-common-support).


<a id="jni-public-values"></a>
## Valeurs publiques, chargement et build ciblé JNI — T172 P46

**Contexte.** Les callbacks de mouvement consomment Vec3, Bounds et les repères.
Leur helper FFM et le chargeur bloquaient un raccord public JNI autonome. Migrer
cette dépendance sans handle avant la fermeture des propriétaires évite un prêt
C RgnMovementModel transitoire. U03/U07/U14/U25 restent portés par le même C++.
Cette coupe n'achève ni la migration ni le grand DSL.

**Décisions.** Les terminaux JNI prennent et construisent les records publics,
avec getters/champs/constructeurs vérifiés. Les enums se comparent explicitement
par identité de constante, sans ordinal comme protocole. Record/construct/Optional
vivent dans jni/support ; conversions Vec3/Bounds dans jni/geometry ; contrôles
planaires dans jni/motion. Les Java internes déclarent les méthodes et composent
Optional ; les calculs sont les vrais Vec3/Aabb/GroundFrame/GroundSettings,
RigidRotation et PlanarControls du kernel. Aucun algorithme Java ajouté.

Les références de classes sont locales, bornées par les valeurs fixes, sans cache
global retenant le ClassLoader. Les erreurs JNI et exceptions en attente sont
vérifiées avant tout nouvel appel JNI ; invokeValue conserve les exceptions Java
et permet les calculs purs imbriqués dans un callback. Le travail et les références
natifs par opération sont O(1), hors coûts VM/allocations Java ; aucune amélioration
CPU n'est déduite de ce choix. Un cache futur exigerait mesure et gestion de vie.

javac -h génère les déclarations du main avant configureNative. Les huit unités
JNI compilent dans un OBJECT target inséré dans l'unique rgn_java : un seul kernel,
aucune seconde bibliothèque, options des transporteurs C conservées. NativeLibrary
charge une seule localisation canonique par ClassLoader. JNI_REVISION=1 appartient
à sa déclaration @Native, reprise par le header généré ; NativeCompatibility.ABI
est généré depuis l'unique rgnAbiCurrent=25 du header C. Le chargeur vérifie les
deux via JNI, sans importer RgnNative. DLL/JAR doivent rester appariés. Une DLL
C-only sans ces exports est refusée en LinkageError avant toute navigation.

Le build commun expose buildProduct pour les cibles déclarées. Kernel nativePackage
et binding/packaging/tests Java utilisent rgn_kernel/rgn_java seulement. Les probes
ABI et de parité possèdent leurs cibles explicites. buildNative/testNative restent
la campagne native complète ; Studio conserve son chemin de construction existant.
Les objets/libs/arbres configurés sont réutilisés, sans copie de SDK par relance.

**Retrait.** GeometryOperations et PlanarControlsWire Java disparaissent, ainsi que
leur dossier vide et les six downcalls FFM/19 constantes sans usages. RotationWire
ne conserve que les codecs encore requis par les placements mixtes/régionaux.
Les DTO de layout C et les exports encore testés/consommés restent actifs : supprimer
leur implémentation avant la migration des consommateurs casserait les contrats.

**Alternatives et sources indépendantes.** Réencoder les buffers C conserverait
le protocole que l'on retire ; recopier les maths en Java créerait deux autorités ;
un cache JNI global impose une rétention de classes ; une seconde DLL dupliquerait
la composition ; reconstruire tous les tests à chaque JVM consomme disque/temps.
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html)
fonde références locales, exceptions, GetFieldID et NewObject ;
[Gradle CompileOptions](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.compile.CompileOptions.html)
porte headerOutputDirectory et la génération par compilation ;
[CMake target_sources](https://cmake.org/cmake/help/v3.23/command/target_sources.html)
compose les objets dans la même bibliothèque. Complément du même éditeur Oracle :
[javac -h](https://docs.oracle.com/en/java/javase/25/docs/specs/man/javac.html).
La page Gradle courante consultée décrit 9.9.1 ; le fonctionnement réel de
headerOutputDirectory est qualifié localement avec 9.7.1, sans dépendance ajoutée.

**Limites.** Les propriétaires modèles/catalogues/profils/contextes/plans/sessions
et les autres familles restent FFM/C25. Les MemorySegment/Arena vérifiés ne sont
pas supprimés par principe : QueryContext les utilise pour les vues scratch.
Pas de qualification de GC/unload de ClassLoader, Studio, serveur Paper, performance
ou parité complète. [Résultats ciblés](build.md#jni-public-values).


Le [prérequis d'allocation possédée C++](kernel.md#owned-movement-allocation)
permet maintenant à l'adaptateur de modèle et à son sampler de partager une vraie
ressource bornée avec conservation jusqu'aux dernières références faibles.
Ce raccord ne publie pas encore les propriétaires Java migrés.


<a id="jni-model-adapters"></a>
## Adaptateurs de modèles JNI possédés — T172 P46

**Contexte.** Le [graphe de captures](#jni-common-support) ne peut pas être remplacé
par un prêt C RgnMovementModel de plus. Le [builder à ressource possédée](kernel.md#owned-movement-allocation)
fournit désormais l'allocation réelle. Cette étape implémente les substitutions
C++ MovementModel et MovementPoseSampler, consommées par le banc, avant le raccord
ensemble des terminaux publics et de leurs propriétaires. Elle ne livre pas encore
la fermeture publique des modèles/catalogues/profils/contextes/plans/sessions.

**Organisation.** jni/movement/callbacks possède HostModel/PoseSampler et le dispatch ;
values possède les conversions typées ; context possède l'emprunt physique du
candidat. Le Java internal/jni/movement n'effectue que dispatch, fermeture de vue
et délégation au QueryContext existant. MovementPoseSampler expose le vrai contrat
de callback C++ sous forme d'interface Java, pas une imitation HostMovementModel.
Son terminal de construction/sélection public reste à porter. Les algorithmes,
la physique et le DSL restent C++ ; aucune branche de comportement hôte ajoutée.

Les records Request/State/Revision/Candidate/MovementPhase et les résultats
Program/Sample/Bounds passent directement entre JNI et C++, sans DTO C. Identités,
body/support/hostState/extension préservent leurs 64 bits ; OptionalLong distingue
absence et support présent de valeur zéro. Enums mappées par constantes explicites,
jamais ordinal. Null/mauvais résultat et sample non fini sont refusés. CubicReference
vérifie contrôles finis, origine et extrémité ; retarget/advance restent des capacités
pures, jamais une preuve de mouvement effectué.

**Propriété.** Chaque adaptateur natif capture ses GlobalReference réelles auprès
du modèle partagé : classe de dispatch, callback et Thread Java ; HostModel ajoute
les capacités. Partager le modèle ne duplique pas ces racines. Il ne retient pas
une façade NativeOwner Java ou une liste de racines par consommateur. Ces objets
et leurs contrôles partagés utilisent SharedResourceAllocator sur le PMR fourni.
Le cap natif exclut cellules JNI/VM, stockage hôte et contrôleur de quota séparé.
La VM et l'upstream conservent leurs contrats de durée de vie.

Le contrôle d'owner compare Thread.currentThread au Thread Java capturé, pas au
carrier C++ : un thread virtuel peut se suspendre entre deux appels et changer de
carrier. JNIEnv vient du Call courant. Cela n'autorise ni appels concurrents ni
callbacks métier arbitraires depuis un worker ; la libération des références garde
le mécanisme JavaVM existant. Un test de suspension entre étapes est qualifié,
sans prétendre forcer tous les choix de carrier du scheduler.

**Appels et monde.** Dispatch compose Call/LocalFrame/QueryScope existants, avec
96 slots structurels pour deux candidats et un résultat. O(1) état natif fixe par
appel, hors VM/hôte/allocateur ; B allocations scratch gardent le coût O(B) et leur
comptabilité existants. ModelScope est emprunté au thread courant, sans registre
retenu. metadata/samplePose observent le vrai monde du candidat avec contrôle de
révision avant/après. Une query imbriquée suspend le parent en partageant ses vrais
crédits/scratch. Erreurs de ressources/cohérence/producteur ignorées restent finales.
Les capacités noexcept capturent les exceptions Java avant retour ; l'owner garde
la première cause et son identité après PopLocalFrame.

**Publication.** support/objects.publishPeer garde un unique_ptr jusqu'à ce que
le constructeur Java et le graphe de résultat fourni aient réussi, puis transfère
l'ownership. Les constructeurs internes ne se publient pas et n'enregistrent pas
un nettoyage avant retour. Un constructeur de fixture lançant une OOME précréée
vérifie rollback et identité de cause, sans hook dans le produit. Le banc retire
son ancien Pose/dispatch et create-long-puis-new ; il compile le main Java comme
consommateur, sans recopier les classes de support. Ses seuls headers propres
viennent de Foundation, les autres de javac -h main. Un seul DLL de test/OS,
sans installation/package ou choix d'un deuxième backend public.

**Sources, alternatives et limites.**
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html)
fonde références/frames, signatures, pending exceptions et construction ;
[ISO allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create)
fonde allocation possédée et absence de publication en exception ;
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html)
illustre propriété séparée, threading et exceptions de callbacks. Pour l'identité,
[Thread25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/Thread.html)
et [OpenJDK Loom/JVMLS2023](https://cr.openjdk.org/~alanb/jvmls2023/loom-jvmls2023.pdf)
explicitent la différence thread virtuel/carrier. Aucun runtime tiers ajouté.

Racines Java par consumer, DTO C, faux sampler hôte, JNIEnv conservé, thread natif
comme identité Java et support de fixture dupliqué sont écartés pour leurs coûts
ou durées de vie incorrects. Le banc déclare un monde vide et un service de pose
déterministe : pas de qualification body/contact/actuation/Studio/Paper générale,
pas de gain CPU/RSS. Les API publiques propriétaires utilisent encore FFM/C25 ;
JNI1 inchangé, parité globale ouverte. [Preuves ciblées](build.md#jni-model-adapters).

<a id="jni-movement-owners"></a>
## Propriétaires JNI de modèles et préparation — T172 P46

U03/U07/U14/U25 : le modèle reste un objet C++ partagé, avec ses références
Java de callbacks et sa ressource PMR possédée. NativeModel possède un ModelPeer
contenant ce shared_ptr et des faits copiés. Création déclarative avec sampler
indépendant, modèle hôte et trace échantillonnée passent directement par les
builders natifs. share crée un peer sous sa propre limite, sans reconstruire
le modèle ni renouveler ses crédits. La fermeture de la façade source ne détruit
pas les captures natives survivantes. Aucune liste de racines Java par consumer.

MovementDescription appartient maintenant à rgn.movement, car le catalogue et
la création autonome consomment les mêmes données. L'ancien record imbriqué est
retiré et ses consommateurs migrés, sans alias. Les validations numériques et
la physique restent dans les builders C++. Il s'agit d'un changement de source
pendant la refonte, pas d'une promesse de compatibilité d'un SDK publié.

NativePrepared possède le vrai candidat, le modèle et un World adapté embarqué.
World retient l'hôte et sélectionne une seule fois son provider de pose. Les
révisions/gravity restent live ; un sampling stale refuse sans changer les faits
immuables de préparation. validate reçoit la vraie MovementTrajectory C++ via
NativeTrajectory : sample, bounds et checkAnchorBoundary utilisent le kernel,
les crédits et le scratch de l'appel. Les scopes parents sont masqués pendant
les requêtes imbriquées, puis rétablis ; aucune nouvelle autorité ou allocation
persistante de scope. Une couverture endpoints ne certifie jamais le corps entier.
L'hôte reste responsable de ses hitboxes, contacts et capacités d'actuation.

Le support Dispatch existant est partagé dans movement/detail, sans second
protocole de callbacks. Il vérifie l'identité du Thread Java, y compris pour un
thread virtuel qui change de carrier. Les références globales ne retiennent
jamais JNIEnv. La trajectoire ferme ses vues Arena avant de libérer le scratch ;
le token natif interdit aussi l'accès parent suspendu, périmé ou d'un autre thread.
Les refus techniques/cohérence mémorisés ne deviennent pas READY si l'hôte les
ignore. Les refus géométriques attendus restent des diagnostics.

Les résultats PreparedMovement.Result/Sampling retiennent la première cause Java
et les statistiques natives. Call.resultOwnsCause acquitte cette référence
seulement après construction vérifiée du résultat la contenant ; les autres
appels gardent la propagation existante. publishPeer conserve le unique_ptr
jusqu'à construction du graphe Java final : pas de transfert anticipé au seul
constructeur du proxy. Une erreur de publication annule la possession native.

Les caps comptent les peers, le stockage modèle/contrôle et les conversions PMR.
Une trace respecte à la fois son cap propre et le solde du cap total de création ;
la liste Java est copiée sous une frame locale par élément, et sa taille est
revérifiée. O(N) crédits/scratch/copie pour N ticks, O(1) références JNI locales.
Les ressources de création/capture et de préparation/sampling sont distinctes.
VM, hôte, métadonnées d'allocateur et contrôleur de quota restent exclus, comme
dans les contrats C++. JNI n'a aucun buffer wire : les champs historiques de
rapport wireBytes valent zéro ; les anciennes limites wire ne deviennent pas
une estimation arbitraire du heap JVM.

Sources indépendantes revérifiées : [Oracle JNI, références/frames/exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[ISO C++, possession shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java, proxies/directors et exceptions](https://www.swig.org/Doc4.4/Java.html).
Le choix local est une application de ces contrats, pas une architecture imposée
par ces sources. Alternatives écartées : prêt de handle C transitoire, racines
Java recopiées, codec C pour effectuer les calculs, registre global de peers,
cause relancée après retour d'un résultat ou publication avant le résultat final.
Elles ajoutent des protocoles de durée de vie ou perdent les diagnostics.

Ces propriétaires sont réels et testés par des interfaces publiques de résultats/
monde, mais leurs points d'entrée restent internes pendant la migration. Les
factories publiques historiques ne basculent pas isolément : catalogue/profils,
contextes/plans/sessions/engagements doivent accepter les mêmes captures. Aucun
sélecteur de backend ni pont RgnMovementModel n'est ajouté. Retirer l'ancien
protocole avec ses derniers consommateurs reste une condition de fin de P46.
Ce lot ne qualifie ni le DSL complet, ni une physique de jeu, ni le multi-agent.

<a id="jni-catalogue-owner"></a>
## Catalogue JNI et capture commune — T172 P46

U03/U04/U07/U14/U25. NativeCatalogue possède le vrai MovementCatalogue C++, son
snapshot partagé et ses faits de construction. Création et dérivation utilisent
MovementCatalogueBuilder sans DTO C ni résolution Java. La conversion possède
clés UTF-8/durées/descriptions et shared_ptr des modèles pendant build, sous PMR
et crédits explicites. Le kernel reste propriétaire de ses règles : tri, doublons,
identités, versions, partage des entrées et interprétation des descriptions.
Une dérivation conserve les entrées requises, sans façade Java ou répertoire
parent. Une capture .model conserve seulement le modèle choisi et publie le
même NativeModel utilisé par NativePrepared. Les callbacks restent chez le modèle
C++, même après fermeture des sources, catalogues et shares Java.

Le peer est limité séparément du payload kernel et de la conversion. Les caps
entrées/clés/durées/work sont publiques dans le terminal interne ; aucune taille
wire n'est inventée (wireBytes=0). R changements, K octets de clés et D durées :
conversion O(R+K+D) avec O(R+K+D) PMR temporaire et O(1) références JNI locales par
ligne. Le kernel ajoute ses coûts de validation/tri/copie au même WorkBudget.
Les compteurs resident/peak du kernel concernent son allocation de version ;
contrôleurs, VM, source partagée et bookkeeping d'allocateur restent distincts.
Inspection borne les sorties par clé/durées avant construction Java. Le partage
copie un snapshot O(1), sans relancer le kernel ou renouveler son budget.

NativeOwner possède un unique accès privé peerValue, partagé avec enter. Le C++
readPeer vérifie la présence d'un Call propriétaire, la classe concrète attendue,
puis invoque cette méthode non virtuelle : Thread Java, ouverture et engagement
sont vérifiés au même endroit. Une référence JNI locale garde la façade joignable.
La barrière Call/invoke interdit tout destroy réentrant pendant la copie native ;
le shared_ptr est acquis avant les callbacks suivants. Aucun prêt n'est conservé.
NativePrepared utilise ce mécanisme : begin/end ad hoc du modèle sont supprimés.
Les opérations du peer lui-même gardent enter/leave et la destruction consommée
seulement sur retour normal. Le pointeur n'est pas exposé par une API Java publique.

Sources indépendantes : [Oracle JNI, méthodes non virtuelles et références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[ISO shared_ptr, capture/destruction](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java, proxies, joignabilité et directors](https://www.swig.org/Doc4.4/Java.html).
Elles décrivent les mécanismes ; la barrière synchrone et l'organisation sont des
choix locaux. Alternatives écartées : racines Java recopiées, prêts par famille,
accès aux pointeurs sans contrôle, registre global de handles et shim RgnMovementModel.
Elles multiplient les protocoles de durée de vie. Un environnement JNI n'est jamais
retenu. Le Thread Java, plutôt qu'un ID de carrier natif, reste l'autorité de confinement.

Le codec technique Utf8 garde les octets standard exacts, sans normalisation :
NUL fait un octet, un caractère supplémentaire quatre. La longueur UTF-16 borne
l'admission avant scan ; la longueur exacte refuse les surrogates isolés. Le codec
JDK CharsetEncoder écrit dans un ByteBuffer direct empruntant le vecteur PMR de
la taille exacte. Pas de byte[] temporaire, Linker, IO ou JNI par octet. Le decoder
renvoie une vraie String à partir d'une vue read-only, sans conserver le buffer.
Les bornes ByteBuffer/Java empêchent les tailles supérieures à Integer.MAX_VALUE.
Les objets codec/VM restent exclus des quotas natifs. SteeringWire réutilise ce
calcul de longueur ; sa règle de syntaxe/limite et ses statuts restent inchangés.

Sources indépendantes : [Oracle JNI, modified UTF-8 et buffers directs](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[RFC3629, UTF-8](https://www.rfc-editor.org/rfc/rfc3629),
[Unicode, formes et conversions](https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-3/).
GetStringUTFChars/NewStringUTF altéreraient NUL/supplémentaires ; réécrire tout le
codec Unicode natif est évitable avec les outils du JDK. L'utilisation de
NewStringUTF pour le seul littéral vide reste exacte dans les deux encodages.

Ce terminal reste interne tant que sélection/profil et leurs consumers ne sont
pas raccordés. Il ne prétend pas implémenter une interface MovementCatalogue avec
un select factice : son Build associe le Report public au vrai owner concret.
Création/dérivation/partage/lecture/capture et préparation consommatrice sont réels.
La sélection, les profils et le basculement des factories publiques restent requis
pour finir P46 ; les anciens transporteurs sont retirés avec leurs derniers usages.
[Qualification et limites](build.md#jni-catalogue-owner).

La capture commune modifie aussi la signature native de préparation (long vers
objet modèle). **JNI2** remplace JNI1 pour refuser les binaires mélangés avant cet
appel ; ABI C25 reste inchangée. Le header généré par javac -h porte la même
constante que NativeLibrary. Le chargeur vérifie JNI avant le C ; une fixture de
révision JNI précédente qualifie cette barrière sans reconstruire un ancien SDK.
Sources indépendantes : [Oracle JNI, signatures/chargement](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[ISO, compatibilité d'appel](https://eel.is/c++draft/expr.call),
[SWIG Java, liaison dynamique](https://www.swig.org/Doc4.4/Java.html).
Conserver JNI1 après changement du type d'argument laisserait un mélange atteindre
une fonction incompatible ; aucune tolérance ou détection tardive n'est retenue.


<a id="jni-selection-owner"></a>
## Sélection JNI : un snapshot C++ et une inspection sans propriétaires cachés

T172/P46, U03/U04/U07/U14/U25. NativeSelection possède le
[MovementSelection commun](kernel.md#owned-movement-selection) ; Java ne garde
ni les listes d'entrée, ni les façades catalogue/modèles. readPeer sous le Call
commun copie d'abord le vrai catalogue, puis chaque définition partagée avant
la fin de l'appel. Le kernel copie les clés/patches/durées et partage les modèles
réels. Aucun prêt C, wire, liste de racines Java ou résolveur parallèle.

Créer la sélection facture au même budget la conversion puis la capture native,
sous caps distinctes : items combinés clés+patches, octets UTF-8 agrégés, durées,
stockage possédé, conversion PMR et peer. Les crédits d'items sont admis avant
allocation O(M). Pour M items, K octets et D durées, conversion/capture demandent
O(M + K + D) travail et stockage nouveau, avec O(1) références JNI par item.
Payloads hérités, callbacks des collections hôtes, métadonnées allocateur/VM et
contrôle/refcount restent distincts. share crée un peer borné et partage le même
snapshot ; son travail/conversion nouveaux sont nuls, les statistiques de capture
native restent celles du snapshot. Aucune recherche ou permission n'est accordée.

L'inspection copiée retourne des listes immuables et les nouveaux records
MovementCatalogue.PatchInfo/DefinitionInfo. La définition inspectée porte sa
révision et sa description éventuelle ; une extension opaque n'expose aucun
modèle fabriqué ni AutoCloseable caché. La cap de sortie est vérifiée avant les
listes Java. Les getters Selection historiques ne changent pas avant le raccord
cohérent de leurs consommateurs. ConfigurationIssue reflète explicitement
l'ensemble fermé natif ; Status reste le résultat commun, sans ordinal partagé.

Une capture explicite definitionModel(index, CreationLimits) produit un vrai
MovementModel.Build : modèle opaque partagé ou déclaration interprétée par
MovementBuilder. Elle expose seulement la définition brute, sans appliquer
l'objectif ou la génération du patch. Ces derniers restent au résolveur de
profil. Index/définition absent = ABSENT ; physique/révision invalide = refus ;
les caps du peer/mémoire et le crédit de création sont explicites. Le stockage
partagé est exclu du nouveau cap et conversionBytes est nul car aucune entrée
variable n'est convertie. createDeclaredModel, commun avec NativeModel, assure
la même allocation possédée et l'option sampler, avec admission au caller ;
buildModel/publishPeer restent l'unique protocole de publication/rollback.

Les conversions effectivement communes sont dans movement/catalogue/values :
séquence de collection, définition et durées. DefinitionReader résout les deux
classes une fois par lot, comme le faisait le catalogue avant extraction : O(1)
recherches de classes et références locales, O(P) lectures pour P définitions,
sans cache global/ClassLoader retenu ni gain CPU mesuré revendiqué. Une liste renvoyant null provoque
NullPointerException plutôt qu'une fausse allocationFailure ; les autres erreurs
hôtes gardent leur identité à travers les frames. NativeOwner/Call assurent le
confinement par Thread Java, y compris virtuel, et le refus de close réentrant.
Aucun nouveau mécanisme d'autorité, d'ownership ou de nettoyage par famille.

Décisions locales fondées sur trois travaux indépendants et compléments,
revérifiés avant code : [Oracle JNI, références/frames/exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
et [SWIG Java/directors, ownership](https://www.swig.org/Doc4.4/Java.html).
Alternatives écartées : conserver les façades sources, copier leur protocole
Java, fabriquer des modèles en inspectant, emprunter des handles C ou résoudre
partiellement un profil à la capture. Ces choix dupliquent les responsabilités
ou brouillent durée de vie, ressources et permissions.

Limites : ce terminal reste interne jusqu'au raccord des profils/consommateurs ;
les factories publiques restent historiques. Capturer une sélection n'établit
ni disponibilité d'une clé, ni faisabilité physique, ni admission d'un mouvement.
Pas de thread-safety implicite des extensions/allocateurs. La migration complète,
le sampler public et la parité du DSL restent requis. [Preuves ciblées](build.md#jni-selection-owner).


<a id="jni-steering-choice-owner"></a>
## Choix de steering JNI, dépendance des profils

T172/P46, U04/U06/U07/U14/U25. Le profil C++ retient un SteeringChoice, variant
recette/programme. Ses anciens proxies Java restent FFM ; un profil JNI doit
capturer le même propriétaire C++, plutôt que cloner ses axes, conserver son
proxy, emprunter un handle C ou ignorer cette section. NativeChoice est le
propriétaire interne de ce variant. Les factories publiques de steering/profils
restent à porter ; aucune interface n'est implémentée avec méthodes factices.

builtinRecipe reçoit les Axes et caps explicites, puis utilise
SteeringRecipeBuilder avec le registre intégré réel. Le nom limite explicitement
cette factory aux clés intégrées ; registre personnalisé et évaluation complète
restent requis avant basculement public. Les clés ne deviennent pas des enums
fermées et aucune action hôte n'est inférée. Le registre natif intégré est un
setup temporaire O(B) pour B entrées : ses allocations standard sont distinctes
des nouveaux payloads recette/conversion. Il n'est retenu ni par le choix ni par
le sélecteur. Les recettes capturent uniquement leurs clés immuables.

program capture de vraies recettes NativeChoice (fallback inclus) via readPeer,
convertit la structure des SteeringGuard et appelle les builders C++ de gardes
et de programme. Aucun prédicat, raccourci logique ou branche n'est calculé en
Java. Pour N occurrences et profondeur D admise, le parcours de conversion
coûte O(N), avec stages PMR et tableau Java de références O(D), sans récursion
C++ sur la pile. Un sous-arbre partagé est compté par occurrence. Le builder
natif reste le validateur de la forêt, des caps et des combinaisons. Son travail
et la conversion débitent le même grant, sans renouvellement implicite.

Les trois builders C++ exposent status() const noexcept, lecture O(1) du premier
refus déjà mémorisé. L'adaptateur l'observe après construction/mutation : une
mémoire épuisée ne doit pas être masquée par un travail ou producteur consulté
ensuite. Cela évite une seconde forêt O(N) en scratch pour séparer toutes les
phases. Aucun champ, algorithme, autorité ou mutation nouvelle n'est ajouté.
Les mesures natives de phase sont optionnelles : présentes seulement quand le
builder a publié ses statistiques, absentes pour une phase non applicable ou
interrompue avant publication. Un pic inconnu n'est pas annoncé comme zéro.

Inspection copie axes et forêt plate native (parent/end, kind, prédicat) sous
caps agrégées de clés, nœuds, choix et travail, avant publication des listes.
Elle ne fabrique aucun owner caché. select appelle le sélecteur de gardes C++
existant, renvoie la branche ou le fallback explicite et ses diagnostics ; il
ne calcule aucune préférence de vitesse et n'établit aucune admission physique.
share ne copie ni arbres ni clés, crée un peer borné et garde le même variant.
Les mesures du snapshot sont héritées, le nouveau travail/conversion est nul.
Les upstreams natifs durables restent requis jusqu'au dernier propriétaire ;
partager les données ne promet pas un allocateur/callback thread-safe.

Les diagnostics de setup/selection conservent le contrat existant : stratégie
inconnue = UNSUPPORTED + UNKNOWN_STRATEGY, limite d'items = MEMORY_LIMIT + TERM_LIMIT.
Le mapping est explicite, sans appel du transport C ni partage d'ordinals.

Le protocole est NativeOwner/Call/readPeer/publishPeer existant. Listes Java
synchrones : Sequence est déplacé du catalogue vers support/sequence.h ; il
fournit accès et taille et préserve exceptions/null. Chaque famille valide
une taille négative et ses quotas avant allocation ; ses diagnostics existants
restent conservés. Les frames sont bornées et aucun tableau/racine Java n'est
retenu. La garde profonde utilise un tableau Java temporaire, libéré à la fin
de la conversion, et non des références globales par nœud.

Décisions locales fondées sur [Oracle JNI, références/frames/exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
et [SWIG Java/directors et ownership](https://www.swig.org/Doc4.4/Java.html),
revérifiés avant code. Elles composent les contrats kernel existants ; les sources
ne prescrivent pas cette API. Alternatives écartées : copie du wire C, reconstruction
d'un owner par ses métadonnées, proxy Java retenu, profil sans section de steering,
seconde forêt temporaire et récursion non bornée. [Qualification ciblée](build.md#jni-steering-choice-owner).
La migration complète des profils, registres, évaluations, autorités et DSL public
reste ouverte ; aucun résultat de ce propriétaire ne qualifie seul le produit.


<a id="native-profile-request-policy"></a>
## Permissions externes possédées par le profil natif

T172/P46, préalable de la capture des profils JNI. U03/U04/U07/U14/U25 : les
permissions et la résolution appartiennent au kernel commun. Le transport C
conservait un masque allowedRequestSections distinct de NavigationProfile ;
le reproduire dans JNI aurait créé une troisième interprétation des droits.

NavigationOverridePolicy::permits est l'unique inclusion typée des douze
sections, utilisée pour les surcharges et la restriction de politique d'une
configuration. Les domaines ne sont jamais surchargeables par une requête.
Le calcul prend O(1) temps/mémoire pour ce nombre fixe de sections, sans
allocation, lookup ni callback ; ce n'est pas une revendication de gain CPU.

NavigationProfile possède externalRequestPolicy, optionnelle pour conserver
les agrégats C++ déjà construits. Sans elle, la configuration conserve sa
résolution historique et son ordre d'erreurs ; le preflight permitsRequest
consulte sa politique. Avec elle, request refuse toute section externe non
autorisée avant copie, travail, allocation ou callback hôte, après la validation
structurelle des révisions et du rôle incremental. La politique n'accorde aucune
capacité et ne valide aucun paramètre, mouvement ou accès physique. Le builder
capture sa valeur ; les copies et résultats la conservent, sans racine externe.
Une requête ne peut pas remplacer cette politique ou devenir une autre base.

La configuration peut garder strategy/incremental pour dériver la réparation
interne sans les accorder à son demandeur. Hériter la réparation ne demande pas
le droit de la remplacer ; fournir un choix explicite requiert incremental,
indépendamment du droit strategy de recherche statique. Les révisions, quotas,
permissions de mouvements et contrôles du résolveur restent indépendants.

Le transport C convertit son masque public en politique typée au root et utilise
le même preflight. RgnNavigationProfile ne conserve plus de masque dupliqué ;
la dérivation transporte la valeur native complète. Le contrôle C antérieur à
la conversion reste en place, avec les refus/unsupported existants. Les DTO,
exports et ABI25 sont inchangés. Le futur ProfilePeer JNI doit capturer cette
même valeur, jamais reconstruire ses droits depuis des métadonnées Java.

Alternatives écartées : masque supplémentaire dans JNI ; suppression des grants
internes qui casse la réparation ; assimilation de permission et capacité qui
transforme les refus ; nouveau système de permissions générique. L'option C++
préserve les consommateurs existants, sans prétendre constituer une frontière
de sécurité contre un propriétaire C++ qui modifie ses propres valeurs.

Trois sources indépendantes relues : [Saltzer/Schroeder, principes de protection](https://web.mit.edu/Saltzer/www/publications/protection/Basic.html)
pour permissions explicites, médiation et économie de mécanisme ; [C++ Core
Guidelines I.4/C.2](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Ri-typed)
pour contrats typés et invariants possédés ; [Oracle JNI, conception](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, appels et erreurs du transport. Leur application au découpage
métier est notre choix : JNI ne prescrit pas ce modèle de permissions.
[Preuves et limites](build.md#native-profile-request-policy). Le propriétaire de
profil JNI et le basculement public complet restent à terminer.


<a id="jni-profile-owner"></a>
## Profil JNI possédé, résolution et captures explicites

T172/P46, U03/U04/U07/U14/U25. NativeProfile possède le vrai NavigationProfile ;
aucun RgnNavigationProfile, DTO C, prêt temporaire de modèle ou résolveur Java
n'intervient. L'entrée atomique décrit les NavigationSettings/NavigationOverrides
complets avec révisions, domaines, politiques explicites et réparations common/
profile. Les records de réglages existants sont réutilisés. Le smoothing accepte
des clés extensibles et ses paramètres gradient/naturelle, sans confondre le
choix d'une clé avec sa disponibilité dans un registre.

La sélection optionnelle capture MovementSelection par readPeer ; ses vues
stables alimentent NavigationConfigurationBuilder, puis capture produit un vrai
NavigationConfigurationInput. NavigationProfileBuilder compose et résout ce
snapshot. Le catalogue et les modèles restent leurs propriétaires C++ partagés ;
les choix capturent le variant SteeringRecipe/SteeringProgram réel. Aucun consumer
ne conserve des façades Java ou une liste de racines de callbacks. Sans sélection,
la politique de mouvements peut être absente : les profils de source physique
n'acquièrent pas de catalogue implicite. La sélection explicite demeure un rôle
distinct, traité par le résolveur existant.

Un seul WorkBudget explicite couvre conversion, capture, composition et résolution.
Le scratch de conversion est local à l'appel. Les snapshots utilisent l'upstream
PMR global durable, jamais ce scratch. Les vues de poids/axes restent valides
jusqu'à capture/resolve seulement ; les résultats possèdent leurs données. Le
profil publié ne garde ni builder mutable, travail, monde ni autorité. Le getter
status du builder expose uniquement son refus de setup latched ; ready ne promet
pas un build valide. Le transport vérifie ce statut avant de convertir une autre
déclaration de réparation.

request délègue au même profil : politiques externes, révisions, restrictions de
génération et permissions de mouvements restent C++. Une réparation héritée ne
requiert pas son droit de remplacement ; une requête résolue ne devient pas une
nouvelle base. Le contrôle des tags externes autorisés et des révisions précède
le décodage d'un payload refusé. Une sélection capturée peut fournir seulement
ses patches ou remplacer explicitement les clés ; elle ne donne jamais le droit
d'ajouter une définition physique ou une durée absente de la génération permise.
Les erreurs ConfigurationIssue et MovementRequest.Issue gardent leur détail et
leur mapping partagé avec catalogue/sélection.

read retourne des valeurs copiées, origines par section, lignées de configuration/
mouvements, permissions et diagnostics de suivi. Un choix y est identifié par
son genre, sans owner caché. model(index) et choice sont des captures explicites
à fermer, partageant les vrais modèles/recettes/programmes après fermeture des
sources. L'inspection de mouvement utilise la génération résolue, pas celle de
l'entrée catalogue avant surcharges. Le peer JNI reste confiné au Thread Java,
y compris virtuel ; share donne une fermeture indépendante et ne certifie pas
la sûreté concurrente des extensions hôtes.

Pour K octets de clés, P passes et W poids : conversion/inspection O(K+P+W), avec
références JNI bornées par item. Les raw buffers/axes/poids utilisent le quota
PMR de conversion ; valeurs C++ standard et métadonnées JVM/allocateur sont
séparées, leurs volumes bornés par les caps de collections/clés. Capture,
composition et payload publié possèdent leurs compteurs natifs distincts, pas un
prétendu budget RSS total. Une phase non exécutée est absente du rapport ; les
compteurs d'une phase achevée n'indiquent pas sa résidence après retour. share
copie O(1) handles/snapshots et conserve les métriques d'origine. La capture d'un
modèle par indice coûte O(1) hors callback revision ; elle ne reconstitue pas un
modèle depuis les métadonnées. La publication garde le propriétaire jusqu'au
graphe Java complet, avec rollback et première cause via le support commun.

NativeProfile reste interne, sans implémenter les méthodes de contexte/session
publiques avec des stubs. L'entrée atomique n'est pas la qualification du builder
fluent : celui-ci doit encore capturer à chaque mutation et consommer le graphe
JNI complet. Registres personnalisés, recherche physique dans les contextes,
plans/sessions/engagements et basculement des factories restent à migrer. ABI C25
et JNI2 sont inchangés pour ces entrées internes additives ; aucun SDK complet
ou gain CPU/RSS n'est revendiqué.

Sources indépendantes relues : [Oracle JNI, références/appels/erreurs](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft ISO C++, shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines R.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
et [SWIG Java, ownership/directors](https://www.swig.org/Doc4.4/Java.html#Java_memory_management).
Elles fondent les règles de durée de vie, types et nettoyage ; notre découpage
et nos quotas restent des choix propres. Alternatives écartées : prêts C entre
backends incompatibles, nouveau modèle Java de résolution, inspection créant des
owners à fermer implicitement, scratch temporaire conservé, génération SWIG
considérée suffisante à elle seule pour nos ressources/callbacks. [Qualification](build.md#jni-profile-owner).

<a id="jni-erased-input-types"></a>
## Vérifier les types effacés avant une opération JNI spécialisée

Le nouveau lecteur a révélé un défaut partagé : une liste raw peut alimenter une
List<String>/List<Double> avec le mauvais type malgré List.copyOf. GetStringLength
et un methodID Double ne doivent jamais recevoir un objet incompatible. Le
requireInstance commun contrôle la classe locale avant ces appels : readText
vérifie String, poids et durées vérifient Double avec la classe déjà résolue pour
le lot. Refus = ClassCastException, null = NullPointerException ; pas de coercition,
cache global ou succès de remplacement. O(1) métadonnées par item, pas de copie
de payload ni renouvellement de grant. Les algorithmes de navigation restent
inchangés. Les cas pollués sont testés uniquement après protection de la VM.

Fondements indépendants : [Oracle JNI IsInstanceOf et préconditions d'appels](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#isinstanceof),
[SEI CERT JNI00-J, validation des wrappers natifs](https://wiki.sei.cmu.edu/confluence/display/java/JNI00-J.+Define+wrappers+around+native+methods),
[C++ Core Guidelines I.4, types précis](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Ri-typed).
Les mappings d'issues/statuts de configuration et de catalogue sont partagés
entre consommateurs natifs, par ensembles fermés ; les erreurs ne sont ni
reclassées en succès ni transportées par un nouveau protocole de prêt.
Les seules signatures Java ne protègent pas un type générique effacé ; une
conversion permissive vers Number/CharSequence changerait le contrat au lieu
de le faire respecter. Aucun contrôle de sécurité général n'est ajouté.


<a id="jni-volume-owner"></a>
## Volume sparse partagé par JNI

Contexte T172/P46, U03/U04/U07/U14/U25 : le vrai NavigationBuilder exige un
shared_ptr<const Volume> pour capturer une source Volume. La migration ne peut
pas emprunter le RgnVolume du transport C, ni reconstruire la géométrie dans
chaque consumer. NativeVolume fournit cette capacité dans jni/geometry/volume,
avec ses conversions de valeurs séparées de la gestion de l'owner. Le calcul
reste SparseVolumeBuilder et les requêtes de Volume ; Java ne contient aucun SVO.
Ce lot prépare les contextes, il ne les déclare pas migrés.

Construction sous unique_ptr puis publication du shared_ptr réel avec le
protocole NativeOwner/Call/publishPeer commun. share() crée un peer de taille
fixe et partage la même représentation en O(1), hors destruction au dernier
owner et allocations de contrôle. Le classifier n'est emprunté que pendant
build ; ni référence globale hôte, ni JNIEnv, ni façade source ne restent dans
VolumePeer. Les queries ne reconstruisent pas le volume. Les callbacks JNI
restent synchrones et leurs frames locales ont une capacité fixe par offre ;
le nombre d'offres ne fait pas croître les références JNI retenues.

Les valeurs Info/Statistics/Cell/CellRef/Region publiques sont réutilisées. Les
rapports JNI internes n'ont pas de wire ni de quota de sérialisation fictif :
leur graphe est de taille fixe. Le cap maximumHandleBytes porte sizeof(VolumePeer),
le scratch et les cellules/stockage sur les caps natives, les crédits sur le
WorkBudget cumulatif réel. Le contrôle shared_ptr, les métadonnées d'allocateur,
la JVM et le travail hôte restent exclus. Le rapport de share a work=0 et reprend
les statistiques historiques de construction du volume partagé ; il ne prétend
pas les avoir remesurées. locate utilise O(profondeur) temps et O(1) scratch ;
cell/visit/classify gardent leurs quotas et complexités documentés dans le kernel.

Révision non nulle comme dans la factory géométrique publique existante, ID
uint32 contrôlé, CellRef d'une autre révision refusée avant travail. Positions
et bounds restent locaux ; origin est une donnée distincte, même très grande.
Les requêtes ne clippent pas un domaine dépassé et traitent les frontières
fermées. Connaissance et clearance restent distinctes : mixed/unknown ne
certifient jamais un espace libre ni la faisabilité d'un mouvement d'agent.

Classifier et visitor reçoivent des copies Java et le solde de crédits. Le
travail déclaré est débité du grant existant, jamais ajouté à sa capacité. Les
offres débitent aussi leur unité de visite. CANCELLED arrête à la première offre
refusée, WORK_LIMIT reste explicite ; les autres refus visitor produisent un
échec callback avec le code hôte conservé dans callbackStatus. offeredCells du
kernel compte les offres acceptées, distinctes du nombre d'invocations ayant
pu se terminer par refus. Un résultat callback nul déclenche une NullPointerException
hôte conservée, pas un faux manque de mémoire. La première cause est placée dans
le rapport puis acquittée après construction complète du résultat. Aucune frame
externe ne détruit cette référence avant publication. Les opérations owners sont
non réentrantes, y compris vers un autre owner ; les valeurs pures restent utilisables.

Alternatives écartées : prêt C temporaire (deux protocoles), SVO Java (double
algorithme), conservation du classifier (rétention inutile), bascule publique
isolée (providers/contextes encore FFM). La factory publique VolumeGeometry et
ses providers externes, Ground/mixte et registres personnalisés restent à porter
avant le basculement cohérent. NativeVolume interne n'implémente pas une interface
publique avec des méthodes factices et ne crée aucun second moteur.

Sources primaires relues le 13 novembre 2026 :
[Oracle JNI fonctions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html)
(préconditions, frames et exceptions),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(partage effectif et dernier propriétaire),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(RAII et choix explicite unique/shared). Ce sont trois travaux indépendants ;
ils motivent les contrats, ils ne remplacent pas la qualification du code.


<a id="jni-context-plan-owners"></a>
## Chaîne JNI de contexte et plan statique

T172/P46, U03/U04/U07/U14/U25. Le portage utilise NavigationBuilder::capture,
NavigationContext::agent, AgentPlanRequest et NavigationPlan existants. Le kernel
ne change pas et Java ne réimplémente aucune recherche/préparation. Le contexte
Volume est raccordé aux profils et aux modèles JNI déjà possédés. Les classes
internes restent organisées par rôle : navigation/search, context, profile, plan ;
les valeurs diagnostiques communes sont à la racine navigation.

NativeRegistries possède les deux vrais registres intégrés statique/repair,
explicitement fournis au contexte. Les clés A*/Dijkstra restent celles du profil ;
un nom absent est refusé, sans fallback. Le contexte partage les registres et le
Volume réels, copie les variantes sous quota input puis sous capture native.
share() partage ce même snapshot en O(1), sans reconstruction de géométrie ou
maps par agent ; statistiques de capture héritées, work de partage nul. Le coût
de dernier-owner/allocateur et les données héritées restent séparés.

NativeAgentRequest contient le vrai AgentPlanRequest. usingProfile capture les
snapshots au setter sous readPeer ; in capture le World JNI existant ; from/goal
copient états et tags. Il ne conserve ni NativeProfile/NativeContext fermables
Java ni une liste de racines. Le World conserve ses propres callbacks par JavaVM/
GlobalReference, jamais JNIEnv. Échec de capture avant mutation, précédent world
conservé jusqu'à publication des deux références natives. Requête réutilisable ;
ce n'est pas encore le builder public de profils et son protocole de seal.

open crée PlanPeer avec copie O(1) de la requête et de ses shared owners, World,
WorkBudget cumulatif, QuotaResource puis NavigationPlan. Leur ordre de destruction
est contractualisé dans le header : plan avant resource/grant/inputs. Une fois
ouvert, le plan survit aux fermetures des façades sources et aux nouvelles mutations
de la requête. Un advance utilise le grant existant ; aucun reset/renouvellement.
Le wrapper World est réinitialisé pour ses seuls diagnostics d'opération, pas le
budget, le monde ou l'état de plan. Les mêmes inputs sont sérialisés par Call ;
le partage ne déclare pas les callbacks hôtes thread-safe.

report/advance/cancel renvoient snapshots et codes spécifiques natifs, statistiques
recherche/séquence, work total et mémoire PMR actuelle/pic. sequence et phase
copient les vrais candidats préparés en taille fixe, sans nouveau modèle caché
ou effet hôte. Une observation copiée ne certifie pas sa validité future et
n'autorise aucune actuation. Ouverture READY signifie owner ouvert, avec phase
PLANNING explicite ; seule la préparation terminée produit une phase READY.
Cause hôte conservée jusqu'au résultat complet, sous Call/publishPeer commun ;
les refus PMR sont distingués des allocations système. Aucun wire fictif.

Les caps peer, input, capture et payload plan sont distincts des quotas de chaque
service du profil. Les registres intégrés ont cardinalité fixe ; leur contrôle
sizeof est rapporté, maps/noms std::allocator, contrôles shared_ptr, JVM/hôte et
métadonnées d'allocateur restent hors compteurs PMR, sans prétention de RSS.
Le token SourceRevision des requêtes conserve aussi zéro : c'est le contrat du
kernel et de l'ancien terminal C ; ne pas en déduire une validation universelle
de provenance non nulle comme celle exigée pour les sources géométriques.

Alternatives écartées : anciens prêts RgnPlan/RgnNavigationContext, replay de
façades Java à open, grant stack dont la durée de vie expire, budget neuf par
advance, registres recréés par agent et implémentation partielle d'interfaces
publiques. Ground/mixte/providers/custom registries, sessions, admission/autorité,
smoothing/suivi et DSL publics restent requis avant basculement cohérent. Ce lot
ne retire aucun ancien consumer encore actif et n'annonce pas la migration finie.

Sources primaires relues le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Références/threads/exceptions, partage effectif, puis RAII motivent le cycle de
vie ; ces trois travaux ne prouvent pas les résultats, qualifiés séparément.


<a id="jni-common-callback-dispatch"></a>
## Dispatch JNI commun aux callbacks propriétaires

T172/P46 : les callbacks Ground et mouvement ont besoin des mêmes références
JavaVM, de l'identité Thread Java, des frames locales bornées et de la première
cause sous Call. CallbackDispatch extrait ces mécanismes de movement/detail ;
NativeCallback porte les deux helpers Thread Java hérités par les bridges typés.
Le wrapper Dispatch mouvement conserve ModelScope/scoped et son mapping d'erreurs,
le support ne connaît ni navigation ni algorithmes. Aucun nouveau peer, prêt,
registre de racines ou JNIEnv conservé. Trois GlobalReference restent possédées
par chaque callback natif : classe de bridge, callback réel et Thread Java.

Le nom de classe et la capacité locale sont structurels et fournis par chaque
convertisseur : 96 slots mouvement, 128 Ground avec métadonnées. O(1) références
retenues et stack par dispatch ; callbacks/VM/allocateur sont exclus, mémoire de
QueryScope garde son quota réel. Hériter les helpers Thread conserve leurs noms/
signatures JNI résolues via GetStaticMethodID ; aucune nouvelle ABI C ni protocole
JNI propriétaire. Les handlers restent purement typés, jamais des algorithmes Java.

Alternatives écartées : deuxième dispatch Ground, stockage de JNIEnv, Thread natif
pour des owners Java virtuels, root map par consumer. Cette extraction est une
mécanique commune ; un partage de références ne rend pas l'hôte thread-safe.
Sources primaires relues le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Les premières fixent références/threads/exceptions, le partage et RAII définissent
la propriété. Les preuves de callbacks et consumers restent dans docs/build.md.


<a id="jni-ground-owners"></a>
## Ground JNI, géométrie partagée et sampling complet

T172/P46, U03/U04/U07/U14/U25. NativeGroundMesh possède le vrai
shared_ptr<const GroundMesh> : rasterisation RecastGroundBuilder, importGroundMesh,
réutilisation opt-in, inspection et pages bornées. Aucun calcul géométrique Java,
prêt RgnGroundMesh, source dupliquée ou transfert implicite de capacité physique.
Les conversions up/settings sont communes aux opérations géométriques JNI et au
mesh. Les sources Recast locales et leurs licences restent inchangées.

Les triangles/topologies sont empruntés seulement pendant la conversion sous cap
input/éléments/work O(N), puis la construction native conserve sa copie sous ses
caps retained/temp/cells. Les frames locales sont bornées par élément. Les phases
Raster/Imported sont optionnelles : absentes quand la phase native n'a pas tourné,
jamais un zéro présenté comme mesure. Les indices non représentables sont refusés
avant appel natif sans coercition ; les indices représentables mais invalides
reçoivent les vrais diagnostics ImportIssue/element. share garde les faits de
construction, son work/conversion sont nuls et la géométrie est partagée O(1).

Les données retenues restent des doubles locaux ; origin/up et paramètres sont
inspectables. Les pages préflightent index/capacité/travail avant toute sortie et
renvoient O(K) copies immuables, O(1) stack/références locales par élément, sans
cursor ou copie de tout le mesh. La mémoire JVM et l'allocateur sont exclus des
compteurs natifs. Adjacence/import ne prouvent ni convexité/manifold ni clearance
physique ; rasterisation garde ses limites de discrétisation/erreur d'entrée.

GroundSampling expose le vrai contrat multi-états du GroundStateSampler : metadata
cohérente, mesh/frame/settings copiés, polygon uint32, **point local** et sink.
Les **états offerts sont en WORLD**, avec support explicite, comme StateSink
natif. Le sampler appartient à la politique géométrie/corps déclarée par l'hôte ;
son partage ne promet pas une compatibilité automatique avec tous les corps.
La validation physique de chaque mouvement reste le rôle du World et du modèle.
Ni marche/saut/dash ni un singleton d'état n'est inventé par le kernel/binding.

La vue GroundSampling.View permet aussi inspect/vertex/polygon/corner pendant
le callback, sans table Java dupliquée ni opération NativeOwner réentrante. Un
lookup valide copie un élément des spans réels et consomme un crédit existant ;
index invalide renvoie INVALID sans donnée/travail, grant épuisé WORK_LIMIT sans
remplacement. La vue expire avec l'arena et le token QueryScope ; les métadonnées
inspectées sont un record copié durable. O(1) stockage/références par lookup,
aucun handle, cursor ou prêt C. Le C++ reçoit le mesh complet : exposer seulement
metadata/point aurait réduit le contrôle de l'hôte Java.

NativeGroundCallbacks ne fait que dispatcher vers le sampler. SampleScope sur
stack associe le QueryScope commun au GroundStateSink réel ; son token est vérifié,
les offres imbriquées refusées, false latched sans nouvelle offre ni débit si
l'hôte insiste. La mémoire/sink/context expirent au retour. NativeQueryContext
ferme son arena Java avant que le scope C++ libère ses allocations ; pas d'adresse
publique/registre de prêts. Les refus techniques de crédits/scratch gardent leurs
codes et les vraies causes hôtes restent identiques sous Call jusqu'au résultat.
Le dispatch/Thread/références est le [support commun](#jni-common-callback-dispatch).

NativeContext.ground utilise NavigationBuilder::ground/search/repair/capture,
puis les mêmes NativeAgentRequest/NativePlan que Volume, sans nouveau moteur,
protocole ou grant. GroundSetup.maximumSamplerBytes borne le contrôle callback
avant création ; callbackControlBytes l'expose séparément du peer et des tables
PMR. Le contexte et ses copies partagent ce même contrôle ; les GlobalReference
appartiennent au sampler réel et ne conservent ni JNIEnv ni façade fermable source.
Pas de callback au cleanup. Corps/états/modèles restent ceux des configurations
capturées au setter, budgets de préparation conservés dans le plan.

Alternatives écartées : seul ancien callback unitaire GroundHost.Sampler (contrôle
incomplet), listes non bornées d'états, deuxième dispatch, racines par consumer,
prêt C ou recalcul Java. L'ancienne factory publique et ses consumers restent
jusqu'au raccord mixed/providers/source/custom/session/exécution et du DSL.
Cette tranche ne prétend pas certifier une autorité ou une intégration Minecraft.

Trois travaux primaires relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent références/threads/exceptions, partage effectif et RAII ; les calculs
sont ceux du kernel conservé et leur usage est qualifié dans docs/build.md.

<a id="jni-ground-sink-refusal"></a>
## Ground JNI : refus d'allocation du sink natif

T172/P46, U04/U07/U14. Un test de limite basse du graphe compose a revele
qu'une exception QuotaResource::LimitExceeded issue de GroundStateSink::offer
traversait invokeValue : elle devenait une OutOfMemoryError Java, ensuite classee
comme cause hote. Le refus natif MEMORY_LIMIT etait masque par CALLBACK_FAILURE.

SampleScope intercepte uniquement l'execution du sink C++ : quota -> memoryLimit,
std::bad_alloc -> allocationFailure. Il latche l'arret, retourne false puis transmet
le refus au SearchSourceStatus. Le decodage des donnees et les callbacks Java
restent hors de ce catch ; Call conserve la premiere vraie exception hote.
Aucun changement du kernel, de son grant ou du mapping global d'exceptions.
O(1) temps/espace additionnel, hors allocation du sink et conversion d'etat.

Alternatives ecartees : absorber toutes les OOME Java (perd les vraies causes),
modifier globalement invokeValue (confond valeurs et operations proprietaires),
augmenter les quotas (masque la panne). La classification allocationFailure est
preservee, sans pretendre provoquer de facon deterministe une panne systeme.

Sources primaires, relues le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(exceptions et frontiere VM), [draft ISO exceptions](https://eel.is/c++draft/except.handle)
(selection des handlers) et [C++ Core Guidelines E.15/E.17](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Re-exception-ref)
(capture par reference et refus d'intercepter sans traitement possible).
Le test du code reste distinct de ces recommandations.

<a id="jni-source-composition"></a>
## Composition JNI Ground/Volume et acquisition du sampler par corps

T172/P46, U03/U04/U07/U14/U25. NativeContext.composition utilise le vrai
NavigationBuilder::composition/capture, puis les mêmes NativeAgentRequest et
NativePlan que les domaines simples. NativeComposition décrit seulement les
owners, variants, rôles, ports, transferts, domaines initial/terminal et limites.
Le binding ne calcule ni graphe, ni trajectoire, ni permission. Les mouvements
restent des déclarations hôtes ; aucune action de jeu n'est ajoutée au kernel.

Les entrées Java sont empruntées pendant la factory. Reader convertit sous PMR
et WorkBudget cumulatif, puis capture copie les tables et clés dans le contexte.
Géométries et registres réels sont partagés, sans façade fermable conservée ou
liste de racines par consumer. Les ports Ground sont WORLD et Volume LOCAL ;
le placement natif produit la séquence COMMON/WORLD. Le convertisseur de rotation
est partagé avec NativeRotation : cardinal/quaternion et tolérances explicites
sont transmis au kernel sans seconde normalisation Java/JNI.

GroundSampling.Provider reçoit le corps complet uint64 et le QueryContext actif,
puis retourne Availability et un éventuel vrai GroundSampling. Le provider C++
implémente GroundSamplerProvider avec le CallbackDispatch commun ; le sampler
retourné utilise captureGroundSampler existant. Pas de token de politique ou de
liste d'états intermédiaire. Une acquisition par domaine Ground utilisé/opening,
aucune à la capture et aucune si la politique Volume n'utilise pas Ground.
Scopes/scratch expirent au retour ; l'adaptateur possède ses références JNI,
sans JNIEnv conservé ou callback au nettoyage. L'identité Java Thread est vérifiée.

Les contrôles provider/sampler ont chacun un cap explicite et un sizeof
inspectable : refus avant le callback concerné. Le contexte partage son provider ;
le graphe d'ouverture possède son sampler acquis. callbackControlBytes décrit
le contrôle du provider retenu, pas la somme des samplers de toutes les ouvertures.
PMR exclut ces contrôles, shared_ptr, VM et payload hôte ; les statistiques ne
sont pas une mesure RSS. Aucun grant n'est implicitement renouvelé.

Pour P ports, T transferts, V variants, N clés et K octets UTF-8, conversion et
stockage temporaire sont O(P+T+V+N+K), hors coûts VM/hôte/allocateur et capture
native. La taille des collections est vérifiée avant get ; frames JNI bornées
par élément. Les clés de rôles et de chaque transfert consomment les mêmes caps
agrégées. Les buffers PMR vector<char> n'ont pas de SSO ; leurs moves sous le
même allocator préservent les données lors de la croissance de la table externe.
Les string_view expirent seulement après la copie native. Aucun tableau de clés
par agent n'est retenu par le binding. Les refus/cause et la publication utilisent
Call/publishPeer communs ; les compteurs de composition inspectent le vrai plan.

Alternatives écartées : Ground figé pour tous les corps, ancien provider unitaire
avec listes copiées, composition/rotation Java, prêts C, strings à vues invalidées,
registre reconstruit par agent et façades gardées jusqu'à open. L'ancienne API FFM
reste seulement pour ses consumers actifs jusqu'au raccord public cohérent.
Providers géométriques externes, source physique custom, registres personnalisés,
sessions/autorité, admission/smoothing/suivi et DSL restent à porter.

Trois travaux primaires relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/threads/exceptions), [draft ISO containers](https://eel.is/c++draft/container.reqmts)
(moves et garanties des références sous allocator compatible),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(RAII et partage explicite). Ce sont les raisons du binding, pas la preuve de ses
résultats ; les calculs géométriques/physiques sont ceux du kernel conservé.

<a id="jni-nested-exception-owner"></a>
## JNI : première cause possédée à travers les appels imbriqués

T172/P46, U07/U14/U25. Le test Volume externe visit → sink natif → visiteur
Java → offre JNI imbriquée a reproduit un crash « Bad global or local ref » sous
-Xcheck:jni. Call conservait une cause locale promue par PopLocalFrame seulement
au frame JNI immédiatement parent. Cette référence mourait lors du retour de
cette entrée intermédiaire, avant la publication dans le Call propriétaire.

Call conserve maintenant sa première cause dans l'unique GlobalReference RAII
existante. Au plus une référence par appel en échec, aucune sur le chemin nominal ;
O(1) contrôle et références, hors coûts VM/allocateur. Les causes suivantes ne
remplacent pas la première. resultOwnsCause ne libère qu'après construction
vérifiée du graphe Java qui la contient ; le destructeur libère aussi lors d'une
sortie par exception. Aucun JNIEnv inter-appels, table de racines ou protocole
par famille ajouté. Le filtre ResourceRefusal reste limité à notre exception
technique lorsque le vrai scope a déjà refusé son quota.

Si NewGlobalRef échoue, la cause reste en attente et tout dispatch/publication
est refusé ; pas de retry de référence durant le déroulement. Ce secours ne peut
garantir la première cause si Java l'intercepte puis la remplace alors que la VM
n'a pas pu conserver sa référence durable. Cette panne VM n'est pas qualifiée
par injection ; aucune prétention de récupération complète d'une VM épuisée.

Alternatives écartées : simple NewLocalRef/PopLocalFrame (même durée insuffisante),
table globale de Throwables ou slot par consumer (ownership diffus), copie des
messages d'exception (perte d'identité), stockage global préalloué à chaque Call
(coût imposé au chemin nominal). Le contrôle appartient au support technique.

Trois sources indépendantes relues le 13 novembre 2026 :
[Oracle, références JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#global-and-local-references)
(portée locale et libération explicite globale),
[SWIG, exceptions de directors](https://www.swig.org/Doc4.4/Java.html)
(conservation et retour de l'exception originale à travers C++),
[C++ Core Guidelines, RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(propriété et libération déterministes). SWIG motive l'obligation d'identité,
sans être introduit comme dépendance ou génération du produit.

<a id="jni-external-volume"></a>
## Volume externe JNI sous le contrat géométrique commun

T172/P46, U03/U04/U07/U14/U25. NativeVolume.attach capture Info EXTERNAL et le
VolumeProvider existant dans ExternalVolume, une vraie implémentation de Volume
C++. Les mêmes NativeContext Volume/composition et NativePlan la consomment
comme la sparse intégrée. Aucun SVO reconstruit, prêt C, algorithme Java ou
deuxième protocole d'owner. Le provider ne connaît pas les profils ou agents.

L'adaptateur possède ses références JNI par `CallbackDispatch`. Le peer et
la capture partagent le `shared_ptr<const Volume>`. La façade externe refuse
sa fermeture pendant la capture. Une géométrie native intégrée reste valable
pour la capture après fermeture de sa façade. Le nettoyage libère les références
globales via la JVM.
La thread Java propriétaire est vérifiée, y compris après suspension d'un thread
virtuel. Les métadonnées sont copiées ; révisions vivantes contrôlées avant/après
requête, identité nulle/incohérente refusée, changement -> STALE. inspect sans
rapport refuse les metadata périmées par GeometryException typée ; une véritable
cause hôte garde son identité par Call commun.

Info exige un domaine LOCAL strictement positif/fini, origine et bornes WORLD
finies, profondeur et compteurs représentables, provenance non nulle, champs
build/allocation initialement nuls. Les nombres de cellules et octets externes
restent des déclarations du producteur ; ils ne deviennent pas une mesure PMR
ou RSS. Les contrôles adaptateur/peer ont chacun leur cap et leur taille réelle
inspectable. shared_ptr, VM/allocateur et payload hôte en sont exclus. Le partage
conserve StorageKind.EXTERNAL et declaredExternalBytes, sans prétendre une SVO.

Les quatre opérations réutilisent les records VolumeProvider et NativeQueryContext.
Une opération consomme un crédit, chaque offre de cellule aussi, en plus des
crédits hôtes explicites. Le scratch est borné par le minimum des caps provider,
requête et resource appelante ; locate respecte aussi QueryLimits.scratchBytes,
même si la signature native Volume::locate n'a pas ce paramètre. Les arènes Java
expirent avant libération du scope/resource C++. Le sink stack utilise QueryScope
commun : arrêt et refus latchés, offres imbriquées refusées, aucune liste de
cellules ou table de prêts. Un sink natif refusant sa croissance garde un statut
ressource, tandis qu'une vraie exception hôte reste une cause hôte.

Le binding valide présence selon statut, provenance/ID uint32, domaine positif,
profondeur/région, leaf pour locate/visit, appartenance du point et intersection
fermée de visit. Une région UNKNOWN/MIXED_UNKNOWN est incompatible avec metadata
fullyKnown. Il ne peut prouver la partition ou la complétude d'un provider arbitraire :
ces garanties synchrones sous révision restent explicitement celles du producteur.
FREE/BLOCKED certifient la région entière, jamais une inférence depuis l'inconnu.
Le compteur visitedCells est déclaré ; offeredCells/work/peakScratch sont observés.

O(1) descripteurs et références retenus ; O(K) conversion pour K offres, hors
traversée/VM/allocateur/payload hôtes. Les frames JNI sont bornées par callback et
offre, pas par taille de partition. buildVolume et les convertisseurs/statuts
restent communs. Les résultats cell/classify capturent la cause seulement après
publication du graphe complet, comme build/visit ; pas d'acquittement précoce.

Alternatives écartées : wrapper du transport C, copie SVO perdant les IDs hôtes,
topologie calculée en Java, nouvelle interface provider parallèle et racines par
consumer. La factory publique FFM reste pour ses consumers actifs jusqu'au
basculement cohérent ; aucune sélection de backend n'est exposée. Les sources
physiques custom, extensions de registres, sessions/autorité et DSL restent ouverts.

Trois travaux primaires relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads/références/exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(durée du dernier propriétaire),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(RAII et partage explicite). Les contraintes géométriques viennent du contrat
Volume existant ; ces sources ne constituent pas une preuve de son implémentation.

<a id="jni-movement-source"></a>
## Source physique hôte JNI et catalogue natif partagé

T172/P46, U03/U04/U07/U14/U25. NativeContext.source capture MovementSource et
le vrai NativeCatalogue dans un adaptateur C++ MovementSource. Il utilise
NavigationBuilder::source/search/repair/capture, les mêmes requêtes/plans et le
même World que Ground/Volume. Aucun graphe Java, prêt C ou second moteur.
Le directory de modèles reste celui du catalogue immuable trié ; la transition
porte un index dans ce directory, jamais l'ID du modèle. Chaque offre copie
seulement un shared_ptr réel et une request physique, sans clone par arc.

Les IDs d'états/actions/corps conservent tous leurs bits uint64, zéro inclus.
Le modèle valide la proposition complète ; ses presets de génération de voisins
ne filtrent pas les requests que l'hôte propose explicitement. La source possède
ses transitions : une sélection résolue de mouvements est incompatible avec
ce chemin et refusée avant callback. Le profil source n'a pas de sélection ou
de politique de mouvements fantôme. Le kernel conserve h=0, ses contrôles d'état
canonique et sa préparation physique ; Java ne déduit ni faisabilité ni coût.

L'adaptateur possède catalogue et CallbackDispatch commun, sans façade fermable
retenue ou liste de racines par consumer. Capture ne consulte pas la topologie ;
fermer catalogue/contexte/profil sources ne retire pas les captures C++. La
progression de chaque demande reste dans son NativePlan avec WorkBudget/PMR
possédés. Thread Java vérifiée, y compris virtuel ; pas de JNIEnv conservé ou
callback au nettoyage. NativeSourceCallbacks adapte uniquement les types publics.
Son Context privé délègue le marqueur SearchSpace.Context au NativeQueryContext
existant, sans second token, protocole ou grant.

Contrôle natif, scratch hôte et visites de conversion ont des caps distincts.
Les tailles de contrôle et des résultats natifs sont inspectables avant setup.
Une opération/émission consomme un crédit, en plus du travail hôte explicite.
Le cap logique compte le résultat fixe et la somme des MovementTransition
visités ; il n'annonce ni mémoire JVM ni DTO C. Le scratch hôte est imbriqué dans
la resource de la demande. Pour E offres : O(E) conversion/visites, O(1) contrôle
retenu et références, aucun cache d'arcs. VM/hôte/allocateur, payload du catalogue,
recherche/physique natives et retirement final sont exclus de ces compteurs.

Le sink est sur stack et expire avec le contexte/arène du callback. Stop/refus
sont latchés. La validation physique aval utilise SuspendedQueryScope existant :
les opérations par token du parent sont masquées, ses allocations et crédits
restent vivants puis sont restaurés. Pas de renouvellement de budget. Une offre
depuis le validateur est refusée avant résolution du token suspendu et latche
invalid, même si Java intercepte l'exception ; l'offre initiale retourne aussi
false dès ce refus constaté. La mémoire brute du scratch reste vivante jusqu'au
retour du callback ; aucun droit d'en forger un alias durable n'en découle.

Node/Lookup/Presence gardent leurs statuts et optional : types effacés vérifiés,
états non finis/modèles hors directory refusés, données absentes distinctes de
succès complet. Un défaut de revision invalide ce snapshot : le même sentinel
est renvoyé dès le premier constat et les opérations sont bloquées. Pour une
exception de métadonnée, sa première cause est possédée une fois par le vrai
adaptateur via GlobalReference RAII commune ; les demandes suivantes restituent
le diagnostic sans retry hôte. Les autres causes restent propres au Call.
Une cause déjà présente avant revision() masque son dispatch ; ce fallback ne
prouve pas une lecture de métadonnée en échec et ne doit pas invalider la source.

exhaustion est une métadonnée de complétude de la topologie déclarée : seul READY
autorise NO_PATH après épuisement ; une route connue peut réussir sans la lire.
Ni partition, complétude ni stabilité arbitraires ne sont prouvées par le binding.
presence/incoming sont raccordés avec UNSUPPORTED conservé. Ce lot qualifiait
le terminal statique ; les [sessions physiques JNI](#jni-physical-session)
qualifient désormais leur consumer incrémental. L'admission de commandes reste
à porter dans la même session.

Alternatives écartées : catalogue/graphes recopiés par source ou requête, transport
C intermédiaire, progression dans le provider, protocole d'emprunt supplémentaire
ou simple verrou interdisant la physique imbriquée légitime. La factory publique
FFM reste pour ses consumers actifs jusqu'au basculement cohérent de P46.

Trois travaux primaires relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads, références et retours imbriqués),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(partage et dernier propriétaire),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(propriété et restauration de scope). Ils motivent le portage ; les validations
physiques restent celles du kernel existant et les preuves sont dans docs/build.md.

<a id="jni-physical-session"></a>
## Sessions physiques JNI et changements immuables

T172/P46, U03/U04/U07/U14/U25. NativeAgentRequest.planning capture immédiatement
un vrai World possédé, distinct de in/live. openSession appelle le builder C++
existant et possède son unique NavigationSession : même source, profil, registres,
requête physique et futur propriétaire MovementExecution. Les algorithmes LPA*,
D* Lite et D* restent entièrement natifs. NativeSession est un owner interne,
pas une implémentation partielle de l'interface publique avec commandes factices.
Admission/reçus/smoothing/suivi doivent prolonger cette même instance.

L'ordre des membres détruit la session avant sa PMR, son grant et ses entrées.
update/reanchor préparent le nouveau WorkBudget et, pour update, le World avant
l'appel. Ils les adoptent si et seulement si le natif retourne committed, même
en cas d'échec ultérieur. L'adoption précède toute allocation/publication du
résultat Java. Un refus conserve le grant et le graphe précédents ; pas de retry,
remboursement ou croissance implicite. Les révisions source, graph, request,
planning capturé et live observé sont distinctes. Le publisher reste responsable
de l'immuabilité du snapshot et de la liste complète des états incidents modifiés.

NativeChanges possède le vrai SearchChangeSet, trié/dédoublonné par son builder
C++. Pour N entrées et U IDs uniques : conversion O(N), staging borné O(N),
tri natif O(N log N), payload retenu O(U). Le builder possède ses caps work/PMR,
la conversion ses caps input/work et chaque façade son cap de contrôle. Partage
et capture O(1), sans copie de batch par agent. L'upstream global new/delete vit
plus longtemps que tous les partages. Pages copiées bornées, IDs uint64 préservés.

La PMR de session borne les allocations de recherche/préparation/copie de chemin
qui lui sont effectivement confiées. La création du solveur est paresseuse : un
owner peut être construit avec zéro payload et refuser sa première allocation à
l'avancement. Les métriques ne prétendent pas couvrir les objets hôtes, les
géométries/modèles partagés, la VM ou les métadonnées d'allocateur. Les caps de
contrôle distinguent owner/grant, remplacement World/grant et reanchor/grant ;
les blocs de contrôle shared_ptr restent exclus. Aucun graphe copié par session.

QuotaResource conserve ses compteurs et flags latched. SessionMemory délègue
en O(1) et observe la dernière cause d'allocation par opération, sans reset du
quota ni du grant : un refus d'update ne doit pas transformer un snapshot READY
conservé en session échouée. Une cause mémoire d'échec terminal reste attribuée
à cet échec. Les reports copient statuts, dispositions, committed, épisodes,
métriques et première cause hôte après lecture de toutes les métadonnées.
IncrementalCreationStatus reste distinct de SearchCreationStatus.

advance/cancel/path/ports et séquences préparées utilisent le même owner.
La copie du chemin utilise le grant natif courant ; son tampon PMR est borné et
temporaire, sa liste Java immuable. L'action absente de la racine reste distincte
de l'action zéro. Une session terminale ne prétend pas planifier une copie.
Les ports/pages ont des grants d'inspection explicites, jamais un renouvellement
de recherche. Les convertisseurs de séquence, recherche et composition sont
partagés avec NativePlan. La fermeture refuse une autorité non résolue avant le
futur raccord des commandes. Thread Java réelle et protocole NativeOwner/Call
communs, pas de JNIEnv durable, prêt C ou registre de racines par consumer.

Alternatives écartées : requêtes/graphes stockés en Java, deltas recopiés par
session, grant temporaire sur stack, adaptation des ordinals de création statique,
effacement des flags du quota, second propriétaire d'exécution ou classe publique
annonçant une parité absente. Les IDs Volume restent implicites : pas de range
dense inventé ; un Ground généré peut décrire son range canonique exact. Le
remplacement d'une source sans mapping d'identités exige un nouveau départ.

Trois travaux primaires relus le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(durées de vie des références, threads et exceptions),
[draft ISO shared_ptr et memory_resource](https://eel.is/c++draft/util.smartptr.shared)
(dernier propriétaire et upstream ; [PMR](https://eel.is/c++draft/mem.res.public)
appartient au même travail, pas une quatrième source),
[C++ Core Guidelines R.1/R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(RAII et propriété explicite). Ils justifient ce raccord de propriétaires, pas de
nouveaux algorithmes. La qualification physique est consignée dans docs/build.md.

<a id="jni-execution-authority"></a>
## Autorité d'exécution JNI et captures de preuves

T172/P46, U03/U04/U07/U14/U25. NativeSession prolonge sa seule NavigationSession
C++ par admit/execution/propose/acknowledge/interruption/pending. Le noyau possède
déjà MovementExecution ; aucun owner ou automate concurrent n'est créé en Java.
Une admission transfère une proposition, sans effet hôte. Une commande reste une
intention jusqu'au reçu : l'hôte compare atomiquement observation, owner, révisions,
ordre et permis avant effet, puis rapporte son véritable résultat. Unknown ne
prouve ni absence d'effet ni arrêt ; une commande incertaine n'est pas réémise.

SessionPeer possède un grant d'exécution distinct du grant de planning, avant le
membre session dans l'ordre de destruction. admit prépare ce grant sous cap de
contrôle explicite et l'adopte uniquement sur committed, avant publication Java,
même en cas d'échec après transfert. Le refus garde le grant précédent. L'identité
d'exécution nulle reste interdite, comme à la frontière C. Les allocations
d'exécution utilisent la PMR agrégée existante. Une réparation ne renouvelle pas
ce grant, ne remplace pas son autorité et ne retire pas sa commande en attente.
Fermer reste refusé sous commande incertaine ou autorité physique non résolue.
Controls conserve ses trois composants/son constructeur JNI existants ; une
méthode additive lit la taille du grant d'admission. Ajouter un quota ne doit
pas changer la signature attendue par les anciens consumers JNI2. Les règles
de [compatibilité des records JLS](https://docs.oracle.com/javase/specs/jls/se25/html/jls-13.html#jls-13.4.27)
complètent les sources JNI/ISO/RAII ci-dessous ; la preuve binaire utilise l'ancien
owner compilé depuis Git avec la bibliothèque actuelle, sans nouveau SDK.

NativeExecution ne contient que des valeurs copiées : event, phase, authority,
issue, MovementStatus/Refusal, compteurs, policy/recovery, arrivée et sequence en
attente. Les commandes conservent candidate complet, priorité/programme/extension,
bits uint64, intervalle, flags et stamps. Les reçus exposent les mêmes détails
natifs. Les anciens DTO publics réduisent notamment les détails de refus ; on
ne les utilise pas comme protocole JNI intermédiaire. La parité publique reste
à effectuer, sans annoncer ces owners internes comme SDK achevé. Les valeurs
construites par l'utilisateur ne fabriquent pas de capacité ou de preuve native.

samplePending lit uniquement l'ADVANCE du bon numéro et du monde courant, via
le vrai sampleMovement. Il copie ses deux samples complets, contact/accélération
compris, ou aucun résultat. Travail et scratch d'inspection sont explicites,
indépendants des crédits d'exécution ; pas de renouvellement d'autorité. Temps et
mémoire de conversion sont O(1), hors coût du modèle/hôte/VM/allocateur. Le cap
d'inspection borne ses allocations temporaires ; il ne modifie pas les caps
configurés de préparation/sampling interne de MovementExecution.

NativeEngagement possède le vrai MovementEngagement : O(1) de faits et partage du
modèle, sans plan, monde ou grant retenu. Ses bounds utilisent le vrai noyau sous
grant/scratch bornés, avec refus ignorés latchés et première cause hôte conservée.
La capture ne prolonge pas l'autorité ni la promesse d'une trajectoire future.
NativeStop possède le vrai NavigationStop scellé par capture native ; aucun reçu
Java/observation seule n'est converti en preuve. Le stop reste absent avant une
interruption appliquée, même après annulation d'une exécution non commencée.
Les caps de capture comptent les contrôles natifs fixes ; données partagées du
modèle/programme, stockage hôte/VM et métadonnées d'allocateur sont séparés.

Observations/révisions/refus utilisent les convertisseurs mouvement communs.
Les optional effacés sont vérifiés avant lecture spécialisée ; NativeOwner,
Call, publishPeer, QueryScope et CallbackDispatch restent les seuls mécanismes.
Résultats et première cause sont publiés ensemble, sans JNIEnv conservé, nouveau
protocole de prêt ou callback au nettoyage. Les captures fonctionnent après
fermeture des entrées/session, avec le contrat de durée de vie des données hôtes.

Alternatives écartées : wrapper C, automate ou intégration physique dans Java/JNI,
grant emprunté sur stack, reprise de grant sur un statut terminal plutôt que commit,
DTO public appauvri comme intermédiaire, stop reconstruit depuis une observation,
capture conservant tous les inputs d'un plan. Follow/smoothing/avoidance/coordination
et leurs registres doivent encore rejoindre ce même owner ; aucune méthode factice
n'est ajoutée pour ces capacités. La reprise depuis stop, encore absente dans ce
lot, est désormais raccordée par les [terminaux natifs existants](#jni-stop-recovery).

Trois travaux primaires reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(captures et dernier propriétaire), [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(propriété des ressources). Le protocole d'effets/reçus et ses limites sont ceux du
kernel existant, pas un nouvel algorithme de binding. Preuves dans docs/build.md.

<a id="jni-stop-recovery"></a>
## Reprise JNI depuis un arrêt réellement observé

T172/P46, U03/U04/U07/U14/U25. AgentPlanRequest::afterStop capture immédiatement
la valeur du vrai NativeStop, l'observation et, si présent, le modèle natif résolu
avec sa durée. NavigationStop reste une preuve scellée par le noyau : ses valeurs
Info ne permettent pas de la fabriquer. Les types effacés, owners et conversions
sont vérifiés avant mutation du request ; une conversion échouée conserve son
état précédent. La capture est O(1) en temps/métadonnées retenues, hors VM,
allocateur et retrait des owners ; aucun répertoire de racines Java ou nouveau
grant. Le request possède les faits et partage le modèle, utilisables après
fermeture des façades sources. Les données hôtes conservent leurs propres obligations.

Les mêmes terminaux statique/session vérifient la preuve, le corps, l'absence
d'autorité observée, l'état et la fraîcheur. Une preuve absente est une entrée
invalide, pas un nouveau départ tacite. Un epoch ultérieur exige une progression
explicite de la même identité de monde, une observation fraîche et un connecteur.
Le connecteur rejoint l'état canonique sous travail/PMR du terminal et physique
réelle ; son coût distinct ne modifie pas le coût canonique de recherche.
Les requêtes generated Ground/Volume peuvent créer explicitement une nouvelle
source ancrée sur l'arrêt exact, sans réutilisation tacite d'IDs ordinales.
Une nouvelle admission doit fournir une nouvelle identité d'exécution.

NativeSession::reanchorFromStop porte observation, ancrage canonique et éventuelle
action incidente. La session vérifie son propre arrêt appliqué ; aucune preuve
externe ne remplace cet état. Une commande/autorité non résolue est préservée.
Sans connecteur, l'état doit égaler exactement l'ancrage. Avec connecteur, l'action
doit réellement desservir cet ancrage et sa préparation physique reste bornée.
LPA* peut rafraîchir le même départ ; déplacer le départ requiert une stratégie
native compatible, sans restart automatique. Snapshot/monde ne changent pas
implicitement. Le helper commun à reanchor et reanchorFromStop préflight le
contrôle et adopte le grant uniquement sur committed, avant publication Java,
y compris après un échec post-commit. L'ancien grant d'exécution demeure distinct.

Alternatives écartées : preuve reconstruite depuis un DTO, façade/modèle résolus
seulement au terminal, choix d'un ancrage approximatif en Java, abandon d'une
commande incertaine, renouvellement implicite d'autorité, second automate de
recovery ou prêt C. JNI2/C25 et les constructeurs existants restent inchangés.
Le raccord interne ne ferme pas la migration du DSL public, des registres custom,
du smoothing/suivi, de l'évitement ou de la coordination.

Trois travaux primaires reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, exceptions et threads),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(partage et dernier propriétaire),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(ressources possédées et nettoyage). Ils motivent ce raccord de propriété ; les
contraintes de fraîcheur et de connecteur sont celles du noyau existant, pas un
nouvel algorithme. Qualification ciblée dans [docs/build.md](build.md#jni-stop-recovery).

<a id="jni-smoothing"></a>
## Smoothing JNI dans les plans et sessions existants

T172/P46, U03/U04/U05/U07/U14/U25. NativeSmoothingRegistry possède directement
SmoothingRegistry. Ses quatre passes intégrées restent dans les fichiers
algorithms/ du noyau ; aucune courbe ou validation physique n'est reproduite en
Java/JNI. Une extension capture un CallbackDispatch via la fermeture native
enregistrée, sans liste de racines par consumer. Pas de remplacement de clé,
d'historique d'agent, d'IO ou de propriétaire d'exécution dans ce registre.

Setup borne N extensions, K octets UTF-8 et payload logique string/function/
dispatch. Contrôle fixe et tampon temporaire ont leurs caps séparés. Les entrées
intégrées, noeuds d'arbre, métadonnées shared_ptr/allocateur, références VM et
payload hôte restent distincts du compteur logique ; les limites N/K bornent sa
croissance. Le champ historique maximumWireBytes borne ici la conversion JNI,
pas une sérialisation C. Codec UTF-8 commun, y compris NUL et caractères non ASCII.
Un refus conserve les insertions précédentes ; le travail consommé n'est pas rendu.

La vue callback utilise le token QueryScope existant et la vraie Thread Java.
Elle expire avant la fin du scope natif, sans adresse publique, nouveau registre
de prêts ou protocole begin/end. inspect/configuration/phase/keep/shortcut/reshape
opèrent sur le vrai SmoothingPass. Les contraintes de courbe sont transmises au
noyau. Les snapshots consomment du travail, les knots du scratch ; un refus de
conversion reste latché même si le callback l'ignore. Les trials physiques masquent
le parent QueryScope pendant les callbacks enfants, sans supprimer ses allocations
ou renouveler ses crédits. Une inspection constate un état, pas une preuve future.

Le contrat Strategy Java existant déclare au retour uniquement son travail externe
aux opérations natives ; il est soustrait au même grant. Les allocations Java et
le temps de calcul hôte ne deviennent pas une mémoire native bornée ni un timeout
préemptif. L'accès direct à tout WorkContext C++ reste un point de l'audit du
contrat public lors du basculement ; cette tranche ne prétend pas qualifier le
nouveau DSL public ou rendre les allocations VM incluses dans le quota PMR.

NativePlan::smooth et NativeSession::smooth partagent une seule conversion des
permissions : les indices de phases capturent leurs vrais modèles C++ ; frontières,
input et output sont explicitement versionnés. Leurs spans sont empruntés pendant
le vrai smoothPrepared. M modèles/F frontières : O(M+F) temps/payload temporaire
natif borné, sans copie de graphe ou modèle. Les modèles sélectionnés sont une
permission hôte de transformation ; sélectionner une phase n'ajoute pas une
capacité physique au modèle. Le noyau conserve les protections et contrôles.

Le grant de préparation est local car le noyau ne le retient pas. Planning et
exécution conservent leurs grants propres. Publication/committed reste la décision
native, distincte de changed ou d'un statut après retrait de l'ancienne proposition.
Un guard post-commit peut encore échouer : pas de rollback Java fictif. Rapports
copient problème, MovementStatus/Refusal, révisions/configuration, coûts, toutes
statistiques et première cause originale avant acquittement dans Call. Work du
wrapper inclut conversion/guards ; statistics.work reste celui du compilateur.
Le refus du PMR agrégé est identifié depuis son propriétaire, sans le confondre
avec une panne allocateur et sans réinitialiser son quota.

Une exception hôte rend les révisions invérifiables pendant cet appel ; les guards
natifs peuvent rendre la session périmée. Préserver cette décision, garder la cause
et ouvrir explicitement une nouvelle tentative plutôt que réessayer tacitement.
Le lissage d'une proposition ne change pas l'ancienne autorité/commande engagée.

Alternatives écartées : prêts C/FFM, calculs de passes dupliqués, DTO comme modèle,
façades différées, nouveau budget par trial, changed assimilé à committed, retry
après epoch inconnu ou second automate d'exécution. JNI2/C25 restent additifs.
Suivi/évitement/coordination, registres de recherche custom, factories et DSL public
restent à raccorder avant retrait de leurs derniers consumers FFM/C.

Trois travaux primaires reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(ownership partagé) et [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(durées de vie/ressources explicites). Ils motivent ce raccord de propriété et
d'emprunts ; aucun calcul d'algorithme ne change. [Qualification ciblée](build.md#jni-smoothing).

<a id="jni-steering-registry"></a>
## Registre de steering JNI et consommateurs de profils

T172/P46, U04/U05/U06/U07/U14/U25. NativeRegistry possède un shared_ptr du vrai
SteeringRegistry et de son setup borné. share partage cette même instance, ses
counters, ses limites et son travail consommé ; fermer une façade ne retire pas
les stratégies retenues par une autre. Aucun historique d'agent, autorité ou
certificat de collision n'est créé. L'owner reste confiné à sa Thread Java ; ce
partage ne rend pas concurrent un registre C++ ou ses extensions hôtes.

Les six axes natifs sont conservés : linear/radial/tangential/angular/normal/drive.
Une fermeture native retient un CallbackDispatch portant calculateur et éventuel
validateur, sans liste de racines Java ou prêt C. Le noyau appelle aussi le
validateur pour une contribution de poids nul. Aucune clé n'est remplacée ni
aucun axe coercé. Les calculs restent dans les fichiers algorithms/ existants.

Setup borne N extensions, K octets UTF-8 et des descripteurs logiques string/
function/dispatch. Noeuds d'arbre, allocations standard de fermeture/contrôle,
VM et payload hôte restent distincts ; N/K bornent leur croissance. Conversion
et contrôles ont leurs caps explicites. Les tailles handleBytes/controlBytes
sont les contrôles requis par l'opération : create requiert peer + State ; share
requiert seulement peer, pas un nouveau State. Ces tailles ne sont pas du RSS
et les counters de setup partagé ne se somment pas entre façades.

Le callback reçoit tous les blocs SteeringInput : état/support/hostState, cible
et mouvement versionné, epoch/intervalle, plans et axes normalisés, facing,
forecast, attitude/rate, drive variant, rayon/ellipse/frame et lead. Les réglages
proviennent du même convertisseur que les profils. Les records Java sont des
copies possédées ; Context et segments natifs expirent à la fin du callback.
QueryScope/NativeQueryContext fournissent le vrai crédit et scratch, sans nouveau
grant, JNIEnv retenu ou callback au cleanup. Un dépassement ignoré reste effectif.
Le refus technique de scratch ne devient pas une fausse cause hôte ; une vraie
exception hôte survenant après ce refus reste conservée indépendamment.

N termes/K clés : conversion O(N+K) temps/payload, avec noeuds de chaînes stables
dans la même PMR pour éviter une invalidation par déplacement SSO. Les blocs
optionnels des compositions sont locaux à l'appel et gardent leurs vues valides.
Les collections effacées sont vérifiées avant accès JNI spécialisé. Le cap des
snapshots callback compte les layouts natifs visités, pas les tailles d'objets VM.
Les settings du DTO de composition doivent correspondre aux settings explicites
de l'évaluation/profil ; une divergence est refusée, jamais silencieusement ignorée.

evaluate/compose appellent les vrais services du registre. steer/composeSteering
configurent le même NavigationBuilder avec la vraie configuration NativeProfile,
sa provenance et son choix possédé ; aucun builder Java concurrent. Une recette
n'est pas reconstruite depuis son inspection. Un programme reste impossible à
contourner avec des termes pondérés. Sa table d'observations vérifie sa taille,
mais seul l'input sélectionné est lu, via SteeringProgramQuery et le vrai bind.
L'adaptateur de table reste local, avec caps de conversion et grant commun ;
aucune conversion préalable des branches inactives ou tentative de fallback.

Le résultat conserve les 29 SteeringStatus natifs dans Detail, y compris ceux
que l'ancien Steering.Issue ne sait pas exprimer. Une combinaison callback
OTHER/MISSING_DATA ne fabrique pas un diagnostic formation. Vecteurs, translation
passive, limite terminale, branche, configuration/epoch et première cause sont
copiés avant acquittement dans Call. Les statistiques natives work/peakBytes sont
distinctes des compteurs wrapper incluant conversion/dispatch ; elles sont
absentes lorsque le wrapper refuse avant l'appel natif. Pas de zéro présenté
comme mesure d'une étape qui n'a pas eu lieu.

Alternatives écartées : runtime Java de modes, wrapper C/FFM, réduction à Vec3,
omission des validateurs/options, root table par consumer, copie de registre par
agent, remise à zéro des caps sur share, lecture de toutes les branches ou
substitution de stratégies après refus. Trois travaux primaires reconsultés le
13 novembre 2026 : [Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(ownership partagé) et [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(ressources/emprunts). Ils motivent le raccord ; aucun algorithme n'est modifié.

Limites : les préférences ne prouvent pas la faisabilité physique. World JNI
implémente encore MovementWorld ; les capacités SteeringMovementWorld /
SteeringFollowingWorld, le suivi/admission sur la même session et l'acquisition
publique par ObservationSource restent à raccorder. Factories/DSL publics,
évitement/coordination et registres de recherche custom restent ouverts.
JNI2/C25 sont additifs ; cette tranche interne n'est pas un SDK JNI achevé.
[Qualification ciblée](build.md#jni-steering-registry).

<a id="jni-following-world"></a>
## Capacités du monde et suivi physique JNI

T172/P46, U03/U04/U05/U06/U07/U14/U25. Le monde de planning reste distinct du
monde courant. World est le propriétaire technique des callbacks, diagnostics et
d'un seul adaptateur C++ : MovementWorld, SteeringMovementWorld ou
SteeringFollowingWorld, selon les rôles explicitement déclarés par l'hôte.
Le Provider Java fournit une Definition immuable capturée une fois. Le type
exposé au noyau offre uniquement ses capacités réelles ; un monde ordinaire ne
passe pas le dynamic_cast du suivi orienté. Aucun diamant, copie de monde,
observation fabriquée ou validation physique de substitution.

Les shared_ptr alias standard retiennent ce même World dans les builders,
requests, plans et sessions ; les observers existants inspectent son unique
état. L'adaptateur est détruit avant callbacks/ressources. controlBytes borne le
payload du propriétaire et du plus grand adaptateur ; VM et contrôle standard
de shared_ptr restent distincts. Les contrôles Prepared et update sont ajustés
au vrai stockage, sans modifier leurs constructeurs Java existants.

Les rôles transmettent frame, endpoint/guide, observation facing/target/motion/
forecast et contrôle continu corps/contact/actuation. Locomotion conserve settings
natifs complets, préférences linéaire/angulaire, durée, passivité et limite de
vitesse terminale. Le candidat et la trajectoire proviennent du noyau ; une
préférence n'est jamais une preuve. QueryScope/ModelScope/TrajectoryScope et
NativeQueryContext gardent le vrai crédit/scratch, l'expiration et le masquage
du parent pendant les queries enfants. Les options coasting/boundary absentes
renvoient unsupported/capability. La vue de modèle de coasting emprunte le vrai
modèle sélectionné pour revision/passive/supportsAdvance/predict ; elle ne
fabrique ni candidat, propriétaire ou autorité.

NativeSession.follow partage le vrai RegistryState et sélectionne les modèles
de l'exacte séquence préparée. La conversion permissions modèles/jonctions est
commune avec smooth, dans navigation/detail : O(M+F) travail et payload PMR,
aucune copie de modèle/graph/trajectoire ; tri, éligibilité et physique restent
les responsabilités natives. Le noyau prépare la politique et possède le seul
MovementExecution. Le grant d'exécution est adopté iff committed avant résultat
Java, y compris après erreur post-commit ; un refus conserve le grant précédent.
Après transfert de la séquence, la priorité native authority-unresolved/not-ready
est préservée sans reconstruire les modèles depuis un DTO. L'admission ne
déplace pas l'hôte : commandes/reçus demeurent obligatoires.

Une source de programme expose sa frame vivante aux guards et acquiert seulement
la recette sélectionnée. Axes, settings et observations sont convertis sous cap
source explicite et grant commun ; les clés sortantes et records logiques sont
précomptés avant création Java, le décodage retour utilise le solde PMR du cap.
Le vrai recipe.bind possède ensuite son snapshot. Aucun builder de recette,
table de branches inactive ou fallback n'est reconstruit. Le source/shared-control
est alloué dans le PMR retenu de la session ; payloads VM/hôte et métadonnées
d'allocateur sont exclus. Le contrôle du grant, les permissions temporaires et
la politique ont leurs caps distincts. Le rapport garde révisions/statistiques
natives, compteurs de conversion et première cause jusqu'au graphe Java complet.
Le statut natif stale d'un guard peut accompagner une exception hôte originale :
les deux informations sont conservées, sans réécriture du diagnostic du noyau.

Alternatives écartées : World universel simulant les capacités, second arbre de
callbacks ou autorité, grant sur stack retenu par l'exécution, algorithme Java,
conversion des branches inactives et duplication des gardes de permissions.
Trois travaux primaires indépendants reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/scopes/threads/exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(alias et dernier propriétaire) et [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(ownership/interfaces). Ces travaux motivent le raccord ; aucun calcul de
navigation, steering ou physique n'est modifié.

Limites : ce lot raccorde le suivi à la session interne. Le terminal statique,
les consumers coasting/boundary, les sweeps tournants hôtes, l'évitement/
coordination, les registres de recherche custom et le basculement public cohérent
factories/DSL restent à qualifier/raccorder. Les capacités optionnelles ne sont
pas annoncées qualifiées par leur seule compilation. JNI2/C25 restent additifs ;
P46 et le produit complet restent ouverts. [Preuves ciblées](build.md#jni-following-world).

<a id="jni-static-execution"></a>
## Exécution statique JNI et contrat de commandes commun

T172/P46, U03/U04/U05/U06/U07/U14/U25. PlanPeer possède désormais un unique
optional de MovementExecution non déplaçable. Le slot est détruit avant le plan,
puis PMR/grant/inputs. Il appelle les vrais NavigationPlan::execution et follow,
sans takeSequence/reconstruction. Aucun slot engagé, même terminal ou pas encore
démarré, n'est remplacé implicitement. Le cap/report sizeof(PlanPeer) d'ouverture
inclut ce stockage inline ; admission ne crée ni contrôle supplémentaire ni grant.
La fermeture est refusée pour un pending ou une autorité non libérée.

Le plan et la session gardent leurs contrats natifs distincts. L'exécution statique
retient le grant d'origine du plan, déjà débité par le planning ; son follow
emprunte un crédit séparé de préparation et n'en retient aucune référence.
PreparationLimits expose work/input/source, sans champ de contrôle de grant
silencieusement ignoré. Admission.controlBytes vaut zéro pour ce transfert ; son
work est le coût de l'appel, tandis que le rapport d'exécution garde le cumul
original. Le booléen du terminal statique simple ne détaille pas tous les refus :
les problèmes réellement fournis par le plan restent disponibles, sans inventer
une cause plus précise. Une admission est un transfert, jamais un effet hôte.

NativeExecution.Owner est le contrat interne complet de commandes des deux
façades : report, propose, acknowledge, interruption, pending, sampling, engagement,
stop et close. Il réutilise NativeOwner ; aucune méthode par défaut ou protocole
de prêt par famille. Les effets exigent les vrais reçus. Le convertisseur C++
consomme une View de report/arrival/pending, indépendante de SessionPeer. Cette
vue coûte O(1) temps/stack sans allocation, callback ou nouvelle autorité. Les
deux références d'un pending utilisent une seule fonction de sampling native ;
leur grant explicite de lecture ne modifie pas celui de l'exécution.

Le lecteur commun de follow possède les permissions et partage le vrai registre
et la ProgramSource. Il recrée ses spans sur l'objet courant, sans vue conservée
sur un Input déplacé. Les modèles sont ceux de la séquence exacte ; seule la
branche native choisie est acquise et liée. Le PMR du propriétaire retient les
allocations source/politique, la conversion temporaire a son cap distinct. Après
transfert de la séquence, le terminal natif garde la priorité authority-unresolved/
not-ready. Snapshot et première cause sont acquittés après publication du graphe
Java entier ; un commit reste dans le slot si cette publication échoue.

Alternatives écartées : peer détaché empruntant plan/grant, second shared owner
pour fermer le plan prématurément, reconstruction depuis DTO, copie d'autorité,
grant local retenu ou remise à zéro du budget, duplications de sampling/permissions.
Trois travaux primaires indépendants reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/scopes/exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(ownership/destruction) et [C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(ressources/interfaces). Ils motivent le raccord ; aucun calcul du kernel changé.

Les consumers steering/coasting/boundary, évitement/coordination, registres de
recherche custom et factories/DSL publics restent ouverts. JNI2/C25 sont additifs,
les constructeurs existants sont conservés ; ce contrat interne n'est pas un SDK
achevé. [Qualification, commandes et limites](build.md#jni-static-execution).

<a id="rfui-binding-comparison"></a>
## Comparaison des bindings RFUI et RGN

Le 13 novembre 2026, l'utilisateur demande d'examiner RFUI comme référence
d'organisation. Revue en lecture seule du checkout voisin RFUI :
bindings/README.md, README.md, gradle/java-modules.json,
gradle/java-native.gradle, bindings/java/build.gradle et CMakeLists.txt,
Rfui.java, binding/RfuiStruct.java, support/jni_references.h,
scripts/native/portable-jni.py, jni_boundary.py et
docs/renderer-first/native-binding-parity.md. Ces observations décrivent le
code consulté, pas une qualification de RFUI ni une dépendance du build RGN.

### Frontières à conserver

RFUI sépare le produit C++ autonome (kernel, extensions, adapters), son binding
bas niveau (API Java, JNI, conversions, packaging) et ses services applicatifs
Java (application, glfw, desktop). Les outils de build/audit ne constituent pas
un autre runtime. Les identités Gradle/Maven sont indépendantes des chemins.
RGN conserve ces mêmes frontières par responsabilités : rgn-kernel,
rgn-java-bindings, Studio et platform-test. Aucune logique de navigation ne doit
migrer dans Java ou dans un convertisseur pour simplifier sa liaison. Un futur
binding consommera le produit C++ sans dépendre du Java.

Le contrat public C++ reste l'autorité ; les façades Java expriment ses opérations,
options, callbacks, diagnostics et durées de vie. La documentation RFUI distingue
explicitement accord déclarations/exports et parité sémantique : largeur signée/
non signée, nullabilité, overloads, paramètres de sortie et ownership doivent
encore être vérifiés. Le même critère s'applique à P46 : des probes internes ou
un export compilé ne terminent pas la migration du DSL public RGN.

### Génération observée et limites

RFUI emploie gdx-jnigen 2.5.2 comme outil de développement : ses méthodes Java
native portent des fragments C++ en commentaires, dont le glue est généré,
adapté par portable-jni.py puis compilé contre le runtime C++. Ce n'est pas une
génération de toute l'API Java depuis les headers C++. Des conversions, callbacks
et règles de durée de vie restent écrits dans le support du binding.

Pour RGN, générer les parties mécaniques est pertinent après identification du
contrat à générer. Reprendre ce mécanisme entier placerait les fragments natifs
dans Java et ajouterait un parser/réécrivain intermédiaire ; cela ne réalise pas
à lui seul U25, qui définit le DSL en C++. Aucun nouveau générateur ou framework
n'est donc ajouté sur la seule base de cette comparaison. Les headers javac -h
existants restent l'autorité des signatures JNI ; les opérations et garanties
restent celles des API natives. Une génération supplémentaire doit retirer du
glue réellement répétitif et posséder un contrôle de dérive, sans recopier les
algorithmes ni inventer des paramètres/capacités absents.

RFUI reconstruit un inventaire complet de headers javac dans un dossier temporaire,
ne remplace les headers stables que si leurs octets diffèrent, et retire les
headers devenus sans déclaration. Ses sources portables suivent aussi une écriture
conditionnelle et retirent les unités disparues. Le pipeline JNI de RFUI conserve
ses déclarations dans les sources Java et des convertisseurs dédiés à la JVM.
[RFUI, build du binding à la révision inspectée](https://github.com/Melon-Trick/RFUI/blob/02442716c34789ebd1d64a1f9c87a437f82afa54/bindings/java/build.gradle).

Dans RGN, `publishJniHeaders` publie à CMake l'inventaire émis par `compileJava`.
Le dossier de compilation appartient à Gradle et le dossier publié garde les
mêmes chemins pour les arbres CMake existants. La publication conserve les
horodatages à contenu identique et retire les headers javac orphelins.
Le build incrémental Gradle 9.7.1 a correctement retiré les sorties après
suppression de la dernière méthode native ou de la classe. Cela permet de
conserver la compilation Java incrémentale. Une publication directe conservait
le coût de réécriture des fichiers javac. Une régénération complète à chaque
compilation aurait ajouté du travail à javac. Le gain vérifié porte sur
l'invalidation des headers, sans mesure de temps de compilation natif.
L'inventaire privé ajoute environ 135 Kio par OS dans les arbres existants.
[Gradle Java Plugin](https://docs.gradle.org/current/userguide/java_plugin.html),
[javac -h](https://docs.oracle.com/en/java/javase/25/docs/specs/man/javac.html)
et [CMake, copie conditionnelle et horodatage](https://cmake.org/cmake/help/latest/policy/CMP0058.html).

Sur le vrai module avec JDK25 sous Windows et Linux, les 50 en-têtes existants
gardent leurs octets et horodatages à travers l'ajout, le changement de
signature et le retrait d'une déclaration de test. Après une modification
du corps Java seul, Gradle juge la publication à jour. Les deux configurations
CMake demandent la publication en amont. Le test ne reconstruit pas le natif.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

### Propriété et suite de migration

RFUI distingue les vues empruntées et les propriétaires destructibles. Ses vues
bas niveau exposent encore des pointeurs bruts ; elles ne sont pas un modèle à
copier pour les owners RGN confinés et leurs grants/PMR non déplaçables. Le
LocalReference/GlobalReference consulté est un RAII portant JNIEnv ; sa portée
d'usage importe. RGN conserve son GlobalReference portant JavaVM, qui obtient le
JNIEnv du thread courant au cleanup, ses scopes de query expirables et les
publications atomiques existantes. Aucun emprunt callback n'est rendu durable
par une simple valeur de pointeur.

Le principal écart actuel dans RGN demeure la coexistence transitoire des façades
publiques FFM/C et des nouveaux owners JNI internes. P46 doit raccorder les
factories/DSL et consommateurs, puis retirer ensemble anciens glue, registrations,
headers et launchers devenus sans consumer. Ajouter des owners internes seuls
ne clôt pas cette tâche. Le raccord steering déjà engagé reste à qualifier ;
la comparaison n'autorise ni retour à l'ancien moteur ni nouveau backend
sélectionnable. Pas de déplacement cosmétique global des dossiers ou nouveau
module applicatif vide.

Fondements indépendants reconsultés :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(signatures, références, thread/scopes et exceptions),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(partage et destruction du vrai propriétaire) et
[C++ Core Guidelines, interfaces et RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(contrats et ressources). Ces travaux motivent les frontières et précautions ;
ils ne prouvent pas la parité ni une meilleure performance de l'un des projets.

<a id="jni-steering-execution"></a>
## Terminaux de steering JNI, coasting et frontière retenue

T172/P46, U03/U04/U05/U06/U07/U14/U25. NativeSteeringExecution appelle les
terminaux publics NavigationBuilder::buildSteeringExecution et
continueSteeringExecution. Le PreparedSteeringPhase privé n'est pas exposé ;
aucun candidat, modèle, trajectoire ou autorité n'est reconstruit depuis un DTO.
La façade implémente le même NativeExecution.Owner que plan et session, avec
View, conversions commandes/reçus, sampling, engagement et arrêt communs.

Le peer non déplaçable possède configuration immuable, vrai registre partagé,
World capable et corps, grant cumulatif et OwnerMemory, puis un unique optional
MovementExecution détruit en premier. Le modèle initial est capturé du vrai
ModelPeer ; slot/pending retiennent les modèles dont ils ont besoin. Pas de pin
inutile du premier modèle après transition. Le World doit réellement fournir
SteeringMovementWorld ; un monde ordinaire est refusé avant entrée du terminal,
sans faux rapport de préparation. Steering seul suffit, sans rôle following.
Les rôles coasting/boundary absents conservent leurs refus natifs.

Limits sépare travail, payload PMR agrégé et contrôles fixes du peer/World.
Les allocations de conversion et callbacks utilisent des quotas enfants sous
ce même PMR, avec caps entrées/clés/input/source. Les owners partagés hérités,
blocs de contrôle shared_ptr, métadonnées allocateur et données VM/hôte sont
exclus des tailles de payload ; les compteurs ne sont ni RSS ni CPU. OwnerMemory
factorise l'observation par opération déjà utilisée par SessionPeer : begin
efface l'observation du dernier refus, sans remettre à zéro quota, résident,
pic ou grant. resources lit sans reset ; l'épuisement de travail est cumulatif.
La continuation emprunte exclusivement le grant original de MovementExecution.

La préparation initiale ne déplace pas l'hôte. Avant publication Java, son slot
est non démarré, libre, sans pending/effet : rollback jusqu'au graphe Build entier.
Une fois publié, close refuse tout pending ou autorité non libérée. Une
continuation commise adopte sa transition dans le même pending avant résultat
Java ; une erreur de publication ne retire pas ce commit et ne crée aucun grant.
Les causes sont acquittées seulement après construction du graphe résultat entier.

NativeInputs contient les données de composition, table, source synchrone,
conditions ou forêt de guards. Les sélecteurs et GuardBuilder C++ choisissent,
puis seule la composition choisie est décodée. Table et source utilisent le vrai
SteeringProgramQuery/recipe.bind ; les tables n'itèrent pas les branches inactives.
Les programmes de profil ne sont pas contournables par une sélection éphémère.
Les convertisseurs de guards, compatibilité, binding et table sont partagés avec
les choix/évaluations/suivi existants ; aucun second interpréteur Java.

Une source reçoit observed/epoch/durée, branche, axes et settings complets, puis
retourne un snapshot vérifié contre corps/source/version/epoch. Clés et payload
logique sortants sont précomptés avant allocation Java ; conversion et requêtes
dépensent le même grant. Le scope et ses vues expirent au retour. Le coasting
reçoit le modèle réellement sélectionné : révision/passivité, supportsAdvance
et predict. La query parente est masquée aussi pendant le callback pur
supportsAdvance, comme pendant la query enfant de predict, puis restaurée.
Une vue sauvée par l'hôte ne devient pas un modèle durable.

Report distingue refus de conversion, refus de ressource observé et Preparation
réellement retournée par le terminal. Preference copie les valeurs/statistiques
natives ; elle n'invente pas de compteurs de wrapper à zéro. Le registre conserve
son Evaluation et son constructeur initial, projetant ce même snapshot avec ses
propres coûts réellement mesurés. La préférence physique est absente avant sa
liaison native au profil. work/totalWork et résident/pic/conversion/contrôles du
rapport physique restent distincts de cette préférence et de preparation.work.

Le boundary est une permission hôte avec fallback physique borné. Commande et
reçu doivent en porter l'écho exact ; UNKNOWN ou mauvais écho ne résout pas un
effet. frontier copie seulement l'endpoint confirmé sous l'autorité retenue.
continueWith garde cette autorité, vérifie l'observation et le renouvellement du
permis, et propose une transition. Sans nouveau permis, la phase suivante libère
normalement ; un permis de même identité doit avoir une révision plus récente.
Interruption et arrêt exigent toujours leurs commandes/reçus physiques.

Alternatives écartées : PreparedSteeringPhase privé comme ABI, recette/modèle
fabriqué par DTO, copie de toutes les branches, source ou grant stack retenu,
autorité parallèle, reset à une frontière, validation translation substituée au
sweep orienté, succès pour une section configurée sans input. Les trois travaux
primaires indépendants reconsultés le 13 novembre 2026 sont
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/scopes/exceptions), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(ownership et destruction) et [C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent ce raccord ; aucun algorithme de navigation/physique du kernel n'a changé.

La physique générale du sweep appartient à l'hôte. La fixture qualifie un cuboïde
à orientation constante, des cubiques à accélération constante et un modèle
passif rectiligne connus ; elle refuse les autres mouvements/rotations. Sa preuve
utilise enveloppe continue, corps, contact et actuation, pas deux points seuls.
Évitement/coordination, recherche custom, autres terminaux et cutover public du
DSL/factories restent requis. Ce raccord interne n'est pas un SDK public complet.
[Qualifications ciblées et limites](build.md#jni-steering-execution).

<a id="jni-avoidance-population"></a>
## Voisinage, population préparée et steering indépendant JNI

T172/P46, U02/U03/U04/U06/U07/U14/U25. NativeNeighbors et NativePopulation
respectent les deux contrats C++ NeighborSource et AvoidancePopulation. Le
premier contient les observations immuables et leur vrai index ; le second
contient les réglages préparés et partage cet index. Les descriptions, boîtes,
observations, connaissance de vitesse et politique réciproque explicite sont
copiées par les convertisseurs communs, sans tri/détection de voisins Java.
Coverage absente reste une absence de couverture, pas un monde vide.

SourceState possède crédit de setup, OwnerMemory puis vrai NeighborSource détruit
avant son PMR. Seul un shared_ptr alias sur SourceState est donné aux consumers ;
le contrôle original alloué par le builder n'échappe pas sans son upstream.
PopulationPeer possède le vrai AvoidancePopulation et son SourceState. SourceState
ne possède aucune population préparée : pas de boucle d'ownership. Les aliases
et weak aliases utilisent le contrôle standard de SourceState ; l'index original
et son quota se retirent avant l'upstream. Partage O(1), sans copie de graphe ni
répertoire de racines. NativeOwner/readPeer/publishPeer restent les seuls scopes.

La construction borne contrôles fixes, input, acteurs/feuilles, payload retenu et
PMR agrégé. Les contrôles shared_ptr/allocateur et données VM/hôte sont exclus
explicitement. Préparer plusieurs populations, même via un autre alias, consomme
le même crédit setup ; partager ne le renouvelle pas. Un alias de lecture reste
possible après épuisement du setup et ne rend pas une préparation à nouveau valide.
Statistiques natives et compteurs de conversion/owner sont distincts, sans mesure
fabriquée avant entrée du builder. Publication du graphe résultat atomique.

Chaque query reçoit un grant de lecture et un cap temporaire explicitement
fournis, séparés du setup. Les indices sont locaux à la révision, sans ordre de
distance promis. Population/frame/temps/enveloppe fermée/exclusion sont transmis
à NeighborSource::query ; count, requiredCount et statistiques restent natifs.
Le buffer size_t natif ne peut pas aliaser un long[] JVM. Pour C slots et K
résultats, l'adaptateur utilise O(C+K) travail et O(C) scratch borné, en plus de la
query native et des coûts VM. Il construit le résultat complet avant copie du
préfixe ; tout refus rapporté laisse le tableau Java intact. Un manque de crédit
après READY natif reste un refus de publication, sans réécrire le résultat natif.
Les alias n'ajoutent pas de mémoire permanente par agent/query.

La [façade JNI82](build.md#jni-public-neighbor-snapshot) réutilise ce même
propriétaire pour `NeighborSnapshot`. Le propriétaire de lecture et celui
de l'évitement préservent chacun la durée de vie du même `SourceState`.
La préparation publique contrôle le monde commun déjà résumé pendant la
capture. Les conversions d'observation et les sorties de requête sont
communes aux consommateurs.

Le [raccord JNI83](build.md#jni-host-neighbor-index) ajoute un
`NeighborSource` dont l'index appartient à l'hôte. L'adaptateur partage les
contrôles scalaires du BVH et conserve les observations et le tampon
borné sous `SourceState`. Un unique rappel synchrone sur le thread
propriétaire fournit les recouvrements, que le pont vérifie avant copie.

NativeAvoidance.Independent est un input de phase explicitement sans engagements,
contingencies ou permis coordonné. Il transmet population, selfIndex, attestation
du hull continu et plan de vitesse optionnel au vrai AvoidancePhaseInput. Les
terminaux build/continue de steering l'empruntent pendant la préparation seulement.
L'exécution ne retient pas la population, ni un nouveau grant/owner. Une continuation
nécessite une population fraîche correspondant exactement à l'observation confirmée.
Les points d'entrée JNI précédents gardent leurs signatures ; les variantes
évitement sont additives, avec helpers de préparation/publication communs.

Alternatives écartées : index copié par agent, source PMR sortie seule, cycle
source/population, pointeur C/FFM comme identité native, buffer partiellement écrit,
coopération inférée d'un owner et API générique promettant les engagements non
raccordés. Trois travaux primaires indépendants reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(scopes/références/signatures), [draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(aliases, contrôles et destruction), [C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(durées de vie et séparation des contrats). Aucun calcul BVH/ORCA du kernel modifié.

Limites : les façades JNI restent confinées au Thread Java propriétaire ; leur
partage ne prouve pas une extension hôte thread-safe. Le contrôle indépendant
repose sur les hypothèses natives de complétude, horizon et bornes de déplacement,
sans spawn inobservé. Il ne prouve ni arrivée ORCA générale ni coopération. Les
sources NeighborSource custom, engagements/contingencies/permis coordonnés, autres
consumers et cutover public du DSL restent à raccorder avant parité P46 complète.
[Qualification ciblée](build.md#jni-avoidance-population).


<a id="jni-coordinated-inputs"></a>
## Inputs coordonnés JNI : engagements scellés et alternatives hôtes

T172/P46, U02/U03/U04/U06/U07/U14/U25. NativeAvoidance.Coordinated compose le
vrai AvoidancePhaseInput ; les terminaux build/continue de NativeSteeringExecution
le consomment dans les mêmes propriétaires, World, registre, modèles, PMR et grant.
Independent conserve son contrat et ses signatures. Les quinze entrées JNI
existantes sont conservées ; deux variantes nommées sont additives, JNI2/C25.
Aucun calcul ORCA, vérificateur continu ou algorithme Java n'est ajouté/modifié.

Le reader non déplaçable copie les vrais MovementEngagement depuis
NativeEngagement après contrôle NativeOwner/Thread/closed/busy sous Call.
L'engagement reste scellé par l'autorité après reçu appliqué ; observation, modèle,
programme et receiptSequence ne sont pas reconstruits depuis un candidat Java.
La population partage son vrai source/PMR. Les indices des commitments et les
lignes du permis sont conservés dans l'ordre fourni : le noyau vérifie ordre,
observation complète, séquence, révisions, couverture, durée et séparation.
Une connaissance de vitesse ou un owner seul n'implique aucune coopération.

NativeContingencies fournit Description/Branch/Window/Source, simples déclarations
hôtes. Chaque Branch adapte MovementContingency ; sa description est copiée une
fois, ses méthodes de métadonnées sont O(1), sans rappel Java. Window adapte le
vrai ensemble fini de branches avec sa révision propre et ses pointeurs stables.
La vérification native conserve les frontières de changement et contrôle chaque
alternative éligible séparément ; pas de remplacement par une branche par défaut.
L'hôte garantit l'immuabilité des listes et du comportement pendant le borrow.

Pour P engagements, B branches et au plus P fenêtres, conversion O(P+B), espace
temporaire PMR O(P+B), O(1) références JNI locales par ligne. Un reserve unique
stabilise le tableau des engagements ; des listes PMR stabilisent les adaptateurs
et leurs tableaux de références, sans second parcours de listes Java mutables.
MaximumPeers/maximumBranches bornent les captures ; maximumInputBytes précompte
les deux records fixes de phase/permis, puis borne les tableaux et nœuds réels.
Le PMR de conversion reste sous le PMR agrégé de l'autorité. Les contrôles PMR,
shared_ptr/allocateur et allocations VM/hôte sont exclus des compteurs de payload.
La part fixe précomptée est une limite logique, pas une allocation résidente.

Bounds emprunte le WorkContext natif : un crédit de dispatch, payload fixe
précompté et scratch enfant sous maximumCallbackBytes, sans nouveau grant.
QueryScope masque un éventuel parent et restaure sa vue après destruction enfant.
NativeQueryContext ferme ses vues avant libération C++ des allocations. Tout
échec de crédit/scratch ignoré par le callback reste un refus ; une vraie exception
hôte conserve sa première identité dans Call, distincte des refus de ressources.
Le dispatch garde seulement les références de callback nécessaires au borrow,
portant JavaVM, jamais un JNIEnv durable ni un registre de racines. RAII retire
adapters/références sur succès comme refus ; aucun callback au cleanup.
Les coûts de calcul de bounds, de vérification native et de VM sont exclus des
complexités de conversion. Les types des collections/Optional effacés sont contrôlés
avant utilisation des éléments. Aucune copie de trajectoire ou autorité par pair.

NativeAvoidance.Permit est une déclaration émise par l'hôte, pas un certificat ni
une registration physique. Le noyau vérifie ses peers contre les engagements et
ne transporte ensuite que sa révision dans commandes/reçus. L'hôte doit maintenir
le programme nominal ou les alternatives admises jusqu'au règlement physique,
y compris pendant UNKNOWN. Les snapshots peuvent fermer après le borrow ; cela
ne règle aucun effet. Le raccord du vrai CoordinationPermitRegistration, puis
des autres terminaux propose/follow, reste requis avant coopération JNI complète.
Les factories/DSL publics, sources custom et retrait FFM/C restent aussi ouverts.

Alternatives écartées : engagement fabriqué depuis un DTO, permis déduit
automatiquement, pointeurs C/FFM comme identité, captures non bornées, branches
ignorées, copie de l'index par agent et grant renouvelé par callback. Trois travaux
primaires indépendants reconsultés le 13 novembre 2026 :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, signatures et exceptions),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(partage/destruction du vrai propriétaire),
[C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
(contrats et durée de vie). Ils motivent le binding, pas une nouvelle preuve ORCA.
[Qualification ciblée et limites](build.md#jni-coordinated-inputs).


<a id="jni-public-phase"></a>
## T172 P46 — façade de phase et modèles d'entrée (JNI22/C25)

BoundPhase consomme NativeSteeringExecution et son unique BoundExecution. Les
entrées publiques cubic/sampled restent des paramètres hôtes : conversion vers
MovementDescription ou SampledMovementInput, puis les interprètes C++ existants.
Le créateur sampled est commun au modèle propriétaire et à la préparation de
phase. La phase n'ouvre pas un modèle Java temporaire ou un second grant. Dans
le rôle profil, la clé UTF-8 désigne l'entrée réellement sélectionnée et partagée
par la configuration capturée ; une inspection Java ne reconstitue pas ce modèle.
ConfiguredModel échoue si cette capacité ou cette entrée n'existe pas.

Le budget cumulé et son état d'épuisement appartiennent à l'owner. Resources expose
son remainingWork, utilisé par frontier même si les limites d'adoption diffèrent.
L'identité body explicite reste distincte de l'observation, pour que le kernel
refuse une discordance. Monde publié, observation et frame restent contrôlés.
Une continuation emploie le registre emprunté de sa tentative ; l'absence publique
sélectionne explicitement les intégrés, sans hériter d'un callback précédent.
Ce registre intégré est confiné à l'owner, sans peer Java ni singleton mutable.
Ses nœuds standard sont hors PMR ; son contrôle inline fait partie de sizeof(Peer).

Le cap maximumWireBytes désigne ici l'entrée logique admise : modèle, conditions/
gardes et observations sélectionnées s'y ajoutent avec contrôle de débordement.
Les autres compositions ne sont pas converties. MaximumConversionBytes borne
la PMR de conversion, maximumModelBytes le modèle retenu ; contrôles fixes, JVM,
allocateurs et traitements hôtes restent distincts. L'agrégat simultané des caps
conversion/scratch/check/sampling borne le resource de l'owner ; son addition
vérifiée refuse un dépassement numérique et ne renouvelle aucun budget. Le
rapport public de préférence conserve wireBytes=0, car aucun wire C25 n'est
émis ; ce zéro ne mesure ni l'entrée logique, ni la JVM, ni le modèle. Le pic de
conversion vient de la préparation réelle, le travail de préférence de son calcul.

Seule l'ouverture locale peut dériver plane/rendezvous de la composition choisie ;
les réponses explicitement fixes ont priorité. Continuations et profils gardent
leur configuration physique et les contrôles de compatibilité. Commandes, reçus,
frontières, engagements et arrêt utilisent l'autorité C++ existante. Une nouvelle
révision du permis reste requise ; le binding ne l'invente pas.

Décision et alternatives : partager les créateurs, l'owner et ses contrôles plutôt
que préparer des modèles à part, recopier un profil, une registry ou l'automate
d'exécution en Java. [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
documente références/threads/exceptions ; [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
sépare proxies et politiques de propriété ; [ISO basic.life](https://eel.is/c++draft/basic.life)
définit les limites des emprunts C++. Ce sont trois sources indépendantes pour
la frontière, pas une preuve de nos parcours physiques. Les interfaces complètes
de choix et leur acquisition, puis les profils/contextes/DSL et les fabriques
globales restent à raccorder ; aucune bascule globale ou parité totale annoncée.
[Qualification ciblée](build.md#jni-public-phase).

<a id="jni-public-choice"></a>
## T172 P46 — façades de recettes et programmes (JNI23/C25)

BoundRecipe et BoundProgram implémentent les contrats publics entiers, sur de
vrais NativeChoice. Ils consomment le registre public qualifié et BoundPhase ;
les fabriques globales attendent encore les profils et leurs consommateurs.
Le résultat de création copie les axes réellement publiés par le C++, une fois,
sous crédits de copie. Une clé explicitement vide reste refusée par le builder.
Le snapshot Java est une valeur possédée ; il ne reconstitue jamais une recette
ni une autorité. Report et snapshot restent lisibles après fermeture.

Setup partage chaque recette dès when/otherwise. Les captures ont leurs vrais
handles C++, même si l'original Java ferme avant build. Métadonnées de gardes et
axes restent immuables ; interprétation, validation et sélection sont natives.
Une capture débite un crédit de setup ; le builder natif reçoit seulement les
crédits restants. Une publication réussie libère les captures du builder ; un
échec les conserve jusqu'à close. Share copie le variant et ses références
partagées en O(1), sans recopier clés ou arbre. Son plafond public borne le
contrôle natif partagé ; son rapport public reste le rapport historique du setup.

MaximumWireBytes borne désormais le setup logique JNI : captures fixes et
valeurs d'entrée (axes/clés ou limites, choix et nœuds de gardes), avec préflight
arithmétique avant conversion. Conversion PMR, payload des recettes, gardes et
programme gardent leurs caps distincts ; payload partagé hérité, JVM et contrôles
d'allocateurs restent séparés. Les métriques keyBytes/inputBytes viennent du C++.
Le SDK conserve le nom wireBytes pour ce setup logique, sans prétendre émettre
un buffer C25 ou mesurer la mémoire JVM. Les phases non exécutées restent non
rapportées dans le résultat JNI ; les champs scalaires du rapport SDK gardent
zéro dans ce cas, sans transformer ce zéro en mesure de résidence.

Les compositions intégrées et explicites emploient le même bind/compose natif.
Le premier chemin n'ouvre pas de registre Java temporaire : B entrées intégrées,
O(B log B) de setup standard transitoire par appel pur, hors PMR. Il ne s'agit
pas d'un gain CPU revendiqué ni d'un singleton mutable partagé. Les programmes
acquièrent une seule observation après sélection native. Métadonnées d'axes et
observations entrantes consomment le même cap de clés ; le binding ne le relève
pas quand un appelant choisit de lire les axes. Les préparations physiques
réutilisent l'owner/registre conservés de BoundPhase, ses quotas et ses reçus.

Alternatives écartées : recopier les recettes depuis leurs axes, garder leurs
originaux ouverts par convention, évaluer les gardes en Java, créer un grant ou
une autorité par façade, ignorer les plafonds faute de wire C25. Les politiques
de proxy et de partage suivent [SWIG Java](https://www.swig.org/Doc4.5/Java.html),
les règles de références/threads/exceptions [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
et les limites d'emprunt [ISO basic.life](https://eel.is/c++draft/basic.life).
Ces trois sources indépendantes motivent la frontière ; les parcours réels sont
qualifiés dans [le banc ciblé](build.md#jni-public-choice). Ce lot ne bascule pas
les fabriques globales ni les captures publiques des profils, et ne clôture pas
P46 ou le retrait C/FFM.

<a id="generated-language-bindings"></a>
## Générer les bindings multilangues depuis les contrats C++

Le 13 novembre 2026, l'utilisateur demande de rendre l'ajout et la maintenance de
plusieurs langages réellement simples, en citant RFUI. Cette priorité intervient
pendant P46 : poursuivre une adaptation manuscrite opération par opération ne
répondrait pas à cette demande. Le début non qualifié de registration JNI est
retiré ; la fonctionnalité reste requise. Le lot coordonné qualifié ne change pas.
Aucun nouveau backend de production ou générateur n'est déclaré livré ici.

<a id="rfui-projection-dependencies"></a>
### Dépendances découvertes depuis le produit natif

Le checkout RFUI `f8120fe673f69c415870ae3d3e14c2528311dc67` donne au
binding Java sa cible CMake, qui lie `RFUI::Kernel`, sa génération JNI et
son paquet. Gradle découvre les fichiers qui déclarent des méthodes
natives et le générateur consomme leur Java et leurs fragments C++.
Les aides applicatives résident à part. RGN applique le même découpage
des produits avec une source d'autorité C++ pour Java et Rust.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/f8120fe673f69c415870ae3d3e14c2528311dc67/bindings/README.md),
[génération RFUI](https://github.com/Melon-Trick/RFUI/blob/f8120fe673f69c415870ae3d3e14c2528311dc67/gradle/java-native.gradle).

Le paquet C résout ses déclarations avec les répertoires publics de
`RGN::Kernel`, la même cible que celle utilisée pour le lien. Selon la
configuration, ils désignent l'arbre de build ou les headers du kernel
installé. Clang découvre leurs includes transitifs par famille. CMake
conserve les dépendances entre projections C, notamment Ground vers
Execution et Session vers ses cinq headers publics. Un inventaire
manuscrit par famille peut omettre une dépendance indirecte. Une
invalidation de tout l'arbre augmenterait les régénérations des
familles indépendantes. Une configuration qui choisit un kernel
installé suit ce paquet même si le checkout du kernel a évolué.
[Clang, dépendances du préprocesseur](https://clang.llvm.org/docs/ClangCommandLineReference.html#dependency-file-generation),
[CMake, DEPFILE](https://cmake.org/cmake/help/latest/command/add_custom_command.html#command:add_custom_command),
[Ninja, depfile](https://ninja-build.org/manual.html#_depfile).

Une façade de langage conserve ses conventions d'erreurs, d'emprunts
et de fermeture. Le générateur produit les valeurs et conversions
déterministes depuis les déclarations sélectionnées. La prochaine
preuve commune concerne le modèle hôte opaque. La même opération
C++ doit être exercée avec des callbacks Java et Rust, y compris en
cas de refus. Le code de JNI existant garde ses références JVM.
Le transport C historique de test se retire à mesure que ses
consommateurs sont couverts par les produits actuels.
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[bindgen](https://rust-lang.github.io/rust-bindgen/).

<a id="installed-host-model-design"></a>
#### Modèle hôte opaque dans le paquet C

Un handle C de modèle possède un `shared_ptr<const MovementModel>`.
Le catalogue emprunte ce handle pour résoudre l'entrée du même type
variant qu'en C++. Il conserve le modèle et vérifie sa révision.
Le profil et la session épinglent cette même instance. L'état hôte
muni d'un destructeur est transféré dès l'appel de création, même
face à un refus. Un état fourni sans destructeur reste à l'appelant.
Le dernier détenteur libère l'état sur le thread propriétaire.
Le plafond du modèle couvre le handle et l'allocation partagée.
L'état propre à l'hôte, le contrôle du quota et les métadonnées
d'allocateur sont hors de cette mesure. L'entrée opaque refuse aussi
une déclaration de transfert de gravité sur la même entrée. Inclure le callback dans
chaque catalogue dupliquerait son état et rendrait la destruction
ambiguë lorsque deux profils sélectionnent le même mouvement.
[C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[SQLite, callbacks et destructeur d'état](https://sqlite.org/c3ref/create_function.html),
[Rust FFI, callbacks synchrones](https://doc.rust-lang.org/nomicon/ffi.html#callbacks-from-c-code-to-rust-functions).

Les valeurs de prédiction, d'échantillonnage et de statut sont
générées depuis le contrat C++. Les capacités sans contexte restent
synchrones et sont invoquées sous un guard sans jeton. Les rappels de
prédiction, d'échantillonnage et d'enveloppe débitent le crédit
cumulatif de leur opération. Le modèle qui échantillonne dans le
monde peut demander ses métadonnées et sa pose depuis le même scope.
Une requête de pose imbriquée masque le prêt parent et conserve le
crédit. Le modèle ne peut pas acquitter un ordre depuis un callback.
Une erreur de pose ou de crédit reste visible même si le rappel renvoie
un résultat prêt. Les valeurs retournées restent des propositions
soumises à la validation physique native. Donner un handle de monde
durable ou une seconde autorité au callback permettrait de dépasser
la durée du prêt. JNI garde ses objets et références JVM et appelle
le même contrat `MovementModel`.
[Oracle JNI, références et threads](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI, durées de vie](https://doc.rust-lang.org/nomicon/ffi.html),
[C++ objet et durée de vie](https://eel.is/c++draft/basic.life).

<a id="installed-session-smoothing-design"></a>
#### Lissage des propositions dans le paquet C

Le profil copie une chaîne de clés et les réglages typés sous ses
plafonds existants. La session prépare cette chaîne avec le registre
natif. Un client lit la révision et les phases par copies de taille
fixe. Les permissions désignent les modèles par ordinal dans cette
révision, puis le binding épingle les mêmes propriétaires que le plan.
Un emprunt de la séquence traverserait l'ABI et pourrait survivre à
une réparation. Une recherche par révision de modèle seule ne
distinguerait pas deux objets hôtes portant la même révision.
[C++, vues et durée de vie](https://eel.is/c++draft/span.overview),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[Oracle JNI, références et transitions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

C et JNI utilisent les mêmes règles pour exclure les modèles de
transfert mixte et protéger leurs jonctions. Chaque passage respecte
le plafond de coût et les contrôles physiques du compilateur natif.
La spline naturelle conserve les échéances. Son accélération est continue aux
jonctions et nulle aux deux extrémités dans la tolérance configurée.
Une référence cubique absente ou incohérente rend le segment
inéligible. Le lissage publie une nouvelle proposition selon le
contrat existant. Le grant de l'appel couvre le staging et la
préparation. L'admission et les reçus restent dans l'autorité native.
Recalculer une spline côté Rust dupliquerait le compilateur et son
contrôle de l'enveloppe physique.
[Carl de Boor, références sur les splines](https://pages.cs.wisc.edu/~deboor/),
[SciPy, conditions de bord naturelles](https://docs.scipy.org/doc/scipy/reference/generated/scipy.interpolate.CubicSpline.html),
[SQLite, publication transactionnelle](https://www.sqlite.org/lang_transaction.html).

<a id="installed-session-following-design"></a>
#### Adoption du suivi linéaire et du suffixe de phase

Le profil C sélectionne une stratégie linéaire du registre natif,
les poids, les limites de balayage et de récupération ainsi que
les plafonds de configuration et de politique. Le résolveur
natif valide et capture ces réglages. L'admission vérifie la
révision et l'épisode du guide avant de résoudre les modèles et
les jonctions. Le lissage et le suivi C épinglent les mêmes objets
et appliquent les protections communes des transferts mixtes.
Une sélection par clé de catalogue seule pourrait viser un modèle
qui n'appartient plus au guide courant.
[C++, partage de durée de vie](https://eel.is/c++draft/util.smartptr.shared),
[Rust FFI, emprunts et représentation](https://doc.rust-lang.org/nomicon/ffi.html),
[Oracle JNI, références et transitions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

La même session adopte `follow` avec un grant dont la durée de vie
suit le résultat de publication natif. Le rapport expose les faits
de préparation de la politique et les coûts de conversion. Une
demande de reciblage passe par la politique, la validation physique
et le rappel du modèle. Le reçu appliqué remplace le suffixe avec
la même échéance et la même autorité. Un reçu inconnu maintient la
commande en attente. Accorder un nouveau grant à chaque commande
permettrait de dépasser le plafond d'admission et de rejouer une
commande à effet incertain. Le suivi C prend ici un registre
linéaire intégré. Les programmes, l'orientation et l'évitement
demandent leurs propres contrats de projection.
[ROS 2 Control, représentation des trajectoires](https://control.ros.org/rolling/doc/ros2_controllers/joint_trajectory_controller/doc/trajectory.html),
[SQLite, contrôle de publication](https://www.sqlite.org/lang_transaction.html),
[C++, durée de vie](https://eel.is/c++draft/basic.life).

<a id="legacy-host-model-retirement-design"></a>
#### Retrait des prêts historiques du modèle hôte

Le propriétaire JNI conserve les références de callbacks à travers
les captures et leurs consommateurs. Le paquet C donne son état
hôte au propriétaire partagé et exécute le destructeur au dernier
détenteur. Les prêts de callbacks historiques n'avaient plus de
consommateur en dehors de leurs bancs. Les tests de fermeture,
réentrance, copie et préparation passent par les propriétaires
effectivement utilisés. Les bancs historiques continuent à exercer
la trace échantillonnée, l'engagement et l'assemblage des transferts
de gravité. Ce dernier emprunte une table de gravité seule.
Maintenir deux transports de callbacks aurait doublé la validation
des transitions de thread et la maintenance des records.
[Oracle JNI, références globales](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#global-and-local-references),
[C++, destruction du dernier détenteur](https://eel.is/c++draft/util.smartptr.shared.dest),
[SQLite, destruction de l'état hôte](https://sqlite.org/c3ref/create_function.html),
[bindgen, lecture des en-têtes C](https://rust-lang.github.io/rust-bindgen/).

### Diagnostic concret

Le transport historique C/FFM contient 92 fichiers. Le répertoire JNI qualifié contient
124 fichiers C++/headers et 51 fichiers Java internal/jni après retrait du début
manuel non qualifié (respectivement 126/52 lors de l'inventaire initial). Ces nombres décrivent une organisation, pas une métrique de qualité ou
de performance. Le problème de maintenance est la ressaisie des opérations,
records, signatures JNI, accès aux champs, callbacks et publications dans plusieurs
sources. Ajouter Rust en recopiant cette adaptation multiplierait cette charge.
Le transport C/FFM existant n'est pas promu contrat universel ; sa suppression
après migration des derniers consumers reste un critère de P46.

RFUI a été relu au commit b99ec963f : bindings/README.md, gradle/java-native.gradle,
portable-jni.py/jni_boundary.py, RfuiFont.java et jni_references.h. Son entrée
gdx-jnigen est Java avec fragments C++ ; le glue est généré, puis les contrôles
sont appliqués par des passes possédées. Ses frontières produit/binding/application,
le packaging, les vérifications et le retrait des sorties orphelines sont utiles.
Son mécanisme ne produit pas les façades Java depuis les headers C++ et ne
constitue pas à lui seul un backend Rust. L'autorité C++ de RGN doit être conservée.

La vérification locale du 15 novembre au commit
`3a917c3f031a67d7fb4068907647d7ef32c82648` retrouve cette frontière dans
bindings/README.md, gradle/java-native.gradle, NativeArithmeticBinding.java et
support/jni_arithmetic.cpp. Le générateur reçoit les déclarations Java et leurs
fragments ; le convertisseur maintient encore ses signatures de constructeurs
Java. Cette lecture précise la charge de maintenance restante. Le pipeline
C++ retenu pour RGN réutilise son frontend [Clang](https://clang.llvm.org/docs/LibTooling.html),
ses politiques [SWIG](https://www.swig.org/Doc4.3/Java.html) et les contraintes
de référence et d'exception [JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

<a id="legacy-sampled-model-retirement-design"></a>
### Retrait du propriétaire C historique du modèle échantillonné

T172/P46, U25. Le modèle échantillonné public Java appelle
`makeSampledMovement` par son pair JNI. Le rapport copié conserve
la révision, le détail du refus et les mesures de travail et d'octets.
La fermeture du pair est confinée à son thread. Le plan préparé retient
sa propre référence C++ au modèle immuable. Il peut l'exécuter après la
fermeture du pair d'origine et de la capture du catalogue.

L'API Java reçoit une liste de pas. Le banc couvre une liste vide et un
balayage qui exclut son extrémité. Le contrat C de séquence conserve sa
validation des indices de tranche et ses descripteurs de trace. Préserver
la fabrique C autonome reviendrait à entretenir un owner de test séparé
pour la même création. Une migration simultanée des séquences retirerait
les montages Ground, dimension et engagement encore utilisés. Le retrait
vise donc la fabrique autonome, son inspection et sa fermeture. FFM perd
le rapport correspondant lors de la régénération. Linux reste à qualifier.
[ISO C++, propriété partagée](https://eel.is/c++draft/util.smartptr.shared),
[Oracle JNI, modèle de thread](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[OpenJDK jextract, guide](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

<a id="legacy-declared-engagement-retirement-design"></a>
### Retrait des séquences déclarées et de l'engagement du transport C historique

T172/P46, U04/U19/U25. Les séquences déclarées et échantillonnées passent
par la préparation publique JNI. Le noyau compose les phases et le
validateur hôte contrôle le balayage complet dans le repère du monde.
Le plan retient les données validées. L'exécution avance sur les reçus
et chaque engagement garde une référence au modèle avec ses bornes
relatives au reçu appliqué. La capture JNI est bornée par l'empreinte
native et n'alloue aucun slot C/FFM. Son rapport conserve le zéro
documenté pour cette projection.

Les consommateurs des six exports se limitaient aux bancs Ground,
dimension, engagement et aux projections de test. Garder le montage C
aurait conservé un deuxième chemin d'admission des séquences. Le déplacer
vers le paquet C aurait ajouté une ABI à qualifier pour les mêmes preuves
JNI. La migration renforce les scénarios publics existants, garde les
autres usages des bancs C et retire la branche déclarée de l'ancien plan.
Les cas des deux repères restent des scènes contrôlées. Linux demande
une qualification séparée.
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html),
[ROS REP 103, repères et conventions](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[ISO C++, propriété partagée](https://eel.is/c++draft/util.smartptr.shared),
[Oracle JNI, conception](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

<a id="legacy-following-admission-retirement-design"></a>
### Retrait du guide et de l'admission de suivi du transport C historique

T172/P46, U25. Le guide JNI est lu sur le vrai plan ou la vraie session.
Les indices désignent les phases de sa révision et de son épisode. La
vérification de ces identités précède le débit de conversion et tout
calcul de steering. Le plan garde son crédit d'exécution d'origine.
La session adopte le crédit d'admission seulement après engagement natif.
Le registre Java reste retenu par la politique admise et ses callbacks
gardent leurs scopes natifs.

Les lecteurs, les admissions et les ouvertures avec options qui les
alimentaient n'avaient plus de consommateur hors de leurs bancs. Un
déplacement vers le paquet C aurait ajouté une surface de registre
pour dupliquer ces scénarios. Le paquet C possède déjà son suivi
linéaire avec reciblage. Les profils du C de test gardent leur
codec d'options car les tests de configuration le consomment. Le
registre de steering de ce C n'est plus partagé par une politique
de suivi. Les évaluations et constructions de recettes y empruntent
le registre pendant l'appel. Son état fixe devient un membre du handle
et le rapport compte cette taille, hors allocations de la table.
La conversion du mode temporel passe par le type C attendu par le
record, y compris avec le contrôle de rétrécissement Clang.
[Oracle JNI, threads et références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[ISO C++, propriété partagée](https://eel.is/c++draft/util.smartptr.shared),
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

<a id="legacy-steering-registry-retirement-design"></a>
### Retrait du registre et des recettes de steering du C historique

T172/P46, U25. Le registre JNI valide le rôle, transmet un crédit borné
et expose les diagnostics du noyau. Le callback ne peut utiliser son
contexte et sa mémoire temporaire que sur leur thread et pendant son
appel. Les recettes décrivent des axes et les observations restent
des entrées de leur composition. Une clé contradictoire échoue avant
validation ou calcul hôte. Le profil Java continue de capturer sa
recette auprès du propriétaire JNI.

Les terminaux C et FFM étaient utilisés par leurs bancs autonomes.
Le dernier champ de recette C dans `RgnNavigationSections` n'avait
aucun appelant qui le remplissait. Publier ces terminaux dans le
paquet C aurait ajouté une ABI pour des preuves déjà exercées en JNI.
Le retrait emporte donc ce champ et le bit de permission associé.
Les paramètres fixes réellement consommés par les profils C sont
lus directement par le même codec des sections et du suivi. Le
catalogue de clés est encore utilisé par les sections et les
réparateurs historiques.

Les dispositions utilisées pour mesurer les charges publiques JNI
sont conservées à l'identique. Les enregistrements propres à ce calcul
sont rangés derrière `steering_layout_records.h`. Leur laisser une
place dans le header lu par jextract exposait encore l'union des
commandes de steering. L'enlever du catalogue de génération seul
laissait cette union dépendre de structures exclues. La séparation
des headers rend la frontière explicite tout en gardant les valeurs
communes aux deux chemins. Linux reste à qualifier.
[Oracle JNI, conception](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[ISO C++, durée de vie](https://eel.is/c++draft/basic.life),
[OpenJDK jextract, guide](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

<a id="legacy-geometry-values-retirement-design"></a>
### Retrait des opérations géométriques autonomes du C historique

T172/P46, U25. Les valeurs publiques Java appellent le noyau par JNI.
Les vecteurs gardent les résultats IEEE et exposent séparément
l'égalité des coordonnées. Les bornes et repères renvoient leurs états
typés. Les rotations cardinales conservent les permutations signées et
les quaternions utilisent leur rotation native. Le repère planaire
est extrait de la vue et de la verticale configurée.

Les sept fonctions historiques et les records de leurs résultats
n'avaient plus que des consommateurs de test. Les garder en parallèle
imposait une seconde admission de pointeurs, d'opcodes et de champs
réservés pour les mêmes calculs. Les contrats publics qualifient les
valeurs représentables, les refus et les consommateurs des résultats.
Les erreurs propres aux pointeurs et discriminateurs du C retiré
cessent d'être des cas de transport. `RgnPlacementRotation` et son
décodeur restent requis par les placements mixtes et leur layout
reste vérifié. Les vecteurs et bornes partagés restent nécessaires aux
autres contrats C. Linux reste à qualifier.
[IEEE 754, arithmétique flottante](https://standards.ieee.org/ieee/754/6210/),
[ROS REP 103, conventions de repère](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[Oracle JNI, types et appels](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[OpenJDK jextract, guide](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

<a id="legacy-c-ffm-retirement-design"></a>
### Produits de liaison et témoins de parité après la migration Java

T172/P46, U25. La cible Java assemble JNI et utilise les déclarations
`javac -h` pour vérifier le binaire. Les contrats Java comparent leurs
trajets aux trois exécutables C++ du noyau. Le paquet C installé expose
ses propres déclarations et son propre cycle de vie, exercés par Rust.
Les modules conservent ainsi des tests pour leurs utilisateurs respectifs.
Le contrôle de chargement JNI utilise deux bibliothèques minimales, l'une
avec une ancienne révision JNI et l'autre avec seulement `JNI_OnLoad`.
[Spécification JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[contrats FFI Rust](https://doc.rust-lang.org/nomicon/ffi.html),
[paquet C/C++ de Wasmtime](https://docs.wasmtime.dev/c-api/).

Conserver jextract dans le module Java aurait gardé les dispositions et
fonctions d'un protocole de test devenu sans consommateur. Un futur binding
FFM pourrait générer des appels depuis le paquet C et qualifier les rappels,
les emprunts et les coûts correspondants. La preuve Windows porte sur les
cas de cette migration, tandis que la matrice et Linux restent à qualifier.
[Guide jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md),
[validation du retrait](build.md#legacy-c-ffm-retired).

<a id="legacy-context-opening-retirement-design"></a>
### Propriété de l'ouverture et de l'arrêt après le retrait du banc C

T172/P46, U25. Le contexte JNI configure une demande d'agent et ouvre
les propriétaires C++ de plan ou de session. Après publication, ce
propriétaire garde les captures nécessaires et porte l'autorité. Il refuse
la fermeture si l'effet de l'interruption reste inconnu. La demande peut
fermer séparément, y compris avant le reçu appliqué. Une preuve scellée
copie des faits de taille fixe. Le raccord d'une nouvelle demande débite
son propre crédit de conversion et de recherche du modèle avant de publier
la reprise.
[C++ et propriété partagée](https://eel.is/c++draft/util.smartptr.shared),
[JNI, références et confinement](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust, contrats FFI et durées de vie](https://doc.rust-lang.org/nomicon/ffi.html).

Garder les anciens propriétaires C de contexte aurait imposé de conserver
leur capture empruntée et leur règle de fermeture dépendante pour un banc
privé. Les terminaux C directs restants possèdent leur monde dans le plan
de test. Les layouts des contextes et preuves retirés quittent la projection
FFM du banc. Le paquet C installé conserve sa reprise et sa réparation, qui
ont leur preuve indépendante en Rust. La couverture complète des terminaux
directs garde son lot de qualification.
[Projection de C avec jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md),
[validation](build.md#legacy-context-opening-retirement).

<a id="legacy-context-registry-retirement-design"></a>
### Capture des registres personnalisés sur le produit JNI

T172/P46, U25. Les contextes JNI retiennent les propriétaires des deux
registres, comme le prévoit le contrat C++ de capture. Les requêtes,
plans et sessions gardent les emprunts nécessaires après la fermeture de
leurs parents. Un registre d'un autre thread ou d'une autre implémentation
est refusé avant le travail de capture. Les états opaques restent sous le
quota et la durée de vie du propriétaire qui les a créés. L'ancien
registre du banc exigeait une seconde implémentation de ces rappels et de
leur délégation. Les trois ouvertures C de test construisent désormais des
contextes intégrés, dont les trajets et l'admission restent exercés.
[Contrat C++ de propriété partagée](https://eel.is/c++draft/util.smartptr.shared),
[JNI, référence et confinement des callbacks](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust, contrats FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Un appel à un autre produit C doit passer par ses déclarations et ses
propriétaires. La projection C installée qualifie les recherches à
sources hôtes et les sessions via Rust. Les stratégies personnalisées
capturées dans le contexte ont leur preuve sur JNI. Le témoin Java
d'implémentation étrangère exerce le refus de l'API publique. La comparaison
avec un registre C réel a été retirée avec ce type de registre de test.
[Paquet et résultats C](build.md#installed-search-binding),
[validation JNI](build.md#legacy-context-registry-retirement).

<a id="legacy-static-query-retirement-design"></a>
### Propriétaires de la recherche statique après le retrait du banc autonome

T172/P46, U25. Le registre JNI compose des stratégies hôtes avec les
solveurs du noyau, y compris dans les contextes physiques. Le paquet C
installé expose la recherche avec source hôte et copie bornée. Le C de test
garde le registre et les rappels que ses contextes consomment. Son ancien
propriétaire de requête autonome et le protocole de source associé sont
retirés. Les emprunts de callback et la conversion de rapport encore
utilisés vivent dans le support de recherche du même banc.
[Spécification JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust, contrats FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[contrat C de Wasmtime](https://docs.wasmtime.dev/c-api/).

Maintenir la façade FFM autonome aurait gardé un deuxième adaptateur Java
de sources, de durée de vie des factories et de copie. Le petit témoin
d'interopérabilité ouvre et ferme directement un registre du banc C.
Il vérifie que JNI refuse ce propriétaire avant d'appeler l'hôte. Les
contrats de délégation et de contexte Java rejoignent le source set JNI.
L'ABI C installée est exercée depuis ses headers par Rust. La délégation
des stratégies hôtes en contexte reste qualifiée par JNI.
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/introduction.html),
[validation](build.md#legacy-static-query-retirement).

<a id="legacy-incremental-query-retirement-design"></a>
### Propriétaires des requêtes incrémentales après le retrait du banc autonome

T172/P46, U25. JNI porte les requêtes autonomes et les stratégies hôtes de
Java. Le paquet C expose les lots et les sessions du produit C++, exercés par
le consommateur Rust. Tous utilisent la révision et l'épisode du noyau pour
admettre un changement ou une publication. Un refus avant effet conserve le
graphe, le chemin et le crédit de la requête concernée. Le lot immuable reste
réutilisable par une autre requête. Une copie de chemin refuse une révision
périmée. Les factories et délégations du banc C restent liées à ses contextes
Ground, Volume et mixtes. Leur sérialisation de rapport appartient désormais
au registre, seul appelant restant.
[LPA*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf),
[spécification JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust, contrats FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[contrat C de Wasmtime](https://docs.wasmtime.dev/c-api/).

Maintenir le même parcours autonome dans une DLL C de test imposait un
protocole de graphe, une gestion de lots et un cycle de vie de plus. Le
réutiliser pour Rust ferait dépendre ce langage du paquet de test Java.
jextract peut générer des appels Java au paquet C. Une telle bascule
demanderait une qualification explicite des callbacks et de leur durée de
vie. Les tests Rust actuels prouvent la consommation du paquet installé
pour les familles exposées. Les factories incrémentales hôtes du paquet
Java ont une qualification propre.
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/introduction.html),
[validation](build.md#legacy-incremental-query-retirement).

<a id="rfui-binding-review"></a>
### Ce que reprendre de RFUI

Relecture du checkout local RFUI, branche `main` au
`8223d7d8e8303c88e20c45818a6cbee5d2d09cc4`. Le noyau C++, le binding JNI et
les aides applicatives ont des propriétaires distincts. La cible du binding
lie `RFUI::Kernel` et possède ses conversions et son paquet. Gradle découvre
les déclarations `native`, reconstruit l'arbre JNI généré et contrôle la
portabilité des sorties. Le vérificateur compare `javac -h` au binaire PE.
Le seul binding livré dans cet arbre est Java.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/8223d7d8e8303c88e20c45818a6cbee5d2d09cc4/bindings/README.md),
[génération RFUI](https://github.com/Melon-Trick/RFUI/blob/8223d7d8e8303c88e20c45818a6cbee5d2d09cc4/gradle/java-native.gradle),
[contrôle des exports RFUI](https://github.com/Melon-Trick/RFUI/blob/8223d7d8e8303c88e20c45818a6cbee5d2d09cc4/scripts/native/verify-abi.py).

La relecture de `main` à `787bff51952a2efbf0c26d6d1edae4a189839af2`
confirme le découpage. `bindings/java/CMakeLists.txt` assemble la
bibliothèque JNI, ses conversions et les cibles natives. Les aides
d'application Java vivent dans `java/`. Le document d'organisation
prévoit une cible de transport propre pour chaque futur langage. La
projection C commune de RGN répond à un besoin supplémentaire déjà exercé
par un consommateur hors JVM.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/787bff51952a2efbf0c26d6d1edae4a189839af2/bindings/README.md),
[cible CMake RFUI](https://github.com/Melon-Trick/RFUI/blob/787bff51952a2efbf0c26d6d1edae4a189839af2/bindings/java/CMakeLists.txt).

Pour RGN, une évolution part du header C++ et de la politique d'export de
l'opération. Clang fournit les types et signatures. La politique précise la
portée d'un emprunt ou le règlement d'effets avant fermeture. Le backend JNI
produit le raccord Java. Pour les langages qui appellent du C, les opérations
qualifiées rejoignent une seule projection C dérivée et réutilisable. Rust peut
en tirer ses déclarations avec `bindgen` et garder une façade idiomatique pour
`Result`, les emprunts et la fermeture. Les références JVM et le packaging
restent dans le binding Java. Le DSL, la validation et les décisions de
navigation restent dans `rgn-kernel`.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[Wasmtime, API multilangue via C](https://docs.wasmtime.dev/lang.html).

Le [premier émetteur C partagé](build.md#shared-c-binding-values) sert les bancs
de changements, de callbacks de recherche et de rejeu. Les ponts restent
privés. Le premier consommateur d'une cible distribuable devra exercer un
parcours qui vérifie valeurs, rappel hôte, durée de vie, refus avant effet
et symboles du binaire. Les codes publics et les layouts devront alors suivre
une politique de compatibilité explicite. Copier `transport/` prolongerait
le banc historique. Un passage de Java à FFM demanderait une qualification
des rappels et de leurs ressources.
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/),
[OpenJDK jextract](https://github.com/openjdk/jextract).

Le checkout RFUI `125543f00b8727d88724ecc1a6ccf13f677fc1b2` compare aussi
les fonctions déclarées par `javac -h` aux exports PE. RGN applique le même
critère à PE et ELF. Chaque backend vérifie ses propres déclarations contre
son binaire. Cette vérification détecte un raccord absent et un export
résiduel sans maintenir un deuxième inventaire des noms.
[Contrôle RFUI](https://github.com/Melon-Trick/RFUI/blob/125543f00b8727d88724ecc1a6ccf13f677fc1b2/scripts/native/verify-abi.py),
[contrôle RGN et résultats](build.md#jni-export-inventory).

Le banc `rgn_java_c_contract` utilise encore `transport/` pour ses contextes
construits. [C39](build.md#resident-geometry-c-abi-retirement) concentre la
capture des géométries résidentes sur le paquet JNI et le noyau. Le paquet
Java lie le noyau via sa [cible JNI distincte](build.md#binding-separate-native-products).

Pour une évolution d'une opération déjà exposée, modifier sa déclaration C++
et régénérer les lectures des champs, signatures et déclarations des projections
concernées. Une évolution de propriété ajoute la politique d'export et un test
à cette frontière. Pour ajouter un langage consommant une opération déjà
présente dans `rgn-c-bindings`, générer ses déclarations depuis les headers
installés et écrire sa façade idiomatique. Le travail par langage porte sur
les conversions et les garanties de son runtime, dont la gestion des callbacks,
les erreurs, les emprunts et la fermeture. Les opérations supplémentaires
doivent d'abord être qualifiées dans le paquet C.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI, conception](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/),
[Wasmtime, API C partagée](https://docs.wasmtime.dev/lang.html).

RFUI expose une adresse modifiable dans `RfuiStruct`. Les contrôles de nullité,
largeur et alignement de `BorrowedObject` ne vérifient pas la durée de vie de
l'objet. RGN encode ses prêts avec l'identité, l'expiration et le thread, puis
le propriétaire C++ contrôle la fermeture quand un effet reste à régler.
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[ISO C++, durée de vie](https://eel.is/c++draft/basic.life),
[SWIG Java, proxies et propriété](https://www.swig.org/Doc4.5/Java.html).

<a id="binding-backend-contract"></a>
### Frontière recommandée et critères d'adoption

Relecture locale de RFUI le 16 novembre, au commit
`2fb4a3b82827d8c7a70b831293244be60c3a03a6`. `bindings/README.md` sépare le
produit C++, le binding qui le consomme et les aides applicatives.
`gradle/java-native.gradle` découvre les méthodes `native` dans les sources
Java, vérifie le nombre d'unités générées, puis applique les contrôles de
frontière dans `preparePortableNative`. `NativeArithmeticBinding.info`
illustre le travail manuel restant. Le développeur maintient la déclaration
Java et le fragment qui appelle `Jni::Arithmetic::Info`. La séparation des
produits et la vérification des sorties s'appliquent à RGN. Le DSL fluent et
les signatures partent des builders C++. JNI possède les références JVM, les
exceptions et le packaging Java. [gdx-jnigen](https://github.com/libgdx/gdx-jnigen),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

Le répertoire `bindings/` de cette révision contient uniquement Java et son
README. RFUI a donc validé une séparation de responsabilités observable dans
son dépôt. Sa génération vise JNI. Pour RGN, une règle de maintenance en découle :
un ajout de champ doit partir du contrat C++ et régénérer les projections
concernées. Les adaptateurs de langage possèdent la représentation et les
conversions propres à leur environnement. Le [banc de changements](build.md#search-change-java-rust-probe)
éprouve maintenant un consommateur Rust du lot natif sur une projection privée.

`SearchChangeSet` donne un contrôle concret. Clang 22.1.8, via les lecteurs
existants, a extrait cinq déclarations de valeurs et douze méthodes publiques
du seul `rgn/planning/search_graph.h`, sans en-têtes JNI. Cela inclut le batch
immuable, son builder fluent et les méthodes virtuelles du graphe et du sink.
Le lecteur doit encore recevoir le rôle opaque de `SearchChangeSet` et son
orthographe locale dans le retour optionnel. `ChangesPeer` reste une projection
Java avec `jlongArray`. Pour éprouver un deuxième langage, partir du contrat
natif et vérifier sur ce parcours le partage, la fenêtre bornée, le callback
synchrone et la fermeture. Chaque émetteur doit consommer les mêmes symboles et
politiques de durée de vie et générer ses propres signatures. Un test de dérive
sur le header doit mettre à jour les deux sorties ou refuser une forme inconnue.
La lecture Clang ne qualifie aucun appel Rust ni sa convention binaire.

[RFUI, organisation du binding](https://github.com/Melon-Trick/RFUI/blob/462b100864b819a96b27bc0bf65a74d359020124/bindings/README.md),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[SWIG Java](https://www.swig.org/Doc4.3/Java.html),
[CXX](https://cxx.rs/) et [Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Conserver une seule définition typée des opérations dans les headers publics C++.
Un catalogue d'export sélectionne des symboles et ajoute leurs politiques ; il
ne redéfinit ni signatures ni champs. Les backends génèrent DTO, déclarations,
appels, conversions répétitives et façades techniques par langage. Le DSL reste
composé par C++, y compris le retour du builder lui-même dans un chaînage ; Java
ou Rust n'implémentent pas sa résolution. Une surface d'interop n'est ajoutée que
pour représenter une forme native non traduisible, sans reproduire l'algorithme ou
l'automate d'autorité. Le kernel et son support restent indépendants des langages.

Les politiques à déclarer une fois couvrent six formes : valeur copiée, owner
unique, partage immuable, vue empruntée à scope, callback synchrone et retour
fluent self. Elles précisent nullabilité, identité/largeur des scalaires, durée de
vie, confinement, réentrance, erreurs, quotas et close vérifié. Le générateur ne
peut pas déduire l'interdiction de libérer un effet physique inconnu à partir
d'un simple pointeur. Ces règles restent dans des contrats C++/mécanismes communs,
avec les détails JVM seulement dans le backend JNI. Les cas non représentables
font échouer la génération avec un diagnostic ; aucun paramètre ignoré, API
silencieusement absente, champ JSON ou opération générique non typée à la place.

Générer avec un outil éprouvé est préférable à écrire un parseur C++ ou un runtime
générique maison. SWIG est le premier candidat à qualifier pour Java/JNI : il
part de C/C++ et propose proxies, typemaps et directors. Les politiques par défaut
de destruction/GC ne suffisent pas pour nos autorités et emprunts ; les politiques
communes doivent démontrer conservation des contrôles existants. Aucune adoption
fondée sur un simple exemple de scalaires ou un comptage de symboles compilés.

Pour P46, Java utilise JNI et les pairs natifs déjà qualifiés. Le `transport/`
actuel est le consommateur C25/FFM du binding Java. Ses exports et projections
disparaissent avec leurs consommateurs. Si une vérification de navigation y
est encore possédée, elle rejoint d'abord sa famille C++ et sert les deux
chemins pendant leur coexistence. Le code de conversion JVM reste dans JNI.

Pour le premier consommateur Rust, éprouver une petite frontière C générée
depuis les déclarations et les mêmes politiques d'export. Les handles opaques
désignent les vrais owners C++. Les fonctions traversent la frontière avec des
entiers de largeur définie, des fenêtres bornées et des statuts explicites.
`bindgen` produit les déclarations Rust depuis le header C généré. La façade
Rust expose `Result` et exprime les emprunts et le confinement dans ses types.
Clang lit les signatures et types C++. Les politiques de partage, fermeture et
callback sont explicites. Les bibliothèques restent construites par cible.
La stabilité binaire des exports reste à définir avant distribution.

CXX reste une alternative pour un binding Rust seul, à comparer sur ce même
cas. Il demanderait un contrat de liaison spécifique à Rust, là où la
frontière C générée pourrait être consommée par plusieurs langages. Une ABI C
écrite à la main redeviendrait le deuxième schéma à maintenir observé dans C25.
Le code généré exige encore de vérifier la sûreté des pointeurs, la fermeture
des owners et le coût des appels. Les mécanismes et leurs limites sont décrits
par [Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
la [spécification JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
le [guide bindgen](https://rust-lang.github.io/rust-bindgen/introduction.html),
[CXX](https://cxx.rs/) et le [guide Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Le pilote porte sur `SearchChangeSet`. Construire, partager, lire une fenêtre
bornée, fermer le propriétaire d'origine et lire encore la copie partagée.
Projeter la même sélection native dans les deux sorties et faire échouer leur
génération si une signature ou une politique inconnue arrive. Le pilote doit
conserver les IDs, révisions, limites et statuts observables. L'extension aux
callbacks et autorités d'exécution attend les cas exigeants ci-dessous.
Engager le pilote avec son premier consommateur après le raccord public Java.

<a id="binding-maintenance-pilot"></a>
#### Vérification du coût d'ajout d'un langage

Au commit RFUI `3a50d022144bb7ba4d34e83d125e2661a954c2ca`, le binding a sa
propre cible CMake liée à `RFUI::Kernel`, son packaging et ses conversions.
Les aides applicatives vivent à part. Gradle efface l'arbre dérivé avant de
générer les unités JNI, puis `preparePortableNative` applique les règles de
frontière. Dans `NativeArithmeticBinding.info(String)`, la déclaration Java
et le fragment qui appelle `Jni::Arithmetic::Info` restent manuscrits.
RFUI montre comment isoler et publier un binding dédié à Java. Générer à partir
de cette entrée obligerait RGN à redécrire le contrat pour Rust.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/3a50d022144bb7ba4d34e83d125e2661a954c2ca/bindings/README.md),
[génération RFUI](https://github.com/Melon-Trick/RFUI/blob/3a50d022144bb7ba4d34e83d125e2661a954c2ca/gradle/java-native.gradle),
[appel natif RFUI](https://github.com/Melon-Trick/RFUI/blob/3a50d022144bb7ba4d34e83d125e2661a954c2ca/bindings/java/src/main/java/dev/vriege/rfui/binding/arithmetic/NativeArithmeticBinding.java).

Dans RGN, les déclarations C++ possèdent les types et les opérations. La sélection
d'exports ajoute les politiques que Clang ne peut pas déduire, comme la durée de
vie d'une vue empruntée. Le générateur réutilise ce modèle pour les valeurs, les
signatures et les conversions répétitives. Java conserve la gestion des références
JVM et des exceptions dans JNI. Le banc Rust compile un pont C lié au seul noyau.
`bindgen` produit les déclarations bas niveau et la façade Rust encadre les
emprunts et la libération. Publier l'ancienne ABI de `transport/` comme produit
commun figerait les décisions historiques de conversion Java. Basculer Java sur
FFM demanderait de requalifier ses propriétaires et ses callbacks.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/).

Le [pilote SearchChangeSet](build.md#search-change-java-rust-probe) couvre un
snapshot immuable partagé et une lecture bornée. Le noyau vérifie la fenêtre,
les octets et les crédits. Les backends possèdent la copie vers leurs tampons
et leur gestion des handles. L'ajout puis le retrait d'un compteur pris en
charge ne touche que la déclaration C++ dans la copie du banc. Les sorties
Java, C et Rust suivent. Ce résultat mesure la ressaisie d'un champ. Dans le
pilote, les fonctions C de création, partage, lecture et libération restent
déclarées manuellement.

Le prochain lot vérifie une opération avec rappel. Le vrai Java et un banc
Rust construisent une `SearchQuery` avec une `SearchFactory` hôte. La sélection des
opérations natives est aujourd'hui dans `tools/bindings/search.py`. La rendre
lisible par les deux backends à partir de `search_registry.h` et `search.h`,
puis dériver les signatures requises par le banc C. Réutiliser le registre,
la requête et les quotas du noyau. Les validations couvrent cinq catégories.

1. Création par la factory et résultat de recherche identique sur la même fixture.
2. Rappel synchrone et refus d'une vue stockée au-delà du rappel.
3. Plafond exact et refus avant effet quand il manque une unité de travail.
4. Erreur hôte et libération unique de l'état sur succès et échec.
5. Dérive d'une signature prise en charge depuis une seule modification C++,
   retrait des sorties dérivées et construction Rust sans outils Java.

Compter les changements manuscrits au contrat partagé, puis ceux de chaque
backend. La famille passe lorsque l'ajout d'une signature représentable évite
sa ressaisie, et que les tests préservent l'ownership et les refus. La fermeture
conditionnelle d'une autorité de mouvement demande son propre lot.

Le [banc de factory statique](build.md#search-factory-java-rust-probe) extrait
la sélection des opérations dans `search_contract.py`. Les deux projections
vérifient que la factory rend un owner unique de `SearchQuery` et que les quatre
opérations gardent leurs rôles. Dans le banc, l'hôte Rust choisit le solveur
intégré pendant un appel synchrone. Le registre C++ construit la requête sur
le crédit d'origine. La vue de crédits expire au retour et la destruction de
la requête précède la libération de l'état hôte. Ce premier choix traverse la
frontière réelle avec un contrat plus étroit que l'état Java qui implémente
la requête.

Le [pilote d'état Rust](build.md#search-rust-query-state-probe) étend cette
frontière aux rappels de `SearchQuery`. Une unique zone bornée prépare le
chemin natif. Le rappel hôte peut l'observer, puis l'acquitter ou le
refuser. Le même solveur calcule le résultat et comptabilise la traversée.
Les fonctions C du banc et les signatures des rappels partent des rôles
sélectionnés depuis C++. Les méthodes de manipulation de la vue et les
règles de copie appartiennent au pont. Cette preuve porte sur un état Rust
qui orchestre le solveur natif. Une autre implémentation de l'algorithme
et le packaging d'un SDK Rust restent à qualifier.

<a id="binding-maintenance-rule"></a>
#### Règle de maintenance des bindings

<a id="binding-language-adoption"></a>
##### Ajouter une capacité ou un langage

RFUI fournit un bon découpage éprouvé dans son checkout : le module C++
possède le produit, `bindings/java` possède JNI et son paquet, `java/`
possède les aides applicatives. Sa génération part des méthodes `native`
Java et de fragments C++. RGN reprend le découpage et sélectionne les
opérations depuis le contrat C++ pour que la projection puisse servir hors
JVM. Le checkout RFUI étudié contient un binding Java.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/2cda2411b8414da7a685c5b58d0961eccd428af9/bindings/README.md),
[build RFUI](https://github.com/Melon-Trick/RFUI/blob/2cda2411b8414da7a685c5b58d0961eccd428af9/gradle/java-native.gradle).

1. Définir l'opération et ses effets dans `rgn-kernel`, sous l'autorité C++
   déjà propriétaire de l'état. Sélectionner ensuite la méthode et sa politique
   de projection. Passer par un adaptateur explicite pour une nouvelle forme
   de rappel, de transfert, de crédit ou de fermeture.
2. Générer les représentations et raccords mécaniques dans `tools/bindings`.
   Le paquet `rgn-c-bindings` possède la frontière C installée et ses handles
   opaques. `rgn-java-bindings` possède les conversions JVM et la façade Java.
   La même déclaration C++ peut alimenter les deux chemins ; seules certaines
   familles sont générées aujourd'hui.
3. Ajouter un consommateur C/Rust depuis le paquet installé. `bindgen` produit
   les déclarations brutes Rust. La façade Rust écrite à la main doit garantir
   l'emprunt, la fermeture et les erreurs. Tout autre langage disposant d'une
   FFI C peut suivre le même chemin en réutilisant les mêmes headers.
4. Qualifier la capacité sur les paquets qui l'exposent. Vérifier la dérive
   des signatures et la suppression des exports, puis les effets, les refus,
   la durée de vie et le budget avec un scénario représentatif.

Cette voie réutilise le pont C pour ajouter un langage. Exposer directement
l'ABI C++ demanderait un couplage aux conventions du compilateur et aux types
C++. Générer un pont C++/Rust distinct ajouterait un pont par langage.
Faire transiter le Java actuel par FFM et le paquet C unifierait la frontière
binaire et demanderait de requalifier ses callbacks, ses propriétaires et
ses usages JNI. La réutilisation de l'ABI C dépend de la couverture des
opérations effectivement exposées et de leur qualification.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[SQLite, objets opaques](https://www.sqlite.org/capi3ref.html),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

<a id="rfui-multilanguage-workflow"></a>
Le checkout RFUI `a1aed13370a8b489a00a9a2ebee4e1da3711dad3` confirme le découpage.
`bindings/java` possède le paquet Java, son pont JNI et sa cible CMake liée à
`RFUI::Kernel`. Les aides applicatives résident sous `java/`. La tâche
`generateNativeSources` utilise gdx-jnigen, à partir des méthodes `native` Java
et de leurs fragments C++. Le checkout contient une seule cible de langage.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/a1aed13370a8b489a00a9a2ebee4e1da3711dad3/bindings/README.md),
[génération RFUI](https://github.com/Melon-Trick/RFUI/blob/a1aed13370a8b489a00a9a2ebee4e1da3711dad3/gradle/java-native.gradle),
[cible native RFUI](https://github.com/Melon-Trick/RFUI/blob/a1aed13370a8b489a00a9a2ebee4e1da3711dad3/bindings/java/CMakeLists.txt).

Dans RGN, le chemin d'une capacité va du contrat C++ et de sa politique de
projection à deux produits. `rgn-java-bindings` génère la frontière JNI et
garde les références, appels hôtes et exceptions JVM. `rgn-c-bindings`
génère les headers C installés et expose les mêmes opérations natives sous
handles opaques. Rust génère ses déclarations brutes depuis ce paquet et
écrit sa façade sûre pour exprimer les prêts, erreurs et fermetures. Un autre
langage apte à appeler C réutilise ce même paquet. Les profils, budgets,
refus et effets de navigation restent sous l'autorité C++.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[bindgen](https://rust-lang.github.io/rust-bindgen/introduction.html),
[Wasmtime, API C et autres langages](https://docs.wasmtime.dev/lang.html).

Pour une forme déjà couverte, sélectionner l'opération C++ avec sa politique
existante. Générer les signatures, représentations et conversions mécaniques
à partir de la déclaration. Étendre le lecteur ou la politique partagée
lorsqu'une forme se répète. Les adaptations propres au langage restent à la
frontière. Une déclaration C++ modifiée doit régénérer les sorties concernées.
Un retrait doit aussi retirer l'export. Pour une clôture ou un rappel, vérifier
les durées de vie et les refus avec un consommateur du paquet installé.
Les [changements](build.md#installed-change-binding),
[recherches](build.md#installed-search-binding) et
[exécutions](build.md#installed-execution-binding) fournissent déjà ces points
d'appui. Les terminaux C de session ont encore des signatures manuscrites.
Générer ces familles au fil des capacités exposées permet de retirer les
anciens raccords une fois leurs consommateurs vérifiés. Une génération qui
part de Java lie le contrat à la JVM. Un pont Rust `cxx` distinct exigerait
une déclaration des signatures dans son propre module, tandis que la
projection C installée permet de conserver le même pont pour les autres
langages. Faire transiter Java par C imposerait de migrer ses propriétaires
et de requalifier ses callbacks pour obtenir une frontière binaire unique.
[CXX, comparaison avec bindgen](https://docs.rs/cxx/latest/cxx/#comparison-vs-bindgen-and-cbindgen),
[Rust FFI, callbacks et destruction](https://doc.rust-lang.org/nomicon/ffi.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

La relecture de RFUI au commit `9ddb8ce9e31f7dcd835ced3e7604cf776371bff7`
confirme le chemin de `NativeArithmeticBinding.info`. Gradle découvre la
méthode `native`, gdx-jnigen matérialise son fragment C++, un traitement de
portabilité prépare la sortie et la cible JNI appelle `RFUI::Kernel`.
`verify-abi.py` vérifie ensuite les déclarations `javac -h` contre le binaire.
RFUI documente de futures cibles par langage et son générateur consomme les
déclarations Java. Copier ce point de départ pour Rust obligerait RGN à
prolonger des contrats JVM dans une projection hors JVM.
[Sources du binding RFUI](https://github.com/Melon-Trick/RFUI/tree/9ddb8ce9e31f7dcd835ced3e7604cf776371bff7/bindings),
[build natif RFUI](https://github.com/Melon-Trick/RFUI/blob/9ddb8ce9e31f7dcd835ced3e7604cf776371bff7/docs/native-build.md),
[gdx-jnigen](https://github.com/libgdx/gdx-jnigen).

Pour ajouter un langage utilisant la FFI C, installer `rgn-c-bindings`,
générer ses déclarations depuis les headers installés et écrire la façade
idiomatique qui matérialise ses durées de vie et ses erreurs. Le kernel
possède les opérations et les conserve accessibles au DSL C++. La couche
C partagée possède les handles opaques, les emprunts et les appels hôtes
à exposer. Le binding Java continue d'utiliser sa cible JNI et possède les
références et exceptions JVM. Une forme existante doit propager un changement
de déclaration sans modifier ses projections à la main. Un nouvel échange
de propriétaire ou un nouveau type de rappel exige une politique explicite
et un scénario qui exerce ses refus. Les signatures des terminaux de session
C sont encore sélectionnées manuellement. Les valeurs natives et les
dispositions sont dérivées. L'[ouverture Ground](build.md#installed-ground-session)
exerce cette frontière avec la même session que Volume.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[SQLite, objets opaques](https://sqlite.org/c3ref/intro.html),
[bindgen](https://rust-lang.github.io/rust-bindgen/),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

RGN reprend de RFUI la cible CMake et le packaging propres à chaque binding.
Chaque cible lie le produit C++. Les aides de l'hôte vivent dans leur intégration.
La relecture locale au commit `2cda2411b8414da7a685c5b58d0961eccd428af9`
confirme cette organisation. `bindings/java` contient l'API Java de bas
niveau, les conversions JNI, la cible liée à `RFUI::Kernel` et le packaging.
Les aides applicatives vivent sous `java/`. `generateNativeSources` reconstruit
l'arbre dérivé depuis les méthodes Java et leurs fragments natifs, puis une
étape distincte rend les sources portables. L'arbre `bindings/` contient un
seul binding et documente l'ajout de futures cibles par langage. La revue a
porté sur les sources du checkout, en lecture seule.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/2cda2411b8414da7a685c5b58d0961eccd428af9/bindings/README.md),
[cible CMake RFUI](https://github.com/Melon-Trick/RFUI/blob/2cda2411b8414da7a685c5b58d0961eccd428af9/bindings/java/CMakeLists.txt),
[génération RFUI](https://github.com/Melon-Trick/RFUI/blob/2cda2411b8414da7a685c5b58d0961eccd428af9/gradle/java-native.gradle).

La sélection d'exports décrit les choix que le type ne suffit pas à exprimer,
par exemple la portée d'un emprunt ou le transfert d'un owner. Le backend JNI
génère le raccord Java. Le banc Rust génère ses déclarations depuis une frontière
C limitée aux opérations exposées. Les consommateurs s'appuient sur le même
noyau. Le DSL et la validation restent communs et les façades de langage portent
leur syntaxe, leurs erreurs et leur gestion des ressources.
[gdx-jnigen](https://github.com/libgdx/gdx-jnigen),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[bindgen](https://rust-lang.github.io/rust-bindgen/) et
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Pour un futur langage utilisant la FFI C, ajouter les opérations nécessaires
au pont dérivé et envelopper leurs handles avec les types sûrs du langage.
Le linker applique la liste issue des déclarations C générées. Cette règle
protège aussi les symboles amenés par le noyau statique. Un réglage de
visibilité appliqué aux seuls fichiers du binding laisse ces symboles
dépendre des options de compilation du noyau. Une liste écrite à la main
dupliquerait les noms à maintenir.
[GNU ld](https://sourceware.org/binutils/docs/ld/VERSION.html),
[Microsoft LINK](https://learn.microsoft.com/en-us/cpp/build/reference/exports?view=msvc-170),
[Apple Mach-O](https://developer.apple.com/library/archive/documentation/DeveloperTools/Conceptual/DynamicLibraries/100-Articles/DynamicLibraryDesignGuidelines.html),
[CMake](https://cmake.org/cmake/help/latest/prop_tgt/LINK_OPTIONS.html).

Pour une forme déjà couverte, mesurer le nombre de déclarations et de codecs
modifiés à la main. Le résultat attendu est une modification de la déclaration
C++ avec des sorties qui suivent automatiquement dans les backends concernés.
Lorsqu'une nouvelle forme demande une adaptation, garder l'adaptateur local
au backend et tester la durée de vie, les quotas et les refus qu'il engage.
Le [pilote SearchChangeSet](build.md#change-probe-native-signatures) applique
cette règle à son lecteur, à sa construction et à son inspection.
Les opérations de possession gardent des contrats propres au pont
et les conversions répétées des façades JNI restent à réduire.
Pour une nouvelle opération de forme connue, sélectionner son symbole C++
et réutiliser la politique existante. Les types, signatures et conversions
mécaniques proviennent de la déclaration lue par Clang. Le test vérifie
qu'une modification de signature se propage jusqu'au code généré et au
consommateur, en plus des exports. Chaque façade possède les opérations
spécifiques à son langage, comme les références JVM ou les emprunts Rust.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html).

Un nouveau backend consomme les types et opérations sélectionnés du noyau
et implémente ses conversions et règles de durée de vie. Le `transport/` C35
appartient aux [bancs historiques](build.md#binding-advanced-parity-c35).
Le paquet JNI est déjà lié séparément. Copier ce transport ou prendre les
signatures JNI comme entrée du générateur créerait un contrat parallèle.
L'exécution et la fermeture conditionnelle demandent une qualification propre
avant distribution.

Le checkout RFUI efface l'arbre dérivé avant de régénérer les sources JNI.
La suppression d'une méthode fait donc partie du contrôle de maintenance.
Pour une opération RGN générée, comparer la liste d'exports au contrat issu
de la même déclaration que le consommateur. Vérifier l'ajout, le changement
et le retrait sans ressaisir les signatures. Ce contrôle n'établit pas la
sûreté des wrappers à lui seul. La façade Rust doit encore démontrer le
`Drop` unique, la validité des vues et la restitution des erreurs hôtes sur
le paquet installé.
[RFUI, génération locale](https://github.com/Melon-Trick/RFUI/blob/2cda2411b8414da7a685c5b58d0961eccd428af9/gradle/java-native.gradle),
[LLVM, Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Rust, callbacks et destruction](https://doc.rust-lang.org/nomicon/ffi.html),
[SQLite, ressources opaques](https://sqlite.org/cintro.html).

Pour exposer une opération déjà disponible dans une famille générée,
référencer sa déclaration C++ et réutiliser sa politique de projection. La
façade publique du langage garde ses noms et son ergonomie. Toute règle
de navigation commune, par exemple le règlement d'une commande avant
fermeture, appartient au propriétaire C++ qui la fait respecter sur tous
les appels. Le code JNI porte la conversion JVM et les rappels Java.
Le pont C porte la représentation et les portées de la FFI. Un nouveau
langage qui sait appeler C part des headers installés du même pont.
L'ajout d'un langage conserve donc la même cible C et un seul propriétaire
natif par objet. Un adaptateur C distinct par langage ferait évoluer les
codes d'erreur et la fermeture séparément. L'exposition directe de tous
les headers C++ ferait dépendre l'intégrateur des types et de l'ABI C++.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Wasmtime, API multilangue via C](https://docs.wasmtime.dev/lang.html),
[Rust, génération des déclarations FFI](https://rust-lang.github.io/rust-bindgen/),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

Le [contrôle CTest du paquet C](build.md#c-binding-export-inventory) et le
[contrôle JNI](build.md#jni-export-inventory) partagent la lecture binaire.
Ils tirent chacun leurs fonctions attendues des déclarations de leur
consommateur. Les contrôles de génération et les parcours installés
établissent séparément les signatures, dispositions, callbacks et
durées de vie. Cette frontière permet de vérifier une projection C
sans JDK et une livraison Java sans jextract.

#### Premier paquet hors JVM

La première tranche installable part du parcours `SearchChangeSet`. Le
[paquet C](build.md#installed-change-binding) consomme les mêmes déclarations
C++ que le JNI. Le consommateur Rust borne son tampon, possède ses handles et
compare l'empreinte du contrat au chargement. Le test Windows installe le
pont et compile le consommateur à partir du préfixe, hors JDK. Le parcours
Linux reste à qualifier dans cette organisation. La compatibilité de cette
ABI préliminaire repose sur l'égalité exacte du contrat généré.
La [tranche recherche installée](build.md#installed-search-binding) ajoute
les callbacks de graphe et d'opération au même paquet. Le callback de
recherche ouvre une portée de provider quand le solveur délégué demande
un état ou des successeurs. Seule la portée courante autorise ses
opérations. Un refus de copie laisse le tampon C intact.
La [tranche d'exécution installée](build.md#installed-execution-binding)
partage les portées synchrones avec la recherche. Elle prépare une phase
déclarative et expose la commande et le reçu de l'autorité C++. Le client
garde le journal des effets et confirme l'arrivée ou l'arrêt via le reçu.
Le slot reste valide tant que le noyau voit une commande pendante ou une
autorité non libérée. Une politique de compatibilité pour la distribution
publique reste à définir au-delà de l'empreinte du paquet préliminaire.
[Wasmtime, diffusion d'une API C](https://docs.wasmtime.dev/lang.html),
[CMake, paquets installés](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html),
[Rust bindgen](https://rust-lang.github.io/rust-bindgen/),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

<a id="binding-native-product-boundaries"></a>
#### Séparer le paquet JNI et les bancs C historiques

Le checkout RFUI `dca6ea649224ea54998c0fc0c5f6c7d9015d4e61` confirme le
découpage utile pour RGN. `bindings/java` possède sa cible CMake, ses conversions
et son paquet. La cible lie `RFUI::Kernel`, et les aides applicatives sont à part.
`generateNativeSources` prend les déclarations Java en entrée et reconstruit
son arbre dérivé avant la conversion portable. Ce modèle organise un produit
JNI. Le checkout contient Java comme seul binding. RGN reprend les frontières
de packaging et l'invalidation des sorties. Ses headers C++ alimentent les
deux projections éprouvées, avec des politiques explicites pour les emprunts,
les rappels et la publication des résultats.
[RFUI, organisation](https://github.com/Melon-Trick/RFUI/blob/dca6ea649224ea54998c0fc0c5f6c7d9015d4e61/bindings/README.md),
[RFUI, cible CMake](https://github.com/Melon-Trick/RFUI/blob/dca6ea649224ea54998c0fc0c5f6c7d9015d4e61/bindings/java/CMakeLists.txt),
[RFUI, génération](https://github.com/Melon-Trick/RFUI/blob/dca6ea649224ea54998c0fc0c5f6c7d9015d4e61/gradle/java-native.gradle).

Le JAR RGN installe déjà ses classes JNI indépendamment de jextract. La
bibliothèque native embarque encore les deux transports. L'intersection des
références et définitions fortes sur Linux donne neuf dépendances directes
entre 119 objets JNI et 46 objets C. Le contrôle de chargement JNI lit
`rgnAbiVersion` et les huit autres appels obtiennent des tailles historiques
de wire pour les champs de destination et les préférences de steering. Deux
unités JNI de lissage lisent aussi des layouts via le header C. Ces tailles
influencent les refus sous quotas et doivent garder leurs seuils et leur ordre.
Le relevé de symboles donne les premiers points à isoler. Un lien avec contrôle
des références et un inventaire des exports du paquet en fourniront la preuve.

1. Rendre le contrôle Java autonome par sa révision JNI. Donner aux bancs C
   leur contrôle de révision propre. Qualifier les refus de chargement et garder
   l'inventaire C pendant cette première étape.
2. Extraire les seules dimensions wire observées par les deux transports vers
   leur support de compatibilité. Vérifier les seuils exacts et réduits pour les
   rapports, les tableaux et les refus. Cette compatibilité appartient à la
   frontière des bindings, avec un coût de conversion distinct du budget natif.
3. Lier et installer `rgn_java` avec les seuls objets JNI et son support. Lier
   les bancs C et FFM à une cible de contrat opt-in et vérifier leurs cinq
   familles de régression pertinentes. Supprimer les adaptateurs dont tous les
   consommateurs ont disparu. Vérifier que produire le paquet JNI ne déclenche
   aucune compilation C historique ni génération FFM.

Le [lot de séparation](build.md#binding-separate-native-products) installe ce
paquet JNI et sélectionne explicitement la bibliothèque native de chaque banc.
Les exports C historiques appartiennent à la cible de vérification.

La relecture de RFUI au commit `460e026f9ef8859f520adf063fbf6927cd4e403c`
confirme trois frontières concrètes. `bindings/java` possède la cible CMake
liée au noyau et son paquet. Gradle reconstruit le JNI à partir des méthodes
Java et de fragments C++ locaux. Les aides d'application vivent sous `java/`.
Par exemple, `NativeArithmeticBinding.info` déclare une méthode Java et son
appel C++ dans le même fichier. Cette génération couvre le raccord JNI de
RFUI. Pour RGN, placer le point d'entrée de génération dans le contrat C++
permet de partager les types et les opérations entre plusieurs langages.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/460e026f9ef8859f520adf063fbf6927cd4e403c/bindings/README.md),
[génération RFUI](https://github.com/Melon-Trick/RFUI/blob/460e026f9ef8859f520adf063fbf6927cd4e403c/gradle/java-native.gradle),
[exemple RFUI](https://github.com/Melon-Trick/RFUI/blob/460e026f9ef8859f520adf063fbf6927cd4e403c/bindings/java/src/main/java/dev/vriege/rfui/binding/arithmetic/NativeArithmeticBinding.java).

Au C58, le paquet Java exclut la cible `rgn_java_c_contract` du lien.
Les [dispositions wire partagées](build.md#binding-shared-wire-layout)
retirent aussi la dépendance de compilation au header de `transport/`.
Le calcul des crédits JNI et le banc C incluent une seule définition des
déclarations requises. Le support ne contient ni export ni propriétaire C.
Les tailles continuent d'être calculées par le compilateur. Un tableau
d'octets manuscrit aurait doublé la définition des dispositions. Le contrôle
de frontière vérifie les dépendances de compilation, les cibles liées et les
exports du paquet. Les six contrôles du banc Rust d'exécution passent sans
JDK sur le PATH, y compris celui où l'ajout d'un champ C++ atteint les
projections Java et Rust sans changement manuel de signature ou de codec.
[CMake, cibles et dépendances](https://cmake.org/cmake/help/latest/command/target_link_libraries.html),
[Ninja, dépendances du compilateur](https://ninja-build.org/manual.html#_c_c_header_dependencies),
[Oracle JNI, lien et chargement](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#compiling-loading-and-linking-native-methods).

Un futur paquet Rust lie `RGN::Kernel` et une petite projection C des opérations
effectivement exposées, déclarée depuis les mêmes contrats que les projections
JNI. Le code manuscrit Rust porte ses types sûrs et la durée de vie de ses rappels.
Le pilote de recherche qualifie déjà un owner immuable et un rappel synchrone.
Pour une nouvelle famille, mesurer les changements manuels par signature et
vérifier les durées de vie, les causes de refus et les quotas sur chaque backend.
Déplacer `transport/` en bloc créerait une surface publique à maintenir avant
de connaître ses consommateurs Rust. Une ABI C universelle imposerait aussi de
requalifier le transport Java déjà utilisé. La projection limitée réutilise le
générateur existant et laisse les adaptateurs particuliers dans leur binding.
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[bindgen](https://rust-lang.github.io/rust-bindgen/),
[CMake, bibliothèques et objets](https://cmake.org/cmake/help/latest/command/add_library.html).

L'adoption exige un prototype sur les vraies formes difficiles : représentations
(double/IDs uint64/optional/collections), owner non copiable et close refusé avant
règlement, callback/scopes expirants/exception et quota ignoré, chaînage natif,
puis dérive (ajout/changement/suppression) et retrait des sorties obsolètes.
Mesurer code manuscrit effectivement supprimé, code/politiques ajoutés et coûts
observés ; ne pas promettre un pourcentage de génération sans mesure. Le build
ne télécharge pas de projet GitHub en production ; outils de développement
épinglés, licences préservées et sorties bornées sous build. Les mécanismes
NativeOwner/Call/PMR/grants ne sont retirés qu'après preuve de remplacement.

<a id="binding-coordination-maintenance-probe"></a>
#### Prouver le coût d'une projection avec effets physiques

Le checkout RFUI `f2510de74684dde3235e58910eaabc1970b84088` garde la cible,
la génération et le paquet JNI dans `bindings/java`. Son build génère les
entrées depuis Java. Pour RGN, la même séparation des produits s'appuie sur
les déclarations C++ et les politiques d'export communes. La projection JNI
et le pont C du banc Rust délèguent aux propriétaires du noyau. `bindgen`
produit les déclarations Rust de bas niveau. La façade Java exprime la
fermeture via ses objets et le pont JNI confine les références JVM. La façade
Rust exprime les emprunts, les erreurs et la destruction dans ses types.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/f2510de74684dde3235e58910eaabc1970b84088/bindings/README.md),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html),
[bindgen](https://rust-lang.github.io/rust-bindgen/).

Le [banc de rejeu](build.md#coordination-replay-java-rust) valide la
lecture bornée et le règlement sur les propriétaires physiques.
Le lecteur Clang sélectionne les quatre opérations du curseur.
Le pont applique des politiques de prêt explicites. Il produit l'en-tête
C et la liste d'exports, et bindgen construit les déclarations Rust.
La façade Rust limite chaque prêt à la durée de vie du propriétaire
confiné. Les preuves Java et Rust partagent le contrat du noyau et un
même scénario, avec leur propre hôte de test. La variation de largeur
du membre se propage au pont C et à la façade Rust. Ce témoin complète
les deux preuves précédentes de lecture partagée et de rappel synchrone.

Le banc qualifie une famille de contrats avant de définir une ABI distribuée.
Un pont C unique pour tous les langages reste une option si les premiers
consommateurs en tirent un gain mesuré. Il demanderait ici de repasser les
contrats JNI de références, de copies et de callbacks. Une projection
manuscrite dans chaque langue multiplierait les signatures à maintenir. Le
banc applique la génération existante aux seules opérations nécessaires à
la preuve, avec les conversions de runtime dans leurs adaptateurs.

### Evidence obtenue, limites et sources

Clang22, déjà installé, a parsé directement quatre headers réels avec les options
C++20 et includes du produit Linux : WorkBudget (7 déclarations publiques
explicites), MovementEngagement (5), MovementContingency (3) et
CoordinationPermitRegistration (11). L'AST expose copies/assignations supprimées,
méthodes const/noexcept, références, types de résultats et méthodes virtuelles.
Résultats JSON limités à 8 Mio par contrat et consommés en mémoire, aucune archive
ou signature ressaisie. Cela démontre la disponibilité de ces informations
structurelles, pas la sûreté d'un backend, la génération de Java/Rust ou la parité
P46. Les politiques sémantiques restent à qualifier. Aucun outil installé pour
cette lecture ; SWIG n'est pas présent, CXX1.0.197 est en cache de développement.

Travaux indépendants consultés :
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(génération C++/JNI, typemaps, directors et limites de propriété),
[gdx-jnigen](https://github.com/libgdx/gdx-jnigen)
(entrée Java et fragments C++ observés dans RFUI),
[Rust FFI](https://doc.rust-lang.org/nomicon/ffi.html)
(représentations, contrats unsafe et enveloppe sûre),
[CXX](https://cxx.rs/) et [autocxx](https://google.github.io/autocxx/)
(frontières et automatisation Rust/C++),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html)
(lecture structurelle des sources),
[SWIG C](https://www.swig.org/Doc4.4/C.html)
(backend encore en développement).
Ces sources motivent les mécanismes et alternatives ; elles ne prouvent pas leur
implémentation dans RGN. [Etat du retrait du lot manuel](build.md#binding-generation-audit).

<a id="generated-owner-probe"></a>
### Première preuve : owner natif généré et politiques de binding

Le 13 novembre, `platform-test/bindings-generation` éprouve SWIG4.5.1 sur le
**vrai header WorkBudget**. Ce banc opt-in reste hors modules/SDK et ne change
aucune factory publique. Il qualifie un owner non copiable et deux représentations
scalaires, pas encore le générateur pour tout RGN. Le catalogue d'export expérimental
`budget.i` sélectionne le header et sa politique, sans ressaisir ses signatures.
Six entrées JNI sont générées : construction, destruction et quatre méthodes.
L'algorithme de crédit reste celui du header C++ ; aucun budget Java parallèle.

**Choix et raisons.** La génération Java par défaut de SWIG ne démontre pas notre
confinement, le refus après fermeture ou la fermeture vérifiée d'une autorité.
La politique d'owner produit donc une classe finale dérivée du NativeOwner
existant, sans finalizer ni contrôle de durée de vie public. Ses appels font
enter/leave ; close reste celui du mécanisme commun. Le pointeur intermédiaire
et la classe JNI sont privés au binding. Le bloc d'exception généré réutilise
Call/invoke. Cela vaut ici pour des conversions natives primitives sans exception
et des opérations sans callback, pas pour une publication complexe ou un effet
physique à régler avant destruction.

Le type C++ uint64 est représenté par un BigInteger Java vérifié dans [0, 2^64−1],
avec long uniquement au niveau JNI et bit_cast côté C++. On évite ainsi la
troncature de la moitié supérieure et les upcalls natifs vers BigInteger.
Alternative : conserver des long publics avec convention unsigned, ou inventer
un wrapper scalaire ; la première est plus ambiguë, le second ajouterait un type
à maintenir. Le choix BigInteger n'est pas déclaré optimal pour toutes les API :
il peut allouer un objet par résultat, et ses coûts ne sont pas profilés ici.
Les mappings double, optional et collections restent à qualifier séparément.

Un garde lit l'AST Clang22 du vrai header : uniquement constructeur uint64,
méthodes non virtuelles bool/uint64 et arguments uint64 dans cette preuve.
Copies/assignations supprimées restent supprimées. Une forme publique hors de
cette politique arrête l'essai ; le banc injecte notamment un retour pointeur
dans une copie de test du header pour vérifier ce refus. Ce garde n'est ni un
parseur C++ maison, ni une définition miroir, ni un validateur universel d'ABI.
SWIG traite les warnings comme erreurs ; les méthodes exposées sont comparées
à l'AST, puis le C++ généré est compilé avec le vrai header javac -h inclus pour
vérifier les prototypes JNI. Le glue SWIG utilise -fno-strict-aliasing conformément
à sa documentation ; les flags des algorithmes du kernel ne changent pas.

Pour consommer les mécanismes réels, Call, GlobalReference et QueryScope deviennent
une archive **privée** rgn_java_support, intégrée au même rgn_java de production.
Le banc lie cette archive déjà construite et RGN::Kernel ; il ne recopie pas leurs
implémentations. Les trois entrées NativeQueryContext sont déplacées sans changer
leur calcul dans query_values.cpp, objet direct de rgn_java : les placer dans
l'archive les masquerait sous --exclude-libs,ALL Linux. Aucun nouveau module
Gradle, ABI public ou runtime à installer. Chaque JVM expérimentale charge sa
seule bibliothèque de banc ; mélanger deux copies de Call dans le même parcours
n'est pas un mode supporté. Une adoption produit devra rester dans rgn_java.

L'inventaire des fichiers générés et celui des headers javac possèdent leurs
sorties par hash. Une édition externe bloque le remplacement ; un fichier non
possédé n'est pas écrasé. Les sorties retirées sont supprimées et les octets
identiques conservent leurs timestamps, sans post-traitement de signatures par
regex. Les changements passent par un stage dédié ; une erreur interdit le test
du nouveau résultat. La publication n'est pas une transaction multi-fichier :
une interruption peut exiger inspection du stage et régénération explicite.
Les plafonds refusent les sorties excessives avant publication ; ils ne constituent
pas une limite de mémoire du processus SWIG/Clang/compilateur lui-même.

**Bilan de maintenance mesuré.** Six dispatchs proviennent du header, avec
13 lignes de sélection, 61 lignes de politique et 20 lignes de conversion uint64.
Le runner de vérification/build/publication fait 334 lignes, hors fixture Java
et CMake. Aucune adaptation de production n'a encore été supprimée par cette
preuve : ce n'est donc pas un gain net de lignes livré, ni une promesse de
génération complète. Le coût des politiques doit être amorti sur les vraies
familles, surtout callback/borrow, partage immuable, publication, close refusé
et chaînage natif. Rust n'est pas implémenté ; le générateur Java n'est pas
transformé en dépendance pour un autre langage.

Sources primaires indépendantes reconsultées pour ces décisions :
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(typemaps, proxies, directors, aliasing et limites de propriété),
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads, références et exceptions),
[draft ISO bit_cast](https://eel.is/c++draft/bit.cast)
(conversion de représentation de même largeur),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html)
(information structurelle des sources).
[BigInteger JDK25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/math/BigInteger.html)
précise représentation, conversions et coûts possibles ; cette page Oracle
n'est pas comptée comme un travail indépendant supplémentaire de JNI.
Les [preuves, commandes et limites](build.md#generated-owner-probe) gardent P46 ouvert.

<a id="generated-callback-probe"></a>
### Valeurs et callbacks dérivés du C++ sans second runtime d'ownership

Le banc de génération couvre maintenant le vrai MovementContingency, son graphe
de valeurs et le WorkContext emprunté. L'API reste C++ ; le banc est une adaptation
expérimentale, pas le basculement des bindings publics. U03/U04/U05/U06/U07/U14/U25.

Le director SWIG brut n'est pas retenu pour cette forme : référence description()
vers une valeur gérée côté Java, exception C++ possible sous noexcept, finalizer,
changement public d'ownership et upcall de destruction. Une simple désactivation
des contrôles ne résoudrait pas ces différences. Le backend expérimental utilise
donc **Clang pour lire les déclarations et émettre la politique callback**, puis
**SWIG pour les downcalls**. Il réutilise CallbackDispatch/Call/GlobalReference,
QueryScope et NativeQueryContext existants ; aucune nouvelle implémentation de
confinement, crédit, PMR, première cause ou cleanup n'est introduite.

La classification explicite distingue métadonnée copiée et calcul synchrone.
La vraie description est stockée immuablement dans l'adaptateur natif ; son
getter noexcept n'appelle jamais Java. L'interface Source Java, le bridge Java
et l'override C++ du calcul viennent de la déclaration Clang, sous une politique
qui n'accepte ici que deux doubles, un WorkContext et MovementBoundsResult.
Une nouvelle opération ou forme hors politique arrête la génération. Le code
de politique connaît les rôles sémantiques ; il ne peut pas déduire automatiquement
l'absence d'effet physique ou une permission à partir des seuls types C++.

Le graphe des champs publics produit **onze records et un enum**, leurs signatures
JNI et conversions : doubles, bool, uint64 complet et optional imbriqués. Aucun
nom/type de champ n'est ressaisi dans un schéma Java. Les méthodes de Vec3 ne
deviennent pas des algorithmes Java : cette politique exporte une vue valeur,
pas toutes les méthodes de chaque type. Les classes privées, pointeurs, tableaux,
collections et autres formes demandent leur politique ; elles ne deviennent
pas des handles opaques automatiques. Aabb est une exception déclarée : getters
publics contrôlés dans l'AST, reconstruction par la vraie factory fromCorners,
sans contourner son invariant de coins finis/ordonnés.

Les records Java sont copiés, sans owner natif par champ. Les types effacés
d'Optional sont contrôlés avant accès JNI aux champs ; null, uint64 hors plage
et Aabb invalide sont refusés. Le résultat ready exige une enveloppe présente ;
un refus ne publie pas d'enveloppe réussie. Ce sont des règles de conversion du
contrat, pas une nouvelle validation géométrique de la trajectoire ou du corps.

Le bridge Java ouvre le NativeQueryContext réel et ferme ses vues en try-with-
resources avant le décodage natif du résultat. L'adaptateur masque le scope
parent, partage son crédit cumulatif et borne le scratch/metadata du callback.
Un dépassement ignoré reste mémorisé. CallbackDispatch garde son propre frame
jusqu'au décodage et Call.capture conserve la première cause : **Call n'a pas
eu besoin de changer**. La destruction libère les GlobalReference existantes,
sans upcall hôte, finalizer ou transfert public d'ownership.

Le banc consomme l'archive support et l'objet query_values déjà construits ;
il ne compile pas une copie de leurs sources. Une seule bibliothèque expérimentale
par JVM, hors SDK. Les downcalls gardent NativeOwner, les conversions avec erreur
utilisent invokeValue, les deux headers javac -h contrôlent les prototypes C++.
Le publisher commun protège les hashes, retire les sorties possédées et conserve
les timestamps identiques. Java et les headers dérivés de l'AST sont formatés une
seule fois au point de publication ; le parsing du C++ reste celui de Clang.

Coût de maintenance réel : 168 lignes de politique valeur, 112 de politique
callback, 27 de sélection/typemaps SWIG et 50 de conversions de scalaires/optional,
auxquelles s'ajoutent runner, fixture et façade native du banc. Ces nombres
incluent commentaires et espaces. Aucun glue de production n'est encore retiré ;
le template callback reste spécifique à la forme décrite, pas un backend universel.
Les adaptations manuelles de production restent utilisées et ne sont pas du dead
code à supprimer avant leur remplacement. Aucune amélioration CPU/RSS revendiquée.

Sources indépendantes reconsultées : [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations/champs et types réels), [Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads, références, erreurs), [ISO except.spec](https://eel.is/c++draft/except.spec)
(contrainte noexcept), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(typemaps et limites des directors). La documentation ne prouve pas ce code ;
les [résultats ciblés](build.md#generated-callback-probe) distinguent les preuves
du banc des propriétaires partagés, autorités physiques et chaînes restant requis.
<a id="generated-profile-probe"></a>
## Génération des sous-chaînes natives et profils partagés

T172/P46, 13 novembre 2026. Suite à la demande de bindings multilangues faciles
à maintenir (U04/U07/U25), le banc de génération travaille sur les vrais
NavigationProfileBuilder::Routing et NavigationProfileBuild. Les méthodes
domains/search/commonRepair/repair/end et status/statistics/build restent celles
du kernel. Aucun résolveur Java ou builder fictif ne remplace leur comportement.
Les autres familles de sous-chaînes sont explicitement différées, pas déclarées
couvertes par cette tranche. [Qualification ciblée](build.md#generated-profile-probe).

### Propriété et composition

ProfileAssembly est une enveloppe technique du banc : upstream PMR, grant de
setup, builder réel puis un proxy Routing. Clang vérifie que ce proxy ne porte
qu'une référence au builder, sans base ni état supplémentaire. Les vues Java
réutilisent exactement enter/leave du NativeOwner parent via NativeOwner.View ;
elles ne possèdent ni peer destructible, ni finalizer, ni registre de racines.
end vérifie le parent C++ et rend la même instance de builder Java. Chaque setter
et build appelle C++, sous le même grant et les limites fournies à l'assemblage.

Le résultat publié possède le vrai NavigationProfileBuild et conserve uniquement
son upstream, dans un ordre garantissant la destruction des snapshots avant
l'allocateur. Il ne retient pas le builder ou son grant. share copie les snapshots
C++ et vérifie l'identité du bloc de configuration partagé. Cela évite une copie
des tables ; les allocations de wrappers et de contrôleurs restent distinctes du
payload PMR. Les vues sont confinées au thread Java propriétaire ; le partage
immuable C++ ne leur confère pas automatiquement des droits concurrents.

La publication réutilise publishPeer jusqu'à construction complète du peer Java.
Un refus libère les valeurs non publiées, sans restituer le crédit consommé ou
rouvrir le builder scellé. Les limites de publication sont explicites. Le fixture
fournit seulement l'entrée commune C++ et un petit graphe consommateur ; la
politique d'override est une entrée explicite. Les droits stratégie/incrémental
nécessaires à la dérivation d'un profil de réparation ne sont pas accordés
implicitement. Les clés UTF-8 passent par le lecteur existant, borné par la
limite de clé, le grant et le même upstream.

### Frontend et alternatives

SWIG4.5.1 ne lit pas certains champs groupés à initialisation uniforme présents
dans search.h. Les headers du kernel restent inchangés : Clang projette les
déclarations sélectionnées, sans corps ni initialiseur, pour le frontend SWIG.
Les types, champs, paramètres et qualificatifs viennent de l'AST ; le wrapper
C++ compile toujours les vrais headers avec les déclarations javac -h. Ce n'est
ni un second contrat manuscrit ni une nouvelle couche runtime. Une opération
publique non classée ou un proxy devenu stateful provoque un refus explicite.

Les retours natifs non constructibles par défaut utilisent valuewrapper. SWIG
peut alors allouer un temporaire natif de taille constante : cette tranche ne
promet pas zéro allocation par setter. Le mode optimal, incompatible avec le
chemin %exception retenu, n'est pas activé au prix des contrôles d'erreur. Ni coût
CPU/RSS ni gain global de taille ne sont annoncés. Alternatives écartées : peer
alloué à chaque vue, copie Java du profil, nouveau shared_ptr autour du profil
entier, signature/DTO recopiés à la main ou adaptation du kernel au parseur.

La relecture locale de bindings/README.md et gradle/java-native.gradle de RFUI
confirme l'intérêt de ses frontières produit/binding/application et du nettoyage
des sorties dérivées. Son gdx-jnigen prend Java et des fragments C++ en entrée ;
ce mécanisme ne suffit pas à générer plusieurs API depuis les contrats C++ de RGN.
Le prototype ne qualifie pas encore la fermeture refusée d'une autorité engagée,
les collections générales, toutes les sous-chaînes ou un backend Rust. Aucun
glue produit remplacé et aucune adoption globale du générateur à ce stade.

Sources indépendantes revérifiées :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html) pour les
déclarations réelles et leurs limites de représentation ;
[SWIG Java](https://www.swig.org/Doc4.5/Java.html) et
[typemaps/optimal](https://www.swig.org/Doc4.5/Typemaps.html#Typemaps_optimal) pour
la génération, les proxies et ses temporaires ;
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour les références, threads et exceptions ;
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared) pour le
partage et la destruction du dernier propriétaire. Ces sources motivent les
politiques ; seules les validations RGN établissent leur implémentation locale.
<a id="generated-execution-probe"></a>
## Fermeture générée et autorité native non réglée

T172/P46, 13 novembre 2026, U03/U07/U25. Après les valeurs, callbacks et profils,
le même banc éprouve le refus de détruire un owner conservant une vraie autorité.
ExecutionAssembly est une fixture hôte : elle possède MovementExecution, son
upstream et ses grants, avec ForceHost/SceneWorld du Studio. Aucun simulateur,
mouvement de démonstration ou runner Studio ne devient dépendance du produit.
[Validation et limites](build.md#generated-execution-probe).

Le binding existant définit déjà requireReleased : présence d'une commande
pending ou autorité différente de notOwned interdit la destruction. Ce garde et
sa fonction view passent inline dans leur header existant ; leurs corps restent
identiques, sans état ou protocole supplémentaire. La politique de destructeur
SWIG appelle ce même garde avant delete, sous le mécanisme invoke. NativeOwner
ne consomme déjà son handle qu'après retour normal de destroy : un refus garde
le peer, ses captures, sa commande et ses crédits accessibles au même thread.
Le destructeur C++ reste normal et non lançant ; pas de callback hôte au cleanup.

La fixture propose puis soumet explicitement les commandes natives. Une perte de
reçu est injectée après submit ; une exception de transport peut aussi survenir
après cette même opération. Aucun état engagé n'est inventé. La réconciliation
lit le ledger existant de ForceHost sans second submit. Une interruption est
demandée explicitement, puis freinée par les ticks physiques de l'hôte jusqu'au
reçu observé. L'observation, l'autorité, la commande pending et le résultat natif
restent distincts ; close ne simule ni arrêt ni succès.

Les settings, rapports et observations Java viennent des champs de l'AST Clang.
MovementExecutionSettings demande une politique de construction explicite : son
constructeur historique prend cinq champs, puis le champ public recovery est
affecté. Les six champs et leurs types sont lus dans le header ; un changement
de cette forme provoque un refus. Le test fournit une recovery invalide et
observe son refus par le vrai propose natif, afin de détecter sa perte silencieuse.
La validation différée du kernel n'est pas déplacée au constructeur.

Le runner de valeurs est partagé avec les profils : javac, headers possédés et
liaison utilisent le même protocole, sans second publisher. Les quatre petites
unités physiques Studio nécessaires au banc sont compilées PIC dans son arbre
existant : les objets d'exécutable du Studio ne sont pas PIC. Aucun SDK ni archive
du Studio n'est recopié et aucun build global n'est déclenché.

Alternatives écartées : finalizer/Cleaner exécutant le cleanup, exception dans
le destructeur C++, booléen engaged de test, deuxième automate Java, copie du
garde ou auto-stop au close. L'abandon d'un wrapper non fermé ne constitue pas
un arrêt et n'est pas une stratégie de libération automatique. Cette preuve
ne remplace pas la registration physique coordonnée des permis, l'export de tous
les terminaux, les collections générales ou l'intégration du générateur au SDK.

Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, confinement et propagation des exceptions ;
[SWIG Java](https://www.swig.org/Doc4.5/Java.html) pour les proxies et la politique
de destruction personnalisée ;
[C++ Core Guidelines R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-resource)
pour propriété/RAII et [C.36](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-dtor-fail)
pour l'interdiction d'une exception sortant du destructeur ;
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html) pour les
déclarations réelles. Le refus lié à un effet physique reste un contrat RGN,
pas une garantie apportée automatiquement par ces outils.
<a id="generated-change-bindings"></a>
## Première famille générée dans le produit : changements partagés

T172/P46, 13 novembre 2026, U04/U07/U25. La génération quitte le seul banc de
preuve pour remplacer NativeChanges dans le vrai module rgn-java-bindings.
SearchChangeSet/SearchChangeSetBuilder du kernel restent les propriétaires du
tri, de la déduplication, des révisions et des données partagées. Le peer JNI
conserve exactement ce snapshot, sans graphe ou grant par agent.
[Qualification ciblée](build.md#generated-change-bindings).

### Une définition C++ et une adaptation JNI

Le header changes.h du binding possède ses caps et métadonnées techniques.
Clang22 lit ces déclarations et les trois types publics nécessaires du kernel ;
SWIG4.5.1 produit les appels depuis les vraies méthodes C++. Champs, types,
descripteurs de constructeurs et records Java sont dérivés, sans liste de champs
recopiée dans un DTO Java ou une fonction JNI manuscrite. Le catalogue d'export
nomme les types et leurs rôles : limites, valeurs copiées, IDs, page empruntée,
résultat publiant un owner. Il ne définit pas les signatures ou les champs.
Les cinq anciennes entrées JNI sont retirées, avec leur source Java manuelle.

Les noms de package et le constructeur privé (J)V restent cohérents avec readPeer
de la session. Les nouvelles déclarations natives/records imposent néanmoins
un passage explicite à **JNI3**, gardé au chargement ; C25 reste inchangé.
Les consumers internes compilent la nouvelle famille. SearchChanges public et
ses consumers FFM restent leur chaîne historique jusqu'à migration cohérente :
un pointeur JNI n'est jamais converti en handle C25. Pas de stubs ABI2 ou de mux.

Le C++ de projection traite uniquement capture/ressources/résultats JNI, pas
les algorithmes de navigation. ChangesInput est un argument JVM emprunté ; cette
projection n'est pas une ABI universelle. Un futur backend Rust consommera les
mêmes contrats publics du kernel sans dépendre de JNI ou de ces DTO Java.

### Collections, publication et types

GetLongArrayRegion lit des blocs fixes après préflight des caps ; staging PMR et
build partagent le même grant cumulatif. Aucun pin JVM ou tableau Java n'est
retenu après retour, et l'appelant conserve une entrée cohérente pendant l'appel.
Le résultat copie le répertoire natif une fois ; share copie seulement les
références C++ au même snapshot. L'upstream new_delete_resource du binding a la
durée de vie nécessaire aux derniers contrôleurs partagés.

La page vérifie la plage par soustraction, le maximum jsize, les octets et le
travail avant de copier. Le span emprunte son owner à travers enter/leave ; seul
un tableau Java complet est retourné, vide en cas de refus explicite. Le helper
de blocs est technique et indépendant des algorithmes. Les IDs des états et
révisions gardent tous leurs bits uint64 par bit_cast. Les tailles/comptes de
cette API Java restent des longs non négatifs, vérifiés sans troncature ; ils
ne sont pas traités comme des IDs signés. Les coûts VM/allocateurs restent hors
payload PMR et aucun gain CPU/RSS n'est revendiqué.

La conversion d'un build conserve publishPeer jusqu'à construction du résultat
Java entier, y compris l'Optional de l'owner. Une erreur ne publie ni peer
partiel, ni objet natif abandonné, ni crédit neuf. Les statuts natifs sont copiés
par noms symboliques ; les méthodes Java status/phase ne font qu'une projection
de diagnostic vers les types existants. La présence des statistiques distingue
un préflight d'un build réellement entré. Formes/états inconnus sont refusés ;
les formes de Revision externe et de la page sont contrôlées explicitement.

### Build, provenance et alternatives

Les quatre sources dérivées courantes sont versionnées dans src/generated/changes,
avec empreintes des entrées/sorties et version du producteur. C'est une seule
génération canonique, pas une archive par essai. Le stage borné reste sous build.
Gradle et CMake vérifient ces empreintes ; CMake surveille entrées ET sorties,
donc un build direct refuse aussi un fichier généré modifié. Un simple checkout
compile sans Clang/SWIG et aucun outil de génération n'entre dans le runtime.
La commande de régénération de développement est explicite avec outils locaux.
Les sorties sont LF avant empreintes, conformément aux attributs Git ; le chemin
du script est normalisé avant le catalogue d'entrées, indépendamment du cwd.

Alternatives écartées : remettre à jour manuellement Java/C++/signatures, adopter
un transport C comme contrat universel, garder deux adaptations JNI, copier la
table par session, pin retenu ou download dans le build. Générer à chaque compile
imposerait aux consumers tout le frontend ; versionner une sortie vérifiée garde
ces outils dans le workflow de développement. Les anciens bancs restent des
preuves/reference inputs, sans dépendance de l'outil produit sur platform-test.

Sources indépendantes consultées :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI arrays](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#array-operations),
[draft ISO span](https://eel.is/c++draft/views.span),
[attributs Git/eol](https://git-scm.com/docs/gitattributes#_eol).
Les notices du générateur restent dans ses sorties ; [provenance](../third_party.md#swig-generation).
Ni backend Rust, ni génération Linux, ni migration complète du SDK ne sont
qualifiés par cette première famille. Les callbacks et autres familles restent
requis, ainsi que la bascule publique cohérente et le retrait des chemins FFM.

<a id="binding-cpp-values"></a>
## Lecture commune des valeurs C++ avant les registres custom

T172/P46, U05/U07/U25. Pour poursuivre les registres sans recopier le générateur
changes par famille, tools/bindings/cpp_values.py extrait leur mécanisme de lecture
des valeurs. Clang reste le parseur ; ValueGraph reçoit une sélection de symboles
qualifiés et leurs headers, ainsi que les types feuilles explicitement classés.
Les noms et types de champs et les membres d'enums viennent exclusivement de
l'AST. Les dépendances record/optional sont parcourues avant l'émission ; une
forme inconnue, ambiguë, privée, héritée ou à bitfield est refusée.

Cette représentation ne contient ni nom Java, ni signature JNI, ni protocole
d'owner, ni liste de champs parallèle. Elle n'est pas un schéma ABI universel :
elle ne traduit pas à elle seule les méthodes, factories ou durées de vie.
Le backend garde les représentations et politiques sémantiques : identités uint64,
statuts fermés, copie de page empruntée, publication d'un owner et close vérifié.
Le frontend peut lire les seuls headers du kernel sans chemin ou include JDK/JNI.
Les outils de développement et les mécanismes JVM existants restent inchangés
dans leur rôle ; aucun runtime commun multilangue supplémentaire n'est introduit.

Le générateur produit changes consomme effectivement ce lecteur. Ses quatre
sorties conservent exactement les empreintes qualifiées ; le manifest suit aussi
le nouveau module Python, et sa publication est LF explicite. Il n'y a donc ni
nouveau symbole JNI ni changement du protocole **JNI3/C25** pour cette extraction.
[Qualification ciblée](build.md#binding-cpp-values).

L'audit des prochains consumers distingue le scratch de QueryScope, qui expire
au retour du callback, du workspace de SearchAlgorithm.Workspace, qui survit
jusqu'à la fermeture de la query. Les enfants de SearchDelegation partagent
source, grant et limites sous leur parent. CallbackDispatch bloque actuellement
les appels après erreur : il ne faut donc pas supposer qu'il couvre déjà le
cleanup obligatoire d'un état de factory partiellement créé. Ces points restent
à implémenter et qualifier avec les extensions statiques/incrémentales réelles.
Le seul lecteur de valeurs ne livre pas les registres custom ou la parité P46.

Alternatives écartées : parser C++ avec des regex, recopier les champs dans une
IDL, dupliquer le générateur par famille, ou inférer des lifetimes depuis les types.
Sources primaires indépendantes :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html) pour la
lecture des déclarations,
[SWIG Java](https://www.swig.org/Doc4.5/Java.html) pour les politiques de conversion
du backend, et
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour les contraintes de références/threads/erreurs qui restent spécifiques à JVM.
Les [contrats ISO des factories](https://eel.is/c++draft/func.wrap.func) et
[ressources](https://eel.is/c++draft/mem.res) complètent l'audit de leur conservation.

<a id="binding-cpp-callables"></a>
## Signatures de factories et requêtes : source Clang commune

T172/P46, U05/U25. tools/bindings/cpp_callables.py lit les classes sélectionnées
et aliases std::function réels. Les méthodes conservent leur signature opaque
Clang, les noms/types de paramètres, l'accès et les propriétés explicites.
Constructeurs et opérateurs supprimés restent visibles, ainsi que le destructeur
déclaré, les bases et l'état statique. declared_virtual décrit la déclaration :
ce lecteur ne reconstruit pas la table virtuelle héritée et n'infère pas une
destruction sûre d'une classe sans destructeur explicite. Les corps, adresses
AST et positions source ne sont pas conservés.

Pour std::function, les composants viennent des enfants de FunctionProtoType,
pas d'un découpage de signature aux parenthèses. Cela distingue le retour et
les paramètres même lorsqu'un paramètre est lui-même callable. Convention
d'appel conservée, formes variadiques/aliases non classés refusés. La lecture
ne traduit pas automatiquement un pointeur ou une référence en owner/emprunt :
ces choix restent des politiques du backend. Aucune IDL ou signature recopiée.

Le générateur produit changes utilise cette surface dans son vrai garde. Un set
de noms seul masquait l'ajout d'une surcharge au même nom. Le garde exige maintenant
les quatre opérations uniques, leur rôle statique/instance, leurs accès publics,
l'absence de base/état statique et son unique snapshot const. Un membre template
ou une déclaration using de membres non classée provoque un refus explicite.
Les quatre sources générées sont identiques ; seule la provenance du manifest
ajoute le lecteur. [Qualification ciblée](build.md#binding-cpp-callables).

L'audit des vrais SearchQuery/SearchFactory et IncrementalSearchSession/
IncrementalSearchFactory distingue unique_ptr de query/session, références à
source/grant/ressource et shared_ptr de graphe immuable. report() noexcept doit
rester une lecture native de métadonnées conservées ; il ne devient pas un
nouveau callback hôte à chaque lecture. Les capacités incrémentales optionnelles
à corps natif ne sont pas confondues avec les méthodes pures. Leurs garanties,
quotas et substituabilité ne sont pas démontrés par les seules signatures.

La fermeture des états reste un travail runtime, pas une fonctionnalité de ce
lecteur. L'ancien adapter détruit l'état retourné même si son report échoue,
contient les erreurs de close et conserve un diagnostic. En JNI, il faut prévoir
ce chemin après échec de Call ; ne pas ajouter simplement un director dont le
destructeur appelle le dispatch ordinaire bloqué après erreur. NativeOwner garde
son handle si destroy lève : une erreur de cleanup ne doit donc pas être propagée
après avoir déjà détruit le peer. Pas de retry ou de finalizer comme remplacement.

Alternatives écartées : regex de parsing C++, signatures Java faisant autorité,
aplatissement des overloads par nom et simple director SWIG sans politique de
durée de vie. Sources primaires indépendantes relues :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[ISO function](https://eel.is/c++draft/func.wrap.func),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
et [SWIG directors](https://www.swig.org/Doc4.5/Java.html#Java_directors).
Ces contraintes guident l'adaptation ; aucune factory custom JNI, nouvelle ABI
ou migration publique n'est déclarée livrée par cette extraction.


<a id="binding-jni-value-emission"></a>
## Émission commune des records JNI

14 novembre 2026, T172/P46. La deuxième famille de bindings réutilise
`tools/bindings/jni_values.py` : émission de lecture/copie d'un record et nommage
d'enum sur le graphe Clang déjà découvert. Les politiques restent fournies par
chaque propriétaire : identité uint64, nombre non négatif, optionnel, enum fermé,
publication d'un owner. Aucun inventaire supplémentaire de champs ou parseur C++.
Ce module est un backend JNI, pas une dépendance du futur backend Rust ;
`cpp_values.py` et `cpp_callables.py` restent indépendants de Java.

Cette extraction applique les frontières de la [comparaison RFUI](#rfui-binding-review)
et de la [génération multilangue](#generated-language-bindings). Alternatives :
copier le codec entier par famille, ou créer une IR universelle avant d'avoir ses
consommateurs. Les deux augmenteraient les sources d'autorité. La génération ne
remplace pas les politiques de durée de vie ou la qualification runtime.
Sources : [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).
[Qualification ciblée](build.md#binding-jni-value-emission).


<a id="generated-search-factories"></a>
## Factories de recherche : contrat C++ et backend JNI généré

14 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. À la demande de comparer RFUI,
la séparation produit/binding/application est de nouveau vérifiée dans ses
`bindings/README.md`, `bindings/java/CMakeLists.txt` et `gradle/java-native.gradle`.
RFUI génère son glue depuis des méthodes Java et fragments C++ via gdx-jnigen.
RGN conserve l'autorité C++ : kernel indépendant, sélection de rôles d'export,
lecture Clang puis génération SWIG/JNI, intégrations dans platform-test.
Aucun code RFUI copié, dépendance distante, module Rust vide ou second moteur.

`tools/bindings/search.py` réutilise les lecteurs de valeurs/signatures et
l'[émission JNI commune](#binding-jni-value-emission). Input/Snapshot et leurs
conversions viennent de la projection technique C++ `search/factory.h` ; State
vient des opérations réelles SearchQuery. Les signatures de SearchFactory,
const/noexcept/destructeur virtuel, identités et valeurs Java déjà consommées
sont vérifiées. Le catalogue sélectionne les noms/rôles exportés, sans recopier
les champs/signatures. Un ajout non classé, une surcharge inattendue ou une valeur
externe incompatible refuse la génération. La façade SearchAlgorithm garde son
package et ses signatures ; son ancien fichier manuel est retiré, sans doublon.
La génération explicite publie seulement ses sorties possédées. Gradle et CMake
en vérifient entrées/empreintes ; le build produit n'exécute pas SWIG/Clang.

Le backend adapte les **vrais** SearchRegistry/SearchQuery. Un état de registre
partagé conserve définitions et lifecycle Java ; chaque factory capture cet état
faiblement, les contextes et queries le conservent fortement. Chaque query possède
sa lease Java distincte, directement référencée sans table de pointeurs. Création
et report initial sont atomiques côté lifecycle : un état rendu avant exception
est fermé une fois. report() natif reste un snapshot sans upcall d'algorithme.
Le retirement typé obligatoire reste possible après une première erreur ; il
préserve l'exception pending et contient les erreurs de State.close dans un
compteur saturant et une seule première cause secondaire. NativeOwner/Call et le
garde de publication NativePlan ne changent pas.

Un scope de callback possède son scratch ; la query possède le workspace et
sa vue Java contrôlée. Avant d'appeler un service natif susceptible de rappeler
l'hôte, le token parent est suspendu, puis restauré après expiration du scope
enfant. Les consommateurs n'ont que Workspace, pas un contexte de recherche.
Ils partagent le même compteur de conversion/scratch. Leur lease est transmise
synchroniquement, y compris pendant create avant sa rétention native. Les refus
ignorés restent latched ; mémoire, travail et exception hôte restent distingués.
Pas de nouveau grant, retry, fallback ou faux succès après une énumération arrêtée.

La délégation partage source, crédit et quotas hiérarchiques de mémoire,
réservations d'états/frontière, nombre total créé et profondeur. L'identité d'un
enfant est locale au parent, pas une adresse publique ; sa lookup O(Q) et les
agrégats O(1) sont commentés au code, avec coûts exclus. La copie prépare et
valide P étapes en O(P), O(P) temporaire sous quota, avant d'écrire la destination.
Navigation prépare ensuite les vrais modèles et vérifie leur admissibilité
physique : un résultat de recherche seul ne confère aucune autorité de mouvement.

Alternatives écartées : réécrire A*/Dijkstra en Java, copier le transport C/FFM
pour chaque langage, exposer des pointeurs propriétaires ou déléguer le cleanup
au GC/directors par défaut. Les interfaces C++ ne suffisent pas à inférer les
politiques de référence, budget ou destruction ; cette adaptation reste du code
spécifique JNI. Le futur Rust réutilise les déclarations/lecteurs natifs, pas
factory.h ni les références JVM. Aucune promesse de backend arbitraire automatique.

Limites : ce lot interne concerne les factories **statiques**. Les factories
incrémentales, les queries publiques brutes, leur composition DSL et le retrait
C/FFM restent requis. MemorySegment sert ici de vue mémoire à scope contrôlé,
sans downcall FFM dans cette chaîne JNI. Les quotas logiques excluent objets VM,
allocateurs standard du registre et métadonnées shared_ptr ; aucun chiffre RSS.
Un algorithme hôte peut être incorrect : le binding vérifie son protocole, pas
son optimalité ni sa complétude algorithmique. Confinement au thread Java propriétaire,
aucune promesse d'exécution du callback depuis un worker C++ arbitraire.

Sources indépendantes confrontées : [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(génération/typemaps et limites des directors),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références locales/globales, threads et exceptions),
[draft ISO function](https://eel.is/c++draft/func.wrap.func) et
[memory_resource](https://eel.is/c++draft/mem.res)
(conservation/destruction de captures, ressources et durée de vie de l'upstream ;
un seul travail ISO, pas deux sources indépendantes).
[Résultats et périmètre](build.md#generated-search-factories).


<a id="binding-factory-storage"></a>
## Stockage de factories partagé entre familles

14 novembre 2026, T172/P46. Le raccord incrémental ne doit pas recopier le
lifecycle JVM statique. FactoryLifecycle.Storage<S extends AutoCloseable> porte
l'Arena, le slot VM, l'état typé et la fermeture finale contenue ; Lease conserve
seulement Input/Snapshot propres à la recherche statique. Les vues de workspace
et l'identité des delegates acceptent le storage sans dispatcher d'opérations.
Le descripteur de retirement JNI cible Storage ; il conserve la première cause,
ferme une fois l'état rendu et expire les vues avant libération native.

L'allocation de l'Arena précède l'acquisition du slot : si elle échoue, aucun
compteur ne doit être réparé sur une instance incomplète. La fermeture reste
finale et thread-confined. Pas de nouveau NativeOwner, table de pointeurs ou
interface de recherche dans le support. Alternative écartée : une seconde copie
du lifecycle avec ses propres compteurs et divergences de cleanup.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO PMR](https://eel.is/c++draft/mem.res),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html). Les politiques de durée de vie
restent explicites ; cette extraction ne livre pas une factory incrémentale.
[Qualification du runtime partagé](build.md#binding-factory-storage).


<a id="generated-incremental-factories"></a>
## Factories incrémentales générées et sessions physiques JNI

14 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. Après les factories
statiques, la même chaîne C++/Clang/SWIG adapte maintenant les vrais
IncrementalSearchFactory et IncrementalSearchSession. La projection technique
reste dans le backend JNI ; IncrementalAlgorithm conserve son package et ses
opérations publiques. Son fichier manuel est remplacé par une sortie générée,
sans doublon. Aucun solveur LPA*, D* Lite ou D* n'est recopié en Java.

Le producteur incremental.py réutilise Projection, les lecteurs de valeurs et
signatures, l'émetteur de codecs et le publisher borné communs. Les champs viennent
des déclarations C++, les opérations et capacités sont classées explicitement ;
une forme inconnue refuse la génération. Les règles scalaires/arguments JVM sont
communes aux deux familles. Un uint64 identifiant conserve ses bits ; un compteur
reste un long non négatif représentable, y compris en valeur de retour. Gradle
et CMake vérifient les trois familles sans lancer de génération au build produit.
Les dépendances CMake sont canonisées puis dédupliquées : une sortie search aussi
entrée de incremental ne doit pas devenir deux entrées Ninja du même fichier.

Les registres utilisent le même RegistryState, la même registration bornée et
FactoryLifecycle.Storage<S>. Chaque session possède une lease typée, son graphe
partagé, sa requête, son workspace et ses descendants sous quota. CallbackMemory,
conversions de statut et retraite sont communs ; les mutations gardent leur
protocole spécifique à l'incrémental. Une erreur de close reste contenue et
observable dans les diagnostics Java et natifs, y compris lors d'un release
explicite. La destruction ne lève pas après libération du peer.

Un callback de mutation reçoit les données candidates et le grant explicite du
nouvel épisode. Le batch partagé n'est ni recopié en entier ni remplacé par une
liste Java. Un refus avant adoption conserve l'état précédent ; après adoption
ou retrait irréversible d'un descendant, le parent ne peut prétendre avoir fait
rollback. Une contradiction ou exception conduit alors à un épisode adopté mais
terminal en erreur, sans publication de route. Les descendants restés sur
l'ancien épisode sont retirés pendant que les deux grants sont encore vivants.
Une mutation ne donne aucun step de solveur ; advance porte une tranche distincte
du crédit de travail, sans allocation proportionnelle à sa valeur.

update, reanchor et refresh restent distincts ; movingStart/refresh absents
requièrent un restart avant l'upcall hôte. Le rapport d'une mutation distingue
l'adoption de l'état du solveur : NavigationSession peut être PLANNING juste après
l'adoption ; advance observe ensuite son état terminal et refuse sa publication.
Les consumers physiques et le propriétaire d'exécution existants restent seuls
responsables de la préparation et de l'autorité.

Alternatives écartées : recopier un générateur/lifecycle complet par famille,
réutiliser les handles C25 comme peers JNI, faire un rollback fictif d'état hôte,
ou remplacer les opérations par JSON. Le futur backend Rust peut repartir des
contrats/lecteurs natifs, pas des références JVM ni de la projection JNI. Cette
qualification ne livre pas ce futur backend et n'achève pas le basculement public.

Sources indépendantes confrontées : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, exceptions et confinement ; [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
pour typemaps/génération et limites des directors ; [ISO PMR](https://eel.is/c++draft/mem.res)
pour propriété et durée de vie des ressources. Les contrats algorithmiques restent
ceux de la [famille incrémentale native](kernel.md#incremental-family). Les sources
motivent les mécanismes, pas une preuve de correction du code RGN.

Limites : contrat de protocole vérifié, optimalité/complétude d'un solveur hôte
non prouvées ; callbacks sur thread Java propriétaire, pas workers C++ arbitraires.
Les quotas logiques excluent les objets VM et métadonnées d'allocateurs standard.
Les rapports empruntés des delegates n'ont ni page de sortie ni wire/owner de
transport indépendant : ces champs sont explicitement non applicables, zéro.
Queries brutes, façades/DSL publics et retrait du transport C/FFM restent ouverts.
[Qualification et commandes ciblées](build.md#generated-incremental-factories).


<a id="jni-raw-queries"></a>
## Queries JNI brutes, sources hôtes et génération

14 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. NativeRawQuery compose les
vrais SearchQuery/IncrementalSearchSession et les registres JNI intégrés/custom
existants. La source Java décrit un problème discret ; aucun solveur, admission
ou mouvement n'est exécuté en Java. Cette API interne n'est pas le basculement
des façades publiques. Aucun handle C25 ne devient un peer JNI.

La projection raw/query.h possède limites, tailles fixes, métriques et rapports
statiques/incrémentaux distincts. raw.py reprend les lecteurs Clang et l'émetteur
JNI commun ; SWIG produit les déclarations techniques, les records/codecs viennent
des champs C++. Les interfaces Source/Graph, leur propriété virtuelle, signatures,
identités et opérations sont vérifiées. Référence JVM opaque autorisée seulement
pour le champ diagnostic explicitement sélectionné. Une forme non classée refuse
la génération. Le même producteur émet RawCallbacks et les descripteurs de leurs
méthodes ; le miroir Java manuel et les chaînes de signatures dans Host sont
retirés. Seul un ordre de méthodes metadata statiques change ; leurs corps et
les autres tokens sont identiques à l'adaptation remplacée.

Les deux adaptateurs Source/Graph partagent metadata, dispatch et scope. Leur
callback conserve une référence JVM et l'identité du thread Java, jamais JNIEnv.
Chaque appel emprunte le même crédit et la mémoire du solveur ; conversion et
scratch partagent le cap callback. Pendant une émission vers le sink natif, le
token parent est suspendu. Les échecs de ressource/conversion restent latched,
les scopes/segments expirent et une énumération incomplète ne devient pas NO_PATH.
Les arcs entrants gardent leur orientation d'origine et les identités uint64
conservent leurs bits. Les méthodes de metadata restent constantes dans le
contrat hôte, pas une copie de graphe à chaque lecture.

Un peer possède exactement un query/session réel, ses captures de registre et
source, le grant courant et son stockage de sortie borné. L'algorithme est détruit
avant les références/grants/ressources qu'il peut emprunter. Les tailles fixes
sont publiées ; maximumControlBytes vérifie aussi le grant/adaptateur candidats
avant leur allocation. Les contrôles des algorithmes et registres sont rapportés
séparément. Ce ne sont pas des caps RSS : objets VM, captures/données hôtes et
métadonnées d'allocateurs standard sont exclus.

Les opérations qui peuvent appeler l'hôte et la construction de leur résultat
Java restent sous le même Call. Les publications d'owner/liste/cause sont des
politiques JNI explicites ; seules les constructions entières transfèrent la
première cause, avec le publisher/NativeOwner existants. Pas de Call éteint avant
le marshalling ou de nouveau protocole d'ownership. La copie prépare P étapes
sous quota natif et caps wire/liste, puis publie un résultat complet ou vide sans
nouveau crédit. Les coûts de conversion/VM/algorithme restent distincts.

update/reanchor/refresh emploient un grant explicite candidat. Un refus avant
adoption conserve l'ancien snapshot et son grant. Une erreur de metadata du
candidat reste observable sans rendre artificiellement terminal cet ancien
problème immuable ; une soumission corrigée doit être explicite. Un batch fermé
refuse avant entrée solveur, sans empoisonnement ni pins inutiles. Après entrée
opaque devenue incertaine, les captures candidates survivent jusqu'à destruction
et la query devient terminale, sans rollback fictif. Après adoption, une erreur
interdit la publication d'un ancien ou nouveau chemin.

Alternatives écartées : réutiliser le transport C25 dans le backend JNI, dupliquer
les sources/scopes par famille, générer des champs depuis un inventaire Java ou
faire dépendre Rust des headers JNI. Le futur backend Rust pourra lire les vrais
contrats et lecteurs natifs ; aucune promesse de génération automatique sans
politiques de durée de vie, erreur et publication propres au langage.

Sources indépendantes confrontées : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/threads/exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(typemaps, arguments cachés et publication spécifique au backend),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations et vérification de formes) et [ISO PMR](https://eel.is/c++draft/mem.res)
(ressources et durée de vie). Les [contrats de recherche natifs](kernel.md#incremental-family)
restent l'autorité algorithmique. Les sources motivent l'adaptation ; seuls les
tests ciblés ci-dessous étayent le code RGN, sans prouver un solveur hôte arbitraire.
[Résultats et commandes](build.md#jni-raw-queries). Façades/DSL publics et retrait
C/FFM restent requis ; ce lot ne livre pas un SDK JNI complet.

<a id="jni-public-static-query"></a>
## Première entrée publique de recherche vers JNI

14 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. SearchQuery.open utilise
maintenant BoundSearchQuery et l'unique NativeRawQuery ; la façade adapte les
valeurs et exceptions publiques, sans solveur, handle ou grant supplémentaire.
La sélection builtin construit le vrai registre natif local pendant create.
Les contrôles fixes viennent de controls(), les caps variables de Request ;
aucun singleton, budget comportemental ajouté ou retry. L'ancien overload FFM
à deux arguments est supprimé. Celui des registres custom reste consommé.

Les métriques de wire viennent des records logiques et payloads réellement
visités/bornés en C++, pas d'un layout C simulé ni de la mémoire des objets JVM.
Le diagnostic Java garde une copie de la première cause pour son getter pur,
y compris pendant un callback et après fermeture ; il ne réentre pas l'owner.
Publication complète, copies atomiques, crédits cumulatifs et confinement restent
ceux du propriétaire existant.

Une régression ajoutée a montré qu'un callback FFM pouvait ouvrir une query JNI :
les deux gardes indépendants ne voyaient pas l'appel englobant. Le mécanisme
bool/TLS/RAII de CallGuard est extrait dans support/owner_call ; l'ancien nom
devient un alias et Call JNI possède le même scope. Le support ne dépend ni
de JNI ni de C25. NativeOwner et le protocole de première cause ne changent pas.
Les deux directions refusent maintenant la réentrance ; les valeurs pures,
scopes et appels normaux après refus restent autorisés. Coût commenté à
l'implémentation : O(1) par frontière/TLS, O(D) de pile pour D scopes imbriqués,
sans allocation ; coûts VM, hôte et algorithmes exclus.

Sources indépendantes : [ISO TLS](https://eel.is/c++draft/basic.stc.thread),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html).
Le contrat non réentrant appartient à RGN. Alternatives écartées : garde Java
concurrent, dépendance JNI vers plan.h/C25, détection par texte d'exception,
second root de registre ou adaptation recopiée. Cette correction rend la
coexistence transitoire cohérente ; elle ne pérennise pas l'ancien transport.

SearchRegistry/IncrementalRegistry, IncrementalQuery, SearchChanges et leurs
consommateurs publics de contexte/DSL restent à basculer ensemble avant retrait
C/FFM. Aucun SDK complet ni progrès du compteur global n'est annoncé.
[Qualification ciblée](build.md#jni-public-static-query).

<a id="jni-public-incremental-adapters"></a>
## Adaptateurs des contrats incrémentaux sur les owners JNI

14 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. BoundIncrementalQuery et
BoundSearchChanges implémentent les interfaces publiques avec NativeRawQuery et
NativeChanges. Cette préparation ne change pas encore leurs fabriques publiques :
les queries custom FFM consomment aussi SearchChanges. Les basculer partiellement
casserait update ou imposerait un cast/second propriétaire C25/JNI. Le raccord des
registres et de leurs consommateurs NavigationContext reste donc requis avant
le changement cohérent des entrées publiques. Aucun terminal public parallèle.

La façade incrémentale adapte rapports, états, copies, diagnostics et mutations ;
le C++ conserve LPA*/D* Lite/D*, les grants, graphes et changements partagés.
La façade batch conserve un seul NativeChanges, sans tableau d'IDs ni copie par
session. Les données de création sont copiées pour l'inspection du batch immuable ;
les statistiques viennent toujours du snapshot natif. Les deux adaptateurs gardent
le confinement, les refus réentrants et le rollback de publication Java existants.
Les diagnostics copiés restent lisibles dans un callback et après fermeture.

QueryReports extrait la projection de rapports/phases et de contrôles déjà utilisée
par la query statique ; les deux familles la consomment. Un update incrémental peut
retenir ancien et candidat graph/grant : sa capacité fixe est déduite de controls(),
sans budget comportemental ajouté. Les caps variables appartiennent à la requête.
Le registre intégré local existant sert aussi l'ouverture incrémentale autonome,
sans root global ou second cycle de vie.

ChangesPeer expose ses tailles structurelles par controls() readonly/noexcept.
Le producteur Clang/SWIG génère ce record et l'opération pure, ainsi que wireBytes
dans le rapport. Le wire logique de create additionne les records natifs visités
et le pic réel de staging des IDs ; inspect rapporte son record natif propre.
La façade refuse le dépassement avant conversion et borne le staging avec le reste
du cap public. Ce ne sont ni un layout C simulé ni des tailles d'objets JVM.
Le statut public du batch conserve le problème natif d'une création effectivement
entrée ; NOT_STARTED sert au refus réentrant avant entrée. L'absence de statistiques
du builder n'efface pas un WORK_LIMIT de conversion.

Alternatives écartées : reconstruire un batch pour chaque session, rediriger les
factories selon un état implicite du thread, caster un peer JNI en handle C25,
dupliquer le transport ou déplacer les algorithmes en Java. L'ancienne fabrique
reste temporairement consommée ; elle n'est pas promue architecture finale.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads/références/exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(projections et politiques d'export), [ISO PMR](https://eel.is/c++draft/mem.res)
(propriété et quotas de staging). Les tests étayent le raccord RGN, pas un solveur
hôte arbitraire ni la parité de tout le SDK.
[Qualification ciblée](build.md#jni-public-incremental-adapters).

<a id="jni-public-registry-adapters"></a>
## Contrats publics de registres sur les propriétaires JNI

14 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. BoundSearchRegistry et
BoundIncrementalRegistry implémentent leurs interfaces publiques sur un seul
NativeRegistries ; BoundRegistry partage projection, confinement et fermeture.
Les queries custom emploient les mêmes BoundSearchQuery/BoundIncrementalQuery
que les intégrées. Les fabriques publiques restent encore FFM : leurs contextes
et autres consommateurs doivent basculer ensemble. Aucun terminal public alternatif,
cast C25/JNI, registre miroir ou algorithme Java n'est ajouté.

La fermeture publique refuse les captures actives, tandis que les owners JNI
internes peuvent fermer une racine indépendamment de ses snapshots. La projection
observe les shared_ptr existants sans en copier : seuls les alias appartenant au
peer sont soustraits, par identité de propriétaire, pas identité du pointeur.
Queries intégrées/custom et vrais contextes/alias sont ainsi pris en compte sans
compteur d'adresses Java. Coût commenté : O(1) pour les champs fixes, aucune allocation
ou référence partagée supplémentaire. Cette observation dépend du confinement et
du garde d'appel actuels ; use_count n'est pas une synchronisation pour des workers
concurrents. La fermeture indépendante interne et NativeOwner restent inchangés.

Contrôles, travail de création et wire de create/add/inspect viennent du C++ et
des records/codecs générés. L'enregistrement borne aussi le staging réel de clé
avec son reste de wire ; les refus conservent le pic réellement visité. Les tailles
fixes de peer/état ne sont pas des budgets comportementaux cachés. Les métadonnées
JVM, allocations standard et corps des callbacks ne deviennent pas une mesure RSS.
Le producteur refuse un champ de publication d'owner inconnu au lieu de l'ignorer.

Les contrats publics ont révélé cinq catégories en échec au premier raccord,
puis deux écarts de protocole et une régression directe de métadonnées :

- Une vraie query déjà en échec doit rester inspectable avec sa cause. Une source
  dont les métadonnées sont invalides doit empêcher sa publication. L'adaptateur
  source mémorise l'origine de cette invalidité sans réinterroger l'hôte ; un
  dispatch supprimé après échec de factory ne devient pas une erreur de source.
- Chaque query conserve sa première cause de nettoyage, distincte de l'historique
  du registre. Une collecte synchrone dans FactoryLifecycle garde la première
  référence pendant la destruction, sans allocation après libération du peer.
  Les descendants se retirent une fois ; Call, NativeOwner et le publisher partagé
  ne changent pas. Les causes initiales sont immédiatement copiées dans la façade.
- Les snapshots de delegates vérifient le thread. Un alias d'une autre query et
  un parent suspendu produisent un refus INVALID latched dans le scope natif ;
  l'hôte ne peut l'ignorer pour publier une route. Les scopes existants et une
  opération explicite de rejet sont réutilisés, sans faux ID ni analyse de texte
  d'exception. Expiration et mémoire empruntée gardent leurs contrôles.

La retraite statique JNI rapporte aussi le refus typé au natif : son compteur
natif augmente, contrairement au callback void FFM historique qui le contient
seulement en Java. Le rapport garde la vraie information ; aucun zéro de
compatibilité n'est inventé. L'ancien test interne qui tolérait une tentative
d'alias étranger ignorée vérifie maintenant son refus terminal et une nouvelle
requête valide après refus. Ce renforcement rejoint le contrat public existant.

Sources indépendantes : [ISO shared ownership](https://eel.is/c++draft/util.smartptr.shared.obs),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html). Elles motivent identité,
confinement, références, erreurs et projections ; seuls les tests étayent ce code.
Alternatives écartées : compteur/table Java, second root, fermeture interdite à
tous les snapshots internes, use_count comme verrou, erreur reconnue par texte,
copie de batch ou tolérance d'une violation de scope. Le raccord des contextes,
la bascule publique et le retrait C/FFM restent requis.
[Qualification ciblée](build.md#jni-public-registry-adapters).


<a id="jni-context-registry-selection"></a>
## Sélection des registres capturés par les contextes JNI

P46, 14 novembre 2026, U04/U05/U07/U25. L'API publique permet de choisir
indépendamment recherche statique et réparation, alors que le contexte JNI
interne prenait un unique NativeRegistries. Cette asymétrie empêchait son raccord
sans duplication ou perte d'une capacité publique.

RegistrySelection décrit désormais les deux références C++ immuables. Le lecteur
Clang et le backend de valeurs existant génèrent FactoryValues.Selection et son
lecteur JNI : aucune seconde liste de champs Java/C++. Les deux Optional Java
sont validés, y compris leurs contenus après effacement des génériques. Chaque
rôle capture le vrai shared_ptr du registre choisi ; aucun nouvel owner de
registration, table d'adresses, copie des maps ni dépendance du kernel à JNI.
La politique de capture est explicite et input-only : pas de codec de sortie
qui fabriquerait une façade propriétaire à partir d'une référence capturée.
Le producteur refuse une forme non classée ou un rôle ajouté sans politique.

Ground, Volume, composition et source hôte passent par ce lecteur commun.
Les overloads internes existants sélectionnent les deux rôles du même owner.
Un Optional vide demande le registre intégré natif de ce rôle, construit à la
capture. Une clé absente du rôle sélectionné est refusée ; l'autre rôle n'est
jamais utilisé comme fallback. La sélection de deux registres fournis est O(1)
en temps/espace auxiliaire, hors validations JNI ; le commentaire local décrit
séparément la construction des B entrées intégrées et leurs allocations standard.

Le contexte et ses aliases gardent ces captures dans le propriétaire C++ commun,
puis les demandes/plans/sessions suivent leurs contrats existants. Fermer un owner
JNI interne laisse ses snapshots vivre ; les façades publiques continuent de
refuser la fermeture tant qu'un contexte les capture. registryControlBytes décrit
les seuls contrôles fixes des rôles intégrés créés et retenus par cette capture ;
la valeur est préservée par share. Les entrées de maps, control blocks shared_ptr,
allocateur, JVM, géométries et registres fournis sont exclus. Ce n'est ni une
mesure RSS ni un nouveau quota couvrant toutes ces allocations.

Alternatives écartées : seconde racine mutable regroupant les registres,
copie des maps, paire de handles non typés, paramètres Java sans déclaration C++,
repli silencieux entre rôles et sortie reconstruisant des owners.
Sources indépendantes :
[ISO shared ownership](https://eel.is/c++draft/util.smartptr.shared),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html). Elles fondent partage,
durées de vie, contrôles de types et politiques de projection ; elles ne prouvent
pas l'implémentation. Cette tranche applique la [séparation RFUI](#rfui-binding-review)
sans adopter son entrée Java comme autorité multilangue.
[Qualification ciblée](build.md#jni-context-registry-selection).

Limite : ce raccord concerne les contextes JNI internes. Les façades publiques
géométrie/modèle/catalogue/profil/contexte et le DSL doivent encore partager ces
owners avant la bascule cohérente des fabriques de registres et le retrait C/FFM.
Ni parité intégrale ni backend Rust livré ; P46 et le compteur global restent ouverts.


<a id="jni-public-ground-adapter"></a>
## Façade Ground publique et propriétaire JNI commun

T172 P46, 14 novembre 2026, U04/U07/U18/U25. Le raccord des contextes publics
nécessite des géométries appartenant à la même chaîne JNI. BoundGroundMesh
implémente le contrat GroundMesh complet : raster, import structurel, witness
de réutilisation, inspection et pages. Le même NativeGroundMesh possède le mesh ;
NativeOwner.View réutilise ses contrôles de durée de vie sans table, copie du
mesh, peer concurrent ou automate de fermeture supplémentaire. nativeValue fournit
un owner typé aux consumers JNI, jamais une adresse C25.

### Ressources et représentations

maximumWireBytes demeure un plafond explicite, y compris nul. Pour cette
projection JNI, il borne l'empreinte logique des arguments/résultats C++ et des
éléments demandés, sans prétendre allouer un buffer FFM. Le record Controls C++
déclare les tailles de peer, opérations, metadata et éléments ; les valeurs
viennent de sizeof sur les types réellement compilés. controls.py réutilise
ValueGraph, copy_record, le formatter et le publisher possédés pour dériver
GroundControls et son codec de sortie, sans ressaisir les champs/signatures.
Ce lot de valeurs n'utilise pas SWIG : aucun wrapper appelable n'y est généré.
Il reste indépendant d'une installation d'outil chez le consommateur : les
sorties sont versionnées et vérifiées par Gradle/CMake, génération opt-in.

L'empreinte d'une construction est fixe + N triangles ; l'import ajoute sommets,
polygones et corners ; une page réserve sa capacité demandée. Calcul O(1), mémoire
auxiliaire O(1), hors métadonnées des collections hôtes. Conversion native O(K)
pour K éléments admis, puis résultats copiés immuables. Overflow ou dépassement
refuse avant conversion native ; les pages refusées sont vides. Travail,
conversion PMR, mémoire temporaire/résidente et contrôles de peer restent séparés.
Les quotas ne sont ni renouvelés ni augmentés à la suite d'un refus.

wireBytes décrit désormais cette empreinte logique, pas des octets FFM alloués.
Ses valeurs ne sont pas égales à celles des anciens layouts C25, ni portables
entre architectures ; les contrôles compilés donnent les valeurs exactes de la
plateforme. Allocations JVM, allocator metadata, shared_ptr control blocks et
payload partagé restent exclus. Un import expose ses allocations réelles avec
zéro métrique de voxelisation, qui n'a pas eu lieu. Les échecs avant phase native
gardent le détail UNAVAILABLE et des compteurs de travail nuls.

### Contrats et limites

Le mapping conserve GeometryException(WRONG_THREAD) pour la façade publique,
les refus REENTRANT typés, les pages vides après refus et close idempotent.
Une fermeture refusée laisse le même owner utilisable. Un contexte Ground
capture ce vrai mesh et peut ouvrir un plan après fermeture de sa façade ; le
plan continue après fermeture du contexte. Aucun grant physique ou état
d'exécution n'est fabriqué par cette adaptation.

Sources indépendantes :
[ISO object representation](https://eel.is/c++draft/basic.types) pour sizeof et
les représentations propres à l'implémentation,
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, appels et objets JVM distincts,
[SWIG Java](https://www.swig.org/Doc4.5/Java.html) pour la nécessité de politiques
de projection et de propriété explicites. Le rôle de Clang est la lecture de la
déclaration ; aucune de ces sources ne prouve les résultats de RGN.
Alternatives rejetées : tailles littérales Java, records ressaisis,
réutilisation des layouts C25, cap nul devenu illimité, reconstruction du mesh,
autre owner ou traduction d'algorithmes en Java.

La [qualification](build.md#jni-public-ground-adapter) porte sur cet adaptateur
et ses consumers directs. Les fabriques publiques GroundMesh restent sur FFM
jusqu'au raccord cohérent de leurs contextes/profils/plans/DSL. Volume, modèles,
catalogues et la fermeture de dépendances demeurent requis ; aucun point global
ou P46 n'est clos. L'ancien owner reste effectivement consommé, donc conservé
jusqu'à son remplacement.


<a id="jni-public-volume-adapter"></a>
## Façade Volume publique, provider externe et captures JNI

T172 P46, 14 novembre 2026, U04/U07/U18/U25. BoundVolume implémente le contrat
VolumeGeometry sur le même NativeVolume : construction sparse, attachement hôte,
inspection, locate/cell/classify/visit et captures par les contextes existants.
Aucune SVO n'est reconstruite pour un provider externe. Le C++ valide toujours
révisions, IDs, bornes, régions et capacités ; Java ne contient ni parcours
géométrique ni copie de partition, solveur ou automate d'autorité.

Le second record Controls C++ étend le producteur geometry utilisé par Ground.
La liste de champs, le record Java VolumeControls et le codec sont dérivés par
les mêmes lecteurs/émetteurs et le même publisher ; les sorties Ground restent
identiques. sizeof fournit les contrôles réels et les empreintes logiques des
arguments/résultats compilés. Comme pour Ground, maximumWireBytes borne une
projection logique, différente des anciens layouts C25 et des allocations JVM.
Scratch, travail natif, payload partagé et contrôles publiés demeurent distincts.

### Quotas du provider

BoundProvider possède uniquement la politique de conversion JVM. Avant chaque
requête fonctionnelle hôte, il préflight son empreinte fixe. Pour visit, le même
appel débite cumulativement chaque cellule offerte, sans renouvellement ; un
hôte qui ignore false ne peut obtenir de nouvelle conversion. Le refus mémoire
reste observable dans le résultat final. Il peut y avoir des observations
précédentes du visiteur avant le refus ; aucun rollback de ces observations ni
succès complet n'est promis. Métadonnée revision fixe et payload de requête sont
distincts, comme dans le contrat existant : un plafond de callback nul ne permet
aucune requête fonctionnelle, sans empêcher l'attachement et sa validation de
métadonnées sous le plafond propre à cette opération.

Le sink vérifie le vrai QueryContext natif avant même de traiter son état de
saturation : un sink gardé après retour est refusé, y compris si son quota était
épuisé. Aucun second token ou QueryContext n'est créé. Pour K offres, débit et
vérification O(K), état auxiliaire O(1), aucune cellule retenue par ce mécanisme.
Les coûts de validation/parcours C++, allocations VM et comportement de l'hôte
sont exclus. Null, exception ou violation du producteur restent des refus ; les
causes hôtes traversent le contrat natif et ne sont pas reconnues par leur texte.

Les contrôles immuables sont partagés par la façade et l'adaptateur de provider.
Les préflights de Q opérations restent O(Q), avec O(F) valeur conservée pour F
champs fixes ; aucune nouvelle projection de contrôles par requête. Cela décrit
la structure du code, pas un gain chronométré. Révision, cellules et observations
ne sont jamais mises en cache par cette décision ; seule la bibliothèque
canonique reste immuable pour le class loader.

### Fermeture et état réel

Le close public externe lit les captures shared_ptr natives sans callback de
révision, et refuse AUTHORITY_UNRESOLVED tant qu'un alias/contexte/plan retient
le provider. Une fermeture refusée garde le même owner et ses callbacks utilisables.
Un provider stale ou en erreur peut se retirer après la dernière capture sans
appeler l'hôte. NativeOwner reste le protocole de thread/engagement/handle ; la
façade mémorise seulement sa retraite publique après fermeture native réussie.
Les owners JNI internes conservent leur fermeture indépendante et leurs snapshots.

L'observation use_count est O(1), sans copie de shared_ptr, dans le confinement
actuel. Ce n'est pas un verrou ni une synchronisation future multithread.
requiredControlBytes rapporte peer + adaptateur requis à l'attachement ; aucun
contrôle n'est publié sur refus. Les empreintes sont propres à la plateforme,
hors metadata d'allocateur, JVM/RSS et stockage externe déclaré par l'hôte.

Sources indépendantes : [ISO shared ownership](https://eel.is/c++draft/util.smartptr.shared.obs),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html). Elles motivent partage,
références/emprunts et politiques propres au backend ; les tests seuls étayent
cette implémentation. Alternatives rejetées : compteur de captures Java, second
owner, copie de SVO, retrait du plafond de callbacks, plafond nul illimité,
nouveau scope concurrent ou interdiction de close pour tous les snapshots internes.

[Qualification ciblée](build.md#jni-public-volume-adapter). Les fabriques publiques
VolumeGeometry restent FFM jusqu'au raccord des contextes et de leurs descendants.
Modèles/catalogues/profils, demandes/plans/sessions, DSL et retrait C/FFM restent
requis ; ni P46 ni un point global ne sont clos par cet adaptateur.


<a id="jni-public-model-adapter"></a>
## Modèles publics sampled/Hosted et captures typées JNI

T172 P46, 14 novembre 2026, U03/U04/U07/U25. BoundModel expose le modèle
échantillonné et la racine de callbacks hôte sur le même NativeModel. Il copie
seulement les faits publics de création, dont l'empreinte logique pour sampled.
Le rapport du build et info() partagent la même valeur immuable, lisible après
fermeture. Aucune trace, prédiction ou validation du corps n'est implémentée en
Java : préparation/replay et catalogue/sélection consomment le vrai modèle C++.

Pour N steps, le préflight est fixe + N * sizeof(SampledMovementStep), sous
maximumWireBytes explicite. Les tailles proviennent du record Controls C++
compilé et de son émetteur commun ; plafond nul et overflow refusent avant
conversion. La conversion et le work gardent les limites publiques, le peer
son maximumHandleBytes et la trace son maximumBytes propre. L'enveloppe interne
peer + trace doit être représentable dans les compteurs Java signés ; un total
non représentable refuse, sans clamp ou augmentation implicites. Ces empreintes
restent différentes des layouts C25, hors JVM, allocator metadata et RSS.
L'API hosted n'a pas de plafond wire ; son champ historique wireBytes reste
non observé à zéro, ses allocations natives sont rapportées séparément.

La racine Hosted refuse close avec AUTHORITY_UNRESOLVED tant qu'une préparation,
un catalogue ou une sélection capture son modèle. Le refus conserve les callbacks.
Les captures ordinaires d'une trace restent indépendantes. La façade ne possède
ni second peer ni adresse ; NativeOwner/View garde thread, engagement et handle,
avec seulement une retraite publique après succès. Les getters de faits sont
des copies et ne deviennent pas des accès au modèle fermé.

NativeModel.require reconnaît une vue BoundModel ou un owner direct et retourne
uniquement la référence Java typée. Le lecteur de définitions utilise ce même
résolveur puis readPeer sous le Call courant : rôle réel, thread, fermeture et
engagement sont encore validés avant toute capture C++. Il ne lit jamais l'Info
fourni par un modèle Java arbitraire. Le résolveur et ses classes sont obtenus
une fois par batch, sans cache Class global. Le garde Call/publisher n'est pas
modifié et aucune autorité physique n'est créée par cette adaptation.

### Un producteur de contrôles partagé

Le besoin n'est plus limité à la géométrie : controls.py, test_controls_generation.py
et src/generated/controls remplacent leurs noms geometry. Les sorties de valeurs
Ground/Volume restent identiques ; le codec Ground s'appelle ground_controls.h.
Le même ValueGraph/copy_record/publisher traite Ground, Volume et modèles, sans
générateur ou liste de champs Java par fonctionnalité. Les anciennes commandes,
registrations et sorties possédées sont retirées, sans alias de compatibilité.
Gradle expose generateControlBindings/verifyGeneratedControls ; CMake vérifie
la même famille. Les chemins canoniques source/cible sont vérifiés avant le
déplacement du seul arbre généré, et le publisher protège les sorties éditées.
Les caps, format et inventaire borné restent ceux du publisher existant.

Sources indépendantes : [ISO shared ownership](https://eel.is/c++draft/util.smartptr.shared.obs),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html). Elles motivent durées de vie,
projections, types et rôles des proxies ; seuls les tests qualifient ce code.
Alternatives rejetées : deuxième modèle, relecture d'un handle C25, copie de
trace en Java, mutation des faits déjà publiés, suppression du refus de close
hôte, duplication du producteur et confiance dans une interface Java sans owner.
use_count est une observation confinée, sans garantie de synchronisation future.

[Qualification ciblée](build.md#jni-public-model-adapter). Les fabriques publiques
par défaut restent FFM avec leurs consumers actuels ; le catalogue, les sélections
et les profils doivent maintenant raccorder leurs façades à ces modèles, puis
les demandes/plans/sessions et le DSL. Les quotas de projection des lectures et
captures de catalogue restent à raccorder effectivement, pas à remplacer par un
zéro. P46, le retrait C/FFM et le compteur global restent ouverts.

<a id="jni-catalogue-projections"></a>
## Plafonds des lectures et captures catalogue JNI — P46

Contexte U04/U07/U14/U25, correctif 357a26747 : InspectionLimits et
CaptureLimits possédaient maximumWireBytes, mais NativeCatalogue ne le transmettait
pas. Cela devait être corrigé avant le raccord public. Le producteur controls
existant dérive maintenant aussi CatalogueControls depuis le seul record C++ ;
aucune nouvelle liste de champs Java ni générateur par catalogue.

Le contrat JNI utilise une empreinte logique des arguments/résultats natifs,
distincte du layout C25, du heap JVM, des contrôles d'allocateur et du RSS :

| Opération | Empreinte admise |
| --- | --- |
| entry | readBytes + clé UTF-8 résultat + D × durationBytes |
| find | entry + clé UTF-8 de recherche |
| model | modelBytes + clé UTF-8 de recherche |

readBytes est sizeof(MovementCatalogueInput) + sizeof(MovementCatalogueStatus)
+ sizeof(size_t). modelBytes est sizeof(ModelFacts) + sizeof(ModelPeer)
+ sizeof(string_view). Les deux sont propres à la plateforme compilée ;
durationBytes est sizeof(double). peerBytes publie sizeof(catalogue::Peer).
Ce sont des formes logiques fixes, y compris la variante de description, pas des
comptages d'objets Java ni une promesse de zéro allocation.

Un seul maximumWireBytes couvre toute l'opération. Zéro refuse ; l'entrée UTF-8
est bornée par le reste avant allocation PMR, puis la sortie par soustractions
et division avant toute liste/entrée Java. Les métriques comptent les phases
admises, y compris le cadre fixe, même si une phase ultérieure refuse ; aucun
résultat partiel ni owner n'est publié lors du refus. Le conteneur de diagnostic
Java lui-même reste disponible sous plafond nul. maximumKeyBytes,
maximumDurations et maximumHandleBytes continuent de s'appliquer séparément.
Une capture conserve uniquement le vrai modèle partagé et la même Info copiée
dans Build et son owner ; elle n'emporte ni catalogue ni durées empruntées.

La conversion canonique UTF-8 reste native/JNI, y compris scalaire supplémentaire,
NUL et refus d'un surrogate isolé. Recherche : O(K log C), scratch O(K), nouveau
peer O(1), pour K octets et C entrées. Copie : O(K+D), contrôle arithmétique O(1).
JVM, allocations préexistantes et contrôles de partage sont exclus. Le correctif
ne promet aucun gain CPU mesuré.

La signature JNI change : garde **JNI4/C25**, classes et bibliothèque bâties
ensemble. Le chargeur refuse JNI3 avant l'entrée ABI C. Alternatives écartées :
zéro illimité, deux plafonds indépendants entrée/sortie, constantes de layout
Java, encodeur concurrent, reconstruction des modèles. Limites : les fabriques
publiques, build/inspect/share, profils/contextes/DSL et retrait C/FFM restent
dans P46 ; les valeurs wireBytes historiques des autres opérations ne sont pas
requalifiées par ce lot. [Qualification ciblée](build.md#jni-catalogue-projections).

Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, threads et publication ;
[ISO C++ PMR](https://eel.is/c++draft/mem.res) pour les allocations sous ressource ;
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html) pour la
dérivation des champs depuis C++. Ces sources motivent les frontières ; les
tests du produit, et non les sources seules, éprouvent l'implémentation.

<a id="jni-public-catalogue-adapter"></a>
## Catalogue et sélection publics composés sur JNI — P46

Contexte U03/U04/U07/U14/U25, commit 5ae74d0d5. BoundCatalogue implémente le
contrat public sur un unique NativeCatalogue : création, dérivation, partage,
inspection, lecture/recherche, capture de modèle et sélection. BoundSelection
possède une part native indépendante du catalogue et les références immuables
bornées des clés/patches. Les deux réutilisent NativeOwner.View, Call et le
publisher ; aucun handle C25, index miroir, algorithme ni résolution de profil
Java. Les fabriques par défaut restent FFM jusqu'au raccord de leurs consumers.

Les contrôles C++ du producteur commun ajoutent les formes build/report/share
et setup. buildBytes contient Peer, MovementCatalogueLimits,
MovementCatalogueBuild, SourceRevision et deux spans d'inputs. reportBytes
contient Facts, SourceRevision et Kind ; shareBytes contient Peer,
MovementCatalogue et reportBytes. Le peer unique requis est ainsi couvert par
le plafond public, sans inventer une configuration comportementale. La création
borne la conversion PMR par min(conversionBytes, maximumWireBytes-buildBytes),
avec préflight du cadre et zéro refusé ; wireBytes rapporte cadre + pic PMR
admis, même si le kernel refuse ensuite. Le grant work original couvre conversion
et build, sans réinitialisation. Les variantes JNI internes sans projection
restent nécessaires à leurs consommateurs explicites ; ce n'est pas un zéro
public illimité. Les entrées natives existantes gardent leurs signatures :
nouveaux exports additifs sous JNI4/C25, classes/bibliothèque bâties ensemble.

La sélection publique reste un setup, pas un snapshot résolu. Ses limites sont
par liste (clés et patches séparément), par clé et par génération, comme le
contrat antérieur ; elles ne deviennent pas les limites agrégées du snapshot.
Avant les copies Java, O(1) contrôle des comptes et descripteurs ; puis O(M)
références immuables pour M inputs, sans input.toArray non borné. Le partage du
catalogue et la conversion setup sont deux opérations bornées par le même
plafond explicite, comme auparavant, pas un grant de recherche renouvelé.
La syntaxe native réutilise key/patch/DefinitionReader et l'encodage UTF-8 commun.
L'empreinte setup est quatre size_t + deux spans + M descripteurs + octets de
clés + doubles de durées. Les tailles viennent uniquement de Controls C++.

Validation format : O(M+K+D), scratch O(plus grande ligne), O(1) références JNI
par ligne ; les totaux logiques sont débités avant la ligne suivante. Chaque
passage texte débite U+K, avec U UTF-16 <= K UTF-8 ; descripteurs/doubles couvrent
les crédits M+D. Le crédit structurel 2*maximumWireBytes borne donc ces seules
conversions et ne sert jamais à un solveur, à un tri ou à une capture de profil.
Les callbacks/allocateurs/JVM restent exclus de ce comptage. Ce raisonnement est
commenté dans l'implémentation, sans promesse de gain CPU mesuré.

capture(NativeSelection.Limits) exige des quotas explicites du consumer. Le
profil doit déduire le travail de capture du grant disponible avant sa propre
construction ; le test fait ce raccord réel et vérifie aussi le refus à crédit
nul. Les clés inconnues peuvent exister dans le setup : c'est le resolver du
profil qui les refuse. Les modèles des patches restent caller-owned jusqu'à
capture ; une fermeture anticipée est détectée, jamais remplacée par un modèle.
Le partage catalogue conserve les modèles déjà publiés et leurs vrais callbacks.

Alternatives écartées : résolution dans select avec budget par défaut, clonage
du catalogue, autre encodeur Java, cast C25/JNI, nouveau protocole propriétaire,
publisher/Call spécial ou état d'autorité dans la façade. Limites : profil public,
contextes, demandes/plans/sessions/DSL et retrait final C/FFM restent dans P46.
[Qualification du lot](build.md#jni-public-catalogue-adapter).

Sources primaires indépendantes :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads et exceptions),
[SWIG Java](https://www.swig.org/Doc4.3/Java.html) (marshalling et ownership
nécessitent des politiques, sans inférence du domaine),
[ISO C++ PMR](https://eel.is/c++draft/mem.res) (ressource et durée de vie).
Elles motivent les mécanismes ; les preuves RGN restent les tests ciblés ci-dessous.

<a id="jni-profile-setup-grant"></a>
## Entrée de profil et sélection sous un grant natif commun — P46

Contexte U03/U04/U07/U14/U25, commit bdceada1a. L'interface NavigationProfile
inclut profils/requêtes, plans/sessions Ground/Volume/mixte et préparation du
steering ; une façade limitée à create/read ne peut pas la remplacer honnêtement.
Le raccord de dépendances ajoute donc une entrée typée au propriétaire existant :
NativeProfile.create(Input, BoundSelection, maximumSelectionBytes, SetupLimits).
Aucune nouvelle interface de profil, peer de transport ou autorité concurrente.

Le convertisseur captureSelection est extrait du chemin NativeSelection actuel,
dans la même famille C++. Les deux entrées réutilisent clés/patches/durées,
DefinitionReader, la capture kernel et leurs refus. L'entrée de profil lit les
données immuables et le catalogue partagé de BoundSelection sous le Call commun.
readPeer vérifie le vrai NativeCatalogue (rôle/thread/état) avant utilisation.
Input.selection et le setup sont mutuellement exclusifs. Les modèles, callbacks
et choix de steering conservent leurs vrais propriétaires C++.

Une seule instance WorkBudget couvre la capture de sélection, la conversion des
réglages, capture/staging/résolution de profil. La même QuotaResource temporaire
couvre les conversions, sans reset. maximumSelectionBytes est une limite explicite
du snapshot C++ ; les comptes/clé/durées agrégés viennent de SetupLimits.capture.
Les autres caps de capture, staging, tables et handle restent ceux de SetupLimits.
Le snapshot brut existe seulement comme valeur C++ pendant la construction :
aucun SelectionPeer Java n'est créé pour le passer à l'appel suivant.
L'entrée historique depuis un NativeSelection déjà capturé reste nécessaire ;
elle emprunte le même constructeur et conserve l'ordre de ses lectures/captures.

Report.statistics.work est le total réellement débité de l'opération, et
conversionPeakBytes le pic réellement observé de la ressource commune. Les
sous-compteurs capture/staging/tables restent ceux de leurs phases natives
existantes ; ce lot n'ajoute pas un compteur public distinct de snapshot brut.
Les caps locaux ne promettent pas une limite RSS ni une somme des versions
préexistantes. Les modèles hôtes, VM, contrôles d'allocateur et données partagées
restent exclus. Le travail de conversion est O(M+K+D), scratch O(M+K+D), pour
M inputs, K octets et D durées ; les coûts des phases kernel s'ajoutent à ce même
grant. Aucun gain CPU/RSS mesuré n'est déduit de ce raccord.

Cette entrée remplace, pour le futur builder public, la déduction Java en deux
appels par un débit natif commun. La capture explicite de snapshot reste utile
pour ses vrais consommateurs. Alternatives écartées : deux grants renouvelés,
second parser, second protocole de peer, résolution Java ou méthodes publiques
UnsupportedOperation pour annoncer une parité inexistante. JNI4/C25 restent
additifs ; classes et bibliothèque sont construites ensemble.
Limites : traduction des configurations/builders publics, profils/contextes,
plans/sessions/steering et retrait final C/FFM restent dans P46.
[Qualification ciblée](build.md#jni-profile-setup-grant).

Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, erreurs),
[ISO C++ PMR](https://eel.is/c++draft/mem.res) (ressources et durées de vie),
[SWIG Java](https://www.swig.org/Doc4.3/Java.html) (politiques de marshalling et
ownership explicites). Ces références motivent les mécanismes ; le résultat RGN
est éprouvé par ses propres tests ci-dessous.

<a id="jni-deferred-profile-algorithms"></a>
## Sélections différées communes au builder et au profil JNI — P46

Contexte U05/U07/U14/U25, commit d9d4cb61c. Le builder public stockait une
NavigationAlgorithmKey mêlant valeur différée et writer C/FFM. AlgorithmKey,
sous internal/navigation, ne conserve désormais qu'un littéral ou un enum
SearchStrategy/IncrementalStrategy/PlanSmoothing.Strategy. Aucun segment,
encodeur, catalogue de clés Java, registre ou propriétaire natif. Les quatre
consommateurs existants utilisent cette même valeur.

AlgorithmKeyWire possède seul l'encodage historique : appels C25, types de
layout et mesure UTF-8 des littéraux. Le builder historique garde donc son
comportement et ses budgets, sans prétendre être déjà entièrement indépendant
de FFM. L'ancien NavigationAlgorithmKey est retiré après inspection des
imports/builds/scripts/CI ; ses deux sorties class actives sont retirées aussi.
Le writer et l'export C restent nécessaires à leurs consommateurs effectifs ;
leur suppression attend la bascule entière, aucun alias de classe obsolète.

NativeProfile.Settings consomme la même sélection différée. Le constructeur
String existant reste disponible et crée un littéral ; le type canonique est
AlgorithmKey. Le lecteur C++ conserve le décodage UTF-8 borné des littéraux.
Pour un enum de recherche statique, il vérifie sa famille puis copie la clé
depuis searchAlgorithms du kernel. Un builtin incrémental ou smoothing dans ce
rôle refuse INVALID ; un littéral extensible reste à valider par le registre lors
de son usage réel. Créer une configuration ne prouve pas qu'une extension est
enregistrée ni physiquement applicable.

Le lookup fermé est O(1), puis la copie de K caractères natifs est O(K), sous
le même grant et le plafond agrégé de clés. Aucun buffer UTF-8 Java/PMR n'est
nécessaire au builtin. Le stockage standard de valeurs C++ reste borné par les
caps de clés, mais exclu des métriques PMR comme dans le lecteur existant.
Un pic de conversion nul ne signifie donc pas heap/RSS nul. Les littéraux
gardent leur vrai scratch UTF-8 et leur débit de conversion. Aucun gain CPU
global n'est revendiqué à partir de cette différence de représentation.

Le type d'un champ JNI change : garde **JNI5/C25**. Anciennes classes ou ancienne
bibliothèque refusent avant les opérations propriétaires. Les sources et
bibliothèques sont bâties ensemble ; aucun ancien SDK ne reçoit ces nouveaux
contrats. Alternatives écartées : recopier les clés canoniques en Java, faire
appeler C25 par JNI, exposer les adresses des chaînes natives, ou faire dépendre
la valeur commune de son writer. Les choix de steering, traductions de sections,
requêtes et terminaux complets restent requis avant bascule des profils publics,
contextes, fabriques et retrait C/FFM. P46 demeure entier.
[Qualification ciblée](build.md#jni-deferred-profile-algorithms).

Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(types/champs, références et erreurs),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations structurelles, sans déduction de politique),
[SWIG Java](https://www.swig.org/Doc4.3/Java.html) (projections d'enums et politiques).
Les clés effectives sont celles de planning/search_registry.h ; les sources
externes ne prouvent pas le code RGN.

<a id="jni-profile-algorithm-layers"></a>
## Sélections typées sur les couches de profil et réparation — P46

Contexte U05/U07/U14/U25, commit 861eeba88. Overrides.strategy, les déclarations
de réparation common/profile et les options de réparation de requête consomment
AlgorithmKey. ValuesReader.algorithm est l'unique lecteur search/repair :
littéraux UTF-8 bornés ou enums de la bonne famille, clés canoniques depuis
searchAlgorithms du kernel. Aucune table de clés Java, résolution de couches
ou capture propriétaire n'est ajoutée.

La déclaration versionnée NativeProfile.RepairSelection et l'option request
NativeProfile.Repair sont des valeurs JNI typées ; la révision de requête reste
sur RepairRequest. Leurs constructeurs String créent des littéraux. Les cinq
consommateurs directs du record JNI sont migrés ; les records publics FFM restent
consommés par leur backend, sans shim les faisant passer pour des owners JNI.

Les priorités common/profile/request et les origines/révisions restent celles du
builder/resolver C++. La requête vérifie les permissions avant conversion de ses
descripteurs, y compris s'ils sont de mauvaise famille ou portent un surrogate
invalide. Tous les noms fournis, même une déclaration common remplacée ensuite,
partagent le même plafond de clés et le grant de l'opération. Un snapshot request
conserve les données après close de sa racine et ne modifie pas cette dernière.

Les tables immuables de deux/trois entrées sont des contrôles constants : O(1)
retenu, sans table temporaire allouée par appel ; lookup O(1), puis O(K) copie et
travail pour K caractères natifs. Littéraux : conversion UTF-8 sous le scratch
PMR existant. Le stockage standard des valeurs C++/JVM/allocateurs n'est pas une
métrique PMR. Aucun compteur nul de conversion ne signifie mémoire totale nulle,
et aucun gain CPU n'est revendiqué.

Le contenu typé des records change : garde **JNI6/C25**, classes/lib construites
ensemble. Alternatives écartées : duplication des parsers par couche, clés
canoniques Java, lecture avant permission, budget renouvelé ou record public
ancien accepté comme nouveau contrat. JNI ne prend aucune dépendance C25.
Les autres sections, smoothing, captures de steering et terminaux publics
restent requis ; P46 ne se réduit pas à ce raccord.
[Qualification ciblée](build.md#jni-profile-algorithm-layers).

Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(types/champs, références, erreurs),
[ISO C++ PMR](https://eel.is/c++draft/mem.res) (ressources et durée de vie),
[SWIG Java](https://www.swig.org/Doc4.3/Java.html) (politiques d'enums et ownership).
Elles motivent ces frontières, sans prouver les résultats RGN.

<a id="jni-profile-smoothing-selection"></a>
## Déclarations de smoothing partagées entre builder et JNI

Le 14 novembre 2026, P46 raccorde les passes différées au même lecteur de
sélections natives que search/repair. U04/U05/U07/U14/U25 restent le périmètre :
configuration publique, composition C++ et quotas explicites. Le code qualifié
est 1c82a8f9e ; ce lot ne bascule pas encore toute la façade NavigationProfile.

SmoothingSelection possède les Parameters publics et une liste bornée
immutable d'AlgorithmKey. Le builder ProfileCompositionState et NativeProfile
utilisent cette même déclaration, sans résolution de couche Java. Le writer C25
reste isolé et encore consommé. Configuration reste le diagnostic copié : il
ne contient pas maximumConfigurationBytes et ne peut donc pas recréer une
entrée en inventant ce budget. Les consommateurs de tests fournissent désormais
leurs vraies limites de setup ; aucun convertisseur de compatibilité implicite.

Le lecteur natif conserve ordre, doublons, paramètres gradient/natural et le
résolveur commun/profile/request existant. Le rôle smoothing accepte ses cinq
enums publics ; les quatre algorithmes viennent du catalogue C++, HOST de la
clé technique possédée par le binding, commune aux deux chemins transitoires.
Sélectionner une clé ne l'enregistre pas : HOST/custom requièrent toujours un
provider réel lors de leur utilisation. Les familles incompatibles sont refusées.
Les permissions de requête sont vérifiées avant conversion des clés et des caps.

Pour P passes/K octets UTF-8, la capture Java coûte O(P) références/temps,
sous le plafond de passes avant allocation et sans toArray du fournisseur.
Le préflight natif des descripteurs est O(1), sans multiplication débordante ;
le parcours/copie est O(P+K). maximumConfigurationBytes borne la représentation
logique d'entrée P*sizeof(string_view)+K, en plus des plafonds locaux/agrégés de
passes/clés et du grant de travail commun aux couches. La taille du descripteur
est publiée par sizeof C++, jamais une constante de pointeur Java. Ce plafond
ne mesure pas la JVM, les métadonnées d'allocateur ou toute la mémoire des
std::string ; ces valeurs restent également bornées par P/K, mais leur stockage
ordinaire ne figure pas dans le pic PMR de conversion. Aucun gain CPU/RSS annoncé.

ProfileControls réutilise le producteur Clang de Ground/Volume/Model/Catalogue :
le cinquième record sélectionne son symbole ; champs, types Java et constructeur
JNI sont dérivés de sa déclaration C++. Le test modifie chaque record et vérifie
la propagation automatique d'un scalaire, le refus d'un owner non classifié et
la publication bornée avec retrait des sorties possédées obsolètes. Les anciennes
sorties inchangées gardent leurs timestamps. Ce résultat répond au critère RFUI
sur ces contrôles, pas sur tous les paramètres/owners du binding : ValuesReader
et les façades ont encore des projections manuscrites à remplacer/raccorder.

Alternatives écartées : copier les noms canoniques en Java, réutiliser le type de
diagnostic comme entrée avec un budget supposé, cloner le générateur par famille,
faire dépendre JNI de transport/navigation.h, ou fournir une façade publique
partielle qui retire ses terminaux. La garde devient JNI7/C25 car l'entrée de
profil change ; classes/lib doivent être construites ensemble.

Sources indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, exceptions et confinement ; [ISO PMR](https://eel.is/c++draft/mem.res)
pour distinguer les allocations réellement liées à une ressource ;
[SWIG Java](https://www.swig.org/Doc4.5/Java.html) pour les projections/typemaps ;
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html) pour dériver
les déclarations au lieu de ressaisir leurs champs. Ces sources motivent les
frontières et ne prouvent pas le runtime RGN. [Qualification ciblée](build.md#jni-profile-smoothing-selection).

La suite de P46 reste la traduction publique entière des profils/rapports et des
captures steering, puis les contextes, demandes, plans/sessions et le DSL sous
les mêmes propriétaires JNI. La génération doit être étendue par les mécanismes
existants pour les projections répétitives, sans nouveau protocole ni nouvelle
série de lecteurs manuscrits par langage. Les anciennes chaînes C/FFM ne sont
retirées qu'après leur dernier consumer. Backlog global inchangé à 17/22.

<a id="jni-profile-generated-statistics"></a>
## Statistiques de profil dérivées des déclarations C++

P46, 14 novembre 2026, code ee94e6070 : U04/U07/U14/U25. La liste manuscrite des
champs et signatures JNI du rapport de profil faisait répéter les mêmes données
natives dans le binding. La projection Statistics décrit maintenant la copie de
diagnostic : travail, pic de conversion, taille du peer et trois phases optionnelles.
Elle est distincte de Facts retenu : aucun champ de métrique ni propriétaire
supplémentaire n'est ajouté à chaque profil. Le remplissage des faits et les
politiques d'erreur/publication restent explicites dans le propriétaire existant.

Le producteur controls.py existant sélectionne ce sixième record racine. Il
réutilise ValueGraph/Clang, copy_record et le publisher borné ; aucun nouveau
parseur, runtime ou générateur par fonctionnalité. ProfileStatistics.java et son
codec viennent de la déclaration C++, sans inventaire parallèle des champs ou
des signatures. Les codecs des trois phases sont dérivés des vrais records du
kernel : NavigationCaptureStatistics, NavigationCompositionStatistics et
NavigationProfileMemory. Leurs records Java publics ProfileComposition gardent
leurs identités existantes, encore consommées par C25 ; le producteur vérifie
leurs champs/types/ordre avant émission. Une modification incompatible est
refusée à la génération, pas reportée à un futur GetMethodID en production.
Ces trois records publics ne sont pas annoncés comme générés automatiquement.

Le producteur ne traduit ici que les comptes size_t/uint64 et les options des
records de phases classifiés. Une référence propriétaire, un type inconnu ou
une option scalaire dont le boxing n'est pas défini est refusé avant publication.
La déclaration de valeur et ses conversions suivent un nouveau champ scalaire ;
l'origine et le sens de sa mesure restent à fournir par le propriétaire C++.
La sélection JNI de taille de peer est propre au backend, pas une nouvelle ABI
universelle ni une dépendance imposée à un futur backend Rust. Les records de
phases du kernel et le frontend restent réutilisables hors de JNI.

Pour les trois phases de taille fixe, la projection est O(1) en pile native et
références locales, sans table/algorithme/owner recopié et sans nouvelle mémoire
retenue. Les constructions JVM restent hors des compteurs PMR. Les codecs
utilisent des frames locales et les conversions de comptes vérifiées existantes.
Absent signifie phase non mesurée/non exécutée, jamais mesure zéro. Share et
inspect conservent les mêmes faits sans relancer la composition. Le protocole
build/Call transfère toujours la cause seulement après publication complète.
Aucun gain CPU/RSS n'est annoncé par cette extraction de génération.

La signature privée du rapport change : garde JNI8/C25, classes et bibliothèque
reconstruites ensemble. L'ancien NativeProfile$Statistics est retiré des sources
et des deux sorties de classes actives ; aucun consommateur compilé de ces
répertoires ne le référence encore. Les autres sorties de contrôles générées
restent identiques et gardent leurs timestamps. Alternatives écartées : conserver
les signatures manuscrites, allonger Facts retenu avec des données calculables,
héritage Java pour simuler des alias de records, nouveau générateur par famille,
ou inférer automatiquement la durée de vie d'un owner depuis un type pointeur.

Sources indépendantes appliquées : [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
pour extraire les déclarations, [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
pour séparer projections et politiques de conversion,
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour signatures/références/exceptions et [ISO PMR](https://eel.is/c++draft/mem.res)
pour la portée des ressources mémoire. Ces sources motivent les frontières ;
elles ne prouvent ni la couverture des bindings ni leur qualification complète.
[Validation ciblée](build.md#jni-profile-generated-statistics).

La suite de P46 reste le profil public entier et ses captures steering, puis les
contextes, demandes, plans/sessions et DSL. NativeChoice fournit construction,
partage, inspection et sélection de gardes ; SteeringRecipe/SteeringProgram
publics exigent aussi compose/preparePhase et l'acquisition de la branche choisie.
NativeRegistry.composeSteering consomme un profil et une table d'observations :
ce n'est pas un remplacement automatique de ces terminaux publics. Confronter
ces contrats aux sources sélectionnées et aux autorités déjà présentes avant le
raccord, sans faux profil, méthodes factices ou copie des algorithmes en Java.
Ce lot ne ferme pas cette dépendance ni le retrait final C/FFM ; global 17/22.

<a id="jni-independent-steering-choice"></a>
## Composer un choix de steering sans profil artificiel

P46, 14 novembre 2026, code 1c3b244e0, U04/U05/U07/U14/U25. Les propriétaires JNI
savaient composer à partir d'un profil, alors que les recettes/programmes publics
ont aussi des terminaux indépendants. NativeRegistry compose maintenant les
vrais NativeChoice : recette avec composition directe, programme avec le
SteeringProgram.ObservationSource public. Le même kernel bind sélectionne une
seule branche, puis SteeringRegistry.compose calcule la préférence. Aucun profil
factice, table d'entrées inactives, copie d'algorithme ou commande hôte n'est créé.
La branche reste rapportée sur un refus ; aucun essai d'une autre branche.

NativeChoice.recipe valide aussi les clés/axes dans le vrai registre fourni.
Ce registre n'est ni cloné ni capturé dans la recette : seules les clés restent
possédées. Le factory builtin conserve sa construction intégrée explicite ;
les modes custom ne sont plus contraints à ce chemin. Un test ferme le registre
de création, fournit la même clé dans un autre et constate seulement le calcul
du second registre. Création/validation ne déclenchent aucun calcul de préférence.

La politique Acquisition JVM réutilise QueryScope/NativeQueryContext, les frames,
CallbackDispatch et Call. Une vue locale de recette emprunte l'identité du scope
courant, sans adresse publique, map de roots, compteur d'identité ou propriétaire
concurrent. branch/recipe/work/consume expirent au retour et refusent un autre
thread. recipe copie seulement à la demande, une fois côté Java ; la valeur Axes
obtenue reste possédée après le callback. Les erreurs de conversion inattendues
conservent la première cause via Call, même avant la fermeture d'une frame locale.

Les contrôles ChoiceControls viennent du producteur Clang commun, sa septième
racine ; aucune taille C++ n'est recopiée en constante Java. L'acquisition borne
son descripteur de réponse sizeof(CompositionData), puis, seulement sur demande,
sizeof(SteeringRecipeAxes) et les caractères copiés. Les clés de métadonnées et
de réponse débitent le même Reader. Le plafond local de payload ne peut que se
resserrer ; la conversion PMR, le scratch et le grant global restent distincts.
Les références JNI, pile fixe, allocateurs, objets JVM et travail externe non
déclaré restent hors de ces mesures logiques. consume négatif/overdraw épuise le
grant natif sans crédit fictif ; intercepter une erreur de métadonnées ou ignorer
consume(false) ne publie pas une préférence valide. Les erreurs de forme scalaire,
settings et nombre de choix sont refusées avant entrée dans l'hôte.

Pour G nœuds de gardes/K caractères de la seule branche, le kernel conserve ses
coûts de sélection/binding ; l'adaptation ne parcourt aucun autre contenu. La
copie de métadonnées est O(K) en travail/payload, avec O(1) pile et contrôles fixes
(six axes). Les calculs natifs, allocateurs et le temps du callback sont exclus
de ce seul coût de conversion. Aucun gain CPU/RSS n'est annoncé. Le résultat
reste une préférence : la géométrie, l'admission et l'autorité physique restent
avec leurs services existants. Les détails d'erreur publics utilisent leur
conversion commune, sans inventer une précision absente de Issue. Garde JNI9/C25.

Alternatives écartées : profil de substitution, copie de toutes les observations,
axes copiés eagerly malgré l'acquisition différée, adresse Java/owner miroir,
clonage du registre ou nouveaux DTO concurrents des Axes/Observation publics.
Les hooks de scope restent des politiques JVM ; les nouvelles valeurs de taille
sont générées, sans prétendre que tout le binding est déjà généré.
Sources indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/exceptions/threads), [ISO basic.life](https://eel.is/c++draft/basic.life)
(vues empruntées) et [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(projections et politiques explicites). [Qualification ciblée](build.md#jni-independent-steering-choice).

Ce lot fournit la dépendance de composition indépendante. Les façades complètes
SteeringRecipe/SteeringProgram, leurs captures et preparePhase restent à raccorder
avec le même propriétaire ; NativeSteeringExecution.create consomme actuellement
une configuration de profil. Il faut confronter ce raccord au terminal physique
C++ et à NativeSteeringPhase existant, conserver les grants/observations/reçus et
l'admission, sans profil fictif ni autorité concurrente. Puis raccorder le profil
public entier, contextes, demandes, plans/sessions et DSL avant retrait C/FFM.
P46 et le backlog global 17/22 restent ouverts.

<a id="standalone-steering-configuration"></a>
## Configuration locale et préparation physique communes

T172/P46, 14 novembre 2026, U03/U04/U05/U07/U14/U25. Le raccord des façades
SteeringRecipe/SteeringProgram expose une dépendance : la préparation locale
consommait un profil de navigation alors qu'elle n'utilise ni graphe ni recherche.
Le transport C25 remplit encore des réglages de recherche artificiels ; il reste
consommé et n'est pas restauré ni copié dans le nouveau chemin.

Le record public C++ SteeringConfiguration contient seulement révision, checks,
exécution, steering, choix et avoidance optionnels. NavigationBuilder fournit
les surcharges buildSteeringExecution/continueSteeringExecution qui reçoivent ce
record. L'entrée profil dérive une vue fixe et conserve sa restriction de
catalogue. Les deux entrées appellent le même noyau privé de préparation et le
même MovementExecution : endpoints, balayage du corps, sources/epochs, capacités,
ORCA, coasting, permis, commandes et reçus restent ceux du propriétaire existant.
Un builder déjà configuré par profil refuse l'entrée locale : aucune permission
ou sélection ne peut ainsi être contournée. Checks/exécution/choix utilisent les
mêmes prédicats que la configuration et l'autorité ; les valeurs locales invalides
sont refusées avant acquisition de l'endpoint.

Le snapshot fixe coûte O(1) temps/espace, avec références partagées aux choix,
sans copie de leur charge utile, nouvelle table ou nouveau grant. Ce coût exclut
construction des choix, allocateur et callbacks hôtes. La continuation conserve
le quota cumulé et l'autorité initiale ; un reçu inconnu bloque une nouvelle
transition, sans libération ou effet implicite. Le record est une configuration,
pas une preuve de sécurité, admission ou validité pour un autre monde.

Alternatives écartées : faux profil A* avec budgets inutilisés, second exécuteur,
préparation physique dans le binding ou retrait du terminal public. La séparation
planificateur/contrôleur de Nav2 motive une configuration locale indépendante,
sans importer ses réglages ou promettre sa sûreté. Les règles de durée de vie C++
et JNI imposent de conserver les ressources empruntées et leurs callbacks pendant
les appels et pendant toute autorité qui les retient. SWIG rappelle que génération
et politiques de propriété restent deux responsabilités distinctes.

Sources primaires indépendantes relues :
[Nav2 Controller Server](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/controller_server/),
[ISO basic.life](https://eel.is/c++draft/basic.life),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html).
Ces références motivent les choix ; elles ne prouvent pas le code RGN.
[Qualification ciblée](build.md#standalone-steering-configuration).
L'entrée C++ est qualifiée dans ce corpus ; le raccord JNI/public complet et le
retrait de C/FFM restent requis dans P46, global 17/22.

<a id="jni-standalone-steering"></a>
## Entrée JNI locale dérivée du contrat C++

T172/P46, U03/U04/U05/U07/U14/U25. Le producteur controls existant dérive le record
Java SteeringConfiguration et son lecteur JNI du vrai record public C++. La
sélection déclare seulement les types feuilles et leurs politiques : révision,
checks, exécution, settings et avoidance réutilisent les lecteurs typés existants ;
Choice capture le vrai SteeringChoice depuis son peer, sans table ou copie de
payload. Clang dérive les champs, types, ordre et signatures de construction.
Un champ non classifié refuse l'émission. Aucune seconde liste de champs ou
configuration de recherche n'est saisie dans le binding.

NativeSteeringExecution.createLocal compose ce record, le modèle, registre,
monde capable et tentative explicites. Le peer conserve une seule alternative
profil/local avec le même slot MovementExecution, work et PMR. Un seul dispatch
appelle les surcharges natives communes. L'entrée profil reste disponible avec
ses restrictions ; les nouveaux choix ne recréent pas un profil. Le Reader de
requête dépend seulement des settings et du choix réellement utilisés. Acquired
réemploie ChoiceSource/QueryScope pour l'ObservationSource public de la seule
branche sélectionnée. Dynamic, Table, Selected, Guarded et leurs attestations
existantes restent conservés. L'absence de programme pour Acquired est un input
invalide, pas une autorisation implicite de sélectionner côté Java.

Le protocole de publication et les causes restent ceux de NativeOwner/Call ;
pas de nouvel automate, index d'adresses ou compteur de travail. La garde JNI10
est distincte du C25 encore consommé. Aucun module Rust vide ni backend Rust
qualifié : la déclaration C++ est réutilisable, les codecs/lecteurs actuels restent
propres à JVM. Ce lot élimine une dépendance physique au profil dans l'entrée
JNI ; il ne remplace pas encore les fabriques publiques de SteeringPhase.

La relecture des consommateurs relève des capacités à préserver au prochain
raccord : NextPhase.usingRegistry et continuePhase(recipe, ...) empruntent les
valeurs propres à cette tentative ; publishWorld publie une révision, frontier
vérifie observation/frame et le grant restant, les commandes ont des preuves/
reçus typés. Le contrat JNI à registre/choix initial conservé ne suffit pas à
prétendre ces façades entièrement basculées. Préserver aussi les terminaux
profil et leurs permissions, sans ignorer ces options ou retirer les méthodes.

Alternatives écartées : copier le transport C25, déduire une autorisation d'un
pointeur, écrire manuellement un second schéma ou remplir un faux profil. Les
sources indépendantes Oracle JNI, ISO basic.life, SWIG Java et Nav2 sont relues
et liées dans le [contrat natif](#standalone-steering-configuration). Les garanties
JVM viennent de ses règles de références/threads/exceptions, les durées de vie du
C++, les politiques de génération restent explicites. Aucune de ces sources ne
prouve notre implémentation ; [qualification ciblée](build.md#jni-standalone-steering).

<a id="jni-steering-attempt-inputs"></a>
## Registre et recette propres à une tentative de steering

T172/P46, 14 novembre 2026, U03/U04/U05/U07/U14/U25. L'inspection du contrat
public relève NextPhase.usingRegistry et continuePhase(recipe, ...). Les perdre
pendant la bascule JNI retirerait des capacités demandées. Les contrats C++
acceptent déjà registre et composition liés par tentative : aucun ajout au kernel,
nouveau propriétaire d'exécution ou protocole de commande n'est nécessaire.

NativeSteeringExecution.Next accepte un registre optionnel. Absent, cette entrée
JNI conserve son registre initial ; fourni, elle capture le vrai RegistryState
pendant l'appel et passe son SteeringRegistry au builder existant. Le contrat
public historique choisit les intégrés lorsque son registre est absent : sa
façade devra donc fournir cette sélection explicitement, sans assimiler les deux
conventions. Une capture shared_ptr coûte O(1) temps/espace, sans clone des maps,
mutation du registre conservé ou callbacks d'override retenus par l'autorité.
La configuration, le slot d'exécution, le monde et les grants restent identiques.

NativeInputs.BoundComposition associe une vraie recette et ses observations.
Request réutilise Reader/requireCompatible puis SteeringRecipe.bind ; le
BoundSteeringComposition reste dans le scope exact jusqu'au retour du builder.
Six axes et snapshots fixes : O(1) temps/espace hors conversion O(B) des octets
entrants et hors calcul du registre/physique hôte. Les clés et valeurs natives
restent celles du contrat C++, aucune liaison des axes en Java. Le Reader garde
ses caps, les crédits sont ceux de l'autorité. Un programme fourni comme recette,
un axe explicite incompatible ou une recette ajoutée à un choix déjà configuré
refusent. Cette règle préserve le profil et ses permissions au lieu de remplacer
son choix par un argument d'interop.

Les propriétaires/types effacés/confinement se vérifient dans readPeer/NativeOwner
et Call ; aucun nouveau root d'adresses ou garde concurrent. La recette et le
registre empruntés peuvent fermer après préparation, avant les effets confirmés.
L'absence d'override aux phases suivantes reprend le registre initial, comme
l'entrée JNI précédente. JNI11/C25 protège la nouvelle forme privée de Next.
Le constructeur de confort du type interne, à quatre valeurs, garde un appel avec
registre absent ; les fabriques publiques restent à raccorder entièrement.

Le comportement de refus natif est conservé : erreur de conversion avant appel
au builder, aucune adoption ; échec de préparation physique, interruption requise.
Un appel de continuation ne remet pas cette autorité en service. Il faut confirmer
l'arrêt puis demander explicitement une autre exécution et un autre grant. Un reçu
inconnu conserve l'autorité et son pending, sans deuxième calcul/adoption.
Ni un diagnostic READY de préférence ni une nouvelle recette ne prouve l'effet.

Alternatives écartées : ignorer le paramètre, modifier la configuration ou le
registre retenus, cloner les callbacks, construire un profil factice, binder en
Java ou renouveler les crédits lors d'un échec. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(conversions et politiques d'ownership),
[C++ Core Guidelines R.30/R.37](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-smartptrparam)
(contrat de partage et lifetime local). Elles motivent les frontières, pas la
qualification du code RGN. [Preuves et limites](build.md#jni-steering-attempt-inputs).
Leur raccord par les façades publiques complètes et le retrait C/FFM restent requis.

<a id="jni-public-steering-host"></a>
## Callbacks de steering publics et valeurs d'exécution sur JNI

T172/P46, U03/U04/U05/U07/U14/U25. PhaseWorld adapte les contrats publics
SteeringPhase.Host/Boundary/Trajectory au NativeWorldBindings existant. Il ne
possède pas de mouvement : un scope de tentative emprunte les callbacks pour
l'appel natif, puis retire leurs références. Les trajectoires délèguent au
NativeTrajectory/QueryScope d'origine ; expiration, thread et erreurs ignorées
restent vérifiés là, sans deuxième protocole d'emprunt Java.

Les déclarations de travail du Host et les queries de trajectoire consomment le
même grant natif. Un débit négatif ou excessif refuse ; un callback READY ne
neutralise pas une erreur de query déjà observée. Les callbacks reçoivent limites
linéaires/angulaires, observation et frame réels ; seuls les rôles fournis sont
exposés. L'absence de validation générique ou de coasting reste explicite.
Source/frame se publient ensemble, identité stable et révision unsigned
strictement croissante, sans renouveler budget ou admission. Scope et publication
prennent O(1) état/temps hors appels hôtes, VM et conversions natives.

ExecutionValues copie les rapports/commandes/références et traduit les reçus vers
la même autorité JNI. MovementValues centralise les conversions fermées de
diagnostics, sans ordinal interop. Le contrat historique distingue les statuts
acceptés des reçus et ceux des callbacks : COLLISION est convertible en refus de
validation, mais n'est pas un statut de reçu représentable. La conversion refuse
ce reçu ; elle ne transforme pas sa signification pour obtenir un succès.
Aucune simulation, cache d'autorité, table de handles ou règle de progression
n'est ajoutée en Java.

Alternatives écartées : copier le runner C25, inventer un propriétaire natif pour
un cast, maintenir un compteur Java ou une trajectoire utilisable après callback.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads/références/causes), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(conversions et propriété), [C++ Core Guidelines R.37](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-smartptrget)
(durée de vie des emprunts). Les règles physiques et de crédits viennent des
contrats RGN existants ; ces références ne prouvent pas leur implémentation.

Ces adaptateurs sont qualifiés avec les vrais callbacks publics et propriétaires
JNI, mais ne constituent pas encore la vue MovementExecution entière ni le
basculement des fabriques SteeringPhase/profil/DSL. Ce raccord et le retrait des
derniers consommateurs C/FFM restent requis. [Qualification](build.md#jni-public-steering-host).

<a id="jni-avoiding-execution"></a>
## Proposition avec évitement sur les propriétaires JNI existants

T172/P46, U02/U03/U04/U05/U07/U14/U25. La vue publique MovementExecution requiert
proposeAvoiding/proposeCoordinated. Les owners JNI avaient déjà la proposition
simple et la préparation/continuation locale avec évitement, mais pas ce raccord
pour la proposition d'un plan statique ou d'une session. Les deux surcharges de
NativeExecution.Owner passent maintenant par une unique entrée JNI privée.
Elle capture l'un des trois vrais propriétaires plan/session/steering avec
readPeer/Call et réutilise le convertisseur NativeAvoidance.Input existant.
Aucun peer, table d'adresses, index de population, automate ou registre de
callbacks supplémentaire ; aucun calcul de navigation Java et aucun appel C25.

Le plan garde son grant original ; la session utilise executionWork adopté par
admit/follow, distinct de son planning ; le steering garde son grant local.
Les engagements/alternatives et permis restent empruntés à l'appel. Dispatch
sur trois classes : O(1) ; pour P pairs et B branches, conversion et PMR temporaire
O(P+B), sous les limites existantes. Préparation native, queries physiques,
callbacks, VM et métadonnées des allocateurs sont des coûts distincts.

Attempt distingue le statut de conversion de l'outcome physique. READY à la
frontière ne signifie pas commande admise ou effet appliqué : phase, problème,
commande éventuelle et reçus restent ceux du kernel. Un refus de conversion
n'adopte aucune commande/autorité et ne remplace pas le pending ; les crédits
consommés pour les entrées déjà visitées ne sont pas remboursés. Le résultat
imbriqué ne libère la cause du Call qu'après construction de l'Attempt complet,
pour préserver l'exception hôte si cette publication échoue.

La restriction native est conservée : un MovementExecution sans politique de
suivi refuse un nouvel AvoidancePhaseInput à propose, y compris une phase locale
dont le premier mouvement a déjà été préparé avec évitement. Cette phase choisit
son entrée lors de build/continue ; la proposition ne la reconfigure pas. Les
cas positifs utilisent une vraie politique de suivi orientée avec ORCA et la
population/les engagements hôtes. Aucun paramètre ignoré pour contourner le refus.

Alternatives écartées : trois convertisseurs concurrents, forwarding C25, nouveau
grant par proposition, pointeur public ou ajout d'UNSUPPORTED dans l'adaptateur
pour masquer une opération manquante. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads, références, exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(conversions et règles de propriété),
[C++ Core Guidelines R.37](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-smartptrget)
(lifetime des emprunts). Le refus physique, les quotas et les effets sont définis
par le kernel RGN ; ces références ne qualifient pas son implémentation.

JNI12/C25 protège l'entrée privée ajoutée. Ce raccord nécessaire à la vue publique
n'est pas son basculement complet : références publiques des pairs, conversions
et métriques de permis publics, captures d'engagement/arrêt, fenêtres régionales
et fabriques/profils/contextes/DSL restent à raccorder. [Qualification ciblée](build.md#jni-avoiding-execution).

<a id="jni-public-execution-snapshots"></a>
## Engagements et preuves d'arrêt publics sur les owners JNI

T172/P46, U02/U03/U04/U05/U07/U14/U25. BoundEngagement et BoundStop implémentent
les interfaces publiques entières sur NativeEngagement/NativeStop existants.
Les surcharges de capture de NativeExecution.Owner possèdent le seul peer créé
par la capture native existante. La façade ajoute ses facts copiés, pas un second
peer, modèle, autorité, table de handles ou état de fermeture concurrent. Toute capture refusée ou non publiée
retire le seul peer acquis ; close/query/thread restent dans NativeOwner.

Les facts restent lisibles après close et indépendants du thread, sans appel
JNI. Les bounds restent une requête du vrai modèle, sous maximumWork et
maximumScratchBytes explicites, sans grant d'exécution ajouté. Un engagement
retient le modèle appliqué après le retrait du plan/session/monde ; ce sont des
bornes du programme nominal capturé, pas une garantie que l'agent le poursuivra
ni un certificat de collision dans un monde courant arbitraire. La preuve d'arrêt
conserve seulement les faits scellés d'une interruption appliquée et réglée ;
une arrivée normale ne devient pas une preuve d'arrêt.

La réentrance publique est traduite avant JNI vers les exceptions existantes.
Un refus de statut hôte reste un BoundsResult ; une véritable exception de
callback est exposée avec sa cause originale dans EngagementException. Les
erreurs de scratch/travail ignorées par un callback restent latched par le scope
natif. Un autre appel avec un grant de query explicite est distinct d'une reprise
ou d'un renouvellement de l'autorité physique.

nativeBytes vient du contrôle réel publié par le peer. wireBytes vaut zéro :
ces captures JNI n'allouent aucun slot C/FFM. Cela ne signifie ni zéro heap JVM,
ni zéro mémoire du modèle partagé, ni un plafond de RSS. Les plafonds de capture
natifs restent contrôlés avant publication. Facts/façade : O(1) mémoire et copie,
indépendamment de la taille du monde/modèle ; native capture/query, VM et
métadonnées des allocateurs restent des coûts distincts.

L'extraction typée vers un consommateur réutilise NativeOwner.checkOpen : test
réussi en O(1), sans allocation/état supplémentaire ; un rejet construit une
exception/trace dont le coût dépend de la pile. Ni handle ni emprunt ne sort de
ce test ; readPeer/Call recontrôle la capture native. Cela évite une requête Info
JNI et son DTO pour simplement vérifier la liveness, sans gain CPU mesuré revendiqué.
Aucun nouveau protocole de prêt ou registre de durées de vie.

Deux consommateurs sont raccordés : NativeAvoidance.Commitment.observed accepte
l'engagement public et garde son vrai NativeEngagement ; AgentPlanRequest.afterStop
accepte NavigationStop et capture le vrai NativeStop. Une implémentation Java
arbitraire ou une copie d'Info ne suffit pas pour fabriquer ces capacités. Les
snapshots restent vivants jusqu'à leur capture native synchrone ; les consommateurs
peuvent ensuite fermer les façades originales, selon les captures déjà possédées.

Alternatives écartées : courbe/modèle recopié en Java, owner natif créé pour un
cast, facts dépendants d'un handle fermé ou forwarding via C25. Sources
indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, causes), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et propriété), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie native). Le kernel conserve seul les preuves physiques et grants.

JNI12/C25 inchangé, Java seul. Ce raccord fournit les snapshots publics à la vue
MovementExecution, sans annoncer ses autres méthodes/fabriques/profils/DSL déjà
basculés ni retirer C/FFM avant ses derniers consommateurs.
[Qualification ciblée et limites](build.md#jni-public-execution-snapshots).

<a id="jni-minimal-plan-captures"></a>
## Captures minimales du plan JNI

T172/P46, U03/U04/U07/U14/U25. Le raccord régional doit pouvoir créer le même
PlanPeer depuis un vrai NavigationPlan, sans fabriquer AgentPlanRequest. L'audit
constate que seul open utilisait la copie de demande retenue dans le peer.
NavigationBuilder::buildStatic capture déjà configuration résolue, source,
géométrie/sampler, modèles et query dans Plan ; StoppedDeparture possède le
raccord préparé. AgentPlanRequest::open garde le contexte pendant la construction.

PlanPeer reçoit donc le vrai monde partagé et conserve budget/PMR ; open emprunte
la demande uniquement pendant l'appel protégé. Exécution, plan, PMR/grant/monde
se détruisent dans cet ordre : l'exécution transférée emprunte encore ces racines.
Aucune nouvelle table, autorité ou politique de fermeture. Les queries custom
conservent leurs propres captures après fermeture des handles de registre/contexte.
Cette modification ne s'applique pas automatiquement aux sessions incrémentales,
qui ont d'autres contrats de réparation et de remplacement de ressources.

Le setup du contrôle reste O(1) temps/espace, indépendamment du graphe, sans
parcours/copie de géométrie. Le contrôle mesuré passe de 2 192 à 1 632 octets par
plan sur Windows/Linux x64. Les contextes/registres inutiles ne sont plus retenus
par la demande ; leur mémoire partagée n'est pas incluse dans cette différence.
Ni un gain CPU, ni une baisse de RSS, ni une borne sur le heap JVM n'en sont déduits.

Alternatives écartées : conserver tout le contexte, créer une demande fictive pour
un plan régional ou recopier ses captures. Sources indépendantes :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(scopes/références), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(politiques de propriété) et [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie native). Le code effectif du kernel définit les captures requises ;
ces sources ne les prouvent pas à sa place. [Validation ciblée](build.md#jni-minimal-plan-captures).
JNI12/C25 inchangé : disposition interne du peer, aucune signature native modifiée.
La création régionale JNI, les façades complètes et le retrait C/FFM restent ouverts.

<a id="jni-regional-plan"></a>
## Fenêtres et transferts régionaux sur les plans JNI

T172/P46, U03/U04/U05/U07/U14/U25. NativeRegionalWorld possède uniquement le
monde et son upstream PMR agrégé ; les plans partagent l'interface native exacte
par alias shared_ptr. Fermer le handle du monde ne détruit pas les racines encore
retenues par les plans. Deux wrappers autour d'un même objet hôte ne constituent
pas cette identité native commune. Le profil et le registre de recherche sont
les vrais snapshots existants, sans demande/profil de recherche artificiel.

RegionalAnchor/RegionalPort/RegionalRequest et leurs lecteurs dérivent des trois
records de regional_movement.h dans le générateur controls existant. La sélection
et les règles JVM sont explicites : uint64 préservé, modèle capturé par son vrai
owner, références/scopes/fermeture contrôlés. Aucun champ de ces records n'est
ressaisi en Java. Les callbacks, limites techniques et entrées JNI conventionnelles
restent propres au backend Java ; ceci ne prétend pas générer tout le SDK ni
fournir un backend Rust. Aucun nouveau générateur par famille.

Le Provider synchrone utilise QueryScope/NativeQueryContext et le grant cumulé.
Son résultat capture MovementSource et catalogue via le même adaptateur que les
contextes ordinaires. Dans une fenêtre, cet adaptateur est allocate_shared sous
le quota de chargement : son contrôle et bloc partagé comptent réellement dans
le PMR régional. Les données hôtes et modèles déjà possédés restent partagés.
Les refus work/scratch ignorés restent latched ; une allocation native refusée
renvoie memoryLimit/allocationFailure, une véritable exception Java conserve sa
cause. NavigationBuilder::buildRegional effectue les contrôles de profil, source,
monde, coordonnées et physique existants, sans reprise ni admission implicite.

Chaque plan conserve son quota, sous l'upstream agrégé du monde régional.
NativePlan.stageRegional déplace la vraie séquence/fenêtre vers l'autorité déjà
admise. Deux références bornées aux quotas des séquences courante/stagée gardent
leurs allocateurs après fermeture des plans successeurs. Aucun ancien plan ou
graphe n'est conservé dans une chaîne. Avant un nouveau stage, seuls les quotas
à résidence nulle sont retirés ; les handles consommés doivent donc fermer.
Le plan initial garde son grant d'exécution ; un budget de préparation successeur
ne le renouvelle pas. Refus et reçu inconnu ne libèrent aucune autorité présumée.

Setup/transfert des références et balayage de deux slots : O(1) temps/espace,
hors calcul natif, appels hôtes, VM, allocations et destruction des captures.
Le contrôle publié du plan vaut maintenant 1 688 octets sur les deux OS x64,
contre 1 632 avant ajout des protections de transfert (+56). Il inclut l'objet
quota séparé, exclut les blocs shared_ptr/allocateur/JVM et ne mesure pas le RSS.
Les pics PMR du corpus glissant sont [mesurés séparément](build.md#jni-regional-plan).

Une frontière canonique continue avec son permis via propose. Si l'observation
diffère du début préparé tout en restant dans l'enveloppe native admise,
proposeRegionalContinuation exige un permis renouvelé distinct et reprépare depuis
l'état observé. Le binding ne réutilise pas silencieusement un permis et ne
reprojette pas le corps sur l'ancre. Le host vérifie les révisions et permis avant
les effets, puis les échoe dans les reçus ; un identifiant seul ne prouve pas cette
transaction physique. Le banc emploie un hôte déterministe, pas un serveur réel.

Alternatives écartées : tableaux C25 recopiés, seconde exécution, monde reconstruit
par plan, chaîne de plans gardés en vie ou allocateur de successeur détruit après
transfert. Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/threads/exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(politiques de propriété/conversion) et [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie). [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
fonde la lecture des déclarations, sans déduire l'autorité depuis les types.
Les contrats physiques restent ceux du kernel, ces sources ne qualifient pas RGN.
Le JoinedMovementSource réserve deux bits de tag : ses IDs locaux d'état/action
restent sous 2^62. Le codec préserve les bits entrants ; un dépassement est refusé
nativement avant le chargement, sans troncature ni remapping silencieux.

JNI13/C25 protège les nouvelles entrées. Ce lot fournit chargement local/deux
régions, transfert, résidence, frontière et renouvellement sur NativePlan.
La route abstraite/réparation et ses métadonnées de destination pour regionalStop,
la coordination publique, les façades complètes/profils/contextes/DSL et le retrait
des derniers consommateurs C/FFM restent requis. Aucun terminal vide ne les remplace.


<a id="jni-common-execution"></a>
## Opérations JNI communes d'exécution

T172/P46, JNI14/C25. Les huit opérations de NativeExecution.Owner (lecture,
proposition, reçu, interruption, pending, sampling, engagement, arrêt) utilisent
huit entrées communes au lieu de 24 copies dans plan/session/steering. Les noms
des unités restantes suivent leur responsabilité : plan/admission.cpp,
session/admission.cpp, steering/owner.cpp. Les propositions avec évitement
réutilisent le même accès typé.

Le dispatch emprunte seulement PlanPeer, SessionPeer ou steering_execution::Peer.
NavigationSession conserve ses méthodes et settled ; les slots directs délèguent
au MovementExecution existant. Aucun nouveau propriétaire, table de handles,
permission ou grant. Le scope de pile adapte NativeOwner.enter/leave, préserve
l'exception Java pendante au nettoyage, puis expire avant le retour JNI. Thread,
fermeture et réentrance sont contrôlés, y compris checkOpen durant les callbacks.
Les contrôles de conversion et les opérations qui consomment begin restent aux
mêmes frontières. L'admission, le suivi, les continuations et la destruction
restent chez leurs propriétaires.

Trois types fixes : temps et pile O(1) pour le choix natif, sans allocation ni
mémoire native retenue par le dispatch. Les recherches de classes/méthodes JNI,
références locales et coûts JVM, conversions, callbacks et algorithmes sont
exclus de cette borne. Ce lot ne revendique aucun gain CPU mesuré. Alternatives :
garder les trois copies ou créer une autorité universelle ; elles augmentent la
maintenance ou ajoutent un état inutile. Cette mutualisation ne remplace pas la
génération depuis les déclarations C++ ni ne fournit un backend Rust.

Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads et exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et propriété) et [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie). Le découpage reprend la séparation observée dans
[RFUI](#rfui-binding-review), sans recopier ses pointeurs publics. JNI14 refuse
les classes JNI13 et réciproquement ; C25 reste temporairement présent.
[Qualification ciblée](build.md#jni-common-execution). La façade publique complète,
les profils/DSL et le retrait C/FFM restent requis par P46.


<a id="jni-applied-peer-conversion"></a>
## Peers appliqués et conversion coordonnée sous grant explicite

T172/P46, JNI15/C25. Le permis public PhaseCoordination désigne des autorités
appliquées et possède ses propres limites de conversion. Le raccord natif ne
peut donc pas reconstruire une autorité depuis Info, imposer un snapshot détenu
par Java ou dépenser silencieusement le grant physique à sa place.

NativeAvoidance.Commitment réutilise un EngagementSource technique : un
NativeEngagement scellé ou un NativeExecution.Owner réel. Les types concrets sont
vérifiés nativement ; implémenter ce marqueur ne crée aucune capacité. Le même
accès typé emprunte plan/session/steering et capture leur engagement natif courant,
sous leurs contrôles de thread, fermeture et réentrance. Un peer avec une commande
pending n'a pas d'engagement disponible : la proposition refuse STALE, même si un
ancien snapshot demeure disponible. Les modèles restent partagés, sans nouveau
peer JNI, table, grant physique ou autorité. Les références et captures temporaires
expirent avec l'appel ; la vérification du permis reste dans le kernel existant.

La surcharge coordonnée prenant PhaseCoordination.Limits utilise un WorkBudget
et un PMR temporaires séparés. Les contrôles physiques continuent à consommer le
grant initial du propriétaire. maximumBytes borne les allocations de conversion ;
maximumWireBytes borne la représentation native d'entrée existante, métadonnées
fixes incluses, sans wire C25 alloué. Le plafond maximumInputBytes et les limites
de peers/branches d'origine restent applicables. VM/références JNI, modèles partagés,
contrôles de pile et allocations hôtes sont exclus du compteur PMR. Les anciennes
surcharges gardent leur consommation du grant physique ; aucun renouvellement
implicite n'est ajouté.

Attempt publie conversionWork et conversionPeakBytes réels, distincts du résultat
physique. Le compteur est scellé avant le calcul physique, même quand le budget
historique est partagé ; sur refus de conversion il conserve le préfixe visité.
Un échec préalable au compteur publie zéro visite/allocation de conversion. Une
exception Java reste une exception, avec les règles de cause existantes. Pour P
peers et B branches, conversion O(P+B) et mémoire native temporaire O(P+B), sans
résidence ajoutée après l'appel ; vérifications du kernel/cohérence, callbacks,
VM et modèles partagés exclus de ces bornes. Aucun gain CPU n'est revendiqué.

Alternatives : copier les programmes/modèles, fabriquer des snapshots Java,
ajouter un propriétaire universel ou confondre les deux grants ; elles ajoutent
un état ou changent le contrat des permis. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, exceptions, threads), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et politiques de propriété) et [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie des objets/emprunts). [Qualification](build.md#jni-applied-peer-conversion).
Le raccord de la vue publique complète, l'extraction des peers publics, les permis
physiques et les métadonnées régionales restent à terminer dans P46 ; ce lot
interne ne bascule pas une fabrique isolée et ne clôture pas le jalon.

Le [raccord JNI81 des secours publics](build.md#jni-public-contingency) réutilise
la même conversion et le même propriétaire. La preuve hôte nomme la révision de
la branche ou de la fenêtre. Le lecteur valide le vrai pair appliqué et emprunte
ses descripteurs de secours pendant la proposition. La protection conserve les
métadonnées de la phase jusqu'au reçu qui règle ses effets.

<a id="jni-regional-guide"></a>
## Guide régional natif et destination d'arrêt authentique

T172/P46, JNI16/C25, U05/U07/U08/U25. La vue publique d'exécution doit restituer
la destination abstraite d'origine après un arrêt régional. Une ancre locale
ne suffit pas : elle ne représente ni la topologie ni le but du parcours entier.
NativeRegionalGuide capture donc une fois le chemin FOUND de la vraie recherche
statique, sous le grant de celle-ci et des plafonds explicites de payload, contrôle
et callbacks. L'identité exacte de la source Java est requise en plus de sa
révision. Une query non résolue, une source étrangère ou une révision changée
refuse la capture ; aucun état ou terminal n'est déduit d'une liste fournie par Java.

Le guide possède son chemin PMR immuable, le rapport d'origine et les callbacks
de topologie. Il ne conserve ni query, registre, graphe copié, ni nouveau grant.
Pour N pas, capture O(N) en temps et mémoire native retenue ; la copie consomme
le grant original. Chaque raffinement emprunte ensuite le même span en O(1),
puis appelle resolveRegionalStep et le builder physique existants. Résolution,
lookup et chargement consomment le même grant du plan. Cette borne O(1) exclut
les calculs du kernel, callbacks et chargements : elle décrit seulement l'emprunt
du chemin, sans promesse de raffinement complet en temps constant.

NativeRegionalWorld réutilise son unique préparation pour fenêtre directe ou
pas issu du guide. Il vérifie encore la révision après le chargement hôte avant
publication. Le plan copie seulement deux scalaires authentiques, identité de
topologie et état terminal, dans une option : +24 octets de contrôle sur les deux
ABI x64 mesurées. regionalStop exige un arrêt réellement appliqué, pas une demande
d'interruption. Stager un successeur ne remplace pas la destination d'origine.
Le query peut fermer après capture et le guide après préparation ; ces fermetures
n'invalident pas le plan. Une fenêtre directe garde l'absence réelle de destination.

Le prêt de recherche reste privé et synchrone dans raw/detail/path.h ; raw ne
dépend pas du régional. OwnerScope, extrait du dispatch d'exécution dans support,
réutilise enter/leave et préserve l'exception pending pendant le cleanup. Aucune
nouvelle table, autorité ou règle de fermeture. Les résultats de lookup sont
générés depuis RegionalRouteAnchor/RegionalRouteLink par controls existant ;
aucun inventaire de champs parallèle ni nouveau frontend.

Alternatives écartées : recopier une liste Java par fenêtre, inventer un but
depuis l'ancre, retenir tous les plans successifs ou emprunter un pointeur C25.
Les limites PMR excluent VM, allocations hôtes, contrôles fixes et métadonnées
d'allocateur ; aucun gain CPU ou borne RSS n'est revendiqué. La capture actuelle
porte sur une recherche statique FOUND, pas sur une mutation incrémentale implicite.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et propriété), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durées de vie des objets et emprunts).
[Qualification ciblée](build.md#jni-regional-guide). Vue publique complète,
route/réparation publique, profils/contextes/DSL et retrait C/FFM restent dans P46.

<a id="jni-public-smoothing-registry"></a>
## Contrat public de registre de smoothing sur JNI

T172/P46, JNI17/C25, U05/U07/U25. La vue MovementExecution doit consommer un
NavigationPlan public authentique pour stageRegional. Ce propriétaire public
doit aussi conserver toutes ses opérations de smoothing : un registre public
ne peut pas rester un handle C25 injecté dans une transaction JNI.

BoundSmoothingRegistry implémente le contrat SmoothingRegistry entier,
create/add/inspect/close, autour de l'unique NativeSmoothingRegistry existant.
Les surcharges de plan/session empruntent ce propriétaire réel. Elles ne copient
ni entrées ni callbacks et n'installent pas un second registre. Un registre
étranger, notamment C25, est refusé avant publication. Thread, fermeture et
réentrance réutilisent NativeOwner et Call ; les diagnostics publics de thread
et réentrance sont RegistryException avec leurs statuts exacts. Une fermeture
réentrante conserve l'owner ; close reste idempotent après une fermeture réussie.

La taille du contrôle fixe vient directement de sizeof(RegistryPeer), sans
création préalable, refus exploratoire ou retry avec un grant agrandi. Les
plafonds et crédits publics vont inchangés au registre natif. Rapports publics :
compteurs réels d'entrées, clés, octets logiques et crédits cumulés ; wireBytes
mesure ici le pic réel du payload de conversion JNI de l'appel. Aucun wire C25
n'est alloué : ce champ n'est pas une taille fictive d'anciens records. Contrôles
fixes, VM/hôte et métadonnées d'allocateur restent exclus de ce pic.

L'adaptation ajoute O(1) temps/état Java hors appels natifs, sans nouvelle mémoire
native retenue, copie de registre ou liste de stubs. Création native, lookup des
clés, conversion UTF-8, calcul des passes, callbacks et coûts JVM sont exclus de
cette borne. Pas de gain CPU revendiqué. Les essais utilisent les mêmes plans/
sessions physiques, dont leurs passes intégrées et custom, puis l'exécution réelle.

Alternatives écartées : un pointeur C25 universel, reconstruire les callbacks à
chaque plan, élargir implicitement les limites ou basculer seulement la fabrique
publique alors que ses consommateurs C25 n'ont pas migré. Cette fabrique reste
donc explicitement à raccorder avec les autres propriétaires publics. Le nouvel
adaptateur est consommé et qualifié via l'interface publique entière ; cela ne
qualifie pas encore le propriétaire NavigationPlan public ni la vue d'exécution.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et règles de propriété), [ISO basic.life](https://eel.is/c++draft/basic.life)
(emprunt et destruction des objets).
[Qualification et limites](build.md#jni-public-smoothing-registry).

<a id="jni-smoothing-forms"></a>
## Smoothing intégré, hôte direct et rapports publics sur les mêmes owners

T172/P46, JNI18/C25, U05/U07/U25. Le contrat public NavigationPlan contient
smooth(input), smooth(input, host) et smoothWithRegistry. Les owners JNI ne
couvraient que cette dernière forme. Ils délèguent maintenant les trois au même
compilateur et aux mêmes captures physiques, sans créer un registre Java
temporaire ni réécrire les passes. NativeSession réutilise exactement ce raccord.

Le chemin sans registre construit le registre intégré local du kernel. Avec un
callback, il ajoute uniquement l'entrée technique hostSmoothingKey du catalogue
de binding existant ; aucune nouvelle clé de production en Java. Le callback est
emprunté pendant cet appel et ses scopes réutilisent le mécanisme des passes
existantes. Le chemin intégré n'invente jamais le fournisseur HOST : son absence
reste UNSUPPORTED lorsqu'un profil le demande. Une source personnalisée autre que
cette entrée exige toujours le registre explicitement sélectionné.

Lecture des permissions, IDs, révisions, checks physiques, plafond PMR et grant
de lissage restent communs. Le registre local est créé après conversion des
permissions. Aucun grant de setup supplémentaire, retry ou augmentation implicite.
Pour R entrées intégrées du catalogue fixe et au plus une entrée HOST, création
O(R log R), mémoire native temporaire O(R + octets des clés), indépendamment du
nombre de phases. Ces contrôles et allocations de registre, coûts VM/hôte et
métadonnées d'allocateur ne sont pas comptés comme payload PMR des permissions.
Un registre explicite réutilise son setup ; aucun gain CPU ou RSS n'est annoncé.

SmoothingValues projette les huit champs publics depuis les vrais résultats,
sans owner ni état conservé : O(1) temps/valeur copiée hors calculs natifs/JVM.
outputBytes est la résidence de la séquence publiée, distincte du wire, du pic de
conversion et de la mémoire du registre. Le statut de mouvement est conservé si
le problème de navigation est absent ; une cause callback reste l'objet Throwable
d'origine dans l'exception publique. Ni publication ni refus ne sont reconstruits
depuis une supposition Java.

Alternatives écartées : fabrique temporaire Java consommant un nouveau grant,
registre personnalisé modifié implicitement, clé HOST recopiée, ou rapport public
fabriqué à partir des paramètres d'entrée. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(politiques de proxies et propriété) et [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée des objets/emprunts).
[Qualification](build.md#jni-smoothing-forms). Ce raccord ferme les formes de
smoothing requises par les owners JNI ; il ne rend pas NavigationPlan public,
la vue MovementExecution, les fabriques/profils/contextes/DSL ou le retrait C/FFM
complets.

<a id="jni-public-following-inputs"></a>
## Guide authentique et observations publiques de suivi

T172/P46, JNI19/C25, U05/U07/U08/U25. Les plans et sessions exposent maintenant
followingGuide depuis leur configuration et leur séquence réelles. Révision et
nombre de phases viennent de cette séquence, l'épisode du rapport incrémental ;
un plan statique a l'épisode structurel zéro. Sans configuration de suivi ou après
transfert de la séquence, le guide est absent. Lecture O(1), sans chemin copié,
nouveau grant ou autorité. Un guide copié reste une donnée, jamais un permis.

NativeFollowing.Input accepte les permissions publiques et leur guide complet.
Avant admission, le raccord compare révision, épisode et nombre de phases à
l'owner courant. Un guide fabriqué/obsolète refuse STALE ; les entrées avancées
antérieures conservent leur protocole. Les deux sources d'observations, avancée
et publique, sont exclusives et la source publique exige un profil de programme.
Les formes nulles ou étrangères ne fabriquent aucune capacité native.

En l'absence de registre choisi, le vrai SteeringRegistry intégré est alloué par
allocate_shared dans le PMR retenu de l'owner, puis conservé par sa politique.
Aucun peer Java, registre custom recopié ou grant de setup supplémentaire. Pour
R stratégies intégrées, setup O(R log R), stockage O(R + octets des clés), hors
taille du graphe. Le contrôle partagé est sous quota retenu ; allocations internes
de map/fonctions, métadonnées d'allocateur et VM restent distinctes des compteurs
PMR. Le registre possède un état mutable de réentrance : le défaut reste possédé
par cette politique, sans singleton global/TLS de carrier. Un registre explicite
peut réutiliser son setup selon son contrat de partage et de thread existant.
Ces coûts ne sont pas annoncés nuls ou optimaux ; aucun gain CPU/RSS revendiqué.

PathFollowing.ProgramSource utilise les callbacks publics originaux, conservés
par l'owner natif. Sa limite d'observation et celle du terminal s'appliquent toutes
deux, par leur minimum. Seule la recette sélectionnée est empruntée. Le rôle
RecipeView auparavant local à ChoiceSource est partagé dans steering/detail ;
QueryScope et NativeChoiceCallbacks.Acquisition gardent l'identité, le thread,
l'expiration, la copie unique et le refus latched. Aucun second token/directory,
snapshot de toutes les branches ou automate Java de sélection.

Avant recipe(), métadonnées fixes O(1) et aucune copie de clé ; à la première
demande, O(K) travail/copie pour les K octets des six rôles sélectionnés, puis
valeur mise en cache dans ce seul scope. Un refus de snapshot reste effectif si
le callback l'intercepte ; le retour nul technique d'un refus reconnu n'est pas
pris pour une allocation échouée. Les observations de corps/source/version/epoch
restent validées par le kernel avant commande. Les sources avancées conservent
leur snapshot anticipé avec settings et leur quota antérieur. Aucun nouveau
solveur, copier de trajectoire ou définition de steering Java.

Alternatives écartées : registre Java temporaire, cache global mutable, guide ou
épisode inventé, copie anticipée de recette publique, identité de prêt concurrente.
Sources indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies, propriété et callbacks), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée des objets et des emprunts).
[Qualification](build.md#jni-public-following-inputs). Ce raccord est une dépendance
du plan public complet ; vue MovementExecution, choix/registre publics de steering,
profils/contextes/DSL, route/réparation et retrait C/FFM restent dans P46.

<a id="jni-common-regional-execution"></a>
## Exécution JNI : opérations régionales et sampling communs

La vue MovementExecution publique exige les opérations régionales aussi bien que
commandes, reçus et captures. Les cinq entrées auparavant privées à NativePlan
sont déplacées vers NativeExecution.Owner et le dispatch typé existant. Le plan
hérite de ces méthodes ; leurs anciennes déclarations et exportations JNI sont
retirées ensemble. JNI20 refuse les anciennes bibliothèques/classes avant usage.
Il n'y a ni nouvelle identité d'autorité, ni table de handles, ni automate Java.

Les plans conservent leurs vrais compteurs, frontière, continuation et provenance
de destination. Les phases interrogent leur MovementExecution effectif ; le
staging d'une phase locale est refusé par le kernel en laissant le successeur
intact. Les sessions n'exposent pas de fenêtre transférable dans leur contrat
C++ : résidence/frontière/stage/continuation gardent le refus INVALID du rôle
public précédent. Session et phase n'inventent pas de destination abstraite à
partir d'un arrêt physique. Les fonctions ne deviennent pas des terminaux factices.

Un transfert emprunte aussi le successeur via son NativeOwner réel. Les deux
allocateurs possibles, courant et staged, restent protégés après fermeture du
plan consommé ; le slot d'exécution est détruit avant ces racines. Le contrôle
fixe du peer de phase comprend maintenant ces deux shared_ptr et reste compté
par sizeof dans son plafond d'ouverture. Le balayage et le dispatch sont O(1),
sans parcours de graphe, copie de plan ni renouvellement de budget. Ces bornes
n'incluent pas le travail du kernel, les captures partagées, l'allocateur ou la VM.

Owner.maximumSamplingBytes lit la configuration native effective, y compris
SteeringConfiguration autonome. Aucun réglage Java ne remplace ce plafond ; le
sampling conserve son grant hôte distinct. Alternatives écartées : dispatch Java
par rôle, cache d'autorité, plafond reconstruit et seconde gestion des emprunts.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.3/Java.html),
[ISO basic.life](https://eel.is/c++draft/basic.life).
[Qualification ciblée](build.md#jni-common-regional-execution).
Ce raccord est requis par la vue publique entière ; il ne bascule pas seul ses
fabriques, les choix/profils/DSL ou les consommateurs C/FFM restants.

<a id="jni-public-plan-execution"></a>
## Vues publiques de plan et d'exécution JNI

BoundPlan implémente NavigationPlan sur les vrais plans statiques/régionaux.
BoundExecution implémente MovementExecution sur NativeExecution.Owner, commun
aux plans, sessions et phases. La vue n'a ni autorité, grant, fermeture propre
ou automate Java. Elle réutilise les commandes, reçus, sampling et captures
BoundEngagement/BoundStop. Les faits de préparation copiés survivent au transfert ;
l'adoption interne précède ce transfert pour ne pas inventer les faits manquants.
Le rapport générique reste absent pour ces terminaux search/régionaux ; le terminal
de préparation générique reste à migrer.

Le plan utilise les trois formes de smoothing, guide/suivi et registre explicite
ou intégré. Le sampling lit le plafond configuré natif et garde son grant hôte.
Le stage READY ferme le successeur consommé après transfert ; les allocateurs
restent protégés par l'autorité. La continuation régionale demeure explicite,
depuis l'observation réelle de l'hôte.

NativePopulation satisfait directement AvoidanceSnapshot. Les peers publics
désignent leurs véritables owners appliqués. Deux AbstractList empruntent le même
input immuable : O(1) stockage Java, conversion native O(P) pour P peers après
préflight sous quotas. Accès à la liste hôte, VM et travail physique restent des
coûts séparés. Aucune preuve n'est reconstruite depuis ses valeurs.

BoundSteeringRegistry adapte le registre existant. Son lecteur commun borne le
payload logique, les clés, le PMR et le work séparément. Le champ historique
wireBytes de l'évaluation publique décrit le payload natif visité, sans wire C25
ou taille JVM inventés. La révision déclarée de l'entrée est vérifiée non nulle
en C++ puis publiée comme métadonnée de préférence ; elle n'accorde aucune
capacité physique. Les Issue viennent du catalogue C++ existant.

Pour l'évaluation publique, planeResponse/rendezvousResponse viennent de la seule
composition sélectionnée ; spring et les autres réglages viennent de l'entrée.
maximumTerms borne cette composition, tandis que les choix immuables sont bornés
à la création du programme. Sélection et conversion restent sous work/input/PMR.
Les consommateurs physiques/profils conservent requireCompatible. L'accès typé
NativeChoice.Binding exige toujours un vrai NativeChoice ; les façades publiques
de choix restent à migrer. Aucune fabrique globale ne bascule isolément.

Alternatives écartées : autorité Java, copie anticipée des branches/peers, mélange
input/PMR/RSS, révision reconstruite depuis un profil absent, fallback silencieux
vers les intégrés. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[ISO basic.life](https://eel.is/c++draft/basic.life).
[Qualification ciblée](build.md#jni-public-plan-execution).
Fabriques, choix/phases, plans génériques/sessions complets, profils/contextes/DSL,
route/réparation et retrait C/FFM restent dans P46 ; ces vues ne livrent pas le SDK.

<a id="jni-profile-choice-phase"></a>
## Captures du profil et préparation physique commune — T172 P46 (JNI24/C25)

U03/U04/U07/U25 : un choix capturé dans un profil doit rester composable et
préparer des mouvements réels après fermeture des entrées. NativeProfile expose
maintenant ses captures avec les contrats SteeringChoice/Recipe/Program et accepte
ProfileRequest pour préparer BoundPhase. Il reste un owner interne : la façade
NavigationProfile entière, ses fabriques, contextes, demandes, plans/sessions et
DSL ne sont pas encore basculés. Aucune méthode factice ne remplace leur migration.

BoundChoices adopte le véritable NativeChoice nouvellement capturé. L'inspection
native copie les métadonnées sous ses caps ; leur conversion en valeurs Java est
itérative, sans sélection de garde ni reconstruction du propriétaire. Pour N
noeuds et C choix : O(N+C) temps, O(N) références temporaires et O(N+C) valeurs
retenues, sans récursion. Un crédit par noeud et deux par choix sont réservés dans
le même plafond que l'inspection avant la conversion. Copie native, clés, JVM et
sélection physique sont distinctes. Un refus ferme le nouveau handle capturé.
Les racines natives ont leur propre indice comme parent ; cette représentation
est contrôlée, avec limites de sous-arbres et profondeur.

Le rapport historique du choix capturé ne représente pas une nouvelle création :
ses phases mémoire non rapportées restent indiquées par la convention existante
du SDK. keyBytes provient de la propriété native de la recette ; Read.work compte
séparément inspection et conversion. Share et préparation utilisent les vrais
owners, même après fermeture du profil d'origine. Aucun registre temporaire,
pointeur C25, interpréteur Java ou exigence de garder les choix initiaux ouverts.

BoundPhase prépare le modèle explicitement sélectionné dans la configuration C++
du profil. L'owner natif fournit les plafonds de contrôle, sampling et scratch ;
leur somme avec la conversion est vérifiée en O(1), sans copie de tables ou
nouveau grant physique. Un dépassement représentable refuse avant callback. La
vue d'exécution, les reçus, les frontières et la continuation réutilisent
l'autorité existante. Les populations ORCA sont les captures natives existantes.
Le rôle public Host garde ses capacités actuelles ; le coasting avancé du rôle
JNI brut n'est pas déclaré implicitement disponible par cette adaptation.

Alternatives écartées : profil public partiel avec UNSUPPORTED de remplacement,
reconstruction depuis l'inspection, récursion sur des gardes hôtes profonds,
nouvelle autorité par phase ou relèvement implicite des quotas. Ces décisions
appliquent la [frontière RFUI](#rfui-binding-review), avec les détails de référence
JVM dans le backend et le comportement dans le kernel. Sources indépendantes :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[ISO basic.life](https://eel.is/c++draft/basic.life).
[Résultats et limites ciblés](build.md#jni-profile-choice-phase).

<a id="jni-public-session"></a>
## Session publique et mondes communs de requête — T172 P46 (JNI25/C25)

U03/U04/U07/U25 : le profil public a besoin d'une session entière, pas seulement
d'une vue d'exécution. BoundSession implémente NavigationSession sur NativeSession
avec BoundExecution comme unique vue de l'autorité existante. Les fabriques de
profils/contextes/demandes et le DSL restent à basculer ensemble. Cette classe
interne adoptée ne constitue pas une nouvelle entrée publique globalement migrée.

RequestWorld adapte AgentPlanRequest.World aux callbacks JNI et reste l'instance
réellement capturée par la demande. Monde live et snapshot de planning sont deux
objets distincts. Une publication ne change que la révision live, en O(1), sur
identité constante et version strictement croissante. Une réparation capture le
nouveau snapshot, son validator et sa pose ; le propriétaire C++ le conserve
seulement si la mutation est engagée. Aucun snapshot déduit de la pose courante.

Le validator reçoit les vraies bornes continues et, pour WithTrajectory, le scope
natif. Ses crédits supplémentaires sont débités de ce scope ; une erreur de
query ne peut être transformée en succès par le retour du callback. Le rôle
orienté existe seulement si Binding le fournit : observation, endpoint guidé,
preuve continue, frame et pose utilisent les mêmes requêtes natives. WorldValues
centralise ces traductions avec PhaseWorld, sans copie de trajectoire, nouveau
scope ou calcul de steering Java. Le plafond historique maximumWireBytes du
Binding désigne le wire C25 : ce wire n'est pas construit ici. Il ne mesure pas
la JVM, les callbacks hôtes ou les contrôles natifs fixes ; aucune taille C25
fictive n'est facturée comme mémoire JNI. Les grants et PMR natifs restent actifs.

Les enveloppes de mutation contrôlent source/graphe/demande et épisode depuis les
faits natifs courants ; aucun automate de réparation ou cache d'autorité Java.
L'identité de source différente exige un restart, les révisions périmées refusent
et les capacités de pose du snapshot ne changent pas pendant une réparation.
L'algorithme natif décide du commit, des capacités de changement de départ et de
la reprise après un arrêt réellement confirmé. Close conserve son refus natif
quand le corps reste possédé ou qu'un effet attend son règlement.

Pour N IDs modifiés, staging et batch trié/dédupliqué partagent inputBytes. Le
coût de conversion et du builder existant est débité en préfixe du même grant
logique de mutation. MutationLimits.consumed conserve ce préfixe dans WorkBudget,
avec sa limite d'origine ; le rapport d'opération ajoute les crédits de mutation
au préfixe déjà consommé. Pas de reset après conversion, retry ou budget accru.
L'admission lit ce même préfixe lorsqu'elle reçoit MutationLimits ; un budget
déjà dépensé reste dépensé dans toutes les opérations qui utilisent ce type.
Le tri/dédupliquage reste dans le builder C++ généré existant.

Pour P étapes, les copies de chemin écrivent O(P) valeurs après succès complet,
avec O(P) données temporaires bornées par la capacité du tableau et le plafond
partagé transfert/scratch. sizeof(SearchPathStep) est lu en C++, sans layout C25
recopié. Les tableaux restent intacts sur refus. VM/métadonnées et travail du
solveur sont distincts de ce cap. La séquence inspectée peut rester un diagnostic
historique après transfert ; elle n'accorde ni admission ni propriété du mouvement.
Smoothing garde l'épisode et les trois formes intégré/hôte/registre ; le suivi
réemploie ExecutionValues.following, désormais commun au plan et à la session.

Alternatives écartées : session publique partielle, copie d'automate en Java,
nouvelle autorité par admission, budget renouvelé après conversion, chemin écrit
partiellement ou refus affaibli pour une fixture. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads et exceptions), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et ownership), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie). Les quotas sont les exigences de RGN, pas une garantie de ces
sources. [Preuves et limites ciblées](build.md#jni-public-session).

<a id="jni-public-profile-request"></a>
## NavigationRequest et rapports fixes de profil — T172 P46 (JNI26/C25)

U04/U07/U25 : NativeProfile.request accepte NavigationRequest et ses Limits, puis
réutilise le même résolveur natif avec search/path, révision de demande et révision
de repair. ProfileRequests ne choisit aucune capacité ni priorité. Les demandes
de mouvements/sections, la façade NavigationProfile entière et ses fabriques/DSL
restent à raccorder ; ce consommateur ne constitue pas leur bascule globale.

Cette entrée ne contient que des scalaires. Sa conversion est O(1), sans backing
de clé/table/garde/poids ; les quotas de nouvelle conversion et de nouvelles
tables sont donc zéro. Les cardinalités héritées et le grant de résolution
explicite restent vérifiés par le kernel. Le contrôle fixe du child vient des
contrôles C++ publiés ; les coûts JVM/allocateur sont distincts, sans taille C25
ou budget accru. L'absence d'un champ conserve l'héritage ; zéro reste une valeur.

navigationConfiguration lit directement les valeurs/provenances et statistiques
de partage du snapshot natif en O(1), indépendamment des tailles des tables, clés,
gardes ou poids. Ce rapport fixe n'appelle pas l'inspection variable et n'accorde
aucun grant physique. Il retourne des valeurs possédées Java : Search, révisions,
origines et compteurs natifs, sans owner reconstruit ni modèle copié. L'absence de
repair est Optional.empty ; un rapport fixe ne prétend pas mesurer la mémoire JVM.
Le rapport de demande retient le travail natif de résolution. Si la publication
Java échoue, le nouveau child est fermé avant sortie ; aucun profil partiel.

Les refus de permissions, de révisions et de demande-sur-demande restent natifs.
Les racines source-managed ne reçoivent pas de politique de mouvements sans
sélection : le banc respecte cette contrainte existante au lieu de la relâcher.
Les rapports et le child ont des durées de vie indépendantes du parent, et une
phase déjà préparée conserve sa configuration après fermeture des deux profils.

Alternatives écartées : déduire les flags de partage du nombre d'entrées, copier
le catalogue pour un rapport fixe, recoder le résolveur en Java, faux UNSUPPORTED
ou héritage silencieux d'une demande déjà dérivée. Sources indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[ISO basic.life](https://eel.is/c++draft/basic.life).
[Qualification ciblée](build.md#jni-public-profile-request). JNI26 désigne la
génération Java ; le contrat C encore consommé reste C25.

<a id="jni-public-movement-request"></a>
## MovementRequest dans le résolveur de profils — T172 P46 (JNI27/C25)

U03/U04/U07/U25 : NativeProfile.request reçoit les données publiques MovementRequest
avec NavigationRequest. Il appelle le résolveur de son vrai profil, sans créer de
catalogue ou de sélection intermédiaire et sans reconstruire les modèles depuis
leur inspection. Cette tranche ne bascule pas encore NavigationProfile et ses
fabriques publiques : les surcharges de sections et la fermeture des contextes,
demandes et DSL restent dans P46.

Le décodeur OverrideInput/readOverride est commun à la sélection de catalogue et
aux demandes. Seul le chemin catalogue peut lui fournir un DefinitionReader ;
une demande reçoit exclusivement sélection, objectif et génération. Le kernel
vérifie permissions, révisions, sélection de départ et restrictions physiques.
Une sélection absente conserve l'héritage ; une liste explicitement vide retire
les mouvements. Le plafond d'entrées borne séparément sélection et patches ; les
durées et octets de clés partagent leurs plafonds agrégés.

Pour S clés, P patches, K octets UTF-8 et D durées, la conversion demande
O(S+P+K+D) travail et stockage temporaire sous PMR, avec O(1) références locales
JNI par élément. Les vues ne survivent pas à la résolution synchrone. La lecture
des chaînes compte aussi les unités UTF-16 ; le coût du résolveur, des callbacks,
de la VM et des métadonnées d'allocateur est distinct. Les frames capturent la
première exception avant leur retrait ; les types effacés sont vérifiés avant
les opérations JNI qui exigent un type précis.

Conversion et résolution débitent le même grant. Le minimum inputBytes/wireBytes
borne ici le scratch natif de conversion ; aucun wire C25 n'est construit et ce
plafond ne prétend pas mesurer le tas Java. movementBytes borne les nouvelles
tables, sans facturer une seconde fois les tables héritées. Les contrôles fixes
du profil restent séparés. Les plafonds ne sont ni renouvelés ni augmentés.

ProfileRequests réutilise la publication commune : un échec de conversion du
résultat ferme le child avant sortie. Les rapports NavigationRequest et
MovementRequest viennent des configurations et statistiques natives fixes,
sans parcours des tables. movementConfiguration est O(1), retourne des valeurs
copiées et conserve l'absence de repair. Un refus ne publie aucune configuration
partielle. Sans statistiques de tables publiées par le résultat natif, les champs
correspondants restent zéro selon le contrat existant ; ce n'est pas une mesure
des allocations temporaires abandonnées ou de la mémoire JVM.

Alternatives écartées : deuxième parseur de patches, résolution Java, catalogue
reconstruit, nouveaux modèles physiques ou génération d'un nouveau backend pour
ce seul consommateur. Le décodeur reste propre à JNI ; il n'est pas présenté
comme un contrat utilisable directement par Rust. Sources indépendantes :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, exceptions, types et threads),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(projections et politiques de propriété),
[ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie du backing et des objets).
[Qualification et limites](build.md#jni-public-movement-request).

<a id="jni-public-sections-request"></a>
## NavigationSections et rapports complets — T172 P46 (JNI28/C25)

U03/U04/U05/U07/U25 : les deux surcharges de demande avec NavigationSections
rejoignent le résolveur NativeProfile existant, avec ou sans MovementRequest.
ProfileSections adapte les données publiques en Overrides/RepairRequest : aucun
résolveur, modèle physique, registre ou automate de navigation supplémentaire.
Les sections scalaires, clés extensibles, smoothing, following et choix natifs
conservent leurs conversions bornées existantes. Les anciennes déclarations
incremental et les clés repair explicites ciblent la même déclaration de repair ;
sa révision reste obligatoire dans NavigationRequest. Le kernel conserve
autorisation, validation, précédence, capacités et publication des deux snapshots.

Les rapports complets nécessitent un précontrôle natif avant de copier clés,
poids et programmes dans la VM. inspectSections parcourt les seules métadonnées
immuables : pour P passes et C recettes, O(P+C) temps, O(1) pile, sans allocation
de payload ou de peer. Les K octets des clés et G nœuds de gardes viennent des
vues/statistiques possédées ; ils ne sont pas parcourus caractère/nœud par nœud.
Les plafonds de passes, poids, clés et travail sont vérifiés avant les boucles
qu'ils bornent. Configuration et repair partagent le même maximumReportBytes et
maximumSteeringInspectionWork. Les additions et produits refusent avant overflow.

La charge logique du rapport compte les clés UTF-8, les doubles de following et,
pour un programme, ses descripteurs SteeringGuardProgram/SteeringRecipeAxes/
SteeringGuardNode avec leurs sizeof réels. Une recette simple a seulement ses
clés variables. Aucun layout C25 ou coût de tas Java n'est inventé. Contrôles
fixes, références/objets VM, captures partagées et allocateur restent séparés.
Ces métriques de copie sont propres au backend : elles ne promettent pas les
mêmes valeurs numériques que l'ancien wire C/FFM.

Le précontrôle calcule le travail exact des lecteurs réutilisés : Info facture
douze tags, clés, passes et poids ; NativeChoice.inspect facture 1+C+G+K et
BoundChoices G+2C pour assembler ses valeurs. Les lectures successives des deux
snapshots utilisent les crédits restants, sans grant renouvelé. Le travail de
steering reste distinct du grant de conversion/résolution. Les copies suivantes
prennent O(P+W+K+C+G) temps et valeurs Java possédées, avec les plafonds déjà
contrôlés. Les snapshots immuables et le thread propriétaire garantissent leur
stabilité entre précontrôle et copie ; aucune capacité de mouvement n'en découle.

ProfileSections réutilise Info pour les origines/valeurs et BoundChoices pour
les vrais choix capturés, dont la conversion itérative des gardes. Le rapport
retient seulement les valeurs ; chaque capture temporaire est fermée après copie.
Les statistiques de following et des tables viennent des propriétaires natifs.
ProfileRequests réutilise le rapport MovementRequest et sa publication commune :
si le rapport ne peut être publié, le child est fermé avant propagation du refus,
avec son travail de résolution conservé. Aucun résultat partiel n'est livré.

Alternatives écartées : mesurer après copie, reprendre les records C25 comme
taille de JNI, recopier les lecteurs/évaluateurs de gardes, reconstruire les
choix depuis leurs axes ou retirer une section pour basculer une fabrique.
Sources indépendantes :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, exceptions et threads),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(projections et politiques de propriété),
[ISO basic.life](https://eel.is/c++draft/basic.life)
(durée de vie des vues et captures).
[Résultats ciblés](build.md#jni-public-sections-request).
La façade NavigationProfile entière, ses fabriques/contextes/demandes, le DSL et
le retrait des derniers consommateurs C/FFM restent dans P46. Ces surcharges
qualifiées doivent être consommées par cette façade, pas devenir une autre API
de navigation parallèle. Les projections JNI ne sont pas un backend Rust livré.

<a id="jni-public-agent-request"></a>
## Façade AgentPlanRequest et arrêt configuré — T172 P46 (JNI29/C25)

U03/U04/U07/U25 : BoundAgentRequest implémente les opérations de la demande
publique sur un seul NativeAgentRequest, créé depuis le vrai contexte capturé.
Les setters utilisent le DSL C++ existant. in/planning conservent les instances
RequestWorld effectivement capturées ; leurs remplacements sont O(1), sans
historique de callbacks. Les plans et sessions possèdent leurs propres captures.
open et openSession publient BoundPlan/BoundSession avec les grants, mondes et
configurations natifs. Un échec de publication ferme le nouveau propriétaire.
Il n'y a ni second automate Java, ni autorité créée par les setters.

Le rôle NativeProfile.Binding désigne le vrai profil JNI, selon la même frontière
typée que les choix/modèles déjà raccordés. La composition interne consomme aussi
NativeProfile directement. Ce raccord ne fournit pas encore une fabrique publique
NavigationProfile JNI : le profil entier, les fabriques de contextes et leurs
consommateurs doivent encore basculer ensemble. Aucun pointeur C25 n'est adapté,
aucun faux profil partiel ne remplace cette dépendance.

Les limites publiques possèdent désormais les caps agrégés maximumPlanBytes et
maximumSessionBytes, distincts de maximumWireBytes. Le constructeur historique
à un argument conserve explicitement l'absence de cap agrégé (Long.MAX_VALUE) ;
les quotas de composants restent actifs. Les nouveaux appels bornés passent les
caps au PMR natif, sans les déduire d'un budget de wire. Le contexte C25 encore
consommé refuse les caps finis avant allocation, au lieu de les ignorer. Ce garde
temporaire sera retiré avec l'ancien chemin ; aucune extension de C25 n'est créée.

RequestControls est une déclaration C++ autonome sous context/controls.h. Le
générateur controls existant dérive son record Java et son codec JNI depuis ses
champs : peer, state, révision, trois révisions de session, métadonnées du monde,
observation d'arrêt, connecteur et contrôle de plan. Les valeurs viennent des
sizeof des types possédés. Ces comptes logiques d'entrée ne sont ni un wire C25
construit, ni des mesures d'objets JVM. Contrôles fixes, captures héritées et
métadonnées d'allocateur restent séparés. Les plafonds d'entrée refusent avant
les setters/opens concernés, sans consommation d'un nouveau grant.

configureStop convertit les inputs et résout le modèle sélectionné du profil
avant d'appeler le setter existant. Conversion UTF-16/UTF-8, lookup et publication
débitent le même grant. Le backing UTF-8 est temporaire sous cap ; seuls la preuve
scellée et le modèle partagé survivent. Le lookup findModel est commun avec le
steering : M entrées/K octets donnent O(M+M*K) temps au pire, O(1) pile, hors
conversion O(K), validation physique et modèles hérités. Métadonnées et contenu
de longueur égale sont débités avant lecture ; aucun index, clone ou historique.

Le dernier SetupReport provient des faits natifs conservés. Un refus avant
publication laisse la demande précédente intacte ; son diagnostic d'essai est
conservé. READY signifie que les données ont été capturées : une preuve absente
stage explicitement un départ invalide, refusé au terminal. La faisabilité du
connecteur et l'autorité suivante restent sous les grants et validations réels
du kernel, jamais déduites du rapport de setup. Un refus de conversion Java
n'invente pas de rapport natif. Le rapport copié est indépendant de son owner.

Alternatives écartées : mémoire agrégée liée au wire, réglage fini silencieusement
ignoré par C25, faux rapport d'arrêt, lookup dupliqué, modèle reconstruit depuis
l'inspection, nouveau générateur et pont de pointeurs entre backends. La déclaration
de contrôles autonome permet aux tests de dérive d'ajouter/refuser des champs
sans dépendre d'includes relatifs de l'implémentation. Sources indépendantes :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[ISO basic.life](https://eel.is/c++draft/basic.life).
[Qualification et limites](build.md#jni-public-agent-request).
Les fabriques globales, la façade de profil entière, la préparation générique et
le retrait C/FFM restent dans P46 ; ce lot n'est pas un SDK entièrement migré.

<a id="jni-public-context"></a>
## Contexte public entier sur son propriétaire JNI

Le 15 novembre 2026, P46 raccorde BoundContext : report/agent/close et les six
formes d'entrée Ground/Volume construits ou partagés, composition et source hôte.
Cette façade implémente NavigationContext et délègue à NativeContext ; ses demandes
sont les BoundAgentRequest déjà qualifiées. NativeOwner/View reste l'unique
protocole de durée de vie/thread/emprunt. Aucun nouveau pointeur, état closed,
registre de handles ou automate d'exécution Java n'est introduit.

Les ressources BoundGroundMesh/BoundVolume et BoundCatalogue sont capturées par
leurs vrais propriétaires natifs. Les builds locaux ferment leurs façades
temporaires après capture ou refus ; plans et sessions conservent leurs captures.
Les rôles search/repair sont indépendants : null sélectionne les intégrés pour
ce rôle ; une façade C25 est refusée avant capture. Une registration JNI custom
capturée ne peut pas fermer tant que son contexte/dépendant la retient.

Le travail de préparation des clés, des builds géométriques et de capture est
cumulé sous Limits.work. Chaque étape reçoit seulement le restant. Les tailles
proviennent des types C++ : ContextControls et son codec/record sont dérivés par
le producteur controls existant. Pas de layouts C25 dans cette façade.

- maximumWireBytes borne l'empreinte logique des descriptions natives : settings
  et limits Ground/Volume, deux IDs de source, composition, variants/ports/transfers,
  descripteurs et octets UTF-8 des clés. Le pic séquentiel inclut le maximum des
  empreintes des builds locaux ; ce n'est pas une allocation JVM ou un wire C25.
- inputBytes borne séparément le PMR de conversion natif ; le rapport public
  historique n'a pas de champ pour ce pic. Le Report brut NativeContext le conserve.
  Ne pas le renommer wireBytes ou residentBytes pour remplir une colonne.
- residentBytes/peakBytes/quotaControlBytes décrivent la nouvelle capture. Les
  géométries construites ici sont comptées séparément ; les ressources héritées
  ne sont ni reconstruites ni annoncées comme une nouvelle allocation.
- transportControlBytes additionne peer, adaptation callback et contrôles des
  registres intégrés nouvellement créés. Payloads partagés, contrôles de registres
  custom hérités, VM/hôte et surcoûts d'allocateur restent exclus.

La source hôte publique ne possède pas de plafond scratch supplémentaire : son
adaptateur utilise directement le grant mémoire borné du plan/session, sans
inventer de réglage ni renouveler les crédits. maximumCallbackBytes reste son
plafond logique de visites. BoundSampling utilise GroundFrame natif pour transmettre
les points monde à l'ancien callback, conserve les bits uint32 du polygon dans
son int, et débite le travail déclaré par l'hôte. La politique acquise est capturée
par corps. Les caps états/conversion bornent le résultat avant toute offre ;
un résultat trop grand est refusé, jamais tronqué. Le sink natif possède les
refus et son expiration. Le provider et ses données restent hôtes.

Les listes sont empruntées pendant la création. Les callbacks de classification
peuvent les modifier synchroniquement : recontrôle après les builds locaux avant
conversion/capture. Cette visite supplémentaire est débitée au même grant ;
aucune copie de table durable n'est créée. Les commentaires précisent les coûts
O(K+U) de métadonnées/clés et O(S) des offres, O(1) d'état d'adaptation hors
résultats hôtes, calculs natifs, allocations VM et contrôles partagés.

Alternatives écartées : reconstruire une géométrie depuis son inspection,
renouveler les budgets par étape, ignorer le cap wire, assimiler les pics PMR aux
octets logiques, adapter un handle C25, créer un deuxième propriétaire Java.
Sources indépendantes : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références/threads/causes ; [ISO basic.life](https://eel.is/c++draft/basic.life)
pour captures et durées de vie ; [SWIG Java](https://www.swig.org/Doc4.3/Java.html)
pour proxies/ownership explicite ; [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
pour dériver les records. Ces sources motivent les frontières, pas une preuve du runtime.

Les fabriques globales attendent le profil public entier et sa fermeture de
dépendances. BoundContext consomme ses six entrées ; cela ne déclare pas le DSL,
la préparation générique ou le retrait C/FFM terminés.
[Qualification ciblée](build.md#jni-public-context).

<a id="jni-profile-facade"></a>
## Profil public entier sur les propriétaires JNI

Le 15 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. BoundProfile implémente
le contrat d'instance NavigationProfile et NativeProfile.Binding sur un unique
NativeProfile : métadonnées, quatre résolutions de demandes, terminaux Ground,
Volume et mixtes, sessions, orientation et quatre préparations de steering.
Le builder et les fabriques globales restent à migrer ; cette façade interne
consommable ne constitue pas encore le basculement public complet de P46.

ProfileOpenings compose BoundContext → BoundAgentRequest → BoundPlan/BoundSession.
Il ne contient ni recherche, ni résolution de configuration, ni autorité de
mouvement. Les mondes courant et de planning sont capturés séparément, y compris
leurs callbacks d'orientation. Les propriétaires temporaires sont enregistrés
avant les opérations susceptibles d'échouer, puis fermés après capture ; un refus
de publication ferme le nouvel owner. Les quatre demandes réemploient les rapports
et snapshots du résolveur natif, sans reconstruction depuis une inspection.
Une racine brute adoptée sans composition DSL publique conserve un rapport de
composition absent ; le futur builder doit transmettre son vrai rapport.

Le travail de construction de géométrie et de validation optionnelle des ancres
forme un préfixe consommé dans le grant natif original du plan/session. Le budget
total n'est ni diminué puis renouvelé, ni recréé lors d'un advance. Les plafonds
de composants et d'entrée restent explicites. L'ancienne API de commodité ne
déclare pas de plafond PMR agrégé supplémentaire : elle emploie son constructeur
de limites historique ; les demandes générales conservent leurs caps agrégés.
Les causes hôtes et le travail déjà consommé restent dans les refus de création.

Les vues GroundSession/MixedSession partagent le même NativeSession et son
autorité. MixedSession.ports lit quatre véritables sourcePorts, qualifiés par la
révision de source ; ce contrat à deux crossings ne limite pas les compositions
génériques. Les domaines et la provenance repair proviennent du profil natif.
Ces lectures fixes sont O(1) en temps et état local, hors allocation JVM et
mécanismes partagés ; aucune table variable n'est copiée pour obtenir ces faits.

Les records internes ProfileMetadata et SessionPorts et leurs codecs sont dérivés
des déclarations C++ par le producteur controls existant. Les records publics
RepairChoice/Crossing gardent leur identité et sont vérifiés avant émission.
Leurs champs et signatures JNI ne sont pas ressaisis ; les feuilles réemploient
les codecs de révision/provenance, les IDs gardent leurs bits. Le plafond de
fichiers de cette publication est dérivé des projections sélectionnées ; les
plafonds de 4 Mio par fichier et de 16 Mio au total restent inchangés. Les autres
producteurs gardent le plafond de fichiers par défaut ; leur régénération ne
change que l'empreinte de l'outil partagé. Aucun nouveau backend ou générateur.

Alternatives écartées : autre planner par terminal, deuxième owner d'exécution,
ancres ignorées, grant renouvelé, signatures de records maintenues à la main,
ou méthodes absentes masquées par UNSUPPORTED. Les restrictions réelles restent :
une réparation orientée exige sa pose snapshot, une phase finale immuable peut
conserver sa pose certifiée sans rappeler l'hôte, et une source sparse n'annonce
pas nécessairement un intervalle dense d'IDs.

Sources indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, threads et exceptions ; [ISO basic.life](https://eel.is/c++draft/basic.life)
pour captures et durées de vie ; [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
pour proxies et propriété explicite ; [Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html)
pour lecture des déclarations natives. Elles motivent la frontière et ses limites,
sans certifier le runtime. [Qualification ciblée](build.md#jni-profile-facade).

<a id="jni-profile-builder"></a>
## Les deux formes du builder de profil sur JNI

Le 15 novembre 2026, T172/P46, U03/U04/U05/U07/U14/U25. Les entrées internes
NativeProfile.builder() et builder(ProfileComposition.Settings) produisent le
contrat NavigationProfile.Builder entier et terminent sur BoundProfile. Les
fabriques globales NavigationProfile.profile restent à basculer avec leurs
dépendances ; ce raccord ne qualifie pas encore le SDK public entier.

BoundProfileBuilder et BoundProfileComposition acquièrent les déclarations et
les captures de choix/catalogue. ProfileAssembly adapte leurs valeurs typées ;
le terminal appelle le vrai NavigationProfileBuilder C++ : routing, smoothing,
steering, following et execution/recovery. completeCommon construit une seule
déclaration commune depuis ses blocs explicites et ses valeurs de compatibilité ;
la résolution commune/profil, les validations, les permissions et la publication
restent dans les propriétaires du kernel. Les clés intégrées sont résolues par
leurs catalogues natifs. Les déclarations incrémentales historiques gardent leur
famille native lorsqu'elles fournissent les ressources incrémentales.

Le catalogue de NamedMove/HostedMove, la sélection et la capture/résolution de
configuration utilisent le même grant natif et le même scratch de conversion.
captureCatalogue est extrait du convertisseur existant et consommé aussi par
NativeCatalogue.create/derive : aucun CataloguePeer intermédiaire, second
convertisseur ou renouvellement après construction. Le mode source conserve
l'absence de catalogue ; une sélection explicitement vide ne signifie pas cette
absence. Sans politique de surcharges de mouvements fournie, le profil à
catalogue transmet explicitement le refus des trois droits au résolveur.

Les choix sont partagés à leur acquisition, dans leurs trois rôles indépendants ;
la sélection capture un autre propriétaire du même catalogue et des métadonnées
immuables. Fermer les entrées n'expire pas ces captures. La révision demandée du
catalogue doit correspondre à celle réellement capturée, sinon STALE. La borne
structurelle des durées du résultat utilise le nombre de durées existantes et
les nouvelles déclarations ; le plafond des nouvelles durées de sélection reste
distinct. Une inspection de compteurs fixes ne reconstruit aucune table.

Les chaînes gardent leur confinement et leur refus de réentrance ; une faute de
composition scelle l'acquisition. Les publications refusées ferment le nouvel
owner et les temporaires sont retirés après capture. Les lookup Java de quotas
de réparation devenus inutiles ne sont pas conservés : les sessions consomment
les ressources effectivement résolues par C++.

Les plafonds suivants gardent des propriétaires distincts :

- maximumWireBytes et wireBytes désignent la représentation logique de la
  déclaration du binding actif : formes fixes publiées par C++, références de
  sélection, descripteurs de passes, UTF-8 littéral, durées et poids. Un choix
  intégré est un enum de la déclaration ; sa conversion en clé native est
  comptée séparément. Ce compteur n'est ni un wire C25 sérialisé, ni des octets
  JVM, ni un pic PMR.
- setup.inputBytes borne le scratch natif de conversion ; capture/staging,
  catalogue/sélection et publication possèdent leurs propres plafonds explicites.
  Les caps de clés et de candidats des blocs communs/profil s'appliquent aux
  blocs qui les déclarent ; un cap nul d'une couche sans bloc ne supprime pas les
  capacités héritées. Le cap de publication reste celui de sa source déclarée.
- Le travail rapporté comprend conversion, catalogue, capture, composition et
  résolution natives sous le grant initial. Acquisition et précontrôles Java,
  coût des callbacks et VM/allocateur ne sont pas des mesures de ce compteur.
  Le constructeur composé reçoit ses limites avant acquisition ; le constructeur
  historique sans settings possède ses limites de terminal seulement à resolve,
  et ne promet pas un plafond JVM de staging avant cet appel.

Les copies de listes utilisent le nombre admis puis get(index), avec recontrôle
de taille ; aucun toArray arbitraire n'est invoqué. Cette règle couvre mouvements,
sélection et poids, dont le suivi historique. Les copies sont O(N) en temps et
références, après admission par les limites disponibles. Les précontrôles bornent
les descripteurs avant la conversion d'une chaîne de smoothing. Le dispatch C++
déplace le vecteur de passes déjà décodé en O(1) d'espace supplémentaire ; le
builder copie ensuite les clés sous ses quotas O(P+K). Les commentaires excluent
explicitement les coûts des résolveurs, callbacks, stockage partagé et VM.
Aucun gain chiffré de performance n'est déduit de ces propriétés.

Les restrictions d'exécution restent celles du kernel : une réparation qui
avance la révision du snapshot n'avance pas implicitement l'observation live.
Le planning conserve STALE sans publication correspondante ; publishWorld est
explicite avant sa reprise. Le suivi orienté sans stratégie linéaire conserve
ses conditions de look-ahead nul ; aucune normalisation silencieuse n'est ajoutée.

Alternatives écartées : assembler un nouveau profil/planner par méthode, résoudre
la priorité en Java, copier les layouts C25, laisser une sélection expirer avec
son appelant, assimiler les compteurs de mémoire ou renouveler les budgets.
Les anciennes fabriques et leurs classes restent consommées jusqu'au raccord
de leur fermeture de dépendances, puis doivent être supprimées ensemble.

Sources indépendantes relues : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
pour références, threads et erreurs ; [ISO basic.life](https://eel.is/c++draft/basic.life)
pour captures et durées de vie ; [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
pour proxies et propriété explicite ; [Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
pour les contrôles dérivés. Ces références motivent les contrats et ne prouvent
pas le runtime. [Qualification ciblée](build.md#jni-profile-builder).


<a id="jni-public-prepared"></a>
## Candidat préparé public sur le propriétaire JNI existant

Le 15 novembre 2026, T172/P46, U03/U04/U07/U25. BoundPrepared reçoit l'entrée
PreparedMovement.Request entière et expose inspect/sample/close du contrat
PreparedMovement sur le seul NativePrepared. Ce candidat ne constitue aucune
autorité d'exécution. Le kernel conserve prédiction, validation continue du corps,
contact, pose et sampling ; le binding ne calcule aucune trajectoire.

Les limites de travail/scratch/handle passent au terminal natif existant.
L'adaptateur applique les plafonds publics supplémentaires avant publication :
maximumWireBytes borne l'entrée/résultat logiques, maximumCallbackWireBytes
réserve le plus grand échange fixe du monde (metadata, validation, pose).
L'inspection et le sampling bornent séparément leurs résultats. Ces empreintes
sont des formes natives fixes publiées par PreparedControls, dérivé du C++ par
le producteur controls commun ; aucun layout C25 ou compteur d'octets JVM n'est
recopié. Les références, programmes de modèles déjà détenus, metadata VM,
allocations d'allocateur et PMR restent distincts. La réservation des échanges
fixes n'est pas une facturation de chaque callback réellement invoqué.

Le précontrôle est O(1) en temps/espace et ne rappelle ni le modèle ni le monde.
Les frais des appels JNI/VM ne sont pas des crédits du kernel. Les copies de
rapports sont fixes ; le travail de préparation/sampling est celui des vrais
algorithmes. Aucun gain de performance chiffré n'est revendiqué. Une limite de
sortie insuffisante ne lance pas un sampling à budget neuf. Les limites de
scratch et de travail du sampling sont celles de son entrée explicite existante.

Le modèle et le monde restent capturés par le même peer. Le modèle sampled peut
fermer sa racine tandis que son partage natif survit ; un modèle hôte garde ses
callbacks et refuse sa retraite publique tant que le candidat les retient.
Les emprunts de trajectoire expirent à la sortie du callback, les threads et la
réentrance réutilisent NativeOwner/Call. Les causes natives sont conservées ; une
publication Java échouée retire le nouvel owner. L'inspection des faits historiques
ne revalide pas le monde et ne transforme pas STALE en preuve courante.

Alternatives écartées : ignorer les plafonds du contrat public, créer un second
peer ou une autorité, recopier l'interpréteur de mouvement en Java, fabriquer un
profil/recherche pour un candidat isolé. Le service MovementPreparation complet
reste à raccorder : séquences génériques, séquences déclarées et recherche finie
sampled. Sa fabrique load et les fabriques globales ne basculent pas avec ce seul
candidat. Les consommateurs C25 encore actifs restent jusqu'à leur remplacement.

Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, thread, exceptions), [ISO basic.life](https://eel.is/c++draft/basic.life)
(captures et durée de vie), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies, ownership et marshalling). Les empreintes logiques sont une politique
explicite de ce binding, pas une taille JVM garantie par ces sources.
[Qualification ciblée](build.md#jni-public-prepared).


<a id="jni-generic-preparation"></a>
## Séquence générique dans le plan et l'autorité communs

Le 15 novembre 2026, T172/P46, U03/U04/U07/U25. L'entrée interne
NativePreparation.prepare reçoit le contrat MovementPreparation.Request complet :
phases de modèles, Goal/Endpoint/Query, pose, endpoints, paramètres physiques et
plafonds publics. Le vrai MovementSequenceBuilder C++ prépare ses candidats ;
aucun parcours de graphe, profil ou seconde recherche ne représente la séquence.
La fabrique publique MovementPreparation.load reste à basculer avec ses deux
autres terminaux, séquence déclarée et recherche finie sampled.

PlanPeer retient alternativement son NavigationPlan de recherche existant ou
une DirectPreparation : la MovementSequence réelle, ses MovementEndpointQueries,
checks et paramètres d'exécution. Ce stockage appartient au même peer, pas à
un nouvel annuaire/handle. L'unique slot MovementExecution demeure partagé avec
BoundPlan/BoundExecution. À l'admission, la séquence se transfère une fois dans
ce slot, en conservant monde, endpoints, grant et racine PMR. Leur ordre de
destruction préserve les emprunts de l'autorité. Une fermeture engagée reste
refusée ; aucune destruction n'applique un arrêt physique.

Le getter du plafond de sampling lit maintenant les paramètres de la séquence
directe lorsqu'il n'existe pas de configuration de recherche. Les opérations
communes interrogent la séquence effective ; aucun snapshot SearchReport n'est
fabriqué. L'avance d'une séquence déjà préparée conserve READY. Les restrictions
C25 observées sont conservées : cancellation, smoothing et suivi sans leurs
configurations restent UNSUPPORTED, sans retirer le résultat préparé. La version
de séquence du getter JNI reste une métadonnée ; elle n'accorde pas une capacité
de smoothing. Les opérations de transfert régional contrôlent leur rôle avant
accès au NavigationPlan ; une séquence directe ne possède pas de fenêtre.

BoundPlan garde les faits immuables de préparation, y compris après admission ;
ils ne sont ni une validation live ni un état d'autorité. Les rapports de phases,
coût et durée survivent au transfert ; phase(index) ne recrée pas les données
transférées. Le slot reste l'autorité pour commandes, sampling et reçus.

Les captures de modèles d'un BoundCatalogue passent désormais par BoundModel :
adoption O(1) du peer déjà publié, même rapport et mêmes payloads, sans share ou
copie de modèle supplémentaire. Cela conserve notamment les refus publics typés
de réentrance/retraite quand la capture intervient dans un endpoint hôte. Un
modèle hôte retient ses callbacks jusqu'à la dernière capture native. Publication
Java refusée : le peer nouvellement capturé est retiré, sans perdre le premier
échec. Cette adaptation ne déplace aucun calcul du kernel vers Java.

SequenceControls est dérivé de la déclaration C++ par le producteur commun.
L'entrée logique comprend ses formes fixes et P descripteurs, après admission
par maximumPhases/maximumWireBytes. Les callbacks réservent le maximum des
échanges fixes monde/endpoints ; ce n'est ni une somme par invocation ni une
mesure JVM. Le précontrôle et les métadonnées sont O(1), la capture et conversion
O(P) en temps/références/PMR, O(1) références locales JNI par ligne. Les modèles
sont partagés ; programmes, VM/allocateur, callbacks et préparations sont des
coûts séparés. Aucun gain de performance mesuré n'est revendiqué.

Les limites de mémoire de cette API sont distinctes : conversion, checks,
scratch de séquence, séquence conservée, sampling et contrôles fixes de plan.
Elle ne possède pas de plafond PMR agrégé public. La racine technique borne donc
retained + max(sequenceScratch, checks, sampling), avec addition vérifiée, dans
le confinement non concurrent existant. Le retained seul ne peut borner ses
allocations simultanées avec le scratch. Chaque composant garde son plafond ;
maximumPlanBytes reste le contrôle fixe annoncé, distinct des payloads de
séquence et des pics de conversion. Les crédits de conversion et de préparation
appartiennent au grant initial ; aucune relance ou croissance implicite.

L'adaptateur d'endpoints conserve ses références JVM via CallbackDispatch et
réutilise QueryScope/NativeQueryContext : travail consommé, dépassements ignorés
latched, premières causes, thread et expiration réelle de l'arena. Les révisions
d'endpoints/modèles sont revérifiées par le builder et MovementExecution ; une
révision avancée refuse avant effets. RequestWorld réutilise le convertisseur de
validation complète/pose déjà utilisé par les demandes physiques.

Alternatives écartées : faux graphe à une arête ou profil de recherche, second
owner d'exécution, copie Java de la séquence, perte du rapport après admission,
assimilation des plafonds mémoire ou renouvellement après conversion. Le chemin
C25 reste consommé jusqu'au raccord complet de la fabrique ; le supprimer avant
les deux terminaux restants casserait des entrées publiques actives.

Sources primaires indépendantes relues :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [ISO basic.life](https://eel.is/c++draft/basic.life)
(objets/emprunts et destruction), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et politiques de propriété). Les plafonds/empreintes sont des politiques
explicites de ce binding, pas des garanties de taille JVM de ces sources.
[Qualification ciblée et limites](build.md#jni-generic-preparation).

<a id="jni-declared-preparation"></a>
## Préparation déclarée sur le plan commun — T172 P46 (JNI35/C25)

Contexte U03/U04/U07/U25 : la fabrique publique de préparation possède aussi un
terminal historique de séquences cubic/sampled. Son raccord interne JNI utilise
MovementSequenceBuilder et le même PlanPeer/BoundPlan/MovementExecution que les
séquences génériques. Aucun graphe de recherche, profil ou owner concurrent
n'est créé pour préparer une liste de phases. La fabrique complète attend encore
son terminal de recherche finie sampled avant bascule et retrait C/FFM.

La création du plan, les checks physiques, les paramètres d'exécution et la
préparation sont extraits dans preparation.h/.cpp, partagés entre les deux entrées.
Les états, identités et révisions sont validés à cette frontière commune. La
traduction cubic vers MovementDescription est partagée avec ProfileAssembly ;
les options avancées de ce dernier restent transmises. La forme historique ne
possède pas ces options et conserve exactement ses capacités déclarées.

Les modèles sont construits une seule fois puis partagés par les phases, sans
NativeModel temporaire, peer par modèle ou nouveau grant. Le décodeur sampled
existant conserve sa validation native et la copie de ses ticks. La conversion
indexée refuse un changement de taille et ne demande pas input.toArray. Les
listes restent empruntées/stables pendant l'appel ; les modifications concurrentes
ne sont pas un snapshot pris atomiquement. Après préparation, modèles et séquence
possèdent leurs données indépendamment des collections Java.

DeclaredControls dérive ses quatre empreintes de la déclaration C++ avec le
producteur commun. Pour M modèles, P phases et S ticks, la conversion est
O(M+P+S), avec O(M+P+plus grande trace) de stockage PMR temporaire et O(1)
références locales JNI par ligne. Les allowances de chaque trace sont réservées
dans inputBytes avant décodage ; les ticks restants sont admis avant allocation.
Le même grant débite choix, phases et ticks puis la vraie préparation physique.
Ces coûts excluent calculs physiques, VM, allocations de contrôle et payloads
durables des modèles ; aucune amélioration de performance mesurée n'est annoncée.

inputBytes borne les rôles de données logiques et PMR de conversion, pas le RSS
ni le heap JVM. Le contrat historique ne fournit pas les caps génériques de
handle de plan ou d'échanges callback : ils ne sont pas inventés. Les plafonds
checks/scratch/retained/sampling restent distincts ; la racine commune conserve
retained + max(scratch, checks, sampling), avec addition contrôlée. Le refus de
collision natif est exposé comme COLLISION par l'adaptateur historique, sans
masquer les refus de quota ou la première cause callback.

Alternatives écartées : réutiliser les fabriques de modèles avec grants distincts,
copier le transport C25, fabriquer un profil de recherche, ou ramener ces entrées
à la requête générique en lui inventant des plafonds. L'extraction commune réduit
la duplication de composition tout en gardant les différences publiques explicites.
Les sources indépendantes [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions), [ISO basic.life](https://eel.is/c++draft/basic.life)
(objets et emprunts) et [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies et politiques de propriété) motivent ces frontières. Les quotas sont
notre politique explicite, pas une garantie de mémoire JVM fournie par ces textes.
[Résultats et portée](build.md#jni-declared-preparation).

<a id="declared-movement-source"></a>
## Source finie déclarée dans le produit C++ — T172 P46

Contexte U03/U04/U07/U25 : la source SampledSearchSource était une responsabilité
de planning implémentée dans le transport C25. Son stockage CSR, ses lookups et
son énumération sont remplacés par makeDeclaredMovementSource, dans
planning/movement/declared_source.cpp, exposé par declared_movement_source.h.
L'ancien transport l'utilise déjà ; le futur terminal JNI consommera cette même
source. Le header rejoint la liste publique d'installation du kernel.

L'entrée native emprunte trois spans stables : nœuds avec états/offsets, arêtes
ordonnées avec indices de modèles, modèles partagés avec endpoints et durée.
La création valide partition CSR, indices, états finis, modèles et durée avant
publication. Les endpoints correspondent exactement aux états canoniques complets
(position, vitesse, support, hostState). Ce contrôle ne certifie pas la physique :
la recherche existante revalide chaque proposition avec MovementSearchSpace,
puis prépare son vrai chemin avec NavigationBuilder. Pas de dépendance aux types
sampled, à JNI, à C25 ou à une géométrie particulière dans la source.

Les tableaux natifs sont copiés une fois et les modèles sont partagés. Source,
états et actions gardent leurs IDs ordinaux sous la même révision uniquement ;
reconstruire le graphe n'établit aucune correspondance incrémentale. presence et
incoming restent unsupported selon le contrat existant. L'ordre d'entrée et
l'arrêt dès le premier refus du sink sont conservés.

Construction et stockage O(N+E+M), scratch supplémentaire O(1), accès état/action
O(1), expansion O(degré). Trois réservations bornées sans tri ou croissance
géométrique. sourceBytes couvre les tableaux PMR ; statistiques fixes, blocs de
contrôle partagés, payloads des modèles, entrées, VM et allocateur sont distincts.
Le upstream doit survivre à toutes les captures. Une erreur ne publie aucun
owner et annonce resident/control à zéro, tout en conservant le pic observé.
WorkBudget existant, sans grant ni remboursement : N+E+M crédits de construction.

Le C25 conserve seulement l'adaptation de ses représentations et la construction
de ses modèles avec les décodeurs existants. Les flags/réservés C sont vérifiés
avant conversion, les largeurs avant rétrécissement. La conversion vers les spans
natifs est explicitement bornée dans inputBytes, en plus des allowances sampled ;
le stockage final est borné par min(reste, sourceBytes). Conversion et construction
native ont des crédits distincts du même grant : les compteurs ne sont pas promis
identiques à ceux de l'ancienne classe. Aucun gain de performance n'est revendiqué.

Alternatives : matrice O(N²), callbacks par arête pour une entrée déjà finie, ou
deux classes C25/JNI. La représentation CSR convient ici au graphe immuable ; une
source dynamique hôte garde ses contrats existants et n'est pas convertie en CSR.
Trois sources indépendantes : [Boost CSR](https://www.boost.org/latest/libs/graph/doc/html/graph/graph_classes/compressed_sparse_row.html)
(représentation/complexités), [LLVM ArrayRef](https://llvm.org/docs/ProgrammersManual.html#passing-sequences-with-arrayref)
(vues empruntées), [ISO basic.life](https://eel.is/c++draft/basic.life)
(durées de vie). Aucune dépendance Boost/LLVM de production n'est ajoutée.
[Qualification et prochaine dépendance](build.md#declared-movement-source).

<a id="jni-sampled-search"></a>
## Terminal de recherche finie sampled sur JNI — T172 P46 (JNI36/C25)

Contexte U03/U04/U07/U25 : le quatrième terminal de préparation prend un graphe
fini fourni par l'hôte. NativeSampledSearch convertit ses listes en spans pour
makeDeclaredMovementSource, construit les vrais modèles avec createSampledModel,
puis compose NavigationBuilder. Le graphe, les modèles, A*/Dijkstra, la validation
physique et la préparation du chemin sont C++. PlanPeer/BoundPlan et leur unique
MovementExecution restent les mêmes propriétaires. Aucun profil, recherche ou
rapport de préparation générique n'est fabriqué pour adapter le terminal.

La conversion vérifie types, tailles, indices signés, modèles, états et révisions.
N nœuds/M modèles sont admis avant parcours ; les E arêtes et allowances de chaque
trace sont admises avant allocation. Les S ticks conservent le décodeur existant,
ses caps et ses copies. Les collections sont empruntées/stables pendant l'appel,
puis le natif possède les données utiles. Une mutation concurrente n'est pas un
snapshot atomique. Les états complets et l'ordre des propositions sont préservés.

SampledSearchControls dérive ses quatre empreintes C++ avec le producteur commun.
Les données logiques couvrent nœuds, arêtes, modèles et ticks ; les allowances
sampled et le stockage source sont bornés dans le même inputBytes. La conversion
PMR a son cap inputBytes ; le graphe conserve min(reste, sourceBytes). Les modèles
sont partagés sans peer temporaire. O(N+E+M+S) de conversion/travail, O(N+E+M+plus
grande trace) PMR temporaire, O(1) références locales par ligne. Construction de
source, modèle, recherche et préparation physique ont leurs coûts propres ; pas
de gain de performance mesuré revendiqué.

L'ancien terminal n'avait pas de cap PMR agrégé : ses composants allouaient sous
leurs caps respectifs via new_delete_resource. Le plan JNI garde une racine
technique dérivée de la somme contrôlée de sourceBytes, searchBytes, pathBytes,
sequenceBytes, sequenceScratchBytes, checkBytes et samplingBytes. C'est une borne
supérieure conservatrice des rôles simultanés, sans allocation anticipée de cette
somme. Chaque cap reste appliqué par son owner ; blocs fixes, payloads des modèles,
conversion et JVM ne deviennent pas des allocations couvertes par cette racine.
Aucun cap utilisateur n'est augmenté, aucun grant n'est créé après conversion.
Monde, racine et grant survivent au transfert dans la seule autorité d'exécution.

Le lecteur executionSettings devient commun aux deux séquences et à ce terminal.
La configuration réelle utilise les seuls champs disponibles dans cette requête,
avec le registre intégré demandé par son enum fermé. Les inputs plus extensibles
gardent leurs autres APIs ; aucune capacité incrémentale n'est inventée pour ce
graphe ordinal immuable. NativeMovementPreparation implémente maintenant les
quatre opérations par leurs vrais terminaux JNI. La fabrique publique reste C25
jusqu'à bascule cohérente des modèles/catalogues et de leurs consommateurs ; cela
ne qualifie pas encore le DSL entier ou le retrait C/FFM.

Alternatives rejetées : graphe Java/callback par arête, copie de l'ancienne classe
transport, grant par modèle, ou paramètres de profil artificiels. Les contrats
de références/threads/exceptions sont motivés par [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
les durées d'emprunts par [ISO basic.life](https://eel.is/c++draft/basic.life),
les projections et politiques de propriété par [SWIG Java](https://www.swig.org/Doc4.5/Java.html).
La représentation CSR est sourcée dans [l'extraction native](#declared-movement-source).
Les plafonds sont nos politiques explicites, pas des garanties de taille JVM.
[Qualification ciblée](build.md#jni-sampled-search).

<a id="jni-permit-protection"></a>
## Registration physique partagée et adaptation JNI — T172 P46 (JNI37/C25)

Contexte U02/U04/U07/U25 : PermitProtection est un consommateur encore C25
des commandes d'exécution. Son adaptation JNI utilise directement
CoordinationPermitRegistration, avec une seule instance native et le dispatcher
existant des owners plan/session/steering. Elle emprunte la commande pending
authentifiée par execution/sequence ; le record Java n'est pas une commande
native reconstructible. Aucune actuation, autorité ou preuve de séparation
supplémentaire n'est créée dans le binding.

Les critères de fin physique auparavant dans le pont C25 sont déplacés dans
CoordinationPermitRegistration.complete : véritable advance final, observation
plus récente, temps monotone, même mouvement et deadline exacte. Les deux ponts
délèguent cette politique au noyau. L'hôte de test natif attribue donc la nouvelle
version dès l'effet physique, avant de demander la complétion ; la version publiée
reste identique. Le noyau refuse directement un BEGIN assorti d'une revendication
d'endpoint, sans dépendre d'un contrôle Java.

offer importe seulement les métadonnées du permis, jamais une preuve de pairs.
commit conserve son cap explicite de travail, distinct du grant mouvement.
O(1) temps/stack pour la registration et l'emprunt, sans copie du propriétaire
ou annuaire de pointeurs ; callbacks, conversions, rapports JVM et preuve des
pairs sont exclus de cette complexité. Le contrôle peerBytes est dérivé par le
producteur commun : il borne l'objet fixe, pas le heap JVM ou l'allocateur.

L'owner Java existant possède le handle ; la façade conserve le contrat public
IllegalStateException sur mauvais thread. Fermeture idempotente une fois idle,
refus lorsque offered, AUTHORITY_UNRESOLVED tant que la protection reste engagée.
Une allocation de réponse précède la destruction pour qu'un échec JVM ne laisse
pas un handle vivant vers un objet déjà détruit. Réentrance et scopes restent
ceux du backend existant. completeVerifiedStop vérifie le vrai pending et le
reçu via le noyau ; un reçu inconnu ne libère rien.

Alternatives écartées : copie de la politique C25 dans JNI/Java, commande native
reconstruite depuis son DTO ou nouveau registre de handles. Les frontières sont
motivées par [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références/threads/exceptions), [ISO basic.life](https://eel.is/c++draft/basic.life)
(emprunts/destruction) et [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies/propriété). Ces sources ne prouvent pas la validité physique des permis.

La fabrique publique reste C25 jusqu'à fermeture cohérente des autres captures.
GroupStart/Stop, autres fabriques et DSL ne sont pas qualifiés par ce lot.
L'adaptation JNI est manuscrite, sauf son contrôle dérivé : aucune génération
complète d'opérations ou backend Rust n'est annoncée.
[Validation ciblée et limites](build.md#jni-permit-protection).

<a id="native-coordinated-start"></a>
## Départ groupé possédé par le kernel — T172 P46

Contexte U02/U04/U07/U25 : GroupStart/Stop sont encore des consommateurs C25
à raccorder avant la bascule publique. Le départ groupé contenait dans le
transport les préconditions physiques d'une commande et son adaptation en
trajectoire. Copier cette classe dans JNI aurait ajouté une seconde version
du même comportement. navigation/coordination.h expose maintenant les vues
CoordinatedStart, checkCoordinatedStart et verifyCoordinatedStarts ; leur calcul
est dans navigation/algorithms/coordinated_start.cpp du kernel.

Le backend authentifie propriétaire, état awaitingReceipt sans erreur ni
interruption, clé execution/sequence et monde courant. Le noyau contrôle le
vrai BEGIN, la libération de fin de phase, les exclusions coordination/région/
frontière et changements instantanés de vitesse, les révisions modèle/monde
et l'observation initiale non possédée. Pour un owner steering, son frame doit
correspondre à la population. Les modèles/candidats sont ceux de la commande ;
aucun mouvement ou certificat n'est reconstruit depuis un DTO.

Les trajectoires empruntées appellent sample/bounds du modèle avec le contexte
de preuve. verifyCoordinatedPhases conserve la séparation continue, les corps,
la population complète, les clocks et les hypothèses précédentes. Cette opération
ne valide pas les actionneurs ou la géométrie statique une seconde fois, n'applique
aucune commande, n'accorde aucune autorité et ne produit aucun reçu. L'hôte doit
comparer à nouveau les observations/monde et appliquer le groupe exact atomiquement.
Un résultat ne permet pas de rejouer un ancien départ après mutation du monde.

Pour G membres, deux réservations exactes produisent O(G) vues empruntées,
O(G) temps de préparation et aucune mémoire durable. Ces vues et le scratch du
sweep partagent maximumScratchBytes et le même WorkBudget. Les contrôles natifs
débitent un crédit par membre avant allocation ; les requêtes de modèle et le
sweep gardent leurs coûts propres. Une erreur libère tout le scratch, sans retry
ni grant neuf. Coût des allocations upstream et callbacks exclu de O(G).

Le pont C25 conserve une conversion O(G) supplémentaire vers les vues natives,
bornée par son cap PMR agrégé. Ce refactor ne promet pas un gain mémoire ou temps :
le nouveau contrôle natif coûte G crédits et les compteurs peuvent changer.
Les plafonds utilisateurs ne sont pas augmentés. La classe CommandTrajectory
et les critères physiques disparaissent du transport ; le sweep existant n'est
pas dupliqué. Le header est dans l'installation kernel existante, sans snapshot
SDK ou module concurrent.

Alternatives écartées : recopier la logique en JNI/Java, exposer les peers JVM
au noyau, ou écrire un second sweep. [ISO basic.life](https://eel.is/c++draft/basic.life)
précise les durées d'emprunt, [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
les références propres au backend et [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
la séparation proxies/objets natifs et politiques de propriété. Ces sources
motivent la frontière ; elles ne constituent pas une preuve physique du moteur.
[Validation ciblée](build.md#native-coordinated-start). Le consommateur JNI de
GroupStart, GroupStop et la bascule publique restent à réaliser.

<a id="jni-group-start"></a>
## GroupStart JNI sur le vérificateur commun — T172 P46 (JNI38/C25)

Contexte U02/U04/U07/U25 : NativeGroupStart adapte les deux formes des valeurs
publiques : métadonnées/acteurs bruts et population déjà partagée. Deux entrées
JNI consomment les mêmes Member, Limits et rapports, sans deuxième DTO de commande.
BoundExecution.nativeOwner et le dispatcher existant authentifient Plan, Session
et Steering. Les références des vrais pending alimentent CoordinatedStart ;
checkCoordinatedStart/verifyCoordinatedStarts gardent les règles et trajectoires
dans le kernel. Aucun pointeur public, annuaire de handles ou autorité parallèle.

Le backend vérifie types effacés, tailles, indices croissants, erreur de tracking,
clé execution/sequence, rapport awaitingReceipt sans erreur/interruption et monde
courant. Call interdit les mutations natives réentrantes pendant l'emprunt ;
les listes et propriétaires doivent rester stables jusqu'au retour. Les wrappers
de monde réinitialisent seulement leur diagnostic de callback pour cette lecture,
sans renouveler le grant d'exécution. Le frame steering passe au contrôle natif.
La preuve n'applique aucun mouvement et ne dispense pas de la publication atomique
de l'hôte sous les mêmes observations/révisions.

La population partagée conserve son index et ses réglages. Epoch monde/population/
frame doit correspondre. SourceState calcule aussi la révision de monde commune
pendant le décodage déjà nécessaire des A observations : O(1) état/travail par
acteur, aucun deuxième parcours ni index. Cette synthèse est immuable après
publication et partagée avec les alias. Un monde mixte reste valide pour les
usages génériques du voisinage mais refuse GroupStart, même si l'acteur étranger
est hors du voisinage parcouru. C'est le contrat strict du snapshot C25 conservé,
pas une preuve déduite des seuls membres. O(1) contrôle d'epoch par tentative ;
les contrôles fixes supplémentaires figurent dans sizeof(SourceState).

L'entrée brute construit son index temporaire avec le builder natif existant.
A+G records sont décodés, avec O(1) références JNI locales par ligne ; coût de
List.get et JVM distinct. Conversion, index, setup de population et preuve
partagent une seule PMR sous maximumBytes et un seul WorkBudget. Préflight des
tailles avant accès aux éléments, admission des crédits avant parcours ; aucune
allocation anticipée proportionnelle à un count non admis. Le contrôle partagé
n'inclut pas la résidence/setup de son index déjà possédé. Métadonnées fixes,
blocs shared_ptr, allocateur et heap JVM ne sont pas des octets PMR annoncés.
L'axe canonique et les coefficients nuls sont les invariants de setup historiques
de cette preuve continue ; aucun solveur ORCA n'est appelé ici.

Le rapport public ne porte pas de cause : Call relance la première exception du
modèle avec son identité. Les exceptions de capture du snapshot sont traduites
en diagnostics publics de mauvais thread/fermeture, sans intercepter les erreurs
de modèle. Les contextes de query expirent au retour. Aucun retry ou grant neuf
ne masque un refus ; une autre tentative est un appel explicite de l'hôte.

Alternatives écartées : reconstituer la commande Java, refaire les trajectoires,
faire transiter les owners via C25, ou scanner A acteurs à chaque preuve pour
revérifier le monde. [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
fonde références/threads/exceptions ; [ISO basic.life](https://eel.is/c++draft/basic.life)
les emprunts ; [SWIG Java](https://www.swig.org/Doc4.3/Java.html) les proxies et
politiques de propriété. Ces sources ne qualifient pas la physique. Ces deux
adaptations JNI restent manuscrites ; aucune génération complète n'est annoncée.

[Qualification ciblée](build.md#jni-group-start). La fixture prouve Plan/Plan,
Plan/Steering, son frame réel et le refus prévu d'une session multi-phase qui
retient l'autorité après sa première phase. Elle ne qualifie pas toutes les
topologies de session. GroupStart public reste C25 jusqu'à bascule cohérente des
captures ; GroupStop et la fermeture des autres fabriques restent ouverts.

<a id="native-endpoint-trajectories"></a>
## Traces d'arrêt à extrémités déclarées dans le noyau — T172 P46

Contexte U02/U03/U04/U07/U25 : GroupStop et AvoidanceTrace utilisaient une
trajectoire partagée dans le pont C25. Le port JNI réclame les mêmes garanties
sans emprunter le transport. EndpointTrajectory, dans un en-tête dédié de la
famille mouvement, étend MovementTrajectory : extrémité initiale et contexte
empruntés, terminal copié, durée fixe. Le pont fournit uniquement enclose ;
l'appelant valide ses états et sa durée avant construction.

Les échantillons aux deux extrémités reprennent l'état, le contact et hostState
sans callback. Toute demande de sample intérieur est UNSUPPORTED : la courbe
physique demeure celle de l'hôte. Une borne READY doit être présente et couvrir
les extrémités incluses dans l'intervalle demandé. Le C25 contrôle toujours ses
coordonnées non canoniques avant de convertir en Aabb. Le noyau n'invente ni
contacts intermédiaires ni trajectoire ni preuve de faisabilité des actionneurs.

Une requête bounds consomme un crédit de dispatch, puis le coût effectif de
l'hôte dans le même WorkContext. Un hôte ignorant l'échec de consume ne peut
publier READY, et les exceptions d'allocation/callback gardent leur statut.
O(1) état additionnel, temps et pile par requête native, hors callback,
allocateur ou sweep ; aucune allocation durable ou nouvelle autorité. Les vues
et leur contexte meurent avant leur propriétaire. Pas de grant ou retry implicite.

checkCoordinatedStop possède les préconditions d'une description de freinage :
durée positive/finie, représentation exacte de sampledAt + duration, durée
strictement inférieure au restant de l'engagement, terminal fini et au repos.
Le backend garde les clés du reçu, l'authentification des owners, les formes
invalides et les capacités exclues. Le contrôle d'horloge est spécifique à
GroupStop ; verifyCoordinatedContinuations reste le vérificateur générique,
avec les mêmes hypothèses et la même séparation continue. Un succès ne modifie
aucune observation et n'autorise pas à jouer une trace après mutation du monde.
En présence de plusieurs entrées invalides, la priorité des diagnostics peut
changer avec l'ordre du contrôle de l'engagement ; les préconditions restent.

Alternatives écartées : recopier la classe de trajectoire dans JNI, interpoler
le freinage entre les seuls endpoints, renforcer sans nécessité les contraintes
de tous les sweeps. [ISO basic.life](https://eel.is/c++draft/basic.life) motive
les emprunts, [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
les références/callbacks propres au backend, [SWIG Java](https://www.swig.org/Doc4.3/Java.html)
les projections et règles de propriété explicites. Ces sources ne qualifient
pas les bornes physiques fournies par l'hôte.
[Validation ciblée](build.md#native-endpoint-trajectories). Le raccord JNI
GroupStop reste à réaliser sur cette primitive et le vérificateur commun.

<a id="jni-group-stop"></a>
## Preuves d'arrêt JNI et préparation partagée — T172 P46 (JNI39/C25)

Contexte U02/U03/U04/U07/U25. NativeGroupStop reçoit les valeurs publiques des
deux formes, population partagée ou acteurs bruts. BoundExecution authentifie
les vrais propriétaires. L'engagement vient de l'autorité ayant appliqué le
dernier reçu, avec sa clé, son monde et son horloge. checkCoordinatedStop et
EndpointTrajectory possèdent les préconditions et les extrémités dans le kernel.
verifyCoordinatedContinuations effectue la preuve continue existante.

group_proof partage avec GroupStart le préflight, la lecture des membres,
l'emprunt des owners, la construction de population et la synthèse des quotas.
La forme partagée vérifie son epoch en O(1). Pour A acteurs et G membres, la
forme brute décode A+G records, en O(1) références locales par ligne, puis utilise
l'index et le sweep natifs avec leurs propres complexités. Les trois vecteurs
d'arrêt sont O(G), réservés une fois dans la même PMR. Le stockage de conversion
O(A) est libéré avant le sweep, après copie possédée par l'index. Son pic reste
comptabilisé dans le même plafond. List.get, callbacks, allocateur et JVM sont
des coûts supplémentaires explicites.

Chaque trace conserve une référence JVM globale jusqu'au retour synchrone.
Ces G racines JVM ont une représentation native fixe sous quota ; le stockage
de la VM reste hors PMR. Chaque requête de bornes reçoit les crédits restants,
débite le travail déclaré et garde la première exception de l'hôte. La primitive
native vérifie les bornes des extrémités. Call protège les owners des mutations
réentrantes. La fermeture des références et des emprunts intervient aussi après
échec. La preuve précède la demande d'interruption ; l'hôte publie ensuite les
commandes et reçus sous les observations ayant servi à la preuve.

Alternatives examinées et écartées pour leur coût de maintenance ou leurs
garanties insuffisantes. Recopier la préparation de GroupStart multiplierait les
lecteurs. Reconstituer l'engagement depuis un rapport perdrait son autorité.
Interpoler entre les extrémités inventerait une trajectoire. Conserver des
références JVM dans le contrat natif couplerait les futurs langages à Java.
Les emprunts suivent [ISO basic.life](https://eel.is/c++draft/basic.life), les
références et exceptions [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
les politiques de proxy et de propriété [SWIG Java](https://www.swig.org/Doc4.3/Java.html).

Les deux nouveaux exports restent manuscrits et utilisent les records publics
existants. Les façades globales GroupStart/GroupStop consomment encore C25 en
attendant la fermeture cohérente de leurs captures. Le lot qualifie les vrais
plans et un engagement de session incrémentale. L'arrêt d'un monde de steering
local conserve son refus UNSUPPORTED. Les bornes hôtes, la publication atomique
et la stabilité des entrées pendant l'appel restent des obligations de l'hôte.
[Qualification ciblée](build.md#jni-group-stop).

<a id="jni-steering-registry-factory"></a>
## Création du registre depuis les limites publiques — T172 P46 (JNI40/C25)

L'inventaire U03/U04/U05/U25 des captures publiques a révélé un prérequis
manquant. BoundSteeringRegistry possédait les opérations de registre, avec une
entrée adoptant un owner préconstruit. create(SteeringRegistry.Limits) construit
maintenant le même owner depuis les limites du SDK, puis publie sa façade avec
cleanup en cas d'échec de publication Java. Les recettes et programmes utilisent
ce registre dans de vraies phases physiques Ground et Volume.

RegistryControls appartient au contrat technique C++ du backend. Le producteur
controls existant dérive son record Java et son codec JNI depuis ses champs.
La sélection ajoute un type et une cible ; les champs et signatures sont lus par
Clang. registryEntryBytes est utilisé pour le débit réel de add et les métadonnées
exposées. Pour E extensions et K octets de clés UTF-8, la création calcule
E × entryBytes + K en O(1), avec arithmétique vérifiée. Cette enveloppe borne le
payload logique déjà compté par le registre. Les nœuds de map, métadonnées
d'allocateur, objets JVM et données hôtes restent hors de cette mesure.

maximumWireBytes borne les trois scalaires logiques de setup natif ainsi que
la conversion de chaque appel. Le rapport de création annonce setupBytes ;
les opérations existantes conservent leurs compteurs de conversion. Ces octets
ne décrivent pas un buffer C25. Les limites d'entrées/clés, crédits de setup et
lectures de callbacks viennent des paramètres publics. La taille du propriétaire
fixe vient du C++ et inclut son contrôle d'état pour la création native.

Les alternatives écartées consistent à ressaisir les tailles dans Java, allouer
un registre de transport intermédiaire ou relever une limite arbitrairement.
La lecture des déclarations suit [Clang](https://clang.llvm.org/docs/LibTooling.html),
les références/threads/exceptions [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
les durées de vie [ISO basic.life](https://eel.is/c++draft/basic.life).
[SWIG Java](https://www.swig.org/Doc4.3/Java.html) motive les politiques de proxy
et de propriété explicites ; ce nouveau record utilise le producteur controls.

La fabrique globale SteeringRegistry.create reste C25 pendant la fermeture de
son groupe de consommateurs. Les créations publiques de modèles, catalogues,
préparation, profils et contextes doivent basculer avec leurs captures, registres
et choix compatibles. Ce lot complète cette dépendance et génère ses contrôles.
L'export JNI des métadonnées et l'adaptation de création restent manuscrits.
[Qualification ciblée](build.md#jni-steering-registry-factory).

<a id="binding-session-cancellation-design"></a>

## Projeter un contrat de session depuis le noyau

T172/P46, U25. RFUI place la génération JNI, les conversions et le paquet
Java dans `bindings/java`, avec une cible native indépendante. Son générateur
part des déclarations Java et de leurs fragments C++. Pour RGN, le DSL C++
définit le contrat. Le paquet C est une projection publique de ce contrat
et son en-tête installé sert d'entrée à la génération des déclarations Rust.
Le JNI Java délègue aux mêmes propriétaires C++ et confine les références de
la JVM. Une façade idiomatique exprime les règles de durée de vie, d'erreur et
de composition de son langage.
[Organisation RFUI](https://github.com/Melon-Trick/RFUI/blob/f2510de74684dde3235e58910eaabc1970b84088/bindings/README.md),
[Wasmtime C API](https://docs.wasmtime.dev/c-api/),
[bindgen](https://rust-lang.github.io/rust-bindgen/),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

Le premier raccord audité est l'annulation de planification. Java réutilise
son appel JNI existant. Le paquet C ajoute un appel qui contrôle le
confinement et le pointeur de sortie avant de déléguer à la session native.
Sa déclaration, son export et son empreinte de session suivent le générateur
C. Le consommateur Rust régénère sa déclaration depuis le paquet. La session
noyau retire la proposition et conserve l'autorité d'exécution ainsi que les
reçus à régler. Assimiler l'annulation à la fermeture ou à une interruption
confondrait la vie de la requête et l'effet déjà publié chez l'hôte.
[Contrat et validation](build.md#session-planning-cancellation-bindings).

Pour chaque prochain raccord, vérifier le terminal natif, les consommateurs
des paquets et les garanties de durée de vie, erreurs, crédits et effets.
Générer les déclarations, layouts et inventaires à partir des entrées déjà
possédées. Le code manuscrit doit correspondre à une politique de frontière
ou à l'API idiomatique. Un autre langage peut prendre le paquet C lorsqu'il
couvre son parcours et écrire sa façade sans compiler Java. Un pont C
obligatoire pour Java demanderait de requalifier les références, callbacks
et copies. Une projection directe des types C++ vers chaque langage
dupliquerait la frontière de propriété. Reconsidérer le pont obligatoire si
un parcours réel démontre un gain de maintenance et conserve les coûts
et garanties JNI. La compatibilité de distribution du paquet C reste à
qualifier séparément de sa disponibilité pour bindgen.

<a id="binding-live-engagement-design"></a>

## Lire une phase engagée depuis le paquet C

T172/P46, U25. Le rapport d'exécution renseigne l'état de l'autorité. Le
terminal `MovementExecution.engagement` exige également un reçu confirmé,
une observation de cette autorité et des révisions physiques cohérentes.
Les commandes en attente et les arrivées terminales exposent chacune
d'autres faits. Reconstituer un engagement depuis ces sorties contournerait
le prédicat natif. Le paquet C projette donc le terminal de l'autorité
autonome et celui de la session via le codec commun.

Le premier appel copie observation, séquence et durée restante issues des
accesseurs C++. Une requête bornée vérifie, sur le même handle, la séquence
et l'observation identifiée par l'autorité, la source, le corps, la version
et le temps. La définition des observations exige des versions uniques
tant qu'elles sont vivantes. Un reçu en attente, une interruption ou une
dérive de révision peut rendre le terminal indisponible. Le calcul utilise
les données natives de cette phase et ses propres crédits/scratch, puis
rend une enveloppe continue de la référence. Le consommateur doit ajouter
l'étendue et la pose du corps, et passer par une admission pour publier
des effets coordonnés. Le paquet offre une lecture synchrone. Un
snapshot détaché comme celui de Java permettrait des calculs historiques
et prolongerait la vie du modèle et de ses rappels. Un pointeur emprunté
exposerait la durée de vie interne de la phase. La copie avec vérification
du reçu répond au besoin de lecture de la phase courante en coût fixe à la
frontière, hors rappel et scratch, sans propriétaire à libérer.
[Wasmtime, conventions C de propriété](https://docs.wasmtime.dev/c-api/wasm_8h.html),
[Rustonomicon, FFI et types opaques](https://doc.rust-lang.org/nomicon/ffi.html),
[Detour, résultats bornés dans les buffers appelants](https://github.com/recastnavigation/recastnavigation/blob/main/Detour/Include/DetourNavMeshQuery.h).

<a id="binding-session-stop-design"></a>

## Lire l'arrêt confirmé d'une session C

T172/P46, U25. Un reçu d'interruption appliqué rend à l'hôte l'autorité sur
le corps. `NavigationExecutionOwner::stopped` restitue les faits conservés
par le noyau, avec l'observation et la révision de l'exécution arrêtée.
La session C projette ces deux accesseurs via le lecteur Clang partagé
des vues du paquet C. La copie est de taille fixe et l'appel ne
conserve aucun modèle. Avant confirmation, après remplacement de
l'autorité ou après une arrivée ordinaire, le terminal ne fournit pas
d'arrêt. La demande de reprise reste soumise aux règles natives de
fraîcheur, de graphe, de monde et de raccord.

Reconstruire le départ depuis la dernière commande supposerait que l'hôte
l'a appliquée à la pose attendue. Réutiliser l'état d'arrivée confondrait
l'achèvement normal et l'arrêt intermédiaire. Un handle de preuve à la
manière du DSL Java permettrait de composer un autre plan. Ici, le
consommateur fait repartir la session qui détient déjà la preuve.
[ROS 2, états de demande et résultat d'annulation](https://design.ros2.org/articles/actions.html),
[Detour, corridor mis à jour depuis la position observée](https://github.com/recastnavigation/recastnavigation/blob/main/DetourCrowd/Source/DetourPathCorridor.cpp),
[Wasmtime, durées de vie et conventions des sorties C](https://docs.wasmtime.dev/c-api/wasm_8h.html).

<a id="binding-package-qualification-design"></a>

## Qualifier les paquets de bindings sur la plateforme hôte

T172/P46, U25. La commande de développement commune appelle les tâches
Gradle de session JNI de la plateforme, puis les contrôles CTest du
noyau et des exports. Le banc Rust configure ses deux consommateurs
sur le répertoire CMake exact du paquet C installé par cette même
commande. Cette séquence exerce le chargement Java et le lien Rust
indépendamment des tests de projection dans le dépôt.

Chaque sélection CTest est exacte et exige un cas présent. Les arbres
par plateforme sont réutilisables. La commande sélectionne un seul
exécutable de contrat du noyau et un banc Rust par famille, et ne
publie aucune archive. Le déclenchement Linux se trouve dans le
workflow existant avec l'option `bindings` et un budget de temps.
Ajouter ces commandes au contrôle racine ferait compiler les paquets
à chaque push, y compris pour un changement sans rapport. Scinder les
commandes entre la CI et le poste local rendrait les sélections et
les chemins d'installation susceptibles de diverger. Le périmètre
ouvre une qualification répétable pour ces contrats. La matrice
complète et l'exécution Linux restent des preuves distinctes.
[GitHub Actions, workflow_dispatch et entrées](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax),
[Gradle, tâches explicites et options](https://docs.gradle.org/current/userguide/command_line_interface.html),
[CTest, sélection et erreur en l'absence de test](https://cmake.org/cmake/help/latest/manual/ctest.1.html),
[bindgen, prérequis Clang et Rust](https://rust-lang.github.io/rust-bindgen/requirements.html).

<a id="regional-refinement-accounting-design"></a>

## Rendre le coût du raccord régional observable

T172/P46, U07/U08/U25. Le trajet abstrait produit des arcs. Leur
résolution demande les ancrages et le lien au fournisseur. Le plan
physique charge et valide le détail, puis l'hôte règle l'exécution.
`AgentPlanRequest` ouvre les plans locaux ou réparables. Le raccord
régional direct utilise déjà `NavigationBuilder` et son plan natif
ordinaire. Il a ses propres réglages de limite et de vue régionale.

L'appelant a besoin de distinguer une recherche de détail coûteuse
d'un raccord physique coûteux. Le compteur du raccord mesure la
mise en cache du chemin lorsqu'elle a lieu et la résolution de
l'étape. Le noyau réparable relève la différence de son grant autour
de `resolveRegionalStep`, en O(1) temps et espace pour les relevés,
hors opérations du fournisseur et préparation. Le binding ajoute
uniquement le travail de cache mesuré avant l'appel. En mode
réparable, le compteur reste un sous-total du même grant. En mode
direct, la recherche et la préparation ont deux grants. Java
restitue le sous-total dans le résultat et, quand la résolution
échoue avant création du plan, dans le diagnostic d'échec.

Soustraire le rapport Java après préparation mélangerait la
résolution et le chargement dans le cas réparable. Créer un grant
de diagnostic permettrait de changer les limites et l'ordre des
refus. Le rapport seul ne rend pas la composition des profils
régionaux équivalente à celle des plans locaux. La compatibilité
du profil avec les modèles fournis par les régions reste à auditer.
[Nav2, actions de planification et de suivi](https://ros-navigation.github.io/mkdocs.nav2.org/lyrical/configuration_and_development/navigation_plugins/),
[Detour, corridor et résolution locale](https://github.com/recastnavigation/recastnavigation/blob/main/DetourCrowd/Source/DetourPathCorridor.cpp),
[PostgreSQL, compteurs par étape et coûts inclusifs](https://www.postgresql.org/docs/current/using-explain.html).

<a id="regional-profile-capture-design"></a>

## Capturer un profil commun pour le raffinement régional

T172/P46, U07/U08/U25. Une fenêtre régionale charge des ancrages et
des transitions définis par son fournisseur. Le constructeur C++
consomme déjà une `NavigationConfiguration` résolue pour la recherche
physique, les contrôles de mouvement, la séquence et l'exécution.
`RegionalRefinement.Profiled` capture cette même configuration à
l'ouverture JNI. `WindowLimits` décrit le travail et les plafonds de
résolution, de transfert et de chargement propres à l'étape.
Une vue de réparation demande la révision effective du profil et
retient sa configuration pour les fenêtres suivantes. Les bornes de
recherche du profil restent distinctes de celles du trajet abstrait.

Le fournisseur déclaratif Java possède les modèles de ses arcs. Le
raccord refuse une sélection de modèles, même vide, si le fournisseur
ne peut pas l'appliquer. Le contrat C++ lui donne une [capacité explicite](#regional-catalogue-policy-design).
Le raccord direct contrôle
ce contrat avant résolution des ancrages. Le raccord réparable le
contrôle avant ouverture de la recherche. Copier les quelques
valeurs du profil dans `RegionalRefinement.Settings` perdrait les
sections et leur provenance. Appliquer virtuellement les filtres aux
arcs fournis supposerait des identités et des capacités que le
fournisseur ne déclare pas. Le contrat de chargement reste explicite.
Le registre de recherche intégré sert de choix par défaut. Une sélection
explicite suit le [contrat du registre régional](#regional-search-registry-design).
[Nav2, paramètres et choix du planificateur](https://ros-navigation.github.io/mkdocs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/configuring_planner_server/),
[Detour, filtres appliqués à la recherche](https://recastnav.com/classdtQueryFilter.html),
[MoveIt, requête et pipeline de planification](https://moveit.picknik.ai/main/doc/examples/motion_planning_pipeline/motion_planning_pipeline_tutorial.html).

<a id="regional-domain-policy-design"></a>

## Appliquer la permission de domaine aux fenêtres régionales

T172/P46, U08/U25. La géométrie régionale JNI sait si elle construit
une source Ground ou Volume. Elle transmet ce domaine avec la source
et sa révision. Le noyau vérifie chaque région acquise avant de joindre
ses états. Une fenêtre préchargée peut être restreinte par le profil
si ses régions satisfont la restriction. Un profil avec filtre refuse
une source dont le domaine reste indéterminé. Les sources non typées
restent utilisables avec les deux domaines ouverts.

La permission est celle des sources d'ancrage. La validation des
trajectoires et du port reste physique. La fenêtre garde sa permission
jusqu'au règlement. Un transfert exige que la fenêtre suivante porte
la même permission, même si elle serait valide sous un autre profil.
Les coûts de comparaison et de stockage sont fixes pour une ou deux
régions. Le chargement du fournisseur précède la lecture de cette
information et reste débité au budget de fenêtre. Le trajet abstrait
peut encore proposer une région exclue. Anticiper ce refus dans le
graphe global demanderait de propager la capacité à ses arcs et à ses
révisions. Déduire le domaine depuis la pose ou le modèle d'un port
confondrait les rôles d'une source avec la physique du corps.
L'application d'un catalogue de mouvements reste séparée. Les
fournisseurs ne garantissent pas encore des identités de sélection
communes pour leurs transitions et leurs ports.
[Detour, permissions de traversée](https://recastnav.com/classdtQueryFilter.html),
[Nav2 Route Server, graphe et filtres d'arcs](https://ros-navigation.github.io/mkdocs.nav2.org/lyrical/configuration_and_development/configuration_guide/core_servers/route_server/configuring_route_server/),
[OMPL, validation des états et des mouvements](https://ompl.kavrakilab.org/stateValidation.html).

<a id="regional-search-registry-design"></a>

## Choisir le registre de recherche physique régional

T172/P46, U07/U08/U25. `RegionalRefinement.Profiled` peut sélectionner le même
propriétaire de recherche statique que les plans locaux. Le profil fournit la
clé et les limites. Le registre fournit la fabrique de la fenêtre physique.
Le trajet global continue d'utiliser la stratégie choisie à son ouverture.
La réparation retient le registre de la fenêtre avec le profil. La fermeture
du registre Java est refusée tant que cette capture ou une requête hôte le
retient. L'enregistrement conserve ses quotas et une clé existante ne peut
pas être remplacée. Les entrées sans sélection partagent le registre intégré.

Le précontrôle du registre précède les chargements côté noyau. JNI l'applique
aussi avant la résolution d'un pas ou le lancement d'un guide réparable.
Une clé absente rend `unsupported` en Java, avec le diagnostic de stratégie
typé en C++. La vérification ne construit aucun solveur, ne copie aucune clé
et n'appelle aucun fournisseur. La capture native ajoute une référence de
taille constante. Les quotas de fabrique, de délégation et de recherche de la
fenêtre continuent de s'appliquer à leurs opérations respectives.

Utiliser le registre physique pour le graphe global mêlerait les contrats de
topologie et de géométrie. Un second inventaire Java risquerait de diverger du
registre natif. Une création de solveur spéculative pourrait appeler l'hôte
ou consommer des ressources de recherche. Le registre régional concerne la
recherche statique locale. Le catalogue des mouvements demeure un contrat
distinct. [Nav2, sélection de planificateur](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/configuring_planner_server/),
[ISO C++, recherches hétérogènes](https://eel.is/c++draft/unord.req),
[Oracle JNI, portée des références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

<a id="regional-catalogue-policy-design"></a>

## Appliquer le catalogue résolu aux fenêtres C++

T172/P46, U07/U08/U19/U25. `RegionalMovementProvider.loadSelected` reçoit la
sélection résolue avec ses règles de génération. Le fournisseur peut construire
sa source à partir de `movementChoices()` ou déclarer un sous-ensemble fondé
sur les clés du profil. Les fournisseurs historiques retournent `unsupported`
par défaut. La complétude reste celle des arcs que le fournisseur garantit pour
cette sélection et cette révision. Les caches couvrent cette même sélection.

Le port et le raccord depuis un arrêt exigent le même objet modèle que le
profil, sa révision courante et une durée sélectionnée. Un refus de port
précède le chargement. La préparation vérifie aussi chaque phase choisie et le
lissage vérifie les nouvelles phases avant publication. Les contrôles physiques
de l'hôte restent nécessaires pour chaque candidat. Le coût du contrôle est
linéaire en entrées et durées comparées, avec mémoire temporaire fixe. La
fenêtre et la vue réparable retiennent une référence au profil. Le transfert
entre fenêtres compare l'identité de la table immuable en temps constant.

Accepter une simple révision de modèle permettrait de confondre deux objets
différents. Recopier les clés sur tous les arcs ajouterait une représentation
dont les sources construites avec les modèles résolus peuvent se passer. Les
sources JNI qui reconstruisent leurs modèles restent refusées sous sélection.
Les [fournisseurs JNI avec références](#regional-catalogue-jni-design) résolvent
leurs choix dans ce même profil avec les budgets existants.
[Detour, liens explicites](https://recastnav.com/structdtOffMeshConnection.html),
[Nav2, métadonnées d'arcs](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/route_server/configuring_route_server/),
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/stateValidation.html).

<a id="regional-catalogue-jni-design"></a>

## Références catalogue des régions et des ports Java

T172/P46, U07/U08/U19/U25. Un `RegionalGeometry.ProfiledProvider` déclare le
sous-ensemble des mouvements de chaque région Ground ou Volume. Un
`RegionalRoute.CataloguePort` déclare la référence et la durée d'un passage.
Chaque `RegionalMovementReference` associe une clé existante à la révision
du modèle attendue. Sans profil, la résolution du guide peut exposer cette
révision comme métadonnée. La résolution physique utilise le profil capturé
pour obtenir le modèle qui sera validé dans le noyau. La réparation utilise
sa propre capture pendant tous les lookups.

Les comparaisons de clés et de choix reprennent le contrôle des compositions
locales. Les octets de clés de région sont débités du transfert. Le lookup de
port reprend sa borne temporaire et le travail du guide. La sortie conserve
le modèle résolu et la révision attendue, avec un espace fixe. La clé ne vit
que dans le rappel. Les identités des régions, des arcs et des modèles restent
distinctes. L'autorité conserve la sélection dont proviennent ses fenêtres.

Déduire la clé d'un identifiant d'arc confondrait le graphe avec le modèle.
Construire un modèle à partir d'une deuxième description contournerait la
sélection et ses surcharges. Une autre option serait de retenir le texte de
chaque port pour le lookup physique. Résoudre dans la portée du rappel ne
retient que les données nécessaires au port. Les ports et les raccords de
reprise appliquent la durée de leur entrée nommée.
[Detour, identifiants de liens](https://recastnav.com/structdtOffMeshConnection.html),
[Nav2, métadonnées d'arcs](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/route_server/configuring_route_server/),
[Oracle JNI, portée des références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

<a id="regional-catalogue-stop-design"></a>

## Raccord régional sélectionné après un arrêt confirmé

T172/P46, U07/U08/U19/U25. `Departure.selected` associe une référence de
mouvement et une durée à l'exécution arrêtée et à une observation. La clé
et la révision sont résolues dans la sélection capturée par le profil de
la fenêtre. Le port et le raccord vérifient chacun les durées de l'entrée
nommée. Deux entrées qui partagent le même objet modèle peuvent ainsi
autoriser des durées différentes. Un raccord déclaré avec un nouveau
modèle cubic reste disponible pour les profils historiques sans catalogue.

Le crédit et la mémoire de préparation couvrent les vérifications de clé.
La lecture UTF-8 utilise le plafond de transfert de la fenêtre. Pour U
unités UTF-16, K octets UTF-8, M entrées sélectionnées et D durées de
l'entrée nommée, le décodage, la recherche et la vérification coûtent
O(U + K + M·K + D) et ajoutent O(K) de mémoire temporaire native sous le
quota existant. Ces coûts excluent la VM, les rappels de modèle et le
contrôle physique. Aucun nom, guide ou ancien propriétaire n'est retenu
dans la nouvelle autorité. Le rapport de préparation expose le travail
consommé en cas de refus.

Déduire la permission de la seule révision ou de l'objet modèle permettrait
à une clé de prendre une durée autorisée par un alias. Utiliser le crédit du
guide mêlerait le choix abstrait et la préparation physique. Résoudre le
modèle dans le profil laisse au noyau la validation du reçu d'arrêt, de
l'observation et du raccord dans le monde courant. La reprise directe part
du même but abstrait et publie une nouvelle autorité. La projection Java
de la reprise sur un guide réparable reste à raccorder.
[Detour, identité des passages](https://recastnav.com/structdtOffMeshConnection.html),
[Nav2, métadonnées des transitions](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/route_server/configuring_route_server/),
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/stateValidation.html),
[Oracle JNI, portée des références](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).
