# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. L'utilisateur demande des bindings professionnels,
multilangues et maintenables, avec le même contrôle que le C++, en citant RFUI.
[Frontière, alternatives et sources](docs/architecture.md#generated-language-bindings).
Les headers C++ font autorité ; le backend ajoute sélection et politiques de
propriété/type, sans miroir de champs/API, ni algorithmes ou résolution Java.
Le résultat requis reste la parité publique complète et le retrait des chemins
sans consommateur ; une génération expérimentale ne clôt pas P46.

Les preuves [owner/uint64](docs/build.md#generated-owner-probe) et
[valeurs/callbacks empruntés](docs/build.md#generated-callback-probe), leurs
[décisions](docs/architecture.md#generated-callback-probe) et limites sont archivées.
Réutiliser le banc et les mécanismes existants. Aucun générateur n'est adopté
globalement ; les autres formes et la migration du SDK restent obligatoires.
Ne pas recopier le journal des lots clos ici.

#### Étape active — chaînage natif, snapshots partagés et fermeture vérifiée

**Prochaine action concrète : partir des vrais NavigationProfileBuilder et
NavigationProfile (navigation/profile.h), inventorier leurs valeurs/captures et
qualifier une sous-chaîne réelle avec retour au même builder et partage du vrai
snapshot.** Choisir une tranche cohérente du DSL existant, pas un faux builder
créé uniquement pour le générateur. Les setters/builds/résolutions restent C++.
Préparer ensuite la fermeture refusée d'une vraie autorité ; ces trois formes
sont des critères d'adoption, pas des options à supprimer pour clore le jalon.

Décisions avant implémentation du lot : exporter la vraie sous-chaîne Routing
(domains/search/commonRepair/repair/end), status/statistics/build du builder ;
classer explicitement les autres sous-chaînes comme différées. Un hôte fixture
C++ fournit l'entrée commune capturée, sans défaut ajouté au kernel ou au SDK.
Les configurations de routage, révisions et quotas du lot restent des entrées
Java typées venant des headers. Les vues Java délèguent enter/leave au même
NativeOwner parent, sans pointeur public, registry de racines ou état de close
par vue. L'enveloppe native conserve une seule copie du proxy Routing (sa seule
donnée est la référence au parent) ; la génération refuse un proxy devenu stateful.
Le résultat possède le vrai NavigationProfileBuild et le propriétaire de son
upstream, sans retenir le builder ou son crédit. share copie les vrais snapshots
C++ et vérifie leur partage de configuration, pas une reconstruction Java.
La publication réutilise publishPeer jusqu'à construction Java complète ; une
publication refusée ne déscelle pas le builder et ne renouvelle pas son grant.
Alternatives écartées : owner natif alloué par sous-chaîne, finalizer, conservation
d'un proxy sans parent, remise à zéro des budgets ou nouveau shared_ptr du profil
entier. Sources : Clang AST, SWIG Java, Oracle JNI et ISO shared_ptr ci-dessous.
Ce lot ne qualifie ni tout le DSL ni close d'autorité, qui restent obligatoires.
SWIG4.5.1 refuse les déclarations de compteurs avec plusieurs initialiseurs {}.
Ne pas changer les headers du kernel pour son parseur : émettre depuis l'AST
Clang une projection de déclarations sélectionnées, sans corps ni initialiseurs,
pour son frontend. Le C++ produit inclut toujours les vrais headers et javac -h.
Cette projection est générée, pas une seconde API manuscrite ou du code runtime.

Questions techniques à trancher avec preuves avant code : graphe des types et
collections nécessaires ; string_view et copie bornée des clés ; retours self,
proxies de sous-chaîne et parent fermé/scellé ; ownership des entrées capturées,
PMR et budgets de setup/build ; partage immuable réel sans copie des tables ou
renouvellement de grant ; rollback de publication. Une référence C++ ne dit pas
à elle seule si Java doit posséder, partager ou emprunter la valeur.

Réutiliser NativeOwner/Call/GlobalReference/QueryScope et les contrôles natifs.
Les sous-chaînes ne doivent jamais conserver un pointeur utilisable après la
fermeture de leur parent. Capturer le vrai owner natif avant la fin d'emprunt ;
les snapshots ne retiennent pas de crédit de setup. const/shared_ptr ne prouvent
pas la sûreté concurrente d'un modèle hôte ; préserver son contrat de thread.
Les retours typés et les conversions restent dérivés des vrais headers.

Pour le close vérifié, examiner CoordinationPermitRegistration et
MovementExecution : engagement/permis/commande en attente ne disparaissent pas
par destruction d'un wrapper. Produire le refus à partir de l'état natif et
prouver un règlement par vraies commandes/reçus/observations, sans setter de test
qui invente un état engagé. Pas de callback hôte au cleanup, abandon silencieux,
transition implicite, grant neuf ou faux stop pour libérer un handle.

Sources indépendantes à reconsulter avant les choix de politique :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared).
Documenter ici décision, raisons, alternatives et limites avant implémentation.
La délégation d'architecture s'applique ; pas de nouvelle validation utilisateur
pour chaque API ou détail technique dans le produit convenu.

#### Qualification et critères de poursuite

Fixer les scopes exacts dans tools/test/DEVELOPMENT.md avant chaque lot, trois à
cinq catégories significatives : génération/dérive ; composition/résolution
réelles ; ownership/parent fermé/publication ; ressources/versions ; consumers
C++ et Java. Pour une autorité : close refusé, état retenu, règlement observé et
fermeture terminale, y compris erreurs hôtes. Tester le composant et ses seules
régressions directes, Windows puis Linux JDK25/-Xcheck:jni. Ne pas compter un
consommateur Linux comme qualification d'un producteur SWIG Linux.

Le frontend expérimental actuel combine Clang22 sous WSL et SWIG4.5.1 Windows ;
sorties partagées/vérifiées. Ne pas intégrer ce banc en production sans régler
outillage/packaging et ses limitations. Conserver les politiques déjà éprouvées
pour leurs formes exactes ; refus explicite de types inconnus, pas de handles
opaques générés silencieusement. Une seule bibliothèque JNI par parcours, dont
la liaison est terminée avant chargement ; aucun mux FFM/JNI sélectionnable.

Mesurer code de politique/glue ajouté et code produit effectivement retiré.
Aucune adoption sur le seul nombre d'exports, pourcentage supposé ou benchmark
non mesuré. Rust doit consommer le contrat C++ via un backend adapté (CXX/autocxx
ou surface C générée à comparer), sans JNI, module vide ou promotion de C25.
RFUI reste une référence de packaging/contrôles/retention ; Java ne devient pas
la définition du DSL. Préserver opérateurs/conditions et les exigences U25.

La registration physique des permis, les autres terminaux coordonnés, sources
custom, recherche/incrémental custom, sampler, factories et basculement cohérent
du DSL restent requis. JNI2/C25 dans l'unique rgn_java ; les familles historiques
restent FFM pendant migration. Une rupture publique exige son garde de version ;
les constructeurs JNI2 existants ne changent pas implicitement. Auditer builds,
CI, scripts, tests et docs avant retrait des derniers chemins sans consumer.
Ne pas réappliquer le stash ABI26 non qualifié ni le lot manuel retiré.

#### Cycle et ressources

Formatter C++ épinglé write/check et naming sur les commandes finales, modifiés
non parsés explicites ; Java format/tokens/idempotence/imports. Réutiliser les
arbres/objets/libs/classes et ne relinker que les cibles du scope. Main inchangé :
javac/JVM directs. Pas de buildNative/campagne/SDK par essai ou archive brute.
Sorties explicites et bornées sous build, suppression des seules sorties
possédées après contrôle canonique, erreurs disque propagées. Conserver outils,
FlameGraph, Studio/fixtures, licences, worktrees et stashes utiles.
Ne pas modifier/stager docs/edgn/steering.txt ni modifier test/integrations/foxglove.

Après chaque unité validée : archiver contexte/choix/sources/preuves/limites dans
les docs existantes, commit/push segmentés, puis remplacer le bloc actif entier
ici. Pas de journal de tâches closes ou document de stratégie parallèle.
Le jalon P46, le backlog 17/22 et l'objectif global restent ouverts jusqu'à leurs
vrais critères de fin ; ne pas réduire leur périmètre à la preuve courante.
