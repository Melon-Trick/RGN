# Transfert explicite de cohorte au repos

Lot PLAN-001 / ARCH-001 du 22 octobre 2026. Le pipeline **freiner → maintenir →
transférer → rejoindre les destinations** fonctionne sur les consommateurs Recast
qualifiés. Les neuf grands cas Ground restent ouverts ; remaining108/212,
104 entrées ouvertes,11 tickets actifs. Aucun défaut/plafond/marge relevé.

## Contrat et architecture

[Contrat du consommateur](../../../../docs/initial_braking_cohort.md#transfert-explicite-depuis-le-repos),
[parcours C++/Java](../../../../docs/sdk_development.md),
[propriétaires](../../../../docs/frameworks.md).

`Runner::prepareRestedStationaryCohort(document, grant, modes)` ne reçoit aucun
nouveau QueryControl. Le port optionnel `IReservedActorContinuation::restedHandoff`
retourne le contrôle natif figé et les crédits cumulés. Il vérifie observation
physique attendue, bindings, horloge/table, absence de frame en attente et repos
complet. Les exécuteurs ordinaires restent explicitement non transférables.
Deux readbacks internes natifs O(1) évitent une copie de contrôleurs ou un second
stockage d'états attendus. Ils ne sont ni un nouvel algorithme ni une nouvelle
API C/Java publique. ABI SDK, identités et schéma de configuration sont inchangés.

Le préparateur partagé soustrait/débite les plafonds physiques/d'ordres/de
certificat, y compris pour un refus ou résultat abandonné. Les plafonds accordés
sont des **totaux**, incluant les prévisions initiales. Les frames de runtime ne
sont pas des crédits de prévision. Une exception de préparation sans compteurs
consomme conservativement le solde. Aucun abandon ne rembourse ces crédits.
Le contrôle emprunté doit être l'objet hérité exact, pas une copie recréée.

Le workspace retient l'ancienne autorité et la revalide après les callbacks,
avant les swaps. Révocation, génération de table, annulation ou mutation tardive
empêchent la publication sans préfixe. Le Runner garde l'orchestration commune ;
aucune copie du composite, recherche, physique ou budget n'est ajoutée en Java.
Le reçu initial reste conservé, marque transferred et le rapport désigne
l'autorité stationnaire effectivement installée.

## Cinq catégories de validation

1. **Transfert et refus.** Sept variantes de contrat : mouvement/frame non
   acquittée, faux repos avec pose changée, copie de contrôle refusée, révocation
   et génération de table tardives, changement de corps, annulation, exception
   étrangère, refus de crédit et interdiction d'une relance gratuite. Les
   préparations privées sont déjà débitées avant publication. Les48 variantes
   Ground/Volume,20 refus et anciens clients de maintien restent rejoués.
2. **Consommateurs réels.** Deux routes parallèles par politique ordinaire
   terminent après freinage/transfert : quatre arrivées par suite. Le grant
   trop petit conserve l'ancienne autorité. Reçu/reset/rapport, ledger conservé
   et origine active concordent. Un autre client complet conserve quatre
   arrivées sur deux routes croisées,55 pas initiaux+394 préparés=449 consommés,
   sous plafond total8192 ; CSV natif et quatre rapports par mode retenus.
3. **Ports, build et revue.** Windows40/40 et Linux38/38 contrats passent avec
   Gradle check/nativeTest/build/verifyPublication par OS. Après les corrections
   d'imports et de référence partagée : Windows5/5, Linux13/13 et publication
   passent ; reporterLinux2/2. Dix unités compilent Clang22 et passent la revue
   stricte de leur périmètre. Les anciens constats hors périmètre sous ARCH-001
   ne sont pas déclarés résolus. Le scope initial-braking reprend aussi les
   nouveaux transferts ; pas de Java standalone, de nouveau mode ou de lib MAPF.
4. **Régressions historiques et SDK.** Neuf replays référence/candidat conservent
   les faits hors CPU, les deux refus initiaux à zéro pas et les61/23/25 états
   terminaux des grands groupes. Les21 clients de benchmark sont recompilés
   et reliés aux archives complètes :21 binaires identiques,42 contrats absolus
   et publication liée passent. Les nouveaux readbacks ne sont pas appelés par
   ces clients ; leurs contrats sont couverts par les tests d'exécution/hôte.
   L'identité binaire ne constitue pas une mesure d'accélération.
5. **Ressources et inspection.** Memcheck des vrais contrats sans exécuter Jolt :
   33 093 allocations/libérations,22 265 098 octets cumulés,zéro erreur/fuite.
   Ni pic RSS ni mémoire Jolt ne sont qualifiés. Les contrôles restent capturés
   sur le même ledger. Les métadonnées ajoutent64 octets par owner dans les
   mesures64 (202 528 contre202 464 retenus), pas une nouvelle réserve par agent.
   Le refresh d'époque n'ajoute aucun mutex/lecture aux owners sans capacité de
   transfert ; commentaires de coûts et limites sont à l'implémentation, sans
   gain CPU revendiqué. Le rendu opt-in affiche Z sans aplatir les données ;
   l'ancien PNG planaire reste identique au SHA retenu.

## Grands groupes : refus conservés

Par OS, trois ordres×captures128/256/272 : six freinages64 complets et trois
refus initiaux. Sur chacun des six états arrêtés, l'essai de transfert accorde
un ordre,16384 pas totaux,100000 checks,marge0,05 et le ledger original2 Mio.
Les2112 pas déjà consommés laissent14272 pas. Aucun transfert64 n'est publié.

| Capture / ordre | Pas supplémentaires | Checks | Ordres | Verdict |
| --- | ---: | ---: | ---: | --- |
| 128 / initial | 0 | 2080 | 1 | budgetExceeded |
| 128 / inversé | 0 | 2080 | 1 | budgetExceeded |
| 128 / mélangé | 2357 | 2080 | 1 | budgetExceeded |
| 256 / initial | 14272 | 2080 | 1 | budgetExceeded |
| 256 / inversé | 14272 | 2080 | 1 | budgetExceeded |
| 256 / mélangé | 1881 | 2080 | 1 | budgetExceeded |

Les poses restent bit à bit identiques lors de la tentative et l'ancien maintien
exécute huit frames de plus. Zéro arrivée supplémentaire. La limite d'un ordre
n'établit pas l'infaisabilité de tout ordre ; les deux épuisements physiques ne
prouvent pas non plus qu'un budget relevé résoudrait la scène. Prochaine action :
diagnostiquer la préparation spatiale/routabilité couplée, ses refus et son
contrat, sans correctif par scène, hausse de budget ni réduction de marge.
Le CBS borné conserve son périmètre accepté et les refus exacts documentés.

![Trajectoires, vitesses et Z natifs](rested-transfer.png)

Cercles=premiers échantillons,étoiles=arrivées,traits=observations,
pointillés=vitesses maximales choisies. Axes communs entre politiques. Les Z
varient réellement dans la contrainte Ground ; le graphe les expose et conserve
le CSV brut. Image inspectée. Les arrivées restent celles des commandes natives.

## Preuves et limites

[evidence.zip](evidence.zip),[manifest.json](manifest.json),`python verify.py --current`.
Les recettes et SHA relient les sources, SDKs complets, commandes/logs/JUnit,
scènes, CSV et rapports. Aucun objet de production n'est substitué. Les
références binaires complètes restent locales sous build avec leurs empreintes.
Les premiers diagnostics d'imports et le montage de référence réparé sont
conservés ; aucune ancienne régression n'est supprimée pour faire passer le lot.

API C++ Studio explicite : pas de déclenchement au chargement/reset, de bouton
GUI nouveau, de grant recréé, de retry ou d'arrivée fabriquée. Les langues du
SDK gardent leurs transports natifs et algorithmes partagés. Aucune qualification
universelle, globale GUI/architecture/RSS ou clôture des neuf grands cas.
