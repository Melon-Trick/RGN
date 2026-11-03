# Reprendre RGN

**Priorité nouvelle : [V1 à agent unique](v1_single_agent.md)**, décision du3novembre2026.
Le retrait C++/C/Java/Studio de CBS, réservations, formations, trafic et foules
est en cours. Arrêter les anciennes campagnes collectives ; ne pas confondre
retrait de périmètre et résolution. Les états ci-dessous sont à réconcilier.
Le dernier diagnostic scratch multi-agent a été retiré après vérification de la
restitution exacte des sources/objets ; aucune hypothèse n'a été intégrée.

Le [garde numérique du reçu ABI](../test/benchmarks/reports/receipt-numeric-baseline-20261103/README.md)
inclut son seul initialiseur structurel absent :165 entrées, aucun réglage ajouté.
Le garde et16 tests Python exacts par OS passent ; aucune qualification globale.
Le [test de norme du guidage](../test/benchmarks/reports/guidance-center-range-20261103/README.md)
est corrigé sans code de production :30 variations/cinq catégories et un seul
CTest par OS. Les normes/centres réellement hors portée restent refusés avant publication.

Les trois produits vivent dans `modules/rgn-engine`, `modules/rgn-java` et
`modules/rgn-studio`, derrière le seul wrapper Gradle racine. Le
[déplacement Studio](../test/benchmarks/reports/studio-module-layout-20261030/README.md)
regroupe463 fichiers :319 entrées C/C++ possédées inchangées,15 commentaires
générés et un include de helper adaptés ;25 fichiers vendor et31 entrées authored
intacts. Huit seuls CTests Windows/sept Linux,48 tests Python par OS et trois
essais du vrai lanceur Windows passent ; deux captures GUI inspectées. Les
bibliothèques, outils et recettes SDK sont identiques avant/après sur les deux OS.
CMake reste autonome ; les sorties `<build>/native` et `<build>/tools/editor`
sont conservées. Lancer Studio avec `modules/rgn-studio/run.ps1` ou `run.sh`.
Les [contrats privés de préparation pilotée](../test/benchmarks/reports/driven-preparation-package-20261103/README.md)
sont maintenant dans `motion/control/preparation` : `driven_step.h` et
`driven_response.h`, avec corps/imports raccordés et garde strict. Le correctif
de sélection Ground est qualifié séparément dans le lot de mérite temporel ci-dessous.
Le [formatter Bash](../test/benchmarks/reports/engine-bash-format-owner-20261030/README.md)
et le [chemin du garde de parité Studio](../test/benchmarks/reports/gui-parity-module-owner-20261103/README.md)
sont raccordés aux modules déplacés ; deux tests Python exacts Windows/WSL
pour ce dernier, sans rejeu GUI. Le formatter Bash
est corrigé dans un commit distinct ; Bash/PowerShell sélectionnent les2094
mêmes inputs actuels sans formater le projet.1083 décisions de revue conservées,
sans nouveau scan global. Les [qualifications Java](../test/benchmarks/reports/java-module-layout-20261030/README.md),
[Engine](../test/benchmarks/reports/engine-module-layout-20261030/README.md) et du
[garde motion](../test/benchmarks/reports/motion-package-owner-20261030/README.md)
gardent leurs périmètres datés. Aucun parcours général ou CI/IDE distant déduit.
Le [writer Maven de vérification](../test/benchmarks/reports/java-publication-retention-20261030/README.md)
possède maintenant un résultat validé et un candidat, sous verrou JVM/processus ;
les cinq payloads doivent correspondre aux sorties Gradle courantes. Les dépôts
anciens/utilisateur restent intacts ; aucune nouvelle écriture SDK.
Le [garde headless](../test/benchmarks/reports/headless-retention-20261030/README.md) conserve une seule
archive vérifiée ; concurrence, timeout et échecs de stockage gardent leurs
refus/diagnostics. L’ancien import du test d’archives est réparé, sans campagne
générale. Le [certificat du pas préparé](../test/benchmarks/reports/driven-step-stamp-20261030/README.md)
est fourni par mouvement/action avant changement du curseur ; le compteur de
travail ne le sélectionne plus. Douze variantes par OS,36 refus/exception/quota
et trois seuls contrats Engine passent ; API publique inchangée. Les cinq
unités de production passent strict/cognitif, fixture historique `composedReplay`55
identique conservée sous LINT-002. Suite : origine d’actionnement et application
physique pour modèle/parking/action/attente, avec parités nécessaires. Le
[coût du mouvement réservé](../test/benchmarks/reports/reserved-driven-work-20261030/README.md)
est désormais conservé sur refus : douze variantes et témoin C par OS ; cinq
seuls contrats directs par OS et revues stricte/cognitive des trois unités passent.
Pas d'ABI nouveau ; aucune capacité physique déduite du compteur. Le
[reçu interne noyau/service](../test/benchmarks/reports/driven-origin-20261030/README.md)
transporte les cinq origines effectives, sans état retenu d'agent. Six seuls
contrats par OS avant/après, anciennes sorties identiques ; 54 applications du
modèle libre à erreur de vitesse nulle, 33 contre-exemples réponse/consigne et 18
contre-exemples de parking conservés. Douze parcours d'action comparent les deux
entrées ; douze acquittements sans rappel du prédicteur et 36 refus/exception/
identité. Dix unités strictes, sept de production cognitives ; `composedReplay`55
hérité reste identique. La [façade est raccordée en interne](../test/benchmarks/reports/engine-driven-origin-20261030/README.md) :
reçu local jusqu’à la frame finale applicable ; 18 refus d’entrée, deux corps
masqués, 16 variantes d’action, 32 refus/exceptions et quatre attentes de worker
par OS. Cinq seuls contrats avant/après, anciennes sorties identiques. Exécution
extraite sous600 lignes, dans Engine, sans nouvelle autorité ni dépendance Runtime
vers façade. Le [contrat C++ commun](../test/benchmarks/reports/driven-public-contract-20261030/README.md) remplace maintenant les trois accès
privés : surcharges des propriétaires et valeur commune, sans nouveau champ
dans les résultats existants. Six seuls contrats par OS avant/après, sorties
identiques ; trois tests compilent sans include interne. Le [transport C séparé](../test/benchmarks/reports/driven-receipt-abi-20261030/README.md)
est maintenant qualifié : trois ports ABI1.141, cinq seuls CTests et dix tests
de sélection par OS, catalogue Java et ancien parcours piloté. Les253 autres
corps de structures et550 anciennes affectations sont identiques ; le probe de
layout garde son `main` cognitif29 hérité sous ARCH-001/LINT-002. Le [reçu Java public](../test/benchmarks/reports/java-driven-receipt-20261030/README.md)
est qualifié : `driveWithReceipt`/`reservedDriveWithReceipt` renvoient le résultat
historique et les faits optionnels du même appel ; aucun état retenu ni nouveau
mode.24 comparaisons contrôleur et huit Engine par OS, huit parcours d'action
par OS ; trois gardes directs et onze tests de sélection par OS. Chargeur1.141,
ancien1.140 Linux refusé avant liaison ; Javadoc de cinq fichiers publics passe.
Le [raccord Studio](../test/benchmarks/reports/studio-driven-receipt-20261031/README.md) est intégré dans son propre lot : candidat,
publication atomique, observation/read-set, timeline et rapport partagent le
reçu avec le corps. Sept seuls contrats avant/après par OS et douze tests de
sélection ; un seul rejeu composé final.53 JSON régénérés par OS conservent les
anciens champs hors CPU et coût du payload (+48 octets par slot, plafonds
inchangés). Douze unités strictes ; cinq complexités héritées27/134/48/35/129
inchangées et suivies. Aucun modèle de contact qualifié par ces faits.
Le [consommateur physique Lab](../test/benchmarks/reports/lab-public-origin-20261031/README.md) ne dépend plus de l’accès privé
supprimé : compilation rouge/verte par OS, seul agent/body passant sans include
interne ;142 lignes natives historiques identiques par OS, revue stricte/cognitive
propre. Les18 contre-exemples de capture et33 de réponse/consigne restent actifs.
Le [rejeu isolé des contacts](../test/benchmarks/reports/lab-contact-replay-20261031/README.md) qualifie cinq catégories par OS :
1170 pas physiques/1710 prévisions,90 rollouts de six pas et90 replays après
destruction des corps source. Source solveur/observations inchangées pendant
préparation, valeurs exactement égales ; revues stricte/cognitive propres.
Aucun raccord natif ou capacité de parking livré, production inchangée.
L’[évaluation du driver](../test/benchmarks/reports/motion-driver-rollout-20261031/README.md) est maintenant extraite :
contrat privé `motion/models/motion_driver_rollout.h`, composition stateless
dans le driver et recherche commune. Deux seuls CTests avant/après par OS,
puis seul modèle final, 13 tests de scopes ; 36 traces et CSV conservés,
cinq catégories de substitution. Deux unités strictes propres ; complexité
de recherche héritée58 désormais corrigée par le noyau partagé décrit ci-dessous. Huit triplets contrôlés
par OS passent : −1,0 % Windows/+1,4 % Linux, aucun gain CPU annoncé.
La [préparation physique commune](../test/benchmarks/reports/lab-step-context-20261031/README.md)
consomme maintenant source/temps explicites et admission Jolt statique ; commande
privée en valeurs, unique application World. Quatre seuls CTests par OS avant/après,
cinq catégories72/6/6/6/12, douze CSV identiques et149 JSON/NDJSON conservés hors
les deux métriques CPU. World original et deux unités candidates stricts/cognitifs
propres ; échec initial du wrapper de collecte conservé, même build réutilisé.
Le [propriétaire de contexte](../test/benchmarks/reports/lab-context-owner-20261031/README.md)
est maintenant extrait : `physics/context.h` orchestre initialisation/pas sous
concept ; `physics/jolt_context.h/.cpp` possède le backend et ses ressources.
World garde méthodes publiques et une allocation. Quatre seuls contrats par OS,
cinq catégories18/24/36/18/18, mêmes sorties854/143/2/25 et149 JSON/NDJSON hors
deux CPU, douze CSV identiques ; référence précédente réutilisée sans rebuild.
24 blocs conservés, trois unités strictes/cognitives propres après réparation
des includes et conversions de fixture ; premiers échecs conservés.
La [capture de branche privée](../test/benchmarks/reports/lab-branch-state-20261031/README.md) possède maintenant le solveur, les propriétés réelles,
observations et temps fermés, avec worker préparé explicitement fourni. Replay
commun sous concept, payload fixe/métadonnées sous budget partagé et opérations
cumulatives sans refund ; worker, géométrie et CPU hors de ces quotas. Cinq seuls
CTests et 14 tests Python par OS ; cinq catégories, 90 variantes/540 pas source/
1 620 pas de branche identiques, source inchangée et détruite avant dernier replay.
Les quatre sorties historiques et 161 artefacts par OS sont conservés hors deux
CPU ; huit revues strictes/cognitives passent. Métadonnées −96 octets, sans gain
CPU/RSS promis. Le [raccord privé au vrai ajusteur](../test/benchmarks/reports/lab-driver-branch-20261031/README.md) utilise maintenant la branche possédée : 90 variantes et 15 fits physiques par OS.
Source/gravité fermées liées exactement ; refus et reçus réels conservés.
Objectif/recherche/stateless inchangés.
Le [pas transactionnel privé](../test/benchmarks/reports/driven-step-composition-20261031/README.md) reçoit maintenant ce backend : suivi/support communs,
offset centre/ancre obligatoire et admission extérieure sous le checkpoint existant.
Six seuls CTests avant/après par OS, 48 tentatives physiques par OS et douze revues
strictes/cognitives passent ; les anciens résultats restent identiques.
Les permissions restent chez l’hôte de fixture ; la revalidation physique
est désormais possédée par contexte/branche.
Les [ressources des workers](../test/benchmarks/reports/lab-worker-admission-20261031/README.md) sont maintenant admises par un contrat substituable :
octets déclarés/instances/threads, bail jusqu’à destruction et opération cumulée
avant construction. Backend vide sans copie de maillage ; cinq seuls CTests
Lab avant/après par OS, cinq catégories nouvelles et quatorze revues ciblées.
Pools Jolt, géométrie retenue, piles/RSS et plafonds manuels historiques restent
hors de cette borne. Le [read-set physique privé](../test/benchmarks/reports/lab-source-readset-20261031/README.md) est maintenant possédé par contexte/branche :
backend/entrées fermés, identité épinglée sans World, version avant écritures
et refus sans renouvellement. Cinq catégories par OS, dont24 contre-exemples
au snapshot solveur seul ; cinq seuls CTests puis branche seule, douze revues
strictes/cognitives et témoin de confidentialité rouge/vert. La [tentative World privée](../test/benchmarks/reports/lab-world-attempt-20261031/README.md) possède désormais la branche et son application unique :
réserve d’owner/capture avant backend, permission/source vérifiées, reçu World
original ou exception sans rejeu.48 tentatives natives migrées vers le vrai
World, cinq catégories par OS dont12 erreurs et12 exceptions après vrai Update ;
cinq seuls CTests puis replays directs,22 revues strictes/cognitives. Les
déplacements de World invalident les anciennes préparations ; témoin négatif
avec le seul ancien objet conservé comme preuve puis retiré. Le [raccord dynamique/support](../test/benchmarks/reports/driven-support-selection-20261031/README.md)
est qualifié dans ses périmètres : le fitter vérifie d’abord les limites
natives, puis le filtre du propriétaire de mouvement ; réponse finale et
publication gardent leur contrôle indépendant. Quatre seuls contrats directs
par OS,60 variantes/cinq catégories, six refus de porte native et12 revues
passent. Sur trois meshes Recast, leurs snapshots édités et les deux sens :
60 requêtes par OS,48 candidats vérifiés et12 refus de route avant fit ; aucune
application physique ou arrivée Recast déduite.
La [continuation terminale bornée](../test/benchmarks/reports/ground-terminal-horizon-20261031/README.md)
est qualifiée dans ce consommateur privé : prévision de repos bornée au temps
restant, séquence entière préparée/revalidée, mêmes propriétés finales. Le cas
original arrive réellement au repos au pas2039/2048 ; son retour reste incomplet.
Un seul CTest par OS, rouge/vert,60 variantes/cinq catégories et quatre revues
strictes/cognitives passent. Les48 parcours restent à9 allers-retours, mais
passent de12 à13 allers par OS ;47 CSV et mesures restent identiques à4bed3088.
Refus finaux :26 dynamiques, quatre spatiaux, huit plafonds de pas et un
certificat terminal. Les24 contre-exemples permanents gardent leur refus
d’horizon sans application ;12 repos déjà observés ne consomment aucun pas.
Les profils du lot de support gardent leur périmètre daté :−2,44 % Ir face au
calcul dupliqué, mais+7,58 % face à son parent ; aucun gain CPU annoncé ici.
Le profil physique Jolt/perf reste inconclusif. Défauts, budgets, API/ABI et
autorité physique sont conservés ; aucun mode SDK de contact/parking livré.
Le [diagnostic de progression possédé](../test/benchmarks/reports/ground-progress-intent-20261031/README.md)
est qualifié : CLI/parcours/observation séparés, sondes activées explicitement,
préparations Native/grille depuis la même capture sans publication/application.
Un seul CTest par OS,15 variantes/cinq catégories et dix revues ciblées passent.
Les48 CSV/mesures historiques par OS restent identiques ; les48 CSV observés
aussi, avec le coût de sonde conservé dans le ledger. Sur huit plafonds : cinq
témoins admissibles meilleurs que Native, deux sans meilleur témoin de grille,
un endpoint atteint seulement à l’échéance. Sept moniteurs sont bien stalled ;
le support admet chaque arête mais refuse le connecteur depuis la pose actuelle.
Ces témoins isolés ne constituent ni des arrivées ni une preuve d’infaisabilité.
Le [raccord de Ground Corpus au support partagé](../test/benchmarks/reports/ground-corpus-support-20261031/README.md)
répare l’include OBJ manquant, reproduit sur les deux OS. Le target consomme
l’interface publique existante, sans chemin recopié ni dépendance SDK nouvelle.
Trois seuls contrats externes épinglés :96 arrivées depuis leurs ancres sur Linux,
64 sur Windows ; les refus des entrées brutes restent conservés. Links Windows
atteint600 s et reste en échec sous REG-002 ; aucune qualification globale déduite.
Le [suivi du coin retenu](../test/benchmarks/reports/corner-aperture-20261031/README.md)
conserve sa qualification datée : continuation extérieure3D,3 456 variantes,
sept contrats par OS ; les deux anciens plafonds de pas sont supprimés.
Les [modèles de faisabilité](../test/benchmarks/reports/control-coupling-20261031/README.md),
le [repère visible](../test/benchmarks/reports/intent-refusal-20261031/README.md),
le [domaine actif](../test/benchmarks/reports/control-poll-20261031/README.md) et les
[plateaux couplés](../test/benchmarks/reports/control-face-20261031/README.md) gardent
leurs preuves datées. La [préparation guidée par l’objectif](../test/benchmarks/reports/control-objective-20261101/README.md)
réutilise maintenant l’interpolation par métrique après tous les anciens refus, même infinis.
La projection de coût ne certifie rien : seule l’évaluation réelle alimente la
sélection. Source/autorité, réglages, poids et crédits restent chez leurs owners.
48 nouveaux cas par OS, cinq catégories avec42 refus déjà présents, rouge/vert,
cinq seuls consommateurs par OS et quatre revues strictes/cognitives passent.
Les36 traces et anciens stdout sont exacts, sauf quatre coûts de refus :
deux4560→6110 et deux1550→3100, actual=reported et état préservés. Noyau570 lignes, tests594 ; aucun fichier de production
ajouté, raffinement commun partagé. Le [témoin physique isolé](../test/benchmarks/reports/support-refusal-20261031/README.md)
du diagnostic garde sa portée : le même préfixe arrive à l’ancien refus332,
maintenant admis ; le nouveau refus de support355 reste ouvert.
Les48 parcours passent de21 à24 allers-retours Windows,19 à22 Linux,26 à29
allers par OS. Les21/19 anciennes fins gardent CSV, mesures et logs acquittés
exacts ; aucun succès perdu ni plafond de pas. Les trois nouvelles fins725/725/
670 sont communes aux deux OS. Restent18/19 refus natifs, quatre de support et
deux/trois certificats terminaux Windows/Linux ; les deux nouveaux certificats
étaient auparavant des refus précoces. Aucun témoin soutenu dans la grille
finie restante, sans preuve d’infaisabilité ni de complétude générale.
Recast fitter :60 requêtes par OS, trois meshes édités/deux sens,48 candidats/
12 refus de route et stdout exacts. Profil Callgrind complet :5 313 277 419 Ir,
+0,170 % à la référence conservée, sans paire reconstruite ni gain CPU annoncé.
Le préfixe refusé S=1 reste≤1025 appels sous2233 existants ; pas de hausse de
budget. Preuves compactées vérifiées et scratch retiré, contrôle Linux final
distinct de toute rétention historique prétendue. Links Windows600 s reste
sous REG-002. Compteur128/222 inchangé ; ARCH-001/KIN-001 restent ouverts.
La [sélection terminale avant le fit](../test/benchmarks/reports/terminal-intent-selection-20261031/README.md)
est maintenant raccordée au port privé natif `prepareDrivenStep` : choix depuis
l’intention native, différé sans modèle/origine et suivi restauré ; ancien choix
après fit supprimé. Quatre seuls contrats par OS,15 variantes/cinq catégories,
60 observations terminales renforcées et huit revues strictes/cognitives passent.
Dans ce lot de sélection, les48 situations par OS gardent réussites/refus,
updates et octets déclarés ; les11 allers-retours ont exactement les mêmes
observations physiques par frame.
6 880/7 192 crédits économisés Windows/Linux, sans gain CPU annoncé. L’export
conserve l’observation réelle au choix de stratégie, sans faux candidat de fit.
Le [scope de feedback du port](../test/benchmarks/reports/driven-intent-feedback-20261031/README.md)
`driven-intent-selection` sélectionne ses quatre seuls consommateurs, sans
Java/Python implicite ;15 tests du seul module de sélection par OS passent.
Les autres entrées de politique restent identiques ; aucun nouveau rejeu natif
ou passage global déduit de ce lot de tooling.
La [provenance du premier pas refusé](../test/benchmarks/reports/continuation-witness-20261101/README.md)
est maintenant possédée par le certificat privé de continuation : index relatif,
état/accélération précédents et reçu exact, sans nouvelle prévision ou crédit.
Un seul CTest Lab par OS et cinq seuls parcours directs par OS passent ; les dix
CSV, mesures et anciens stdout restent exacts hors résumé/ligne de witness.
Les12 variantes réelles/quatre cas de protocole renforcent cinq catégories ;
deux copies survivent à leur branche. Six revues strictes/cognitives et format
passent. Certificat416 octets en valeur par OS, sans allocation propre ; aucune
borne de pile/RSS ou performance générale déduite. Les captures situent les deux
nouveaux refus dès le pas prévu0 : jerk4659/4847 pour un plafond4096 ; le second
dépasse aussi l’accélération64. Le refus Linux distinct dépasse l’accélération32.
Ce sont des échecs dynamiques de la séquence choisie, pas une preuve globale
d’infaisabilité. Aucun refus ni succès physique changé, budgets inchangés.
Le [diagnostic des séquences terminales](../test/benchmarks/reports/terminal-feasibility-20261101/README.md)
confirme maintenant des premiers pas admissibles déjà échantillonnés :190/940
pour natural8,2/951 pour natural9 sur les deux OS,175/935 pour natural4 Linux.
Cinq témoins rejoués indépendamment, deux opérations chacun dans le même ledger ;
aucune séquence72 pas entièrement admissible parmi ces échantillons. Meilleurs
préfixes8/4/8 ; les deux préfixes8 refusent à la transition approche/repos.
Cela ne prouve ni infaisabilité globale ni autorisation d’appliquer un premier
pas sans continuation. Douze rejeux CLI au total, six par OS ; deux passages du
seul CTest Lab par OS.
CSV exacts, champs de travail seuls augmentés pendant observation, puis sorties
et compteurs entièrement exacts après restauration/rebuild réels. Le header
temporaire est retiré, patch/preuves conservés ; aucun algorithme intégré.
Le [contrat de séquence possédée](../test/benchmarks/reports/terminal-sequence-contract-20261101/README.md)
corrige ce couplage privé : préparation/candidat/exécution sont génériques ;
construction/validation et lecture seule ont des contrats statiques distincts.
La famille constante est extraite et choisie au point de composition existant,
sans nouvelle stratégie ni valeur de défaut. Le loop hôte des tests est partagé,
pas recopié. Six variantes/trois échelles/deux sens par OS qualifient cinq
catégories :36 vérifications nommées, durée de vie, exceptions sans application
ni retry,432 vrais updates acquittés supplémentaires. Le seul CTest Lab par OS
conserve tout son ancien stdout après retrait du nouveau bloc ; trois seuls
CLI par OS gardent stdout, CSV, résultats et compteurs exacts. Quatorze revues
strictes/cognitives et format des sept headers passent, seuils inchangés.
Ce contrat ne qualifie pas toutes les implémentations futures ni la physique
globale ; aucune mémoire/CPU universelle déduite. Le constat local est corrigé,
ARCH-001/KIN-001 restent ouverts. L’[essai de rampe seule](../test/benchmarks/reports/terminal-linear-trial-20261101/README.md)
ayant perdu quatre anciens succès par OS, la [préparation ordonnée](../test/benchmarks/reports/terminal-family-preparation-20261101/README.md)
compose maintenant constante puis rampe avant une seule admission : même capture,
grille et ledger, premier certificat complet, refus/erreurs et événements possédés.
L’exécuteur partagé reste inchangé, sans retry ni renouvellement de permission.
Les48 parcours finaux par OS passent de24 à25 allers-retours Windows,22 à24 Linux,
29 à30 allers par OS. Natural8 termine sur les deux OS ; natural4 Linux aussi.
Tous les anciens succès gardent commandes/CSV/mesures exacts, stdout hors seuls
nouveaux faits ; aucun ancien succès perdu ni hausse de défaut/horizon/budget.
Deux seuls CTests Lab finaux, quatorze revues ciblées et format de sept headers ;
six variantes/cinq catégories,432 vrais updates supplémentaires par OS, erreurs,
quota et durée de vie vérifiés. Choix160 octets contre152 pour la constante,
événement440, sans allocation propre ou borne globale de pile/RSS annoncée.
Natural9 et les autres refus restent conservés. Le [témoin du driver](../test/benchmarks/reports/ground-refusal-contract-20261101/README.md)
possède maintenant source/accélération, contrôle, réponse et limites du premier
minimum natif strict :128 octets, aucun rollout/appel/crédit supplémentaire.
Les49 configurations de ce diagnostic conservaient CSV, résultats, mesures et anciens
stdout exacts ; leurs18/19 refus natifs ont motivé le raccord ci-dessous.
Douze variantes/cinq catégories par OS, seul CTest Lab et quatre revues ciblées
passent. Le petit score peut cacher un jerk1127,69 pour1024 ; aucune tolérance
relâchée. Le [port facultatif du driver](../test/benchmarks/reports/motion-driver-proposal-20261101/README.md) est désormais raccordé :
une seule proposition depuis la source fermée après refus, évaluée sous les
portes originales et finalisée indépendamment. Aucun fit déjà accepté ne le
sollicite ; stateless reste sans capacité, sans changement public. Quatre seuls
contrats natifs par OS et huit revues ciblées passent ; anciennes sorties exactes.
Le [raccord physique possédé](../test/benchmarks/reports/actuator-hold-witness-20261101/README.md) est qualifié séparément :
40/48 allers-retours et43 allers par OS, contre25/24 et30 au parent. Toutes
les anciennes réussites gardent exactement CSV/travail ; six refus de support,
un refus natif et un certificat terminal par OS restent conservés. Faits d’actionnement fermés,
inverse libre puis vrai replay sous les portes communes ; aucun réglage relevé.
Douze variantes/cinq catégories physiques,90 captures, cinq seuls contrats directs
par OS puis seul Lab final,44 revues sur22 fichiers. Cinq rejeux ciblés finaux et
60 requêtes Recast par OS gardent leurs sorties ; métadonnées+16 octets admis
sous les mêmes plafonds. Prototype de diagnostic retiré des sources. La
[source physique intermédiaire](../test/benchmarks/reports/physical-source-scope-20261101/README.md) est désormais qualifiée :
une portée synchronisée réutilise le même worker et la partie libre du buffer
admis, sans clone, allocation propre ou restauration implicite.90 variantes/cinq
catégories après destruction du producteur ; vrai driver immédiat/horizon et
source initiale restent exacts. Par OS,1350 pas privés/2520 crédits ajoutés ;
35→63 crédits sous le plafond64, metadata1376/buffer16384 inchangés. Seul
CTest Lab, huit revues ciblées et48 parcours entièrement exacts par OS. Le
raccord physique de l’anticipation est qualifié ci-dessous. Le
[propriétaire commun du préfixe piloté](../test/benchmarks/reports/driven-prefix-owner-20261101/README.md) remplace maintenant la boucle
inline publique : contrats statiques des deux préparateurs, limite configurée,
suivi restauré après prévision, commande finale depuis la source initiale. Le
travail cumulé doit rester représentable avant publication du suivi/origine ;
refus, report, parking et erreurs gardent leurs faits et leurs débits. Six variantes,
cinq catégories/deux producteurs, quatre seuls contrats directs par OS et huit
revues ciblées ; anciens stdout et60 requêtes Recast par OS exacts. Le
[raccord physique du préfixe](../test/benchmarks/reports/physical-driven-preview-20261101/README.md) compose ce propriétaire avec
`withCurrentSource` : source intermédiaire pour la prévision, observation initiale
pour la commande finale, aucun worker/capacité supplémentaire. Le
[contrat discret piloté](../test/benchmarks/reports/driven-discrete-preview-20261101/README.md) conserve l’intention transitoire `supportBrake`
et ses portes indépendantes. Le [déclenchement par la marge du provider](../test/benchmarks/reports/ground-preview-admission-20261101/README.md)
corrige maintenant le chord tangent qui masquait un futur changement de direction :
contrat `preferredRoom` existant, rayon de réponse inchangé et lookahead configuré,
sans nouvelle géométrie/réglage. Suivi cinématique historique conservé. Douze
variantes/cinq catégories enrichies, quatre seuls CTests directs par OS, six
revues et60 requêtes Recast par OS passent ; anciens stdout exacts.
Le [profil terminal raccordé à la source](../test/benchmarks/reports/ground-terminal-profile-20261101/README.md) qualifie
maintenant **48/48 allers-retours physiques privés par OS**, avec repos réel
aux deux arrivées. L’[audit du catalogue](../test/benchmarks/reports/ground-mode-identities-20261101/README.md) précise
que les IDs0/7/8 de ce corpus sont des polylines, avec optimisateurs distincts ;
les libellés historiques « spline/natural » ne qualifient pas les modes cubiques.
Les46 anciennes réussites gardent exactement CSV, mesures
et crédits. Les deux refus de préparation terminale sont corrigés sans changer
les8+64 pas explicites, les limites natives ou le support :1171 updates pour
`barrier-linear-2`,708 Windows/707 Linux pour `barrier-natural-9`.
Troisième valeur de commande derrière le même concept, après les deux familles
historiques ; vitesse/accélération initiales capturées, endpoint de commande
et dérivée terminale raccordés. Le profil n’est jamais un certificat physique.
Sélection, continuation, source/read-set, admission et unique application World
gardent leurs propriétaires ; aucun retry d’exécution ou renouvellement.
Dix-huit variantes/cinq catégories, un CTest Lab et deux régressions physiques
permanentes par OS,16 tests Python de sélection par OS et dix revues ciblées
passent ; anciennes sorties exactes hors taille privée du choix160→184 octets
sur pile. Les métadonnées de branche1376 et payload16384 restent inchangés.
Maximum8 150 380/81 920 000 crédits physiques, inchangé ; aucun gain CPU promis.
Deux rendus natifs inspectés ;8 piles GDB du nouveau parcours naturel,
CSV/stdout exacts, sans pourcentage CPU ou profil de tous les threads.
Préparateur de trajet598 lignes, réglages communs construits une fois et faits
rapportés par leur propriétaire. Les essais temporaires sont retirés ;
scratch borné archivé/vérifié puis retiré, builds réutilisés. Suite : varier
corps et perturbations sur ce protocole avant toute généralisation publique.
Le [freinage commun après refus prédit](../test/benchmarks/reports/ground-prefix-braking-20261101/README.md)
corrige le retour naturel11 sous gravité oblique :750 updates réelles ; matrice
corporelle désormais14/15 sur chaque OS,sans ancienne réussite perdue. Le refus
de masse3/sans amortissement reste identique au pas390. Le propriétaire choisit
une intention transitoire de freinage quelle que soit la représentation retenue,
y compris les polylines optimisées ; source,limites,support et admission restent
indépendants. Six contrats directs par OS passent ; le groupe de masse reste
en échec dans la matrice non intégrée,dont les assertions restent intactes.
Soixante variantes natives/cinq catégories,60 requêtes Recast par OS et96 anciens
parcours passent.46 anciens replays par OS sont exacts ; les deux autres restent
achevés avec15/6 updates de plus,écarts de trajectoire et crédits explicitement
examinés. Aucune nouvelle qualification publique,hausse de budget ou mesure CPU.
Le [diagnostic du domaine d’actionnement](../test/benchmarks/reports/ground-actuator-domain-20261101/README.md)
écarte l’élargissement du span comme solution à cette capture : le domaine
initial couvre les forces disponibles,mais le contact dépasse encore le jerk
même sans force servo ajoutée. Quatre exécutions ciblées conservent leurs refus
sur les deux OS,sans application ni changement des limites. Ce relevé fini ne
prouve pas l’infaisabilité globale. Les [propriétés terminales composées](../test/benchmarks/reports/ground-continuation-properties-20261101/README.md)
séparent désormais repos physique et arrivée dans le même adaptateur privé :
contrôles de pas partagés,règles pures substituables,aucune autorité ajoutée.
Douze variantes/cinq catégories et douze replays World supplémentaires par OS,
trois seuls CTests par OS,huit revues strictes/cognitives passent ;96 anciens
CSV/métriques/prédictions restent exacts. Le [diagnostic d’arrêt avant refus](../test/benchmarks/reports/ground-stop-window-20261101/README.md)
trouve encore des séquences physiques certifiées au pas389,puis aucune dans
les trois familles essayées au pas390. Les24 relevés sont exacts entre OS ;
391 lignes source sont conservées hors crédits réellement dépensés par les
sondes,sans application. La [préparation commune typée](../test/benchmarks/reports/ground-sequence-purpose-20261101/README.md)
partage maintenant recherche/replay/rétention entre arrêt et arrivée ; un
candidat d’arrêt ne construit pas l’exécuteur d’arrivée. Six variantes/cinq
catégories et432 applications physiques d’arrêt hors but par OS ; trois seuls
CTests par OS,six revues finales passent. Les96 anciens CSV/métriques restent
exacts dans ce lot précédent. Le [suivi avec continuation d’arrêt](../test/benchmarks/reports/ground-tracking-stop-20261101/README.md)
termine maintenant15/15 variantes corporelles par OS : l’ancien refus masse3
au pas390 arrive et revient en1551 updates. Candidature composée depuis une
capture,suffixe retenu après acquittement exact,puis revalidation entière avant
chaque application ; même World et ledger,aucun reset/grant implicite.
Réserve dérivée3133 opérations pour72 pas : six variantes réellement mobiles
par OS continuent l’arrêt après refus de quota,432 applications par OS.
Huit seuls CTests par OS et96 anciens parcours terminent ; plusieurs trajectoires,
pas et coûts changent,comparaison conservée sans gain CPU annoncé. Quatorze
revues finales ; famille sélectionnée par contrat à la composition. Suite :
qualification des perturbations/actions/dense et raccord des ports publics,
sans généraliser la qualification de ce World fixe. ARCH-001/KIN-001 ouverts.
La [matrice corporelle permanente](../test/benchmarks/reports/ground-body-qualification-20261101/README.md)
est intégrée avec son scope explicite : cinq seuls CTests/quinze cas et17 tests
Python exacts par OS,deux revues C++ passent. Configurations choisies avant
création des propriétaires ; même arbre réutilisé,aucun SDK recopié. Le
[garde de continuation acquittée](../test/benchmarks/reports/ground-continuation-source-20261101/README.md) refuse maintenant
les changements de World entre deux captures :30 variantes/cinq catégories,
six arrivées et huit seuls CTests par OS. Les quinze anciens CSV corporels,
pas et crédits sont identiques ; identité opaque existante partagée,sans
seconde autorité ni renouvellement implicite. Le [refus de préparation
d’arrivée](../test/benchmarks/reports/ground-arrival-refusal-20261101/README.md) conserve aussi sa cause typée :
30 sources périmées et six quotas indisponibles par OS ; trois seuls CTests
et six revues passent,anciens parcours/CSV directs conservés. Les
[cinq recompositions autorisées](../test/benchmarks/reports/ground-recomposition-20261101/README.md) terminent
maintenant aller-retour après observation,refus terminal de l’ancien propriétaire et
nouvelle autorisation explicite. Trois seuls CTests par OS,quatre revues ;
compteur de travail conservé,échéances observées,anciens CSV directs exacts.
La [préparation réservée découplée](../test/benchmarks/reports/driven-preparation-owner-20261101/README.md) possède
maintenant son producteur emprunté : adaptateur par modèle inchangé et port
alternatif vérifié,admission/rollback/réservation conservés. Deux seuls CTests
par OS avant/après,30 variantes/cinq catégories et huit revues finales ;
36 lignes de valeurs historiques identiques par OS. Le [contexte Engine
injecté](../test/benchmarks/reports/engine-preparation-context-20261101/README.md) reçoit désormais une vue empruntée
producteur/réglages/observation ; la composition choisit le modèle après les
gardes existantes,les étapes d’exécution ne le consultent plus directement.
Cinq seuls CTests avant/après par OS,six revues,111 lignes de valeurs exactes ;
aucun état par agent ou crédit ajouté. Le [producteur physique capturé](../test/benchmarks/reports/physical-preparation-port-20261101/README.md)
passe maintenant par cette même admission réservée privée : trente variantes,
cinq catégories et six applications réelles par OS, trois seuls CTests avant/après
et six revues ciblées ; anciennes sorties et deux CSV de parcours exacts par OS.
La capture garde son ledger et son acquittement World, sans modèle stateless fictif.
Le [parcours privé réservé](../test/benchmarks/reports/reserved-physical-journey-20261101/README.md)
compose maintenant la même porte empruntée avant les applications de suivi et
les séquences certifiées : trois allers-retours individuels et deux invalidations
sur corps en mouvement par OS. Réservation entière fixée avant rejeu, mêmes
observations/crédits ; trois seuls CTests avant/après et douze revues ciblées.
Le tube contrôle les segments sphériques proposés, sans qualifier une enveloppe
physique continue entre observations. L’[entrée Service privée](../test/benchmarks/reports/service-preparation-entry-20261101/README.md)
compose désormais le producteur emprunté avec les mêmes gardes et étapes natives ;
le modèle public y passe par son adaptateur, sans nouvelle méthode publique.
Trente substitutions/cinq catégories, six comparaisons publiques et six refus
sans producteur par OS ; cinq seuls CTests avant/après, neuf revues propres, `composedReplay`55 hérité inchangé sous LINT-002 et
111 anciennes lignes exactes. Includes directs Service réparés ; aucune allocation
ou rétention par agent ajoutée. La [capture Lab via Service](../test/benchmarks/reports/lab-service-capture-20261101/README.md)
qualifie maintenant trente variantes/cinq catégories et six applications réelles
par OS : même terrain/configuration de fixture, même référence physique et mêmes
crédits, origine et stamp terrain. Publication logique et acquittement World
restent séparés ; mutation tardive = refus brut sans application. Trois seuls
CTests avant/après, huit revues propres et deux CSV historiques exacts par OS.
La [préparation terminale séparée](../test/benchmarks/reports/terminal-prepared-step-20261101/README.md)
expose maintenant certificat/source/commande sous un objet non copiable lié à
l’exécuteur et à sa tentative, sans application World. `step()` compose les mêmes
phases ; abandon, double préparation et refus/exception restent terminaux.
Trente-six cas/cinq catégories, six séquences complètes/432 pas réels par OS,
trois seuls CTests avant/après et six revues propres ; sorties/CSV historiques
exacts. La [finalisation Motion partagée](../test/benchmarks/reports/driven-response-owner-20261101/README.md)
possède maintenant le contrôle final de support, la commande physique et
l’enregistrement du suivi ; le corps ordinaire réutilise ce même noyau, sous
la transaction existante. Trente variantes/cinq catégories, six seuls CTests
avant/après par OS et six revues ciblées ; anciennes sorties exactes. Aucune
nouvelle intégration, admission hôte ou garantie physique ajoutée. Le
[raccord terminal au Service](../test/benchmarks/reports/service-terminal-candidate-20261101/README.md)
compose maintenant la réponse certifiée, sa commande exactement représentable,
la finalisation Motion et l’admission réservée natives ; la même lease garde
l’application/acquittement World. Soixante-six cas/cinq catégories par OS,
six séquences complètes/432 pas et trente préfixes mobiles avant refus,462 pas
réels au total. Trois seuls CTests avant/après, huit revues et deux CSV anciens
exacts par OS. Réservation entière fixée avant exécution ; refus initiaux et
après mouvement conservent leur cause et l’élan observé. Le dernier repos reste
advanced, sans promesse de parking ni arrivée logique synthétique. La
[préparation sous le contrôleur Service réel](../test/benchmarks/reports/service-owned-terminal-20261101/README.md)
construit désormais cette même lease dans un emplacement vide de l’appelant,
avant de la restituer pour application hôte ; aucune vue du contrôleur/policy
ne survit au callback. Le même parcours de fixture compare les deux placements :
66 cas/cinq catégories et462 pas par OS, commandes vérifiées et coûts/pas exacts ;
24 contrôles de slot/exception/quota, trois seuls CTests avant/après puis seul
contrat modifié final, dix revues propres. Emplacement occupé jamais écrasé,
owner étranger préservé, refus et crédits cumulatifs conservés ; aucune allocation
propre ou nouvelle autorité. La [séparation du suivi/arrêt préparé](../test/benchmarks/reports/tracking-prepared-stop-20261102/README.md)
est maintenant qualifiée : préparation sans World, application sous owner/tentative
identiques, refus explicite sans effet ni remboursement. Contrats de préparation
et d’application indépendamment instanciés ;42 cas/cinq catégories et486 pas
réels par OS, dont six arrêts complets. Trois seuls CTests avant/après puis
branche seule finale, huit revues propres ; anciennes sorties et deux CSV exacts.
Même contrôle initial et rejeu du suffixe, aucun gain CPU annoncé. Le [préfixe de suivi puis arrêt via Service](../test/benchmarks/reports/service-tracking-stop-20261102/README.md)
est maintenant raccordé au contrôleur effectif : vue capturée sans World, origine
du préparateur natif, même suffixe certifié et application/acquittement historiques.
Un tube entier réservé avant publication, sans remplacement par frame ;54 cas/cinq
catégories et462 pas réels par OS, six arrêts complets et24 refus après mouvement.
Trois seuls CTests avant/après puis branche finale seule, dix revues propres ;
anciennes sorties et deux CSV exacts dans ce lot daté. Le [choix d’arrêt dans le même callback](../test/benchmarks/reports/service-selected-stop-20261102/README.md)
qualifie maintenant la composition : décision typée de la continuation, même
préparateur d’arrêt et lease, puis unique admission native avant application hôte.
Témoin rouge Linux avec ancien corps de sélection, puis30 nouveaux cas/cinq
catégories et462 pas réels par OS ; six arrêts complets et24 refus mobiles,
sans changer tube, défauts ni crédits. Seul CTest de branche par OS, référence
archivée vérifiée réutilisée, quatre revues finales propres ; anciennes sorties
exactes. L’[arrivée différée physique composée](../test/benchmarks/reports/service-deferred-arrival-20261102/README.md)
réutilise maintenant la préparation extraite sans World, les mêmes familles et
le même reporter partagé ; ancien trajet délégué, sans copie d’algorithme.
Suivi/différé/arrivée ou refus de recherche/arrêt sont composés avant une seule
admission native.36 cas/cinq catégories et1764 pas physiques par OS : six
approches/arrivées complètes au but ordonné,24 refus après un premier pas d’arrivée,
six choix d’arrêt après refus de recherche. Douze gardes de faits réutilisés ;
trois seuls CTests avant/après puis branche finale seule,14 revues propres ;
anciennes sorties et deux CSV exacts. La fixture réserve sa région entière pour
un seul agent, sans renouveler le tube. La publication model/advanced reste distincte de l’acquittement.
Le [reçu privé d’arrivée observée](../test/benchmarks/reports/service-observed-completion-20261102/README.md)
lie maintenant la publication au propriétaire/requête/génération et à son
intervalle réservé. L’hôte acquitte après la vraie application et l’observation ;
le Service revalide et réutilise sa fin de destination, sans nouveau mouvement,
parking ou renouvellement.30 parcours/cinq catégories et3245 pas réels par OS :
six fins logiques acceptées,24 refus, six contrôles mobiles supplémentaires.
Sept régressions directes puis seul Lab final ; huit anciennes sorties exactes,
22 revues propres sur onze unités. Champ générationnel admis :+8 octets par agent
mesurés dans le contexte Clang/Linux ; aucun défaut/budget relevé.
Le [read-set hôte de l’observation acquittée](../test/benchmarks/reports/ground-observed-source-20261102/README.md)
est maintenant composé avant Native : identité/génération originale du World,
lecture sous crédit parent, refus sans rafraîchir le stamp ni rappeler Native.
Le contexte conserve World, ledger et grant fini entre les intentions explicites,
avec un seul worker libéré entre jambes.30 cas/cinq catégories par OS :60 trajets
entiers,24 refus de source puis nouveau retour autorisé,36 clôtures et5881 pas
physiques. Les12 204 anciennes lignes restent exactes ; dix revues propres,
WorldAttempt1424 octets avant/après dans le contexte Clang/Linux, aucun champ ajouté.
Permission de sommeil, transfert de World, vrai pas supplémentaire et quota sont
qualifiés dans cette matrice ; aucun parking ou renouvellement déduit.
L’[admission collective Studio](../test/benchmarks/reports/cohort-publication-gate-20261102/README.md)
repasse par le propriétaire commun après lecture de l’autorité héritée : une
annulation émise pendant ce callback refuse avant tout swap. Les publications
stationnaire et freinée partagent cette porte ; aucun état retenu ajouté.
30 cas/cinq catégories par OS :36 arrivées denses,18 refus typés et6 exceptions
sans préfixe publié. Cinq seuls CTests directs par OS passent ;58 anciennes
lignes natives exactes, garde Python identique hors durée ; dix revues propres.
Cinématique exacte et oracle plat fourni, séparation balayée contrôlée ; aucun
contact Jolt dense qualifié.10531 frames Windows/10532 Linux, sans promesse
d’identité inter-OS ; traces candidat/final identiques dans chaque OS.
La [lecture physique préparée](../test/benchmarks/reports/applied-motion-read-20261102/README.md)
est maintenant indépendante de Service : entrée physique empruntée, résultat
possédant identité/version et valeurs. Le composite existant lit puis acquitte ;
son ancien corps de conversion est retiré, noyau de rollout fermé inchangé.
30 paires/cinq catégories par OS :60 pas Jolt réels,18 observations/42 refus,
ledger cumulé et leases libérées ; un seul CTest Lab par OS et huit revues passent.
Ancienne sortie native exacte. Deux Worlds indépendants, aucun contact dense
partagé qualifié ; cette observation historique ne donne aucun droit différé.
La [publication terminale préparée](../test/benchmarks/reports/service-destination-publication-20261102/README.md)
est partagée par fin ordinaire et acquittement modèle : diagnostic best-effort
avant mutation, clear/pub sans allocation ni réclamation, payloads retirés après
publication. Profil/réglages restent chez le contrôleur ; abandon sans effet et
publication unique.30 clôtures/cinq catégories par OS,18 refus d’allocation ;
30 cas/cinq catégories de rétention,24 clears/6 abandons et12 dernières
libérations observées après publication. Cinq seuls CTests directs par OS et huit
revues Clang passent ;12 462 anciennes lignes natives exactes hors fins de ligne.
L’ancien seul objet terminal reproduit l’échec avec le témoin final ; vraie
recompilation du correctif conservée. Aucun champ d’agent ni mode public ajouté.
L’[admission collective native](../test/benchmarks/reports/service-collective-admission-20261102/README.md)
compose maintenant claims, contrôles communs et publications préparées sous
Service : aucun membre ni sortie n’est publié avant admission complète ; tous
les anciens payloads restent retenus jusqu’à la fin. Forme/propriétaire/doublon
et allocation initiale refusent avant claim ; ensuite refus/exception consomment
tous les claims, sans retry. Métadonnées O(N) admises au budget existant, tri
O(N log N), publication O(N) sans allocation/query/réclamation.
30 cohortes/cinq catégories par OS :36 clôtures,24 non-publications ;10 sous-cohortes
1/2/3/4/6 dans deux ordres,32 clôtures et agents/buffers hors lot conservés.
12 refus de forme/21 replays ; cinq seuls CTests directs par OS, puis seuls
témoins modifiés, et14 revues passent.12 526 anciennes lignes exactes hors
fins de ligne ; boucle individuelle témoin5 clôtures avant1 refus conservée.
Le [raccord physique collectif privé](../test/benchmarks/reports/physical-cohort-completion-20261102/README.md)
lit tous les Worlds avant le batch natif ; SessionView et les scopes possédés/
empruntés réutilisent le même noyau de parcours.30 cohortes/cinq catégories par
OS,180 jambes physiques/17 625 pas,108 clôtures/24 cohortes non publiées à l’aller ;
chaque retour est explicitement autorisé, sous grants/ledgers originaux.174 crédits
de lecture consommés, sans retry ni application ajoutée. Six seuls CTests par OS,
12 revues et12 364 anciennes lignes exactes ; aucune nouvelle API publique.
Trois Worlds indépendants, horloges/réservations propres : contacts couplés et
réservations communes ne sont pas qualifiés. Le [noyau de pas de scène](../test/benchmarks/reports/physics-scene-step-kernel-20261102/README.md)
sépare maintenant invalidation, staging, unique Update et observation/résultat
derrière un contrat statique sans Jolt ; le Context conserve corps/solveur.
45 cas de protocole/cinq catégories par OS, dix seuls CTests et huit revues ;
13 704 anciennes lignes conservées hors deux métriques CPU de19 JSON. Quotes,
crédits et les180 jambes/17 625 vrais pas des cohortes restent identiques.
Le [propriétaire embarqué de scène](../test/benchmarks/reports/jolt-scene-owner-20261102/README.md)
regroupe solveur/jobs/arène/filtres, lease/profil et identité/version/entrées,
sans heap ou PIMPL supplémentaire. Rôles/observation/listener restent au Context.
Dix seuls CTests par OS et dix revues ; layout conservé1408 octets Windows/1568
Linux, alignement16, quotes/180 jambes/17 625 pas inchangés.13 752 lignes de
référence avec probe exactes hors deux métriques CPU de19 JSON.
Les [bindings corporels privés](../test/benchmarks/reports/jolt-body-binding-20261102/README.md)
possèdent désormais paramètres d’agent, rôles et faits de contact ; l’environnement
ne retient plus ces paramètres. Capture possédée compacte et mutations de test
en place conservées. Dix seuls CTests par OS, puis seule branche après correction
d’includes ; douze revues qualifiées. Layout/quotes1408 octets Windows/1568 Linux
et13 752 lignes historiques conservés hors les deux mesures CPU.
Le [témoin physique de scène partagée](../test/benchmarks/reports/jolt-shared-scene-20261102/README.md)
qualifie cinq situations de contact entre trois agents dans le même solveur :
120 paires avec/sans collision et15 360 Updates par OS,24 variantes par situation.
Les contacts changent la réponse réelle ; callbacks/intervalle et cinq refus
`unsupportedSource` restent vérifiés. Cinq seuls CTests par OS, deux revues ;
code de production inchangé. Le Context public reste mono-agent : les corps
supplémentaires et leurs commandes appartiennent à la fixture, sans admission
Native collective ou certificat de trajectoire.
La [capture physique commune](../test/benchmarks/reports/jolt-scene-capture-20261102/README.md)
partage maintenant records corporels, création par ID et flux borné avec la branche
existante ; ancien recorder/création retirés.120 captures de cinq corps par OS
survivent à la destruction source : état initial et32 frames/contacts exacts,
3 840 Updates détachés, horloge explicite et36 crédits sans remboursement.
Onze seuls CTests initiaux, puis six et cinq selon les fixtures modifiées ;
seize revues qualifiées. Les anciennes données et tailles branche/Context restent
identiques ; aucun défaut/budget ou mode public ajouté.
La [lecture cohérente de cohorte](../test/benchmarks/reports/cohort-physical-observation-20261102/README.md)
partage maintenant la primitive d’actuation individuelle avec le port complet
de corps : identité/version/instant communs, clés ordonnées et faits possédés.
Revalidation de tous les corps et entrées d’actionnement, crédit par appel,
aucune publication de préfixe valide ni Update.90 cas scriptés/deux adaptateurs
et120 cas Jolt/cinq catégories par OS ; quinze seuls contrats directs et18 revues
qualifiées, anciennes données conservées hors les deux mesures CPU.
La [composition capture/read-set](../test/benchmarks/reports/cohort-capture-composition-20261102/README.md)
relie maintenant observation, snapshot privé et revalidation dans une opération
cumulative commune, utilisée par la branche et la fixture de scène partagée.
90 cas scriptés/120 cas Jolt par OS, cinq catégories, onze seuls CTests directs
et dix revues qualifiées ; anciennes sorties exactes,36 crédits du rejeu fermé
et tailles conservés, aucun Update supplémentaire.
La [porte d’application physique](../test/benchmarks/reports/cohort-source-application-20261102/README.md)
est maintenant commune à WorldAttempt et à la capture partagée : crédit,
consommation terminale, permission, revalidation entière puis application unique.
Bindings/read-set retenus dans les352 octets supplémentaires préadmis de la
fixture, sans champ de production ajouté.90 cas scriptés/120 cas Jolt par OS,
24 Updates/96 refus sans Update et120 doubles appels refusés ; onze seuls CTests
initiaux puis cinq après includes corrigés, douze revues qualifiées. Anciennes
données exactes hors métadonnées de fixture ;36 crédits de rejeu conservés.
L’[admission native de réponses communes](../test/benchmarks/reports/cohort-native-response-20261102/README.md)
partage maintenant le noyau du producteur terminal : requête, réponse certifiée,
limites, intention, support et suivi.120 prévisions Jolt communes/360 réponses
natives par OS ;24 groupes publient72 corps avant24 Updates,96 refus ne publient
aucun préfixe. Onze seuls CTests par OS, seize revues qualifiées ; anciennes
sorties,6912 octets de fixture et36 crédits exacts. Aucun mode public ajouté.
La [publication Service commune](../test/benchmarks/reports/service-joint-publication-20261102/README.md) est maintenant raccordée :
préparation/publication partagées avec le mouvement individuel, staging sous
budget Agent et admission hôte avant le seul Update.120 groupes/360 réponses
par OS,24 publications/72 reçus puis claims non terminaux,96 refus sans préfixe.
120 préflights refusent avant callbacks ; quinze seuls CTests par OS,
dix-huit revues et anciennes sorties exactes. Aucun mode public ajouté.
La [préparation collective après intentions](../test/benchmarks/reports/service-cohort-intents-20261102/README.md) est maintenant raccordée :
capture native avec suivi restauré, un callback de prédiction commune, puis
réutilisation sans second follow.120 préparations/120 refus/120 exceptions
et120 probes de liaison par OS ; dix-sept seuls CTests puis cinq scènes,
huit revues et13 842 anciennes lignes exactes. Ancien input/producteur privé
remplacé ; aucun mode public ou plafond augmenté.
Les [parcours physiques privés](../test/benchmarks/reports/service-joint-journeys-20261102/README.md)
utilisent maintenant les intentions et le profil effectif emprunté :30 parcours/
72 arrivées corporelles par OS, dont12 refus en mouvement puis continuations
explicitement autorisées par l’hôte, à crédits cumulés.2 510 vrais Updates et
6 180 reçus corporels par OS ; seize seuls CTests, dix revues et14 013 anciennes
lignes exactes. Projection technique de préférence arrondie, garde natif inchangé.
Le [provider injecté dans le parcours privé](../test/benchmarks/reports/service-provider-journeys-20261102/README.md)
reste partagé : même Service/Jolt, profils et translation d’ancre explicites,
Ground construit depuis les triangles physiques et stamps natifs. Les six refus
numériques de ce lot sont [corrigés par le driver Motion existant](../test/benchmarks/reports/service-joint-driver-20261102/README.md) :
30/30 parcours Ground,60 corps par OS, repos observé ; maximum1 276/2 305 crédits,
aucun défaut/plafond ou garde relevé. Le rollout de scène fermée réutilise les
requêtes strictement identiques ; algorithme natif inchangé, travail non dépensé
et remboursement distincts. Douze refus permission/source puis continuations hôte
restent explicites. Cinq seuls CTests par OS,30 nouveaux contrats de phase/quota,
dix revues qualifiées ;7 352 anciennes lignes et24 anciens succès Ground exacts.
Prototype arrêté au quota et7 997 lignes de préfixe identiques conservés.
Aucun fichier de production ou port public changé ; Ground général non qualifié.
Le [noyau de restauration fermé commun](../test/benchmarks/reports/jolt-replay-kernel-20261102/README.md)
compose maintenant liaison des corps, solveur et observations pour le producteur
individuel de production Lab et le collectif privé. Contrat statique unique,
phases/crédits/source/application conservés chez leurs propriétaires ; ancien
bindWorker et boucle collective remplacés. Six seuls CTests avant/après par OS,
23 171 anciennes lignes exactes,24 cas sous une même suite A/B/A pour les deux
consommateurs, douze revues qualifiées. Aucun champ retenu ou plafond ajouté.
La [tentative collective native Lab](../test/benchmarks/reports/jolt-service-cohort-owner-20261102/README.md)
possède maintenant préparation, capture, fit, réponses et admission derrière les
deux contrats Service existants. La fixture choisit les paramètres et injecte la
mutation tardive, sans boucle de préparation/application concurrente. La capture
native sans historique remplace celle de fixture dans les parcours ; propriétaire
2 304 contre 6 912 octets, worker/payload et coûts globaux distincts. Le wrapper
vide à un acteur est supprimé ; la fixture de replay conserve son historique utile.
Six seuls CTests avant/après par OS, puis cinq seuls consommateurs nettoyés ; dix
revues qualifiées, trente nouveaux essais/cinq catégories par OS. Les 23 285
anciennes lignes restent exactes, dont trente arrivées Ground/soixante corps et
trente Volume ; maxima observés 1 276/963, travail et budgets inchangés. Permission,
source périmée, publication refusée et application consommée gardent leurs causes,
sans préfixe, grant renouvelé ou retry. Le [driver natif](../test/benchmarks/reports/cohort-motion-driver-native-20261102/README.md)
et la branche partagée gardent leurs contrats ; aucune stratégie recopiée.
Les [portes natives de composition](../test/benchmarks/reports/service-cohort-capabilities-20261102/README.md)
sont exercées avec cet adaptateur : trente essais/cinq catégories par OS,
six publications/Updates et24 refus avant préparation ; zéro crédit sur refus.
Cinq seuls CTests finaux par OS, quatre revues propres et10 950 anciennes lignes
exactes ; référence compilée précédente réutilisée après contrôle des sources.
Le garde reste unique dans Service, sans allowlist recopiée dans les consommateurs.
Les [cohortes mixtes](../test/benchmarks/reports/mixed-service-capabilities-20261103/README.md)
sont désormais exercées : trente groupes/trois membres chacun par OS, six ordres
de requêtes et inscription dans les deux sens ; observation, déviation, action
active, formation admise et réglage invalide refusent tout le groupe avant
préparation physique. Six actions et douze membres formés conservent leur autorité ;
aucun préfixe publié. Cinq seuls CTests finaux par OS, quatre revues propres et
10 980 anciennes lignes exactes dans ce lot. Le [contrat de progression](../test/benchmarks/reports/formation-progress-contract-20261103/README.md)
corrige maintenant le succès scalaire sans déplacement :30 variantes/cinq catégories
et neuf seuls CTests par OS,11 010 anciennes lignes Lab exactes ; assemblage de
contournement et deux contrôles concurrents supprimés. Cinq revues strictes passent ;
les deux constats53/32 sont désormais [résolus par phases](../test/benchmarks/reports/formation-candidate-phases-20261103/README.md) : capture membres/support, layouts, exécution puis scellement privés dans le
même propriétaire. Quatre seuls contrats par OS,34 anciennes lignes exactes,
quatre revues strictes/cognitives propres ; aucune allocation, stratégie ou API
ajoutée. Le [corpus public C/Java](../test/benchmarks/reports/formation-progress-public-20261103/README.md) qualifie maintenant trente cas/cinq catégories par port et OS, avec deux membres,
fermeture des entrées puis rejeu exact de douze programmes ;18 refus gardent
leurs causes. Six petites corrections échouent avec l'ancien propriétaire sur
chaque port/OS, puis passent après restauration/recompilation exacte. Deux seuls
CTests et le main Java de formation par OS,22 tests de scope et revues ciblées.
La [publication de formation Studio](../test/benchmarks/reports/studio-formation-publication-20261103/README.md) utilise désormais les propriétaires communs de mouvement et de métadonnées
terminales ; l'ancienne boucle concurrente est supprimée. Quinze balayages/cinq
catégories par OS :24 publications partielles rouges deviennent zéro ;96 refus
avant publication et15 erreurs de rapport après frame complète, sans reprise.
Quinze compositions terminales par OS couvrent solveur/refus/exception/allocation.
Quatre CSV et39 JSON conservés hors CPU et trois faits de workspace mesurés.
Le refus stopping hérité au pas471 est [corrigé dans l'admission du support nominal](../test/benchmarks/reports/native-nominal-support-20261103/README.md) :
six seuls contrats du nouveau lot passent par OS, dont16 parcours Studio des
deux stratégies et36 continuations natives. Probes/refus rouges conservés ;
pas de simulation physique externe qualifiée. La [préparation Studio par phases](../test/benchmarks/reports/studio-formation-preparation-20261103/README.md) extrait capture des membres et conservation des traces sous le contrat statique
d'admission existant ; calcul de quota, refus et publication inchangés. Un seul
CPP strict/cognitif propre : le constat35 est levé, aucun fichier de production
ajouté. Deux seuls CTests par OS, douze Recast édités/allers-retours à64 MiB,
seize CSV exacts/63 JSON hors CPU ; travail natif, mémoire et111 injections
identiques. Le contrôle du support nominal réutilise preview, prévisions et
publication existants ; budgets et défauts inchangés. Rapports de rejeu compacts,
assertions de chaque frame conservées ; constat cognitif52 hérité identique sous
LINT-002. La [qualification publique C/Java](../test/benchmarks/reports/nominal-support-public-20261103/README.md) couvre90 cas/cinq catégories par port/OS :36 parcours au repos,6 060 frames
identiques (états complets et comptes de travail/mémoire), quatre contre-épreuves
rouges et restauration/recompilation exacte. Quatre seuls CTests et23 tests Python
par OS, anciens contrats Java de préparation rejoués ; aucun changement de production.
Le [rejeu des neuf refus Ground](../test/benchmarks/reports/ground-historical-current-20261103/README.md)
conserve18/27 succès par OS :54 rejeux originaux,14 variantes réduites,
68 audits sûrs et34 paires identiques hors CPU. Le témoin de travail est réduit
à quatre agents (pas470 ; rotation466), deux agents passent au pas864.
Le [mérite temporel corrigé](../test/benchmarks/reports/ground-temporal-merit-20261103/README.md)
préserve chaque projection sur le profil entier, en gardant le premier critère
strict et le certificat collectif. Dix CTests/25 tests Python par OS ;76 audits
finaux sûrs. Les18 grandes réussites et quatre capsules sont conservées par OS.
Le témoin termine869 sous trois ordres ; son quart-de-tour avec translation
refuse466 et les neuf grands cas restent ouverts. Le [diagnostic du repère](../test/benchmarks/reports/ground-frame-diagnosis-20261103/README.md)
sépare deux rotations réussies et six translations refusées ; mêmes sorties entre
OS et16 audits sûrs. Z+10 conserve routes XY et poses jusqu'au pas391 inclus.
La réserve absolue historique est nommée/documentée sans changer la formule,
huit objets SDK recompilés identiques par OS et cinq seuls CTests finaux par OS.
Le [diagnostic causal](../test/benchmarks/reports/ground-stall-causality-20261103/README.md)
conserve38 audits Windows : petits témoins terminaux en observation explicite,
refus conservés ; neuf grands cas encore38 à54 non-terminés/64 après1800 pas.
Deux raffinements sont rejetés, sources et objets originaux restaurés ; huit
exécutions du seul CTest Windows `intent-progress`, aucune nouvelle qualification OS globale.
Suite : conflits persistants et coordination entre pairs, sans réduire les marges
ni modifier les réglages ou les verdicts ; compteur128/222 inchangé.
Un profil Callgrind du témoin précédent est conservé,
comportement exact hors CPU, sans comparaison CPU au parent.
Les ports collectifs Service/Lab restent privés ; aucune physique hôte ou
composition générale déduite de ces replays.
ARCH-001/KIN-001 restent ouverts, aucun mode/API/ABI ou défaut nouveau.
Autres capacités/parités, formations/actions et observation avec replan restent ouvertes.
L’instant déclaré reste fourni par l’hôte, sans preuve de son temps externe.
Le [scope partagé direct](../test/benchmarks/reports/shared-scene-scope-20261102/README.md)
`lab-shared-scene` sélectionne seulement ses cinq situations ; composer avec
`lab-physics-branch` pour la capture/le propriétaire commun.21 tests Python exacts
par OS, témoin rouge et plans bornés passent ; aucun nouveau rejeu natif pour ce
catalogue. Les anciens scopes, dont `lab-physical-cohort`, restent identiques.
128/222,11 tickets inchangés.
L’[interruption native sous pression mémoire](../test/benchmarks/reports/action-interruption-publication-20261102/README.md)
réutilise maintenant le clear préparé Motion et le diagnostic best effort :
plus d’exception de message après annulation partielle. Rouge/vert Windows/Linux,
30 cas/cinq catégories par OS,24 annulations/six refus et18 fautes injectées ;
trois seuls CTests directs, quatre revues et200 anciennes lignes exactes par OS.
Aucun arrêt/contact physique externe déduit des observations fournies ; raccord
des contacts partagés et autres reset/annulations encore ouverts.
La [configuration de fixture avant propriétaires](../test/benchmarks/reports/ground-fixture-setup-20261101/README.md)
est qualifiée séparément : setup const sous concept,Scenario validé avant
Terrain/Engine/World,wrapper historique identité et exceptions sans retry.
Dix-huit cas/cinq catégories par OS,trois seuls CTests par OS,huit revues
strictes/cognitives passent ;96 CSV/métriques/prédictions historiques exacts.
Raccord du point d’entrée limité à un include/un appel ; aucune nouvelle
capacité physique publique ni correction des deux refus corporels déduite.


Dense, contacts/actions et parités physiques publiques restent ouverts ;
aucune clôture de ticket ni nouvelle case globale déduite de ces48 parcours. La [réparation
native séparée](../test/benchmarks/reports/controller-validation-owner-20261101/README.md)
regroupe les trois validations inchangées dans le cycle de vie : contrôleur
602→582 lignes, reconfiguration restaurée sans relever la limite600. Quatre
contrats directs par OS et quatre revues qualifient ce lot distinct ; les48
parcours sont ensuite rejoués sur les binaires finaux, tous exacts face à la
première qualification du profil. Le garde de taille reste à la configuration.
Source fermée,
aucune projection, hausse de budget ou relance implicite. Perturbations, dense et ports
restent ouverts ; compteur128/222 inchangé. Aucune récupération arbitraire d’exception ou capacité publique qualifiée. Les plafonds manuels World restent hérités.
Ne plus extraire de façade ; ne pas restaurer le World vivant, cacher un World
dans le modèle stateless ou réinjecter une vitesse prévue dans un second servo.
Le [noyau de contrôles](../test/benchmarks/reports/motion-control-search-20261031/README.md) est désormais séparé de son évaluateur : contrat statique,
état local et phases bornées partagés ; ancien chemin inline supprimé. Trois seuls
contrats directs avant/après par OS, cinq catégories126/9/9/12/24 et36 traces
historiques par OS préservées ; CSV modèle identiques. Les quatre unités finales
passent strict/cognitif au seuil25 inchangé : le constat local58 est corrigé.
Aucun algorithme, mode, défaut ou budget changé ; les parcours physiques restent
incomplets et ne deviennent pas une preuve d’infaisabilité globale.
Aucun nouveau port SDK ou parking qualifié.
Garder les refus Ground, l’unique autorité World et les budgets. Les anciennes limites restent
ouvertes ; aucune case close par le regroupement. Compteur128/222,11 tickets actifs.
[Commandes et propriétaires](gradle_build.md). Aucun job vivant après qualification.

Appliquer la [revue SOLID obligatoire](../CODE_REVIEW.md#solid-obligatoire) en plus des cinq contrats et des conventions existantes. Nommer propriétaire, contrat, consommateurs et composition ; vérifier responsabilités, extension, substitution, interfaces et dépendances. Ne pas déduire une conformité globale des lots déjà verts ; constats hérités sous ARCH-001.

La [capture post-update](../test/benchmarks/reports/lab-update-observation-20261029/README.md) est partagée par initialisation et pas terminés, avant le retour d’erreur :288 variantes/252 échecs tardifs par OS, zéro état périmé, 576 refus avant backend. Le même test avec l’ancien objet retrouve252 états périmés ; quatre seuls CTests Lab par OS, revues stricte/cognitive et catalogue de scopes passent. Les12 CSV Ground restent identiques ; une coordonnée d’obstacle procédural corrigée d’un ULP. Le [reçu physique consommé](../test/benchmarks/reports/lab-step-receipt-20261029/README.md) est qualifié dans LabRunner : 14 parcours d’échec et288 variantes par OS, temps/frames/événements et finitude réels conservés, six refus typés avant Update sans temps consommé. Rejeu du seul objet original :14 erreurs de finitude et13 de temps/frame/événement, toutes corrigées ;12 CSV Ground et télémétrie historique identiques par OS. Cinq seuls contrats Lab par OS, strict final des quatre unités ; runLab cognitif86 hérité reste sous LINT-002/ARCH-001. Saturation réelle des caches, contacts/mutations, autres corps et dynamique nette restent ouverts.

Le [Runner et son témoin partagés](../test/benchmarks/reports/lab-runner-composition-20261029/README.md) sont qualifiés : mêmes sources et objets Runner/télémétrie par OS, cinq seuls CTests Lab,591 updates pour591 pas dans le parcours composé normal et revues des trois unités de test propres. Le CLI reste sans wrapping. L’extraction reste sans changement de sémantique ; le reçu/horloge est qualifié dans le lot dédié.

Les [entrées World possédées](../test/benchmarks/reports/lab-owned-inputs-20261029/README.md), l’[observation d’actuation](../test/benchmarks/reports/ground-response-composition-20261029/README.md) et la [lecture géométrique actuelle](../test/benchmarks/reports/ground-contact-source-20261030/README.md) gardent leurs limites. La [configuration/admission d’actionnement](../test/benchmarks/reports/lab-actuation-config-20261030/README.md) migre cinq composantes de gravité/amortissement/plafond vers le schéma et les choix utilisateur, avec défauts et baseline164 inchangés ;49 clés Lab ont un catalogue partagé. Trois mondes aux défauts historiques,18 mondes/72 pas libres,15 refus d’entrée/intervalle,5 refus numériques avant Update et15 variantes d’ownership par OS. Quatre parcours composés par OS : deux arrivées591/593, clamp nul incomplet après2400 updates réels, réponse débordante refusée avec zéro update/temps ; aucune pose ou vitesse appliquée par le garde. Ancien World :129 contrôles en échec et arrivée591 malgré clamp nul ; ancien lecteur ignorant le choix explicite. Six seuls CTests directs et13 tests Python par OS passent ; nouveaux parcours rejoués seuls après corrections de fixture, quatre unités C++ qualifiées en revue dans leurs cohortes conservées. Les36 CSV physiques Windows et17 captures ordinaires par OS restent identiques hors deux métriques CPU. Le [diagnostic des deux hôtes](../test/benchmarks/reports/ground-execution-gap-20261030/README.md) reste valide : linéaire physique7 refus/5 plafonds,0/12 allers-retours, modes7/8 chacun12/12 par OS ; les7 poses sont aussi refusées par la surface baked complète. Le [raccord par modèle libre](../test/benchmarks/reports/ground-driven-bridge-20261030/README.md) reste expérimental Windows : 54 essais isolés reproduisent la réponse libre via les contrôles choisis, 30 contre-exemples si la vitesse prédite est réinjectée au servo. Les 36 parcours composés restent incomplets, malgré zéro perte de support observée ; 8 différences de réponse sur 46 874 pas. Ce raccord ne remplace pas les modes7/8 historiques qualifiés. Un seul CTest Ground passe, 12 CSV plats identiques ; aucun modèle de contact ni passage global livré. La [préparation/application du pas](../test/benchmarks/reports/lab-step-preparation-20261030/README.md) est maintenant séparée dans World : commande complète privée ou refus typé, puis application/observation uniques sous le même appel sérialisé. Cinq seuls contrats Lab par OS et revue stricte/cognitive World passent ;48 CSV par OS identiques, cinq autres captures identiques hors deux champs CPU. Aucun nouveau port, défaut, mode ou grant retenu ; refus linéaires conservés. Le [contrat de parking/réveil](../test/benchmarks/reports/physical-parking-20261030/README.md) qualifie cinq catégories de18 variantes par OS dans le seul agent/body, avec revue stricte/cognitive propre. Sans promesse, exception du modèle et rollback ; capture native advanced sans modèle,18 contrôles retenus insuffisants au servo ; repos réel, petit réveil et équilibre libre actif distincts. La documentation limite la correspondance contrôle/réponse au pas ajusté au modèle. Constat restant : provenance de l’actionnement distincte du statut d’achèvement. La [préparation du corps piloté](../test/benchmarks/reports/driven-body-owner-20261030/README.md) est extraite : candidat privé avec origine modèle/parking, refus sans candidat gardant son compte de travail renvoyé ; aucun contrôleur, oracle ou hôte dans ce calcul. Suivi, validité, support et publication restent chez leur propriétaire. Six contrats directs avant/après par OS ont les mêmes sorties natives ; revue stricte/cognitive propre,22 tests du seul module Python de sélection à la référence. Statuts/API/ABI/défauts et comportement conservés ; aucune nouvelle capacité de contact. La [provenance des certificats du pas](../test/benchmarks/reports/driven-step-stamp-20261030/README.md) est maintenant fournie par le propriétaire qui prépare le mouvement, avant changement de curseur ; le choix par `modelSteps` est retiré. Douze variantes par OS corrigent huit certificats erronés sur la référence ;36 refus/exception/quota gardent une sortie de certificats vide. La préparation d’action pure et la classification de frame restent séparées de l’admission. L’origine d’actionnement modèle/parking/action/attente reste à raccorder au consommateur physique avec la parité requise avant toute exposition publique ; ce reçu de terrain ne constitue pas ce nouveau contrat. Autres paramètres Lab, contacts/corps/mutations et couplage des en-têtes générés restent sous ARCH-001 ; aucun passage global, nouveau mode SDK ou modèle de contact livré. Aucune case close. Compteur128/222 inchangé. Aucun job de validation vivant ; génération des bindings seulement étudiée.

Les [scalaires Lab](../test/benchmarks/reports/lab-scalar-validity-20261029/README.md) conservent69 refus sur23 float directs et20 bornes par OS ; défauts manuels et calculs dérivés restent à qualifier. Les [corps compacts](../test/benchmarks/reports/ground-compact-body-20261029/README.md) conservent18 parcours réels/576 maintiens/72 refus par OS. Les [ancres Ground](../test/benchmarks/reports/ground-exact-anchors-20261029/README.md) gardent12/12 allers-retours des deux préparateurs par OS ; linéaire7 refus/5 plafonds et Recast24/32 dans ce lot parent.

Le [garde CMake](../test/benchmarks/reports/cmake-include-directories-20261029/README.md) conserve11 424 résolutions identiques, REAL_PATH du helper15 148→268 (+3 inventaire). Configuration instrumentée490,7→297,6s sur une paire, sans gain CPU/global déduit ; 22 tests Python sélectionnés/OS et configurations réelles qualifiés. Les scratchs des lots clos sont retirés après archivage vérifié, références physiques/historiques conservées.

La [représentation corporelle Studio](../test/benchmarks/reports/actor-body-representation-20261028/README.md) partage maintenant primitive native, maillage et bornes typées : capsules compactes sphériques, boîtes distinctes, dimensions invalides refusées par un seul propriétaire. 60 variantes/106 refus et 12 contacts analytiques par OS, six sélections Windows ; quatre seuls contrats Windows/trois Linux passent, dont le trafic historique. Ancienne signature et contrôle Jolt dupliqué retirés. Réponse physique, mutations en vol et plages extrêmes restent ouvertes ; compteur128/222 inchangé. Les [requêtes corporelles invalides](../test/benchmarks/reports/body-query-inputs-20261028/README.md) sont désormais refusées avant collision Jolt : NaN auparavant retournée sans contact reproduite ; 204 refus par OS (108 ancres, 12 centres, 84 balayages), contacts historiques et 72 variantes de support conservés. Deux seuls contrats par OS et deux unités strictes/cognitives passent ; aucun réglage changé. Contacts physiques et mutations en vol restent ouverts.

La [frontière de compilation de collision](../test/benchmarks/reports/collision-header-boundary-20261028/README.md) : les trois façades gardent BodyAudit opaque, le point de composition porte le contrat complet et son emprunt explicite. Dépendants 64→14 dans les 120 objets Windows et 52→14 dans les 96 Linux ; objets tous identiques à la référence, trois probes par phase/OS, trois/deux seuls contrats passants. Aucun gain CPU ou build global déduit. Suite : contacts/support physiques et mutations après publication, avec les seuls consommateurs directs.

Coût multidomaine qualifié : borne pure partagée, sans cache ni allocation ;
2 352 variantes par OS, 17 contrats puis quatre finaux et FFM/publication,
208 captures Recast, 29 variantes streaming et 21 benchmarks passent.
Estimations Ground 147 072→110 688 ; boucle de 32 requêtes 219,293→172,3855 ms
(−21,4 %), sous 320 ms inchangées avec contrôles stables. Les deux propriétaires
sont les seuls objets modifiés sur 427 par OS. [Preuves et limites](../test/benchmarks/reports/domain-route-cost-20261024/README.md).
Ground horizontal reste qualifié dans son [périmètre conservé](../test/benchmarks/reports/ground-raster-integration-20261025/README.md).
Comptage d'arêtes de détail qualifié dans son [périmètre conservé](../test/benchmarks/reports/ground-detail-sampling-20261025/README.md).
Recherche de hauteur partagée et conversions vérifiées : 71 280 comparaisons,
30 constructions et 12 refus verticaux par OS ; 36 contrats puis un contrôle
final par OS, FFM/publication, mémoire, 208 paires Recast et 21 benchmarks passent.
Streaming 171,7705 ms sous 320 ; deux objets modifiés sur 427 par OS.
[Cinq catégories et limites](../test/benchmarks/reports/ground-detail-height-20261025/README.md). Les neuf grands refus Ground et les tickets globaux restent ouverts.

Le garde de parité Java conserve 14 tests et 67 audits, avec lectures de fixture
partagées et fraîcheur disque explicite : Windows CTest 28,32 s sous 60 s,
FFM/publication et validations Linux ciblées passent. Les anciens timeouts et
lancements de profil invalides restent dans les [preuves](../test/benchmarks/reports/java-parity-mutation-inputs-20261025/README.md).
Reprise technique : `build/studio-route-duration-20261028/NEXT.json`.
La recherche des sept empreintes anciennes parmi 413 blobs Git antérieurs
ne retrouve aucun correspondant en brut/LF/CRLF. La fidélité intégrale reste
ouverte sous REG-002 ; ne pas répéter la reconstruction sans nouvel indice
de source/outillage. Réception/publication des deux propriétaires C++ qualifiée dans son périmètre
ci-dessous ; notifications terminales/interruption également qualifiées. Suite :
primitive C/Java livrée en ABI 1.140 et [matrices composées](../test/benchmarks/reports/ground-action-ports-20261028/README.md)
qualifiées : 144 publications/240 cas terminaux et 120 parcours historiques
par port/OS, trois seuls CTests et main Java ciblé par OS. Production inchangée.
[Fraîcheur des reprises Studio](../test/benchmarks/reports/studio-continuation-validity-20261028/README.md) corrigée : captures périmées
refusées avant remplacement direct/publication, source conservée par le job.
Cinq seuls contrats Windows/quatre Linux, 55 mutations de champs et quatre parcours
d’action par OS ; quatre parcours applicatifs Windows. Physique non simulée
conservée dans les rapports. Les [réglages d'action Studio](../test/benchmarks/reports/studio-action-settings-20261028/README.md)
sont maintenant possédés par l'acteur et issus du schéma : six choix, panneau et
persistance 11/lecture 10, tolérance et vitesse publiques sans overrides cachés.
Neuf seuls contrats Windows/huit Linux, quatre parcours historiques par OS et
1 709 points des guides identiques ; quatre bibliothèques natives identiques.
Dix unités strictes passent ; préparation sous 25, step30/schedule68/panneau42
restent ouverts. Memcheck du codec propre ; complet inconclusif sur instruction
Jolt non reconnue, sans rebuild de contournement. La [permission des accès et les
défauts de capacités](../test/benchmarks/reports/studio-action-access-20261028/README.md)
sont maintenant migrés : sept choix d'action, neuf défauts numériques sous schéma,
12 avec11/10 lus. 108 frontières/17 refus de données, huit arrivées d'action/deux
marches par OS, trois obstacles refusés ; huit consommateurs Windows puis seul
contrat corrigé/enrichi, huit contrats Linux puis seul contrat enrichi passent.
Revue des huit unités et mémoire du codec/calcul10 673/10 673 propres ; Native et
1 709 points des guides par OS identiques. Suite : contacts/mutations après
publication, autres corps/modèles ; autres préréglages sous ARCH-001.
L'[admission des métadonnées Studio](../test/benchmarks/reports/actor-publication-validity-20261028/README.md)
est corrigée : NaN publiée reproduite, garde pur partagé avant synchronisation,
contrats natifs de valeurs réutilisés. 2 269 refus et six publications valides
par OS ; deux seuls consommateurs puis seul test corrigé par OS, revue/mémoire
propres, archives natives identiques. Ancienne fixture à axes nuls réparée ;
aucun seuil relâché. Retour court `actor-publication-contract`. Contacts,
mutations et autres corps restent ouverts ; compteur128/222 inchangé.
Les [producteurs Runner ciblés](../test/benchmarks/reports/studio-publication-producers-20261028/README.md)
sont maintenant qualifiés sous ce garde : 24 parcours réservés/huit modèles par
OS, 32 arrivées d'acteurs réservés, 80 actions réservées et 16 actions modèle. 31 556
observations réservées et 6 220/6 216 observations de modèles Windows/Linux ; 52 projections
historiques identiques, quatre archives Native/publication inchangées. Deux seuls
CTests par OS ; revue stricte propre, main de fixtures 204/129 ouverts sous LINT-002.
Les rapports restent not_simulated/motion_models_only et unverified ; pas de
Memcheck Jolt répété. La [provenance des documents](../test/benchmarks/reports/studio-document-source-20261028/README.md)
est maintenant corrigée : mêmes révisions de sources indépendantes ne partagent
plus autorité/rapport ; copies/snapshots et durée de vie des pins sont vérifiés.
Step/reset étrangers conservent le travail pending, jobs et Application revalident
origine/destination. Six seuls CTests Windows/cinq Linux, quatre parcours historiques
et huit mutations géométrie/profil par OS, 16 équivalences async et six arrivées
applicatives Windows passent. Les mutations finissent après reset explicite du
simulateur ; aucune récupération physique en vol qualifiée. Douze unités strictes/
cognitives et Memcheck Document propres ; deux constats hérités de headers restent
sous LINT-002/ARCH-001, Native et guides historiques identiques. Suite concrète :
contacts/support après publication et autres corps/modèles, en conservant refus,
observations et récupération explicitement autorisée. Compteur128/222 inchangé.
L’[adaptateur de contacts corporels](../test/benchmarks/reports/studio-body-contact-20261028/README.md)
partage les formes natives et refuse les identités inconnues. Le défaut d’arrivée
Recast découvert par son consommateur est maintenant [corrigé](../test/benchmarks/reports/tracking-curvature-capture-20261028/README.md) :
borne de courbure future à la bonne distance, capture exacte conservée dans la
région finale, garde numérique de débordement. Référence32 reconstruite :
20→24 arrivées, quatre récupérées en aller/retour et monde initial/édité, aucune
perdue ; mêmes 32 géométries. Dix seuls CTests par OS, 162 cas de courbure,
216 captures/12 frontières et anciens parcours passent ; 29 220 observations
par OS sous V/A/J stricts, commande et publication identiques. Revue stricte et
mémoire propres ; cognitifs hérités 26/71 restent ouverts. Les quatre cas
Recast-2 incomplets et quatre routes indisponibles ne sont pas résolus.
Les [préférences rejetées](../test/benchmarks/reports/tracking-contact-refusal-20261028/README.md)
restent exclues, sans changement de budget ou mode. Suite : contacts/support
après publication, mutations et autres corps/modèles ; conserver ces huit issues
Recast et distinguer admission cinématique d’une réponse physique d’hôte.
Le [cycle natif multi-providers/actions](../test/benchmarks/reports/action-composition-20261028/README.md)
est qualifié : 192 parcours complets par OS, même suite Service/Engine, cinq
catégories et dix anciens parcours conservés. Une seule cible/CTest par OS,
revue et mémoire ; production/budgets/ABI inchangés. La case de cycle de vie
discret est close ; contacts/mutations après publication, autres corps/modèles,
Surface/Volume corporels et parité de ces nouveaux parcours restent à qualifier.
L'ancien test `exercise` à complexité53 reste sous LINT-002 ; nouvelle fixture
sous25. Ne pas requalifier toute la physique ni répéter le corpus historique
sans nouvel indice. Retour court : scope `action-composition`, chemins du test
et du header partagé ; aucune campagne Java/Studio/benchmark pour ce seul test.
Pour le retour court, fournir les `--path` du composant et ses scopes explicites ;
ces chemins ne sélectionnent aucun test. Pour Python, répéter `--python-test` :
[37 cas ciblés par OS au29octobre](../test/benchmarks/reports/scoped-python-tests-20261029/README.md),
modules exacts, scopes refusés avant Git et absence de découverte de packages étrangers.
Le [Git de lecture sans refresh](../test/benchmarks/reports/scoped-git-readonly-20261101/README.md)
conserve maintenant l’index, même après écarts de stat entre OS. `numstat`
distingue les vrais changements sans rafraîchissement global : huit tests
d’inventaire et22 du runner par OS, deux seuls fichiers Python sélectionnés.
Les deux sondes réelles gardent l’index ;239,1s de préparation initiale observées,
sans mesure contrôlée de gain CPU. Le garde CMake possède sa [qualification
distincte du29octobre](../test/benchmarks/reports/cmake-include-directories-20261029/README.md).
Les autres scopes demandés gardent leurs contrôles ; suite globale seulement si demandée.
L’[admission réservée Native](../test/benchmarks/reports/driven-preparation-owner-20261101/README.md)
consomme désormais le producteur de candidat emprunté,avec adaptateur modèle
par défaut. Deux CTests par OS avant/après,30 variantes/cinq catégories et huit
revues qualifient ce périmètre ; sorties historiques exactes. Le [contexte
Engine injecté](../test/benchmarks/reports/engine-preparation-context-20261101/README.md)
remplace maintenant ce raccord direct dans les étapes d’exécution : vue privée
empruntée,modèle choisi au point de composition après les mêmes gardes.
Cinq CTests avant/après par OS,six revues et111 anciennes lignes exactes.
Le [raccord physique privé](../test/benchmarks/reports/physical-preparation-port-20261101/README.md)
qualifie désormais cette admission avec une capture Lab : trente variantes/cinq
catégories, six applications réelles par OS et deux anciens CSV exacts.
Le [parcours physique réservé](../test/benchmarks/reports/reserved-physical-journey-20261101/README.md)
qualifie trois allers-retours individuels et deux invalidations sur corps en
mouvement par OS, avec les mêmes observations et crédits. Porte empruntée
partagée par suivi et séquences, causes réservées conservées ; aucune application
sur refus. Les sweeps sphériques proposés ne prouvent pas la physique continue.
L’[entrée Service privée](../test/benchmarks/reports/service-preparation-entry-20261101/README.md)
accepte maintenant le contrat de producteur sous les gardes existantes ; vue
nonnull seulement après admission. Le chemin public conserve son adaptateur
modèle, ses actions et ses reçus. La [capture Lab sur Service](../test/benchmarks/reports/lab-service-capture-20261101/README.md)
qualifie trente variantes/cinq catégories et six applications World par OS,
sans shim modèle ou intégration supplémentaire. Vue immuable des vrais inputs
Ground fournie par le même owner de fixture ; anciens consommateurs adaptés.
Les [séquences préparées séparément](../test/benchmarks/reports/terminal-prepared-step-20261101/README.md)
conservent leur owner, leur tentative et leur ledger ; préparation sans World,
admission puis application/acquittement uniques. Abandon/double préparation
invalident sans retry ; six séquences complètes et432 pas par OS qualifiés.
Suite : candidats de séquence raccordés au producteur Service, puis parcours
complet ; enveloppe continue et exposition publique restent ouvertes.
Le choix public reste le modèle,aucune capacité physique nouvelle livrée.
Les [knots privés confondus](../test/benchmarks/reports/trajectory-knot-continuity-20261026/README.md)
sont corrigés dans le propriétaire du fitting : source/callback/quota brut conservés,
proposition stationnaire refusée. 864 variantes et six contrats ciblés par OS,
deux unités strictes, mémoire et seul benchmark trajectory contrôlé passent.
Audit 360 courbes : 216 échantillons manquants→0 ; 288 courbes sans doublon/
122 256 champs flottants identiques au bit près. Continuité globale toujours ouverte :
les [spans positifs très courts](../test/benchmarks/reports/trajectory-small-span-20261027/README.md)
sont maintenant qualifiés jusqu’à 2⁻⁷⁰ : 1 440 variantes droites et 30 analytiques
par OS, six contrats directs par OS ; 360 courbes/149 040 champs flottants restent
bit à bit identiques. Revue, mémoire et seul benchmark trajectory passent.
L'[admission continue](../test/benchmarks/reports/ordered-cursor-admission-20261027/README.md)
refuse les liens/portails non découpés sans remplacer le mouvement courant :
192 variantes, port C, 48 paires de followers et 36 parcours courbes par OS ; six
contrats directs par OS, revue/mémoire passent. 13 056 commandes ordinaires restent
bit à bit identiques dans ce lot d'admission. La [projection/prévisualisation
ordonnée](../test/benchmarks/reports/ordered-trajectory-window-20261027/README.md)
corrige ensuite la fenêtre large : **6/16→0/16 arrivées prématurées**, 512 départs
et 100 parcours retenus complets par OS ; huit contrats directs par OS, trois
unités strictes et Memcheck passent. Deux anciens parcours Undulating Linux
restent à 4 641 pas, une action exécutée/acquittée chacun. Les deux seuls
benchmarks concernés passent leurs comparatifs contrôlés ; l'ancien inconclusif
reste conservé. Profil ciblé conservé et inspecté, aucun gain CPU global déduit.
Le [contrat natif du curseur](../test/benchmarks/reports/crossed-journeys-20261027/README.md)
est maintenant qualifié : 256 parcours croisés/retours proches complets par OS,
quatre modes, sens/échelles/portées/repères et observation corrigée, horizon par
défaut. La nouvelle stagnation passe de 4 096 pas sans arrivée au repos au pas
951 ; quatre contrats directs par OS, deux unités strictes, mémoire et seul
comparatif navigation-engine passent. Le kernel de projection reste partagé,
les frontières d'action sont préservées. L'[intersection numérique de vitesse](../test/benchmarks/reports/velocity-lens-20261027/README.md)
est réparée sans relever les limites ni le budget : 108 variantes permanentes,
16 parcours physiques en S avec deux arrêts/reprises chacun et cinq contrats
directs par OS ; cinq revues, mémoire et deux comparatifs concernés passent.
Les sept alertes de l'ancienne sonde restent datées ; la requalification
contrôlée à dab696a8 passe de 59/64 à 64/64 arrivées cinématiquement valides
par OS, sans certificat de monde retenu. Le [look-ahead physique](../test/benchmarks/reports/physical-lookahead-20261027/README.md)
est qualifié au contrat de span retenu stable : 384 parcours et 768 cycles
arrêt/reprise par OS, quatre familles, trois échelles et deux sens/repères/
portées/vitesses/cadences. Réparation couplée partagée dans les contraintes,
ancien helper métrique supprimé ; 216 variantes numériques, cinq consommateurs
directs/quatre familles par OS, cinq revues, mémoire et deux comparatifs passent.
Les 64/64 trajectoires brutes restent valides. La [préparation du suivi](../test/benchmarks/reports/tracking-approach-contract-20261027/README.md)
possède désormais sa règle d'approche, à comportement conservé : 384 variantes,
deux contrats directs par OS, 64 parcours/17 922 commandes/512 observations
identiques avant/après par OS, deux revues, mémoire et deux comparatifs passent.
Le [producteur courbe](../test/benchmarks/reports/curve-tracking-owner-20261027/README.md) est aussi extrait vers le suivi avec paramètres
restreints : 192 variantes/trois familles et deux contrats directs par OS, mêmes
commandes avant/après ; revue/mémoire et comparatifs ciblés. Ancien helper retiré,
aucune nouvelle autorité/ABI. L'[approche ancrée](../test/benchmarks/reports/discrete-approach-boundary-20261027/README.md) est corrigée :
216 variantes/deux frontières et 576 nouveaux parcours physiques/96 anciens
discrets par OS ; trois contrats directs, quatre revues, mémoire et trois
comparatifs passent. Croisière 0,5→2 m/s, 398→145 pas sur la droite 6 m ;
512 observations publiques et 32 parcours ajustés identiques par OS.
La [frontière d'approche retenue](../test/benchmarks/reports/retained-approach-frontier-20261027/README.md)
répare les deux immobilisations : **4/4 arrivées Recast par OS**, 832/5 082 pas,
action exécutée/acquittée une fois. Le contrôleur seul reproduisait le blocage
avec les 72 points et leurs métadonnées ; il termine en 1 997 commandes.
96 variantes et deux rollbacks, quatre contrats directs par OS ; 64 parcours/
12 142 commandes et 512 observations Linux identiques hors tailles 360/752→368/760.
Le [contrat d'arrêt](../test/benchmarks/reports/braking-response-lattice-20261027/README.md)
corrige les six maintiens : **24/24 arrivées Ground, 8/8 Recast par OS** sous les
deux politiques. Le suivi conserve son objectif géométrique ; l'arrêt répare sa
réponse physique, sans progression impossible vers sa pose courante. 216 arrêts
sur demi-espaces/rayons/repères, sept contrats directs par OS, trois unités strictes,
mémoire et profil ciblés passent ; deux comparatifs passent, troisième ELF identique.
64 parcours/512 observations Linux entièrement identiques, tailles 368/760 stables.
Les [six conversions exactes](../test/benchmarks/reports/kinematic-widening-20261027/README.md) sont explicites ; le scan spécialisé de la fixture passe, deux contrats directs
par OS et SDK identiques au bit près. La [réponse terminale à état complet](../test/benchmarks/reports/terminal-response-20261027/README.md) qualifie les enveloppes natives : 18/18 arrivées rapides au repos au plafond original, 216 variantes permanentes et dix contrats directs par OS. Les 64 parcours historiques et huit Recast par OS terminent ; extractions sans changement du flux, limites/budgets/ABI conservés. Actions/mutations, contacts, jonctions et jerk continu restent ouverts. Le [préfixe courbe couvert](../test/benchmarks/reports/curve-prefix-capture-20261027/README.md) corrige la stagnation sans consommer une branche extérieure : 96 variantes de certificat et 144 parcours au repos par OS ; les 12 entrées originales terminent en 72–73 pas. Neuf consommateurs directs, Dungeon et Undulating walk passent ; deux anciens replans sont récupérés, soit 14 arrivées/32 départs walk avec les 18 refus initiaux conservés. Le refus de recherche Undulating links avec politique identité a ensuite été isolé sans mouvement. L'[échec antérieur et les essais rejetés](../test/benchmarks/reports/reserved-corpus-20261027/README.md) restent conservés. Le [propriétaire bidirectionnel](../test/benchmarks/reports/bidirectional-owner-20261027/README.md) est maintenant extrait à comportement conservé : complexité 128→sous 25, quatre contrats directs par OS, mémoire et comparatifs ciblés passent. Le [guidage avant la première route complète](../test/benchmarks/reports/route-feasible-first-20261027/README.md) est maintenant corrigé sous le même quota total : 108 chaînes, 108 refus de quota insuffisant et 108 sens inverses, 576 comparaisons indépendantes ; sept contrats ciblés par OS, dont les trois Recast, passent. Links termine sous 600 s inchangées. Les entrées courantes comptent 60/96 arrivées et 36 refus physiques initiaux par OS ; leurs poses correspondent au producteur historique commité ; la reproduction intégrale du rapport reste ouverte. Revue des deux fichiers, mémoire et comparatif de la branche concernée passent ; seul l’objet bidirectionnel change. La [reconstruction historique](../test/benchmarks/reports/historical-reserved-20261028/README.md) retrouve les 96 mêmes entrées que les fixtures qualifiées ; reproduction intégrale toujours refusée pour dix écarts de points et sept empreintes absentes des 413 blobs examinés. Le [contrat de récupération après notification](../test/benchmarks/reports/terminal-ground-invalidation-20261028/README.md) empêche une ancienne route terminale de renouveler une tentative. 480 situations Ground/OS, cinq catégories par adaptateur, notifications avant/après le refus et états physiques conservés ; huit parcours modèle ajoutés, 18 au total et 14 arrivées après récupération explicite. Neuf seuls CTests/OS et neuf revues strictes passent ; les refus cognitifs hérités `replace` 30 et `replay` 66 restent identiques à la base et ouverts sous ARCH-001. Le plafond de source 600 est rétabli par déplacement de la projection pure vers le convertisseur de trames existant, sans nouveau fichier de production. Les [matrices de publication antérieures](../test/benchmarks/reports/ground-owned-landing-20261028/README.md) restent sélectionnées. [Port C/Java ABI 1.140](../test/benchmarks/reports/ground-replacement-ports-20261028/README.md) qualifié pour la primitive : cinq catégories/60 variantes par port et OS, anciens offsets et consommateur conservés, six seuls CTests et main Java sélectionné par OS. Les deux archives C++ natives sont identiques à la base. Suite : porter les matrices composées de publication/notification, puis mutations physiques, autres corps/modèles et Studio. Direction, vitesse géométrique et réponse terminale sont séparées ; makeIntent sous 25.
Follower hérité 113, certificat arrondi 26 et fixture 59 restent ouverts sous
ARCH-001 ; six unités strictes passent, diagnostic cognitif conservé.
La configuration Linux a exigé une reprise avec les outils du cache ; anciens
timeouts conservés, aucune nouvelle copie de SDK ni plafond CTest relevé.
Cusps, fitting hors campagne, jerk continu, actions/mutations et lifecycle entre providers
restent ouverts ; 127/222 cochés, 95 ouverts et 11 tickets globaux ouverts.
Aucun passage global déduit.
Ne pas relancer les campagnes sans rapport.
La [limite du certificat](../test/benchmarks/reports/ground-certificate-layout-20261026/README.md)
est réparée sans relever le garde CMake : distances XY privées, arithmétique
identique ; certificat et reconfiguration passent sur les deux OS. Prévision
discrète : 48 variantes et quatre contrôles 0/1 par OS, cinq contrats ciblés et
deux parcours avec action acquittée par OS ; revue stricte propre et mémoire
sans erreur/fuite. Les timeouts initiaux restent conservés sans devenir passants.
Le [rafraîchissement de route](../test/benchmarks/reports/route-refresh-goal-20261025/README.md) est qualifié :
168 variantes et ports C/Java par OS,Recast,mémoire,benchmarks ; Lab11/13.
La [continuation du plan admis](../test/benchmarks/reports/accepted-route-continuation-20261025/README.md)
conserve la géométrie et les observations physiques : 312 variantes natives,
huit contrats/FFM/publication, Recast et 13/13 contrats Lab nominaux par OS.
Memcheck : 940 268 allocations/libérations, zéro erreur/fuite. Les variations
restent à 15/16 par OS ; le refus tardif ne prouve pas la scène impossible.
21 contrats absolus passent, six comparatifs modifiés passent et world-state
reste inconclusif (référence instable), sans qualification temporelle globale.
Le [rejeu Windows au même dossier](../test/benchmarks/reports/lab-scenario-file-20261025/README.md)
est corrigé : contrat I/O permanent Windows/Linux, huit replays physiques,
trois unités strictes et neuf tests d'outillage passent ; noyau natif identique.
Garder la référence temporelle active ; ne pas restaurer les anciens candidats.
Clipping horizontal et comptage d'arêtes sont intégrés dans leurs périmètres qualifiés.
Le correctif de hauteurs est intégré et poussé dans `ef55720e`. Le domaine
d’identités de régions est maintenant [qualifié localement](../test/benchmarks/reports/ground-region-identity-20261025/README.md) :
36 cas/36 contrats natifs par OS, FFM/publication, mémoire, Recast, routes et
benchmarks passent. Le rouge d’origine reste conservé. L’[inventaire courant](../test/benchmarks/reports/native-static-refresh-20261025/README.md)
qualifie 814/814 fichiers,843 recettes,zéro diagnostic/timeout sur d8a54269, avec
mêmes analyseur, règles et base. Les 65 anciens refus passent,749 passages conservés.
Les cinq consommateurs SDK sont maintenant qualifiés dans leur [lot installé](../test/benchmarks/reports/sdk-consumer-qualification-20261025/README.md).
Les six dernières sources optionnelles sont [qualifiées statiquement](../test/benchmarks/reports/lab-validation-20261025/README.md).
L'[extraction des ancres Ground](../test/benchmarks/reports/ground-funnel-anchors-20261025/README.md)
est corrigée : le spacing intérieur ne supprime plus les endpoints/corners.
48 variantes,24 contrats Ground et13 ports/FFM/publication par OS ; trois corpus
Ground Recast par OS, revue stricte et mémoire passent. Admissions18/20→20/20 ;
les contrôles MotionPlan restent inchangés.21 gardes absolus passent, mais la
comparaison stricte des deux points ajoutés et un pic de référence424,121ms
restent non passants. Aucune qualification temporelle globale.
L'[assemblage des portails continus](../test/benchmarks/reports/continuous-portal-endpoints-20261025/README.md)
conserve maintenant leurs endpoints natifs, sans point théorique hors plage.
Windows : 269 refus→2 ; six audits historiques Linux : 1 536 comparaisons,
281 158 points, zéro orphelin, 33 refus d'endpoints d'action conservés.
Dix contrats natifs et dix ports/FFM/publication par OS, revue et mémoire passent ;
les 29 captures plates restent identiques avec 20/20 admissions.21 gardes absolus
et trois comparatifs fonctionnels passent ; garde interne streaming refusé,
pics candidat382,254ms/contrôle564,932ms. L'attribution des jonctions est qualifiée.
Les [endpoints d'action](../test/benchmarks/reports/ground-action-endpoints-20261025/README.md)
sont maintenant réparés avant attachement/publication dans le même calcul Query.
Deux fichiers remplacés supprimés ;2304contrôles,26contrats Ground et12ports/FFM
par OS, revue/mémoire passent. Six audits historiques Linux :1536comparaisons,
281073points, zéro refus de support ; trois corpus stricts Windows passent aussi.
Les29captures et20admissions restent identiques ;60endpoints debug/actions concordent.
21gardes absolus et trois comparatifs stricts/temps contrôlé passent ; maximum
candidat streaming184,053ms sous320ms. Les anciens pics restent conservés,
sans qualification d'horloge globale.
Le [repère planaire retenu et les captures par résolution](../test/benchmarks/reports/ground-raster-owner-20261026/README.md)
sont intégrés : Ground prépare les valeurs sous son contrat léger, le stream
retient l'origine seulement après publication réussie, même vide. 48 variantes,
135 préparations par OS et 8 100 cas numériques passent ; quotas exacts, refus,
patchs et cache sont vérifiés. Les régressions d'intention et de bornes restent
passantes ; 24 contrats Ground puis 14 natifs/ports/FFM/publication par OS, revue
stricte et mémoire sont qualifiés. 843 739 allocations/libérations, zéro erreur/fuite.
Les six audits par OS gardent zéro perte/hors-support/erreur : extras 6→4, les
quatre initiaux Dungeon marche sont corrigés ; même paire projetée après édition
en marche/liens, joignable dans le mono aux endpoints streamés. Actions 45→37,
trois points d'écart entre OS conservés. Projection/corps restent ouverts.
Le premier essai temporel est refusé. Le profil motive la préparation dense O(T)
et l'union exacte ; 21 gardes et huit triplets finaux passent, timer interne max
174,576 ms sous 320 ms. Workload total +6,1 % sous +10 % inchangés ; aucun gain
CPU général ni qualification physique/bit à bit déduit.
La [progression aux coutures](../test/benchmarks/reports/ground-linear-progress-20261026/README.md) est maintenant qualifiée :
1 008 variantes, capture native 16 384 pas sans arrivée → 415 pas, 29 contrats
et FFM/publication par OS ; revue de cinq unités et mémoire passent. Le plan
complet conserve son union valide après refus de courbe, avec statut explicite
et contrôles par pas. Les 64 parcours par OS donnent 30 arrivées, 16 refus de
corps et 18 refus d'observation, zéro limite contre six auparavant ; les 24
parcours projetés compatibles arrivent. Six audits/1 536 comparaisons par OS
restent sans perte/hors-support/erreur ; 21 gardes et quatre comparatifs contrôlés
passent, sans gain CPU général revendiqué. Profil frais conservé et inspecté.
Le [certificat Ground par vue](../test/benchmarks/reports/ground-view-incidence-20261026/README.md) est qualifié :
144 variantes, garde malformée vérifié par sonde, 29 contrats et FFM/publication
par OS ; revue stricte et trois contrôles mémoire passent. L'incidence reste
propre à chaque vue, avec connexions géométriques exactes et frontières conservées.
Les six plans streamés refusés sont réparés : 41/43 arrivées et 52/54 actions
exécutées/acquittées par OS, contre 35 arrivées dans le diagnostic Linux initial.
Les deux refus monolithiques sont corrigés sur les deux OS par la [prévision discrète](../test/benchmarks/reports/ground-discrete-prediction-20261026/README.md) : 2/2 arrivées avec action exécutée/acquittée, 48 variantes et quatre contrôles 0/1 ; cinq contrats SDK Linux et les deux parcours ciblés passent aussi. 73 728 requêtes /
221 184 champs sont identiques avant/après la preuve centrale anticipée ; mêmes
résumés des parcours réels. Allocations 2 660 912→965 182, sans erreur/fuite ;
ce n'est pas une mesure RSS. 21 gardes et trois comparatifs qualifiés, avec deux
confirmations bornées après contrôle navigation-engine inconclusif. Trajectoire
−15,6 %, phase Ground −28,5 % sur le benchmark conservé ; aucun gain CPU général.
Profil frais 12 941 échantillons, zéro perdu, conservé et inspecté. L'audit du
corridor Ground sélectionné est clos dans son contrat ; physique/actions,
contrôleur et autres domaines restent ouverts. Prochaine action : continuité des spans, de l’action et monde autoritaire.
**124/222 validées, 98 ouvertes ; aucun ticket global clos.**
Le refus physique perturbé et permission-roundtrip.json Studio restent distincts.
Réutiliser le CMake/Ninja du cache pour éviter le changement
d’alias du compilateur ; ne pas rejouer les campagnes Ground inchangées. Windows,
headers système,Studio/Java et Vulkan complet restent hors de cette qualification.
Les sources, commandes et identités des anciens clients `/tmp` restent dans
les preuves ; reconstruire seulement les clients nécessaires au rejeu.

Stockage : appliquer le [cycle de vie obligatoire](storage_lifecycle.md).
Le [garde de reprise incrémentale](../test/benchmarks/reports/storage-build-toolchain-20261025/README.md) choisit maintenant CMake/CTest
dans le cache du build, préserve les alias et refuse un outil absent avant
compilation. Cinq catégories, reprise réelle Windows/Linux et suite outils
qualifiées ; 19,51 Mo Windows et 19,59 Mo Linux logiques de comparaisons
fermées retirés après vérification. Autres wrappers/writers toujours ouverts.

Le [retrait des comparaisons closes](../test/benchmarks/reports/storage-final-20261025/README.md) conserve les sept sources en attente, les références actives et les builds courants : `build/` passe de 21.726 à 19.713 Go logiques. Huit lots terminés sont retirés après conservation des entrées/résultats ; huit ZIP et deux conteneurs bruts sont remplacés sans perte. 184.93 Mo Linux logiques sont retirés de 63 scratchs fermés. Sept vérificateurs historiques et 27 empreintes préservées passent ; aucun rebuild déclenché. Rétention des autres writers toujours ouverte, aucune contraction du VHD revendiquée.
Pour une restauration historique, consulter les reçus de remplacement du rapport ; extraire seulement les fichiers nécessaires. Les anciens chemins des huit lots terminés sont contenus dans `build/storage-final-20261025/closed-inputs-outputs.zip`.

Passation du **24 octobre 2026**. Le lot de migration a validé Clang 22 Release,
le SDK installé C++/C/plugin et ses contrats de frontière ; qualification datée.
Transport CBS Java : propriétaire et six packages consommateurs déclarés,
13 gardes et bindings7/7, FFM/publication locale passent.
[Périmètre Java](../test/benchmarks/reports/java-cbs-transport-20261009/README.md).
Préparation Java : les deux dépendances partagées de `motion.schedule` sont déclarées, sans cycle ni retour autorisé ; 14 contrats et audits passent. [Preuve ciblée](../test/benchmarks/reports/java-preparation-ownership-20261020/README.md).
Arrivées proches corrigées : six flux lents, 18/18 replays Windows/Linux ; extension Linux 54/54 navigations et 216 arrivées, sans succès perdu ; 76 contrats Windows, 63 Linux, FFM/publication, 21 contrats/21 comparatifs et quatre profils. Qualification stricte des courbes 45/54 : neuf entrées de l’îlot ont deux plans courbes sur quatre, sans échec de navigation. ABI 1.128, défauts et baseline164 inchangés. [Qualification ciblée](../test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md). Ce lot ne constitue pas un passage global des 125 tests Studio ; le desktop est compilé, sans session GUI interactive. L’essai trop large a été rejeté après 137 passages et un échec sur 138 contrats exécutés ; les 16 contrats non exécutés sont repris dans le périmètre final.
PLAN-001 : CBS borné livré dans le [périmètre accepté](cbs_delivery_scope.md).
Les neuf grands refus locaux Ground restent ouverts, distincts des refus des
grands catalogues de préparation/coordination. Les huit optimums exacts CBS
restent hors critères de clôture ; modes et refus exacts conservés.

La guidance stationnaire raccorde les extrémités isolées sans relever de plafond :
576 variantes,288 routes/288 refus attendus ;94 contrats puis deux finaux et
FFM/publication par plateforme,216 configurations C/Java par plateforme,
72 nouveaux cas concordants sur les quatre ports.298 rapports historiques
conservent leurs faits hors CPU ;21 binaires protégés identiques. Profil ciblé
sans perte/pile inconnue, pas de qualification globale GUI/CPU/architecture.
[Contrat, cinq catégories et limites](../test/benchmarks/reports/ground-endpoint-visibility-20261019/README.md).

Les 50 routes diagnostiques sont admises ; 47 suivis isolés terminent contre 43,
sans perte. La prévision utilise le suivi réel ; son préfixe glissant reste local
à un rollout, sous support stable et identité physique bit à bit, sans cache
retenu par agent. Les trois refus isolés restants ont un contact inévitable au
pas suivant dans leur état terminal capturé : agir plus tôt sur le couplage
jerk/support/courbure. Les six grands replays conservent 26/15/21 arrivées selon
l’ordre ; aucun gain collectif n’est revendiqué et les neuf refus locaux restent
ouverts. [Cinq catégories, preuves et limites](../test/benchmarks/reports/ground-prediction-gate-20261020/README.md).

Validations finales : 56 contrats et Gradle/FFM/publication par plateforme ;
95 contrats Linux avant l’extraction d’identité, 94/95 Windows puis garde réparé
par déplacement du workspace et sept contrôles finaux. Studio intent-step 121,62 s,
stopping 124,12 s sous 180 s inchangées. 149 rapports historiques revus sous leurs
contrats ; 24 différences d’identité conservées, sans perte d’arrivée. 35 rejeux
référence/candidat par plateforme après extraction, 192 arrivées bornées conservées.
Les 21 entrées de benchmark sont reliées au SDK complet ; deux modifiées passent
les comparatifs originaux, 19 gardent leur identité. Cache ULP : −55,91 % d’instructions
sur un refus identique, sans verdict CPU global. Le refus Clang strict du contrat
CBS est désormais corrigé :14diagnostics courants/huit sites, puis zéro ; huit
objets et deux archives natives identiques, CTest Windows/Linux conservés.
[Qualification et limites](../test/benchmarks/reports/cbs-explicit-widening-20261024/README.md). Le contrat IndexedAdjacency est maintenant qualifié :11diagnostics levés,
quatre contrats par OS avant/après, seize objets et deux archives natives identiques,
Memcheck et quatre mutants négatifs passants ; assertions conservées.
[Contrat, annotations locales et limites](../test/benchmarks/reports/indexed-lifecycle-20261024/README.md).

Relevé initial daté du 25 octobre (`c42ccf5b`) : **814 fichiers / 843 recettes**,
**749 passent / 65 échouent**, 206 diagnostics uniques, zéro timeout/source modifiée.
Les 26 sources de production en refus à cette base sont couvertes par les lots
[dépendances](../test/benchmarks/reports/production-dependencies-20261025/README.md),
[Vulkan conditionnel](../test/benchmarks/reports/vulkan-include-boundary-20261025/README.md) et
[contrats privés](../test/benchmarks/reports/native-production-clarity-20261025/README.md).
Le [chargement Win32](../test/benchmarks/reports/vulkan-win32-symbol-20261025/README.md) conserve sa qualification
native matérielle ; SDK complet Vulkan-ON et C/Java GPU restent hors portée.
Les [imports de 23 fixtures](../test/benchmarks/reports/fixture-dependencies-20261025/README.md) lèvent 47 diagnostics,
avec corps/assertions conservés, 23 revues strictes, 39 contrats/FFM/publication
par OS et bibliothèques de production identiques.
Les [trois gardes d'arrondi](../test/benchmarks/reports/rounding-fixtures-20261025/README.md) lèvent neuf autres diagnostics :
propriété de pile explicite, déclaration inter-unités partagée, quatre sources
strictes, 12 passages avant/après, huit objets et quatre bibliothèques identiques.
Les [identités enum inconnues](../test/benchmarks/reports/enum-contracts-20261025/README.md) qualifient trois autres entrées :
25 diagnostics dont quatre exceptions locales du checker étayées par la règle
C++ et des contrôles négatifs ; cinq sources strictes, 43 passages natifs/C et
FFM/publication passent. Deux archives natives identiques ; la DLL C Windows
reliée de nouveau n'est pas déclarée identique. Valeurs invalides/refus conservés.
Les [deux fixtures d'allocation](../test/benchmarks/reports/allocation-fixtures-20261025/README.md) qualifient dix autres diagnostics :
huit providers C explicites, handlers refusant une bad_alloc sans injection,
deux sources strictes, huit passages avant/après et contrôles négatifs passent.
ASan/UBSan partiel et Memcheck des consommateurs :286375allocations/libérations,
zéro erreur/bloc vivant ; quatre bibliothèques de production identiques.
Les [deux fixtures numériques](../test/benchmarks/reports/numeric-fixtures-20261025/README.md) qualifient douze diagnostics :
division entière conservée et indexation élargie partagée ; deux sources strictes,
seize passages Windows/Linux avant/après et sorties complètes identiques. Contrôles
GCC/Clang UBSan, débordement original reproduit, ASan/UBSan voxel partiel et quatre
bibliothèques de production identiques ; aucune copie SDK supplémentaire.
Les [deux fixtures de graphes](../test/benchmarks/reports/graph-fixtures-20261025/README.md) qualifient 34 diagnostics :
imports directs et trois exceptions intentionnelles documentées, seeds et faux port
conservés ; deux sources strictes, huit passages avant/après et sorties identiques,
contrôles négatifs GCC/Clang et deux ASan/UBSan partiels passent. Quatre objets
et quatre bibliothèques de production identiques ; copies fermées retirées.
Les [observateurs réentrants](../test/benchmarks/reports/reentrant-fixture-20261025/README.md) qualifient une fixture/six diagnostics :
traits et callbacks de copie/destruction conservés, une source stricte, 36 passages
avant/après et sorties identiques ; sondes GCC/Clang, neuf ASan/UBSan partiels et
deux Memcheck propres passent. Deux objets/quatre bibliothèques identiques, copies
fermées retirées.
La [déclaration inter-unités de réservation](../test/benchmarks/reports/reservation-declaration-20261025/README.md) qualifie une fixture/cinq diagnostics :
header privé partagé, deux sources strictes, quatre passages avant/après ; 72 variantes
et 153 frames physiques par run conservées hors durée CPU. Header isolé et refus
de définition statique GCC/Clang passent ; quatre objets/quatre bibliothèques
identiques. Copies fermées retirées ; SDK et builds réutilisés.
La [préparation des entrées de connectivité](../test/benchmarks/reports/connectivity-fixture-20261025/README.md) qualifie une fixture/onze diagnostics :
helper commun avant admission, une source stricte et quatre passages avant/après/45
variantes ; seize modèles GCC/Clang59→13allocations des seuls vecteurs de fixture.
ASan/UBSan partiel et Memcheck6566allocations/libérations propres ; quatre bibliothèques
SDK identiques, objets de fixture modifiés et copies fermées retirées.
La [fixture stationnaire](../test/benchmarks/reports/stationary-fixture-20261025/README.md) qualifie les deux derniers diagnostics de cette base :
une recette stricte, quatre passages avant/après et sorties/refus conservés ;192
préparations GCC/Clang 480→192 allocations des seuls vecteurs, transferts de lease
vérifiés, ASan/UBSan partiel et Memcheck 56 603 allocations/libérations propres. Quatre
bibliothèques SDK identiques, copies fermées retirées. Les 39 fixtures et 26 sources de
production de la base sont couvertes par leurs lots ciblés.
Le [nouvel inventaire configuré](../test/benchmarks/reports/native-static-refresh-20261025/README.md) qualifie la source d8a54269 :
**814/814 fichiers passent,843 recettes couvertes,zéro diagnostic et zéro timeout**,
avec mêmes analyseur, politique, base et exceptions de recettes que c42ccf5b. Les 65
anciens refus passent et les 749 passages sont conservés ;1 781 empreintes immuables.
Les quatre bibliothèques SDK restent identiques. Les [cinq consommateurs installés](../test/benchmarks/reports/sdk-consumer-qualification-20261025/README.md)
sont qualifiés séparément : cinq recettes strictes Linux sans diagnostic, quatre
parcours C++/World/C/plugin par OS et 193 headers publics conservés. Les relances
des builds consommateurs ne recompilent rien ; un package réutilisable par OS.
Les [neuf fichiers Lab/benchmark](../test/benchmarks/reports/lab-validation-20261025/README.md) passent leurs douze recettes strictes ;
les onze sources initialement hors base sont ainsi couvertes avec les consommateurs
installés. 843 recettes précédentes conservées, neuf ajoutées ;1 781 empreintes
revérifiées et quatre bibliothèques identiques. Le rejeu initial donnait10/13 par OS ; le [rafraîchissement qualifié](../test/benchmarks/reports/route-refresh-goal-20261025/README.md)
donne maintenant11/13,douze arrivées et deux clearances encore refusées.
L'observation d'accélération du Lab reste à qualifier ; aucun passage global déduit.
**Aucun nouveau scan global ni passage complet du Lab déduit** ; headers système
et portées statiques Windows/Studio/Java/Vulkan complet restent ouverts. [Inventaire complet et limites](../test/benchmarks/reports/native-static-inventory-20261025/README.md).

Qualifications locales conservées, dans leurs périmètres :

- Ground :contour original initialisé lorsque les échantillons de détail sont désactivés ;720 constructions/1440 routes/144 refus par OS,ports,ASan/UBSan,Memcheck,corpus historiques et21 benchmarks. [Preuves et limites](../test/benchmarks/reports/ground-zero-sampling-20261024/README.md). Le garde de configuration fraîche est restauré :calculs d’échantillonnage déplacés au propriétaire géométrique existant,plafond de source resserré1321→1319 ;131094 comparaisons par OS et contrats Ground passent. L’archive entière se reconstruit hors trois arguments de ligne d’assertion explicitement bornés. [Cinq catégories et limites](../test/benchmarks/reports/ground-sampling-owner-20261024/README.md).
- Hooks Ground adaptés :contrats typés d’allocation/assertion conservés,états locaux et imports corrigés ;21 constats traités dont quatre avis C malloc/free qualifiés. Huit objets gardent code/données/relocations et dix signatures,16 sondes/696 vérifications et20 consommateurs passent ;16 processus mémoire propres. Registres privés toujours empruntés/globaux à l’instance liée,à synchroniser par l’appelant ;aucun service par monde ni nouvelle autorité. [Contrats et limites](../test/benchmarks/reports/ground-hook-contracts-20261024/README.md).
- Érosion Ground :débordement du seuil à128 voxels corrigé par un kernel partagé sous contrat statique et stockage1/2/4 octets selon le rayon ;aucun défaut/plafond relevé. Masques,refus d’allocation et admission atomique vérifiés ;grands rayons réalisables conservés. La préparation scalaire et le retrait des helpers sans consommateur sont qualifiés ci-dessous ; autres capacités compactes à auditer. [Régression et limites](../test/benchmarks/reports/ground-erosion-width-20261024/README.md).
- Préparation Ground : propriétaire scalaire/grille partagé, intention figée avant callbacks et aires exactes64 bits sur tout le domaine int32 public. Quinze contrats natifs et cinq de ports par OS, FFM/publication, dix unités Clang, mémoire et208 paires Recast passent ;21 benchmarks Linux restent dans leurs seuils. Autres capacités compactes et dettes globales ouvertes. [Contrat et limites](../test/benchmarks/reports/ground-build-configuration-20261024/README.md). Java et catalogue acceptent maintenant les bornes nulles de longueur/erreur de polygonisation déjà natives :58 cas,48 constructions/48 publications Engine/96 directions par OS,14 contrats et FFM/publication passent. Deux minima seuls changent ;défauts,ABI et binaires natifs conservés. [Bornes et limites](../test/benchmarks/reports/java-ground-zero-bounds-20261024/README.md). Sorties Ground bornées :capacité exacte admise et écriture hors tampon du corridor partiel corrigée ;912 replays par OS,48 passages natifs/ports Windows/Linux,FFM/publication,mémoire,208 paires Recast et21 benchmarks qualifiés. Passages de portails/échantillons obligatoires et vrais refus conservés. [Cinq catégories et limites](../test/benchmarks/reports/ground-straight-capacity-20261024/README.md). Trois bornes Ground identifiées alignées :angle strictement inférieur à90°,au moins deux points et capacité native de six sommets décrite au catalogue. 51 cas Java par OS,14 contrats,208 tests Python par OS,24 constructions/48 directions et48 vrais refus de budget FFM par OS qualifiés ;défauts,ABI et quatre binaires natifs conservés. [Contrats et limites](../test/benchmarks/reports/ground-domain-bounds-20261024/README.md).
- Rasterisation verticale : encodage commun vérifié avant cast ; route fantôme
sur altitude non représentable corrigée, refus typés conservés jusqu'à Engine.
54 passages de contrats Windows/Linux, FFM/publication, mémoire ciblée, 208 paires
Recast et 21 benchmarks qualifiés ; préparation horizontale/clipping maintenant qualifiés dans le périmètre lié ci-dessus.
[Cinq catégories et limites](../test/benchmarks/reports/ground-raster-encoding-20261024/README.md).
- Code Ground inutilisé : marquage/offset, filtre médian et ancien pipeline de couches privés retirés après découverte des consommateurs ; partition publique `layers` et érosion conservées. 1 285 lignes nettes en moins, 24 identifiants de timers et dix layouts privés préservés par OS ; contrats natifs/ports, FFM/publication et simulateur optionnel qualifiés. Sept candidats de duplication obsolètes retirés, sans nouveau scan global. [Périmètre et preuves](../test/benchmarks/reports/ground-unused-kernels-20261024/README.md). Les trois anciennes entrées privées de fusion/copie de maillages sont également retirées après découverte :478 lignes nettes,deux unités et trois symboles privés ;426 objets SDK survivants par OS et21 exécutables de benchmark identiques,46 contrats/FFM/publication et mémoire qualifiés. [Retrait et limites](../test/benchmarks/reports/ground-mesh-retirement-20261024/README.md).
- Capacités Ground : compteurs8 bits, index24 bits et connexions6 bits contrôlés sans cap global artificiel ; candidats incomplets refusés et ancien maillage conservé. Le workspace commun monotone/layers croît depuis les segments réellement rencontrés ; débordement mémoire de la référence reproduit puis corrigé. Contrats/FFM Windows/Linux, mémoire,208 paires Recast et21 benchmarks qualifiés dans leurs périmètres ; autres champs/algorithmes restent ouverts. [Contrats et limites](../test/benchmarks/reports/ground-compact-capacity-20261024/README.md). Stockage commun qualifié :croissance/copie transactionnelles,échecs typés privés interceptés par les cinq frontières existantes,helper local retiré ;775 injections par OS,contrats/FFM,mémoire,208 paires Recast et21 benchmarks passent. [Preuves et limites](../test/benchmarks/reports/ground-storage-contract-20261024/README.md). Coordonnées Ground :mesures exactes64 bits et préparation pure avant encodage16 bits ;boîtes BV non encodables orientées vers le visiteur flottant existant,bornes de détail partagées,sans agrandir la projection.46 contrats natifs/ports,FFM/publication,mémoire,208 paires Recast et21 benchmarks qualifiés dans leurs périmètres. [Cinq catégories et limites](../test/benchmarks/reports/ground-mesh-coordinates-20261024/README.md).
- CBS/ownership :élargissements explicites,budgets à dépendances directes,contrat-test partagé et IndexedAdjacency qualifiés sans hausse de plafond. [Conversions](../test/benchmarks/reports/cbs-explicit-widening-20261024/README.md), [Budgets](../test/benchmarks/reports/cbs-budget-dependencies-20261024/README.md), [Déclarations](../test/benchmarks/reports/cbs-contract-declarations-20261024/README.md), [Cycle de vie](../test/benchmarks/reports/indexed-lifecycle-20261024/README.md).
- Propriétaires Engine :construction Navigator qualifiée ;instantané public et copie propriétaire du contrôleur conservés,deux étapes privées empruntées,stratégie partagée retenue/transférée/libérée. Trois sources agents et régression strictes propres,36 contrats et144 cas de réglages passent ;193 headers publics/symboles inchangés par OS,huit processus mémoire passent. Aucune identité binaire/gain CPU ni conformité Engine globale déduite. [Contrat et limites](../test/benchmarks/reports/navigator-settings-borrow-20261024/README.md). Les trois dépendances Engine inutilisées sont retirées :84 sources C++ configurées passent la revue stricte Linux ;168 objets/deux archives natives identiques et24 contrats Windows/Linux conservés. [Dépendances et limites](../test/benchmarks/reports/engine-include-dependencies-20261024/README.md).
- Transport C :dépendances directes et copies optionnelles qualifiées dans leurs périmètres ;82 unités C++ FFI et fixture d’action requalifiées par manifests,contrats historiques et FFM/publication par OS. [Dépendances](../test/benchmarks/reports/ffi-include-dependencies-20261024/README.md), [Optionnels et limites](../test/benchmarks/reports/optional-transport-contracts-20261024/README.md). Diagnostics CHECK et bornes des initialiseurs partagés,préfixes ABI réellement courts et assertions conservés. Les fixtures mémoire lèvent49 constats ciblés et une dépendance supplémentaire ;23 fichiers C/27 recettes qualifiés sous Linux/Clang après une réconciliation explicite,52 exécutions historiques,huit sondes négatives et22 passages mémoire. Bibliothèques de production identiques par OS pour ce lot ;aucune qualification globale C++/Java/Studio. [Contrats mémoire et limites](../test/benchmarks/reports/c-fixture-memory-20261024/README.md), [Diagnostics](../test/benchmarks/reports/c-check-diagnostics-20261024/README.md), [Initialiseurs](../test/benchmarks/reports/c-cohort-initializers-20261024/README.md), [Préfixes](../test/benchmarks/reports/c-segment-prefix-20261024/README.md). Le callback piloté passe maintenant le format du fichier entier et la revue stricte ;tokens/objet identiques et16 contrats conservés. [Preuve ciblée](../test/benchmarks/reports/driven-callback-format-20261024/README.md).
- Fixture de capture :17 diagnostics levés,accès contrôlés,deux annotations locales motivées et cinq sondes négatives ;archives/ports C identiques,contrats par OS et Memcheck191 libérations. [Preuves et limites](../test/benchmarks/reports/controller-capture-fixture-20261024/README.md).
- Studio :l’ancien constat cognitif31 du codec de formations est levé par les étapes propriétaires ;le catalogue de clés conserve ses corps. [Décomposition qualifiée](../test/benchmarks/reports/formation-codec-stages-20261023/README.md), [Migration des clés](../test/benchmarks/reports/string-contract-audit-20261023/README.md). Aucun scan global Studio déduit. Aucun ticket ni case supplémentaire clos. Le garde à distance nulle et l’essai de
freinage rejeté gardent [leurs preuves datées](../test/benchmarks/reports/ground-zero-distance-repair-20261020/README.md).

Trois traces privées conservent exactement les préfixes natifs : 64/122/135
commandes anticipées avant refus. Trois alternatives sont écartées : contrôle
réactif supplémentaire au timeout 240 s ; anticipation systématique 49/50 avec
perte d’un autre suivi et Recast ; continuation propre à l’alternative 47/50,
sans gain. [Diagnostic et sources](../test/benchmarks/reports/ground-preview-continuation-20261020/README.md).
23 variantes privées supplémentaires ne donnent aucun remplacement global
qualifié. Témoin hors ligne : 47 résultats du suivi livré+3 du freinage donnent
50 fins et Recast 1799/1800 ;17 145 cordes/842 170 paires exactement séparées. Ce témoin seul ne qualifie
ni sélecteur natif ni transfert de contrôleur.
[Campagne et limites](../test/benchmarks/reports/ground-stoppable-preview-20261020/README.md).
La préparation native ordonnée est livrée C++/C/Java, ABI1.134 : liste explicite
de comportements autorisés, refus typés, contrôleur initial conservant le choix,
prévision correspondante et crédits/ledger/échéance cumulatifs. Les essais ne
réinitialisent ni oracle ni quotas ; refus/exception ne publient aucun préfixe.
37 contrats Windows et37Linux, FFM/publication par plateforme et quatre owners
Clang passent ; Memcheck C++365/C414 allocations libérées, zéro erreur/fuite.
Par plateforme, le SDK complet termine50prévisions conditionnelles (47suivi,
3freinage), exactement égales aux100témoins ordinaires du même SDK/OS. Les huit
JSON historiques Linux restent identiques octet par octet. Profil CPU sans perte
ou pile inconnue, aucune promesse de gain CPU/arrivée collective. Les refus
inter-OS initiaux sont conservés. Les neuf grands refus Ground restent ouverts.
[Cinq catégories et limites](../test/benchmarks/reports/movement-preparation-20261020/README.md).

L’admission de guidance compare désormais la position à sa sous-région assignée, sans élargir la destination ni fabriquer une arrivée. Douze variantes rouge/vert couvrent échelle, rotation et ordre ; la validation isolée conserve les anciens contrats et corpus externes. Les grands refus Ground restent ouverts. [Admission et limites](../test/benchmarks/reports/studio-assigned-subset-20261020/README.md).

Préparation ordonnée Studio optionnelle conservée sous son contrat de permission,
persistance et publication atomique. Le filtre géométrique partagé ajoute une preuve
projetée stricte, sans changer rayon, réserve, quota ni défaut : 30 000 paires
arithmétiques, 288 variantes natives, 47 contrats par plateforme et FFM/publication ;
288 configurations C/Java par OS, dont 72 nouvelles concordantes sur les quatre ports.
Les 12 grands replays conservent les réussites individuelles et passent leur audit
physique : le cas avant passe de 49 à 61 états terminaux, toujours 26 arrivées. Les 21
binaires de benchmark restent identiques et leurs 21 contrats absolus passent. Memcheck
mathématique et trois propriétaires Clang passent ; aucune qualification globale.
[Cinq catégories et limites](../test/benchmarks/reports/stationary-projected-bound-20261020/README.md). Le [contrat Studio optionnel](../test/benchmarks/reports/studio-movement-preparation-20261020/README.md) conserve ses refus initiaux.

Diagnostic de cohorte : quinze prévisions terminent séparément au repos initial, mais
quinze paires mobiles s’intersectent. À 60 s, les trois prévisions restantes terminent
seules ; deux se croisent et la troisième coupe quatre nouvelles occupations garées. Le
CBS natif refuse les tubes élargis déjà superposés au départ avec la marge demandée ;
aucun budget ou rayon n’est modifié.
[Cinq catégories et limites](../test/benchmarks/reports/ground-live-cohort-20261020/README.md).

Le noyau LPA*/D* Lite partage un contrat statique de vue de graphe ; l’adaptateur
matérialisé conserve les corps, ordres et quotas historiques. Les 25 contrats par
plateforme, FFM/publication, Clang, ASan/UBSan et Memcheck passent ; 21 benchmarks
passent, dont 14 binaires identiques et sept comparatifs avec contrôles stables.
Le prototype implicite utilise directement ce noyau et conserve son résultat
incomplet ; aucune réparation collective livrée ni case nouvellement close.
[Cinq catégories et limites](../test/benchmarks/reports/incremental-graph-port-20261020/README.md).

Le premier raffinement adaptatif reste rejeté après perte d’une fin observée
(61→60) ; son [contre-exemple exact](../test/benchmarks/reports/curve-adaptive-certificate-20261020/README.md)
et les régressions sont conservés. La certification conserve maintenant toutes
les courbes déjà admises avant de raffiner la proposition initiale non certifiée,
sans nouveau lissage ni remboursement de travail. Contrat géométrique séparé de
la sélection/publication ; 72 variantes sauvées et 72 incumbents identiques,
76 contrats par OS et FFM/publication, 12 grands replays sans perte et sûrs,
21 benchmarks sous leurs seuils, Clang et sanitaires partiels passent. Memcheck :
9 542 allocations libérées, zéro erreur/fuite. Profil SDK : 3 592 échantillons,
zéro perte/pile inconnue ; surcoûts trajectoire/retarget mesurés, aucun gain CPU
revendiqué. Le témoin sériel avec le SDK corrigé ne termine qu’un membre avant
épuisement des 8 192 pas : les neuf grands refus Ground restent ouverts.
[Cinq catégories et limites](../test/benchmarks/reports/curve-incumbent-certificate-20261020/README.md).

La composition sérielle privée fournit trois fins conditionnelles dans trois des
six ordres sans relance : 2 016 paires au repos et 63 819 intervalles mobile/attente
vérifiés exactement, 5 278/8 192 crédits, fin virtuelle à 54,13 s. Les trois autres
ordres gardent un refus ; les réussir nécessitait des relances non autorisées par
le contrat actuel. L’essai dépend du SDK expérimental gelé, pas du HEAD livré ;
aucune publication/exécution collective ni admission mémoire globale qualifiée.
[Ordres, audit de tous les corps et limites](../test/benchmarks/reports/ground-serial-feasibility-20261020/README.md).
Studio Windows et rapporteur reconstruits après retrait : six contrats ciblés et
Java FFM/publication passent ; le rejeu avant retrouve 61 terminaux/26 arrivées,
faits natifs identiques hors temps muraux et audit physique passant. Les trois
membres restants et le verdict failed demeurent ; aucune session GUI qualifiée.

Les deux états non certifiés sont maintenant sélectionnés sous contrat emprunté :
proposition initiale puis dernier état réparé, sans rejouer le lissage/réparations.
Les buffers privés existants donnent O(N) temps / O(1) stockage supplémentaire ;
la capture allouante est rejetée pour sa régression au cap de 2 900 octets,
restauré à l'identique avant/après. 72 variantes réparées, 72 propositions et
72 incumbents sont conservés ; 76 contrats puis six contrôles finaux par OS,
FFM/publication, 24 configurations C et 24 Java par OS, 12 grands replays sûrs
sans perte et 21 benchmarks passent. Clang, revue ciblée et sanitaires partiels
passent ; Memcheck libère 11 901 allocations, zéro erreur/fuite. Le proposant
implicite privé avec le SDK final termine trois prévisions conditionnelles,
5 293/8 192 pas, 2 016 paires initiales et 64 764 audits mobile/attente : aucune
publication/exécution collective ou admission mémoire globale n'est qualifiée.
[Cinq catégories, rejet mémoire et limites](../test/benchmarks/reports/curve-repaired-certificate-20261020/README.md).
Le fitting et sa réparation sont désormais séparés et qualifiés dans le
[lot propriétaire actuel](../test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md) ; la revue globale reste ouverte.
Le comparateur de cohorte sépare le garde d'identité des scènes et le contrat
pur d'observation : CLI strict conservé, horloges/cohortes et réussites
individuelles protégées, 27 tests Python passants. Toute comparaison entre
politiques exige une preuve indépendante des différences autorisées ; aucune
qualification native ou collective par cette extraction.
[Contrat et limites](../test/benchmarks/reports/ground-cohort-comparison-20261020/README.md).
La visibilité différée reste un choix explicite C++/C/Java/Studio, derrière le
noyau partagé, avec défaut matérialisé conservé ; [périmètre livré](../test/benchmarks/reports/ground-deferred-visibility-20261020/README.md).
L'attente réservée utilise maintenant la géométrie retenue au lieu du cache
`Path::length` absent des chemins de guidance. Régression rouge/verte, 72 variantes,
58 contrats et FFM/publication par OS passent ; desktop reconstruit, trois gardes
ciblés passants, sans session GUI. Revue Clang ciblée et sanitaires partiels
passent ; Memcheck : 6 116 allocations libérées, zéro erreur/fuite. 21 benchmarks
passent : 20 binaires identiques, un comparatif avec contrôles stables. Profil :
438 échantillons, zéro perte/pile inconnue ; audit privé inclus, aucun gain CPU revendiqué.
Le témoin natif Windows/Linux publie 64 occupations / 1 158 points et applique
3 087 commandes, dont 1 078 attentes : trois fins au repos à 54,400003 s,
2 074 464 audits continus exacts et états conformes aux prévisions. 5 293 / 8 192
crédits, un essai par membre ; anciens bindings refusés après révocation et refus
avec marge 0,05 conservé. Ordre de fixture et hôte
cinématique exact seulement : aucune intégration Studio ni admission mémoire
globale qualifiée. Aucune case close. [Cinq catégories et limites](../test/benchmarks/reports/reservation-wait-geometry-20261020/README.md).
Continuation possédée des mouvements déjà réservés livrée C++/C/Java, ABI1.136 :
captures indépendantes, observations complètes et frame atomique, contrôles et
échéance conservés. Douze variantes et sept horloges, 42 contrats/FFM/publication
par OS et onze contrôles natifs finaux ; revue Clang et sanitaires partiels,
Memcheck et 21 benchmarks passent dans ce périmètre. Le témoin Windows/Linux
conserve trois fins au repos, 1 029 frames et 29 984 octets retenus puis libérés ;
ordre privé et hôte exact, aucune publication dans les acteurs Studio qualifiée.
[Cinq catégories et limites](../test/benchmarks/reports/movement-continuation-20261021/README.md).
La sélection de pose reste partagée entre support et publication. Le Runner
prépare maintenant toutes les observations physiques, admet la capacité des traces,
synchronise le solveur puis applique la frame sans allocation/callback. Refus ou
exception ne publient aucun préfixe d'acteurs ; la synchronisation externe peut
être partielle et impose un reset. Comportement/terminaison et formations mobiles
gardent leurs contrats distincts. Limites publiques des traces et du workspace,
défauts générés conservés, schéma 8, snapshot/contrôles/rapports concordants.
36 variantes de refus/exception, trois échecs de croissance, neuf roundtrips,
dix limites invalides et six exécutions configurées ; 31 contrats et FFM/publication
par OS puis contrôles finaux ciblés, Clang et sanitaires partiels, Memcheck des
deux consommateurs passent. SDK natifs et preuves des 21 benchmarks identiques ;
aucun gain CPU/collectif revendiqué, neuf grands refus Ground toujours ouverts.
[Publication corporelle, cinq catégories et limites](../test/benchmarks/reports/studio-actor-frame-20261021/README.md).
La continuation native est raccordée aux acteurs Studio sous permission explicite :
routes indépendantes déjà réservées, observations/horloge exactes, attentes,
révocation et ledger/échéance cumulatifs. Le module d'adaptation dépend des contrats
d'acteur et du SDK ; le Runner compose la publication physique partagée. Capture,
autorisation native et acquittement hôte restent distincts, sans second contrôleur.
[Contrat et limites](studio_reserved_execution.md).
Qualification : 35 contrats Linux ; Windows 34/35 puis neuf contrôles ciblés
après réparation du garde, FFM/publication par OS. Douze variantes d’états, six
replays Ground et Volume avec membre fixe ; dix unités Clang/tidy, sanitaires
partiels et deux consommateurs Memcheck sans erreur/fuite. Les 21 clients de
benchmark sont identiques aux références qualifiées ; profil réel 148 échantillons
sans perte/cadre inconnu, aucun gain CPU revendiqué.
[Cinq catégories et limites](../test/benchmarks/reports/studio-reserved-execution-20261021/README.md).
Le support géométrique de préparation est partagé dans le module natif guidance,
derrière les deux contrats de terrain existants ; ancienne implémentation Studio
supprimée, déplacement mécanique et 37 contrats/FFM par OS.
[Périmètre de l’extraction](../test/benchmarks/reports/native-guidance-support-20261021/README.md).
Le noyau de préparation ordonnée partage préfixes, contrôles et restitution,
derrière un port de domaine ; l’adaptateur prioritaire garde sa sémantique.
48 contrats puis 18 contrôles finaux/FFM par OS, 7 776 variantes concordantes
et 21 benchmarks passent ; quatre replays réussis et deux refus initiaux conservés.
[Contrat, cinq catégories et limites](../test/benchmarks/reports/cohort-preparation-contract-20261021/README.md).
Le producteur spatial conditionnel privé est qualifié : chaîne native partagée,
48 croisements et 48 occupations futures, contrôles tardifs et crédits cumulatifs ;
46 contrats puis 13 contrôles finaux/FFM par OS, cinq unités Clang et Memcheck
sans erreur/fuite. Les 21 benchmarks sont identiques à la référence et passent.
Le cas capturé termine trois prévisions à marge zéro explicite, 5 293/8 192 crédits ;
la marge demandée 0,05 reste refusée. Aucune récupération collective Studio livrée.
[Contrat et limites](../test/benchmarks/reports/stationary-cohort-preparation-20261021/README.md).
Le certificat continu privé couvre les attentes et occupations finales sans copie
des prévisions ni scratch dynamique ; balayage partagé avec la table historique.
96 variantes et 4 096 comparaisons cartésiennes ; 78 contrats/FFM/publication par OS,
trois contrôles Windows finaux, quatre unités Clang et Memcheck sans erreur/fuite.
21 benchmarks passent, dont 20 binaires identiques et un comparatif contrôlé.
Le cas capturé conserve ses trois prévisions et son refus à marge 0,05 ;
67 938 contrôles sous grant diagnostique explicite. Neuf comparaisons historiques strictes passent, hors temps CPU.
[Contrat et limites](../test/benchmarks/reports/stationary-continuous-certificate-20261021/README.md).
Capture propriétaire et grant C++/C/Java qualifiés, ABI1.137 : 192 variantes
C++, 96 C/96 Java par OS, 80 contrats/FFM/publication par plateforme et quatre
contrôles Windows finaux ; cinq unités Clang, Memcheck et 21 benchmarks
identiques passent. Neuf comparaisons historiques conservent les faits hors
CPU ; profil 1 536 échantillons sans perte/pile inconnue. Le témoin public
conserve trois prévisions conditionnelles à 5 293/8 192 pas, 70 018 contrôles
cumulés et le refus initial à marge 0,05, sans publication collective Studio.
[Cinq catégories et limites](../test/benchmarks/reports/stationary-cohort-owner-20261021/README.md). Initialisation C++ sans accolades sécurisée : les plafonds requis restent non accordés ; sept omissions, 13 contrats et FFM par OS, Clang et Memcheck passent. [Correctif et limites](../test/benchmarks/reports/stationary-cohort-grant-init-20261021/README.md). Capture d’exécution avant installation dans les acteurs qualifiée : 24 replays, onze refus, 35 contrats/FFM par OS et trois contrôles finaux par OS ; ancien client conservé, revue et Memcheck ciblés passent. [Cinq catégories et limites](../test/benchmarks/reports/studio-prepared-continuation-20261021/README.md). Départs natifs sériels alignés sur la grille physique commune : 18 configurations rouge/vert, 13 contrats et FFM par OS, revue ciblée et Memcheck (17 942 allocations libérées) ; 21 binaires de benchmark identiques passent leurs contrats absolus sans changement de seuil. [Correctif temporel et limites](../test/benchmarks/reports/cohort-departure-grid-20261021/README.md). Transaction collective Runner qualifiée sous appel C++ explicite : préparation native, table privée, capture avant installation et unique exécuteur ; douze variantes, sept refus tardifs, quatre caps mémoire et quatre arrivées Recast par suite sous les deux modes ordinaires. 38 contrats Linux passent ; 37/38 Windows puis frontière réparée et cinq contrôles finaux passent. Neuf replays historiques conservent leurs faits hors CPU ; revue de 14 unités et Memcheck ciblés passent. Copies privées et anciens chemins retirés ; [cinq catégories et limites](../test/benchmarks/reports/studio-cohort-publication-20261021/README.md). Le pilote de préparation stationnaire64 refuse sans publication, y compris au diagnostic4Mio ; aucun des neuf grands refus Ground n’est clos. Grant collectif persisté et contrôle Studio qualifiés, schéma10 : modes ordonnés et plafonds conservés sans invocation au chargement/reset ; 20 contrats par OS, six contrôles Windows finaux avec vraies entrées ImGui et quatre arrivées, onze unités revues, Memcheck codec/transaction (898 460 allocations libérées), neuf comparaisons historiques après migration exacte du seul bloc non accordé9→10. Ancien lecteur9 refusant10 et pilote64 refusant son budget sans publication conservés. [Cinq catégories et limites](../test/benchmarks/reports/studio-cohort-policy-20261021/README.md). Le transfert explicite depuis le repos d’une récupération est qualifié, avec retrait RAII après publication ; refus/mouvement conservent l’ancienne autorité. Les deux grands replays refusent toujours leurs enveloppes initiales (75/72 contrôles), avec états complets avant/après identiques et poursuite historique inchangée hors CPU. [Quatre catégories et limites](../test/benchmarks/reports/studio-rested-handoff-20261021/README.md). Diagnostic précédent d’admission anticipée : sur les trois ordres historiques, premier contact des enveloppes à l’image272, blocage445/447/445 ; les freinages individuels consomment911/905/841pas sur16384 mais le certificat collectif refuse déjà à t=0. Corps physiques sans contact dans ces captures ; aucune marge réduite, aucun cas clos. [Diagnostic en trois catégories](../test/benchmarks/reports/ground-early-admission-20261021/README.md). Certifier la transition collective avant perte de séparation ; une demande armée au blocage puis transférée au repos ne suffit pas. Neuf grands refus ouverts.
Freinage initial explicite intégré dans Runner via le workspace partagé : tous
les contrôleurs sont capturés avant oracle, puis table/bindings/exécuteur sont
installés atomiquement sans changer l'élan ni les cibles. Le maintien repose sur
l'identité de freinage capturée et le repos complet, sans tronquer une attente
ordinaire ni déclarer une arrivée. Les six captures64 avant contact arrêtent les
64 corps et gardent leur occupation ; les trois captures272 refusent sans préfixe.
[Contrat](initial_braking_cohort.md), [cinq catégories et limites](../test/benchmarks/reports/initial-braking-host-20261022/README.md).
Transfert au repos implémenté sous capacité explicite : observation attendue
native, table et contrôles hérités revalidés, crédits cumulés débités dans le
préparateur partagé même après refus ou abandon. Quatre arrivées Recast passent
par suite, sous les deux modes ordinaires ; l'ancienne autorité reste en place
sur refus. Les six grands essais au repos restent refusés à un ordre : deux
épuisent 14 272 pas disponibles après les 2 112 déjà consommés ; les autres
atteignent le plafond d'ordre avec un travail partiel. Ancien maintien conservé,
aucune arrivée supplémentaire, aucun plafond relevé.
[Contrat de transfert](initial_braking_cohort.md#transfert-explicite-depuis-le-repos),
[cinq catégories et limites](../test/benchmarks/reports/rested-cohort-transfer-20261022/README.md).
Diagnostic sur les états réellement arrêtés : en ordre direct/inversé à 128,
la première cible est occupée par un autre membre ; en mélange à 128, le quatrième
candidat rencontre cette même cause. À 256, direct/inversé épuisent les 14 272 pas
restants après 23/27 candidats complets ; le mélange échoue spatialement après
trois candidats, sans cible occupée. Les six refus à un ordre sont conservés.
Le noyau saute maintenant le sous-arbre d'un préfixe géométriquement refusé sous
contrat de réutilisation : 5 038 comparaisons exhaustives, même premier ordre
admissible, trois ports publics et aucun remboursement ni nouveau réglage.
Le tableau des refus conservés disparaît ; ordres/candidats/certificats restent
distincts. [Cinq catégories et limites](../test/benchmarks/reports/rested-routability-20261022/README.md).
Le diagnostic est affiné aux véritables frontières de récupération : après
freinage réel, les trois ordres ont respectivement 15/41/39 membres encore à
préparer. Les trois admissions refusent leurs tubes initiaux avant tout ordre,
candidat ou pas de prévision. Les couples signalés sont séparés d'environ
0,6001 m pour 0,60 m de rayons corporels cumulés et 0,70 m de tubes demandés.
Le certificat natif conserve maintenant ce premier couple dans
`initialConflict`, partagé C++/C/Java et rapport Studio en ABI 1.138 : aucune
nouvelle recherche de collision dans les consommateurs. Les indices désignent
les entrées capturées membres/fixes, pas des candidats retenus sur refus.
[Cinq catégories et limites](../test/benchmarks/reports/cohort-spatial-dependencies-20261022/README.md).
L'essai explicite de sphères d'avoidance avec marge préserve l'admission
initiale mais régresse : terminaux 61/23/25 → 13/9/9 et événements d'arrivée
26/15/21 → 9/8/8 aux mêmes 3 600 pas. Variante exclue, aucun réglage livré.
Le raffinement Ground retenu partage maintenant le noyau de propositions du
provider : portions empruntées du corridor dirigé choisi, sans autre recherche,
backend ou plafond d'expansion. Le refus de filtre est identifié sans comparer
son message ni répéter son callback. 96 variantes, 12 cas de portions de
corridor, refus/contrôles/mémoire, 25 contrats Windows et 36 Linux avec
Java/FFM/publication passent ; les neuf historiques conservent leurs faits.
Sur la référence livrée du lot de raffinement, les trois catalogues réels atteignent 79/86/84 routes préparées,
puis refusent leur plafond commun de 65 536 points sans publication. Ces routes
incluent des alternatives, pas autant de membres complètement préparés.
Migration des propriétaires identifiés achevée : modèles, partitions Ground,
fitting, phases Runner et codec de formations sont séparés et qualifiés ;
les cinq portes de composition et les constats alors signalés sont réconciliés
dans la revue finale. ARCH-001/PLAN-001 gardent leurs obligations globales et
fonctionnelles ; l’objectif général est repris le 23 octobre, avec les dettes de typage identifiées en premier.
Suivre le [mandat des cinq contrats](../CODE_REVIEW.md#composition-par-cinq-contrats).
Les propriétaires de préparation des catalogues/replan et l'adaptateur Engine
restent partagés. Le trafic réservé possède maintenant son contexte synchrone
de source/bindings/requêtes : tentative seulement après capture complète,
remplacement seulement après admission ; refus/cooldown/quotas inchangés.
Entrée cognitive28→5, étapes≤6 ; huit assertions passent avant/après dans les
quatre parcours2/64 agents,132 arrivées et mêmes sorties `steps=196`.
78 contrats/FFM/publication par OS, revue12 étapes et50 rapports Studio par OS
concordants hors CPU. Memcheck intégral :11930305 allocations libérées, zéro
erreur/fuite ; l'essai300s reste inconclusif, la même suite isolée termine sous
limite d'analyse900s, sans changer navigation ou tests. ABI1.138 conservée.
Les cinq portes du protocole et les extractions de propriétaires identifiées
sont maintenant qualifiées dans leurs périmètres ; les autres dettes globales
restent suivies séparément sous ARCH-001/PLAN-001.
[Cinq catégories et limites](../test/benchmarks/reports/reserved-traffic-owner-20261022/README.md).

Le remplacement Studio possède `CohortAttemptContext` dans le propriétaire de
publication existant : grant figé avant callback, autorité retenue, identité du
contrôle et trois portées de travail explicites. Les refus ne remboursent aucun
crédit ; une exception inconnue épuise le grant restant. Read-set et certificats
restent natifs, C/Java transportent leurs reçus ; commandes publiques indépendantes
distinctes, aucun plafond global caché. Entrée cognitive27→17, héritage5 et compte3.
Huit variantes adversariales passent avant/après,23 contrats/FFM/publication par OS
et revue stricte passent. Capacités composées et parcours complets sont maintenant qualifiés dans le lot
de composition ; la revue transversale reste ouverte.
[Contexte, preuves et limites](../test/benchmarks/reports/cohort-attempt-context-20261022/README.md).

Les portes du protocole de composition sont qualifiées sur les contrats
existants :48 variations de capacités par port/OS depuis les opérations natives,
24 parcours Ground individuels/denses,84 arrivées et24 refus sans publication
par OS, huit perturbations typées et autorité conservée.51 contrats historiques
Windows/31Linux, puis13 finaux/FFM/publication et deux contrats de capsules par OS ;
12 étapes Clang courantes propres. La réconciliation des propriétaires alors signalés est désormais achevée
dans le lot de revue finale ci-dessous ; les obligations plus larges
ARCH-001/PLAN-001 restent ouvertes.
[Composition, preuves et limites](../test/benchmarks/reports/composition-closure-20261022/README.md).

Les modèles véhicule et six degrés de liberté ont maintenant leurs fichiers
`motion/models/built_in/` derrière `INavigationMotionModel`, avec kernel partagé
et validation de données commune. Les209 lignes remplacées sont retirées ;
19 contrats/FFM/publication et exports par OS passent,486 configurations et7776
pas sont bit à bit identiques avant/après par OS. Six étapes Clang et Memcheck
97 allocations libérées passent ; somme d'instructions des deux pas conservée
sur le probe Linux, aucun gain CPU global revendiqué. L'inspection réconcilie
les descriptions périmées de Volume/géométrie/comportements Studio.
Le contrat partagé de partition Ground et ses trois producteurs sont qualifiés :
192 requêtes et24 refus identiques avant/après par OS,12 étapes Clang et
Memcheck104413 allocations libérées.26 contrats Linux/FFM/publication passent ;
Windows25/26 puis ports/FFM et gardes passent. Le contrat long `undulating-links`
reste non validé à600s, également dépassées par le builder original.
Le fitting possède maintenant une tentative synchrone privée et ses phases
de validation/certification/réparation partagées.1800 reçus par OS et les
callbacks/ressources sont identiques avant/après ; trois tests permanents
de durée de vie passent sur les deux versions.50 contrats/FFM/publication
par OS,12 étapes Clang et Memcheck62633+5326 allocations libérées passent.
Entrée cognitive120→2, raffinage12, bordure34→16 ; aucun seuil relevé.
Le profil conserve un surcoût mesuré de+0,0443% dans le build inclusif,
pas un gain CPU. ABI1.138 et header public conservés.
Le codec de formations compose maintenant ses étapes privées avant une seule
publication :524 reçus identiques et9 contrats avant/après par OS,137 artefacts
de parcours concordants par OS ; garde25 et Memcheck243602 libérations passent.
[Codec, cinq catégories et limites](../test/benchmarks/reports/formation-codec-stages-20261023/README.md).
Le Runner compose maintenant les phases de frame dans son propriétaire :
faits privés pending/ready/refused, ports existants et publication conservés.
43 contrats Windows dont commandes GUI de cohorte,42 Linux et desktop
Windows passent ;2863 tokens de corps/contrat conservés et garde25 passant.
[Phases Runner, preuves et limites](../test/benchmarks/reports/studio-frame-pipeline-20261023/README.md).
Les extractions de propriétaires identifiées et leur réconciliation finale
sont achevées dans ces périmètres. ARCH-001/PLAN-001 restent ouverts pour
leurs dettes globales et fonctionnelles ; aucune perfection universelle
ou progression des neuf grands Ground annoncée. [Revue finale](../test/benchmarks/reports/architecture-migration-20261023/README.md).
L’objectif général remaining est repris le 23 octobre à la demande utilisateur : les deux dettes de typage identifiées sont qualifiées ; PLAN-001 reprend dans l’ordre convenu. Les lots architecturaux déjà qualifiés restent acquis. L’état automatique renvoyé par `get_goal` est de nouveau `active` après la continuation utilisateur ; cet objectif reste ouvert.

Catalogue de clés Studio qualifié : 14 formats, 511 noms et 908 usages C++ ; 19 macros / 152 membres surveillés, rapport Python issu de la même déclaration. 18 contrats Windows / 17 Linux, 524 cas avant/après et 131 rapports historiques par OS conservent les sorties hors CPU ; Clang et Memcheck ciblés passent. Audit lexical daté de 3 120 fichiers, sans qualification globale des chaînes. La clé persistée des couches est maintenant indépendante du libellé UI, avec lecture des dix anciens schémas conservée. [Contrat et preuves](../test/benchmarks/reports/studio-layer-identity-20261023/README.md). Les causes de `RunFailure` sont typées : 42 identités connues et codes externes inconnus conservés ; continuation par prédicat typé, tailles inchangées. 52 contrats Windows/51 Linux, 392 reçus avant/après par OS, 131 rapports par OS et Memcheck ciblé passent. [Contrat et preuves](../test/benchmarks/reports/studio-failure-codes-20261023/README.md). Les politiques historiques omises restent à nommer/qualifier sans changer leurs défauts. [Catalogue, audit et limites](../test/benchmarks/reports/string-contract-audit-20261023/README.md).
[Fitting, cinq catégories et limites](../test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md). [Contrat Ground et limites](../test/benchmarks/reports/ground-partition-owner-20261022/README.md).
[Propriétaires des modèles et limites](../test/benchmarks/reports/motion-model-owners-20261022/README.md).



Le diagnostic précédent des huit alertes GCC13 est clos dans son périmètre,
avec crédits/résultats conservés et sans suppression : [preuve](../test/benchmarks/reports/cbs-route-range-20261022/README.md).
Le témoin C++ ajoute dix configurations, treize contrats Windows/FFM/publication
et un rejeu identique contre le SDK figé1.138. La variation privée à1s passe avec
deux mobiles ; aucun grant global de travail ni hôte physique externe qualifié.
[Cinq catégories et limites](../test/benchmarks/reports/ground-composition-journey-20261022/README.md).
Les [propriétaires et lacunes](extensibility_audit.md#qualification-des-compositions)
sont cartographiés ; conserver contexte de tentative, refus et acquittement hôte.
Différer les nouveaux algorithmes pendant cette qualification, sans épisode
transversal spéculatif. [Cadrage et limites](../test/benchmarks/reports/transactional-composition-20261022/README.md).
La préparation des bases complètes puis des alternatives utilise le noyau partagé
et les propriétaires actuels, ABI1.139. Douze parcours Ground/Volume deviennent
36arrivées par OS avec le même grant ; refus de quota/annulation/source restent
terminaux et publication/autorité demeurent séparées. Les35replays historiques
par OS conservent192arrivées bornées ; trois catalogues à64atteignent maintenant
CBS mais restent refusés. Les pics admis changent et sont explicitement revus ;
aucun gain CPU/RSS ni grand refus Ground résolu n'est annoncé.
[Cinq catégories, commandes et limites](../test/benchmarks/reports/catalog-base-cohort-20261023/README.md).
Prochaine action : distinguer couverture spatiale du catalogue fini, coordination
refusée et routabilité des états réellement arrêtés avec ces reçus natifs. Aucun
remboursement, relance implicite ou hausse de plafond pour obtenir un passage.
[Cinq catégories, comparatifs et limites](../test/benchmarks/reports/retained-waypoint-refinement-20261022/README.md).
Les neuf grands Ground restent ouverts, sans nouvelle case cochée ; préserver
corps garés, marges, permissions, quotas et événements historiques.
Réutiliser les réservations/captures/transactions ; séparer certificat de courbe,
prévision et admission collective, sans imposer le contrat des formations mobiles
aux routes indépendantes. Ne déplacer aucun agent garé, ne relancer implicitement
aucune tentative ; contractualiser la récupération physique après révocation.
Les neuf grands refus Ground restent ouverts, puis incrémental/fields, formations
et GPU. Aucune nouvelle case close ni qualification mémoire/GUI globale.

La récupération régressive reste retirée :
[contre-exemple](../test/benchmarks/reports/ground-owned-recovery-20261019/README.md).
Les quatre anciennes capsules lentes sont corrigées dans le
[périmètre coopératif](../test/benchmarks/reports/ground-cooperative-transaction-20261019/README.md).
Les [preuves de faisabilité](../test/benchmarks/reports/ground-route-feasibility-20261019/README.md)
et le [gain d'intervalles](../test/benchmarks/reports/interval-neighbor-20261019/README.md)
conservent leurs limites. Parité dédiée des orchestrations C/Java, corps
mixtes/inclinés, modèles/actions et mémoire transversale restent partiels ;
puis incrémental/fields, formations et GPU. PLAN-001/ARCH-001 restent ouverts.
Freinage sans cible visible corrigé dans le noyau commun, livré par `7ab416df` : 72 variantes avec préfixe consommé et 18 anciens cas de bordure ; 61 contrats Windows et 61 Linux, Java FFM/publication locale, GCC/Clang et sanitaires partiels passent. Douze grands replays conservent tous leurs faits natifs ; deux benchmarks modifiés remesurés passent, 19 identiques conservent leurs preuves datées. [Cinq catégories, recettes et limites](../test/benchmarks/reports/ground-occupation-recovery-20261018/README.md). La relance privée reste exclue après deux régressions de cohorte ; utiliser la composition de démarrage explicitement choisie et étendre les grands flux sans relance locale, en conservant crédits cumulatifs, repos exact et réussites individuelles. Guidance stationnaire composée sous permission distincte désactivée par défaut ; ABI1.131/561 exports. [Contrat Studio](studio_stationary_guidance.md), [passages finis livrés](../test/benchmarks/reports/stationary-narrow-passages-20261018/README.md). Les recettes finales composent motion-tracking/support-consumers/studio-stationary-guidance ; Linux headless omet seulement la cible desktop absente, les 61 tests restent identiques. Desktop Windows compilé ; aucune session GUI interactive qualifiée.

Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](../test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale.
La projection continue commune corrige les deux arrivées Recast à 1 800 pas
et l'escalier transformé : quatre replays originaux et neuf variantes passent.
Le rejeu historique sur b89937cf passe le build complet et **400/400 CTest Linux
x86_64** : 379 fonctionnels, 21 benchmarks dans la même campagne ; les 396 anciens
tests sont conservés avec leurs timeouts. Outillage : 142 exécutés / trois
ignorés ; Java FFM/Javadoc/publication locale passent. Les deux catalogues
archivés à 12 arrivent ; les deux cas à 24 restent au million de contrôles,
333/183 états. Une substitution isolée de l'objet CBS antérieur aux deux
captures reproduit exactement leurs métriques ; les écarts avec Windows ARM64
restent à expliquer, sans qualification globale d'architecture ou d'horloge.
[Rejeu complet daté b89937cf et limites](../test/benchmarks/reports/historical-replay-20261003/README.md).
GCC 13 compile seulement l'objet contrôleur modifié, sans qualification globale GCC.
[Projection, contre-exemples et rejeux](../test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
Le comparatif antérieur s'arrête sur sa référence à 369/373 ; son résultat
20/21 (streaming 363,485 ms > 320) reste conservé. Le contrôle numérique
sensible au formatage est corrigé ; les mesures comparées manquantes et
les autres plateformes/configurations restent ouvertes.
[Contrôle numérique et refus conservés](../test/benchmarks/reports/numeric-default-format-20261002/README.md).
La suite Java FFM passe après
[correction du consommateur de formation](../test/benchmarks/reports/java-formation-endpoint-20261002/README.md).
[Rapport, reproductions et limites](../test/benchmarks/reports/rgn-identity-20261002/README.md).
Le lot Studio du 3 octobre conserve le conflit natif catalogue pour l'admission
des autres affectations configurées : régression rouge avant, quatre cas occupés
verts après. Douze nouvelles scènes coordonnées / 36 arrivées et le catalogue
24/24 passent. Les huit graphes fins Volume dépassant leur quota vérifient un
refus explicite ; les quatre arrivées Volume choisissent le mode ordinaire.
Validations ciblées : 5/5, consommateurs historiques 5/5, Studio élargi 10/10,
coordination 35/35 avec Java/publication, benchmarks séparés 21/21. Ce lot ne
réannonce pas les 375 tests précédents comme une campagne globale actuelle.
[Cartes, avant/après et limites](../test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Les quatre chantiers PLAN-001 restent **partiels**.
CBS physique : choix de conflit sous contrat statique, borne commune,
complexité moteur 39 → 22 ; contrats CBS ciblés 10/10, élargis/Recast 17/17,
parité 35/35 et Java/publication validés. Phase temporelle isolée depuis (3/13),
préparation 125 → 11 : admission de sortie (5/5), matérialisation (3/1/4),
extrémités fixes (12), occupation/diagnostic sous contrat statique (8/3) et
capacité retenue (6), capture des indices sous contrat de valeur PMR (6) et
services de paires sous contrats premier contact/témoin, diagnostic (1),
enrichissement positif (2), départs (10), travail (4), arrivée (2), capacité
des nœuds (5), sous contrats consommés ; composition mémoire RAII stable (3),
pic PMR dans le framework. A11 intégré dans ce périmètre, ownership/verrou/budgets
conservés ; charges attribuées sur dix scènes, quatre originaux et six variantes
exactement reproduits sans instrumentation. Les huit cas à 24 restent refusés ;
aucun verdict de vitesse. [Mesures](../test/benchmarks/reports/cbs-work-profile-20261003/README.md).
Le comparatif des huit catalogues conserve 41 métriques
exactes et respecte les gardes existants. Le timeout Studio à deux workers
(5/6, Volume 240,02 s) reste conservé. L'isolation CTest du seul test Volume
qualifie ensuite ce scope à deux workers : 6/6, Volume 176 s, délais inchangés.
[Isolation et rejeu](../test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
[Phase actuelle et cinq catégories](../test/benchmarks/reports/cbs-memory-composition-20261003/README.md) :
framework isolé 1/1, CBS 10/17, coordination 35 et Java, quatre catalogues
historiques exactement conservés. Studio 6/6 appartient au lot précédent. Les deux refus à 24 restent au million de contrôles ; le 400/400
global sur b89937cf précède cette extraction, aucune qualification globale actuelle.
Départs : 36 864 domaines finis, capacités de repos partagées avec la priorité,
charges/exclusions/annulation conservées ; binaires identiques après partage
final du prédicat. Le diagnostic optional prioritaire est ensuite corrigé sous
LINT-002 : lint strict propre sur deux unités, 10/35 et Java, catalogues et
comparatif contrôlé rejoués. Les binaires diffèrent ; aucun scan global actuel.
[Correction distincte et preuve](../test/benchmarks/reports/prepared-optional-return-20261003/README.md).
[Contrats et limites](../test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
[Phase temporelle](../test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Admission de sortie et périmètre actuel](../test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Matérialisation et qualification actuelle](../test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Extrémités fixes et qualification actuelle](../test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Occupation, diagnostics et qualification actuelle](../test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Capacité retenue et qualification actuelle](../test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Indices et cinq catégories qualifiées](../test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Sources et critères CBS](cbs_scalability.md).
Le garde partagé de ressources utilise des décimales exactes : hausse d'une
unité au-delà de 2^53 refusée, 142 tests d'outillage exécutés (trois ignorés),
52 logs CBS rejoués. Les métriques fonctionnelles restent des textes exacts ;
les mesures de timing ne sont pas relancées pour ce lot d'outillage.
[Garde et régression](../test/benchmarks/reports/resource-integer-guard-20261003/README.md).

Studio Windows : `modules/rgn-studio/run.ps1` compile et lance à nouveau le desktop
GCC13 x86_64 strict ; capture inspectée, neuf unités natives strictes et
coordination35/Java/publication, incrémental22, CBS/Recast18 passent.
L’import d’un acteur refusé conserve maintenant le document et son rapport
courant : rouge avant/vert après, Windows6, Linux7 et launcher3/3, deux captures
inspectées. Continuations et refus globaux conservés, pas de session longue
ou de qualification multiplateforme/globale. [Import et limites](../test/benchmarks/reports/studio-actor-import-20261005/README.md).
[Build et limites](../test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](../test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](../test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

## Lecture et source de vérité

1. [AGENTS.md](../AGENTS.md), [CODE_REVIEW.md](../CODE_REVIEW.md) et
   [convention.md](../convention.md) : règles permanentes et commits.
2. [tickets.md](../tickets.md) : les 11 tickets actifs ;
   [remaining.md](../remaining.md) : actions ; [debt.md](../debt.md) : diagnostics.
3. [Carte des frameworks](frameworks.md) et [architecture native](native_architecture.md) :
   contrats, propriétaires, implémentations et dépendances.
4. [Parcours de contribution C++/Java](sdk_development.md),
   avec [pipeline globale multi-agent](sdk_development.md#pipeline-globale-de-navigation-multi-agent),
   responsabilités et points d'entrée actuels. Les cinq contrats sont un
   [mandat obligatoire de composition](../CODE_REVIEW.md#composition-par-cinq-contrats)
   prioritaire avant tout nouveau lot fonctionnel : propriétaires existants,
   migration verticale bornée, aucune architecture parallèle. Orchestration haute
   et CBS comme stratégie, sans qualification globale de la récupération Ground.
   [boucle de validation](../tools/test/DEVELOPMENT.md),
   [régressions contrôlées](../tools/test/NATIVE_REGRESSION.md) et
   [Studio](../modules/rgn-studio/README.md).
   Garde CMake : 9 894 classifications inchangées par OS, canonicalisations
   26 697→12 993 sans nouveau cache ; [cinq catégories et limites](../test/benchmarks/reports/sdk-include-resolution-20261021/README.md).
   Inventaire partagé pendant la configuration : 114 sous-racines/1 291 fichiers
   identiques par OS, 237→15 expressions récursives surveillées, régénération et
   refus conservés ; [mesures et limites](../test/benchmarks/reports/source-inventory-20261022/README.md).
   Construction nommée C++/Java : 17 contrats/FFM/publication par OS, six objets
   et deux SDK natifs identiques ; [quatre catégories](../test/benchmarks/reports/cohort-named-inputs-20261021/README.md).
   Coûts Git/WSL et composition de récupération encore ouverts ; aucune qualification globale.

Documentation publique :douze contrats manquants corrigés, garde182 headers/15
stratégies passant Windows/Linux ;36 flux C++20/macros identiques Clang/GCC
Linux-Windows et feedback docs. Les21 diagnostics/16 unités statiques historiques
restent à requalifier ; ce garde documentaire n'est pas ce scan.
[Trois catégories](../test/benchmarks/reports/public-header-contracts-20261007/README.md).

Un résultat daté qualifie son commit, sa configuration et ses scénarios, pas
tout le dépôt actuel. Une case ouverte peut être une validation manquante.
Les rapports négatifs sont conservés ; `budgetExceeded`, `noPath` et
`physics=not_simulated` ont des significations distinctes.

## État à reprendre

| Chantier | Acquis | Restant déterminant |
| --- | --- | --- |
| Congestion/réservations | Coûts, observations, horaires, actions Engine/C/Java/Studio ; transition native initiale de 64 acteurs au repos en 33 pas sur six captures, source inchangée | Mécanisme de publication partagé qualifié ; freinage initial hôte, reprise et progression des neuf grands refus Ground ; [périmètre](../test/benchmarks/reports/braking-cohort-pipeline-20261021/README.md) |
| Incrémental/champs | LPA*, D* Lite, graphes fins, champs retenus et copies indépendantes | Foules, latence froide, grands volumes et mémoire hors buffers |
| Formations/CBS | Formations mobiles, affectations alternatives, routes physiques et catalogues | Deux catalogues Volume 24 au quota ; fluidité et capacités mixtes |
| GPU | Vulkan Bellman–Ford matériel, parité CPU et refus explicites | Gain total non démontré ; build/réparation CPU, autres plateformes non qualifiées |

Campagne PLAN-001 antérieure à la migration : **62 scènes Studio / 236 arrivées** ; les cas mur Volume
et les deux catalogues à 12 auparavant refusés passent. Les matrices locales
Ground restent **18/27** et isolent l'avoidance sans trafic/réservations.
Les formations 20/28 passent **8/8**, mais le retour Volume 28 dure **104,65 s
simulées**, avec des arrêts. Ces ensembles mesurent des propriétés différentes.
[Dernières preuves](../test/benchmarks/reports/cbs-occupancy-20261002/README.md).

Priorité actuelle du22octobre : restructuration architecturale de production,
seul, sans nouvelles fonctionnalités/modes/API ni optimisations algorithmiques
pendant ce chantier. Contrats substituables et événements typés par fonctionnalité
obligatoires. Après qualification des propriétaires identifiés et reprise du
23octobre, la couverture des bases du catalogue ABI1.139 est corrigée dans les
propriétaires actuels ; aucun ancien orchestrateur n'est restauré. Cette
correction et son reçu public restent distincts des extractions sans changement
comportemental. [Contrat et preuves](../test/benchmarks/reports/catalog-base-cohort-20261023/README.md). Le grand objectif
`remaining` est repris le 23 octobre à la demande utilisateur ; les dettes de typage identifiées sont qualifiées, les autres limites restent ouvertes. État au 10 octobre : État courant CBS et prochaines limites : voir le point de reprise en tête et les [cinq catégories retenues](../test/benchmarks/reports/cbs-contact-following-20261010/README.md).
[Cinq catégories et limites](../test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
La référence b89937cf et ses 333/183 états en introduction sont historiques,
pas les compteurs actuels. La qualification courante couvre les scopes retenus,
sans nouveau rejeu global ni qualification des horloges Windows ARM64.

Conserver les services partagés, le contrat de préparation des nœuds et les
clés immuables après admission. Régression permanente au quota d’un nœud :
verte sur la production courante, rouge sur la précédente. Ne pas reprendre
l’évaluation différée rejetée : 24 nouveaux refus physiques aux quotas 2/3 et
mémoire supérieure, aucun candidat intégré.
[Refus conservés](../test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md).
Les autres essais rejetés et leurs limites restent dans
[les critères CBS](cbs_scalability.md). Streaming, Surface, physique, lint,
mémoire, foule et GPU restent dans le suivi actif ; aucun ticket clos par ce lot.

## Démarrer et construire

Cycle de vie du contrôleur séparé sous son contrat existant : sept méthodes déplacées, 15 corps conservés ; garde CMake de 600 lignes rétabli sans exception. Validation/commandes restent dans le noyau ; aucun détour géométrique livré par cette extraction. [Cycle de vie et garde CMake](../test/benchmarks/reports/controller-lifecycle-build-20261018/README.md).

Prérequis : Git, Python compatible avec les scripts (Python 3.10+), CMake 3.26+,
compilateur C++20 et générateur compatible. Java : **JDK 25**, `JAVA_HOME` et
wrapper Gradle du dépôt. Les outils et builds sous `build/` sont locaux et
ignorés : un clone neuf ne les contient pas. Les builds natifs ne téléchargent
pas leurs dépendances ; consulter les prérequis graphiques de Studio. Un premier
lancement Gradle peut demander l'accès réseau pour sa distribution/dépendances.

Le checkout repris le 2 octobre ne contient pas l’ancien arbre Windows ni son
kit LLVM-MinGW ARM64. Il ne faut pas supposer ces chemins disponibles. La
validation RGN utilise Ubuntu x86_64, Clang 22, Ninja et JDK 25, sur une copie
temporaire Linux pour éviter le coût des lectures sous `/mnt/c`. Les rapports
terminés sont copiés dans le dépôt. Créer un arbre distinct par compilateur ;
**ne pas reconfigurer un arbre existant avec un autre compilateur**.
Le dépôt canonique et `origin` sont `https://github.com/Melon-Trick/RGN.git`.
[Identités et compatibilité](product_identity.md).

Pour un clone neuf, exemple headless avec les outils dans le PATH et un
compilateur déjà configuré dans le shell :

```sh
cmake --preset editor-headless -DCMAKE_BUILD_TYPE=Release -DRGN_NATIVE_BUILD_BENCHMARKS=ON
cmake --build build/Windows/editor-headless --config Release --target rgn.editor-report --parallel 4
python tools/test/development.py --scope cbs-bounds --build build/Windows/editor-headless --configuration Release --jobs 4
```

Remplacer `Windows` par `Linux` ou `Darwin` selon l'hôte. Le premier configure
choisit le compilateur/générateur de cet environnement ; conserver ce choix aux
builds suivants. Cet exemple prépare le CPU, pas Vulkan ni une certification
multiplateforme. Le backend optionnel exige des headers Vulkan au configure,
`RGN_NATIVE_ENABLE_VULKAN=ON` et un pilote matériel compatible ; voir
[configuration, sélection du pilote et limites](gpu_routing.md). Un GPU absent
ne doit jamais être remplacé silencieusement par CPU pour valider son profil.

Studio graphique, depuis la racine : `./modules/rgn-studio/run.sh` ou
`.\modules\rgn-studio\run.ps1`. Fermer le GUI Windows avant de remplacer son exécutable.
Le [lanceur headless](../modules/rgn-studio/headless.py) n'ouvre aucune fenêtre :

```sh
python modules/rgn-studio/headless.py --all
```

## Valider sans reconstruire tout le projet

Garde de frontières Studio : cache de préfixes limité à un audit, liens et
traversées `..` conservés. CTest Linux9,19s sous30s inchangées ;31 contrats
Linux,29 Windows et deux capacités de liens indisponibles. Profil et timeout
initial conservés dans [le rapport](../test/benchmarks/reports/studio-boundary-resolution-20261018/README.md). Ce passage ne qualifie pas
les autres tests Studio ni les fonctionnalités en cours.

La copie active restaurée le 4 octobre garde `/tmp/rgn-validation-20261003`,
build Clang 22 Release `build/Linux/clang-dev`, index privé promu à `21c186fd` (documents seulement) après contrôle des sources matricielles
qualifiées dans [ce rapport](../test/benchmarks/reports/cbs-byte-bounds-20261004/README.md) ; son backing
Linux persistant est `/home/riege/rgn-matrix-validation-20261004`.
Recréer les liens `/tmp` avec le producteur `persist_cbs_matrix_paths.py`
conservé dans [le rapport matriciel](../test/benchmarks/reports/cbs-matrix-profile-20261004/README.md).
Vérifier le HEAD/configuration et les hashes avant chaque campagne ; le scope
CBS11 restauré et les identités natives initiales sont conservés dans le rapport
matriciel ; les hashes du build courant et la reprise Java sont dans le nouveau lot.
Les liens du lot matriciel sont créés par `build_cbs_byte_bounds_trial.py`, archivé avec ses preuves.
Les liens du prototype de certificat ont le même backing Linux ; sources, producteurs et
refus sont conservés dans [son rapport](../test/benchmarks/reports/cbs-incumbent-probe-rejected-20261005/README.md). Ne pas intégrer son .a ni son runner.
Le profil de coût égal utilise les liens `rgn-cbs-equal-cost-profile-*-20261005`,
avec le même backing ; [producteurs/preuves](../test/benchmarks/reports/cbs-equal-cost-profile-20261005/README.md). Aucun changement de recherche livré.
Les primitives numériques utilisent `rgn-cbs-fractional-triangle-values-20261005`
et le même backing ; [sources/producteurs/preuves](../test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
Ces helpers sont archivés hors main, sans caller CBS : ne pas les présenter comme
une optimisation qualifiée des catalogues Studio.
Le cache historique local ignoré `build/rgn-validation-20261003.tar.gz`
conserve la source `c738208c` et son build avec timestamps ; hash/inventaire
dans `build/rgn-validation-20261003-cache.json`. Il permet une restauration
rapide mais doit être synchronisé avec les sources actuelles avant qualification.
Les rapports historiques et sorties Gradle sont exclus du cache : les preuves
versionnées restent dans le dépôt. Les binaires de référence sont aussi retenus
localement sous `build/rgn-cbs-reference-303b88e3` et
`build/rgn-cbs-preview-reference-a91a4d0c`. Ces caches facilitent la reprise ;
ils ne qualifient aucun scénario supplémentaire.

Sur l'arbre Windows existant, depuis la racine :

```sh
python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination-variants --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination-maps --build build/Windows/native-dev --jobs 2
python tools/test/development.py --scope cbs-scale --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination --build build/Windows/native-dev --jobs 4
```

`cbs-bounds` : onze contrats rapides, sans Java. `coordination` ajoute les contrats
Engine/ABI et Java FFM, Spotless/Javadoc via Gradle `nativeTest` ; inutile de
recompiler Java avec un second runner. Les sorties/cache de projet sont isolés
par défaut sous `<build-natif>/java-development/` ; `--java-build-dir` garde
l’override, le cache de dépendances de l’hôte reste conservé.
[Régression et limites](../test/benchmarks/reports/gradle-default-isolation-20261018/README.md). `--plan` affiche la sélection sans exécuter.
Compléter selon la modification par `formation-routing`, `formation-scale`,
`incremental-scale`, `compute-gpu`, les anciens benchmarks et les mesures
alternées du framework. Les [scopes documentés](../tools/test/DEVELOPMENT.md)
précisent leurs limites ; un profil vert ne remplace pas la campagne complète.

Ne pas lancer en parallèle les campagnes temporelles et les gros builds.
Sous WSL, écrire les sorties vivantes dans `/tmp`, puis copier les rapports
terminés. Les anomalies historiques WSL restent REG-002. Il n'y a pas besoin
de droits administrateur pour la boucle locale déjà configurée.

## Reproduire les échecs ouverts

Les scènes et rapports à 24 sont versionnés dans
[`evidence.zip`](../test/benchmarks/reports/cbs-occupancy-20261002/evidence.zip),
avec hashes dans le manifeste voisin. Extraire dans un **nouveau répertoire** :

```sh
python -m zipfile -e test/benchmarks/reports/cbs-occupancy-20261002/evidence.zip build/handoff-cbs-evidence
build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-cbs-evidence/large/catalog-24-volume-False/scene.json build/handoff-cbs-forward.json 1800
build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-cbs-evidence/large/catalog-24-volume-True/scene.json build/handoff-cbs-return.json 1800
```

Importer ces mêmes `scene.json` dans Studio pour la visualisation. Examiner
`navigation`, `reservations.catalog_result` et les audits ; le code de sortie
seul ne prouve pas l'arrivée de tous les agents. Résultat retenu : statut
`budgetExceeded`, 1 000 000 contrôles dans les deux sens. Une limite augmentée
peut servir à diagnostiquer, jamais à remplacer le verdict de référence.

Matrice de foule complète, attendue en échec tant que les neuf cas persistent :

```sh
python modules/rgn-studio/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-crowd --unique-run
```

[Catalogue, transformations et oracle](../modules/rgn-studio/tests/CROWD_MATRIX.md).
`editor-crowd-diverse` ne sélectionne que les cas déjà réussis : son passage
n'est pas un 27/27. Garder le rejeu initial, puis varier ordre, échelle,
transformations, corps, dynamique et topologie pour tout correctif générique.

## Où intervenir

La publication de cohorte utilise maintenant `PreparedCohortTrajectories` et `publication_workspace` pour contrôles, staging, table, capture, read-set et swaps. La préparation Ground/repos reste dans le composite stationnaire. Ne recopier aucun de ces mécanismes pour le freinage initial ; capturer ses contrôleurs avant callbacks et maintenir les occupations après l’arrêt. [Validation ciblée et limites](../test/benchmarks/reports/cohort-publication-workspace-20261022/README.md).

Admission initiale corrigée : read-set capturé distinct de la sortie certifiée, validation commune avec la complétion différée et suffixes exacts conservés ; 24 variantes, ports C/Java rouge-vert, 43 contrats Linux, FFM/publication Windows/Linux, Memcheck ciblé et 21 contrats de benchmark passent (20 binaires identiques, avoidance comparé sous seuils inchangés). Deux timeouts Windows initiaux conservés ; leurs rejeux isolés référence/candidat passent, avec 36 rapports de lissage identiques hors CPU ; aucune qualification globale. [Contrat et limites](../test/benchmarks/reports/prepared-initial-admission-20261021/README.md).
Capture d’intentions décomposée dans son propriétaire unique : orchestrateur cognitif 47→12, étapes 7/19/8, sans fichier de production, stockage ou algorithme Java ajouté. 26 contrats et FFM/publication par OS, 64 rapports historiques identiques hors CPU, 21 benchmarks Linux et Memcheck ciblés passent ; scope permanent de développement 8/8 par OS et neuf tests de composition par OS. [Cinq catégories et limites](../test/benchmarks/reports/intent-capture-pipeline-20261022/README.md).

| Responsabilité | Point d'entrée |
| --- | --- |
| Contrôleur partagé des régions d’arrivée | [contrat](../modules/rgn-engine/internal/rgn/motion/control/arrival/controller.h), [implémentation](../modules/rgn-engine/src/motion/control/arrival/controller.cpp) |
| Frontière de recherche CBS, quotas et ordre | [kernel.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/search/kernel.h) |
| Domaines de routes/délais, bornes et partitions | [relative.h](../modules/rgn-engine/internal/rgn/motion/control/cbs/domains/relative.h) |
| Pression d'occupation des alternatives | [contrat](../modules/rgn-engine/internal/rgn/engine/session/reservation_route_occupancy.h), [implémentation](../modules/rgn-engine/src/engine/session/navigation_reservation_occupancy.cpp) |
| Consommateurs Engine et Studio | [catalogue Engine](../modules/rgn-engine/src/engine/session/navigation_service_reservation_catalog.cpp), [catalogue Studio](../modules/rgn-studio/src/runner_reservation_catalog.cpp) |
| Régressions de composition | [coordination_variants.py](../modules/rgn-studio/tests/coordination_variants.py), [formation_routing.py](../modules/rgn-studio/tests/formation_routing.py) |
| Frameworks, ABI et Java | [carte](frameworks.md), [transport C](../modules/rgn-engine/src/ffi/readme.md), [SDK Java](../modules/rgn-java/README.md), [matrice de parité](extensibility_audit.md) |

## Garde-fous de reprise

- `git status --short`, `git diff`, `git log -5` avant toute modification.
  À la préparation de cette passation, plusieurs fichiers natifs apparaissent
  modifiés sans diff textuel ; ne pas les normaliser ni les indexer en masse.
- `modules/rgn-studio/examples/port-montagne-2.json` est une scène personnelle non
  suivie, laissée intacte. Elle ne part pas dans un clone ; transmettre séparément
  si nécessaire. Les scènes de reproduction requises sont dans les preuves suivies.
- `main` uniquement, petits commits `[PLAN-001] fix: ...` ou ticket propriétaire.
  Ne pas ajouter les worktrees de référence sous `build/` aux racines VCS de l'IDE.
  Contrôle : `python tools/lint/check_ide_vcs.py`.
- Ne pas modifier `test/integrations/foxglove`. Garder Java indépendant des hôtes.
- Java : qualifications de types par package uniquement dans les imports,
  noms simples dans signatures, méthodes et Javadoc. Le garde
  `tools/lint/check_java_imports.py` est inclus dans CTest et les scopes Java.
  [Preuve](../test/benchmarks/reports/java-import-style-20261002/README.md).
- Les règles de lint sont dans le [README](../README.md#build)
  et l'[audit de duplication](../tools/lint/DUPLICATION.md). CLion est optionnel ;
  l'index MCP n'est pas un oracle sémantique. Aucun « zéro warning/duplication »
  global n'est établi : LINT-002 et ARCH-001 restent ouverts.
- Après une modification : anciens contrats, reproduction rouge/verte, variations,
  lint du périmètre et mesures appropriées. Mettre à jour les entrées existantes
  du suivi, conserver les preuves négatives ; ne plus empiler des checkpoints.

Cette passation vérifie les documents, leurs liens et la sélection des commandes.
Elle ne constitue ni un nouveau test complet sur machine vierge, ni la fermeture
des bugs listés. Le [rapport de consolidation](../test/benchmarks/reports/handoff-20261002/README.md)
délimite exactement les contrôles exécutés.
