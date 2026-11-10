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

Aucun mécanisme d'assemblage nouveau n'est encore choisi dans P36. L'analyse et
la décision sourcée précèdent son implémentation ; les owners existants sont le
point de départ, pas une raison d'ignorer une lacune réelle.

#### Décision P36a — requête native possédée et deux terminaux explicites

Audit : AgentPlanRequest possède seulement body/from/goal ; NavigationBuilder::open
ne compose pas un profil ni une session. NavigationSession sait déjà réparer,
admettre, suivre et reprendre après arrêt observé. NavigationBuilder possède les
providers et les overloads qui retiennent leurs inputs. Les quatre chaînes Java
sont encore des façades par domaine. PathFollowingSettings possède déjà les caps
de recovery, sans être une politique globale de reprise dans le profil.

Étendre AgentPlanRequest avec usingProfile(NavigationProfile), in(shared world)
et planning(shared snapshot). Capturer les deux snapshots de profil par partage
immuable et les mondes par shared_ptr, conserver from/goal par valeur. Le profil
reste intact et ses provenances/permissions ne sont pas résolues une seconde fois.
Une entrée world explicitement nulle reste invalide ; elle ne réactive pas le
monde du builder. Le corps demandé doit correspondre à celui du builder s'il est
présent. Un builder sans body peut prendre celui de la requête avec son monde.

Deux terminaux réels : builder.open(request, revision, grant, memory) ouvre le
plan statique avec profile.configuration ; builder.openSession(request,
sessionRevisions, grant, memory) ouvre la session avec profile.repair, ou avec
la configuration principale si elle est elle-même incrémentale. Un profil statique
sans repair refuse explicitement openSession. Aucun choix automatique d'un type
d'owner, deuxième moteur de session ou nouvelle autorité. Les registries/providers
restent sélectionnés sur le builder existant ; leurs overloads empruntés gardent
leur contrat, les overloads possédés retiennent leurs inputs dans le résultat.

L'application est locale à l'ouverture : un scope de composition garde le builder
original contre la réentrance et copie son état fixe, puis applique les entrées
possédées avant de déléguer à build/buildSession. Retraiter les pins temporaires
avant le dernier contrôle du garde ; un callback réentrant refuse la publication,
sans retry ou remboursement de grant. Les corps, extrémités et versions sont copiés
avant callbacks. Les nouveaux champs n'introduisent aucune allocation de tables,
copie de géométrie ou scan de catalogue ; O(1) état/adaptation et acquisitions de
snapshots, hors recherche, construction des providers, PMR et retrait dernier owner.

Alternatives : objet runtime Navigation parallèle exclu (owners concurrents),
copie de builder dans une requête durable exclue à ce stade (spans/registries
empruntés non capturés), union automatique plan/session exclue (protocole public
opaque), réutilisation Java comme définition du DSL exclue. Cette unité prépare
la grande chaîne native sans annoncer le terminal request.open autonome : la
capture des providers/registries et la politique de reprise globale restent P36,
puis leur parité C/Java. Elles ne sont ni supprimées ni remplacées par ce raccord.

Trois travaux indépendants revérifiés avant code le 10 novembre :
[C++ Core Guidelines I.4/ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i4-make-interfaces-precisely-and-strongly-typed),
[WG21 range adaptor objects](https://eel.is/c++draft/range.adaptor.object) (détention
explicite des arguments liés, comparaison seulement, pas import de ranges récent),
[Abrahams exception safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html)
(publication et invariants au refus). Ces sources soutiennent la composition,
pas une stratégie de recherche ou une nouvelle syntaxe imposée.

Validation déclarée dans tools/test/DEVELOPMENT.md : cinq catégories natives
composition, ownership, validity, resources, execution. Ground/Volume, statique
et session, profils source détruits, mondes distincts, réentrance, quotas exacts/
insuffisants, réparation et arrêt/reçus sur même autorité. Régressions directes
de NavigationBuilder::open/buildSession et profils ; arbres Windows/Linux réutilisés,
pas campagne Studio/Paper/Java sans modification de ces contrats.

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
