# Support retenu indépendamment des plans — 18 octobre 2026

Le remplacement terminal Studio conservait son ancien plan et sa courbe en
aliasant `sharedPath()` pour posséder la contrainte. Il retient maintenant le
propriétaire existant de la contrainte, via le port privé natif
`MotionPlanSupportAccess`. Le read-set garde son alias source pendant la
transaction ; les anciens plans peuvent être libérés après le commit collectif.
Aucun déplacement, cible, tolérance, mode, quota ou défaut n’est modifié.

## Contrat et complexité

Le port suit exactement `MotionPlan::constraint()` : feuille ou wrappers à un
seul segment ; aucun support global inventé pour un composite. Identité du
terrain inchangée, aucun callback ou allocation, une copie de référence partagée.
Pour D wrappers : O(D) temps/O(1) espace local ; O(1) pour une feuille. L’ancien
alias transitoire coûtait O(1) à copier mais prolongeait toute la vie du plan.
Pour K remplacements, avec Pᵢ octets propres de source et Cᵢ de courbe, il pouvait
retenir O(Σ(Pᵢ+Cᵢ)) octets des générations
antérieures. Le remplacement courant garde son propre payload et son terrain ;
les coûts d’allocateur, de référence atomique et de destruction restent distincts.
La préparation conserve son chevauchement source/remplacement jusqu’au commit ;
aucune libération anticipée sous callback. Ni garantie RSS ni unwrapping des
dépendances internes d’une contrainte personnalisée opaque.

Le port d’ownership est dans le souspackage `motion/trajectory` et son
implémentation auprès du PIMPL du plan. La déclaration friend n’ajoute aucun
champ ou API C/Java ; la composition Studio est son consommateur. Elle capture
le support avant callback et vérifie son identité, puis les gardes finales
existants contrôlent encore les révisions/sources avant publication collective.
Les contrôles de géométrie, les settings et les capacités concurrentes de la
contrainte sont conservés. Il ne s’agit pas d’un nouveau certificat de terrain.

## Cinq catégories de validation

1. Rouge/vert : le contrat Studio `publication` échoue sur d1be20d6 avec l’alias
   antérieur et passe avec l’ownership indépendant. Deux weak aliases constatent
   la fin réelle des anciens propriétaires, sans dérégler l’arrivée.
2. Natif :45 variantes de construction (trois échelles,trois mutations externes
   du handle ledger,cinq modes de lissage), plus singleton provider, support
   absent/composite/refus de mémoire. Identité inchangée, ancien plan/courbe
   libérés et ledger ramené à zéro pendant que le terrain reste utilisable.
3. Répétition Studio : sources linéaires/courbes,32 remplacements de cohorte
   chacun,128 remplacements individuels. Chaque ancien propriétaire expire ;
   le terrain reste vivant sans son handle externe, puis disparaît avec le
   dernier contrôleur. Sources garées non modifiées.
4. Consommateurs/portabilité :33 contrats Windows et Java FFM/publication locale ;
   GCC/Clang et ASan/UBSan partiels sur les unités modifiées et leurs fixtures ;
   revue stricte/cognitive ciblée et replays conservés dans l’archive.
5. Historique/ressources : SDK immuable et identités des consommateurs, replays
   physiques et anciens benchmarks comparés. Aucun gain CPU global revendiqué.

## Revue et limites restantes

Une recherche ciblée des aliases de contrainte a relevé quatre autres rétentions :
`runner_avoidance.cpp`,les deux adaptateurs de formations Engine/Studio et
`ground_motion.cpp::BodySupport`. Ce dernier possède un plan provider dans
l’implémentation du terrain lui-même. Ce port ne supprime pas ces dépendances
opaques par magie. Leur migration est un prochain lot distinct, sous ARCH-001 et
les tickets propriétaires, avec stamps/clearance/capacités et anciens consommateurs
à préserver. Cette recherche n’est pas un audit global du projet.

La guidance spatiale reste un noyau privé qualifié ; son orchestration produit et
sa parité publique restent ouvertes. Les verdicts historiques refusés et les deux
capsules lentes ne sont pas clos par ce correctif d’ownership. Le budget transversal
et les autres obligations PUB-001/PLAN-001/ARCH-001 restent partiels.

## Résultats historiques et profil

Trois continuations privées64/64 en4/2/2489pas sous3600pas et3Mio explicites,
ledgers finaux nuls ;les faits JSON sont identiques à d1be20d6. Les verdicts
originaux failed restent conservés et cette composition n’est pas une livraison
de guidance produit. Le rendu courant est également byte-identique au rendu déjà
inspecté du parent ; les observations originales sont réutilisées par identité.

21 qualifications relatives et21 contrats absolus qualifiés :trois exécutables
modifiés remesurés (navigation-engine,avoidance,trajectory),18identiques réutilisent
leur qualification datée. Streaming est identique au parent et conserve ce dernier
run passant222,227ms sous320 ;ses refus historiques restent dans leurs rapports.
Aucun changement de baseline,seuil,workload ou contrôle qualité. Aucun gain CPU
robuste revendiqué. Les reçus de temps distinguent les contrôles de référence.

GCC/Clang/sanitaires :10reçus par phase, contrats natifs et Studio passent.
Instrumentation ASan/UBSan partielle :unités recompilées/fixtures, SDK et autres
archives non instrumentés ;six binaires de contrats gelés aux chemins/empreintes
de contracts-identity.json, exclus de l’archive des preuves. Quatre unités strictes passent ;getter cognitive3,
préparation Studio10,test de répétition13 et variante mémoire7. `buildRoute`113
hérité reste ouvert sous ARCH-001, sans exception masquée ni conformité globale.
La déclaration friend n’ajoute aucun champ à MotionPlan ;ABI1.129/559exports et
baseline de164défauts inchangés. Les contrôles de layout/Java/configuration sont
dans les33contrats ciblés, pas une qualification générale de tous les ports.

Flamme courante :6875échantillons,période pondérée13,778s CPU,aucune perte signalée,
0% de marqueur [unknown] dans les piles pliées (les symboles de bibliothèque non résolus sont exclus de ce compteur),faits identiques au run sans profiler. Parts inclusives chevauchantes :
proposant stationnaire2,11%,prévisions26,59%,amélioration des arrêts34,56% et
LocalAvoidanceSystem86,82%. L’absence d’un symbole peut venir de l’inlining ;
aucun coût nul ou gain CPU n’en est déduit. Raw perf gelé au chemin/SHA de
[profile.json](profile.json), exclu de l’archive compressée.

![Observations courantes, inchangées après correction d’ownership](continuations.png)

Bleu=trajectoire native,orange=départ supplémentaire,vert=fin au repos certifiée ;
échelles identiques et origines recentrées. Les60s initiales refusées restent
conservées. [Flamme](flamegraph.svg), [audits](native-summary.json),
[SDK immuable](native-sdk-identity.json), [exécutable](native-identity.json),
[constats d’architecture](architecture-findings.json).

## Reproduction et archivage

Windows :`python tools/test/development.py --scope support-ownership --build
build/Windows/editor --configuration Release --publication`. Régression rouge
limitée au seul owner :policy-red.json et red.ps1,source d1be20d6 et fixture rouge
retenues. Ne pas relancer un runner Java autonome après Gradle nativeTest.

Linux :qualify.py gcc/clang/sanitize puis strict.py,SDK du parent protégé par SHA
et recettes Ninja réemployées comme modèles ;ce cache n’est pas une référence Git.
Le source/objet courant du propriétaire Studio est substitué à l’objet gelé ;
86autres sources vérifiées,link map interdit l’ancien objet. Le SDK remplace un
unique membre canonique motion_plan.cpp.o. Ces overlays ABI compatibles ne sont
pas un rebuild complet des dépendances Linux ;Windows recompile les dépendances
sélectionnées par CMake. Rapports WSL écrits sous /tmp puis copiés complets.

L’archive conserve les sources/recettes,reçus,refus rouge/vert,benchmarks et piles
pliées. Les captures/entrées/sorties native byte-identiques à celles du parent
ne sont pas dupliquées :[index et empreintes](reused-artifacts.json) désignent leurs
entrées exactes dans [l’archive parent](../ground-guidance-kernel-20261018/validation.zip).
Chaque réutilisation a été vérifiée dans cette archive ;ce mécanisme ne réutilise
pas une ancienne exécution à la place des nouveaux replays.

[Archive de validation](validation.zip) : 1,004,874 octets ;SHA-256 `0954c85d8efd86dfcc7278e28211b099b697f24a1b29ffd6fb8778a1a10572b4`.
Archive parent SHA-256 `f4457243c1dd751b8fabb69fa1cbbfd79ecab3938e1dd658426d717402f5cd33`.

Précision de résolution : [audit des piles brutes](../support-consumers-20261018/README.md). Les métriques archivées restent inchangées ; le compteur historique plié ne qualifie pas la résolution de tous les symboles.
