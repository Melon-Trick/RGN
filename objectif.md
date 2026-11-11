# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P40c — Bindings Java incrémentaux complets

#### Contexte et résultat requis

U05/U07/U19/U25 demandent le même contrôle dans les chaînes C++ et Java, avec
calcul natif, stratégies enregistrables et budgets publics. Le [registre Java
incrémental direct](docs/build.md#public-incremental-registry), commit e5d8430c5,
complète maintenant la source/batch/query publics et la factory/délégation native.
Les décisions, sources et 90 validations ciblées sont archivées dans docs/.
Les captures et clés par couche Java restent à raccorder. P40/T172, le grand DSL
et le backlog **17/22** restent ouverts ; le noyau C++ reste la source du DSL.

#### Sous-lot courant P40c.4 — capture du registre et parcours Java physiques

Consommer NavigationContext/NativeNavigationContext, NativePlan et
NativeNavigationSession, sans second runner ni nouvelle autorité. Le C et FFM
possèdent déjà RgnNavigationRegistries et les trois WithRegistries pour Ground,
Volume et composition générale ; les captures C ont été qualifiées jusqu'aux
commandes/reçus. Leur seule génération ne prouve pas ce raccord Java.
L'audit confirme que ProfileRouting.repair(String, scratchBytes, changedStates,
Revision) existe déjà : l'employer pour le vrai choix custom du profil.
Les couches common/request et leur provenance Java restent le sous-lot suivant.

Décisions et limites avant code, dans le périmètre délégué :

1. Capturer les deux racines statique et incrémentale distinctes dans les owners
   existants. Chaque racine absente sélectionne explicitement le registre intégré.
   Étendre les entrées existantes avec un paramètre de réparation distinct, en
   conservant les anciens overloads qui forwardent au même helper. Éviter une
   surcharge de même arité rendant les anciens appels null ambigus. Aucun nouveau
   moteur/provider/registre global ou owner concurrent de requête/exécution.
2. Pendant setup, construire le record généré RgnNavigationRegistries sous le cap
   wire existant ; les handles sont empruntés par les Borrow typés existants.
   Retenir les deux objets Java après capture native. La fermeture d'une racine
   retenue refuse et conserve stubs/arenas ; ne pas émuler des refcounts Java ou
   dupliquer le protocole NativeRegistryOwner.
3. Plans/sessions dérivés conservent ces pins jusqu'à leur destruction native,
   y compris après fermeture du contexte racine. Encadrer les opérations qui
   peuvent rappeler une factory par les emprunts appropriés. Auditer le diagnostic
   par plan/session existant et conserver la première cause effective sans fuite
   vers un pair ; ne pas laisser le diagnostic de setup recevoir les erreurs live.
4. Raccorder les ouvertures statiques/réparables Ground/Volume/mixte au même
   code existant. Le profil fixe sa clé de réparation ; le transport ne choisit
   pas un autre backend. Une mutation engagée ne remplace pas l'autorité ni ne
   renouvelle un grant/admission. Les refus sur clé, thread, cap, révision ou
   géométrie ne publient ni plan admis ni commande factice.
5. Les wrappers restent adaptation/ownership, sans graph builder, calcul de
   mouvement ou copie des solveurs en Java. Les nouvelles racines sont des
   callbacks partagés, pas des graphes copiés par agent. Réutiliser les quotas
   wire/capture/états/output existants et expliciter les metadata VM hors caps.

Alternatives rejetées : garder un registre dans une variable globale, chercher
un singleton selon le backend du profil, recopier la factory dans chaque plan,
fermer ses arenas après close refusé, n'exercer qu'une navigation intégrée, ou
mettre un nouveau builder de graphe dans le transport. Une nouvelle capture
n'est ni certificat physique ni admission. Les limites de factory custom restent
celles documentées : contrats/quotas natifs, garanties algorithmiques à sa charge.

Sources primaires déjà relues le 11 novembre, au moins trois travaux indépendants :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, upcalls et lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(ownership et interfaces),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable distinct des observations/exécution).
Les pins, DTO et scopes exacts sont nos déductions du code RGN et de ces sources,
pas des garanties apportées par les articles à nos bridges.

#### Validation attendue et prochaine action

Auditer NativeNavigationContext.create/borrowSearch et NativePlan/NativeNavigationSession
avant extension. Inscrire le scope effectif dans tools/test/DEVELOPMENT.md.
Cinq catégories ciblées de capture incrémentale Java : journeys, contracts,
resources, ownership, publication. Elles doivent exercer factories réellement
appelées et mutées, commandes/reçus/arrivée Ground/Volume/mixte, réparation sous
autorité engagée, fermeture de racines retenues, paire indépendante et refus
atomiques. Les trois backends sont atteints par délégation native, pas recopiés.
Régressions directes : les cinq IncrementalRegistryContract, cinq SearchContextContract,
cinq NavigationContextContract initiaux et SourceCompositionContract journeys/
ownership/repair selon les owners réellement modifiés. Préciser les comptes
avant exécution ; pas de campagne globale.

Compiler Java/contrats hors ligne avec les mêmes arbres/outils/FFM et bibliothèques.
Pas de rebuild natif sans changement C++, nouveau SDK, profil ou cache implicite.
Après qualification, archiver choix/preuves/limites dans docs/, commiter/pousser
l'unité puis remplacer ce sous-lot. Le raccord public common/profile/request et
sa provenance de réparation, avec nouveaux parcours par rôle, reste requis pour
clore P40c ; cette capture seule ne ferme ni cette action ni T172/backlog.
