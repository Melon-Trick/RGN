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
propriété/type, sans miroir de champs/API, ni algorithme ou résolution Java.
Le résultat requis reste la parité publique complète et le retrait des chemins
sans consommateur ; une preuve expérimentale ne clôt pas P46.

Les preuves [owner/uint64](docs/build.md#generated-owner-probe),
[valeurs/callbacks](docs/build.md#generated-callback-probe) et
[chaînage/profils partagés](docs/build.md#generated-profile-probe) sont archivées
avec leurs limites. Réutiliser le même banc et les mécanismes existants.
Aucun générateur n'est adopté globalement et aucune factory SDK n'a basculé.

#### Étape active — fermeture vérifiée d'une vraie autorité

**Prochaine action concrète : examiner CoordinationPermitRegistration
(navigation/coordination_permit.h), MovementExecution (navigation/execution.h)
et le garde JNI execution::requireReleased ; choisir une tranche réelle de
propriété engagée pour éprouver la génération et sa fermeture refusée.**
Les tests natifs coordination_permit_tests/execution_tests et les consumers JNI
existants sont les références de fixture, pas des implémentations à dupliquer.

Contraintes déjà décidées : le refus doit venir de l'état C++ réel ; pas de
booléen de fixture inventant un engagement. Une commande pending, une autorité
owned/unknown ou un permis protégeant un effet ne disparaissent pas par
suppression du wrapper. Un reçu seul ne prouve pas le relâchement physique.
Le nettoyage ne déclenche aucun callback hôte, faux stop, transition implicite,
renouvellement du grant ou abandon silencieux. Un refus de close conserve le
même peer et ses captures utilisables pour le règlement ; seule une destruction
normale consomme le handle, selon le NativeOwner existant.

Avant code, relever les captures/valeurs réellement nécessaires, le propriétaire
unique et les erreurs/états terminaux. Documenter ici la politique retenue, ses
raisons, alternatives, limites et trois sources indépendantes pertinentes.
Réutiliser les règles natives et NativeOwner/Call/QueryScope/publishPeer ; éviter
un second automate Java ou un nouveau protocole général de registration.
L'architecture est déléguée : aucune validation étape par étape à redemander.

Sources à confronter aux contrats réels :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads, exceptions),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(proxies, destruction et politiques personnalisées),
[C++ Core Guidelines R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-resource)
(propriété et durée de vie). Ces sources motivent l'adaptation ; le refus de
fermer une autorité physique est un contrat RGN, pas une garantie du générateur.
Consulter les sources primaires avant de décider. RFUI reste une référence de
frontières et d'outillage, sans déplacer le DSL ou son contrat vers Java.

#### Qualification et critères de poursuite

Décision du lot avant code : éprouver un owner de fixture ExecutionAssembly
contenant le vrai MovementExecution, son grant, upstream et hôte ForceHost/SceneWorld
du Studio. Aucune dépendance Studio du kernel ou du SDK ; fixture uniquement.
Les commandes sont proposées puis soumises/acknowledged explicitement ; perte de
reçu et exception de transport après effet utilisent le ledger réel de l'hôte,
suivi d'une réconciliation explicite, jamais d'un second submit automatique.
Les rapports/observations/limites typés viennent des headers via Clang.
Le garde JNI requireReleased et sa vue native sont rendus inline dans leur
header existant, sans nouveau protocole/état ou modification de leur condition.
La politique SWIG de destructeur appelle ce garde avant delete, sous invoke ;
NativeOwner conserve déjà son handle si destroy échoue. Le destructeur C++ reste
normal et non lançant, sans callback. Alternatives écartées : throws au destructeur,
finalizer, setter engaged fictif, copie du garde et auto-stop au close.
Sources relues : Oracle JNI, SWIG Java et C++ Core Guidelines R.1/R.3 ci-dessus.
Leur portée ne couvre pas la sûreté physique, qui vient des contrats/tests RGN.
MovementExecutionSettings n'est pas un agrégat : son constructeur conserve cinq
paramètres et recovery est un champ public ajouté ensuite. La conversion lit
tous les champs depuis l'AST, contrôle ce constructeur et affecte aussi recovery ;
ne pas ignorer ce champ pour satisfaire un initialiseur devenu incompatible.
Le runner de valeurs est partagé entre profils/autorité, sans duplication javac/
publication des headers. Les quatre petites unités du support physique Studio
sont recompilées PIC dans le banc ; ses anciens objets d'exécutable ne le sont pas.
La registration coordonnée des permis et l'export complet de l'autorité restent
requis après cette preuve ; ne pas les confondre avec un simple owner réglé.

Fixer le scope exact dans tools/test/DEVELOPMENT.md avant exécution. Cinq
catégories : génération/dérive ; vrais engagements ; refus et conservation du
peer ; erreurs/quota/UNKNOWN ; règlement observé et fermeture terminale.
Trois à cinq catégories significatives par comportement, pas de doublons.
Tester Windows puis Linux JDK25/-Xcheck:jni, puis les seules régressions directes
des mécanismes communs modifiés. Aucun setter de test ou budget caché pour faire
passer un cas. Une seule bibliothèque JNI, liaison terminée avant chargement.

Le frontend actuel combine Clang22 sous WSL et SWIG4.5.1 Windows ; Linux consomme
les mêmes sorties vérifiées. Les hôtes qualifiés sont 64 bits. L'AST génère les
champs/signatures ; les formes inconnues échouent explicitement. La projection
de déclarations pour SWIG n'est pas du code runtime. Les temporaires valuewrapper
et objets VM sont hors payload PMR ; ne pas promettre zéro allocation ou gain
CPU/RSS sans mesure. Ne pas intégrer le banc au SDK sans traiter ses limites.

Une fois cette forme éprouvée, décider l'adoption sur l'ensemble des preuves et
le coût réel des politiques/glue ajouté et retiré, puis migrer des familles
cohérentes avec leurs consumers. Le chaînage restant, collections, registres et
sources custom, sampler, registration physique des permis, autres terminaux
coordonnés, factories et basculement du DSL restent requis. Rust consommera le
contrat C++ via un backend adapté, sans JNI, module vide ou promotion de C25.

JNI2/C25 restent dans l'unique rgn_java pendant la migration. Une rupture publique
exige son garde de version ; ne pas réappliquer le stash ABI26 non qualifié ni
le lot manuel retiré. Auditer builds/CI/scripts/tests/docs avant retrait des
chemins sans consumer. La parité publique complète reste le critère de fin P46.

#### Cycle et ressources

Formatter C++ épinglé write/check et naming sur les commandes finales, modifiés
non parsés explicites ; Java format/tokens/idempotence/imports. Réutiliser les
arbres/objets/libs/classes : seul le composant changé est reconstruit. Pas de
buildNative, campagne, copie SDK par essai ou archive brute. Sorties explicites
et bornées sous build, erreurs disque propagées ; supprimer les seules sorties
possédées devenues inutiles après contrôle canonique. Préserver les outils,
FlameGraph, Studio/fixtures, licences, worktrees et stashes utiles.
Ne pas modifier/stager docs/edgn/steering.txt ni modifier test/integrations/foxglove.

Après chaque unité validée : archiver contexte/choix/sources/preuves/limites dans
les docs existantes, commit/push segmentés, puis remplacer le bloc actif entier
ici. Pas de journal de tâches closes ou document de stratégie parallèle.
Le jalon P46, le backlog 17/22 et l'objectif global restent ouverts jusqu'à leurs
vrais critères de fin ; ne pas réduire leur périmètre à la preuve courante.
