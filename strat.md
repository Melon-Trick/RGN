# Stratégie et décisions de développement

Décision prioritaire du3novembre2026 : [V1 à agent unique](docs/v1_single_agent.md).
Retirer les couches multi-agent et leurs consommateurs ; conserver les contrats
individuels précis, les budgets explicites et les propriétaires substituables
utiles à une future V2. Ne pas reprendre l'ancien ordre congestion/CBS/foules.
Le retrait est en cours ; aucun code collectif n'est conservé comme objectif V1.

Consolidation du **3 novembre 2026**. Ce document porte les décisions et objectifs,
pas un journal de livraison. [tickets.md](tickets.md) est l'état courant,
[remaining.md](remaining.md) les actions, [debt.md](debt.md) les diagnostics.
[Passation et commandes](docs/HANDOFF.md).
La [référence numérique du reçu ABI](test/benchmarks/reports/receipt-numeric-baseline-20261103/README.md)
classe uniquement les invariants de son initialiseur absent :165 déclarations,
sans nouveau réglage manuscrit ni exception de scanner ;16 tests exacts par OS.
Le [contrat de portée du guidage](test/benchmarks/reports/guidance-center-range-20261103/README.md)
réutilise la norme vectorielle élargie ; les carrés hors portée ne rendent pas
automatiquement un centre invalide. Trente variations qualifient le test corrigé.

Support natif : la [comparaison de RFUI](docs/frameworks.md#support-natif) confirme
la séparation entre mécanismes techniques, adaptation de transport et logique
métier. Réutiliser `framework`, `ffi/framework` et les fonctionnalités propriétaires ;
Java reste consommateur FFM. Cette décision documentaire ne qualifie aucune
migration supplémentaire et ne change pas les obligations ouvertes d'ARCH-001.

Les [contrats privés de préparation pilotée](test/benchmarks/reports/driven-preparation-package-20261103/README.md)
rejoignent le propriétaire `control/preparation` existant ; imports directs,
corps conservés et garde strict. La relocation se qualifie séparément du
candidat fonctionnel de progression Ground, qualifié séparément ci-dessous.

Construction : un seul graphe Gradle à trois produits Engine/Java/Studio, CMake
gardant le graphe natif et le SDK autonome. [Java est déplacé dans `modules/`](test/benchmarks/reports/java-module-layout-20261030/README.md); [Engine est également déplacé](test/benchmarks/reports/engine-module-layout-20261030/README.md) avec SDK CMake autonome et namespace binaire conservés ; [Studio est regroupé dans son propre module](test/benchmarks/reports/studio-module-layout-20261030/README.md), avec namespaces binaires, SDK et lanceurs conservés. Le [writer Maven de vérification](test/benchmarks/reports/java-publication-retention-20261030/README.md) a son propriétaire borné ;
le [garde de parité Studio](test/benchmarks/reports/gui-parity-module-owner-20261103/README.md)
importe le propriétaire déplacé (deux tests exacts Windows/WSL), et le
[garde headless](test/benchmarks/reports/headless-retention-20261030/README.md) possède aussi sa
rétention vérifiée. Le [certificat par pas](test/benchmarks/reports/driven-step-stamp-20261030/README.md)
vient du propriétaire de préparation ; aucun compteur de travail ne sélectionne
sa source. Raccorder ensuite l’origine d’actionnement au consommateur physique,
sans nouveau mode et avec les parités nécessaires. Le [coût des refus réservés](test/benchmarks/reports/reserved-driven-work-20261030/README.md)
est préservé séparément : un refus ne rembourse pas les évaluations du modèle
et ce compteur ne démontre aucune origine d'actionnement.
Le [reçu interne du noyau/service](test/benchmarks/reports/driven-origin-20261030/README.md)
fournit maintenant cette origine depuis son producteur ; aucun nouveau mode public.
Le [contrat C++ commun](test/benchmarks/reports/driven-public-contract-20261030/README.md) retire trois accès privés et garde
les signatures historiques ; les tests utilisent les surcharges publiques,
sans includes internes. Six seuls contrats par OS avant/après, sorties
identiques. Le [transport C séparé](test/benchmarks/reports/driven-receipt-abi-20261030/README.md) est qualifié en ABI1.141 :
cinq seuls CTests et dix tests de sélection par OS, catalogue Java et ancien
parcours piloté. Le [contrat Java public](test/benchmarks/reports/java-driven-receipt-20261030/README.md) est qualifié séparément :
résultat immuable de l'appel, faits optionnels natifs et chargeur1.141 avant
liaison. Le [raccord Studio](test/benchmarks/reports/studio-driven-receipt-20261031/README.md) conserve maintenant le reçu avec le
corps publié et ses captures/rapports ; aucune autorité n'en est déduite.
Poursuivre les capacités physiques, en conservant les refus et les plafonds ;
chaque unité cohérente reste un commit distinct. Le [consommateur Lab](test/benchmarks/reports/lab-public-origin-20261031/README.md)
est aussi migré vers le contrat public, avec retrait de son include interne et
rejeu du seul agent/body par OS ; aucune réalisation physique supplémentaire
n’est déduite de cette réparation de compilation. Le [rejeu de contacts](test/benchmarks/reports/lab-contact-replay-20261031/README.md)
valide ensuite la piste du worker isolé sur les deux OS, en cinq catégories :
1170 pas physiques identiques aux prévisions et90 rollouts complets par OS.
Le [contrat privé d’évaluation](test/benchmarks/reports/motion-driver-rollout-20261031/README.md) est maintenant
extrait dans l’ajusteur, avec adaptateur stateless et recherche conservés.
Deux contrats directs puis un seul modèle final par OS, cinq catégories
de substitution et contrôles de coût ciblés passent. Aucun nouveau port
public de contact livré ; le contexte Lab possède désormais
historique et horloge, avec admission globale de tentative encore ouverte. La [préparation physique commune](test/benchmarks/reports/lab-step-context-20261031/README.md)
retire le bloc d’admission couplé au World : contrat statique, source/temps
explicites et application unique conservée, quatre seuls CTests par OS et
sorties physiques identiques. Le [propriétaire de contexte](test/benchmarks/reports/lab-context-owner-20261031/README.md) sépare maintenant
backend privé et cycle de vie statique : même allocation, remplacement atomique
et pas unique, quatre contrats par OS. La [capture physique privée](test/benchmarks/reports/lab-branch-state-20261031/README.md) possède maintenant
source/solveur/temps fermés, worker explicitement fourni et recorder fixe. Replay
commun sans Jolt, refus/phases et opérations cumulatives ; réservation partagée
des seuls métadonnées/payload, sans prétendre borner worker/géométrie/RSS/CPU.
Le [raccord privé au driver](test/benchmarks/reports/lab-driver-branch-20261031/README.md) est qualifié : 90 variantes horizon/immédiat et 15 fits physiques par OS ; contrôles choisis appliqués une fois, recherche inchangée.
Le [pas transactionnel privé](test/benchmarks/reports/driven-step-composition-20261031/README.md) reçoit maintenant ce backend : suivi/support communs,
offset centre/ancre obligatoire et admission extérieure sous le checkpoint existant.
Six seuls CTests avant/après par OS, 48 tentatives physiques par OS et douze revues
strictes/cognitives passent ; les anciens résultats restent identiques.
Les permissions restent chez l’hôte de fixture ; la revalidation physique
est désormais possédée par contexte/branche.
Les [ressources des workers](test/benchmarks/reports/lab-worker-admission-20261031/README.md) sont maintenant admises par un contrat substituable :
octets déclarés/instances/threads, bail jusqu’à destruction et opération cumulée
avant construction. Backend vide sans copie de maillage ; cinq seuls CTests
Lab avant/après par OS, cinq catégories nouvelles et quatorze revues ciblées.
Pools Jolt, géométrie retenue, piles/RSS et plafonds manuels historiques restent
hors de cette borne. Le [read-set physique privé](test/benchmarks/reports/lab-source-readset-20261031/README.md) est maintenant possédé par contexte/branche :
backend/entrées fermés, identité épinglée sans World, version avant écritures
et refus sans renouvellement. Cinq catégories par OS, dont24 contre-exemples
au snapshot solveur seul ; cinq seuls CTests puis branche seule, douze revues
strictes/cognitives et témoin de confidentialité rouge/vert. La [tentative World privée](test/benchmarks/reports/lab-world-attempt-20261031/README.md) possède désormais la branche et son application unique :
réserve d’owner/capture avant backend, permission/source vérifiées, reçu World
original ou exception sans rejeu.48 tentatives natives migrées vers le vrai
World, cinq catégories par OS dont12 erreurs et12 exceptions après vrai Update ;
cinq seuls CTests puis replays directs,22 revues strictes/cognitives. Les
déplacements de World invalident les anciennes préparations ; témoin négatif
avec le seul ancien objet conservé comme preuve puis retiré. Le [raccord dynamique/support](test/benchmarks/reports/driven-support-selection-20261031/README.md)
est qualifié dans ses périmètres : le fitter vérifie d’abord les limites
natives, puis le filtre du propriétaire de mouvement ; réponse finale et
publication gardent leur contrôle indépendant. Quatre seuls contrats directs
par OS,60 variantes/cinq catégories, six refus de porte native et12 revues
passent. Sur trois meshes Recast, leurs snapshots édités et les deux sens :
60 requêtes par OS,48 candidats vérifiés et12 refus de route avant fit ; aucune
application physique ou arrivée Recast déduite.
La [continuation terminale bornée](test/benchmarks/reports/ground-terminal-horizon-20261031/README.md)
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
Le [diagnostic de progression possédé](test/benchmarks/reports/ground-progress-intent-20261031/README.md)
est qualifié : CLI/parcours/observation séparés, sondes activées explicitement,
préparations Native/grille depuis la même capture sans publication/application.
Un seul CTest par OS,15 variantes/cinq catégories et dix revues ciblées passent.
Les48 CSV/mesures historiques par OS restent identiques ; les48 CSV observés
aussi, avec le coût de sonde conservé dans le ledger. Sur huit plafonds : cinq
témoins admissibles meilleurs que Native, deux sans meilleur témoin de grille,
un endpoint atteint seulement à l’échéance. Sept moniteurs sont bien stalled ;
le support admet chaque arête mais refuse le connecteur depuis la pose actuelle.
Ces témoins isolés ne constituent ni des arrivées ni une preuve d’infaisabilité.
Le [raccord de Ground Corpus au support partagé](test/benchmarks/reports/ground-corpus-support-20261031/README.md)
répare l’include OBJ manquant, reproduit sur les deux OS. Le target consomme
l’interface publique existante, sans chemin recopié ni dépendance SDK nouvelle.
Trois seuls contrats externes épinglés :96 arrivées depuis leurs ancres sur Linux,
64 sur Windows ; les refus des entrées brutes restent conservés. Links Windows
atteint600 s et reste en échec sous REG-002 ; aucune qualification globale déduite.
Le [suivi du coin retenu](test/benchmarks/reports/corner-aperture-20261031/README.md)
conserve sa qualification datée : continuation extérieure3D,3 456 variantes,
sept contrats par OS ; les deux anciens plafonds de pas sont supprimés.
Les [modèles de faisabilité](test/benchmarks/reports/control-coupling-20261031/README.md),
le [repère visible](test/benchmarks/reports/intent-refusal-20261031/README.md),
le [domaine actif](test/benchmarks/reports/control-poll-20261031/README.md) et les
[plateaux couplés](test/benchmarks/reports/control-face-20261031/README.md) gardent
leurs preuves datées. La [préparation guidée par l’objectif](test/benchmarks/reports/control-objective-20261101/README.md)
réutilise maintenant l’interpolation par métrique après tous les anciens refus, même infinis.
La projection de coût ne certifie rien : seule l’évaluation réelle alimente la
sélection. Source/autorité, réglages, poids et crédits restent chez leurs owners.
48 nouveaux cas par OS, cinq catégories avec42 refus déjà présents, rouge/vert,
cinq seuls consommateurs par OS et quatre revues strictes/cognitives passent.
Les36 traces et anciens stdout sont exacts, sauf quatre coûts de refus :
deux4560→6110 et deux1550→3100, actual=reported et état préservés. Noyau570 lignes, tests594 ; aucun fichier de production
ajouté, raffinement commun partagé. Le [témoin physique isolé](test/benchmarks/reports/support-refusal-20261031/README.md)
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
La [sélection terminale avant le fit](test/benchmarks/reports/terminal-intent-selection-20261031/README.md)
est maintenant raccordée au port privé natif `prepareDrivenStep` : choix depuis
l’intention native, différé sans modèle/origine et suivi restauré ; ancien choix
après fit supprimé. Quatre seuls contrats par OS,15 variantes/cinq catégories,
60 observations terminales renforcées et huit revues strictes/cognitives passent.
Dans ce lot de sélection, les48 situations par OS gardent réussites/refus,
updates et octets déclarés ; les11 allers-retours ont exactement les mêmes
observations physiques par frame.
6 880/7 192 crédits économisés Windows/Linux, sans gain CPU annoncé. L’export
conserve l’observation réelle au choix de stratégie, sans faux candidat de fit.
Le [scope de feedback du port](test/benchmarks/reports/driven-intent-feedback-20261031/README.md)
`driven-intent-selection` sélectionne ses quatre seuls consommateurs, sans
Java/Python implicite ;15 tests du seul module de sélection par OS passent.
Les autres entrées de politique restent identiques ; aucun nouveau rejeu natif
ou passage global déduit de ce lot de tooling.
La [provenance du premier pas refusé](test/benchmarks/reports/continuation-witness-20261101/README.md)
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
Le [diagnostic des séquences terminales](test/benchmarks/reports/terminal-feasibility-20261101/README.md)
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
Le [contrat de séquence possédée](test/benchmarks/reports/terminal-sequence-contract-20261101/README.md)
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
ARCH-001/KIN-001 restent ouverts. L’[essai de rampe seule](test/benchmarks/reports/terminal-linear-trial-20261101/README.md)
ayant perdu quatre anciens succès par OS, la [préparation ordonnée](test/benchmarks/reports/terminal-family-preparation-20261101/README.md)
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
Natural9 et les autres refus restent conservés. Le [témoin du driver](test/benchmarks/reports/ground-refusal-contract-20261101/README.md)
possède maintenant source/accélération, contrôle, réponse et limites du premier
minimum natif strict :128 octets, aucun rollout/appel/crédit supplémentaire.
Les49 configurations de ce diagnostic conservaient CSV, résultats, mesures et anciens
stdout exacts ; leurs18/19 refus natifs ont motivé le raccord ci-dessous.
Douze variantes/cinq catégories par OS, seul CTest Lab et quatre revues ciblées
passent. Le petit score peut cacher un jerk1127,69 pour1024 ; aucune tolérance
relâchée. Le [port facultatif du driver](test/benchmarks/reports/motion-driver-proposal-20261101/README.md) est désormais raccordé :
une seule proposition depuis la source fermée après refus, évaluée sous les
portes originales et finalisée indépendamment. Aucun fit déjà accepté ne le
sollicite ; stateless reste sans capacité, sans changement public. Quatre seuls
contrats natifs par OS et huit revues ciblées passent ; anciennes sorties exactes.
Le [raccord physique possédé](test/benchmarks/reports/actuator-hold-witness-20261101/README.md) est qualifié séparément :
40/48 allers-retours et43 allers par OS, contre25/24 et30 au parent. Toutes
les anciennes réussites gardent exactement CSV/travail ; six refus de support,
un refus natif et un certificat terminal par OS restent conservés. Faits d’actionnement fermés,
inverse libre puis vrai replay sous les portes communes ; aucun réglage relevé.
Douze variantes/cinq catégories physiques,90 captures, cinq seuls contrats directs
par OS puis seul Lab final,44 revues sur22 fichiers. Cinq rejeux ciblés finaux et
60 requêtes Recast par OS gardent leurs sorties ; métadonnées+16 octets admis
sous les mêmes plafonds. Prototype de diagnostic retiré des sources. La
[source physique intermédiaire](test/benchmarks/reports/physical-source-scope-20261101/README.md) est désormais qualifiée :
une portée synchronisée réutilise le même worker et la partie libre du buffer
admis, sans clone, allocation propre ou restauration implicite.90 variantes/cinq
catégories après destruction du producteur ; vrai driver immédiat/horizon et
source initiale restent exacts. Par OS,1350 pas privés/2520 crédits ajoutés ;
35→63 crédits sous le plafond64, metadata1376/buffer16384 inchangés. Seul
CTest Lab, huit revues ciblées et48 parcours entièrement exacts par OS. Le
raccord physique de l’anticipation est qualifié ci-dessous. Le
[propriétaire commun du préfixe piloté](test/benchmarks/reports/driven-prefix-owner-20261101/README.md) remplace maintenant la boucle
inline publique : contrats statiques des deux préparateurs, limite configurée,
suivi restauré après prévision, commande finale depuis la source initiale. Le
travail cumulé doit rester représentable avant publication du suivi/origine ;
refus, report, parking et erreurs gardent leurs faits et leurs débits. Six variantes,
cinq catégories/deux producteurs, quatre seuls contrats directs par OS et huit
revues ciblées ; anciens stdout et60 requêtes Recast par OS exacts. Le
[raccord physique du préfixe](test/benchmarks/reports/physical-driven-preview-20261101/README.md) compose ce propriétaire avec
`withCurrentSource` : source intermédiaire pour la prévision, observation initiale
pour la commande finale, aucun worker/capacité supplémentaire. Le
[contrat discret piloté](test/benchmarks/reports/driven-discrete-preview-20261101/README.md) conserve l’intention transitoire `supportBrake`
et ses portes indépendantes. Le [déclenchement par la marge du provider](test/benchmarks/reports/ground-preview-admission-20261101/README.md)
corrige maintenant le chord tangent qui masquait un futur changement de direction :
contrat `preferredRoom` existant, rayon de réponse inchangé et lookahead configuré,
sans nouvelle géométrie/réglage. Suivi cinématique historique conservé. Douze
variantes/cinq catégories enrichies, quatre seuls CTests directs par OS, six
revues et60 requêtes Recast par OS passent ; anciens stdout exacts.
Le [profil terminal raccordé à la source](test/benchmarks/reports/ground-terminal-profile-20261101/README.md) qualifie
maintenant **48/48 allers-retours physiques privés par OS**, avec repos réel
aux deux arrivées. L’[audit du catalogue](test/benchmarks/reports/ground-mode-identities-20261101/README.md) précise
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
Le [freinage commun après refus prédit](test/benchmarks/reports/ground-prefix-braking-20261101/README.md)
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
Le [diagnostic du domaine d’actionnement](test/benchmarks/reports/ground-actuator-domain-20261101/README.md)
écarte l’élargissement du span comme solution à cette capture : le domaine
initial couvre les forces disponibles,mais le contact dépasse encore le jerk
même sans force servo ajoutée. Quatre exécutions ciblées conservent leurs refus
sur les deux OS,sans application ni changement des limites. Ce relevé fini ne
prouve pas l’infaisabilité globale. Les [propriétés terminales composées](test/benchmarks/reports/ground-continuation-properties-20261101/README.md)
séparent désormais repos physique et arrivée dans le même adaptateur privé :
contrôles de pas partagés,règles pures substituables,aucune autorité ajoutée.
Douze variantes/cinq catégories et douze replays World supplémentaires par OS,
trois seuls CTests par OS,huit revues strictes/cognitives passent ;96 anciens
CSV/métriques/prédictions restent exacts. Le [diagnostic d’arrêt avant refus](test/benchmarks/reports/ground-stop-window-20261101/README.md)
trouve encore des séquences physiques certifiées au pas389,puis aucune dans
les trois familles essayées au pas390. Les24 relevés sont exacts entre OS ;
391 lignes source sont conservées hors crédits réellement dépensés par les
sondes,sans application. La [préparation commune typée](test/benchmarks/reports/ground-sequence-purpose-20261101/README.md)
partage maintenant recherche/replay/rétention entre arrêt et arrivée ; un
candidat d’arrêt ne construit pas l’exécuteur d’arrivée. Six variantes/cinq
catégories et432 applications physiques d’arrêt hors but par OS ; trois seuls
CTests par OS,six revues finales passent. Les96 anciens CSV/métriques restent
exacts dans ce lot précédent. Le [suivi avec continuation d’arrêt](test/benchmarks/reports/ground-tracking-stop-20261101/README.md)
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
La [matrice corporelle permanente](test/benchmarks/reports/ground-body-qualification-20261101/README.md)
est intégrée avec son scope explicite : cinq seuls CTests/quinze cas et17 tests
Python exacts par OS,deux revues C++ passent. Configurations choisies avant
création des propriétaires ; même arbre réutilisé,aucun SDK recopié. Le
[garde de continuation acquittée](test/benchmarks/reports/ground-continuation-source-20261101/README.md) refuse maintenant
les changements de World entre deux captures :30 variantes/cinq catégories,
six arrivées et huit seuls CTests par OS. Les quinze anciens CSV corporels,
pas et crédits sont identiques ; identité opaque existante partagée,sans
seconde autorité ni renouvellement implicite. Le [refus de préparation
d’arrivée](test/benchmarks/reports/ground-arrival-refusal-20261101/README.md) conserve aussi sa cause typée :
30 sources périmées et six quotas indisponibles par OS ; trois seuls CTests
et six revues passent,anciens parcours/CSV directs conservés. Les
[cinq recompositions autorisées](test/benchmarks/reports/ground-recomposition-20261101/README.md) terminent
maintenant aller-retour après observation,refus terminal de l’ancien propriétaire et
nouvelle autorisation explicite. Trois seuls CTests par OS,quatre revues ;
compteur de travail conservé,échéances observées,anciens CSV directs exacts.
La [préparation réservée découplée](test/benchmarks/reports/driven-preparation-owner-20261101/README.md) possède
maintenant son producteur emprunté : adaptateur par modèle inchangé et port
alternatif vérifié,admission/rollback/réservation conservés. Deux seuls CTests
par OS avant/après,30 variantes/cinq catégories et huit revues finales ;
36 lignes de valeurs historiques identiques par OS. Le [contexte Engine
injecté](test/benchmarks/reports/engine-preparation-context-20261101/README.md) reçoit désormais une vue empruntée
producteur/réglages/observation ; la composition choisit le modèle après les
gardes existantes,les étapes d’exécution ne le consultent plus directement.
Cinq seuls CTests avant/après par OS,six revues,111 lignes de valeurs exactes ;
aucun état par agent ou crédit ajouté. Le [producteur physique capturé](test/benchmarks/reports/physical-preparation-port-20261101/README.md)
passe maintenant par cette même admission réservée privée : trente variantes,
cinq catégories et six applications réelles par OS, trois seuls CTests avant/après
et six revues ciblées ; anciennes sorties et deux CSV de parcours exacts par OS.
La capture garde son ledger et son acquittement World, sans modèle stateless fictif.
Le [parcours privé réservé](test/benchmarks/reports/reserved-physical-journey-20261101/README.md)
compose maintenant la même porte empruntée avant les applications de suivi et
les séquences certifiées : trois allers-retours individuels et deux invalidations
sur corps en mouvement par OS. Réservation entière fixée avant rejeu, mêmes
observations/crédits ; trois seuls CTests avant/après et douze revues ciblées.
Le tube contrôle les segments sphériques proposés, sans qualifier une enveloppe
physique continue entre observations. L’[entrée Service privée](test/benchmarks/reports/service-preparation-entry-20261101/README.md)
compose désormais le producteur emprunté avec les mêmes gardes et étapes natives ;
le modèle public y passe par son adaptateur, sans nouvelle méthode publique.
Trente substitutions/cinq catégories, six comparaisons publiques et six refus
sans producteur par OS ; cinq seuls CTests avant/après, neuf revues propres, `composedReplay`55 hérité inchangé sous LINT-002 et
111 anciennes lignes exactes. Includes directs Service réparés ; aucune allocation
ou rétention par agent ajoutée. La [capture Lab via Service](test/benchmarks/reports/lab-service-capture-20261101/README.md)
qualifie maintenant trente variantes/cinq catégories et six applications réelles
par OS : même terrain/configuration de fixture, même référence physique et mêmes
crédits, origine et stamp terrain. Publication logique et acquittement World
restent séparés ; mutation tardive = refus brut sans application. Trois seuls
CTests avant/après, huit revues propres et deux CSV historiques exacts par OS.
La [préparation terminale séparée](test/benchmarks/reports/terminal-prepared-step-20261101/README.md)
expose maintenant certificat/source/commande sous un objet non copiable lié à
l’exécuteur et à sa tentative, sans application World. `step()` compose les mêmes
phases ; abandon, double préparation et refus/exception restent terminaux.
Trente-six cas/cinq catégories, six séquences complètes/432 pas réels par OS,
trois seuls CTests avant/après et six revues propres ; sorties/CSV historiques
exacts. La [finalisation Motion partagée](test/benchmarks/reports/driven-response-owner-20261101/README.md)
possède maintenant le contrôle final de support, la commande physique et
l’enregistrement du suivi ; le corps ordinaire réutilise ce même noyau, sous
la transaction existante. Trente variantes/cinq catégories, six seuls CTests
avant/après par OS et six revues ciblées ; anciennes sorties exactes. Aucune
nouvelle intégration, admission hôte ou garantie physique ajoutée. Le
[raccord terminal au Service](test/benchmarks/reports/service-terminal-candidate-20261101/README.md)
compose maintenant la réponse certifiée, sa commande exactement représentable,
la finalisation Motion et l’admission réservée natives ; la même lease garde
l’application/acquittement World. Soixante-six cas/cinq catégories par OS,
six séquences complètes/432 pas et trente préfixes mobiles avant refus,462 pas
réels au total. Trois seuls CTests avant/après, huit revues et deux CSV anciens
exacts par OS. Réservation entière fixée avant exécution ; refus initiaux et
après mouvement conservent leur cause et l’élan observé. Le dernier repos reste
advanced, sans promesse de parking ni arrivée logique synthétique. La
[préparation sous le contrôleur Service réel](test/benchmarks/reports/service-owned-terminal-20261101/README.md)
construit désormais cette même lease dans un emplacement vide de l’appelant,
avant de la restituer pour application hôte ; aucune vue du contrôleur/policy
ne survit au callback. Le même parcours de fixture compare les deux placements :
66 cas/cinq catégories et462 pas par OS, commandes vérifiées et coûts/pas exacts ;
24 contrôles de slot/exception/quota, trois seuls CTests avant/après puis seul
contrat modifié final, dix revues propres. Emplacement occupé jamais écrasé,
owner étranger préservé, refus et crédits cumulatifs conservés ; aucune allocation
propre ou nouvelle autorité. La [séparation du suivi/arrêt préparé](test/benchmarks/reports/tracking-prepared-stop-20261102/README.md)
est maintenant qualifiée : préparation sans World, application sous owner/tentative
identiques, refus explicite sans effet ni remboursement. Contrats de préparation
et d’application indépendamment instanciés ;42 cas/cinq catégories et486 pas
réels par OS, dont six arrêts complets. Trois seuls CTests avant/après puis
branche seule finale, huit revues propres ; anciennes sorties et deux CSV exacts.
Même contrôle initial et rejeu du suffixe, aucun gain CPU annoncé. Le [préfixe de suivi puis arrêt via Service](test/benchmarks/reports/service-tracking-stop-20261102/README.md)
est maintenant raccordé au contrôleur effectif : vue capturée sans World, origine
du préparateur natif, même suffixe certifié et application/acquittement historiques.
Un tube entier réservé avant publication, sans remplacement par frame ;54 cas/cinq
catégories et462 pas réels par OS, six arrêts complets et24 refus après mouvement.
Trois seuls CTests avant/après puis branche finale seule, dix revues propres ;
anciennes sorties et deux CSV exacts dans ce lot daté. Le [choix d’arrêt dans le même callback](test/benchmarks/reports/service-selected-stop-20261102/README.md)
qualifie maintenant la composition : décision typée de la continuation, même
préparateur d’arrêt et lease, puis unique admission native avant application hôte.
Témoin rouge Linux avec ancien corps de sélection, puis30 nouveaux cas/cinq
catégories et462 pas réels par OS ; six arrêts complets et24 refus mobiles,
sans changer tube, défauts ni crédits. Seul CTest de branche par OS, référence
archivée vérifiée réutilisée, quatre revues finales propres ; anciennes sorties
exactes. L’[arrivée différée physique composée](test/benchmarks/reports/service-deferred-arrival-20261102/README.md)
réutilise maintenant la préparation extraite sans World, les mêmes familles et
le même reporter partagé ; ancien trajet délégué, sans copie d’algorithme.
Suivi/différé/arrivée ou refus de recherche/arrêt sont composés avant une seule
admission native.36 cas/cinq catégories et1764 pas physiques par OS : six
approches/arrivées complètes au but ordonné,24 refus après un premier pas d’arrivée,
six choix d’arrêt après refus de recherche. Douze gardes de faits réutilisés ;
trois seuls CTests avant/après puis branche finale seule,14 revues propres ;
anciennes sorties et deux CSV exacts. La fixture réserve sa région entière pour
un seul agent, sans renouveler le tube. La publication model/advanced reste distincte de l’acquittement.
Le [reçu privé d’arrivée observée](test/benchmarks/reports/service-observed-completion-20261102/README.md)
lie maintenant la publication au propriétaire/requête/génération et à son
intervalle réservé. L’hôte acquitte après la vraie application et l’observation ;
le Service revalide et réutilise sa fin de destination, sans nouveau mouvement,
parking ou renouvellement.30 parcours/cinq catégories et3245 pas réels par OS :
six fins logiques acceptées,24 refus, six contrôles mobiles supplémentaires.
Sept régressions directes puis seul Lab final ; huit anciennes sorties exactes,
22 revues propres sur onze unités. Champ générationnel admis :+8 octets par agent
mesurés dans le contexte Clang/Linux ; aucun défaut/budget relevé.
Le [read-set hôte de l’observation acquittée](test/benchmarks/reports/ground-observed-source-20261102/README.md)
est maintenant composé avant Native : identité/génération originale du World,
lecture sous crédit parent, refus sans rafraîchir le stamp ni rappeler Native.
Le contexte conserve World, ledger et grant fini entre les intentions explicites,
avec un seul worker libéré entre jambes.30 cas/cinq catégories par OS :60 trajets
entiers,24 refus de source puis nouveau retour autorisé,36 clôtures et5881 pas
physiques. Les12 204 anciennes lignes restent exactes ; dix revues propres,
WorldAttempt1424 octets avant/après dans le contexte Clang/Linux, aucun champ ajouté.
Permission de sommeil, transfert de World, vrai pas supplémentaire et quota sont
qualifiés dans cette matrice ; aucun parking ou renouvellement déduit.
L’[admission collective Studio](test/benchmarks/reports/cohort-publication-gate-20261102/README.md)
repasse par le propriétaire commun après lecture de l’autorité héritée : une
annulation émise pendant ce callback refuse avant tout swap. Les publications
stationnaire et freinée partagent cette porte ; aucun état retenu ajouté.
30 cas/cinq catégories par OS :36 arrivées denses,18 refus typés et6 exceptions
sans préfixe publié. Cinq seuls CTests directs par OS passent ;58 anciennes
lignes natives exactes, garde Python identique hors durée ; dix revues propres.
Cinématique exacte et oracle plat fourni, séparation balayée contrôlée ; aucun
contact Jolt dense qualifié.10531 frames Windows/10532 Linux, sans promesse
d’identité inter-OS ; traces candidat/final identiques dans chaque OS.
La [lecture physique préparée](test/benchmarks/reports/applied-motion-read-20261102/README.md)
est maintenant indépendante de Service : entrée physique empruntée, résultat
possédant identité/version et valeurs. Le composite existant lit puis acquitte ;
son ancien corps de conversion est retiré, noyau de rollout fermé inchangé.
30 paires/cinq catégories par OS :60 pas Jolt réels,18 observations/42 refus,
ledger cumulé et leases libérées ; un seul CTest Lab par OS et huit revues passent.
Ancienne sortie native exacte. Deux Worlds indépendants, aucun contact dense
partagé qualifié ; cette observation historique ne donne aucun droit différé.
La [publication terminale préparée](test/benchmarks/reports/service-destination-publication-20261102/README.md)
est partagée par fin ordinaire et acquittement modèle : diagnostic best-effort
avant mutation, clear/pub sans allocation ni réclamation, payloads retirés après
publication. Profil/réglages restent chez le contrôleur ; abandon sans effet et
publication unique.30 clôtures/cinq catégories par OS,18 refus d’allocation ;
30 cas/cinq catégories de rétention,24 clears/6 abandons et12 dernières
libérations observées après publication. Cinq seuls CTests directs par OS et huit
revues Clang passent ;12 462 anciennes lignes natives exactes hors fins de ligne.
L’ancien seul objet terminal reproduit l’échec avec le témoin final ; vraie
recompilation du correctif conservée. Aucun champ d’agent ni mode public ajouté.
L’[admission collective native](test/benchmarks/reports/service-collective-admission-20261102/README.md)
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
Le [raccord physique collectif privé](test/benchmarks/reports/physical-cohort-completion-20261102/README.md)
lit tous les Worlds avant le batch natif ; SessionView et les scopes possédés/
empruntés réutilisent le même noyau de parcours.30 cohortes/cinq catégories par
OS,180 jambes physiques/17 625 pas,108 clôtures/24 cohortes non publiées à l’aller ;
chaque retour est explicitement autorisé, sous grants/ledgers originaux.174 crédits
de lecture consommés, sans retry ni application ajoutée. Six seuls CTests par OS,
12 revues et12 364 anciennes lignes exactes ; aucune nouvelle API publique.
Trois Worlds indépendants, horloges/réservations propres : contacts couplés et
réservations communes ne sont pas qualifiés. Le [noyau de pas de scène](test/benchmarks/reports/physics-scene-step-kernel-20261102/README.md)
sépare maintenant invalidation, staging, unique Update et observation/résultat
derrière un contrat statique sans Jolt ; le Context conserve corps/solveur.
45 cas de protocole/cinq catégories par OS, dix seuls CTests et huit revues ;
13 704 anciennes lignes conservées hors deux métriques CPU de19 JSON. Quotes,
crédits et les180 jambes/17 625 vrais pas des cohortes restent identiques.
Le [propriétaire embarqué de scène](test/benchmarks/reports/jolt-scene-owner-20261102/README.md)
regroupe solveur/jobs/arène/filtres, lease/profil et identité/version/entrées,
sans heap ou PIMPL supplémentaire. Rôles/observation/listener restent au Context.
Dix seuls CTests par OS et dix revues ; layout conservé1408 octets Windows/1568
Linux, alignement16, quotes/180 jambes/17 625 pas inchangés.13 752 lignes de
référence avec probe exactes hors deux métriques CPU de19 JSON.
Les [bindings corporels privés](test/benchmarks/reports/jolt-body-binding-20261102/README.md)
possèdent désormais paramètres d’agent, rôles et faits de contact ; l’environnement
ne retient plus ces paramètres. Capture possédée compacte et mutations de test
en place conservées. Dix seuls CTests par OS, puis seule branche après correction
d’includes ; douze revues qualifiées. Layout/quotes1408 octets Windows/1568 Linux
et13 752 lignes historiques conservés hors les deux mesures CPU.
Le [témoin physique de scène partagée](test/benchmarks/reports/jolt-shared-scene-20261102/README.md)
qualifie cinq situations de contact entre trois agents dans le même solveur :
120 paires avec/sans collision et15 360 Updates par OS,24 variantes par situation.
Les contacts changent la réponse réelle ; callbacks/intervalle et cinq refus
`unsupportedSource` restent vérifiés. Cinq seuls CTests par OS, deux revues ;
code de production inchangé. Le Context public reste mono-agent : les corps
supplémentaires et leurs commandes appartiennent à la fixture, sans admission
Native collective ou certificat de trajectoire.
La [capture physique commune](test/benchmarks/reports/jolt-scene-capture-20261102/README.md)
partage maintenant records corporels, création par ID et flux borné avec la branche
existante ; ancien recorder/création retirés.120 captures de cinq corps par OS
survivent à la destruction source : état initial et32 frames/contacts exacts,
3 840 Updates détachés, horloge explicite et36 crédits sans remboursement.
Onze seuls CTests initiaux, puis six et cinq selon les fixtures modifiées ;
seize revues qualifiées. Les anciennes données et tailles branche/Context restent
identiques ; aucun défaut/budget ou mode public ajouté.
La [lecture cohérente de cohorte](test/benchmarks/reports/cohort-physical-observation-20261102/README.md)
partage maintenant la primitive d’actuation individuelle avec le port complet
de corps : identité/version/instant communs, clés ordonnées et faits possédés.
Revalidation de tous les corps et entrées d’actionnement, crédit par appel,
aucune publication de préfixe valide ni Update.90 cas scriptés/deux adaptateurs
et120 cas Jolt/cinq catégories par OS ; quinze seuls contrats directs et18 revues
qualifiées, anciennes données conservées hors les deux mesures CPU.
La [composition capture/read-set](test/benchmarks/reports/cohort-capture-composition-20261102/README.md)
relie maintenant observation, snapshot privé et revalidation dans une opération
cumulative commune, utilisée par la branche et la fixture de scène partagée.
90 cas scriptés/120 cas Jolt par OS, cinq catégories, onze seuls CTests directs
et dix revues qualifiées ; anciennes sorties exactes,36 crédits du rejeu fermé
et tailles conservés, aucun Update supplémentaire.
La [porte d’application physique](test/benchmarks/reports/cohort-source-application-20261102/README.md)
est maintenant commune à WorldAttempt et à la capture partagée : crédit,
consommation terminale, permission, revalidation entière puis application unique.
Bindings/read-set retenus dans les352 octets supplémentaires préadmis de la
fixture, sans champ de production ajouté.90 cas scriptés/120 cas Jolt par OS,
24 Updates/96 refus sans Update et120 doubles appels refusés ; onze seuls CTests
initiaux puis cinq après includes corrigés, douze revues qualifiées. Anciennes
données exactes hors métadonnées de fixture ;36 crédits de rejeu conservés.
L’[admission native de réponses communes](test/benchmarks/reports/cohort-native-response-20261102/README.md)
partage maintenant le noyau du producteur terminal : requête, réponse certifiée,
limites, intention, support et suivi.120 prévisions Jolt communes/360 réponses
natives par OS ;24 groupes publient72 corps avant24 Updates,96 refus ne publient
aucun préfixe. Onze seuls CTests par OS, seize revues qualifiées ; anciennes
sorties,6912 octets de fixture et36 crédits exacts. Aucun mode public ajouté.
La [publication Service commune](test/benchmarks/reports/service-joint-publication-20261102/README.md) est maintenant raccordée :
préparation/publication partagées avec le mouvement individuel, staging sous
budget Agent et admission hôte avant le seul Update.120 groupes/360 réponses
par OS,24 publications/72 reçus puis claims non terminaux,96 refus sans préfixe.
120 préflights refusent avant callbacks ; quinze seuls CTests par OS,
dix-huit revues et anciennes sorties exactes. Aucun mode public ajouté.
La [préparation collective après intentions](test/benchmarks/reports/service-cohort-intents-20261102/README.md) est maintenant raccordée :
capture native avec suivi restauré, un callback de prédiction commune, puis
réutilisation sans second follow.120 préparations/120 refus/120 exceptions
et120 probes de liaison par OS ; dix-sept seuls CTests puis cinq scènes,
huit revues et13 842 anciennes lignes exactes. Ancien input/producteur privé
remplacé ; aucun mode public ou plafond augmenté.
Les [parcours physiques privés](test/benchmarks/reports/service-joint-journeys-20261102/README.md)
utilisent maintenant les intentions et le profil effectif emprunté :30 parcours/
72 arrivées corporelles par OS, dont12 refus en mouvement puis continuations
explicitement autorisées par l’hôte, à crédits cumulés.2 510 vrais Updates et
6 180 reçus corporels par OS ; seize seuls CTests, dix revues et14 013 anciennes
lignes exactes. Projection technique de préférence arrondie, garde natif inchangé.
Le [provider injecté dans le parcours privé](test/benchmarks/reports/service-provider-journeys-20261102/README.md)
reste partagé : même Service/Jolt, profils et translation d’ancre explicites,
Ground construit depuis les triangles physiques et stamps natifs. Les six refus
numériques de ce lot sont [corrigés par le driver Motion existant](test/benchmarks/reports/service-joint-driver-20261102/README.md) :
30/30 parcours Ground,60 corps par OS, repos observé ; maximum1 276/2 305 crédits,
aucun défaut/plafond ou garde relevé. Le rollout de scène fermée réutilise les
requêtes strictement identiques ; algorithme natif inchangé, travail non dépensé
et remboursement distincts. Douze refus permission/source puis continuations hôte
restent explicites. Cinq seuls CTests par OS,30 nouveaux contrats de phase/quota,
dix revues qualifiées ;7 352 anciennes lignes et24 anciens succès Ground exacts.
Prototype arrêté au quota et7 997 lignes de préfixe identiques conservés.
Aucun fichier de production ou port public changé ; Ground général non qualifié.
Le [noyau de restauration fermé commun](test/benchmarks/reports/jolt-replay-kernel-20261102/README.md)
compose maintenant liaison des corps, solveur et observations pour le producteur
individuel de production Lab et le collectif privé. Contrat statique unique,
phases/crédits/source/application conservés chez leurs propriétaires ; ancien
bindWorker et boucle collective remplacés. Six seuls CTests avant/après par OS,
23 171 anciennes lignes exactes,24 cas sous une même suite A/B/A pour les deux
consommateurs, douze revues qualifiées. Aucun champ retenu ou plafond ajouté.
La [tentative collective native Lab](test/benchmarks/reports/jolt-service-cohort-owner-20261102/README.md)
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
sans préfixe, grant renouvelé ou retry. Le [driver natif](test/benchmarks/reports/cohort-motion-driver-native-20261102/README.md)
et la branche partagée gardent leurs contrats ; aucune stratégie recopiée.
Les [portes natives de composition](test/benchmarks/reports/service-cohort-capabilities-20261102/README.md)
sont exercées avec cet adaptateur : trente essais/cinq catégories par OS,
six publications/Updates et24 refus avant préparation ; zéro crédit sur refus.
Cinq seuls CTests finaux par OS, quatre revues propres et10 950 anciennes lignes
exactes ; référence compilée précédente réutilisée après contrôle des sources.
Le garde reste unique dans Service, sans allowlist recopiée dans les consommateurs.
Les [cohortes mixtes](test/benchmarks/reports/mixed-service-capabilities-20261103/README.md)
sont désormais exercées : trente groupes/trois membres chacun par OS, six ordres
de requêtes et inscription dans les deux sens ; observation, déviation, action
active, formation admise et réglage invalide refusent tout le groupe avant
préparation physique. Six actions et douze membres formés conservent leur autorité ;
aucun préfixe publié. Cinq seuls CTests finaux par OS, quatre revues propres et
10 980 anciennes lignes exactes dans ce lot. Le [contrat de progression](test/benchmarks/reports/formation-progress-contract-20261103/README.md)
corrige maintenant le succès scalaire sans déplacement :30 variantes/cinq catégories
et neuf seuls CTests par OS,11 010 anciennes lignes Lab exactes ; assemblage de
contournement et deux contrôles concurrents supprimés. Cinq revues strictes passent ;
les deux constats53/32 sont désormais [résolus par phases](test/benchmarks/reports/formation-candidate-phases-20261103/README.md) : capture membres/support, layouts, exécution puis scellement privés dans le
même propriétaire. Quatre seuls contrats par OS,34 anciennes lignes exactes,
quatre revues strictes/cognitives propres ; aucune allocation, stratégie ou API
ajoutée. Le [corpus public C/Java](test/benchmarks/reports/formation-progress-public-20261103/README.md) qualifie maintenant trente cas/cinq catégories par port et OS, avec deux membres,
fermeture des entrées puis rejeu exact de douze programmes ;18 refus gardent
leurs causes. Six petites corrections échouent avec l'ancien propriétaire sur
chaque port/OS, puis passent après restauration/recompilation exacte. Deux seuls
CTests et le main Java de formation par OS,22 tests de scope et revues ciblées.
La [publication de formation Studio](test/benchmarks/reports/studio-formation-publication-20261103/README.md) utilise désormais les propriétaires communs de mouvement et de métadonnées
terminales ; l'ancienne boucle concurrente est supprimée. Quinze balayages/cinq
catégories par OS :24 publications partielles rouges deviennent zéro ;96 refus
avant publication et15 erreurs de rapport après frame complète, sans reprise.
Quinze compositions terminales par OS couvrent solveur/refus/exception/allocation.
Quatre CSV et39 JSON conservés hors CPU et trois faits de workspace mesurés.
Le refus stopping hérité au pas471 est [corrigé dans l'admission du support nominal](test/benchmarks/reports/native-nominal-support-20261103/README.md) :
six seuls contrats du nouveau lot passent par OS, dont16 parcours Studio des
deux stratégies et36 continuations natives. Probes/refus rouges conservés ;
pas de simulation physique externe qualifiée. La [préparation Studio par phases](test/benchmarks/reports/studio-formation-preparation-20261103/README.md) extrait capture des membres et conservation des traces sous le contrat statique
d'admission existant ; calcul de quota, refus et publication inchangés. Un seul
CPP strict/cognitif propre : le constat35 est levé, aucun fichier de production
ajouté. Deux seuls CTests par OS, douze Recast édités/allers-retours à64 MiB,
seize CSV exacts/63 JSON hors CPU ; travail natif, mémoire et111 injections
identiques. Le contrôle du support nominal réutilise preview, prévisions et
publication existants ; budgets et défauts inchangés. Rapports de rejeu compacts,
assertions de chaque frame conservées ; constat cognitif52 hérité identique sous
LINT-002. La [qualification publique C/Java](test/benchmarks/reports/nominal-support-public-20261103/README.md) couvre90 cas/cinq catégories par port/OS :36 parcours au repos,6 060 frames
identiques (états complets et comptes de travail/mémoire), quatre contre-épreuves
rouges et restauration/recompilation exacte. Quatre seuls CTests et23 tests Python
par OS, anciens contrats Java de préparation rejoués ; aucun changement de production.
Le [rejeu des neuf refus Ground](test/benchmarks/reports/ground-historical-current-20261103/README.md)
conserve18/27 succès par OS,68 audits sûrs et34 paires identiques hors CPU.
La réduction échoue déjà à quatre agents, aussi sous permutations et rotation ;
deux agents terminent. Le [mérite temporel](test/benchmarks/reports/ground-temporal-merit-20261103/README.md)
est ensuite qualifié : aucun retrait intermédiaire sur la préférence figée,
repos terminal prolongé sans stockage, O(P+Q) temps/O(1) mémoire. Trois ordres
du témoin terminent869, le quart-de-tour avec translation refuse466 ;18/27 grandes réussites et quatre
capsules conservées par OS,76 audits sûrs. Ni suppression des paires/détours,
ni nouveau budget, moniteur ou mode. Le profil Callgrind porte seulement sur le
témoin final ; aucun gain CPU. Le [diagnostic du repère](test/benchmarks/reports/ground-frame-diagnosis-20261103/README.md)
sépare deux rotations réussies et six translations refusées, mêmes sorties entre
OS et16 audits sûrs. Réserve absolue nommée sans changement de formule, huit objets
SDK recompilés identiques par OS et cinq CTests finaux par OS. Le [diagnostic causal](test/benchmarks/reports/ground-stall-causality-20261103/README.md)
conserve38 audits Windows et deux raffinements rejetés. La continuation explicite
des petits témoins termine sans effacer leurs refus ; les neuf grandes foules
gardent38 à54 non-terminés/64 après1800 pas, réglages initiaux conservés.
Suite : conflits persistants et coordination entre pairs, sans réduction de marge,
nouvelle politique implicite ou réécriture CBS déduite de ces seuls faits.
Neuf grands refus ouverts ; pas de clôture du compteur128/222.
Les ports collectifs Service/Lab restent privés ; aucune physique hôte ou
composition générale déduite de ces replays.
ARCH-001/KIN-001 restent ouverts, aucun mode/API/ABI ou défaut nouveau.
Autres capacités/parités, formations/actions et observation avec replan restent ouvertes.
L’instant déclaré reste fourni par l’hôte, sans preuve de son temps externe.
Le [scope partagé direct](test/benchmarks/reports/shared-scene-scope-20261102/README.md)
`lab-shared-scene` sélectionne seulement ses cinq situations ; composer avec
`lab-physics-branch` pour la capture/le propriétaire commun.21 tests Python exacts
par OS, témoin rouge et plans bornés passent ; aucun nouveau rejeu natif pour ce
catalogue. Les anciens scopes, dont `lab-physical-cohort`, restent identiques.
128/222,11 tickets inchangés.
L’[interruption native sous pression mémoire](test/benchmarks/reports/action-interruption-publication-20261102/README.md)
réutilise maintenant le clear préparé Motion et le diagnostic best effort :
plus d’exception de message après annulation partielle. Rouge/vert Windows/Linux,
30 cas/cinq catégories par OS,24 annulations/six refus et18 fautes injectées ;
trois seuls CTests directs, quatre revues et200 anciennes lignes exactes par OS.
Aucun arrêt/contact physique externe déduit des observations fournies ; raccord
des contacts partagés et autres reset/annulations encore ouverts.
La [configuration de fixture avant propriétaires](test/benchmarks/reports/ground-fixture-setup-20261101/README.md)
est qualifiée séparément : setup const sous concept,Scenario validé avant
Terrain/Engine/World,wrapper historique identité et exceptions sans retry.
Dix-huit cas/cinq catégories par OS,trois seuls CTests par OS,huit revues
strictes/cognitives passent ;96 CSV/métriques/prédictions historiques exacts.
Raccord du point d’entrée limité à un include/un appel ; aucune nouvelle
capacité physique publique ni correction des deux refus corporels déduite.


Dense, contacts/actions et parités physiques publiques restent ouverts ;
aucune clôture de ticket ni nouvelle case globale déduite de ces48 parcours. La [réparation
native séparée](test/benchmarks/reports/controller-validation-owner-20261101/README.md)
regroupe les trois validations inchangées dans le cycle de vie : contrôleur
602→582 lignes, reconfiguration restaurée sans relever la limite600. Quatre
contrats directs par OS et quatre revues qualifient ce lot distinct ; les48
parcours sont ensuite rejoués sur les binaires finaux, tous exacts face à la
première qualification du profil. Le garde de taille reste à la configuration.
Source fermée,
aucune projection, hausse de budget ou relance implicite. Perturbations, dense et ports
restent ouverts ; compteur128/222 inchangé. Aucune récupération arbitraire d’exception ou capacité publique qualifiée. Aucun
World vivant restauré ou modèle stateless chargé d'un World.
Le [noyau de contrôles](test/benchmarks/reports/motion-control-search-20261031/README.md) est désormais séparé de son évaluateur : contrat statique,
état local et phases bornées partagés ; ancien chemin inline supprimé. Trois seuls
contrats directs avant/après par OS, cinq catégories126/9/9/12/24 et36 traces
historiques par OS préservées ; CSV modèle identiques. Les quatre unités finales
passent strict/cognitif au seuil25 inchangé : le constat local58 est corrigé.
Aucun algorithme, mode, défaut ou budget changé ; les parcours physiques restent
incomplets et ne deviennent pas une preuve d’infaisabilité globale.
Le [raccord de façade](test/benchmarks/reports/engine-driven-origin-20261030/README.md)
transmet désormais ce même reçu après attente/replanification/publication.
C++, C, Java et Studio transportent désormais les mêmes faits dans leurs
périmètres qualifiés ; préserver les champs réservés et offsets imbriqués V1.
La physique reste propriétaire de l'application et de ses observations réelles.
Le [garde motion hérité est réconcilié](test/benchmarks/reports/motion-package-owner-20261030/README.md) séparément du déplacement, avec ses refus de frontières conservés.
Sous-packages par fonctionnalité, sans module par helper. Le bail borne
les writers d'une invocation ; scopes et parallélisme natifs restent explicites,
clean limité aux sorties possédées. [Qualification Windows/WSL et limites](test/benchmarks/reports/gradle-product-graph-20261030/README.md).
Les identités de revue restent stables lors d'un déplacement de propriétaire,
avec fragments et occurrences authentifiés et diagnostics physiques :
[contrats et limites](test/benchmarks/reports/review-source-identity-20261030/README.md).

Le [cycle de vie du stockage](docs/storage_lifecycle.md) est obligatoire :
arbre de build réutilisé après échec, preuves vérifiées avant retrait des copies
remplacées, bilan disque à chaque lot et aucun writer persistant implicite en
navigation. Les outils explicites doivent avoir un propriétaire et une rétention ;
la conservation d'un échec n'impose pas celle de toutes ses reconstructions.

Le [garde de reprise incrémentale](test/benchmarks/reports/storage-build-toolchain-20261025/README.md) choisit maintenant CMake/CTest
dans le cache du build, préserve les alias et refuse un outil absent avant
compilation. Cinq catégories, reprise réelle Windows/Linux et suite outils
qualifiées ; 19,51 Mo Windows et 19,59 Mo Linux logiques de comparaisons
fermées retirés après vérification. Autres wrappers/writers toujours ouverts.
Le [retrait des comparaisons closes](test/benchmarks/reports/storage-final-20261025/README.md) conserve les sept sources en attente, les références actives et les builds courants : `build/` passe de 21.726 à 19.713 Go logiques. Huit lots terminés sont retirés après conservation des entrées/résultats ; huit ZIP et deux conteneurs bruts sont remplacés sans perte. 184.93 Mo Linux logiques sont retirés de 63 scratchs fermés. Sept vérificateurs historiques et 27 empreintes préservées passent ; aucun rebuild déclenché. Rétention des autres writers toujours ouverte, aucune contraction du VHD revendiquée.

Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale.

Règle permanente : [SOLID obligatoire](CODE_REVIEW.md#solid-obligatoire) dans tous les composants possédés, y compris les générateurs. La revue nomme contrat, propriétaire, capacités, point de composition et sens des dépendances ; elle vérifie les garanties de substitution. Réutiliser les contrats et supprimer les chemins remplacés après validation, sans hiérarchies ou fichiers artificiels. Les audits transversaux restent ouverts sous ARCH-001.

## Ordre d'exécution actuel

Le [contrat natif multi-providers/actions](test/benchmarks/reports/action-composition-20261028/README.md)
est maintenant qualifié par une fixture partagée Service/Engine : 192 parcours
complets par OS dans cinq catégories, plus dix anciens. Sa case de cycle de vie
discret est close ; contacts/mutations après publication, autres corps/modèles et
certification corporelle Surface/Volume gardent leurs portées distinctes.
L'[admission des métadonnées Studio](test/benchmarks/reports/actor-publication-validity-20261028/README.md)
est maintenant corrigée dans le propriétaire partagé : 2 269 refus par OS et
six publications valides, deux seuls consommateurs directs puis seul test
corrigé par OS, revue/mémoire propres. Ni contacts ni limites dynamiques déduits ;
les [producteurs Runner ciblés](test/benchmarks/reports/studio-publication-producers-20261028/README.md)
passent ensuite 32 parcours par OS sous ce garde. Les observations des actions
et modèles sont conformes, les 52 projections historiques sont conservées ;
la case physique reste ouverte et le compteur reste128/222.
La [provenance Studio](test/benchmarks/reports/studio-document-source-20261028/README.md)
est maintenant protégée contre les collisions de révisions entre documents :
identité détenue, reçu imposé par le job et admission origine/destination.
Six seuls contrats Windows/cinq Linux passent ; quatre parcours historiques et
huit mutations par OS, observations conservées puis reset explicite, sans
qualification de replanification physique en vol. Suite : contacts/support après
publication et autres corps/modèles, sans élargir les budgets. Compteur128/222.
La [conversion corporelle Studio](test/benchmarks/reports/studio-body-contact-20261028/README.md)
partage les formes natives et refuse une identité inconnue. Son refus Recast a
isolé deux causes communes maintenant [corrigées](test/benchmarks/reports/tracking-curvature-capture-20261028/README.md) :
courbure future appliquée à sa distance d’arc et capture exacte admissible
conservée après entrée dans la région finale. La comparaison des 32 cas reconstruite
passe de 20 à 24 arrivées, sans perte ni modification des routes. Dix seuls tests
par OS, nouveaux témoins rouge/vert et 29 220 observations physiques conformes ;
aucun budget, tolérance, mode ou défaut augmenté. Les frontières numériques
ajoutées n’établissent pas une qualification des profils extrêmes complets.
Les quatre cas Recast-2 incomplets et quatre routes indisponibles gardent leurs
verdicts ; reprendre contacts/mutations/corps sans convertir ce passage ciblé
en qualification physique globale. Les anciennes préférences filtrées ou vers
vitesse de passage restent exclues : ne pas réintroduire une variante refusée.
La [frontière de compilation de collision](test/benchmarks/reports/collision-header-boundary-20261028/README.md) : les trois façades gardent BodyAudit opaque, le point de composition porte le contrat complet et son emprunt explicite. Dépendants 64→14 dans les 120 objets Windows et 52→14 dans les 96 Linux ; objets tous identiques à la référence, trois probes par phase/OS, trois/deux seuls contrats passants. Aucun gain CPU ou build global déduit.
L’[hôte corporel Lab](test/benchmarks/reports/ground-compact-body-20261029/README.md) refuse les six paramètres d’agent non finis et utilise la construction Jolt validée : demi-hauteur nulle représentée par une sphère, sans branche de forme dupliquée. Rouge conservé puis18 refus/18 parcours physiques par OS,576 maintiens et72 refus de commande ; trois seuls CTests par OS puis seul contrat corrigé, trois unités strictes/cognitives propres. Les12 CSV Ground plats par OS sont identiques au parent ; aucun budget/défaut changé. 9 611 797 octets Windows clos retirés après archivage vérifié, scratch Linux retiré. Les [ancres Ground exactes](test/benchmarks/reports/ground-exact-anchors-20261029/README.md) conservent les deux préparateurs à12/12 allers-retours par OS ; linéaire toujours7 refus/5 plafonds, Recast24/32 dans ce lot parent. Physique continue/nette, parcours Engine d’autres corps et mutations restent ouverts. Le [contrat des scalaires Lab](test/benchmarks/reports/lab-scalar-validity-20261029/README.md) ferme les cinq admissions non finies restantes : 23 float directs inventoriés,69 refus et20 bornes par OS ; trois seuls CTests,18 parcours corporels/576 maintiens/72 commandes refusées par OS et12 CSV Ground identiques au parent. Deux unités strictes/cognitives propres. Défauts Lab manuels et représentabilité des calculs dérivés restent ouverts. La [capture post-update](test/benchmarks/reports/lab-update-observation-20261029/README.md) est partagée par initialisation et pas terminés, avant le retour d’erreur :288 variantes/252 échecs tardifs par OS, zéro état périmé, 576 refus avant backend. Le même test avec l’ancien objet retrouve252 états périmés ; quatre seuls CTests Lab par OS, revues stricte/cognitive et catalogue de scopes passent. Les12 CSV Ground restent identiques ; une coordonnée d’obstacle procédural corrigée d’un ULP. Le [Runner et son témoin partagés](test/benchmarks/reports/lab-runner-composition-20261029/README.md) sont qualifiés : mêmes sources et objets Runner/télémétrie par OS, cinq seuls CTests Lab,591 updates pour591 pas dans le parcours composé normal et revues des trois unités de test propres. Le CLI reste sans wrapping. L’extraction reste sans changement de sémantique ; le reçu/horloge est qualifié dans le lot dédié. Le [reçu physique consommé](test/benchmarks/reports/lab-step-receipt-20261029/README.md) est qualifié dans LabRunner : 14 parcours d’échec et288 variantes par OS, temps/frames/événements et finitude réels conservés, six refus typés avant Update sans temps consommé. Rejeu du seul objet original :14 erreurs de finitude et13 de temps/frame/événement, toutes corrigées ;12 CSV Ground et télémétrie historique identiques par OS. Cinq seuls contrats Lab par OS, strict final des quatre unités ; runLab cognitif86 hérité reste sous LINT-002/ARCH-001. Saturation réelle des caches, contacts/mutations, autres corps et dynamique nette restent ouverts. Les [entrées World possédées](test/benchmarks/reports/lab-owned-inputs-20261029/README.md), l’[observation d’actuation](test/benchmarks/reports/ground-response-composition-20261029/README.md) et la [lecture géométrique actuelle](test/benchmarks/reports/ground-contact-source-20261030/README.md) gardent leurs limites. La [configuration/admission d’actionnement](test/benchmarks/reports/lab-actuation-config-20261030/README.md) migre cinq composantes de gravité/amortissement/plafond vers le schéma et les choix utilisateur, avec défauts et baseline164 inchangés ;49 clés Lab ont un catalogue partagé. Trois mondes aux défauts historiques,18 mondes/72 pas libres,15 refus d’entrée/intervalle,5 refus numériques avant Update et15 variantes d’ownership par OS. Quatre parcours composés par OS : deux arrivées591/593, clamp nul incomplet après2400 updates réels, réponse débordante refusée avec zéro update/temps ; aucune pose ou vitesse appliquée par le garde. Ancien World :129 contrôles en échec et arrivée591 malgré clamp nul ; ancien lecteur ignorant le choix explicite. Six seuls CTests directs et13 tests Python par OS passent ; nouveaux parcours rejoués seuls après corrections de fixture, quatre unités C++ qualifiées en revue dans leurs cohortes conservées. Les36 CSV physiques Windows et17 captures ordinaires par OS restent identiques hors deux métriques CPU. Le [diagnostic des deux hôtes](test/benchmarks/reports/ground-execution-gap-20261030/README.md) reste valide : linéaire physique7 refus/5 plafonds,0/12 allers-retours, modes7/8 chacun12/12 par OS ; les7 poses sont aussi refusées par la surface baked complète. Le [raccord par modèle libre](test/benchmarks/reports/ground-driven-bridge-20261030/README.md) reste expérimental Windows : 54 essais isolés reproduisent la réponse libre via les contrôles choisis, 30 contre-exemples si la vitesse prédite est réinjectée au servo. Les 36 parcours composés restent incomplets, malgré zéro perte de support observée ; 8 différences de réponse sur 46 874 pas. Ce raccord ne remplace pas les modes7/8 historiques qualifiés. Un seul CTest Ground passe, 12 CSV plats identiques ; aucun modèle de contact ni passage global livré. La [préparation/application du pas](test/benchmarks/reports/lab-step-preparation-20261030/README.md) est maintenant séparée dans World : commande complète privée ou refus typé, puis application/observation uniques sous le même appel sérialisé. Cinq seuls contrats Lab par OS et revue stricte/cognitive World passent ;48 CSV par OS identiques, cinq autres captures identiques hors deux champs CPU. Aucun nouveau port, défaut, mode ou grant retenu ; refus linéaires conservés. Le [contrat de parking/réveil](test/benchmarks/reports/physical-parking-20261030/README.md) qualifie cinq catégories de18 variantes par OS dans le seul agent/body, avec revue stricte/cognitive propre. Sans promesse, exception du modèle et rollback ; capture native advanced sans modèle,18 contrôles retenus insuffisants au servo ; repos réel, petit réveil et équilibre libre actif distincts. La documentation limite la correspondance contrôle/réponse au pas ajusté au modèle. Constat restant : provenance de l’actionnement distincte du statut d’achèvement. La [préparation du corps piloté](test/benchmarks/reports/driven-body-owner-20261030/README.md) est extraite : candidat privé avec origine modèle/parking, refus sans candidat gardant son compte de travail renvoyé ; aucun contrôleur, oracle ou hôte dans ce calcul. Suivi, validité, support et publication restent chez leur propriétaire. Six contrats directs avant/après par OS ont les mêmes sorties natives ; revue stricte/cognitive propre,22 tests du seul module Python de sélection à la référence. Statuts/API/ABI/défauts et comportement conservés ; aucune nouvelle capacité de contact. La [provenance des certificats du pas](test/benchmarks/reports/driven-step-stamp-20261030/README.md) est maintenant fournie par le propriétaire qui prépare le mouvement, avant changement de curseur ; le choix par `modelSteps` est retiré. Douze variantes par OS corrigent huit certificats erronés sur la référence ;36 refus/exception/quota gardent une sortie de certificats vide. La préparation d’action pure et la classification de frame restent séparées de l’admission. L’origine d’actionnement modèle/parking/action/attente reste à raccorder au consommateur physique avec la parité requise avant toute exposition publique ; ce reçu de terrain ne constitue pas ce nouveau contrat. Autres paramètres Lab, contacts/corps/mutations et couplage des en-têtes générés restent sous ARCH-001 ; aucun passage global, nouveau mode SDK ou modèle de contact livré. Aucune case close. Le [garde des includes](test/benchmarks/reports/cmake-include-directories-20261029/README.md) partage désormais les répertoires de sa portée immuable : 11 424 résolutions identiques, REAL_PATH15 148→268 dans le helper et trois probes supplémentaires dans l’inventaire ; 22 tests sélectionnés par OS (quatre skips Windows, aucun Linux), configurations réelles passantes. Configuration Linux instrumentée490,7→297,6s sur une seule paire, sans qualification CPU/globale. Les23 Mo logiques de scratch Windows fermé sont archivés puis retirés après vérification ; aucun scratch Linux du lot ne subsiste, références actives préservées. Pas de campagne Native/Java/Studio/benchmark pour ce lot Lab ; compteur128/222 inchangé.
Continuer avec les seuls composants concernés ; ne pas relancer Java/Studio
ou des benchmarks sans rapport avec le changement.

La [représentation corporelle Studio](test/benchmarks/reports/actor-body-representation-20261028/README.md) partage maintenant primitive native, maillage et bornes typées : capsules compactes sphériques, boîtes distinctes, dimensions invalides refusées par un seul propriétaire. 60 variantes/106 refus et 12 contacts analytiques par OS, six sélections Windows ; quatre seuls contrats Windows/trois Linux passent, dont le trafic historique. Ancienne signature et contrôle Jolt dupliqué retirés. Réponse physique, mutations en vol et plages extrêmes restent ouvertes ; compteur128/222 inchangé. Les [requêtes corporelles invalides](test/benchmarks/reports/body-query-inputs-20261028/README.md) sont désormais refusées avant collision Jolt : NaN auparavant retournée sans contact reproduite ; 204 refus par OS (108 ancres, 12 centres, 84 balayages), contacts historiques et 72 variantes de support conservés. Deux seuls contrats par OS et deux unités strictes/cognitives passent ; aucun réglage changé. Contacts physiques et mutations en vol restent ouverts.

Coût multidomaine qualifié : borne pure partagée, sans cache ni allocation ;
2 352 variantes par OS, 17 contrats puis quatre finaux et FFM/publication,
208 captures Recast, 29 variantes streaming et 21 benchmarks passent.
Estimations Ground 147 072→110 688 ; boucle de 32 requêtes 219,293→172,3855 ms
(−21,4 %), sous 320 ms inchangées avec contrôles stables. Les deux propriétaires
sont les seuls objets modifiés sur 427 par OS. [Preuves et limites](test/benchmarks/reports/domain-route-cost-20261024/README.md).
Ground horizontal reste qualifié dans son [périmètre conservé](test/benchmarks/reports/ground-raster-integration-20261025/README.md).
Comptage d'arêtes de détail qualifié dans son [périmètre conservé](test/benchmarks/reports/ground-detail-sampling-20261025/README.md).
Recherche de hauteur partagée et conversions vérifiées : 71 280 comparaisons,
30 constructions et 12 refus verticaux par OS ; 36 contrats puis un contrôle
final par OS, FFM/publication, mémoire, 208 paires Recast et 21 benchmarks passent.
Streaming 171,7705 ms sous 320 ; deux objets modifiés sur 427 par OS.
[Cinq catégories et limites](test/benchmarks/reports/ground-detail-height-20261025/README.md). Les neuf grands refus Ground et les tickets globaux restent ouverts.

Le garde de parité Java réutilise ses entrées immuables de mutation, tout en
conservant le vrai préflight et les contrôles de fraîcheur disque : 14 tests,
67 audits, CTest Windows 28,32 s sous 60 s et ports/publication qualifiés dans
leur [périmètre](test/benchmarks/reports/java-parity-mutation-inputs-20261025/README.md).
Le domaine d’identités partagé des régions est [qualifié dans son périmètre](test/benchmarks/reports/ground-region-identity-20261025/README.md) :
36 cas par OS, refus de débordement sans publication, consommateurs et anciens
benchmarks conservés. Le relevé courant ci-dessous identifie les prochains
constats de dépendances à corriger ; ne pas confondre ces sondes privées avec une
qualification géométrique ou physique globale.

Relevé initial daté du 25 octobre (`c42ccf5b`) : **814 fichiers / 843 recettes**,
**749 passent / 65 échouent**, 206 diagnostics uniques, zéro timeout/source modifiée.
Les 26 sources de production en refus à cette base sont couvertes par les lots
[dépendances](test/benchmarks/reports/production-dependencies-20261025/README.md),
[Vulkan conditionnel](test/benchmarks/reports/vulkan-include-boundary-20261025/README.md) et
[contrats privés](test/benchmarks/reports/native-production-clarity-20261025/README.md).
Le [chargement Win32](test/benchmarks/reports/vulkan-win32-symbol-20261025/README.md) conserve sa qualification
native matérielle ; SDK complet Vulkan-ON et C/Java GPU restent hors portée.
Les [imports de 23 fixtures](test/benchmarks/reports/fixture-dependencies-20261025/README.md) lèvent 47 diagnostics,
avec corps/assertions conservés, 23 revues strictes, 39 contrats/FFM/publication
par OS et bibliothèques de production identiques.
Les [trois gardes d'arrondi](test/benchmarks/reports/rounding-fixtures-20261025/README.md) lèvent neuf autres diagnostics :
propriété de pile explicite, déclaration inter-unités partagée, quatre sources
strictes, 12 passages avant/après, huit objets et quatre bibliothèques identiques.
Les [identités enum inconnues](test/benchmarks/reports/enum-contracts-20261025/README.md) qualifient trois autres entrées :
25 diagnostics dont quatre exceptions locales du checker étayées par la règle
C++ et des contrôles négatifs ; cinq sources strictes, 43 passages natifs/C et
FFM/publication passent. Deux archives natives identiques ; la DLL C Windows
reliée de nouveau n'est pas déclarée identique. Valeurs invalides/refus conservés.
Les [deux fixtures d'allocation](test/benchmarks/reports/allocation-fixtures-20261025/README.md) qualifient dix autres diagnostics :
huit providers C explicites, handlers refusant une bad_alloc sans injection,
deux sources strictes, huit passages avant/après et contrôles négatifs passent.
ASan/UBSan partiel et Memcheck des consommateurs :286375allocations/libérations,
zéro erreur/bloc vivant ; quatre bibliothèques de production identiques.
Les [deux fixtures numériques](test/benchmarks/reports/numeric-fixtures-20261025/README.md) qualifient douze diagnostics :
division entière conservée et indexation élargie partagée ; deux sources strictes,
seize passages Windows/Linux avant/après et sorties complètes identiques. Contrôles
GCC/Clang UBSan, débordement original reproduit, ASan/UBSan voxel partiel et quatre
bibliothèques de production identiques ; aucune copie SDK supplémentaire.
Les [deux fixtures de graphes](test/benchmarks/reports/graph-fixtures-20261025/README.md) qualifient 34 diagnostics :
imports directs et trois exceptions intentionnelles documentées, seeds et faux port
conservés ; deux sources strictes, huit passages avant/après et sorties identiques,
contrôles négatifs GCC/Clang et deux ASan/UBSan partiels passent. Quatre objets
et quatre bibliothèques de production identiques ; copies fermées retirées.
Les [observateurs réentrants](test/benchmarks/reports/reentrant-fixture-20261025/README.md) qualifient une fixture/six diagnostics :
traits et callbacks de copie/destruction conservés, une source stricte, 36 passages
avant/après et sorties identiques ; sondes GCC/Clang, neuf ASan/UBSan partiels et
deux Memcheck propres passent. Deux objets/quatre bibliothèques identiques, copies
fermées retirées.
La [déclaration inter-unités de réservation](test/benchmarks/reports/reservation-declaration-20261025/README.md) qualifie une fixture/cinq diagnostics :
header privé partagé, deux sources strictes, quatre passages avant/après ; 72 variantes
et 153 frames physiques par run conservées hors durée CPU. Header isolé et refus
de définition statique GCC/Clang passent ; quatre objets/quatre bibliothèques
identiques. Copies fermées retirées ; SDK et builds réutilisés.
La [préparation des entrées de connectivité](test/benchmarks/reports/connectivity-fixture-20261025/README.md) qualifie une fixture/onze diagnostics :
helper commun avant admission, une source stricte et quatre passages avant/après/45
variantes ; seize modèles GCC/Clang59→13allocations des seuls vecteurs de fixture.
ASan/UBSan partiel et Memcheck6566allocations/libérations propres ; quatre bibliothèques
SDK identiques, objets de fixture modifiés et copies fermées retirées.
La [fixture stationnaire](test/benchmarks/reports/stationary-fixture-20261025/README.md) qualifie les deux derniers diagnostics de cette base :
une recette stricte, quatre passages avant/après et sorties/refus conservés ;192
préparations GCC/Clang 480→192 allocations des seuls vecteurs, transferts de lease
vérifiés, ASan/UBSan partiel et Memcheck 56 603 allocations/libérations propres. Quatre
bibliothèques SDK identiques, copies fermées retirées. Les 39 fixtures et 26 sources de
production de la base sont couvertes par leurs lots ciblés.
Le [nouvel inventaire configuré](test/benchmarks/reports/native-static-refresh-20261025/README.md) qualifie la source d8a54269 :
**814/814 fichiers passent,843 recettes couvertes,zéro diagnostic et zéro timeout**,
avec mêmes analyseur, politique, base et exceptions de recettes que c42ccf5b. Les 65
anciens refus passent et les 749 passages sont conservés ;1 781 empreintes immuables.
Les quatre bibliothèques SDK restent identiques. Les [cinq consommateurs installés](test/benchmarks/reports/sdk-consumer-qualification-20261025/README.md)
sont qualifiés séparément : cinq recettes strictes Linux sans diagnostic, quatre
parcours C++/World/C/plugin par OS et 193 headers publics conservés. Les relances
des builds consommateurs ne recompilent rien ; un package réutilisable par OS.
Les [neuf fichiers Lab/benchmark](test/benchmarks/reports/lab-validation-20261025/README.md) passent leurs douze recettes strictes ;
les onze sources initialement hors base sont ainsi couvertes avec les consommateurs
installés. 843 recettes précédentes conservées, neuf ajoutées ;1 781 empreintes
revérifiées et quatre bibliothèques identiques. Le rejeu initial donnait10/13 par OS ; le [rafraîchissement qualifié](test/benchmarks/reports/route-refresh-goal-20261025/README.md)
conserve son périmètre daté. La [continuation du plan admis](test/benchmarks/reports/accepted-route-continuation-20261025/README.md)
revalide/annote sans réoptimiser, conserve l'autorité et observe deux vitesses
physiques distinctes ;312 variantes, ports, Recast, mémoire et13/13 nominaux
par OS passent.15/16 variations et world-state temporel inconclusif :pas de
qualification universelle. Le [rejeu Windows au même dossier](test/benchmarks/reports/lab-scenario-file-20261025/README.md)
possède maintenant son contrat I/O privé :copies exactes, alias et erreurs
conservés ; huit replays physiques et revue stricte passent, noyau identique.
La [conservation des ancres Ground](test/benchmarks/reports/ground-funnel-anchors-20261025/README.md)
corrige le producteur plutôt que l'admission :48 variantes et admissions18/20→20/20,
ports/Recast/mémoire qualifiés ;21 gardes absolus passent, mais comparaison stricte
et contrôle de référence temporel restent refusés.
L'[assemblage des portails](test/benchmarks/reports/continuous-portal-endpoints-20261025/README.md)
conserve les endpoints des candidats natifs : zéro orphelin sur les six audits
historiques,269 refus→2 sur les mêmes corpus Windows ; ses refus temporels sont
conservés dans le rapport. Les [endpoints d'action](test/benchmarks/reports/ground-action-endpoints-20261025/README.md)
partagent désormais le calcul Query avant attachement/publication :33refus→0,
six audits complets/281073points, ports/revue/mémoire/21gardes et trois comparatifs
passants. Deux fichiers remplacés retirés, aucun mode/override ou correction tardive.
La [comparaison des 51 écarts par OS](test/benchmarks/reports/ground-route-comparison-20261025/README.md)
qualifie la case dédiée : actions attachées cohérentes et 33 546 cordes couvertes
en XY ; ses contre-exemples restent datés. Le [repère planaire retenu](test/benchmarks/reports/ground-raster-owner-20261026/README.md)
est intégré derrière le propriétaire pur Ground et la publication existante,
avec captures par résolution et quotas exacts. 48 variantes/135 préparations par
OS, 8 100 cas numériques, 24 contrats puis 14 natifs/ports/FFM par OS passent,
ainsi que revue et mémoire. Sur les six audits par OS : extras 6→4, quatre initiaux
corrigés, même paire projetée restante en marche/liens ; actions 45→37, zéro perte
ou hors-support, trois points d'écart entre OS conservés. Le profil motive le cache
dense O(T) et l'union exacte après un premier refus temporel. 21 gardes/huit triplets
passent ; maximum interne 174,576 ms sous 320, workload +6,1 % sous +10 % inchangés.
La [progression aux coutures](test/benchmarks/reports/ground-linear-progress-20261026/README.md) est maintenant qualifiée :
1 008 variantes, capture native 16 384 pas sans arrivée → 415 pas, 29 contrats
et FFM/publication par OS ; revue de cinq unités et mémoire passent. Le plan
complet conserve son union valide après refus de courbe, avec statut explicite
et contrôles par pas. Les 64 parcours par OS donnent 30 arrivées, 16 refus de
corps et 18 refus d'observation, zéro limite contre six auparavant ; les 24
parcours projetés compatibles arrivent. Six audits/1 536 comparaisons par OS
restent sans perte/hors-support/erreur ; 21 gardes et quatre comparatifs contrôlés
passent, sans gain CPU général revendiqué. Profil frais conservé et inspecté.
Le [certificat Ground par vue](test/benchmarks/reports/ground-view-incidence-20261026/README.md) est qualifié :
144 variantes, garde malformée vérifié par sonde, 29 contrats et FFM/publication
par OS ; revue stricte et trois contrôles mémoire passent. L'incidence reste
propre à chaque vue, avec connexions géométriques exactes et frontières conservées.
Les six plans streamés refusés sont réparés : 41/43 arrivées et 52/54 actions
exécutées/acquittées par OS, contre 35 arrivées dans le diagnostic Linux initial.
Les deux refus monolithiques sont corrigés sur les deux OS par la [prévision discrète](test/benchmarks/reports/ground-discrete-prediction-20261026/README.md) : 2/2 arrivées avec action exécutée/acquittée, 48 variantes et quatre contrôles 0/1 ; cinq contrats SDK Linux et les deux parcours ciblés passent aussi. 73 728 requêtes /
221 184 champs sont identiques avant/après la preuve centrale anticipée ; mêmes
résumés des parcours réels. Allocations 2 660 912→965 182, sans erreur/fuite ;
ce n'est pas une mesure RSS. 21 gardes et trois comparatifs qualifiés, avec deux
confirmations bornées après contrôle navigation-engine inconclusif. Trajectoire
−15,6 %, phase Ground −28,5 % sur le benchmark conservé ; aucun gain CPU général.
Profil frais 12 941 échantillons, zéro perdu, conservé et inspecté. L'audit du
corridor Ground sélectionné est clos dans son contrat ; physique/actions,
contrôleur et autres domaines restent ouverts. Prochaine action : continuité des spans, de l’action et monde autoritaire.
**Aucun nouveau scan global ni passage complet du Lab déduit** ; headers système
et portées statiques Windows/Studio/Java/Vulkan complet restent ouverts. [Inventaire complet et limites](test/benchmarks/reports/native-static-inventory-20261025/README.md).

Qualifications locales conservées, dans leurs périmètres :

- Ground :contour original initialisé lorsque les échantillons de détail sont désactivés ;720 constructions/1440 routes/144 refus par OS,ports,ASan/UBSan,Memcheck,corpus historiques et21 benchmarks. [Preuves et limites](test/benchmarks/reports/ground-zero-sampling-20261024/README.md). Le garde de configuration fraîche est restauré :calculs d’échantillonnage déplacés au propriétaire géométrique existant,plafond de source resserré1321→1319 ;131094 comparaisons par OS et contrats Ground passent. L’archive entière se reconstruit hors trois arguments de ligne d’assertion explicitement bornés. [Cinq catégories et limites](test/benchmarks/reports/ground-sampling-owner-20261024/README.md).
- Hooks Ground adaptés :contrats typés d’allocation/assertion conservés,états locaux et imports corrigés ;21 constats traités dont quatre avis C malloc/free qualifiés. Huit objets gardent code/données/relocations et dix signatures,16 sondes/696 vérifications et20 consommateurs passent ;16 processus mémoire propres. Registres privés toujours empruntés/globaux à l’instance liée,à synchroniser par l’appelant ;aucun service par monde ni nouvelle autorité. [Contrats et limites](test/benchmarks/reports/ground-hook-contracts-20261024/README.md).
- Érosion Ground :débordement du seuil à128 voxels corrigé par un kernel partagé sous contrat statique et stockage1/2/4 octets selon le rayon ;aucun défaut/plafond relevé. Masques,refus d’allocation et admission atomique vérifiés ;grands rayons réalisables conservés. La préparation scalaire et le retrait des helpers sans consommateur sont qualifiés ci-dessous ; autres capacités compactes à auditer. [Régression et limites](test/benchmarks/reports/ground-erosion-width-20261024/README.md).
- Préparation Ground : propriétaire scalaire/grille partagé, intention figée avant callbacks et aires exactes64 bits sur tout le domaine int32 public. Quinze contrats natifs et cinq de ports par OS, FFM/publication, dix unités Clang, mémoire et208 paires Recast passent ;21 benchmarks Linux restent dans leurs seuils. Autres capacités compactes et dettes globales ouvertes. [Contrat et limites](test/benchmarks/reports/ground-build-configuration-20261024/README.md). Java et catalogue acceptent maintenant les bornes nulles de longueur/erreur de polygonisation déjà natives :58 cas,48 constructions/48 publications Engine/96 directions par OS,14 contrats et FFM/publication passent. Deux minima seuls changent ;défauts,ABI et binaires natifs conservés. [Bornes et limites](test/benchmarks/reports/java-ground-zero-bounds-20261024/README.md). Sorties Ground bornées :capacité exacte admise et écriture hors tampon du corridor partiel corrigée ;912 replays par OS,48 passages natifs/ports Windows/Linux,FFM/publication,mémoire,208 paires Recast et21 benchmarks qualifiés. Passages de portails/échantillons obligatoires et vrais refus conservés. [Cinq catégories et limites](test/benchmarks/reports/ground-straight-capacity-20261024/README.md). Trois bornes Ground identifiées alignées :angle strictement inférieur à90°,au moins deux points et capacité native de six sommets décrite au catalogue. 51 cas Java par OS,14 contrats,208 tests Python par OS,24 constructions/48 directions et48 vrais refus de budget FFM par OS qualifiés ;défauts,ABI et quatre binaires natifs conservés. [Contrats et limites](test/benchmarks/reports/ground-domain-bounds-20261024/README.md).
- Rasterisation verticale : encodage commun vérifié avant cast ; route fantôme
sur altitude non représentable corrigée, refus typés conservés jusqu'à Engine.
54 passages de contrats Windows/Linux, FFM/publication, mémoire ciblée, 208 paires
Recast et 21 benchmarks qualifiés ; préparation horizontale/clipping maintenant qualifiés dans le périmètre lié ci-dessus.
[Cinq catégories et limites](test/benchmarks/reports/ground-raster-encoding-20261024/README.md).
- Code Ground inutilisé : marquage/offset, filtre médian et ancien pipeline de couches privés retirés après découverte des consommateurs ; partition publique `layers` et érosion conservées. 1 285 lignes nettes en moins, 24 identifiants de timers et dix layouts privés préservés par OS ; contrats natifs/ports, FFM/publication et simulateur optionnel qualifiés. Sept candidats de duplication obsolètes retirés, sans nouveau scan global. [Périmètre et preuves](test/benchmarks/reports/ground-unused-kernels-20261024/README.md). Les trois anciennes entrées privées de fusion/copie de maillages sont également retirées après découverte :478 lignes nettes,deux unités et trois symboles privés ;426 objets SDK survivants par OS et21 exécutables de benchmark identiques,46 contrats/FFM/publication et mémoire qualifiés. [Retrait et limites](test/benchmarks/reports/ground-mesh-retirement-20261024/README.md).
- Capacités Ground : compteurs8 bits, index24 bits et connexions6 bits contrôlés sans cap global artificiel ; candidats incomplets refusés et ancien maillage conservé. Le workspace commun monotone/layers croît depuis les segments réellement rencontrés ; débordement mémoire de la référence reproduit puis corrigé. Contrats/FFM Windows/Linux, mémoire,208 paires Recast et21 benchmarks qualifiés dans leurs périmètres ; autres champs/algorithmes restent ouverts. [Contrats et limites](test/benchmarks/reports/ground-compact-capacity-20261024/README.md). Stockage commun qualifié :croissance/copie transactionnelles,échecs typés privés interceptés par les cinq frontières existantes,helper local retiré ;775 injections par OS,contrats/FFM,mémoire,208 paires Recast et21 benchmarks passent. [Preuves et limites](test/benchmarks/reports/ground-storage-contract-20261024/README.md). Coordonnées Ground :mesures exactes64 bits et préparation pure avant encodage16 bits ;boîtes BV non encodables orientées vers le visiteur flottant existant,bornes de détail partagées,sans agrandir la projection.46 contrats natifs/ports,FFM/publication,mémoire,208 paires Recast et21 benchmarks qualifiés dans leurs périmètres. [Cinq catégories et limites](test/benchmarks/reports/ground-mesh-coordinates-20261024/README.md).
- CBS/ownership :élargissements explicites,budgets à dépendances directes,contrat-test partagé et IndexedAdjacency qualifiés sans hausse de plafond. [Conversions](test/benchmarks/reports/cbs-explicit-widening-20261024/README.md), [Budgets](test/benchmarks/reports/cbs-budget-dependencies-20261024/README.md), [Déclarations](test/benchmarks/reports/cbs-contract-declarations-20261024/README.md), [Cycle de vie](test/benchmarks/reports/indexed-lifecycle-20261024/README.md).
- Propriétaires Engine :construction Navigator qualifiée ;instantané public et copie propriétaire du contrôleur conservés,deux étapes privées empruntées,stratégie partagée retenue/transférée/libérée. Trois sources agents et régression strictes propres,36 contrats et144 cas de réglages passent ;193 headers publics/symboles inchangés par OS,huit processus mémoire passent. Aucune identité binaire/gain CPU ni conformité Engine globale déduite. [Contrat et limites](test/benchmarks/reports/navigator-settings-borrow-20261024/README.md). Les trois dépendances Engine inutilisées sont retirées :84 sources C++ configurées passent la revue stricte Linux ;168 objets/deux archives natives identiques et24 contrats Windows/Linux conservés. [Dépendances et limites](test/benchmarks/reports/engine-include-dependencies-20261024/README.md).
- Transport C :dépendances directes et copies optionnelles qualifiées dans leurs périmètres ;82 unités C++ FFI et fixture d’action requalifiées par manifests,contrats historiques et FFM/publication par OS. [Dépendances](test/benchmarks/reports/ffi-include-dependencies-20261024/README.md), [Optionnels et limites](test/benchmarks/reports/optional-transport-contracts-20261024/README.md). Diagnostics CHECK et bornes des initialiseurs partagés,préfixes ABI réellement courts et assertions conservés. Les fixtures mémoire lèvent49 constats ciblés et une dépendance supplémentaire ;23 fichiers C/27 recettes qualifiés sous Linux/Clang après une réconciliation explicite,52 exécutions historiques,huit sondes négatives et22 passages mémoire. Bibliothèques de production identiques par OS pour ce lot ;aucune qualification globale C++/Java/Studio. [Contrats mémoire et limites](test/benchmarks/reports/c-fixture-memory-20261024/README.md), [Diagnostics](test/benchmarks/reports/c-check-diagnostics-20261024/README.md), [Initialiseurs](test/benchmarks/reports/c-cohort-initializers-20261024/README.md), [Préfixes](test/benchmarks/reports/c-segment-prefix-20261024/README.md). Le callback piloté passe maintenant le format du fichier entier et la revue stricte ;tokens/objet identiques et16 contrats conservés. [Preuve ciblée](test/benchmarks/reports/driven-callback-format-20261024/README.md).
- Fixture de capture :17 diagnostics levés,accès contrôlés,deux annotations locales motivées et cinq sondes négatives ;archives/ports C identiques,contrats par OS et Memcheck191 libérations. [Preuves et limites](test/benchmarks/reports/controller-capture-fixture-20261024/README.md).
- Studio :l’ancien constat cognitif31 du codec de formations est levé par les étapes propriétaires ;le catalogue de clés conserve ses corps. [Décomposition qualifiée](test/benchmarks/reports/formation-codec-stages-20261023/README.md), [Migration des clés](test/benchmarks/reports/string-contract-audit-20261023/README.md). Aucun scan global Studio déduit. Aucun ticket ni case supplémentaire clos.

Facilité de développement C++/Java demandée le21octobre : chaque tranche active
doit rapprocher le parcours public de ses contrats et services partagés, avec
points d'entrée nommés, propriété lisible et retour de validation reproductible.
La [pipeline globale multi-agent](docs/sdk_development.md#pipeline-globale-de-navigation-multi-agent)
donne l'ordre capture/admission, préparation individuelle, catalogue, coordination,
certification, publication atomique et exécution/observation. La composition de
groupe est la couche haute ; CBS implémente son contrat de stratégie. Étendre le
propriétaire de la décision puis ses transports, sans dispatch spécifique recopié
dans chaque consommateur. Priorité du22octobre : appliquer les cinq rôles du
[mandat de composition](CODE_REVIEW.md#composition-par-cinq-contrats) avant tout
nouveau lot fonctionnel. Correspondance aux propriétaires existants, régression
de l'invariant partagé, migration verticale bornée et suppression des anciens
chemins validés remplacent l'empilement de corrections dans les consommateurs.
Le raccordement de récupération Ground reste partiel. La dernière consigne
utilisateur impose maintenant une restructuration de production avant toute
fonctionnalité, mode/API ou optimisation algorithmique. Abstraction et
interchangeabilité concernent toutes les familles, avec commandes/événements
typés possédés ; les types valeurs gardent leurs contrats de données. Préserver
les travaux fonctionnels préparés séparément, puis extraire les propriétaires
communs en conservant exactement comportements, ordre et budgets existants.
Le premier témoin des deux routes Ground croisées et perturbées utilise les
propriétaires existants : dix configurations C++, treize contrats Windows et
FFM/publication, rejeu identique contre le SDK figé1.138 ; le rejeu Linux est qualifié dans le lot de catalogue commun ci-dessous.
[Cinq catégories et limites](test/benchmarks/reports/ground-composition-journey-20261022/README.md).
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
[Cinq catégories et limites](test/benchmarks/reports/reserved-traffic-owner-20261022/README.md).

Le remplacement Studio possède `CohortAttemptContext` dans le propriétaire de
publication existant : grant figé avant callback, autorité retenue, identité du
contrôle et trois portées de travail explicites. Les refus ne remboursent aucun
crédit ; une exception inconnue épuise le grant restant. Read-set et certificats
restent natifs, C/Java transportent leurs reçus ; commandes publiques indépendantes
distinctes, aucun plafond global caché. Entrée cognitive27→17, héritage5 et compte3.
Huit variantes adversariales passent avant/après,23 contrats/FFM/publication par OS
et revue stricte passent. Capacités composées et parcours complets sont maintenant qualifiés dans le lot
de composition ; la revue transversale reste ouverte.
[Contexte, preuves et limites](test/benchmarks/reports/cohort-attempt-context-20261022/README.md).

Les portes du protocole de composition sont qualifiées sur les contrats
existants :48 variations de capacités par port/OS depuis les opérations natives,
24 parcours Ground individuels/denses,84 arrivées et24 refus sans publication
par OS, huit perturbations typées et autorité conservée.51 contrats historiques
Windows/31Linux, puis13 finaux/FFM/publication et deux contrats de capsules par OS ;
12 étapes Clang courantes propres. La réconciliation des propriétaires alors signalés est désormais achevée
dans le lot de revue finale ci-dessous ; les obligations plus larges
ARCH-001/PLAN-001 restent ouvertes.
[Composition, preuves et limites](test/benchmarks/reports/composition-closure-20261022/README.md).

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
[Codec, cinq catégories et limites](test/benchmarks/reports/formation-codec-stages-20261023/README.md).
Le Runner compose maintenant les phases de frame dans son propriétaire :
faits privés pending/ready/refused, ports existants et publication conservés.
43 contrats Windows dont commandes GUI de cohorte,42 Linux et desktop
Windows passent ;2863 tokens de corps/contrat conservés et garde25 passant.
[Phases Runner, preuves et limites](test/benchmarks/reports/studio-frame-pipeline-20261023/README.md).
Les extractions de propriétaires identifiées et leur réconciliation finale
sont achevées dans ces périmètres. ARCH-001/PLAN-001 restent ouverts pour
leurs dettes globales et fonctionnelles ; aucune perfection universelle
ou progression des neuf grands Ground annoncée. [Revue finale](test/benchmarks/reports/architecture-migration-20261023/README.md).
L’objectif général remaining est repris le 23 octobre à la demande utilisateur : les deux dettes de typage identifiées sont qualifiées ; PLAN-001 reprend dans l’ordre convenu. Les lots architecturaux déjà qualifiés restent acquis.

Catalogue de clés Studio qualifié : 14 formats, 511 noms et 908 usages C++ ; 19 macros / 152 membres surveillés, rapport Python issu de la même déclaration. 18 contrats Windows / 17 Linux, 524 cas avant/après et 131 rapports historiques par OS conservent les sorties hors CPU ; Clang et Memcheck ciblés passent. Audit lexical daté de 3 120 fichiers, sans qualification globale des chaînes. La clé persistée des couches est maintenant indépendante du libellé UI, avec lecture des dix anciens schémas conservée. [Contrat et preuves](test/benchmarks/reports/studio-layer-identity-20261023/README.md). Les causes de `RunFailure` sont typées : 42 identités connues et codes externes inconnus conservés ; continuation par prédicat typé, tailles inchangées. 52 contrats Windows/51 Linux, 392 reçus avant/après par OS, 131 rapports par OS et Memcheck ciblé passent. [Contrat et preuves](test/benchmarks/reports/studio-failure-codes-20261023/README.md). Les politiques historiques omises restent à nommer/qualifier sans changer leurs défauts. [Catalogue, audit et limites](test/benchmarks/reports/string-contract-audit-20261023/README.md).
[Fitting, cinq catégories et limites](test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md). [Contrat Ground et limites](test/benchmarks/reports/ground-partition-owner-20261022/README.md).
[Propriétaires des modèles et limites](test/benchmarks/reports/motion-model-owners-20261022/README.md).



Le diagnostic précédent des huit alertes GCC13 est clos dans son périmètre,
avec crédits/résultats conservés et sans suppression : [preuve](test/benchmarks/reports/cbs-route-range-20261022/README.md).
La [matrice de qualification](docs/extensibility_audit.md#qualification-des-compositions)
nomme les acquis et lacunes ; les plafonds entre appels n'établissent pas un grant
global de travail. Différer les nouveaux algorithmes pendant cette
qualification. Le contexte de tentative conserve crédits et provenances ; la
publication interne et l'acquittement physique hôte ont leurs frontières propres.
Introduire un épisode synchrone uniquement pour un manque d'ownership reproduit.
Les trois parcours individuel/dense/perturbé précèdent toute généralisation.
[Cadrage livré et limites](test/benchmarks/reports/transactional-composition-20261022/README.md).
Premier lot : [carte de contribution](docs/sdk_development.md), catalogue
consultable et scopes composables dans un seul graphe CTest/Gradle ;
[qualification et limites](test/benchmarks/reports/sdk-development-20261021/README.md).
Le garde natif évite les sondages de racines sans objet pour les headers système :
9 894 classifications inchangées par OS, canonicalisations26 697→12 993,
sans nouveau cache ni exemption de frontière ; [cinq catégories](test/benchmarks/reports/sdk-include-resolution-20261021/README.md).
Les gardes partagent maintenant un inventaire limité à la configuration :
114 sous-racines/1 291 fichiers identiques par OS, 237→15 expressions
récursives surveillées. Ajouts/suppressions restent observés au build ; chemins
extérieurs, motifs et liens conservent le glob natif. [Mesures et limites](test/benchmarks/reports/source-inventory-20261022/README.md).
Les coûts Git/métadonnées WSL et la construction des entrées restent distincts.
Les consommateurs de cohorte utilisent une construction nommée : agrégats C++20
et builder Java avec présence requise, validation/copie canonique et constructeur
compatible. 17 contrats/FFM/publication par OS, six objets et deux SDK natifs
identiques, revue stricte de trois unités passent ; [périmètre](test/benchmarks/reports/cohort-named-inputs-20261021/README.md).
Le retour `stationary-cohort-core` isole les cinq propriétaires natifs, y compris
le propriétaire public et le port C11 ; `bindings` ajoute Java/FFM/publication.
Un préfixe impossible réutilisable exclut désormais son sous-arbre dans le noyau
partagé, sans cache de refus retenu ni algorithme Java. Les grands essais à un
ordre restent refusés ; distinguer dépendance spatiale, quota d'ordres et quota
physique avant de choisir une extension. [Preuves et limites](test/benchmarks/reports/rested-routability-20261022/README.md).
Le diagnostic partagé d'admission initiale est maintenant une valeur C++/C/Java
en ABI 1.138, produite par le certificat existant et conservée sans préparation
retenue sur refus. Aux trois véritables frontières de récupération, les tubes
sont déjà incompatibles avant recherche ; l'action suivante porte donc sur
la progression couplée avant contact, sous permission explicite. L'essai
d'enveloppe d'avoidance est exclu après perte de terminaux et d'événements sur
les trois ordres. Le raffinement des propositions partage désormais son
noyau avec la matérialisation Ground retenue : portions dirigées déjà capturées,
contrôles et quotas conservés, aucun autre solveur. Les catalogues atteignent
la prévision des alternatives puis le plafond commun de points. L'acquisition
prépare désormais les bases complètes avant les alternatives ; seul l'épuisement
prouvé des points peut arrêter ces dernières normalement. Reçu C++/C/Java/Studio,
qualité sur le catalogue fourni, aucun remboursement/relance implicite.
[Correction et limites](test/benchmarks/reports/catalog-base-cohort-20261023/README.md). Les neuf grands refus Ground restent ouverts. [Qualification et limites](test/benchmarks/reports/retained-waypoint-refinement-20261022/README.md). Les graphes nominaux acycliques
et un budget de recherche plus grand ne corrigent pas cette précondition. [Preuves et limites](test/benchmarks/reports/cohort-spatial-dependencies-20261022/README.md).
La composition de récupération Ground reste ouverte ; cette ergonomie ne clôt
aucune exigence de progression.

Cycle de vie du contrôleur séparé sous son contrat existant : sept méthodes déplacées, 15 corps conservés ; garde CMake de 600 lignes rétabli sans exception. Validation/commandes restent dans le noyau ; aucun détour géométrique livré par cette extraction. [Cycle de vie et garde CMake](test/benchmarks/reports/controller-lifecycle-build-20261018/README.md).

Qualification de tous les tests Studio du15octobre :110/110 enregistrés et24scènes Windows GCC13 Release,plus baseline164 ; aucun échec/skip ni délai modifié,desktop compilé, sans session GUI interactive. [Quatre catégories](test/benchmarks/reports/studio-reservation-timing-20261015/README.md). Ce passage complet précède le lot courant ciblé77/13Studio ; les nouvelles mesures natives sont détaillées ci-dessous.

Le port Java CBS et ses consommateurs possèdent leurs entrées explicites dans
la carte des packages ; les dépendances inverses restent refusées. Le transport
partagé garde la durée de vie du ledger et ne recopie aucun algorithme natif.
[Garde et qualification](test/benchmarks/reports/java-cbs-transport-20261009/README.md).
Préparation Java : les deux dépendances partagées de `motion.schedule` sont déclarées, sans cycle ni retour autorisé ; 14 contrats et audits passent. [Preuve ciblée](test/benchmarks/reports/java-preparation-ownership-20261020/README.md).

Le launcher Studio doit produire son exécutable avec les warnings stricts du
toolchain configuré. Les invariants d’accès emprunté sont explicites, la
publication reste sur le propriétaire et les clés du graphe conservent leur
ordre canonique. Les contrats publics et stratégies natives restent partagés ;
la restauration Windows ne démontre pas SRP globale ni performance.
Les adaptateurs GUI des réglages natifs appartiennent aux panneaux ; les valeurs
de vue restent indépendantes du SDK et des backends. La garde des dépendances
reste stricte, y compris par transitivité ; anciens chemins retirés après
recompilation et contrôle de l'archive. Son résolveur réutilise les préfixes
d'un seul snapshot, suit les liens avant `..` et délègue leur résolution au
système ; aucune observation n'est réutilisée entre audits. Le garde Studio
repasse sous le même délai30s sur WSL, sans retirer de règle ni qualifier
toute l'architecture. [Preuves et limites](test/benchmarks/reports/studio-boundary-resolution-20261018/README.md).
[Frontière CBS qualifiée](test/benchmarks/reports/studio-cbs-panel-boundary-20261009/README.md).
[Qualification bornée](test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

`IScenePreparer` distingue erreur globale et refus d’acteur du rapport courant.
Un import valide reste éditable ; pas de prévision initiale sur rapport échoué
ni publication de continuation refusée. I/O, tâche, stratégie et publication
restent dans leurs propriétaires, sans branche de fixture ni nouvel algorithme.
[Régression et consommateurs](test/benchmarks/reports/studio-actor-import-20261005/README.md).

La demande du 2 octobre place la migration des identités vers RGN avant la
reprise de PLAN-001. Elle porte sur les contrats et tous leurs consommateurs,
sans modifier les modes ni les quotas. Les archives historiques restent lisibles ;
les captures et l’intégration Foxglove protégée restent intactes.
[Contrat et périmètre](docs/product_identity.md).

Les contrats publics précisent leur propriétaire, validation, unités et ownership.
Les setters enregistrent une configuration ;les consommateurs la valident. Les
points d'entrée de compatibilité ne dupliquent pas le framework ;les identités
protocolaires restent fixes. Garde documentaire182/15 et36 flux C++20/macros
identiques, sans qualification statique globale ni changement comportemental.
[Périmètre validé](test/benchmarks/reports/public-header-contracts-20261007/README.md).

Travail seul sur `main`, une unité validée par commit. La consigne du22octobre
rétablit la restructuration architecturale avant toute nouvelle fonctionnalité.
Après qualification de ce chantier, reprendre PLAN-001 dans l'ordre congestion/
réservations, incrémental/champs, formations/CBS, GPU. Ne pas rouvrir une équipe.

Objectif demandé le17octobre, repris le23octobre à la demande utilisateur :
conclure `remaining.md` par unités
cohérentes validées, avec commits sur `main` et pushes réguliers. Une case ne
se ferme que sur son contrat et ses preuves ; une hypothèse rejetée reste
documentée sans devenir un correctif livré. Conserver l’ordre des chantiers,
les paramètres utilisateur, les anciens consommateurs et les limites acceptées.

La projection géométrique du suivi est commune, indépendante de l'acceptation
finale : le rayon ne sélectionne plus une projection grossière. Les deux corpus
Recast et l'escalier transformé passent aux quotas conservés, ainsi que 375/375
fonctionnels Linux et Java FFM/publication. La prévision physique reste commune
aux modes optimisés : la courbure géométrique ne certifie pas la réponse filtrée.
Les 21 contrats de benchmark séparés passent ; les mesures comparées et refus
temporels historiques restent ouverts. Les contacts, mutations et modèles
physiques exigent encore leurs contrats propres. La migration
fige les identités numériques intégrées ; le hash des noms applicatifs reste inchangé.
[Qualification et limites](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).

La validation des autres cartes Studio utilise le même runner et les oracles
existants. Le témoin natif de conflit est conservé pour l'admission commune des
affectations configurées, sans recopier CBS ni masquer les erreurs de capacité.
Douze scènes coordonnées passent ; huit grands graphes fins Volume restent
refusés au quota. Un mode ordinaire explicitement choisi ne qualifie pas la
capacité du graphe fin. [Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

La sélection CBS physique est composée explicitement derrière un concept
statique : aucune allocation de callback ou dispatch virtuel dans le choix.
L'admission des bornes racine/enfants est commune ; le moteur ne connaît que
les contrats de domaine et de sélection. MAPF topologique conserve ses propres
sémantiques. Moteur 39 → 22 ; la préparation se découpe par phases sous le
contrat de transaction existant, sans changer les budgets.
La préparation compose des contrats de valeur : fenêtre/horizon (3/13),
étendue/leases de sortie (5/5), scratch possédé/copie standard (3/1/4) et
certificat des extrémités fixes (12). Le contrôle d'occupation dépend du concept
`CbsOccupancyOracle` : parcours physique (8) et diagnostic consommateur (3)
distincts, callbacks/vues empruntés, aucune allocation supplémentaire.
La capacité retenue est une valeur PMR non copiable : identités possédées,
comptage des tiers/caps partagé, calcul 6 ; snapshot et verrou restent empruntés.
La capture des indices possède conteneurs/bornes PMR mais emprunte les points ;
ordre, identités et charges du builder partagé conservés, calcul 6.
Les contacts des paires séparent géométrie, premier contact/témoin sous contrats,
diagnostic (1) et enrichissement positif (2), sans copie du kernel continu.
L'admission des départs est un service sous contrats ordinaire/route imposée,
acceptation injectée et kernel partagé (10). Le repos physique est partagé avec
le mode prioritaire sans modifier son admission collective.
Travail, arrivée physique et capacité des nœuds satisfont des contrats
consommés par le contexte commun ; services synchrones sans allocation, ordre
configuré/appelant/hôte/quota conservé, aucune copie de l’algorithme.
La composition mémoire stable possède ledger local, propriétaire partagé et
ressources ; le pic PMR appartient au framework, sans dépendance métier.
Complexité de préparation 125 → 11.
Scratch et leases restent vivants jusqu'au contrôle final ; la publication
reste dans l'orchestrateur existant. Un certificat de buts fixes n'impose pas
ces buts aux catalogues à région variable et ne certifie pas les mouvements.
A11 est intégré dans ce périmètre ; ARCH-001 et l’audit transversal restent ouverts.
[Composition mémoire et caractérisation](test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
Le retour optional du mode prioritaire conserve directement son type ; ce
correctif LINT-002 ne change ni stratégie ni ordre de validation. Son code
généré diffère ; contrats, catalogues et comparatif sont rejoués séparément.
[Preuve locale](test/benchmarks/reports/prepared-optional-return-20261003/README.md).
[Services de paires](test/benchmarks/reports/cbs-pair-contact-20261003/README.md).
[Capacité retenue](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Capture des indices](test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Occupation et diagnostics](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Extrémités fixes](test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Matérialisation](test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Admission de sortie](test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Sources et critères CBS](docs/cbs_scalability.md) : les dix profils attribuent
toutes les charges, avec quatre originaux et six variantes reproduits sans
instrumentation. Matching disjoint et deux sélecteurs d’impact sont rejetés :
aucun 24 résolu, surcoût ou nouveau refus à 12. Les comptes ne mesurent pas le temps
CPU ; aucun gain ni progrès des huit cas à 24 annoncé.
[Mesures retenues](test/benchmarks/reports/cbs-work-profile-20261003/README.md).
[Essais et contrats finis](test/benchmarks/reports/cbs-impact-experiments-20261003/README.md).
[Phase temporelle](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Décision et preuves](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
Les replays Studio Volume coûteux s'exécutent seuls dans CTest, tout en
conservant les autres workers du scope : ressources de validation explicites,
sans augmenter les timeouts ni réduire la charge. `coordination-maps` passe
6/6 à deux workers ; [preuve](test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
Les limites de ressources des comparatifs sont décimales exactes ; l'égalité
fonctionnelle conserve le texte brut, les politiques de timing restent
séparées. [Contrat de précision](test/benchmarks/reports/resource-integer-guard-20261003/README.md).

Les anciens lots sont rejoués sur b89937cf : 400/400 CTest Linux x86_64
(379 fonctionnels, 21 benchmarks), outillage et Java/publication locale passent.
Les 396 anciens tests et leurs timeouts sont conservés. Les quatre catalogues
archivés vérifient deux arrivées à 12 et deux refus à 24 ; l'objet CBS antérieur
aux captures reproduit exactement les métriques actuelles. Les écarts face à
Windows ARM64 et la cause des anomalies d'horloge restent sous REG-002 ; aucune
conformité architecturale globale déduite des passes.
[Qualification datée b89937cf](test/benchmarks/reports/historical-replay-20261003/README.md).

Les adaptations des régions d’arrivée réservées et réactives partagent le
contrat natif `motion/control/arrival/controller.h` et son implémentation propriétaire ;
aucun header de feature ajouté à plat parmi les primitives du contrôle.
[Propriété vérifiée](test/benchmarks/reports/arrival-controller-package-20261017/README.md).

Guidance stationnaire composée dans Studio sous permission distincte, désactivée par défaut : contrats privés de sélection et de préparation, terrain/corps retenus, quota de préparation et publication atomique partagés. 84 replays Windows et 12 rôles Linux ; mode1 original40→64 fins observées, inversé33→44, rotation25→44 ; événements et verdicts failed conservés. 48 variantes, neuf refus généraux, douze refus de coûts/direction et quatre révocations finales ; neuf contrats finaux sur chaque plateforme, GCC/Clang et sanitaires partiels passent. Les 21 anciens contrats de benchmark passent sur des exécutables identiques au parent reconstruit aux mêmes options. Aucun gain CPU, pic RSS ou progrès universel revendiqué. [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md) ABI1.131/561 exports ; capacité de sortie issue du registre natif. Passages étroits du proposant stationnaire sous contrat commun : coins puis sorties de paires après noPath, quotas cumulés et graphes libérés séquentiellement. 72 variantes nouvelles et 216 détours, 144 cas C/Java identiques sur Windows/Linux ; 57 contrats puis 15 finaux par plateforme, FFM/publication, revue stricte et sanitaires partiels. Douze grands replays sûrs : mode9 tourné26→40 fins observées,24 non terminés ; cinq autres configurations identiques. 72 anciens rejeux identiques ;21 exécutables de benchmarks identiques, preuves réutilisées par identité. Checkpoint du cas amélioré99 612→250 024octets, sans gain CPU ni pic RSS revendiqué. [Passages, cinq catégories et limites](test/benchmarks/reports/stationary-narrow-passages-20261018/README.md). [Sortie admise héritée](test/benchmarks/reports/stationary-owned-output-20261018/README.md) Le proposant natif reste partagé C++/C/Java ; les coûts/états cinématiques non représentés sont refusés avant freinage. Le quota géométrique couvre proposition et fitting par plan ; le support installé est sans recherche et borné par les corps retenus. Ledgers par propriétaire et destruction après les swaps, sans plafond global de scène.

Point de reprise PLAN-001 au 20 octobre : CBS borné livré dans le
[périmètre accepté](docs/cbs_delivery_scope.md), modes exacts et refus conservés.
Après le chantier architectural prioritaire du22octobre : congestion/
réservations Ground, puis incrémental/fields, formations et GPU. Les neuf grands refus locaux restent ouverts.

La guidance stationnaire compose trois familles natives derrière le même
collecteur de propositions, certificat géométrique et routeur incrémental : coins,
passages entre paires, tangentes d'extrémités isolées. Chaque implémentation reste
dans son fichier ; la composition centrale porte phases et cardinalités utilisées
par C++/C/Java. L'ajout de sommets conserve les anciennes arêtes et ne renouvelle
ni compteurs ni ledger. [Extrémités, cinq catégories et limites](test/benchmarks/reports/ground-endpoint-visibility-20261019/README.md).

Les 50propositions spatiales sont admises. Prévoir la commande nominale certifiée
puis le même suivi réactif corrige quatre refus isolés : 47 fins/50 contre 43, sans
perte. Le workspace réutilise un préfixe seulement dans un rollout synchrone isolé,
avec route/mode/pas constants, support stable et état attendu bit à bit. Stockage
O(1), travail O(S+N) sur préfixes réutilisables au lieu de O(SN), pire cas O(SN)
sous invalidations ; aucun cache par agent ni remboursement des callbacks.
Le visiteur ULP garde ordre/coordonnées/certificats et réduit le calcul des voisins
par axe :−55,91 % IR sur un même refus, sans verdict CPU global.

56 contrats finaux et Java/publication passent par plateforme ; 149 rapports
historiques passent leur revue contractuelle,24 différences d’identité retenues.
35 rejeux référence/candidat par plateforme après extraction d’identité conservent
les faits hors CPU et 192 arrivées bornées. Les 21 entrées de benchmark utilisent
le SDK complet ; deux modifiées passent leurs comparatifs,19 identiques gardent
leurs preuves. [Cinq catégories et limites](test/benchmarks/reports/ground-prediction-gate-20261020/README.md).

Les trois états terminaux encore refusés imposent un contact au pas suivant sous
leur jerk/intégrateur capturés. Les traces montrent que l’anticipation est déjà
active ; ni ajouter un contrôle, ni généraliser le plafond de courbure ne règle
ces cas sans autre échec. Trois prototypes privés sont écartés sur timeout,
régression ou absence de gain. La campagne supplémentaire de 23 variantes confirme
qu’aucun remplacement global testé ne conserve le corpus : le freinage termine 50/50 mais perd
Recast. Un témoin hors ligne choisit 47 résultats du suivi livré et trois du
freinage ; 50 fins et Recast 1799/1800, sans modification des paramètres.
[Preuves et limitations d’intégration](test/benchmarks/reports/ground-stoppable-preview-20261020/README.md).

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
[Cinq catégories et limites](test/benchmarks/reports/movement-preparation-20261020/README.md).

L’admission de guidance compare désormais la position à sa sous-région assignée, sans élargir la destination ni fabriquer une arrivée. Douze variantes rouge/vert couvrent échelle, rotation et ordre ; la validation isolée conserve les anciens contrats et corpus externes. Les grands refus Ground restent ouverts. [Admission et limites](test/benchmarks/reports/studio-assigned-subset-20261020/README.md).

Préparation ordonnée Studio optionnelle conservée sous son contrat de permission,
persistance et publication atomique. Le filtre géométrique partagé ajoute une preuve
projetée stricte, sans changer rayon, réserve, quota ni défaut : 30 000 paires
arithmétiques, 288 variantes natives, 47 contrats par plateforme et FFM/publication ;
288 configurations C/Java par OS, dont 72 nouvelles concordantes sur les quatre ports.
Les 12 grands replays conservent les réussites individuelles et passent leur audit
physique : le cas avant passe de 49 à 61 états terminaux, toujours 26 arrivées. Les 21
binaires de benchmark restent identiques et leurs 21 contrats absolus passent. Memcheck
mathématique et trois propriétaires Clang passent ; aucune qualification globale.
[Cinq catégories et limites](test/benchmarks/reports/stationary-projected-bound-20261020/README.md). Le [contrat Studio optionnel](test/benchmarks/reports/studio-movement-preparation-20261020/README.md) conserve ses refus initiaux.

Diagnostic de cohorte : quinze prévisions terminent séparément au repos initial, mais
quinze paires mobiles s’intersectent. À 60 s, les trois prévisions restantes terminent
seules ; deux se croisent et la troisième coupe quatre nouvelles occupations garées. Le
CBS natif refuse les tubes élargis déjà superposés au départ avec la marge demandée ;
aucun budget ou rayon n’est modifié.
[Cinq catégories et limites](test/benchmarks/reports/ground-live-cohort-20261020/README.md).

Le noyau LPA*/D* Lite partage un contrat statique de vue de graphe ; l’adaptateur
matérialisé conserve les corps, ordres et quotas historiques. Les 25 contrats par
plateforme, FFM/publication, Clang, ASan/UBSan et Memcheck passent ; 21 benchmarks
passent, dont 14 binaires identiques et sept comparatifs avec contrôles stables.
Le prototype implicite utilise directement ce noyau et conserve son résultat
incomplet ; aucune réparation collective livrée ni case nouvellement close.
[Cinq catégories et limites](test/benchmarks/reports/incremental-graph-port-20261020/README.md).

Le premier raffinement adaptatif reste rejeté après perte d’une fin observée
(61→60) ; son [contre-exemple exact](test/benchmarks/reports/curve-adaptive-certificate-20261020/README.md)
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
[Cinq catégories et limites](test/benchmarks/reports/curve-incumbent-certificate-20261020/README.md).

La composition sérielle privée fournit trois fins conditionnelles dans trois des
six ordres sans relance : 2 016 paires au repos et 63 819 intervalles mobile/attente
vérifiés exactement, 5 278/8 192 crédits, fin virtuelle à 54,13 s. Les trois autres
ordres gardent un refus ; les réussir nécessitait des relances non autorisées par
le contrat actuel. L’essai dépend du SDK expérimental gelé, pas du HEAD livré ;
aucune publication/exécution collective ni admission mémoire globale qualifiée.
[Ordres, audit de tous les corps et limites](test/benchmarks/reports/ground-serial-feasibility-20261020/README.md).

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
[Cinq catégories, rejet mémoire et limites](test/benchmarks/reports/curve-repaired-certificate-20261020/README.md).
Le fitting et sa réparation sont désormais séparés et qualifiés dans le
[lot propriétaire actuel](test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md) ; la revue globale reste ouverte.
La préparation privée compacte les positions consécutives exactement égales après
le callback, avant tangentes et certificat, dans ce même propriétaire. Source et
quotas bruts restent intacts ; aucune soudure par epsilon, visite non adjacente
retirée ou nouvelle couche. Une proposition sans mouvement refuse explicitement.
[Qualification ciblée et limites de continuité](test/benchmarks/reports/trajectory-knot-continuity-20261026/README.md).
Le sampler commun conserve les intervalles d’arc positifs et les dérivées non
nulles à petite échelle ; il partage les mêmes calculs de position et de direction,
avec hypot double seulement hors de la plage ordinaire de norme carrée. Source,
certificat et autorité restent immuables ; aucun epsilon métier ajouté.
[Spans positifs, coût ciblé et limites](test/benchmarks/reports/trajectory-small-span-20261027/README.md).
L'admission continue du follower refuse les frontières sémantiques non découpées
avant de toucher son source/curseur ; contrôleur C++ et port C partagent ce garde.
Le plan et Engine gardent l'ordre des actions et leur acquittement hôte. Les
croisements et retours proches partagent maintenant le même kernel de projection
de la branche courante, y compris pour décider la portée de prévisualisation.
Une continuation projetée près de son extrémité garde sa portée ; une cible
revenant dans son intérieur est bornée, sous la tolérance waypoint publique.
O((Q+S) log A) lectures, O(1) mémoire, sans nouvelle couche ou réglage caché.
256 parcours complets par OS, observations corrigées, quatre contrats directs
C++/C par OS, revue/mémoire et seul comparatif navigation-engine qualifient la
case native du curseur. La préparation numérique commune conserve maintenant les intersections minces
avec un seul inset borné géométriquement ; même projecteur, même budget et même
certificat strict. [Qualification ciblée](test/benchmarks/reports/velocity-lens-20261027/README.md) :
108 variantes permanentes, 16 parcours avec deux arrêts/reprises chacun et
cinq contrats directs par OS ; cinq revues, mémoire et deux comparatifs passent.
Ancienne sonde brute contrôlée : 59/64→64/64 arrivées cinématiquement valides
par OS, sans qualification du monde. Le [look-ahead physique de span retenu stable](test/benchmarks/reports/physical-lookahead-20261027/README.md)
est qualifié par 384 parcours/768 cycles arrêt-reprise par OS : quatre familles,
trois échelles, deux sens/repères/portées/vitesses/cadences. Le constructeur
couplé de contraintes remplace l'ancien helper métrique, sous la même borne
de 729 candidats et le certificat strict inchangé. 216 variantes numériques,
cinq consommateurs directs/quatre familles par OS, cinq revues, mémoire et deux
comparatifs passent ; 64/64 trajectoires brutes restent valides. Actions/mutations,
lifecycle multi-providers et jerk continu restent ouverts. La [règle d'approche
du producteur](test/benchmarks/reports/tracking-approach-contract-20261027/README.md) est extraite à comportement conservé : 384 variantes,
deux contrats directs et 64 parcours/17 922 commandes identiques avant/après
par OS ; revue/mémoire et deux comparatifs passent. Le [producteur courbe](test/benchmarks/reports/curve-tracking-owner-20261027/README.md)
est extrait vers le suivi, avec paramètres restreints : 192 variantes/trois
familles et deux contrats directs par OS, mêmes calculs/commandes avant/après,
revue/mémoire et comparatifs ciblés. L'[approche ancrée](test/benchmarks/reports/discrete-approach-boundary-20261027/README.md) corrige
maintenant la cible mobile : 216 variantes/deux frontières, 576 nouveaux parcours
physiques/96 anciens discrets par OS ; trois contrats directs, quatre revues,
mémoire et trois comparatifs passent. Croisière 0,5→2 m/s, 398→145 pas sur 6 m.
La [frontière retenue](test/benchmarks/reports/retained-approach-frontier-20261027/README.md) corrige ces deux blocages :
4/4 arrivées Recast par OS à 832/5 082 pas, quatre contrats directs par OS,
96 variantes et deux rollbacks. 64 parcours/512 observations Linux identiques
hors tailles C++ dans ce lot daté. Le [contrat d'arrêt](test/benchmarks/reports/braking-response-lattice-20261027/README.md)
corrige les six maintiens restants : 24/24 arrivées Ground et 8/8 Recast par OS,
deux politiques, 216 variantes d'arrêt et sept contrats directs par OS. Revue,
mémoire, profil ciblé et deux comparatifs passent ; troisième ELF identique.
64 parcours/512 observations Linux entièrement identiques. La [réponse terminale à état complet](test/benchmarks/reports/terminal-response-20261027/README.md) qualifie les enveloppes natives : 18/18 arrivées rapides au repos au plafond original, 216 variantes permanentes et dix contrats directs par OS. Les 64 parcours historiques et huit Recast par OS terminent ; extractions sans changement du flux, limites/budgets/ABI conservés. Actions/mutations, contacts, jonctions et jerk continu restent ouverts. Le [préfixe courbe couvert](test/benchmarks/reports/curve-prefix-capture-20261027/README.md) corrige la stagnation sans consommer une branche extérieure : 96 variantes de certificat et 144 parcours au repos par OS ; les 12 entrées originales terminent en 72–73 pas. Neuf consommateurs directs, Dungeon et Undulating walk passent ; deux anciens replans sont récupérés, soit 14 arrivées/32 départs walk avec les 18 refus initiaux conservés. Le refus de recherche Undulating links avec politique identité a ensuite été isolé sans mouvement. L'[échec antérieur et les essais rejetés](test/benchmarks/reports/reserved-corpus-20261027/README.md) restent conservés. Le [propriétaire bidirectionnel](test/benchmarks/reports/bidirectional-owner-20261027/README.md) est maintenant extrait à comportement conservé : complexité 128→sous 25, quatre contrats directs par OS, mémoire et comparatifs ciblés passent. Le [guidage avant la première route complète](test/benchmarks/reports/route-feasible-first-20261027/README.md) est maintenant corrigé sous le même quota total : 108 chaînes, 108 refus de quota insuffisant et 108 sens inverses, 576 comparaisons indépendantes ; sept contrats ciblés par OS, dont les trois Recast, passent. Links termine sous 600 s inchangées. Les entrées courantes comptent 60/96 arrivées et 36 refus physiques initiaux par OS ; leurs poses correspondent au producteur historique commité ; la reproduction intégrale du rapport reste ouverte. Revue des deux fichiers, mémoire et comparatif de la branche concernée passent ; seul l’objet bidirectionnel change. La [reconstruction historique](test/benchmarks/reports/historical-reserved-20261028/README.md) retrouve les 96 mêmes entrées que les fixtures qualifiées ; reproduction intégrale toujours refusée pour dix écarts de points et sept empreintes absentes des 413 blobs examinés. Le [contrat de récupération après notification](test/benchmarks/reports/terminal-ground-invalidation-20261028/README.md) empêche une ancienne route terminale de renouveler une tentative. 480 situations Ground/OS, cinq catégories par adaptateur, notifications avant/après le refus et états physiques conservés ; huit parcours modèle ajoutés, 18 au total et 14 arrivées après récupération explicite. Neuf seuls CTests/OS et neuf revues strictes passent ; les refus cognitifs hérités `replace` 30 et `replay` 66 restent identiques à la base et ouverts sous ARCH-001. Le plafond de source 600 est rétabli par déplacement de la projection pure vers le convertisseur de trames existant, sans nouveau fichier de production. Les [matrices de publication antérieures](test/benchmarks/reports/ground-owned-landing-20261028/README.md) restent sélectionnées. [Port C/Java ABI 1.140](test/benchmarks/reports/ground-replacement-ports-20261028/README.md) qualifié pour la primitive : cinq catégories/60 variantes par port et OS, anciens offsets et consommateur conservés, six seuls CTests et main Java sélectionné par OS. Les deux archives C++ natives sont identiques à la base. Les [matrices composées C/Java](test/benchmarks/reports/ground-action-ports-20261028/README.md) sont maintenant qualifiées : 144 publications/240 cas terminaux et 120 parcours historiques par port/OS ; trois seuls CTests et main Java ciblé par OS, bibliothèques C++/C identiques. La [fraîcheur des reprises Studio](test/benchmarks/reports/studio-continuation-validity-20261028/README.md) est corrigée dans le propriétaire partagé et les deux admissions : 55 mutations de champs/quatre parcours d’action par OS, cinq seuls contrats Windows/quatre Linux et quatre parcours applicatifs Windows. La source du job reste indépendante du préparateur ; noyau/ABI natifs inchangés. Les six [réglages d’action Studio](test/benchmarks/reports/studio-action-settings-20261028/README.md) ont leur propriétaire acteur, défauts du schéma, panneau et codec 11/lecture 10 ; tolérance/vitesse du contrôleur transmises sans clamp/plancher cachés. Enveloppes et catalogue privés séparés, courbe et autorité natives conservées. Neuf seuls contrats Windows/huit Linux, quatre parcours historiques par OS, 1 709 points des guides et bibliothèques natifs identiques. Refus de budget typés avec source conservée ; trois fonctions cognitives restent ouvertes, mémoire complète inconclusive sur instruction Jolt non reconnue. La [projection des accès et défauts de capacités](test/benchmarks/reports/studio-action-access-20261028/README.md) possède maintenant sa permission explicite dans l’acteur, distincte de l’incertitude native ; calcul pur de distance en double, requête via INavigationProvider et corps contrôlé séparément. Sept choix d’action, neuf défauts numériques sous schéma,12 avec11/10 lus ; huit arrivées d’action/deux marches par OS et trois obstacles refusés. Le test initial erroné est conservé, puis seul le contrat corrigé/enrichi rejoué ; mémoire du codec propre. Suite : contacts/mutations physiques/corps/modèles, autres préréglages et contextes interopérations ; physique cinématique non simulée toujours explicite. Les [six conversions exactes](test/benchmarks/reports/kinematic-widening-20261027/README.md) sont explicites ; le scan spécialisé de la fixture passe, deux contrats directs par OS
et SDK identiques au bit près. Les autres dettes cognitives restent ouvertes.
Aucune qualification globale de progression ou physique hôte ; 127/222 cases cochées,
95 ouvertes ; aucun ticket global clos. [Contrat du curseur](test/benchmarks/reports/crossed-journeys-20261027/README.md).
Les [preuves de la fenêtre large](test/benchmarks/reports/ordered-trajectory-window-20261027/README.md)
et leurs essais rejetés restent datés, sans les transformer en qualification globale.
[Admission initiale et refus conservés](test/benchmarks/reports/ordered-cursor-admission-20261027/README.md).
Le comparateur de cohorte sépare le garde d'identité des scènes et le contrat
pur d'observation : CLI strict conservé, horloges/cohortes et réussites
individuelles protégées, 27 tests Python passants. Toute comparaison entre
politiques exige une preuve indépendante des différences autorisées ; aucune
qualification native ou collective par cette extraction.
[Contrat et limites](test/benchmarks/reports/ground-cohort-comparison-20261020/README.md).
La visibilité différée reste un choix explicite C++/C/Java/Studio, derrière le
noyau partagé, avec défaut matérialisé conservé ; [périmètre livré](test/benchmarks/reports/ground-deferred-visibility-20261020/README.md).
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
globale qualifiée. Aucune case close. [Cinq catégories et limites](test/benchmarks/reports/reservation-wait-geometry-20261020/README.md).
Continuation possédée des mouvements déjà réservés livrée C++/C/Java, ABI1.136 :
captures indépendantes, observations complètes et frame atomique, contrôles et
échéance conservés. Douze variantes et sept horloges, 42 contrats/FFM/publication
par OS et onze contrôles natifs finaux ; revue Clang et sanitaires partiels,
Memcheck et 21 benchmarks passent dans ce périmètre. Le témoin Windows/Linux
conserve trois fins au repos, 1 029 frames et 29 984 octets retenus puis libérés ;
ordre privé et hôte exact, aucune publication dans les acteurs Studio qualifiée.
[Cinq catégories et limites](test/benchmarks/reports/movement-continuation-20261021/README.md).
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
[Publication corporelle, cinq catégories et limites](test/benchmarks/reports/studio-actor-frame-20261021/README.md).
La continuation native est raccordée aux acteurs Studio sous permission explicite :
routes indépendantes déjà réservées, observations/horloge exactes, attentes,
révocation et ledger/échéance cumulatifs. Le module d'adaptation dépend des contrats
d'acteur et du SDK ; le Runner compose la publication physique partagée. Capture,
autorisation native et acquittement hôte restent distincts, sans second contrôleur.
[Contrat et limites](docs/studio_reserved_execution.md).
Qualification : 35 contrats Linux ; Windows 34/35 puis neuf contrôles ciblés
après réparation du garde, FFM/publication par OS. Douze variantes d’états, six
replays Ground et Volume avec membre fixe ; dix unités Clang/tidy, sanitaires
partiels et deux consommateurs Memcheck sans erreur/fuite. Les 21 clients de
benchmark sont identiques aux références qualifiées ; profil réel 148 échantillons
sans perte/cadre inconnu, aucun gain CPU revendiqué.
[Cinq catégories et limites](test/benchmarks/reports/studio-reserved-execution-20261021/README.md).
Le support géométrique de préparation est partagé dans le module natif guidance,
derrière les deux contrats de terrain existants ; ancienne implémentation Studio
supprimée, déplacement mécanique et 37 contrats/FFM par OS.
[Périmètre de l’extraction](test/benchmarks/reports/native-guidance-support-20261021/README.md).
Le noyau de préparation ordonnée partage préfixes, contrôles et restitution,
derrière un port de domaine ; l’adaptateur prioritaire garde sa sémantique.
48 contrats puis 18 contrôles finaux/FFM par OS, 7 776 variantes concordantes
et 21 benchmarks passent ; quatre replays réussis et deux refus initiaux conservés.
[Contrat, cinq catégories et limites](test/benchmarks/reports/cohort-preparation-contract-20261021/README.md).
Le producteur spatial conditionnel privé est qualifié : chaîne native partagée,
48 croisements et 48 occupations futures, contrôles tardifs et crédits cumulatifs ;
46 contrats puis 13 contrôles finaux/FFM par OS, cinq unités Clang et Memcheck
sans erreur/fuite. Les 21 benchmarks sont identiques à la référence et passent.
Le cas capturé termine trois prévisions à marge zéro explicite, 5 293/8 192 crédits ;
la marge demandée 0,05 reste refusée. Aucune récupération collective Studio livrée.
[Contrat et limites](test/benchmarks/reports/stationary-cohort-preparation-20261021/README.md).
Le certificat continu privé couvre les attentes et occupations finales sans copie
des prévisions ni scratch dynamique ; balayage partagé avec la table historique.
96 variantes et 4 096 comparaisons cartésiennes ; 78 contrats/FFM/publication par OS,
trois contrôles Windows finaux, quatre unités Clang et Memcheck sans erreur/fuite.
21 benchmarks passent, dont 20 binaires identiques et un comparatif contrôlé.
Le cas capturé conserve ses trois prévisions et son refus à marge 0,05 ;
67 938 contrôles sous grant diagnostique explicite. Neuf comparaisons historiques strictes passent, hors temps CPU.
[Contrat et limites](test/benchmarks/reports/stationary-continuous-certificate-20261021/README.md).
Capture propriétaire et grant C++/C/Java qualifiés, ABI1.137 : 192 variantes
C++, 96 C/96 Java par OS, 80 contrats/FFM/publication par plateforme et quatre
contrôles Windows finaux ; cinq unités Clang, Memcheck et 21 benchmarks
identiques passent. Neuf comparaisons historiques conservent les faits hors
CPU ; profil 1 536 échantillons sans perte/pile inconnue. Le témoin public
conserve trois prévisions conditionnelles à 5 293/8 192 pas, 70 018 contrôles
cumulés et le refus initial à marge 0,05, sans publication collective Studio.
[Cinq catégories et limites](test/benchmarks/reports/stationary-cohort-owner-20261021/README.md). Initialisation C++ sans accolades sécurisée : les plafonds requis restent non accordés ; sept omissions, 13 contrats et FFM par OS, Clang et Memcheck passent. [Correctif et limites](test/benchmarks/reports/stationary-cohort-grant-init-20261021/README.md). Capture d’exécution avant installation dans les acteurs qualifiée : 24 replays, onze refus, 35 contrats/FFM par OS et trois contrôles finaux par OS ; ancien client conservé, revue et Memcheck ciblés passent. [Cinq catégories et limites](test/benchmarks/reports/studio-prepared-continuation-20261021/README.md). Départs natifs sériels alignés sur la grille physique commune : 18 configurations rouge/vert, 13 contrats et FFM par OS, revue ciblée et Memcheck (17 942 allocations libérées) ; 21 binaires de benchmark identiques passent leurs contrats absolus sans changement de seuil. [Correctif temporel et limites](test/benchmarks/reports/cohort-departure-grid-20261021/README.md). Transaction collective Runner qualifiée sous appel C++ explicite : préparation native, table privée, capture avant installation et unique exécuteur ; douze variantes, sept refus tardifs, quatre caps mémoire et quatre arrivées Recast par suite sous les deux modes ordinaires. 38 contrats Linux passent ; 37/38 Windows puis frontière réparée et cinq contrôles finaux passent. Neuf replays historiques conservent leurs faits hors CPU ; revue de 14 unités et Memcheck ciblés passent. Copies privées et anciens chemins retirés ; [cinq catégories et limites](test/benchmarks/reports/studio-cohort-publication-20261021/README.md). Le pilote de préparation stationnaire64 refuse sans publication, y compris au diagnostic4Mio ; aucun des neuf grands refus Ground n’est clos. Grant collectif persisté et contrôle Studio qualifiés, schéma10 : modes ordonnés et plafonds conservés sans invocation au chargement/reset ; 20 contrats par OS, six contrôles Windows finaux avec vraies entrées ImGui et quatre arrivées, onze unités revues, Memcheck codec/transaction (898 460 allocations libérées), neuf comparaisons historiques après migration exacte du seul bloc non accordé9→10. Ancien lecteur9 refusant10 et pilote64 refusant son budget sans publication conservés. [Cinq catégories et limites](test/benchmarks/reports/studio-cohort-policy-20261021/README.md). Le transfert explicite depuis le repos d’une récupération est qualifié, avec retrait RAII après publication ; refus/mouvement conservent l’ancienne autorité. Les deux grands replays refusent toujours leurs enveloppes initiales (75/72 contrôles), avec états complets avant/après identiques et poursuite historique inchangée hors CPU. [Quatre catégories et limites](test/benchmarks/reports/studio-rested-handoff-20261021/README.md). Diagnostic précédent d’admission anticipée : sur les trois ordres historiques, premier contact des enveloppes à l’image272, blocage445/447/445 ; les freinages individuels consomment911/905/841pas sur16384 mais le certificat collectif refuse déjà à t=0. Corps physiques sans contact dans ces captures ; aucune marge réduite, aucun cas clos. [Diagnostic en trois catégories](test/benchmarks/reports/ground-early-admission-20261021/README.md). Certifier la transition collective avant perte de séparation ; une demande armée au blocage puis transférée au repos ne suffit pas. Neuf grands refus ouverts.
Admission initiale corrigée : read-set capturé distinct de la sortie certifiée, validation commune avec la complétion différée et suffixes exacts conservés ; 24 variantes, ports C/Java rouge-vert, 43 contrats Linux, FFM/publication Windows/Linux, Memcheck ciblé et 21 contrats de benchmark passent (20 binaires identiques, avoidance comparé sous seuils inchangés). Deux timeouts Windows initiaux conservés ; leurs rejeux isolés référence/candidat passent, avec 36 rapports de lissage identiques hors CPU ; aucune qualification globale. [Contrat et limites](test/benchmarks/reports/prepared-initial-admission-20261021/README.md).
Capture d’intentions décomposée dans son propriétaire unique : orchestrateur cognitif 47→12, étapes 7/19/8, sans fichier de production, stockage ou algorithme Java ajouté. 26 contrats et FFM/publication par OS, 64 rapports historiques identiques hors CPU, 21 benchmarks Linux et Memcheck ciblés passent ; scope permanent de développement 8/8 par OS et neuf tests de composition par OS. [Cinq catégories et limites](test/benchmarks/reports/intent-capture-pipeline-20261022/README.md).
Transition initiale native composée : sur trois ordres, les captures 128/256
arrêtent chacune 64 acteurs en 33 pas ; source et terminal prévu identiques bit
à bit. À 272, les trois publications refusent. Douze variantes permanentes,
quatre contrats par OS, Clang et Memcheck ciblés passent ; aucun nouveau mode
de production ni arrivée finale. Les reprises du diagnostic refusent soit les
pas cumulés, soit l'unique ordre après noPath ; ces limites sont distinctes.
Le plafond privé total de 16 384 n'est pas l'horizon par acteur de la récupération.
[Cinq catégories et limites](test/benchmarks/reports/braking-cohort-pipeline-20261021/README.md).
Publication partagée extraite sous PreparedCohortTrajectories : sources, contrôles,
staging, table, capture et swaps ont un seul propriétaire de mécanisme ; admission
Ground/repos et préparation restent stationnaires. Le grant figé natif alimente
table et exécution : neuf variantes protègent marge/horloge contre un alias mutable.
14/13 contrats et FFM/publication par OS, puis 6/5 contrôles finaux, revue ciblée,
Memcheck sans Jolt et neuf comparaisons historiques passent. Stage reste cognitif26 ;
aucune conformité ou optimisation globale revendiquée.
[Cinq catégories et limites](test/benchmarks/reports/cohort-publication-workspace-20261022/README.md).
Freinage initial explicite intégré dans Runner via le workspace partagé : tous
les contrôleurs sont capturés avant oracle, puis table/bindings/exécuteur sont
installés atomiquement sans changer l'élan ni les cibles. Le maintien repose sur
l'identité de freinage capturée et le repos complet, sans tronquer une attente
ordinaire ni déclarer une arrivée. Les six captures64 avant contact arrêtent les
64 corps et gardent leur occupation ; les trois captures272 refusent sans préfixe.
[Contrat](docs/initial_braking_cohort.md), [cinq catégories et limites](test/benchmarks/reports/initial-braking-host-20261022/README.md).
Transfert au repos implémenté sous capacité explicite : observation attendue
native, table et contrôles hérités revalidés, crédits cumulés débités dans le
préparateur partagé même après refus ou abandon. Quatre arrivées Recast passent
par suite, sous les deux modes ordinaires ; l'ancienne autorité reste en place
sur refus. Les six grands essais au repos restent refusés à un ordre : deux
épuisent 14 272 pas disponibles après les 2 112 déjà consommés ; les autres
atteignent le plafond d'ordre avec un travail partiel. Ancien maintien conservé,
aucune arrivée supplémentaire, aucun plafond relevé.
[Contrat de transfert](docs/initial_braking_cohort.md#transfert-explicite-depuis-le-repos),
[cinq catégories et limites](test/benchmarks/reports/rested-cohort-transfer-20261022/README.md).
Prochaine action : diagnostiquer la routabilité/préparation spatiale couplée
sur ces états réellement arrêtés, en distinguant l'échec du candidat, le
plafond d'ordre et le plafond physique. Réutiliser les mini-pipelines et les
contrats de graphes/occupations ; aucune correction liée à un nom de scène,
hausse de budget, déplacement de corps garé ou réduction de marge. Les neuf
grands refus Ground restent ouverts.
Réutiliser les réservations/captures/transactions ; séparer certificat de courbe,
prévision et admission collective, sans imposer le contrat des formations mobiles
aux routes indépendantes. Ne déplacer aucun agent garé, ne relancer implicitement
aucune tentative ; contractualiser la récupération physique après révocation.
Les neuf grands refus Ground restent ouverts, puis incrémental/fields, formations
et GPU. Aucune nouvelle case close ni qualification mémoire/GUI globale.

Qualifier ensuite le remplacement face aux nouvelles occupations fixes sous les
contrats partagés de propriété, invalidation et publication atomique : corps garés
immuables, régions et réussites préservées, permissions explicites et quotas
cumulatifs. Une tentative par propriétaire, aucune relance implicite. La
[récupération régressive](test/benchmarks/reports/ground-owned-recovery-20261019/README.md)
reste retirée ; ses traces restent des contre-exemples. La parité des orchestrations
physiques, les modèles/actions et l'admission transversale restent partiels.
L'état détaillé appartient à [remaining](remaining.md) et [debt](debt.md), les
mesures datées à leurs rapports ; aucun journal de lots recopié ici.
[Cinq catégories et limites](test/benchmarks/reports/cbs-route-support-20261004/README.md).

Collecteur de preuves, normalisation et sélection unaire sont des responsabilités
distinctes sous contrats. Le domaine relatif compose ces services ; le moteur
commun fige les contraintes/options à l’admission et conserve le plancher parent.
Chaque réduction stricte recommence le matching depuis l’objectif unaire actuel.
Les preuves sont empruntées sur un snapshot immuable et une fenêtre validée ;
1 024 octets de stack, aucun callback/indice alloué ou conservé. Cette réduction
de domaines ne certifie ni faisabilité globale ni optimalité hors catalogue.
Le général, les budgets, les modes/identités ABI et les consommateurs C/Java/Studio
restent partagés ; aucun algorithme Java ajouté. Les allocations PMR du cache
compact gardent les charges et la capacité ; les coûts conservent tous leurs bits.

Les essais différés restent rejetés avec régression permanente rouge/verte ;
les refus historiques d’impact, parcours, complétions, caches, partitions,
relaxation et égalités restent archivés. Ne pas réintroduire ces changements sans
nouvelle preuve ; conserver workloads, seuils et objectif exact.
[Refus différés](test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md),
[phases](test/benchmarks/reports/cbs-chronological-contact-20261004/README.md),
[lecture partagée](test/benchmarks/reports/cbs-shared-probe-20261004/README.md),
[parcours/complétions](test/benchmarks/reports/cbs-completion-experiments-20261003/README.md),
[partitions/caches](test/benchmarks/reports/cbs-cache-experiments-20261003/README.md),
[oracles larges](test/benchmarks/reports/cbs-wide-catalogs-20261003/README.md),
[relaxation](test/benchmarks/reports/cbs-fractional-bound-20261003/README.md),
[égalités](test/benchmarks/reports/cbs-priority-experiments-20261004/README.md).
Puis traiter les blocages de foule et les autres limites des quatre lots selon
le suivi actif. Aucun ancien rejeu ne qualifie globalement l’architecture actuelle.

## Décisions acquises à conserver

- Contrat explicite, orchestration et implémentation séparées ; une unité par
  stratégie sélectionnable, catalogue typé et primitives communes.
- Les hôtes fournissent géométrie, observations, capacités et exécution physique ;
  le natif reste générique. Java transporte les contrats, sans algorithme recopié.
- Congestion guide les coûts ; la certification physique autorise un mouvement.
  Avoidance locale, réservations, CBS et formations ont des responsabilités distinctes.
- LPA*/D* Lite gardent leurs politiques séparées et un moteur de réparation partagé.
  Vulkan calcule les champs Bellman–Ford ; ni build terrain ni réparation GPU livrés.
- Les replans et publications utilisent snapshots/révisions, budgets et ownership
  communs. Une erreur ne publie pas de groupe partiel.
- Studio GUI/headless partage le runner. Une arrivée ne certifie pas une physique
  hôte arbitraire ; garder les statuts de simulation et les audits de corps.
- Les alternatives CBS tiennent compte des corps de départ/but ; ne pas confondre
  pression de coût et certificat de collision. La fusion expérimentale des
  branchements est rejetée ([preuve](test/benchmarks/reports/cbs-occupancy-20261002/README.md)).

## Portée des objectifs ci-dessous

Les sections suivantes conservent les choix de conception, objectifs de qualité,
mesure et sources. Les formulations « doit », « cible » et les budgets p95 sont
des **exigences**, pas des capacités universelles déjà certifiées. Consulter
la carte des frameworks pour l'implémentation actuelle et la dette pour les écarts.
Les chiffres de performance historiques appartiennent aux rapports versionnés.

## Ambition

Pour les familles appelées à accueillir beaucoup d'algorithmes, séparer le contrat,
le catalogue et les implémentations. Les choix intégrés utilisent un dispatch
immuable indexé par des IDs explicites ; les extensions hôtes gardent leurs
registres retenus et callbacks existants. Les primitives, objectifs, budgets et
oracles ne sont pas recopiés par stratégie. Les identités et inscriptions sont
contrôlées jusqu'à C/Java. [Découpage et audit transversal](docs/algorithm_strategies.md).

RGN doit fournir une navigation plus simple à intégrer que les middlewares spécialisés,
sans sacrifier la qualité des chemins, la diversité des domaines ni le passage à l'échelle. Le
produit cible n'est pas « Detour avec davantage d'options » : c'est un kernel qui transforme une
description du monde et d'un agent en un mouvement continu, explicable et directement exécutable.

La comparaison avec Mercuna sert de référence fonctionnelle, pas de preuve automatique de qualité.
Mercuna documente publiquement un Ground hybride quadtree/polymesh, le streaming par invokers, les
reconstructions locales, le pathfinding hiérarchique, les chemins asynchrones, les courbes
polynomiales, le look-ahead, l'évitement et les mises à jour de chemins. Leurs algorithmes internes,
leurs budgets exacts et leur pipeline de QA ne sont pas publics. Nous devons donc mesurer nos propres
résultats au lieu de prétendre à une parité invérifiable.

## Décision structurante : cinq pipelines propriétaires

| Package | Transformation | Responsabilités exclusives |
|---|---|---|
| `world` | données hôte → snapshot spatial | géométrie normalisée, chunks, index spatiaux, obstacles, révisions, zones sales |
| `navigation` | snapshot + forme d'agent → données navigables | Ground, Surface, SVO, régions, tuiles, LOD, portails, links automatiques |
| `planning` | données navigables + politique → corridor | recherche, hiérarchie, coûts, filtres, funnel/string-pulling, multi-domain |
| `motion` | corridor + capacités → plan de mouvement | splines, vitesse, courbure, look-ahead, transitions, steering, avoidance, recovery |
| `engine` | requête produit → lifecycle atomique | sessions, jobs, cache, streaming, publication, diagnostics, façade et ABI |

Les forks Recast/Detour et les stockages SVO sont des backends de `navigation`, pas des couches du
produit. `modules/rgn-java` transporte les contrats et possède les ressources natives.
L’hôte capture le monde, fournit les observations physiques et applique les commandes natives.
Le SDK Java reste un binding maintenu, indépendant des intégrations applicatives.
Java et les applications hôtes ne doivent jamais réimplémenter une recherche, une trajectoire générique ou un
état de progression déjà connu du kernel.

La dépendance autorisée suit strictement le flux :

```text
world -> navigation -> planning -> motion -> engine -> ABI/bindings/platform
```

Une interface partagée descend dans le package qui possède son sens. Aucun `common`, `utils` ou
`internal` global ne peut devenir une frontière implicite. Les utilitaires numériques restent près
de leur algorithme, sauf lorsqu'au moins deux pipelines partagent réellement le même contrat.

## Les quatre représentations d'une route

La conception distingue quatre rôles (les noms ci-dessous sont conceptuels ;
les contrats livrés sont recensés dans docs/frameworks.md) :

1. `NavigationCorridor` : polygones, portails, clearance, domaines et transitions ordonnés.
2. `GeometricPath` : coins issus du funnel/string-pulling, toujours contenu dans le corridor.
3. `MotionPlan` : courbes continues, enveloppe de vitesse et actions physiques explicites.
4. `MotionCommand` : direction, facing, vitesse et action à appliquer pendant la frame courante.

Les échantillons de rasterisation et les croisements de chaque polygone sont des diagnostics. Ils ne
doivent piloter ni le joueur ni le rendu `medium`. Cette séparation reproduit le principe visible
dans Mercuna : la recherche trouve un chemin, puis une courbe lissée est produite et suivie.


## Invariant produit : mouvement toujours naturel

Un chemin techniquement valide mais visuellement robotique est un échec. Toute route publiée pour
exécution doit sembler fluide, intentionnelle et prévisible pour un observateur : pas de zigzag issu
de la tessellation, pas de mini-boucle, pas de demi-tour sans gain réel, pas de rotation brutale vers
un point trop proche et pas d'arrêt à chaque waypoint.

Les portions continues visent au minimum une continuité de tangente `C1`; les profils qui le
nécessitent visent une courbure continue `C2` et un jerk borné. Les discontinuités ne sont admises
qu'aux actions physiques explicites (`jump`, `fall`, changement de domaine), avec anticipation avant
l'action et reprise progressive après l'atterrissage. Le chemin le plus court n'est choisi que parmi
les solutions exécutables et naturelles selon la fonction de coût multi-critère.

La caméra suit une cible de look-ahead continue, filtrée dans le temps et distincte de la cible de
déplacement. Elle peut anticiper un virage, mais ne doit ni osciller avec les points du mesh ni
modifier les touches nécessaires au suivi physique.

## Stratégies algorithmiques

### World : traiter moins de géométrie

- snapshots immuables et révisions monotones ;
- partition spatiale indépendante du découpage de l’hôte ;
- hash de géométrie et de configuration par tuile ;
- invalidation des seules tuiles touchées et de leur bordure de raccordement ;
- capture priorisée autour des agents et du corridor prévisionnel ;
- publication coarse-to-fine atomique ;
- stockage compact et coordonnées locales rebasables pour les mondes immenses.

Cette stratégie correspond aux avantages documentés des nav invokers et des reconstructions locales
de Mercuna. Elle permet le facteur de vitesse le plus important : un monde inchangé ne doit provoquer
aucune reconstruction.

### Navigation : une représentation adaptée à chaque domaine

- Ground : polymesh pour la recherche globale, index hiérarchique compact pour les requêtes spatiales
  détaillées, tuiles raccordées par portails stables ;
- Volume : SVO/octree sparse multi-résolution, sans « fly links » entre cellules voisines ;
- Surface : graphe orienté par normales et transitions de domaine explicites ;
- LOD superposés choisis automatiquement selon l'agent et la distance ;
- links Ground générés depuis la géométrie, projetés sur le navmesh final, regroupés et dédupliqués ;
- transitions spéciales conservées comme actions, jamais absorbées par le lissage.

Mercuna documente un Ground hybride quadtree/polymesh et un octree sparse pour la 3D. Nous adoptons
la même séparation de responsabilités, sans imposer la même structure interne lorsque nos mesures
montrent qu'un BV-tree, un quadtree ou une autre hiérarchie est préférable.

### Planning : produire un corridor propre avant de lisser

- A* standard, recherche hiérarchique et recherche cinématique sélectionnées par politique ;
- funnel/string-pulling déterministe par portion continue ;
- suppression des doublons et cycles de coût nul ;
- coûts de hauteur, clearance, transitions et changement de direction configurables ;
- filtres composables, sans constantes métier dispersées ;
- chemins partiels terminés sur le véritable frontier ;
- réparation locale du suffixe après une modification au lieu d'un recalcul global.

Le corridor est l'oracle : une optimisation ou une spline ne peut jamais sortir de son enveloppe.
Une route plus courte n'est pas meilleure si elle ajoute une transition fragile, une rotation inutile
ou une clearance insuffisante.

### Motion : obtenir la qualité visible dans les captures Mercuna

`NavigationTrajectory` devient indépendante du stockage Volume grâce à un contrat
`TrajectoryConstraint`. Les implémentations sont la clearance du corridor Ground, les raycasts SVO,
la projection Surface et, si nécessaire, une combinaison de contraintes.

Les stratégies de courbe sont sélectionnées selon l'agent :

- piéton : Hermite/Bézier corridor-aware avec vitesse limitée par la courbure ;
- animal : tangentes plus longues et virages amples, avec réduction locale près des passages serrés ;
- véhicule : courbe bornée par le rayon de braquage, accélération, freinage et marche arrière ;
- vol : courbe 3D avec pitch, roll anticipation et accélération ;
- jump/fall/transition : segment balistique ou action dédiée entre takeoff et landing exacts.

La validation est adaptative : subdivision selon longueur de corde et erreur de courbe, puis réduction
locale des tangentes si une contrainte est violée. Si le lissage échoue, seul le span concerné revient
à une ligne droite valide ; le chemin complet n'est pas détruit.

La progression utilise la longueur d'arc du `MotionPlan`. Les index du chemin brut, du corridor et du
plan restent séparés. Un jump ne devient terminé que lorsque l'état et la position d'atterrissage le
confirment. Le look-ahead de déplacement et celui de caméra sont exprimés en distance ou en temps,
jamais en « nombre de nodes » dépendant de la densité du mesh.

### Engine : presque rien à faire côté utilisateur

Le workflow public cible est :

```text
engine.world().submit(geometry/change)
engine.createAgent(profile)
engine.navigate(agent, destination)
engine.update(agent, state, dt) -> MotionCommand
```

`navigate` orchestre automatiquement sélection du domaine/LOD, corridor, trajectoire et cache. Les
requêtes sont asynchrones et annulables. La publication est atomique : un ancien plan valide reste
actif jusqu'à ce que son remplacement soit complet. Le C ABI expose des handles opaques et des accès
bulk ; le binding Java ne reconstruit pas les objets point par point lorsque cela peut être évité.

## Comparaison vérifiable avec Mercuna

| Capacité publiquement documentée | RGN actuel | Stratégie retenue |
|---|---|---|
| Ground quadtree + polymesh | polymesh, BV-tree, streaming Ground | mesurer BV-tree/quadtree puis garder l'index le plus compact et rapide |
| courbes polynomiales lisses | trajectoire Volume et Ground continu certifié ; MotionPlan multi-spans/actions exposé C/Java ; suivi raccordé à l’agent Engine | vérifier le naturel en jeu et compléter la présentation des courbes |
| look-ahead temporel | look-ahead natif et hôte partiellement séparés | progression en longueur d'arc, anticipation mouvement/caméra configurables |
| recherche asynchrone | disponible dans Engine | unifier build/query/repair dans le scheduler Engine |
| hiérarchie grande distance | disponible, streaming encore à fiabiliser | portails stables, LOD superposés, réparation de suffixe |
| invokers et rebuild local | Ground stream persistant et zones sales | capture prédictive, priorité agent/corridor, zéro rebuild sur cache hit |
| mise à jour automatique des chemins | invalidation et repath présents | validation de spans puis petit ajustement ou repath borné |
| obstacles stationnaires intégrés | promotion temporaire disponible | lifecycle Engine unique et invalidation locale |
| multi-waypoints | exposé dans Engine/ABI | continuité de trajectoire et append sans arrêt de l'agent |
| ORCA/context steering | les deux existent | composer avoidance et trajectoire dans `motion`, sans modifier le corridor global |
| debug spécialisé | snapshots complets mais trop bruyants | rendu sémantique `low/medium/high` décrit ci-dessous |

Mercuna reconnaît aussi publiquement certaines limites de Surface Navigation, notamment les escaliers,
les liens automatiques et les invokers. Notre architecture multi-domain peut dépasser cette limite si
les transitions restent des contrats communs et si l’hôte fournit correctement ses observations physiques. Cela
reste un objectif à prouver, pas une victoire acquise.

## Audit du kernel actuel

Cet inventaire est fondé sur le code présent dans le dépôt, pas sur l'architecture souhaitée.

| Brique existante | Preuve | Verdict |
|---|---|---|
| politiques de recherche typées, validées et comparables par valeur | [`query_options.h`](modules/rgn-engine/include/rgn/planning/core/query_options.h) regroupe A*, Theta*, Lazy Theta*, A* cinématique, clearance, post-process, hiérarchie, annulation et deadline | **conserver** : c'est une bonne base de contrat et de cache |
| configuration centralisée | [`navigation_defaults.h`](modules/rgn-engine/include/rgn/navigation/configuration/navigation_defaults.h) alimente déjà une grande partie des budgets et presets | **renforcer** : finir la migration des tunables encore locaux |
| hiérarchie Volume sparse et mises à jour incrémentales | [`volume_hierarchy.cpp`](modules/rgn-engine/src/world/hierarchy/volume_hierarchy.cpp) stocke masks de feuilles/enfants et répare les ancêtres modifiés | **conserver l'incrémental**, **refaire le full build** pour éviter les `unordered_set` répétés par niveau |
| snapshots immuables, révisions et clearance mise en cache | [`volume.h`](modules/rgn-engine/include/rgn/world/volume/volume.h) expose snapshot stable, révision, archive, hiérarchie et statistiques | **conserver** : fondation saine pour jobs asynchrones |
| Ground persistant, tuilé et synchronisable | [`navigation_engine.h`](modules/rgn-engine/include/rgn/engine/navigation_engine.h) expose stream, LOD, synchronisation et remplacement stable | **renforcer** : l'assemblage aux coutures doit devenir identique au build monolithique |
| Engine asynchrone, prioritaire, annulable et caché | [`navigation_engine_scheduler.cpp`](modules/rgn-engine/src/engine/navigation_engine_scheduler.cpp) et [`managed_navigation_provider.cpp`](modules/rgn-engine/src/engine/managed_navigation_provider.cpp) | **conserver** : bonne couche d'orchestration, à couvrir par tests de charge |
| invalidation locale, repath, obstacles temporaires et multi-waypoints | [`navigation_engine_world_updates.cpp`](modules/rgn-engine/src/engine/navigation_engine_world_updates.cpp) et [`navigation_engine.h`](modules/rgn-engine/include/rgn/engine/navigation_engine.h) | **conserver le contrat**, **durcir les invariants** et les replays |
| trajectoire Hermite adaptative, collision-checkée, longueur d'arc et courbure | [`navigation_trajectory.cpp`](modules/rgn-engine/src/motion/trajectory/navigation_trajectory.cpp) | **généraliser** : les mathématiques sont bonnes, la dépendance exclusive à `Volume` ne l'est pas |
| réparation locale bornée avec fallback global | [`navigation_dynamic_replanner.cpp`](modules/rgn-engine/src/planning/dynamic/navigation_dynamic_replanner.cpp) | **remplacer l'algorithme interne** par une vraie recherche incrémentale si les benchmarks D* Lite/LPA* gagnent ; garder le contrat d'escalade |
| ORCA et context steering | [`local_avoidance.cpp`](modules/rgn-engine/src/motion/avoidance/local_avoidance.cpp) et [`context_steering.cpp`](modules/rgn-engine/src/motion/avoidance/context_steering.cpp) | **conserver**, puis composer avec `MotionPlan` au lieu de corriger le corridor global |
| suite de benchmarks multi-domain | [`modules/rgn-engine/benchmarks`](modules/rgn-engine/benchmarks) couvre Ground, Volume, trajectoire, streaming, Engine, avoidance et scalabilité | **refaire les scènes et seuils**, pas l'infrastructure : ajouter corpus réel, cold/warm/dirty et contrôles de résultat |

Le kernel a donc une base avancée. Sa dette principale est une dette de **composition** : plusieurs
briques correctes ne partagent pas encore le même corridor, le même plan de mouvement et les mêmes
oracles. Ce diagnostic est préférable à une réécriture globale qui jetterait des composants valides.

## Fondations mathématiques

### Une fonction objectif explicite

La qualité ne sera plus confondue avec la seule distance. Pour une trajectoire `r(s)` et une suite de
transitions `a`, le planificateur minimise une fonction normalisée du type :

```text
J = wL L + wT T + wC ∫ φ(clearance(s)) ds
  + wK ∫ κ(s)² ds + wJ ∫ ||d³r/dt³||² dt
  + Σ transitionPenalty(a) + Σ riskPenalty(a)
```

avec contraintes dures : position dans le corridor, clearance de l'agent, collisions, pente,
rayon de braquage, accélération et validité des actions. Les poids sont dimensionnés et regroupés
dans un profil d'agent ; aucun poids métier ne doit rester caché dans un `.cpp`. Cela empêche un
petit gain de distance de justifier un saut fragile, un demi-tour ou un passage sans marge.

### Recherche et optimalité

- A* ordonne par `f(n) = g(n) + w h(n)`. Avec `w = 1` et une heuristique admissible/consistante, la
  recherche conserve l'optimalité sur le graphe. `w > 1` est un mode explicitement sous-optimal,
  réservé aux profils qui acceptent ce compromis.
- Theta* et Lazy Theta* sont pertinents dans le Volume : ils retirent la contrainte artificielle des
  directions de la grille par des tests de ligne de vue. Lazy Theta* reporte ces tests, avantageux en
  3D où ils sont nombreux. Ces implémentations existent déjà et doivent rester.
- Le Ground cherche d'abord une bande de polygones adjacents. Le funnel maintient les deux chaînes
  gauche/droite des portails et n'émet un coin que lorsque l'entonnoir s'inverse. Chaque point produit
  doit donc appartenir à la fermeture du corridor : c'est un invariant testable, pas un effet visuel.
- Polyanya calcule un plus court chemin euclidien optimal en ligne sur un navmesh de polygones
  convexes. Il doit devenir un **benchmark de référence Ground** face à A* + funnel avant toute
  adoption ; il ne remplace pas automatiquement les coûts sémantiques ni les transitions.
- La hiérarchie réduit l'espace exploré : les portails inter-régions donnent un corridor grossier,
  puis la recherche fine est bornée à ce corridor. HPA* publie un gain pouvant atteindre 10× dans
  ses scènes pour des chemins à moins de 1 % de l'optimal ; ce chiffre est une piste, pas notre budget.
- Pour un monde modifié localement, D* Lite/LPA* réutilise les valeurs de la recherche précédente.
  Notre replanificateur actuel réutilise des points, mais pas encore l'état de recherche : il faut
  comparer les deux sur les replays `dirty-tile`.

### Corridor, courbe et commande

Une courbe cubique Hermite existante suit :

```text
r(t) = (2t³-3t²+1)p0 + (t³-2t²+t)m0
     + (-2t³+3t²)p1 + (t³-t²)m1,  t ∈ [0,1]
```

Sa courbure est `κ = ||r' × r''|| / ||r'||³`. Une enveloppe physique simple impose
`v(s) ≤ sqrt(a_lat_max / max(κ(s), ε))`, puis une passe avant/arrière applique accélération et
freinage. Le code calcule déjà Hermite, longueur d'arc et courbure ; il manque le contrat Ground et
une optimisation explicite du jerk aux raccords. Une quintique minimum-jerk sera benchmarkée pour
les agents/caméras qui en bénéficient, sans la forcer sur les transitions balistiques.

Le look-ahead est continu : `s_target = clamp(s + max(d_min, v τ), 0, L)`. Le mouvement et la caméra
ont des horizons `τ` différents, filtrés en temps et bornés par les prochains virages/actions. Il ne
dépend jamais d'un nombre de points, puisque leur densité est un détail de tessellation.

### SVO/octree et grands volumes

- La mémoire doit être proportionnelle aux nœuds matérialisés, pas au volume englobant. Les masks
  `64-bit` des feuilles et `8-bit` des enfants existants vont dans ce sens.
- Codes de Morton + tri radix permettent de construire les feuilles et niveaux parents par plages
  contiguës. Le full build actuel par `unordered_set` à chaque niveau est correct mais devient la cible
  principale à remplacer par une construction triée, compacte et parallèle.
- Les nœuds uniformes stockent une valeur de tuile et permettent de sauter les grands espaces vides
  ou pleins. OpenVDB valide industriellement cette séparation topologie/valeur et les accessors
  locaux cachés ; on emprunte ces principes sans importer toute la bibliothèque.
- NanoVDB/LBVH GPU restent des expériences isolées. Les transferts, la topologie dynamique et la
  portabilité peuvent annuler leur gain ; aucune dépendance GPU n'entre dans le kernel sans benchmark.

### Triangles, terrain et robustesse numérique

Pour `T` triangles et `K` tuiles, balayer chaque triangle pour chaque tuile coûte `O(TK)`. Un binning
par AABB calcule une fois les tuiles recouvertes et vise `O(T + Σ overlaps)`, puis chaque job rasterise
un span contigu de références. Les triangles axis-aligned de Minecraft gardent leur chemin rapide ;
les formes générales passent par le test triangle/boîte.

Les trois partitionnements du fork Ground restent des politiques mesurées : `layers` pour les petites
tuiles dynamiques, `watershed` pour une qualité précalculée, `monotone` pour une preview très rapide.
Recast avertit que monotone produit parfois des polygones longs et fins et donc des détours : il ne
doit pas devenir le preset haute qualité.

Les décisions topologiques critiques (orientation, croisement, triangulation, fusion de contours)
doivent utiliser un filtre flottant rapide puis un prédicat adaptatif exact seulement près de zéro.
Les travaux de Shewchuk montrent pourquoi un simple epsilon peut inverser une orientation et casser
un mesh. Cette stratégie cible directement les triangles solitaires, coutures et dégénérescences sans
faire payer l'arithmétique exacte au cas général.

### Millions de triangles sans explosion mémoire

Mercuna ne publie ni son nombre de triangles par seconde, ni le layout exact de ses allocations.
Les faits publics sont toutefois suffisants pour identifier son modèle : le Ground conserve le
détail dans un quadtree compact et utilise un polymesh comme accélérateur de pathfinding ; les nav
invokers ne gardent que des patches autour des agents ; les patches inutiles sont retirés derrière
eux ; les octrees 3D sont chunkés, streamés et purgés au déchargement ; les grands espaces homogènes
sont compressés ; un LOD grossier peut être construit avant le plein détail ; un même octree gère
plusieurs tailles d'agent. Leur vitesse apparente vient donc surtout de la réduction du **working
set**, pas d'une conservation permanente des triangles sources.

RGN adopte le lifecycle borné suivant :

```text
geometry source
  -> batch transient borné
  -> binning AABB vers les seules tuiles recouvertes
  -> raster/voxel compact local
  -> contours + polymesh/quadtree/SVO persistant
  -> libération immédiate des triangles et buffers intermédiaires
```

La mémoire de pointe doit respecter `Mpeak = Mpersistent + J×Mscratch + Mpending`, où `J` est le
nombre de jobs simultanés. Les trois termes ont des budgets explicites. Les arenas scratch sont
réutilisées, les références de triangles sont des indices compacts, les sommets identiques sont
partagés localement et aucun `TriangleSoup` global n'est recopié pour chaque tuile ou LOD.

Pour ne jamais abîmer un chemin actif, une tuile n'est pas modifiée en place :

1. capturer le snapshot/révision actuellement utilisé par les routes ;
2. construire la nouvelle tuile dans un buffer privé ;
3. valider topologie, portails, clearance et corridors actifs affectés ;
4. publier par remplacement atomique de snapshot ;
5. réparer uniquement les suffixes touchés et conserver les autres routes ;
6. libérer l'ancienne tuile lorsque plus aucune requête ou route ne la référence.

Mercuna documente les rebuilds locaux et le recalcul des chemins proches après publication, mais pas
son protocole atomique interne. Le protocole ci-dessus est donc notre conception, fondée sur des
snapshots immuables/ownership partagé déjà présents dans le kernel. Son oracle est strict : une route
non intersectée reste bit-identique ; une route intersectée garde son préfixe exécuté et reçoit un
suffixe valide sans frame intermédiaire vide.

### Low-memory dans chaque pipeline

Le low-memory est un invariant du produit, pas une optimisation tardive. Chaque type persistant doit
documenter sa taille, son propriétaire, sa révision, sa condition d'éviction et son maximum. Chaque
allocation temporaire appartient à une arena bornée par job ou par thread.

| Pipeline | Stratégie mémoire obligatoire |
|---|---|
| `world` | ingestion par batches, meshes indexés, coordonnées locales quantifiables, déduplication des sommets et aucun miroir global de la géométrie hôte |
| `navigation` | arrays contigus/SoA, bitsets et masks pour occupancy, tuiles indépendantes, detail mesh optionnel, LOD fins uniquement dans le working set actif |
| `planning` | arena réutilisable par worker, records de recherche sparse, generation stamps plutôt que remise à zéro de grands tableaux, corridor compact sans copie des polygones |
| `motion` | segments et coefficients de courbe conservés, samples denses produits à la demande, table de longueur d'arc adaptative et bornée |
| `engine` | snapshots copy-on-write, anciennes versions libérées après les lecteurs, caches limités en **octets** et non seulement en nombre d'entrées |
| C ABI/Java | handles opaques, remplissage de buffers bulk fournis par l'appelant ou vues natives à durée contrôlée ; aucune reconstruction objet-par-objet inutile |
| observabilité | compteurs toujours disponibles, primitives lourdes seulement si demandées, ring buffers bornés et zéro allocation de debug lorsque le niveau est désactivé |

L'éviction suit une politique pondérée : routes et tuiles actives sont épinglées, puis sont
évincés d'abord diagnostics, résultats de query, detail meshes lointains et LOD fins inactifs. Une
pression mémoire ne peut jamais supprimer une donnée encore référencée ni invalider silencieusement
un chemin ; elle provoque une dégradation explicite de LOD ou un statut `budgetExceeded`.

### Scanner très vite sans sacrifier la géométrie

Le contrat géométrique natif doit accepter plusieurs formes de source dans un même `GeometryBatch` :

- `AabbPrimitive` pour les blocs pleins et obstacles orthogonaux ;
- `VoxelColumnRun` pour une suite verticale ou horizontale homogène ;
- `IndexedTriangleMesh` pour les formes arbitraires sans répéter les sommets ;
- `HeightPatch` pour les terrains représentables comme champ de hauteur ;
- attributs sémantiques séparés de la position afin de ne pas dupliquer la géométrie par agent.

L’hôte fournit la primitive la plus compacte correspondant à la collision réelle. Le kernel
choisit automatiquement le rasterizer spécialisé ; la triangulation générale reste le fallback exact.
Ainsi, un cube plein n'est plus obligatoirement matérialisé en douze triangles, sans perdre les
escaliers, dalles, coins de blocs ni collision particulière.

La chaîne rapide est :

```text
revision/hash reject
  -> broadphase AABB hiérarchique
  -> binning Morton/radix par tuile
  -> classification de primitives en batches homogènes
  -> kernels axis-aligned/SIMD ou fallback triangle
  -> merge déterministe des sorties locales
```

Les accélérations prioritaires sont :

1. **zéro travail inchangé** grâce aux hashes de sources, révisions et settings ;
2. **culling spatial avant lecture détaillée** par AABB de chunk/source/meshlet ;
3. **suppression des faces internes** entre voxels/blocs adjacents avant toute triangulation ;
4. **batches homogènes** pour éviter branchement virtuel et dispatch triangle-par-triangle ;
5. **données contiguës** et ordre Morton pour localité cache ;
6. **workers locaux sans contention**, chacun avec scratch arena, puis merge stable ;
7. **calcul coarse-to-fine**, le LOD grossier ouvrant rapidement la navigation tandis que le détail
   se construit uniquement là où il apporte une nouvelle traversabilité ;
8. **débit adaptatif**, limité par temps de frame et pression mémoire sans publier un demi-résultat.

Une optimisation de scan n'est acceptée que si la soupe de référence et les primitives compactes
produisent la même occupancy, les mêmes contours, les mêmes portails et le même corridor à tolérance
définie. Le chemin naturel final reste l'oracle principal.

### Avoidance

ORCA transforme chaque interaction proche en demi-plan de vitesses admissibles et choisit la vitesse
la plus proche de la vitesse préférée par un petit programme linéaire. Le module existant est donc une
bonne fondation locale. L'avoidance peut déformer temporairement la commande, jamais réécrire le
corridor ; une violation durable remonte au replanificateur.


## Critères de qualification

Le [retour Python ciblé](test/benchmarks/reports/scoped-python-tests-20261029/README.md) complète l’inventaire Git `--path` : `--python-test` répété admet des fichiers exacts sous scopes explicites avant toute lecture Git, puis charge leurs modules sans découverte récursive étrangère.À la qualification du29octobre,37 cas par OS dans les trois seuls fichiers runner/scopes/inventaire ; refus de suite vide, arrêt sans retry et découverte globale existante conservés. Rouges, diagnostic temporaire et essai Linux interrompu conservés ; aucun build ni campagne Native/Java/Studio/benchmark.112 320 octets Windows clos retirés après archivage vérifié ; scratch Linux retiré par son propriétaire. Les [contrats Git ciblés](test/benchmarks/reports/scoped-inventory-20261027/README.md) restent exercés. Le [Git de lecture sans refresh](test/benchmarks/reports/scoped-git-readonly-20261101/README.md) corrige le rafraîchissement implicite de l’index hors des chemins déclarés : `numstat` compare le contenu sans confondre écarts de stat et modifications ; huit tests d’inventaire et22 du runner par OS, deux seuls fichiers Python sélectionnés. Les sondes réelles conservent l’index, aucune configuration Git persistante modifiée ;239,1s de préparation initiale observées, sans gain CPU contrôlé déduit. Le garde CMake possède sa [qualification distincte du29octobre](test/benchmarks/reports/cmake-include-directories-20261029/README.md) ; aucune qualification globale déduite.

La boucle Java de développement conserve les sorties et verrous de projet
avec le build natif de l’hôte ; les caches de dépendances restent partagés sur
cet hôte, le choix utilisateur explicite est conservé. Les commandes Gradle
directes gardent leur contrat propre. [Preuve et limites](test/benchmarks/reports/gradle-default-isolation-20261018/README.md).

### Qualité

Les gardes de valeurs publiques comparent les déclarations complètes après
raccordement du préprocesseur, sans dépendre de leur formatage ; littéraux,
suffixes et opérateurs restent significatifs. Une migration de baseline exige
une comparaison aux entrées déjà revues, sans accepter un changement de valeur
par simple régénération. [Preuve](test/benchmarks/reports/numeric-default-format-20261002/README.md).

- 100 % des reports rejouables deviennent des tests déterministes ;
- aucun saut, step, fall ou changement de domaine ne peut être ignoré par le curseur ;
- zéro cycle de coût nul et zéro sortie du corridor validé ;
- continuité `C1` sur tous les spans ordinaires, avec courbure/jerk bornés selon le profil ;
- réduction mesurée de variation d'angle, courbure maximale, jerk, marche arrière, arrêts et
  nombre d'actions ;
- aucun zigzag, mini-boucle ou changement de direction causé uniquement par la tessellation ;
- comparaison visuelle automatisée et replay temps réel pour détecter une route valide mais
  perceptuellement mauvaise ;
- scénarios dédiés : plaine, virage étroit, escalier, jump diagonal, drop, canopée, frontières de
  tuiles, LOD, obstacle ajouté et destination mobile.

### Performance

- distinguer capture, normalisation, rasterisation, régions, contours, polymesh, detail mesh, links,
  query, corridor et motion plan ;
- publier pour chaque stage temps, débit, octets persistants, pic scratch, allocations et octets
  copiés ;
- cible chaude : monde inchangé = zéro rebuild ;
- cible scan inchangé : rejet par révision/hash sans parcourir triangles ou blocs ;
- cible scan modifié : travail proportionnel aux primitives recouvrant les tuiles sales, jamais à
  la taille totale du monde chargé ;
- cible dirty-tile : publication locale sous 20 ms au p95 sur la machine de référence ;
- cible query locale : sous 2 ms au p95 ;
- cible `MotionPlan` : sous 1 ms au p95 ;
- la cible 250 000 triangles sous 20 ms est un objectif de pipeline mesuré, pas une promesse de cold
  build tant que capture et construction ne sont pas séparées dans les résultats ;
- mémoire, allocations et débit sont mesurés sur des scènes de millions de triangles streamées, pas
  sur un unique mesh monolithique irréaliste.
- chaque cache possède un budget en octets, un taux de hit, un coût d'éviction et une preuve qu'une
  entrée active reste épinglée ;
- le benchmark publie octets par mètre carré navigable pour Ground, octets par nœud actif pour SVO,
  octets par route et pic total du working set.

Chaque optimisation issue d'un flamegraph doit conserver les oracles fonctionnels et produire un
commit `[TICKET-ID] perf(flamegraph): <amélioration> <gain mesuré> et cause`, selon
[convention.md](convention.md). Une suppression de travail est valide
uniquement si elle retire un calcul redondant, jamais une capacité.


## Corpus de référence

Ce corpus privilégie les documentations des produits et les publications originales. Une technique
n'entre pas dans RGN parce qu'elle est connue : elle entre si elle gagne sur nos scènes,
respecte nos invariants et reste portable.

### Middlewares et moteurs

- Mercuna : [Ground Navigation Features](https://mercuna.com/ground-navigation/features/),
  [Ground UE User Guide](https://mercuna.com/documentation/ground-nav-ue4-user-guide/),
  [3D UE User Guide](https://mercuna.com/documentation/unreal-user-guide/),
  [Any Surface UE User Guide](https://mercuna.com/documentation/any-surface-navigation-ue-user-guide/),
  [3D Navigation Features](https://mercuna.com/3d-navigation/features/).
- Recast/Detour : [architecture, corridor et string-pulling](https://recastnav.com/md_Docs_2__1__Introduction.html),
  [navmeshes tuilés](https://recastnav.com/),
  [comparaison watershed/monotone/layers dans le code officiel](https://github.com/recastnavigation/recastnavigation/blob/main/RecastDemo/Source/Sample_SoloMesh.cpp).
- Unity : [mise à jour asynchrone, hash des sources et rebuild incrémental](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AI.NavMeshBuilder.UpdateNavMeshDataAsync.html).
- Unreal Engine : [Navigation System](https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-system-in-unreal-engine).

### Recherche de chemin et réparation

- Hart, Nilsson, Raphael : [A Formal Basis for the Heuristic Determination of Minimum Cost Paths](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf).
- Nash, Daniel, Koenig, Felner : [Theta*: Any-Angle Path Planning on Grids](https://ocs.aaai.org/Library/AAAI/2007/aaai07-187.php).
- Nash, Koenig, Tovey : [Lazy Theta* en 3D](https://ojs.aaai.org/index.php/SOCS/article/view/18152).
- Botea, Müller, Schaeffer : [Near Optimal Hierarchical Path-Finding](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf).
- Koenig, Likhachev : [D* Lite](https://aaai.org/papers/00476-aaai02-072-d-lite/).
- Cui, Harabor, Grastien : [Polyanya, chemin euclidien optimal sur navmesh](https://www.ijcai.org/proceedings/2017/70).

### Volumes, index spatiaux et millions de triangles

- Laine, Karras : [Efficient Sparse Voxel Octrees](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees)
  et [rapport technique étendu](https://research.nvidia.com/sites/default/files/pubs/2010-02_Efficient-Sparse-Voxel/laine2010tr1_paper.pdf).
- Karras : [construction parallèle de BVH, octrees et k-d trees](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees).
- OpenVDB : [structure sparse hiérarchique](https://www.openvdb.org/about/) et
  [topologie, tiles, voxels et accessors](https://www.openvdb.org/documentation/doxygen/overview.html).
- Intel Embree : [kernels géométriques CPU](https://www.embree.org/), utilisés uniquement comme
  candidat/référence de benchmark avant toute dépendance.
- NVIDIA OptiX : [build, update et compaction des structures d'accélération](https://raytracing-docs.nvidia.com/optix9/api/group__optix__host__api__acceleration__structures.html),
  candidat GPU volontairement différé.

### Géométrie, mouvement et avoidance

- Shewchuk : [prédicats géométriques adaptatifs robustes](https://people.eecs.berkeley.edu/~jrs/papers/robust-predicates.pdf).
- Flash, Hogan : [minimum jerk](https://pubmed.ncbi.nlm.nih.gov/4020415/).
- van den Berg et al. : [Optimal Reciprocal Collision Avoidance](https://gamma-web.iacs.umd.edu/ORCA/).
