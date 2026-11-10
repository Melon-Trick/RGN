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
