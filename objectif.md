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

Requête et contexte durable sont archivés ci-dessous. Les prochains choix de
composition du suivi/reprise partent des mêmes owners ; l'analyse et la décision
sourcée précèdent leur implémentation.

#### Unité courante — P36c — suivi et politiques de reprise natifs

La [requête native](docs/kernel.md#native-agent-request) et le
[contexte capturé](docs/kernel.md#native-navigation-context) relient maintenant
profil/corps/monde/but aux terminaux autonomes C++ open/openSession. Les
[preuves](docs/build.md#native-navigation-context) et
[décisions/sources](docs/architecture.md#native-navigation-context) sont archivées.
Le contexte partage les owners et capture ses tables une fois ; il ne conserve
aucun solveur, grant actif ou autorité. Ces résultats ne prouvent pas encore la
composition du suivi, des politiques globales de reprise ou leur parité Java.

Prochaine action concrète : auditer les contrats réels de PathFollowingSettings,
PathFollowingBuilder, NavigationPlan/NavigationSession follow,
MovementExecution et reanchorFromStop. Cartographier petites déviations,
grandes déviations et monde périmé vers les mécanismes existants, les diagnostics
et leurs réglages publics. maximumRecoveryPhases est déjà un cap de recovery du
guide, pas à lui seul une politique globale. Ne pas confondre tolérances de
validation physique et décision comportementale de reprise.

Définir ensuite la composition native du profil et des demandes : suivi configuré,
conditions de reprise sur observations fraîches, propriété des données et sélection
des services. Le but reste de composer rejoinPath/stopThenReplan/waitForObservation
sur des opérations réellement disponibles. Le vocabulaire exact vient de leurs
contrats, sans deuxième machine d'autorité, callbacks d'action opaques, cycle de
replanification systématique ou réglages implicites. Les algorithmes restent dans
leurs familles/algorithms et les builders à leur racine.

Consigner avant code chaque décision avec exigences, justification, alternatives,
limites et trois travaux primaires indépendants pertinents. Comparer réutilisation
des réglages/snapshots existants et expression typée d'une politique ; ne pas
multiplier les interfaces/headers par preset. Examiner les APIs physiques et les
refus avant d'ajouter une méthode fluent. Aucune approbation d'architecture
supplémentaire n'est requise dans le produit déjà délégué.

Les invariants restent exacts : une autorité, corps/mondes et modèles hôte réels,
données fraîches sans réhorodatage, interruption puis reçu observé avant reprise
qui remplace une autorité, grants distincts explicites et aucun renouvellement
caché. Planning/current restent séparés. Le catalogue n'est pas appliqué à une
source avancée qui ne sait pas le consommer ; conserver son refus plutôt que
prétendre qualifier le domaine mixte avec les seuls cas Ground/Volume.

Avant tests, déclarer trois à cinq catégories ciblées dans tools/test/DEVELOPMENT.md :
composition/valeurs, propriété/concurrence, validité/substitution, ressources
exactes/insuffisantes et réalisation/reprise/arrêt observé. Réutiliser les hôtes
physiques natifs et arbres Windows/Linux, pas de campagne globale ou SDK neuf.
Puis exposer contexte/suivi/reprise en C/Java depuis les mêmes contrats C++, avec
choix, limites, callbacks, diagnostics et durées de vie équivalents. Le grand DSL
et les autres familles restent dans T172 ; ne pas fermer l'objectif sur ce lot.

#### Décision P36c1 — sous-chaîne native du suivi

L'audit confirme : MovementExecution tente une récupération de guide à une
jonction seulement, avec temps/contact/hostState cohérents, modèles autorisés,
limites de phases/coût et préparation physique réelle. Ce mécanisme ne définit
pas une distance universelle « petite déviation ». Hors de ses capacités ou sur
monde périmé, l'autorité demande interruption et attend ses reçus ; la session
possède déjà reanchorFromStop. Ne pas présenter ces mécanismes comme une politique
globale distance/replanification déjà composée.

Premier raccord nécessaire : NavigationProfileBuilder.following(parameters,
maximumPolicyBytes).linear(key).weights(values).axes(oriented).guideRecovery(cap)
.end(). Les paramètres ont une stratégie vide ; la chaîne possède la sélection,
les poids et les trois clés optionnelles d'axes. Chaque composant variable est
fourni une seule fois ; aucun span n'est retenu depuis le consommateur. Les
sections remplacent le bloc following entier via resolveProfile existant.
Les validations/permissions/provenances et le partage par repair restent natifs.

Un petit owner de données following est alloué sur le PMR de composition seulement
si la section est sélectionnée ; les profils antérieurs ne paient qu'un handle
supplémentaire, pas un jeu de clés/vecteurs par défaut. Réutiliser le contrôle
SharedResourceAllocator et le garde de composition existants. Mutualiser le
remplacement d'une clé bornée avec routing, sans recopier les calculs de suivi.
Append maximumFollowingWeights aux limites C++ (zéro conserve la désactivation
pour les agrégats historiques), et le compteur correspondant aux statistiques.
Les records/signatures C/FFM existants ne changent pas ; leur ancien chaînage
reste consommé. La parité de cette nouvelle section reste à exposer ensuite.

Setup O(K+W), payload borné K clés/W poids et contrôles séparés ; un crédit de
structure par setter, puis crédits de caractères/poids copiés. Adaptation terminale
chargée avant copie et même résolveur. Les allocations standard de transit et
les blocs hérités restent exclus du PMR de setup/RSS ; aucun grant d'exécution,
monde courant ou observation n'est retenu par le profil. guideRecovery expose
seulement le cap existant, pas une action de reprise globale ni une permission
physique. Valeurs physiques, fences et révisions restent obligatoires.

Alternatives exclues : nouvelle policy de mouvement ou copie des algorithmes,
callback opaque d'action, vecteurs/keys empruntés par un profil durable, nom
recovery qui prétendrait résoudre les grandes déviations ou monde périmé.
La politique globale et ses conditions restent P36c2, et non retirées du but.

Sources primaires indépendantes revérifiées avant code :
[C++ Core Guidelines I.4/ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed),
[WG21 allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create),
[Abrahams](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html)
pour propriété, PMR/contrôle et publication/refus ;
[Reynolds 1999](https://www.red3d.com/cwr/steer/gdc99/) pour distinguer sélection,
steering et locomotion. Aucune formule de Reynolds n'est importée dans ce raccord.
La tentative d'URL WG21 mem.poly.allocator n'était pas accessible ; ne pas la
compter comme source consultée.

Cinq catégories ciblées : valeurs/composition, propriété/temporaires,
validité/substitution/sections, ressources exactes/insuffisantes, consommateurs
physiques (dont raccord de guide sur plan Ground/session Volume après smoothing).
Régressions native profile/capture/following et ancienne composition C/Java
pour son contrôle agrandi, arbres/paquets existants seulement. Scope détaillé dans
tools/test/DEVELOPMENT.md avant tests ; aucun Studio/Paper ou campagne générale.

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
