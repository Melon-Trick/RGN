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

Le raccord de requête est archivé ci-dessous ; le mécanisme du contexte durable
reste à choisir. L'analyse et la décision sourcée précèdent son implémentation ;
les owners existants restent le point de départ.

#### Unité courante — P36b — contexte capturé pour le terminal natif autonome

La [requête native possédée](docs/kernel.md#native-agent-request) compose maintenant
profil/corps/monde/but et ouvre les owners statique ou réparable existants.
[Décisions/alternatives/sources](docs/architecture.md#native-agent-request) et
[preuves ciblées](docs/build.md#native-agent-request) sont archivées.
Cela ne prouve pas une requête autonome qui survivrait à son environnement setup.

Le point à résoudre est la capture des providers et registries. Le builder
actuel conserve aussi des spans et overloads empruntés : le copier dans une
requête durable serait une fausse détention. Ground retient déjà mesh/sampler,
Volume le volume mais pas la table de variants ; movements peut être une liste
empruntée alors que le profil résolu possède déjà son catalogue sélectionné.
Les registries sont sélectionnés par référence et les mondes ont des owners
explicites ; les anciennes durées de vie ne doivent pas changer silencieusement.

Prochaine action : auditer ces entrées et les résultats qui les retiennent,
puis comparer un contexte de composition immuable partagé et une capture
bornée dans le builder existant. Définir quels inputs appartiennent au contexte
partagé, au profil, à la requête et au grant d'ouverture, en évitant clones de
registries/tableaux par agent. Le contexte ne doit être ni un nouveau runtime
ni une deuxième autorité. Consigner les décisions/alternatives/limites et trois
sources indépendantes pertinentes ici avant code.

Le résultat visé reste navigation.agent(body).usingProfile(profile).in(world)
.from(initial).goal(destination), puis terminal explicite ouvrant les propriétaires
actuels. La syntaxe doit suivre des entrées réellement possédées, sans defaults
comportementaux, allocations cachées non bornées ou registre global. Profil
statique et configuration de réparation gardent leurs sélections/provenances.
Une requête ne remplace pas les snapshots/grants d'une autorité engagée.

Les politiques de reprise globale (petite/grande déviation, monde périmé), le
raccord des autres familles et la parité C/Java restent dans P36/T172. Le
MovementSource avancé conserve sa limitation explicite : son contrat ne permet
pas encore d'appliquer le catalogue d'un profil à ses transitions possédées.
Ne pas contourner ce refus ou déclarer le domaine mixte qualifié par Ground/Volume.
Les overloads empruntés encore consommés ne sont pas du code mort à supprimer.

Avant tests, déclarer les trois à cinq catégories du nouveau comportement dans
tools/test/DEVELOPMENT.md ; cibler contexte/requête et régressions directes,
Windows/Linux dans les arbres existants. Pas de campagne globale, nouveau SDK
ou validation utilisateur d'une architecture déjà déléguée.

#### Décision P36b — contexte immuable et terminaux autonomes

NavigationContext est une valeur de composition partagée, pas un runtime ou une
autorité. NavigationBuilder.capture(limits, setupWork, upstream) capture un état
fixe et les seules tables empruntées de setup : M MovementChoice, D durées et V
variants Volume. Mesh/sampler/Volume/source, mondes et snapshots de configuration
restent des owners partagés. Le profil peut rester propre à chaque requête.
Aucune copie de registre/forêt/géométrie par agent.

Ajouter des overloads search(shared_ptr<const SearchRegistry>) et
search(shared_ptr<const IncrementalSearchRegistry>) avec la même sélection
exclusive que leurs homologues empruntés ; repair(shared incremental) conserve
la sélection statique et ajoute explicitement sa famille. Le remplacement de
registries publie les deux pointeurs/owners avant retrait sous garde. Les aliases
hôtes doivent garder les registries stables et sérialiser leurs opérations selon
leur contrat ; const/shared ne garantit pas la sûreté des callbacks externes.

Capture refuse les registries/providers/mondes présents mais empruntés : elle
ne peut pas les cloner ou prétendre les posséder. Les overloads historiques
restent consommés, sans changement de durée de vie. Les entrées absentes qui
appartiennent à la requête (corps/monde/profil) restent absentes, pas des defaults.
Le provider sélectionné et au moins un registry possédé sont nécessaires. Une
capture réussie certifie la détention, pas la faisabilité d'un trajet.

NavigationContext.agent(body) produit AgentPlanRequest et pinne cet état.
request.open(...) et openSession(...) pinne le contexte pendant l'appel, copie
son prototype fixe dans un builder local puis délègue aux terminaux P36a.
Aucun état busy/fault partagé entre requêtes, graphe/solveur/exécution commun ou
renouvellement de grant. Les requêtes sont des valeurs réutilisables ; sources,
mondes, registries et upstreams gardent leurs restrictions de concurrence.
Les résultats retiennent les vrais inputs dont ils ont besoin, pas obligatoirement
le contexte entier : les factories d'extension gardent leur obligation d'ownership.

Les limites publiques maximumChoices/maximumDurations/maximumVariants/maximumBytes
s'appliquent avant copie. Crédit de capture : 1 + M + D + V, sans mesurer CPU ou
les callbacks d'allocation. Payload PMR borné, contrôle QuotaResource séparé ;
utiliser SharedResourceAllocator existant pour garder le PMR jusqu'au dernier
weak_ptr du bloc. O(M+D+V) copie/temps/payload une fois, O(1) handles/état fixe
par requête ; recherche/source/physique, registres/géométrie hérités, modèles hôtes,
allocator metadata et retrait final exclus de ces coûts. Refus atomique, travail
consommé conservé, pas d'artefact disque.

Alternatives exclues : std::function/closures retenant des références implicites,
clonage des registries par requête, nouvel Engine ou copie permanente des mondes,
requête ne retenant qu'un builder à spans pendants, suppression des anciens
contrats encore utilisés. Le contexte conserve uniquement des choix réels ;
les politiques de reprise globale et le binding C/Java restent P36.

Trois sources primaires indépendantes revérifiées avant code le 10 novembre :
[C++ Core Guidelines R.34/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r34-take-a-shared_ptrwidget-parameter-to-express-shared-ownership)
(partage explicite, pointeurs et contrats),
[WG21 allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create)
(allocator conservé/rebind et publication sans effet en cas d'exception),
[Abrahams](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html)
(invariants/ressources après refus). Ces travaux soutiennent le mécanisme, pas
un nouveau solveur ou une certification de concurrence du monde hôte.

Cinq catégories à qualifier : composition Ground/Volume + entrées explicites,
ownership après retrait des sources/contexte, validité/absence/emprunts,
ressources exactes puis insuffisantes, exécution/réparation et isolation des
requêtes. Scope ciblé dans tools/test/DEVELOPMENT.md avant tests. Arbres/paquets
réutilisés, aucun C/Java/Studio/Paper modifié dans cette unité native.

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
