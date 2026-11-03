# Diagnostics ouverts

Priorité du3novembre2026 : [retrait multi-agent pour V1](docs/v1_single_agent.md),
en cours. Les constats CBS/foules et leurs seuils ci-dessous sont historiques et
ne conditionnent plus la livraison V1 ; ils ne sont pas déclarés corrigés. Les
dettes individuelles et celles du retrait restent à qualifier sous ARCH-001.

État du **3 novembre 2026**, avec les
[résultats Studio limités](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Ce document distingue défaut reproduit, limite contractuelle et validation
manquante. Aucun ticket n'est clos par cette migration. Les anciennes
chroniques sont dans Git ; les rapports et régressions restent versionnés.
[Actions](remaining.md) · [Tickets](tickets.md) · [Passation](docs/HANDOFF.md).
Le [garde numérique du reçu ABI](test/benchmarks/reports/receipt-numeric-baseline-20261103/README.md)
classe son seul initialiseur structurel manquant (165 entrées) ; zéro réglage
comportemental admis. Garde et16 tests Python exacts par OS, tickets globaux ouverts.
Le [test de portée du centre](test/benchmarks/reports/guidance-center-range-20261103/README.md)
ne confond plus carré et norme : ancien input conservé,30 variations, vrais refus
sans callback/publication. Un seul CTest par OS ; aucun code de production modifié.

<a id="plan-001"></a>
## PLAN-001 — Coordination, routage retenu, formations et GPU

Guidance stationnaire composée dans Studio sous permission distincte, désactivée par défaut : contrats privés de sélection et de préparation, terrain/corps retenus, quota de préparation et publication atomique partagés. 84 replays Windows et 12 rôles Linux ; mode1 original40→64 fins observées, inversé33→44, rotation25→44 ; événements et verdicts failed conservés. 48 variantes, neuf refus généraux, douze refus de coûts/direction et quatre révocations finales ; neuf contrats finaux sur chaque plateforme, GCC/Clang et sanitaires partiels passent. Les 21 anciens contrats de benchmark passent sur des exécutables identiques au parent reconstruit aux mêmes options. Aucun gain CPU, pic RSS ou progrès universel revendiqué. [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md)
Freinage sans cible visible corrigé dans le noyau partagé : 72 variantes avec préfixe consommé et 18 anciens cas de bordure ; 61 contrats par plateforme, Java FFM/publication locale, GCC/Clang et sanitaires partiels passent. Douze grands replays conservent tous leurs faits natifs ; deux benchmarks modifiés remesurés passent, 19 identiques conservent leurs preuves datées. L'essai privé de relance reste exclu après deux régressions individuelles ; aucun réglage, budget ni ABI changé. [Freinage, cinq catégories et limites](test/benchmarks/reports/ground-occupation-recovery-20261018/README.md) [Passages déjà livrés](test/benchmarks/reports/stationary-narrow-passages-20261018/README.md).
État courant Ground : les neuf grands refus locaux de foule restent ouverts,
avec réservations désactivées dans ce corpus. Ils sont distincts des refus de
préparation/placement des grands catalogues et du quota CBS des grilles à 16.
Le [diagnostic original](test/benchmarks/reports/ground-historical-current-20261103/README.md)
conserve les neuf refus et leur témoin à quatre agents. Le
[mérite temporel corrigé](test/benchmarks/reports/ground-temporal-merit-20261103/README.md)
rejette les profils en retrait intermédiaire malgré une première commande meilleure.
Dix seuls CTests/25 tests Python par OS,76 audits sûrs ;18/27 grandes réussites
et quatre capsules conservées par OS. Le petit témoin termine au pas869 sous
trois ordres ; son quart-de-tour avec translation refuse466. Neuf rapports réussis par OS restent exacts
hors CPU ; les neuf autres trajectoires réussies sont modifiées et auditées.
Les neuf grands refus restent ouverts ; ce défaut local ne constitue pas leur
cause générale ni une preuve de progrès à horloge historique égale.
Le [diagnostic du repère](test/benchmarks/reports/ground-frame-diagnosis-20261103/README.md)
montre deux rotations réussies et six translations refusées ;16 audits sûrs et
sorties identiques entre OS. Z+10 conserve routes XY et poses jusqu'au pas391,
première divergence392. La réserve mondiale dépend de l'origine, sans preuve de
cause unique ; formule conservée et documentée, huit objets SDK recompilés
identiques par OS, cinq CTests finaux par OS. Le [diagnostic causal](test/benchmarks/reports/ground-stall-causality-20261103/README.md)
conserve38 audits Windows et deux raffinements rejetés : quatre repos terminaux
sur les petits témoins en continuation explicite, mais38 à54 non-terminés/64
dans les neuf grands cas après1800 pas. Aucun réglage ou verdict initial changé.
Suite : conflits persistants et coordination entre pairs ; marges, moniteur et
neuf grands refus conservés, sans preuve d'impossibilité permanente.
Les quatre anciennes capsules lentes sont corrigées dans le périmètre fini de
la [coopération locale](test/benchmarks/reports/ground-cooperative-transaction-20261019/README.md).
Le placement initial/réservations garde son
[périmètre livré](test/benchmarks/reports/ground-initial-reservations-20261018/README.md).

La guidance native raccorde maintenant les extrémités isolées par une famille
séparée de contacts/sorties de tangentes, derrière le même collecteur et routeur.
Deux refus au plafond 100000 deviennent des routes à 28151/55440 contrôles.
576 variantes :288 routes et288 refus numériques attendus ;94 contrats puis deux
finaux, FFM/publication par plateforme.216 configurations C/Java par plateforme,
72 nouveaux cas concordants sur les quatre ports.298 rapports historiques sont
conservés hors CPU, ressources et issues individuelles comprises ;21 binaires
protégés identiques, profil ciblé sans perte/pile inconnue. [Extrémités, cinq catégories et limites](test/benchmarks/reports/ground-endpoint-visibility-20261019/README.md).

Les 50 routes indépendantes sont admises ; le suivi réel anticipé passe de 43à47 fins,
sans perte. Le préfixe glissant appartient à un seul rollout sous support stable,
sans état retenu par agent. Les trois refus restants ont un contact inévitable au
pas suivant depuis leur état terminal capturé. L’anticipation est déjà active :
64/122/135 commandes anticipées dans les trois traces, observations inchangées.
Ajouter un contrôle réactif dépasse 240 s ; anticiper systématiquement donne 49/50
mais perd une autre arrivée et Recast ; vérifier l’alternative selon sa propre
continuation reste à 47/50. Aucun de ces prototypes n’est intégré.
[Traces, contre-exemples et suite](test/benchmarks/reports/ground-preview-continuation-20261020/README.md). Les six grands replays restent à26/15/21 arrivées selon l’ordre,
y compris leur variante de finition ; les neuf grands refus locaux restent ouverts.

56 contrats finaux et FFM/publication passent par plateforme ; 95 Linux précèdent
l’extraction d’identité. Windows 94/95 refuse d’abord le placement du header,
puis sept contrats après déplacement passent, sans exception au garde. Studio
intent-step 121,62 s et stopping 124,12 s restent sous 180 s inchangées. 149 rapports
historiques passent leurs contrats ; 24 différences d’identité sont retenues et
revues (régions autorisées, routes du catalogue, préparation avant refus), sans
perte d’arrivée ni changement d’admission.35 rejeux référence/candidat par
plateforme après extraction conservent tous les faits hors CPU et 192 arrivées
bornées.21 entrées de benchmark liées au SDK complet : deux modifiées remesurées
passent,19 identiques gardent leurs preuves datées. Cache ULP : −55,91 % IR sur le
même refus, sans gain CPU global revendiqué. [Cinq catégories et limites](test/benchmarks/reports/ground-prediction-gate-20261020/README.md).
Le garde à distance nulle et le freinage généralisé rejeté après régression Recast
conservent [leurs preuves](test/benchmarks/reports/ground-zero-distance-repair-20261020/README.md).

23 variantes privées supplémentaires ne donnent pas de remplacement global
qualifié : le freinage seul termine 50/50 mais perd Recast au plafond 1800. Le
témoin hors ligne sélectionne 47 résultats du suivi livré et trois du freinage ;
50 fins, Recast 1799/1800, 17 145 cordes et842 170 paires fixes exactement séparées.
Le cumul maximal calculé de préparation est 695 pas physiques par diagnostic,
sous son plafond original ;ledger vivant,callbacks,échéance,transfert du
contrôleur et publication ne sont pas qualifiés par ce témoin seul.
[Campagne et témoin](test/benchmarks/reports/ground-stoppable-preview-20261020/README.md).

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
Diagnostic sur les états réellement arrêtés : en ordre direct/inversé à 128,
la première cible est occupée par un autre membre ; en mélange à 128, le quatrième
candidat rencontre cette même cause. À 256, direct/inversé épuisent les 14 272 pas
restants après 23/27 candidats complets ; le mélange échoue spatialement après
trois candidats, sans cible occupée. Les six refus à un ordre sont conservés.
Le noyau saute maintenant le sous-arbre d'un préfixe géométriquement refusé sous
contrat de réutilisation : 5 038 comparaisons exhaustives, même premier ordre
admissible, trois ports publics et aucun remboursement ni nouveau réglage.
Le tableau des refus conservés disparaît ; ordres/candidats/certificats restent
distincts. [Cinq catégories et limites](test/benchmarks/reports/rested-routability-20261022/README.md).
Le diagnostic est affiné aux véritables frontières de récupération : après
freinage réel, les trois ordres ont respectivement 15/41/39 membres encore à
préparer. Les trois admissions refusent leurs tubes initiaux avant tout ordre,
candidat ou pas de prévision. Les couples signalés sont séparés d'environ
0,6001 m pour 0,60 m de rayons corporels cumulés et 0,70 m de tubes demandés.
Le certificat natif conserve maintenant ce premier couple dans
`initialConflict`, partagé C++/C/Java et rapport Studio en ABI 1.138 : aucune
nouvelle recherche de collision dans les consommateurs. Les indices désignent
les entrées capturées membres/fixes, pas des candidats retenus sur refus.
[Cinq catégories et limites](test/benchmarks/reports/cohort-spatial-dependencies-20261022/README.md).
L'essai explicite de sphères d'avoidance avec marge préserve l'admission
initiale mais régresse : terminaux 61/23/25 → 13/9/9 et événements d'arrivée
26/15/21 → 9/8/8 aux mêmes 3 600 pas. Variante exclue, aucun réglage livré.
Le raffinement Ground retenu partage maintenant le noyau de propositions du
provider : portions empruntées du corridor dirigé choisi, sans autre recherche,
backend ou plafond d'expansion. Le refus de filtre est identifié sans comparer
son message ni répéter son callback. 96 variantes, 12 cas de portions de
corridor, refus/contrôles/mémoire, 25 contrats Windows et 36 Linux avec
Java/FFM/publication passent ; les neuf historiques conservent leurs faits.
Les trois catalogues réels atteignent désormais 79/86/84 routes préparées,
puis refusent leur plafond commun de 65 536 points sans publication. Ces routes
incluent des alternatives, pas autant de membres complètement préparés.
La dette de couverture des bases est corrigée dans le noyau commun Engine/Studio :
bases complètes avant les alternatives, reçu natif des membres/points et limite
optionnelle prouvée, ABI1.139. Douze refus deviennent36arrivées par OS sous les
mêmes grants ; les trois anciens catalogues à64 qui atteignent désormais CBS
restent refusés pour conflit. [Cinq catégories et limites](test/benchmarks/reports/catalog-base-cohort-20261023/README.md).
Prochaine action : utiliser ces reçus pour distinguer couverture spatiale du
catalogue fini, coordination refusée et routabilité sur les états réellement
arrêtés. Conserver crédits cumulés, marges, permissions et plafonds utilisateur ;
aucune relance ou hausse implicite.
[Cinq catégories, comparatifs et limites](test/benchmarks/reports/retained-waypoint-refinement-20261022/README.md).
Les neuf grands Ground restent ouverts, sans nouvelle case cochée ; préserver
corps garés, marges, permissions, quotas et événements historiques.
Réutiliser les réservations/captures/transactions ; séparer certificat de courbe,
prévision et admission collective, sans imposer le contrat des formations mobiles
aux routes indépendantes. Ne déplacer aucun agent garé, ne relancer implicitement
aucune tentative ; contractualiser la récupération physique après révocation.
Les neuf grands refus Ground restent ouverts, puis incrémental/fields, formations
et GPU. Aucune nouvelle case close ni qualification mémoire/GUI globale.

La récupération régressive reste retirée :
[contre-exemple et restauration](test/benchmarks/reports/ground-owned-recovery-20261019/README.md).
Les [preuves de faisabilité conditionnelles](test/benchmarks/reports/ground-route-feasibility-20261019/README.md)
ne valent pas intégration. Le gain de préparation d'intervalles reste qualifié
dans [son périmètre mesuré](test/benchmarks/reports/interval-neighbor-20261019/README.md).
Parité dédiée des orchestrations physiques C/Java, corps mixtes/inclinés,
autres domaines, modèles pilotés/actions et admission mémoire transversale
restent partiels sous ARCH-001/KIN-001/PUB-001. CBS borné livré dans le
[périmètre accepté](docs/cbs_delivery_scope.md) ; huit grands optimums exacts
hors critères de clôture. PLAN-001/ARCH-001 restent ouverts.
Les contrôles publics du routeur retenu et ses limites antérieures restent documentés dans [leur qualification](test/benchmarks/reports/incremental-cooperative-20261018/README.md).

La table de modes de formation prend explicitement les adresses des stratégies
de largeur : compilation C++20 stricte GCC 13 refusée avant, acceptée après.
Cette correction de déclaration ne qualifie pas toute la navigation Linux.
[Preuve](test/benchmarks/reports/formation-gcc-portability-20261002/README.md).
Le catalogue de génération des alternatives applique la même déclaration
explicite, avec compilation Clang 22/libstdc++ 13 refusée avant puis acceptée.
[Preuve](test/benchmarks/reports/route-catalog-portability-20261002/README.md).
Le test de récupération rend explicite son compteur de préchauffage, sans
changer les pas simulés : Clang 22 refuse avant et accepte après.
[Preuve](test/benchmarks/reports/recovery-loop-portability-20261002/README.md).
Trois contrats de copie scheduler sont rendus portables : la tâche est copiée
au passage de l’API, sans supposer que la bibliothèque standard copie un
temporaire déplacé. Aucun code scheduler modifié ; trois refus avant, trois
passes après. [Preuve](test/benchmarks/reports/scheduler-copy-portability-20261002/README.md).

Les quatre chantiers sont **partiels**. Les services et consommateurs existent ;
la présence d'une API ne garantit ni progression collective universelle, ni
fluidité, ni gain de performance.

| Problème / limite | État et prochaine action | Preuve reproductible |
| --- | --- | --- |
| Orchestration physique CBS | Choix du conflit sous concept, borne commune ; moteur 39 → 22. Temps, sortie, extrémités, occupation, capacité, indices, paires, départs et admissions de recherche séparés ; préparation 125 → 11. Composition mémoire RAII stable, pic PMR dans le framework ; A11 intégré dans ce périmètre, audit global ouvert | [Composition mémoire A11](test/benchmarks/reports/cbs-memory-composition-20261003/README.md), [paires](test/benchmarks/reports/cbs-pair-contact-20261003/README.md), [contrats A10](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md) |
| Catalogues physiques Volume à 24 agents, aller/retour | CBS livré, ABI1.125 : budget fixe et croissance temps/mémoire sous configuration utilisateur ; palier borné facteur1,25 à1s/64Mio rejoué sur huit catalogues24,192 arrivées sûres. Décision utilisateur du14octobre : résolution des huit grands optimums exacts retirée des critères de clôture. Leurs refus au quota historique1M/4096/64Mio et lors des essais datés à1s/5s restent des limites documentées, avec les régressions conservées. Préparation séparée de la durée CBS, contrôle coopératif et physique hôte externe non qualifiée. Routage retenu : entrées et sorties compactées derrière le même contrat de données/projection pure, buffers au ledger, vues constantes, ordre/ownership/snapshots conservés, anciens stockages imbriqués retirés ; aucun réglage ou ABI ajouté. Dernier lot sortant : 3,049,893→766,987 allocations (−74.85%),562768–1688304 octets de routage retirés sur trois cartes, autres champs hors temps identiques. Chrono18.506→19.306s, contrôle19.853s : non-régression, aucun gain CPU global robuste revendiqué. Cinq catégories :45 variantes de publication/ordre/ownership/admission,GCC-Clang UBSan et522 observations identiques,191 contrats dont102 Studio/24 scènes,C++/C/Java-FFM/publication,Recast édité aller/retour,21 anciens contrats/comparatifs et192 arrivées passent dans ce périmètre. [Preuves actuelles et profils](test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md). [Contrat partagé et entrées](test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md), [budget dynamique et limites](test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md), [palier réaliste](test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md). Périmètre de livraison CBS borné accepté et clos sur ces huit catalogues ; facteur et budgets restent choisis explicitement par l’utilisateur. Prochaine action PLAN-001 : reprendre les blocages locaux Ground de congestion/réservations, puis les autres chantiers dans l’ordre convenu. Les optimisations futures de préparation/recherche répondent à un coût produit mesuré, sans exiger l’épuisement de toutes les pistes ni un optimum exact sur ces huit cas ; préserver corpus édités aller/retour, anciens benchmarks et consommateurs Studio. Le diagnostic CBS daté attribue68,75% du travail aux deux bornes ; [attribution](test/benchmarks/reports/cbs-work-refresh-20261012/README.md). Critère de livraison : plans bornés certifiés sur le catalogue fini, sécurité, paramètres utilisateur, mémoire et non-régression dans le périmètre qualifié. Le mode exact reste public avec ses garanties conditionnelles et refus explicites ; aucun fallback silencieux, défaut, seuil ou ABI modifié. [Périmètre accepté](docs/cbs_delivery_scope.md). Les huit exacts ne deviennent pas des arrivées certifiées et leur retrait du périmètre ne démontre aucune impossibilité de calcul. PLAN-001/ARCH-001 restent ouverts, sans qualification globale des boucles, GPU ou autres familles. | [Caches et partitions](test/benchmarks/reports/cbs-cache-effects-20261009/README.md) |
| Foules locales Ground | Coopération locale livrée dans son périmètre fini ; neuf grands refus locaux toujours ouverts. Les propositions stationnaires corrigent deux extrémités isolées sous les plafonds existants ; 50/50 routes,47/50 suivis indépendants après anticipation réelle ; trois refus de commande restent ouverts. Six grands replays conservent 26/15/21 arrivées selon l’ordre ; aucun gain collectif ni renouvellement de ledger qualifié. Préserver précision, physique et issues individuelles. Réparation face aux nouvelles occupations, parité des orchestrations C/Java, topologies à huit, corps mixtes/inclinés et physique hôte restent à qualifier ; les grands catalogues ont leurs refus distincts de préparation/coordination. | [Extrémités, cinq catégories et limites](test/benchmarks/reports/ground-endpoint-visibility-20261019/README.md), [Neuf refus locaux](test/benchmarks/reports/ground-historical-cooperation-20261019/README.md), [Réservations initiales](test/benchmarks/reports/ground-initial-reservations-20261018/README.md), [Corps/ports](test/benchmarks/reports/ground-capsule-binding-parity-20261016/README.md) |
| Fluidité des formations | 20/28 : 8/8 arrivées ; retour Volume 28 rejoué : 104,65 s simulées et 983 091 contrôles (ancienne mesure 980 494). Réduire les arrêts et qualifier les capacités mixtes/tiers mobiles | [Formation 28](test/benchmarks/reports/formation-budget-20261002/README.md) |
| Modèles/actions combinés | Interruption, reprise et arbitrage sont livrés dans les contrats exercés ; élargir les combinaisons, échecs hôtes et observations périmées. Les contacts dépendent du modèle fourni | [Actions physiques](test/benchmarks/reports/physical-actions-20260929/README.md) |
| Routage incrémental / champs | LPA*, D* Lite et graphes fins intégrés ; capture 96³ sous 512 Mio. Restent coût des prévisions froides, foules contraintes et mémoire hors buffers. Le calcul différé Studio existe déjà | [Capture](test/benchmarks/reports/fine-volume-storage-20261001/README.md), [suspension de frame](test/benchmarks/reports/studio-intent-step-20260929/README.md) |
| GPU | Vulkan Bellman–Ford matériel livré ; CPU pour LPA*/D* Lite, construction terrain et réparation. Aucun gain global établi sur Adreno ARM64 ; autres matériels/plateformes non qualifiés | [Contrat](docs/gpu_routing.md), [replays](test/benchmarks/reports/gpu-replay-20261001/README.md) |
| Résidence, lots et carving | Leases automatiques des corridors, cache de build Ground, consommateurs Studio, débits/pics des lots restent à qualifier/raccorder ; carving géométrique dynamique non livré | [Résidence](docs/terrain_residency.md), [lots](docs/path_batches.md), [actions](remaining.md#planification-avancee) |

L'admission Studio consomme maintenant le témoin natif de conflit du catalogue
pour essayer les autres affectations configurées. Régression rouge avant,
quatre cas de cible occupée Ground/Volume aller/retour verts après ; les scènes
Ground finales passent de 6/8 à 8/8 sans changement d'entrée. Douze scènes sur
quatre terrains : 36 arrivées, audits de séparation continus conformes. Huit
grands graphes fins Volume refusés à 65 536 nœuds vérifient un arrêt explicite
avant mouvement ; les quatre scènes Volume réussies sélectionnent le mode
ordinaire explicitement. Contrats 35/35 et Java/publication, anciens consommateurs
5/5, Studio élargi 10/10 et benchmarks séparés 21/21 passent. Aucun gain ni
progression universelle annoncé. [Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Lot antérieur : pression spatiale autour des départs/buts partagée Engine/Studio,
62 scènes / 236 arrivées. Les anciens retours Volume avec mur et les deux
catalogues à 12 passent, sans relâcher les quotas. Sur un croisement contrôlé,
coût de récupération +6,8 %, dans la garde de 10 % ; aucun gain de vitesse annoncé.
La pression guide les alternatives ; seul CBS certifie leur séparation physique.

La fusion des branchements est **rejetée** : dix contrats passent, mais aucun
cas à 24 n'est résolu et le retour à 12 consomme davantage. Les sources livrées
ont été restaurées. Ne pas réintégrer ce prototype comme un correctif acquis.
Les autres essais et contre-exemples restent dans leurs rapports, notamment
[catalogue incompatible](test/benchmarks/reports/catalog-feasibility-20261002/README.md)
et [admission simultanée rejetée](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md).

Clôture : corriger les refus ou établir leur impossibilité sous le contrat,
tester variations de géométrie/échelle/ordre/capacités et anciens consommateurs,
mesurer coût/mémoire, garder les contrats C++/C/Java/Studio alignés. Les catalogues
CBS finis ne prouvent pas l'optimalité parmi tous les chemins géométriques possibles.

<a id="stream-001"></a>
## STREAM-001 — Support des coutures et parité streaming

Le [producteur d’ancres Ground](test/benchmarks/reports/ground-exact-anchors-20261029/README.md) ne fusionne plus des points distincts par proximité : le coin exact et sa corde restent soutenus. Rouge final conservé puis 1 296 nouvelles requêtes gardées/anciens contrats par OS, six consommateurs directs, mémoire et benchmark Ground passent. Deux préparateurs physiques désormais12/12 allers-retours par OS ; linéaire et contrats corporels globaux restent ouverts sous KIN-001. Cinq complexités héritées identiques restent à décomposer avec ARCH-001/LINT-002 ; ni suppression ni seuil relevé. Aucun certificat, budget ou défaut relâché.

L'[extraction des ancres du funnel](test/benchmarks/reports/ground-funnel-anchors-20261025/README.md)
est corrigée dans le propriétaire Ground : les fins de segment ne sont plus
décimées comme des échantillons intérieurs.48 variantes rouges/vertes,24 contrats
Ground et13 ports/FFM/publication par OS ; les trois corpus Ground historiques
passent par OS. Admissions linéaires18/20→20/20 sans modifier MotionPlan ;9416points
et9396segments du corpus plat sont couverts en XY.64 contrôles d'oracle, trois
unités strictes et2779343 allocations/libérations propres. Les corps, l'exécution
des actions et la dynamique hôte restent à qualifier au-delà de ces parcours.

L'[assemblage des portails continus](test/benchmarks/reports/continuous-portal-endpoints-20261025/README.md)
retient les endpoints natifs avec leurs métadonnées, sans réinsérer le représentant
théorique. La case d'attribution des jonctions est close dans son corpus ;
les anciens refus269→2 Windows et33Linux restent dans cette preuve datée.

La [réparation des endpoints d'action](test/benchmarks/reports/ground-action-endpoints-20261025/README.md)
partage le calcul géométrique dans le noyau Query et l'applique avant rayon/publication.
L'ancien helper et son en-tête sont supprimés ; les vues de liens reflètent les
endpoints attachés. Régression à deux triangles :512refus→0 sur2304contrôles,
26contrats Ground/12ports/FFM/publication par OS, revue5unités et677332allocations
libérées sans erreur. Les objets restent identiques après réparation des imports.
Dernier audit complet Linux : **0/281073 points refusés sur1536comparaisons**,
six configurations strictes passantes ; trois corpus Windows stricts passent.
Les29captures plates restent identiques avec20/20admissions ;60correspondances
debug/actions exactes. Aucun endpoint déplacé après publication,
aucune tolérance élargie ni substitution monolithique. L'ancien audit2110/281877
reste une preuve datée.

La [comparaison complète des écarts](test/benchmarks/reports/ground-route-comparison-20261025/README.md)
capture les six extras et 45 différences de nombre d'actions par OS, avec les mêmes
compteurs que les audits complets. Les 68 occurrences d'action correspondent aux
liens attachés ; 16 772/16 774 cordes continues sont couvertes exactement en XY.
Le graphe retenu/Dijkstra confirme quatre composants monolithiques disjoints,
même aux endpoints streamés ; les deux extras après édition changent de projection
et ces endpoints sont joignables dans le monolithique. Deux variantes conservent
6,6833 mm de différence de longueur entre OS. La case de comparaison est qualifiée,
les corrections de connectivité/coutures et la qualification corporelle restent ouvertes.
L'union XY de toutes les plages ne certifie ni hauteur, étage, corps ni exécution.
L'[origine raster est isolée](test/benchmarks/reports/ground-raster-frame-20261025/README.md)
sur les quatre extras initiaux : mêmes géométrie et grille, 0,15 m de phase Y change
la joignabilité ; 288 demandes/Dijkstra et 108 constructions à six triangles
identiques par OS, trois partitions concordantes. Le [repère planaire retenu](test/benchmarks/reports/ground-raster-owner-20261026/README.md)
est maintenant intégré avec captures propres à chaque résolution et union exacte.
Ground possède le calcul pur ; le stream retient l'origine au premier commit
réussi, même vide, jamais sur refus. Les régressions d'intention/bornes restent
passantes ; 48 variantes, 135 préparations par OS et 8 100 cas numériques, 24
contrats Ground puis 14 natifs/ports/FFM/publication par OS, revue et mémoire passent.
843 739 allocations libérées, zéro erreur/octet vivant. Extras 6→4 : quatre
initiaux corrigés, même paire projetée après édition en marche et avec liens ;
les endpoints streamés sont joignables dans le mono. Actions 45→37, zéro perte
ou hors-support sur 1 536 comparaisons par OS ; trois points de différence entre
OS conservés. Le profil du premier surcoût refusé motive le cache dense O(T) et
l'union exacte. 19 ELF/20 objets identiques, 21 gardes et huit triplets passent ;
maximum interne 174,576 ms sous 320, surcoût total +6,1 % sous +10 % inchangés.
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
ARCH-001/REG-002 restent partiels.

[Audit strict et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md),
[endpoints](test/benchmarks/reports/junction-endpoints-20260914/README.md),
[coutures avec actions](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
Les deux réparations Ground du 28 septembre ont leur [preuve distincte](test/benchmarks/reports/retained-load-20260928/README.md) ; elles ne requalifient pas cet audit complet.
Les refus temporels historiques relèvent aussi de REG-002.
Le fichier utilisateur historique de capture n'était pas disponible lors du
diagnostic ; les corpus Recast versionnés permettent de poursuivre indépendamment.

<a id="kin-001"></a>
## KIN-001 — Continuité dynamique et certification corporelle

Le [contrat de progression de formation](test/benchmarks/reports/formation-progress-contract-20261103/README.md) corrige le succès scalaire nul du témoin mixte :2,98023224e-8 atteints au repos
en trois pas, au lieu d'un succès en un pas à l'origine. Les tolérances absolues
recopiées sont retirées de l'axe synthétique ; endpoint exact ou refus partagé,
sans changer les défauts, profils ou budgets. L'assemblage de contournement et
deux contrôles concurrents sont supprimés.30 variantes/cinq catégories par OS,
neuf seuls CTests directs et11 010 anciennes lignes Lab exactes ; premier candidat
régressant sur suivi continu conservé puis réduit. Cinq revues strictes passent ;
les [phases privées du candidat](test/benchmarks/reports/formation-candidate-phases-20261103/README.md) et la décomposition de fixture résolvent désormais les deux constats cognitifs
`buildMovingFormation`53 et `supportedPlacement`32, sans déplacement de stratégie
ou nouveau propriétaire. Quatre seuls CTests par OS,34 anciennes lignes exactes
et quatre revues strictes/cognitives propres. Les autres dettes ARCH-001/LINT-002
restent ouvertes. Pas de qualification générale de tous les
extrêmes flottants, ni de parité publique du backend physique joint privé.
La [parité ciblée C/Java](test/benchmarks/reports/formation-progress-public-20261103/README.md) couvre désormais trente cas/cinq catégories par port/OS, avec12 programmes à
deux membres rejoués après fermeture des entrées et18 refus natifs conservés.
Contre-épreuve de six petites corrections par port/OS, propriétaire courant
restauré/recompilé exactement, bibliothèques C/Java identiques pour chaque phase.
La [publication Studio commune](test/benchmarks/reports/studio-formation-publication-20261103/README.md)
remplace la boucle des formations : admission des traces/synchronisations sous le
propriétaire motion, chaînes/états terminaux préparés puis échangés sans allocation.
Quinze balayages/cinq catégories par OS corrigent24 publications partielles :96
refus avant publication et15 erreurs de rapport après frame complète, aucune reprise.
Quinze compositions terminales par OS ; quatre CSV exacts/39 JSON conservés hors
CPU et trois faits de workspace. Cinq des six seuls CTests passent par OS.
REG-002/KIN-001 : le [refus hérité au pas471 est corrigé](test/benchmarks/reports/native-nominal-support-20261103/README.md) dans
`IntentStep::needsRecovery` : la préférence inchangée reçoit le même preview de
support que les corrections. Rouge natif et probe causal sur les deux OS, puis
six seuls contrats passants par OS :16 parcours Studio/deux stratégies et36
continuations natives. Aucun retry, défaut ou plafond relevé ; physique externe
non simulée. LINT-002 conserve la fonction de fixture52, exactement identique au
parent ; les nouvelles fonctions et la production respectent le seuil cognitif.
La [préparation Studio est décomposée](test/benchmarks/reports/studio-formation-preparation-20261103/README.md)
dans le fichier existant : capture des membres et conservation des traces sous
admission statique, calcul de quota et publication conservés exactement. Le seul
CPP passe strict/cognitif ; constat35 levé, autres dettes ARCH-001/LINT-002 ouvertes.
Deux seuls CTests par OS, douze Recast à64 MiB, seize CSV exacts/63 JSON hors CPU,
travail/mémoire et111 injections inchangés. Le défaut nominal est qualifié dans
son lot dédié ; le [corpus public C/Java](test/benchmarks/reports/nominal-support-public-20261103/README.md) qualifie90 cas/cinq catégories par port/OS,36 parcours au repos et6 060 frames
strictement identiques. Mémoire/annulation sans publication, quota de travail
avec refus explicite et pas réactif certifié ; quatre contre-épreuves rouges,
noyau restauré/recompilé exactement. Quatre seuls CTests/23 tests Python par OS
et ancien propriétaire Java passent. Suite : neuf refus Ground collectifs
historiques à réexaminer sans relever les budgets ; physique externe ouverte.
Les parcours physiques manquants et la qualification générale restent ouverts.

Le [compte du mouvement réservé](test/benchmarks/reports/reserved-driven-work-20261030/README.md)
ne perd plus les évaluations réelles sur refus de commande/support/réservation :
six pertes natives et une perte C corrigées par OS, sans mouvement applicable
ni publication sur refus. Cinq seuls contrats directs/OS ; le [reçu du noyau/service](test/benchmarks/reports/driven-origin-20261030/README.md)
porte désormais l'origine explicite. Six seuls contrats avant/après par OS, 54
réponses libres réelles et 18 contre-exemples de parking ; aucune qualification
de contact. La [façade est raccordée](test/benchmarks/reports/engine-driven-origin-20261030/README.md)
avec publication du reçu après sa commande finale ; 18 refus d’entrée, deux corps
masqués, 16 variantes d’action et quatre attentes de worker par OS. Les
capacités de réalisation physique restent ouvertes après transport C++/C/Java/Studio. Le [contrat C++](test/benchmarks/reports/driven-public-contract-20261030/README.md)
porte maintenant les mêmes faits avec les surcharges Motion/Service/Engine ;
trois accès privés supprimés, aucune donnée ajoutée aux anciens résultats.
Les six contrats directs et trois consommateurs sans accès interne passent
sur chaque OS ; cela ne qualifie pas le contact. Le [transport C séparé](test/benchmarks/reports/driven-receipt-abi-20261030/README.md)
expose maintenant ces faits par trois ports ABI1.141, sans toucher aux layouts
imbriqués V1. Cinq seuls CTests et dix tests de sélection par OS ; catalogue
Java et parcours historique également qualifiés. Les96 erreurs de contrôleur,
huit suffixes et huit corps Engine masqués par OS sont conservés. Le [reçu Java](test/benchmarks/reports/java-driven-receipt-20261030/README.md)
est maintenant exposé et qualifié : trois résultats historiques conservés,
24 comparaisons contrôleur et huit Engine par OS ; quatre arrivées et quatre
interruptions acquittées par OS. Trois gardes directs et onze tests de sélection
par OS. La complétion suivie d'un pas modèle décrit ce dernier producteur ;
l'acquittement au repos a sa propre origine. Le [raccord Studio](test/benchmarks/reports/studio-driven-receipt-20261031/README.md)
transporte maintenant les faits avec le candidat et le corps publié, puis ses
captures/rapports, sans état parallèle de dernière origine. Sept contrats
avant/après par OS,53 JSON régénérés et douze tests de sélection par OS ;
seul le témoin composé est rejoué après son comptage final. Le stockage
effectivement chargé augmente de48 octets par slot, plafonds inchangés.
Douze unités strictes passent ; scores hérités27/134 en production et48/35/129
en tests reproduits à l'identique sous ARCH-001/LINT-002. La différence de deux
frames sur les deux parcours inversés Linux était déjà présente à la référence.
Le [consommateur physique Lab](test/benchmarks/reports/lab-public-origin-20261031/README.md) ne référence plus
l’accès privé supprimé : échec de compilation reproduit par OS, seul agent/body
rejoué ensuite ;142 lignes historiques identiques par OS, revue stricte/cognitive
propre et aucune entrée interne dans les commandes de compilation. Les contrôles
de capture/repos/réveil et54 réponses libres gardent leurs contre-exemples.
Le [rejeu complet du solveur](test/benchmarks/reports/lab-contact-replay-20261031/README.md) correspond aux1170
pas réels par OS, cinq catégories/90 variantes ;1710 prévisions,90 rollouts de
six pas,90 captures détachées et source vivante inchangée. Les captures334–814
octets excluent monde/géométrie/jobs/allocateur ; aucun gain mémoire total.
L’horloge et les propriétés externes restent des préconditions explicites.
L’[extraction du driver](test/benchmarks/reports/motion-driver-rollout-20261031/README.md) est qualifiée :
`IMotionDriverRollout` reçoit la vue synchrone de fit ; l’entrée modèle compose
son adaptateur stateless sur pile. Objectif/recherche conservés, travail avant
chaque intégration, exceptions/refus sans reset. Deux seuls CTests avant/après
par OS puis seul modèle final, 13 tests Python exacts, 36 traces et CSV identiques.
Deux unités strictes dans ce lot parent ; le constat58 est désormais corrigé par
le [noyau partagé](test/benchmarks/reports/motion-control-search-20261031/README.md), sans changer l’algorithme.
Huit triplets contrôlés par OS : variation interne médiane −1,0 %/+1,4 %, références
stables et limites inchangées. Ni gain CPU ni qualification des 21 benchmarks.
La [préparation physique commune](test/benchmarks/reports/lab-step-context-20261031/README.md) est qualifiée : source et temps explicites,
commande privée en valeurs, admission statique substituable et unique application
World. Quatre seuls CTests par OS et cinq catégories ; douze CSV identiques et
149 JSON/NDJSON conservés hors deux métriques CPU. Ancien bloc/commande Jolt retirés.
Le [propriétaire de contexte](test/benchmarks/reports/lab-context-owner-20261031/README.md) remplace maintenant le PIMPL couplé à World :
backend Jolt privé non déplaçable et orchestration statique commune. Même allocation,
ordre des champs/lease/destruction et opérations ; quatre seuls CTests par OS,
cinq catégories18/24/36/18/18 et 24 blocs conservés. Ancien chemin retiré, revues
stricte/cognitive des trois unités propres. Pas de budget de workers déduit.
La [capture fermée privée](test/benchmarks/reports/lab-branch-state-20261031/README.md) possède maintenant solveur/propriétés externes,
observations et horloge ; rejeu sur worker fourni, jamais sur World vivant.
90 variantes dans cinq catégories, 540 pas réels et 1 620 pas de branche par OS ;
cinq seuls CTests et 14 tests Python de sélection. Observations périmées, stockage,
travail, clock, poison et reçu physique en échec gardent leurs refus. Le quota
mémoire couvre métadonnées/payload seulement ; worker Jolt, géométrie et RSS restent
hors portée. Travail cumulatif en opérations, sans remboursement à destruction,
distinct des crédits modèle/solveur/CPU. Le [raccord privé au vrai ajusteur](test/benchmarks/reports/lab-driver-branch-20261031/README.md) utilise maintenant la branche possédée : 90 variantes et 15 fits physiques par OS.
Source/gravité fermées liées exactement ; refus et reçus réels conservés.
Objectif/recherche/stateless inchangés.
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
Suite : qualifier le consommateur Studio de formation et ses corrections initiales.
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

Revue ARCH-001/KIN-001/LINT-002 : prepareMovingFormation garde une complexité42
héritée, sur un fichier identique à la référence. Son ownership lié, puis reset
ou échec, suffit à refuser l’ancien reçu individuel ; aucun correctif redondant
conservé. Décomposer ce propriétaire lors de sa tranche formation, sans relever
le seuil25 ; preuve dans le rapport d’acquittement observé.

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
restent ouverts ; compteur128/222 inchangé. Aucune récupération arbitraire d’exception ou capacité publique qualifiée. Pas
de parking/contact SDK livré. API/ABI/défauts/budgets publics conservés.
Les capacités physiques publiques restent à raccorder ; aucun nouveau mode de navigation.
Le probe de layout garde son `main` cognitif29 hérité, reproduit à la référence ;
constat ARCH-001/LINT-002, sans prétendre une revue cognitive globale passante.
Le scratch du lot est archivé puis retiré. L'inventaire WSL conserve onze
bibliothèques versionnées héritées :1.141 courante et1.140 de comparaison
restent nécessaires ; neuf versions plus anciennes attendent une revue des
références actives avant suppression sous ARCH-001, sans nettoyage aveugle.

Les [entrées World possédées](test/benchmarks/reports/lab-owned-inputs-20261029/README.md), l’[observation d’actuation](test/benchmarks/reports/ground-response-composition-20261029/README.md) et la [lecture géométrique actuelle](test/benchmarks/reports/ground-contact-source-20261030/README.md) gardent leurs limites. La [configuration/admission d’actionnement](test/benchmarks/reports/lab-actuation-config-20261030/README.md) migre cinq composantes de gravité/amortissement/plafond vers le schéma et les choix utilisateur, avec défauts et baseline164 inchangés ;49 clés Lab ont un catalogue partagé. Trois mondes aux défauts historiques,18 mondes/72 pas libres,15 refus d’entrée/intervalle,5 refus numériques avant Update et15 variantes d’ownership par OS. Quatre parcours composés par OS : deux arrivées591/593, clamp nul incomplet après2400 updates réels, réponse débordante refusée avec zéro update/temps ; aucune pose ou vitesse appliquée par le garde. Ancien World :129 contrôles en échec et arrivée591 malgré clamp nul ; ancien lecteur ignorant le choix explicite. Six seuls CTests directs et13 tests Python par OS passent ; nouveaux parcours rejoués seuls après corrections de fixture, quatre unités C++ qualifiées en revue dans leurs cohortes conservées. Les36 CSV physiques Windows et17 captures ordinaires par OS restent identiques hors deux métriques CPU. Le [diagnostic des deux hôtes](test/benchmarks/reports/ground-execution-gap-20261030/README.md) reste valide : linéaire physique7 refus/5 plafonds,0/12 allers-retours, modes7/8 chacun12/12 par OS ; les7 poses sont aussi refusées par la surface baked complète. Le [raccord par modèle libre](test/benchmarks/reports/ground-driven-bridge-20261030/README.md) reste expérimental Windows : 54 essais isolés reproduisent la réponse libre via les contrôles choisis, 30 contre-exemples si la vitesse prédite est réinjectée au servo. Les 36 parcours composés restent incomplets, malgré zéro perte de support observée ; 8 différences de réponse sur 46 874 pas. Ce raccord ne remplace pas les modes7/8 historiques qualifiés. Un seul CTest Ground passe, 12 CSV plats identiques ; aucun modèle de contact ni passage global livré. La [préparation/application du pas](test/benchmarks/reports/lab-step-preparation-20261030/README.md) est maintenant séparée dans World : commande complète privée ou refus typé, puis application/observation uniques sous le même appel sérialisé. Cinq seuls contrats Lab par OS et revue stricte/cognitive World passent ;48 CSV par OS identiques, cinq autres captures identiques hors deux champs CPU. Aucun nouveau port, défaut, mode ou grant retenu ; refus linéaires conservés. Le [contrat de parking/réveil](test/benchmarks/reports/physical-parking-20261030/README.md) qualifie cinq catégories de18 variantes par OS dans le seul agent/body, avec revue stricte/cognitive propre. Sans promesse, exception du modèle et rollback ; capture native advanced sans modèle,18 contrôles retenus insuffisants au servo ; repos réel, petit réveil et équilibre libre actif distincts. La documentation limite la correspondance contrôle/réponse au pas ajusté au modèle. Constat restant : provenance de l’actionnement distincte du statut d’achèvement. La [préparation du corps piloté](test/benchmarks/reports/driven-body-owner-20261030/README.md) est extraite : candidat privé avec origine modèle/parking, refus sans candidat gardant son compte de travail renvoyé ; aucun contrôleur, oracle ou hôte dans ce calcul. Suivi, validité, support et publication restent chez leur propriétaire. Six contrats directs avant/après par OS ont les mêmes sorties natives ; revue stricte/cognitive propre,22 tests du seul module Python de sélection à la référence. Statuts/API/ABI/défauts et comportement conservés ; aucune nouvelle capacité de contact. La [provenance des certificats du pas](test/benchmarks/reports/driven-step-stamp-20261030/README.md) est maintenant fournie par le propriétaire qui prépare le mouvement, avant changement de curseur ; le choix par `modelSteps` est retiré. Douze variantes par OS corrigent huit certificats erronés sur la référence ;36 refus/exception/quota gardent une sortie de certificats vide. La préparation d’action pure et la classification de frame restent séparées de l’admission. L’origine d’actionnement modèle/parking/action/attente reste à raccorder au consommateur physique avec la parité requise avant toute exposition publique ; ce reçu de terrain ne constitue pas ce nouveau contrat. Autres paramètres Lab, contacts/corps/mutations et couplage des en-têtes générés restent sous ARCH-001 ; aucun passage global, nouveau mode SDK ou modèle de contact livré. Aucune case close.

L’[hôte corporel Lab](test/benchmarks/reports/ground-compact-body-20261029/README.md) refuse les six paramètres d’agent non finis et utilise la construction Jolt validée : demi-hauteur nulle représentée par une sphère, sans branche de forme dupliquée. Rouge conservé puis18 refus/18 parcours physiques par OS,576 maintiens et72 refus de commande ; trois seuls CTests par OS puis seul contrat corrigé, trois unités strictes/cognitives propres. Les12 CSV Ground plats par OS sont identiques au parent ; aucun budget/défaut changé. 9 611 797 octets Windows clos retirés après archivage vérifié, scratch Linux retiré. Les [ancres Ground exactes](test/benchmarks/reports/ground-exact-anchors-20261029/README.md) conservent les deux préparateurs à12/12 allers-retours par OS ; linéaire toujours7 refus/5 plafonds, Recast24/32 dans ce lot parent. Physique continue/nette, parcours Engine d’autres corps et mutations restent ouverts. Le [contrat des scalaires Lab](test/benchmarks/reports/lab-scalar-validity-20261029/README.md) ferme les cinq admissions non finies restantes : 23 float directs inventoriés,69 refus et20 bornes par OS ; trois seuls CTests,18 parcours corporels/576 maintiens/72 commandes refusées par OS et12 CSV Ground identiques au parent. Deux unités strictes/cognitives propres. Défauts Lab manuels et représentabilité des calculs dérivés restent ouverts. La [capture post-update](test/benchmarks/reports/lab-update-observation-20261029/README.md) est partagée par initialisation et pas terminés, avant le retour d’erreur :288 variantes/252 échecs tardifs par OS, zéro état périmé, 576 refus avant backend. Le même test avec l’ancien objet retrouve252 états périmés ; quatre seuls CTests Lab par OS, revues stricte/cognitive et catalogue de scopes passent. Les12 CSV Ground restent identiques ; une coordonnée d’obstacle procédural corrigée d’un ULP. Le [Runner et son témoin partagés](test/benchmarks/reports/lab-runner-composition-20261029/README.md) sont qualifiés : mêmes sources et objets Runner/télémétrie par OS, cinq seuls CTests Lab,591 updates pour591 pas dans le parcours composé normal et revues des trois unités de test propres. Le CLI reste sans wrapping. L’extraction reste sans changement de sémantique ; le reçu/horloge est qualifié dans le lot dédié. Le [reçu physique consommé](test/benchmarks/reports/lab-step-receipt-20261029/README.md) est qualifié dans LabRunner : 14 parcours d’échec et288 variantes par OS, temps/frames/événements et finitude réels conservés, six refus typés avant Update sans temps consommé. Rejeu du seul objet original :14 erreurs de finitude et13 de temps/frame/événement, toutes corrigées ;12 CSV Ground et télémétrie historique identiques par OS. Cinq seuls contrats Lab par OS, strict final des quatre unités ; runLab cognitif86 hérité reste sous LINT-002/ARCH-001. Saturation réelle des caches, contacts/mutations, autres corps et dynamique nette restent ouverts. Le [garde des includes](test/benchmarks/reports/cmake-include-directories-20261029/README.md) partage désormais les répertoires de sa portée immuable : 11 424 résolutions identiques, REAL_PATH15 148→268 dans le helper et trois probes supplémentaires dans l’inventaire ; 22 tests sélectionnés par OS (quatre skips Windows, aucun Linux), configurations réelles passantes. Configuration Linux instrumentée490,7→297,6s sur une seule paire, sans qualification CPU/globale. Les23 Mo logiques de scratch Windows fermé sont archivés puis retirés après vérification ; aucun scratch Linux du lot ne subsiste, références actives préservées. Pas de campagne Native/Java/Studio/benchmark pour ce lot Lab ; compteur128/222 inchangé.

Le [défaut de suivi Recast](test/benchmarks/reports/tracking-curvature-capture-20261028/README.md) est corrigé dans son
périmètre : plafond de courbure future à la distance du virage, puis conservation
d’une capture exacte admissible dans la région finale. Les 32 situations de la
référence reconstruite passent de 20 à 24 arrivées, sans perte ; quatre trajets
aller/retour et monde édité récupérés au plafond original. Les 32 routes sont
identiques, dix seuls CTests passent par OS avec 162 cas de courbure, 216 captures
et 12 frontières numériques. 29 220 observations par OS sous V/A/J stricts et
commande/préférence/publication identiques, sans epsilon. Aucun arrêt instantané,
retry ou quota ajouté ; les étapes de capture restantes ne déplacent pas le corps.
Revue stricte et mémoire du nouveau test propres ; cognitifs hérités 26/71 ouverts.
Quatre parcours Recast-2 incomplets et quatre routes indisponibles restent hors
réussite. Les autres coefficients/plages extrêmes ne sont pas qualifiés par les
12 frontières du seul producteur. Les [anciennes variantes](test/benchmarks/reports/tracking-contact-refusal-20261028/README.md)
restent exclues ; contacts/mutations après publication et autres corps/modèles
restent à qualifier. Aucune clôture de physique globale ou du ticket déduite.

La [représentation corporelle Studio](test/benchmarks/reports/actor-body-representation-20261028/README.md) partage maintenant primitive native, maillage et bornes typées : capsules compactes sphériques, boîtes distinctes, dimensions invalides refusées par un seul propriétaire. 60 variantes/106 refus et 12 contacts analytiques par OS, six sélections Windows ; quatre seuls contrats Windows/trois Linux passent, dont le trafic historique. Ancienne signature et contrôle Jolt dupliqué retirés. Réponse physique, mutations en vol et plages extrêmes restent ouvertes ; compteur128/222 inchangé. Les [requêtes corporelles invalides](test/benchmarks/reports/body-query-inputs-20261028/README.md) sont désormais refusées avant collision Jolt : NaN auparavant retournée sans contact reproduite ; 204 refus par OS (108 ancres, 12 centres, 84 balayages), contacts historiques et 72 variantes de support conservés. Deux seuls contrats par OS et deux unités strictes/cognitives passent ; aucun réglage changé. Contacts physiques et mutations en vol restent ouverts. ARCH-001 conserve aussi la complexité héritée33 de `Runner::reconsiderTraffic` sous garde25 : corps identique à la base, aucun seuil relâché.

L'[adaptateur de contacts Studio](test/benchmarks/reports/studio-body-contact-20261028/README.md)
consomme maintenant le contrat de forme partagé avec l'avoidance : identité
inconnue refusée au lieu de produire une capsule orientée différemment. Les
balayages de paroi/sol et de corps relatifs couvrent capsules, sphères compactes
et boîtes, trois échelles, deux repères/origines et les deux ordres : 48 géométries,
96 paires relatives et trois refus par OS. Deux seuls CTests puis seul test retouché
par OS, revue stricte/cognitive des deux unités passent. Cette preuve
de requêtes ne qualifie aucune réponse dynamique aux contacts. Le consommateur
Recast a reproduit un refus d'arrivée après reconstruction de la base ; ses
trente sorties identiques hors temps restent conservées comme diagnostic. Les
deux causes de suivi sont désormais corrigées dans le périmètre indiqué en tête
de section : 24/32 arrivées et les huit limites explicites, plafond inchangé.

La [provenance des documents Studio](test/benchmarks/reports/studio-document-source-20261028/README.md)
est maintenant distincte de leur version : collision de révisions reproduite,
identité détenue partagée par copies/snapshots, rapports et continuations liés
à leur source. Step/reset étrangers refusés avant cancellation ; publication
asynchrone contrôlée sur origine et destination. Six seuls CTests Windows/cinq
Linux : quatre parcours historiques et huit mutations géométrie/profil par OS,
observations conservées sur refus, 16 équivalences async par OS et six arrivées
applicatives Windows. Les mutations terminent après reset explicite du simulateur,
sans qualification de récupération physique en vol. Éditions publiques toujours
versionnées par l'appelant ; contacts/autres corps restent ouverts. Revue de
douze unités et Memcheck Document propres ; Native et guides historiques identiques.

L'[admission des métadonnées Studio](test/benchmarks/reports/actor-publication-validity-20261028/README.md)
refuse désormais une accélération/support/repère ou un payload modèle/contrôle
invalide avant synchronisation et publication. L'accélération NaN publiée est
reproduite ; garde partagé entre acteur individuel et frame, contrats de valeurs
natifs réutilisés, aucun seuil ajouté. 2 269 refus par OS, six publications valides,
deux seuls contrats directs puis seul test corrigé par OS ; trois revues strictes/
cognitives et Memcheck des deux consommateurs passent. Native inchangé ; contacts,
limites dynamiques, mutations et autres corps restent ouverts. Les
[producteurs Runner ciblés](test/benchmarks/reports/studio-publication-producers-20261028/README.md)
passent maintenant sous ce garde : 24 parcours réservés/huit modèles par OS,
31 556 observations réservées et 6 220/6 216 observations de modèles Windows/Linux,
52 projections historiques identiques. Deux seuls CTests/OS, quatre archives
Native/publication identiques ; aucun nouveau réglage. Les modèles restent
`motion_models_only` et les cinématiques `not_simulated`, verdicts unverified.
Compteur128/222 inchangé : ces lots ne ferment pas la case composite de physique.

Le [cycle multi-providers/actions natif](test/benchmarks/reports/action-composition-20261028/README.md)
est qualifié dans son périmètre discret : même suite Service/Engine, trois
providers, deux actions, 192 parcours complets par OS et dix anciens parcours.
Cinq catégories : aller/retour avec transition stationnaire, refus préacceptation,
remplacement, échec accepté et annulation avec récupération explicite.
Un seul exécutable par OS, revue stricte et mémoire ; production/budgets/ABI
inchangés. La nouvelle fixture reste sous 25 ; l'ancien `exercise` à 53 est
suivi sous LINT-002. Contacts, mutations après publication, autres corps/modèles,
certification Surface/Volume et parité de ces nouveaux parcours restent ouverts.

La [fraîcheur des reprises Studio](test/benchmarks/reports/studio-continuation-validity-20261028/README.md) est corrigée aux deux
frontières : remplacement direct et publication asynchrone. Une capture ancienne
prise avant l'action ne peut plus restaurer son horloge/pose pendant l'action.
Propriétaire d'observation partagé, source immuable unique attachée par SceneJob,
préparateur interchangeable conservé ; refus sans transfert ni retry. 55 mutations
de champs et quatre parcours d'action par OS, cinq seuls contrats Windows/quatre
Linux et quatre parcours applicatifs Windows passent. Neuf unités strictes et
cognitives propres dans ce lot ; Memcheck de l'observation 139/139, zéro erreur.
Les rapports gardent physique non simulée/jerks cinématiques élevés : aucune
qualification des contacts ou des limites physiques d'action par cette correction.
Les [réglages d'action Studio](test/benchmarks/reports/studio-action-settings-20261028/README.md)
ont désormais un propriétaire partagé : six choix issus du schéma, panneau et
codec acteur, scène 11 avec lecture de 10 conservée. Tolérance forcée et plancher
de vitesse retirés ; refus de budget typés, sans écrasement ultérieur de leur
source. Cinq catégories, neuf seuls CTests Windows/huit Linux, quatre parcours
historiques complets par OS ; 1 709 points des guides et quatre bibliothèques
natives identiques. Dix unités strictes passent ; enveloppe et constructeur sous
25. Memcheck du codec 10 558/10 558 propre ; contrôle complet inconclusif sur une
instruction Jolt non reconnue par LibVEX. La [permission de projection et les
défauts de capacités](test/benchmarks/reports/studio-action-access-20261028/README.md)
sont désormais migrés : sept choix d'action, neuf défauts numériques sous schéma,
12 avec lecture11/10. Le calcul pur refuse17 données invalides et vérifie108
frontières ; huit arrivées d'action/deux marches par OS, trois obstacles refusés.
Huit consommateurs Windows puis seul contrat corrigé/enrichi et huit contrats
Linux puis seul contrat enrichi passent ; codec mémoire10 673/10 673 propre.
Autres préréglages, contacts/mutations/corps et jerk restent à qualifier.

Les [matrices composées C/Java](test/benchmarks/reports/ground-action-ports-20261028/README.md) passent sur les deux OS :
144 publications et 240 cas terminaux par port, avec 120 parcours historiques
conservés. Remplacement monolithique possédé, refus du quota public et métadonnées
retenues ; aucun algorithme recopié dans les transports. Trois seuls contrats C
et main Java sélectionné par OS ; archives C++ et bibliothèques C identiques.
Contact hôte explicite, autres corps/modèles, mutations physiques et Studio
restent ouverts. Le mapping existant des ports fusionne staleVolume/noPath en
NO_PATH ; le cycle awaitingPath/failed garde leur distinction dans ces matrices.

Le [témoin de couture des snapshots](test/benchmarks/reports/provider-seam-control-20261028/README.md)
compare maintenant deux vues à la même géométrie sans couture, avec égalité
exacte des commandes. L'ancien attendu de pleine vitesse près du but échoue
déjà sur 598eceed ; il reste conservé. Le contrat complet passe sur les deux OS,
avec les gardes de pleine vitesse autour de la couture maintenues. Les helpers
de fixture extraits passent la revue stricte/cognitive ; aucune modification
du SDK ou qualification générale des actions n'est déduite de ce lot de tests.

Le fitting retire les positions consécutives exactement égales de sa proposition
privée après le callback, avant tangentes/certification. Source, métadonnées,
compte du callback et quota brut restent intacts ; visites non adjacentes conservées,
proposition entièrement stationnaire refusée. 864 variantes et six contrats ciblés
par OS passent ; audit de 360 courbes : 216 échantillons manquants→0 et 288 courbes
sans doublon/122 256 champs flottants bit à bit identiques. Deux unités strictes,
Memcheck et le seul benchmark trajectory contrôlé passent. Les tangentes régulières
mesurées ne prouvent ni C2 ni jerk. Le sampler partagé conserve maintenant les
spans positifs : 1 440 variantes droites et 30 analytiques par OS, six contrats
directs par OS, 360 courbes/149 040 champs flottants bit à bit identiques ; revue,
mémoire et seul benchmark trajectory contrôlé passent. [Preuves numériques](test/benchmarks/reports/trajectory-small-span-20261027/README.md).
Sous-flux/débordements du fitting hors campagne, cusps, transitions entre
providers/actions, perturbations et jerk physique restent ouverts. Le look-ahead
de span retenu stable est qualifié ci-dessous ; poursuivre les enveloppes dans
leurs propriétaires, puis les jonctions entre providers, sans confondre G1 et
continuité dynamique. Le contrat natif du curseur est [qualifié](test/benchmarks/reports/crossed-journeys-20261027/README.md) :
256 parcours croisés/retours proches complets par OS, horizon par défaut,
correction hôte explicite et quatre modes sans fallback ajusté silencieux. La
nouvelle stagnation passe de 4 096 pas sans arrivée au repos au pas 951. Même
tolérance waypoint publique ; quatre contrats directs C++/C par OS, frontières
d'action, deux unités strictes, mémoire et seul comparatif navigation-engine
passent. Les 512 départs/100 boucles et preuves datées de la [fenêtre large](test/benchmarks/reports/ordered-trajectory-window-20261027/README.md)
restent conservés. Le profil précédent reste daté ; aucune nouvelle qualification
Java/Studio ou physique hôte arbitraire. La case locale du curseur est close,
KIN-001/ARCH-001/PLAN-001 et les autres cases de physique/lifecycle restent ouverts.
La [préparation numérique de vitesse](test/benchmarks/reports/velocity-lens-20261027/README.md) est réparée :
inset appliqué une fois, borné par l'intersection ; objectif de repos seulement
si l'ancre de freinage arrondie refuse le certificat inchangé. 108 variantes
permanentes et 16 parcours en S avec deux arrêts/reprises chacun par OS passent,
ainsi que cinq contrats directs par OS, cinq unités strictes, Memcheck et les
deux seuls comparatifs concernés. Les 18 anciens parcours de bordure restent
qualifiés sous leur borne de 600 pas. Les sept anciennes alertes combinées restent
datées ; une requalification contrôlée à la base dab696a8 constate maintenant
59/64→64/64 arrivées cinématiquement valides par OS pour la sonde brute, sans
certificat de monde retenu. Aucune qualification de collisions hôtes déduite.
Le [look-ahead de span retenu stable](test/benchmarks/reports/physical-lookahead-20261027/README.md)
est maintenant qualifié : 384 parcours complets et 768 cycles arrêt/reprise par
OS, quatre familles, trois échelles et deux sens/repères/portées/vitesses/cadences.
Une seconde capture révèle le défaut des décalages indépendants de composantes :
le constructeur commun intersecte maintenant les tranches des sphères, puis
exige le même certificat. Ancien helper métrique retiré, 729 candidats maximum
inchangés ; 216 variantes numériques et 64/64 trajectoires brutes par OS,
cinq consommateurs directs/quatre familles par OS, cinq revues, mémoire et deux
comparatifs concernés passent. Les timeouts ne sont pas transformés en passages.
La case locale du look-ahead est close au contrat du contrôleur ; les actions,
mutations et transitions multi-providers restent aux propriétaires/cases dédiés.
Les producteurs discret et courbe partagent leur contrat privé de proposition ;
[propriétaires](test/benchmarks/reports/curve-tracking-owner-20261027/README.md).
L'[approche ancrée](test/benchmarks/reports/discrete-approach-boundary-20261027/README.md) distingue la cible mobile des frontières réelles :
corner non consommé, métadonnées, endpoint, visibilité raccourcie, rejoin et pli
ordonné. 216 variantes, deux frontières fixes et 576 nouveaux parcours/96 anciens
discrets par OS ; trois contrats directs, quatre revues strictes, mémoire et
trois comparatifs passent. Droite 6 m : 0,5→2 m/s en croisière, 398→145 pas.
Même géométrie/curseur/oracle public sur 512 observations et 32 parcours ajustés
identiques par OS ; aucun appel oracle, état retenu ou réglage ajouté.
La [frontière retenue](test/benchmarks/reports/retained-approach-frontier-20261027/README.md)
corrige ensuite la perte d'approche lors de l'avance du curseur : 96 variantes,
deux rollbacks et quatre contrats directs par OS ; **4/4 arrivées Recast par OS**,
832/5 082 pas avec une action exécutée/acquittée. La feuille isolée atteint le
repos en 1 997 commandes ; l'ancienne immobilisation à 15,0156965 m est conservée.
Le [contrat d'arrêt](test/benchmarks/reports/braking-response-lattice-20261027/README.md)
corrige ensuite les six maintiens : le noyau réparait un arrêt comme un suivi
vers la pose actuelle, ce qui rendait impossible toute correction non nulle.
L'arrêt garde maintenant sa réponse physique ; le même stencil certifie ses
voisins sans objectif de progression. 216 variantes sur trois échelles/axes,
rotations/coordonnées et rayons positifs ou nuls par OS ; 24/24 arrivées Ground,
8/8 Recast sur les deux politiques et mondes initial/édité. Sept contrats directs
par OS, trois unités strictes et Memcheck ciblé : 1 514 allocations libérées,
zéro erreur/fuite. Callgrind inspecté : 13 670 831 instructions sur les 216 cas,
51,01 % inclusives dans la réparation ; aucune mesure de gain CPU global.
Deux comparatifs passent, troisième ELF inchangé ; 64 parcours/12 142 commandes
et 512 observations Linux entièrement identiques, tailles 368/760 inchangées.
La [réponse terminale à état complet](test/benchmarks/reports/terminal-response-20261027/README.md) qualifie les enveloppes natives : 18/18 arrivées rapides au repos au plafond original, 216 variantes permanentes et dix contrats directs par OS. Les 64 parcours historiques et huit Recast par OS terminent ; extractions sans changement du flux, limites/budgets/ABI conservés. Actions/mutations, contacts, jonctions et jerk continu restent ouverts.
127/222 cochés, 95 ouverts ; aucun des 11 tickets globaux clos.
Le [préfixe courbe couvert](test/benchmarks/reports/curve-prefix-capture-20261027/README.md) corrige la stagnation sans consommer une branche extérieure : 96 variantes de certificat et 144 parcours au repos par OS ; les 12 entrées originales terminent en 72–73 pas. Neuf consommateurs directs, Dungeon et Undulating walk passent ; deux anciens replans sont récupérés, soit 14 arrivées/32 départs walk avec les 18 refus initiaux conservés. Le refus de recherche Undulating links avec politique identité a ensuite été isolé sans mouvement. L'[échec antérieur et les essais rejetés](test/benchmarks/reports/reserved-corpus-20261027/README.md) restent conservés. Le [propriétaire bidirectionnel](test/benchmarks/reports/bidirectional-owner-20261027/README.md) est maintenant extrait à comportement conservé : complexité 128→sous 25, quatre contrats directs par OS, mémoire et comparatifs ciblés passent. Le [guidage avant la première route complète](test/benchmarks/reports/route-feasible-first-20261027/README.md) est maintenant corrigé sous le même quota total : 108 chaînes, 108 refus de quota insuffisant et 108 sens inverses, 576 comparaisons indépendantes ; sept contrats ciblés par OS, dont les trois Recast, passent. Links termine sous 600 s inchangées. Les entrées courantes comptent 60/96 arrivées et 36 refus physiques initiaux par OS ; leurs poses correspondent au producteur historique commité ; la reproduction intégrale du rapport reste ouverte. Revue des deux fichiers, mémoire et comparatif de la branche concernée passent ; seul l’objet bidirectionnel change. La [reconstruction historique](test/benchmarks/reports/historical-reserved-20261028/README.md) retrouve les 96 mêmes entrées que les fixtures qualifiées ; reproduction intégrale toujours refusée pour dix écarts de points et sept empreintes absentes des 413 blobs examinés. Le [contrat de récupération après notification](test/benchmarks/reports/terminal-ground-invalidation-20261028/README.md) empêche une ancienne route terminale de renouveler une tentative. 480 situations Ground/OS, cinq catégories par adaptateur, notifications avant/après le refus et états physiques conservés ; huit parcours modèle ajoutés, 18 au total et 14 arrivées après récupération explicite. Neuf seuls CTests/OS et neuf revues strictes passent ; les refus cognitifs hérités `replace` 30 et `replay` 66 restent identiques à la base et ouverts sous ARCH-001. Le plafond de source 600 est rétabli par déplacement de la projection pure vers le convertisseur de trames existant, sans nouveau fichier de production. Les [matrices de publication antérieures](test/benchmarks/reports/ground-owned-landing-20261028/README.md) restent sélectionnées. [Port C/Java ABI 1.140](test/benchmarks/reports/ground-replacement-ports-20261028/README.md) qualifié pour la primitive : cinq catégories/60 variantes par port et OS, anciens offsets et consommateur conservés, six seuls CTests et main Java sélectionné par OS. Les deux archives C++ natives sont identiques à la base. Suite : porter les matrices composées de publication/notification, puis mutations physiques, autres corps/modèles et Studio.
Collecte courante partielle : 64 suivis sélectionnés, 42 arrivées du helper,
20 refus initiaux et deux budgets ; les 96 observations anciennes ne sont pas
rejouées à l’identique. Le seul changement du test précise les statuts de refus ;
les SDK restent identiques. Support/actions/mutations restent ouverts.
L'admission commune du follower refuse désormais les liens/portails non découpés
avant toute mutation : 192 variantes, port C et incumbent préservé. 48 paires
de curseurs discrets et 36 parcours courbes par OS, six contrats directs par OS,
quatre unités strictes et deux Memcheck passent ; 13 056 commandes ordinaires/
235 008 champs flottants restent bit à bit identiques. Le seul benchmark
path-following garde zéro allocation et ses contrats absolus, mais son contrôle
de référence varie alors de 92,20 à 102,50 ms : temps comparé inconclusif sous
REG-002, conservé malgré le comparatif ciblé passant du correctif suivant.
[Admission, preuves ciblées et défaut ouvert](test/benchmarks/reports/ordered-cursor-admission-20261027/README.md).
[Cinq catégories et limites](test/benchmarks/reports/trajectory-knot-continuity-20261026/README.md).

Le composite Studio appartient à `coordination/cohorts`, derrière une transaction propriétaire, sans retour vers Runner/Application ni backend concret ; gardes transitifs et remplacements partagés de preview/filtre/pose qualifiés. Les nouveaux helpers respectent le seuil cognitif25 ; `readArrivalPlacement`33→20 est qualifié par le codec partagé ; `saveRunReport`129, `stepFrame`29 et inspecteur acteur156 restent hérités à décomposer sous ARCH-001/PLAN-001/LINT-002. Le156 est reproduit sur le parent ; aucune conformité globale. [Revue et filiation](test/benchmarks/reports/studio-cohort-policy-20261021/README.md). [Revue et suppressions ciblées](test/benchmarks/reports/studio-cohort-publication-20261021/README.md).

Le sélecteur emprunté des deux candidats partage le certificat géométrique ; aucun stockage ajouté, complexités ciblées 2/3/1. Fitting et bordure sont séparés dans le lot propriétaire actuel, sans nouvelle exception de seuil ; la revue globale reste ouverte. [Revue et qualification ciblées](test/benchmarks/reports/curve-repaired-certificate-20261020/README.md).

La préparation ordonnée dépend d'un port de domaine ; source, contrôles, candidats
et publication restent séparés. Le noyau et l'admission prioritaire atteignent 21
de complexité cognitive, le nouveau cas d'exception15 et sa grille6. La fixture
héritée `closedSpatialContacts` dans `modules/rgn-engine/tests/reservation_batch_tests.cpp`
reste à62 : séparer ses données de variations et ses assertions sous ARCH-001 /
PLAN-001 avant de déclarer une qualification globale de cette famille.
[Contrats, mesures et limites](test/benchmarks/reports/cohort-preparation-contract-20261021/README.md).
Le producteur conditionnel partage désormais la chaîne native de préparation ;
port de certificat séparé, marge et contrôles par membre explicites. Cinq unités
Clang/tidy passent ; les nouveaux helpers restent bornés en complexité.
Le propriétaire public, la capture globale et le certificat admis restent à
composer sous ARCH-001/PLAN-001 : aucun audit global ni récupération collective
Studio qualifié. [Contrat et limites](test/benchmarks/reports/stationary-cohort-preparation-20261021/README.md).

La revue du garde contrôleur conserve trois diagnostics stricts identiques à
la référence : paramètres Vec3 adjacents de `rotateTowards`/`followTrajectory`
et complexité33>25 de `makeIntent`. Aucun nouveau diagnostic, aucune suppression ;
conformité globale non établie. [Revue et portée](test/benchmarks/reports/ground-zero-distance-repair-20261020/README.md).

Prime Studio requalifiée : l’échec initial comparait `forecast` à `retainedForecast`, provenance distincte explicitement attendue par le contrat natif. Oracle de décision corrigé avec statuts inchangés,16 paires et32 mutations négatives ; huit contrats Windows/Linux et quatre replays prime complets par plateforme passent, sans changement des algorithmes ni des assertions physiques. [Causalité et périmètre](test/benchmarks/reports/studio-prime-decision-20261019/README.md). Le timeout stopping est attribué au polling temporisé : sommeil1ms mesuré15,57ms médian sous Windows ; le client original dépasse180s après sept replays terminés. L’attente explicite du future conserve pins/ticket et ne publie rien avant `step` ; neuf contrats par plateforme,14 anciens rapports identiques hors durées et profil CPU sans perte/inconnu. Stopping complet62,70s Windows/38,83s Linux sous le seuil180s inchangé ; aucune qualification globale Studio. [Complétion, contrats et refus](test/benchmarks/reports/studio-intent-completion-20261019/README.md).

Le garde de position consomme maintenant un certificat affine exact partagé : la comparaison élargie en double rejetait son propre pas à certains milieux binaires32. La voie rapide et la borne des deux arrondis restent identiques ; aucun epsilon ni réparation de position. [150 variantes, oracle, consommateurs et limites](test/benchmarks/reports/kinematic-affine-rounding-20261019/README.md). Le rejeu élargi identifie trois anciennes arrivées rapides en rotation perdues entre b06dfc03 et 9b229bc9 : trois passages 583 deviennent trois refus 601, sans effet supplémentaire de l’extraction des captures. Leurs rapports, contrôles gelés et traces restent conservés. Le choix de reprise est corrigé par le contrat pur de projection complète du changement de vitesse :432 variantes,111 contrats et18/18 replays proches par plateforme, puis quatre contrats finaux ; les trois refus passent au pas599 sans affaiblir certificat ou watchdog. FFM/publication,21 contrats/comparatifs et quatre profils passent ; les quatre capsules lentes restent en échec. [Correctif et limites](test/benchmarks/reports/ground-reactive-response-20261019/README.md). [Contre-épreuves](test/benchmarks/reports/intent-controller-capture-20261019/README.md).

Freinage sans cible visible corrigé dans le noyau partagé : 72 variantes avec préfixe consommé et 18 anciens cas de bordure ; 61 contrats par plateforme, Java FFM/publication locale, GCC/Clang et sanitaires partiels passent. Douze grands replays conservent tous leurs faits natifs ; deux benchmarks modifiés remesurés passent, 19 identiques conservent leurs preuves datées. L'essai privé de relance reste exclu après deux régressions individuelles ; aucun réglage, budget ni ABI changé. [Freinage, cinq catégories et limites](test/benchmarks/reports/ground-occupation-recovery-20261018/README.md)

La correction corporelle Editor conserve ses bornes héritées32/8 ;leur
classification/migration vers la configuration propriétaire reste à faire. La
migration de l’ownership ne les modifie pas ;voir le rapport des consommateurs
de support.


L'attente réservée ne confond plus le cache de longueur source avec la géométrie : 72 variantes et 58 contrats/FFM par OS, revue ciblée et Memcheck : 6 116 allocations libérées ; [contrat et limites](test/benchmarks/reports/reservation-wait-geometry-20261020/README.md).

Prévision linéaire indépendante : vitesse 8, accélération/décélération 16, jerk 32,
distances de suivi 2, rayon et tolérance 0,4/0,2 ; le quota de 2 048 pas reste
épuisé sur référence et candidat avant tout appel au garde d'attente. Diagnostic
isolé conservé dans le même rapport, à examiner sans hausse du quota. Ce refus
ne démontre ni invalidité des réglages ni absence de solution à un autre budget.

Courbes/optimiseurs composables et marge latérale séparée sont livrés.
Restent conservation de l'élan aux transitions, réception/contact, gabarits non
sphériques, mutation du monde après publication et fluidité sous avoidance.
Projection du contrôleur : le pas minimal0,025 et le facteur24 de followTrajectory
restent à nommer et justifier sous contrat technique ou à dériver des réglages
publics ;ARCH-001/KIN-001 et PLAN-001 restent ouverts sur ce point.
Aucun lien causal avec les refus Hermite actuels n’est encore démontré.
La réinitialisation de vitesse à réception est signalée dans le lot du 22 septembre :
la requalifier avec les modèles/actions actuels avant modification.
Le gradient local n'est pas CHOMP et ne garantit pas un optimum global.

Le refus Linux de l’escalier inversé à 580 pas est corrigé : les optimiseurs
de knots ne désactivent plus la prévision physique du contrôleur. Les quatre
replays initial/édité et aller/retour passent, sans modification des quotas,
limites dynamiques ni oracle retenu ; Java FFM et six contrats de bindings passent.
Les deux arrivées Recast incomplètes et l'escalier transformé à 499 pas sont
corrigés par la projection continue commune, indépendante du rayon final.
La projection grossière sélectionnée par le rayon nul déplaçait les fenêtres
de courbure/freinage. Régression rouge avant correction, cinq contrats ciblés,
extension 9/9 et chacun des deux corpus Recast de 32 cas passent, aux quotas,
tolérances et limites inchangés. Le build complet et 375/375 contrats Linux,
Java FFM/publication et 21/21 benchmarks séparés passent. GCC 13 valide l'objet
contrôleur seulement ; performances comparées et autres plateformes restent ouvertes.
Les anciennes campagnes 369/371 et 8/9, ainsi que les prototypes de plafond,
priorité terminale et prévision systématique rejetés, sont conservés.
[Projection, contrats et limites](test/benchmarks/reports/motion-continuous-projection-20261002/README.md),
[prévision et premier contre-exemple](test/benchmarks/reports/motion-support-forecast-20261002/README.md).

Le corpus lissage conserve six routes indisponibles et quatre incomplètes.
Le [producteur historique reconstruit](test/benchmarks/reports/historical-reserved-20261028/README.md) retrouve 41 arrivées, 20 refus initiaux et 35 plans vides ignorés. Ses 96 départs/buts et éditions correspondent aux fixtures courantes au bit près. Les preuves courantes de 96 parcours ancrés par OS sont réutilisées sous SDK inchangé ; ce constat ne remplace pas les observations physiques brutes. Dix écarts de points et sept empreintes divergentes refusent encore la reproduction intégrale du run ancien ; cause non établie, suivie sous REG-002. Contacts, autres corps et mutations restent ouverts.
[Lissage](test/benchmarks/reports/smoothing-algorithms-20260922/README.md),
[prévision](test/benchmarks/reports/motion-prediction-20260924/README.md).

L'oracle balistique doit couvrir l'arc entier, corps et espace inconnu ; sa
révision avant publication ne verrouille pas les mutations futures. Les rails
guidés ont leur transport C/Java ; le helper balistique et son exposition doivent
être audités séparément. Un contact frais exigé à l'arrivée ne certifie pas toute
la dynamique hôte. Vérifier suivi/courbure/jerk, boucles, replans et transitions
multi-providers selon les [actions](remaining.md).

<a id="pub-001"></a>
## PUB-001 — Admission mémoire et transactions restantes

Observation brute Studio après préparation : corridor redondant libéré, plans/actions et points bruts conservés ; préparation32 −16,48 à −17,51 %, pas de borne RSS ni de clôture du budget transversal. [Observation Studio, mesures et limites](test/benchmarks/reports/ground-route-observation-20261019/README.md).

Rollback Ground, diagnostics C/Java et transactions de streaming restent
qualifiés dans leurs rapports. Construction contrainte native : ledger explicite
pour propriétaire/source, fitting et plans préparés encore vivants ;45variantes,
refus/pression/alias et propagation des exceptions hôtes gardés. La rétention
Engine conserve son périmètre excluant le scratch ; aucun forwarding implicite.
Graphes/plans des trois continuations privées restent sous3Mio avec charges
finales nulles. Captures, télémétrie, control blocks et RSS ne sont pas admis
globalement.
Le refus de préparation des trois grilles à 64 est attribué au quota logique de points, distinct du plafond de préparation 64 Mio : pic admis inférieur à 4 Mo, pas de recherche lancée. [Trace et limites](test/benchmarks/reports/catalogue-point-admission-20261019/README.md). La transaction de contrôleurs Studio est qualifiée sous son ledger
privé : staging, construction et identifiants copiés restent admis, sans plafond
RSS. Le support de remplacement Studio possède son terrain indépendamment ;les anciennes
courbes/plans sont libérés après la transaction. Les quatre autres consommateurs identifiés sont découplés ;le budget transversal
reste partiel sous ARCH-001/PUB-001 et PLAN-001. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md). Support de remplacement Studio indépendant du plan source :45 variantes natives,64 publications répétées/128 remplacements,33 contrats Windows/FFM/publication,GCC/Clang et sanitaires partiels,strict4 ;anciens plans/courbes libérés et terrain valide. Trois continuations privées64/64 et faits JSON identiques. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md). Composition Studio qualifiée sous permission distincte ; [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md). [Contrat et limites](test/benchmarks/reports/plan-support-ownership-20261018/README.md). Le noyau de guidance natif, ses ports C++/C/Java et sa composition Studio
sont qualifiés dans leur périmètre borné ; les écarts mémoire transversaux
ci-dessous restent ouverts.
[Transaction et limites](test/benchmarks/reports/studio-rested-retarget-20261018/README.md).
[Preuves et limites](test/benchmarks/reports/constrained-plan-construction-20261018/README.md). Restent :

- Scratch profond de rasterisation/publication/reconstruction, coexistence
  coarse/fine et anciennes/nouvelles générations ; coût COW sous mutations répétées.
- Allocations imbriquées de profils, callbacks, résultats/événements, objets et
  control blocks non encore imputés ; allocations Java et getters publics.
- Caches de clearance, sélection temporaire de volumes, post-traitement, requêtes
  World et copies de résultats. Une charge de buffers n'est pas le RSS total.
- Piles et allocations internes des threads/pilotes ; distinguer garanties
  contractuelles et mémoire opaque mesurée.
- Verrous pendant construction/publication ou requêtes synchrones, observation
  inchangée O(régions × propriétaires), maintenance Ground asynchrone et diagnostic
  détaillé non exposé partout. Une barrière d'exception n'est pas une transaction du monde.

Auditer chaque chemin sur les sources actuelles : plusieurs sous-postes ont
déjà été admis, sans fermer le budget transversal. Refus d'allocation, rollback,
réessai et libération du dernier propriétaire sont les critères.
[Résidence transactionnelle](test/benchmarks/reports/adaptive-residency-20260922/README.md),
[graphes retenus](test/benchmarks/reports/retained-routing-budget-20260928/README.md),
[inventaire d'actions](remaining.md#6-budget-mémoire-transversal-et-low-memory).

<a id="surf-001"></a>
## SURF-001 — Contrat corporel Surface

Le contrat actuel est celui d'un point sur une feuille : rayon positif refusé,
pas de `captureMotionConstraint` corporel. Le graphe fin et les champs intégrés
ne changent pas cette limite. Définir contact/attachement, dégagement, snapshot
retenu/révisionné et suivi des normales ; tester plis concaves/convexes, bords,
trous, étages voisins et corps positifs jusqu'à Engine/C/Java.
[Portée Surface](test/benchmarks/reports/fine-surface-routing-20260928/README.md).

<a id="edit-001"></a>
## EDIT-001 — Studio et parité physique

La [porte de publication collective](test/benchmarks/reports/cohort-publication-gate-20261102/README.md) partage le dernier contrôle après inspection de l’autorité entre stationnaire/freiné.30 cas/cinq catégories par OS :36 arrivées cinématiques exactes,18 refus typés et6 exceptions sans préfixe ; cinq seuls CTests directs par OS,58 anciennes lignes natives exactes et dix revues passent. Aucun champ, mode, grant ou exécuteur ajouté. Contacts World/Service denses et annulations après la dernière lecture restent hors de cette garantie ; poursuivre la composition physique sous ARCH-001.

Qualification automatisée datée du15octobre :110/110 enregistrés et24scènes Windows GCC13 Release,plus baseline164 ; aucun échec/skip ni délai modifié,desktop compilé, sans session GUI interactive. [Quatre catégories](test/benchmarks/reports/studio-reservation-timing-20261015/README.md). Les benchmarks et profils natifs restent les preuves datées du lot précédent, sans nouvelle mesure comparée dans ce lot Studio.

Le panneau CBS dépend des réglages natifs dans `panels`, séparé des valeurs
visuelles `view` ; l’adaptateur est lié dans `rgn_editor_interaction`, anciens
chemins supprimés. Refus initial conservé et contrats actuels inclus dans la
suite Studio. [Frontière](test/benchmarks/reports/studio-cbs-panel-boundary-20261009/README.md).

Le lancement Windows par `modules/rgn-studio/run.ps1` est restauré sur GCC13
MinGW x86_64 Release : copies, masquages, invariants nullable explicites et
tri lexicographique du tableau de six sommets corrigés sans warning désactivé.
Build desktop/capture inspectée, coordination35/Java/publication, incrémental22
et CBS/Recast18 passent ; neuf unités natives strictes. Le refus d’import
avec un acteur non admis est corrigé sous `IScenePreparer` : erreur globale
distincte du rapport d’acteur, huit admissions build/import Ground/Volume et
ordre inverse ; rouge avant/vert après, Windows6/Linux7, launcher3/3 et deux
captures inspectées. Les continuations refusées et prévisions restent gardées.
[Préparation et limites](test/benchmarks/reports/studio-actor-import-20261005/README.md). Aucune qualification
globale GCC/SRP/CPU ; formation42, récupération49, évitement Volume36 et
build de graphe60 restent à séparer sous ARCH-001/PLAN-001.
[Build, refus conservés et limites](test/benchmarks/reports/studio-gcc-launch-20261005/README.md).

GUI et headless partagent le runner. Import/build sont asynchrones ; annuler
la publication n'interrompt pas encore tout calcul natif de construction.
Restent copie des gros documents, deux builds du detail mesh du port, picking,
streaming/chunks/hiérarchie, transitions automatiques marche/vol, contacts/prises,
départs de chute obstrués, alternatives autorisées et télémétries des obstacles mobiles.
Qualification macOS/distributions autonome et campagne Linux globale manquent.

**Défaut non élucidé :** remplacement intermittent de `permission-roundtrip.json`
sous Windows. Diagnostic enrichi et rejeu passé ; cause non établie, pas de
correction certifiée par ce seul passage.
[Sauvegarde](test/benchmarks/reports/scene-save-diagnostic-20260918/README.md).

Le catalogue 24/24 est rejoué sous Linux avec les corpus/rapports Recast, mondes
édités et deux sens. Douze nouvelles scènes coordonnées passent après correction
du consommateur de conflit ; huit refus de capacité restent visibles et testés.
GUI/headless partagent ce runner, sans qualification des interactions graphiques.
[Preuves actuelles](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Le catalogue historique 24/24 et ses variantes ne couvrent pas toutes les foules.
Le saut hors portée est corrigé sous Windows ; Linux ciblé ultérieur ne vaut pas
qualification globale. `physics=not_simulated` doit rester explicite : les
balayages de corps et arrivées ne constituent pas un moteur physique hôte complet.
[Usage](modules/rgn-studio/README.md), [fluidité](test/benchmarks/reports/map-fluidity-20260915/README.md),
[saut](test/benchmarks/reports/jump-range-20260916/README.md),
[reprise Linux ciblée](test/benchmarks/reports/postprocess-api-20260921/README.md).

<a id="arch-001"></a>
## ARCH-001 — Revue transversale et parité

Les [contrats privés de préparation pilotée](test/benchmarks/reports/driven-preparation-package-20261103/README.md)
sont regroupés dans `control/preparation` : corps et frontières inchangés,
imports Engine/Lab raccordés, aucun assouplissement du garde. Cette correction
de propriétaire reste distincte de l'ablation Ground et ne clôt pas ARCH-001.

Publication terminale de destination qualifiée dans son [périmètre ciblé](test/benchmarks/reports/service-destination-publication-20261102/README.md). L’[interruption native sous pression mémoire](test/benchmarks/reports/action-interruption-publication-20261102/README.md)
réutilise maintenant le clear préparé Motion et le diagnostic best effort :
plus d’exception de message après annulation partielle. Rouge/vert Windows/Linux,
30 cas/cinq catégories par OS,24 annulations/six refus et18 fautes injectées ;
trois seuls CTests directs, quatre revues et200 anciennes lignes exactes par OS.
Aucun arrêt/contact physique externe déduit des observations fournies ; raccord
des contacts partagés et autres reset/annulations encore ouverts.

Le [contexte physique privé](test/benchmarks/reports/lab-context-owner-20261031/README.md) conserve les opérations
et leurs ressources sous un contrat statique commun ; trois unités qualifiées,
pas de conformité globale déduite. Le catalogue de duplication historique conserve
des occurrences de l’ancien World : ses plages/identités devront être réconciliées
sur des fragments actuels lors du rejeu concerné, sans simple réécriture de chemins
ou approbation nouvelle implicite. Les réglages/limites Lab manuels hérités restent
à traiter avant de multiplier les contextes ; aucune baseline élargie ici.
La [branche physique privée](test/benchmarks/reports/lab-branch-state-20261031/README.md) réutilise le contexte et le budget mémoire commun,
avec replay sous concept indépendant de Jolt et états/refus synchrones. Huit
revues strictes/cognitives passent, sans nouvelle suppression. Métadonnées
1 424→1 328 octets sur les deux OS par ordre des champs alignés, O(B) inchangé,
sans gain CPU/RSS annoncé. Le quota de capture exclut explicitement worker,
géométrie et allocations Jolt. Le driver privé et le [pas transactionnel commun](test/benchmarks/reports/driven-step-composition-20261031/README.md) sont maintenant raccordés dans leur périmètre ; offset corporel obligatoire, contrôles appliqués une fois et rollback de suivi seuls. Le read-set de source privé est [possédé et qualifié](test/benchmarks/reports/lab-source-readset-20261031/README.md) sous écritures sérialisées et referents immuables ; son [propriétaire privé World](test/benchmarks/reports/lab-world-attempt-20261031/README.md) porte maintenant application unique et reçu réel. Parcours complets et insertion dans le service/ports restent ouverts, sans certification générale de fraîcheur/contact ni récupération arbitraire après exception. Les ressources déclarées des workers ont leur [admission dédiée](test/benchmarks/reports/lab-worker-admission-20261031/README.md), distincte des pools Jolt, de la géométrie, des piles/RSS et de l’épuisement fatal de l’arena héritée. La gravité réelle ajoutée porte les métadonnées de branche à1 344 octets ; aucun nouveau gain mémoire ou CPU annoncé.

Le [coût de travail réservé](test/benchmarks/reports/reserved-driven-work-20261030/README.md)
reste désormais indépendant de l'admission du candidat ; correction dans le
propriétaire existant, sans nouvel ABI. Le [reçu interne d'origine](test/benchmarks/reports/driven-origin-20261030/README.md)
réutilise les propriétaires du noyau/service : cinq faits de préparation distincts
de l'achèvement, sans nouvelle autorité. Le [raccord Engine](test/benchmarks/reports/engine-driven-origin-20261030/README.md)
garde le reçu privé jusqu'à la frame finale ; exécution extraite sous600 lignes
sans dépendance Runtime vers façade. Parités C/Java/Studio et capacités physiques restent ouvertes.

Le [module Java relocalisé](test/benchmarks/reports/java-module-layout-20261030/README.md)
vit dans `modules/rgn-java`, derrière le seul wrapper racine. Ses710 sources Java,
quatre CSV,1159 classes et JAR binaire/Javadoc restent identiques par OS ; seul un
lien README change dans le JAR sources.85 tests Python Windows/83 exécutés et deux
skips Linux, cinq seuls lecteurs C/C++/Studio et smoke FFM par OS passent. Outils,
recettes et bibliothèques natifs restent identiques ;1083 IDs/décisions de revue
conservés, sans scan global. Les sorties quittent le code source ; ancien dépôt
Maven de vérification de768,4Mo et sorties remplacées retirés après conservation
vérifiée. Le [writer de vérification](test/benchmarks/reports/java-publication-retention-20261030/README.md) possède maintenant sa rétention :
un résultat et un candidat, validation des cinq payloads courants avant remplacement,
verrous JVM/processus et refus des sorties non possédées. Les autres writers
restent sous ARCH-001/PUB-001 ; aucun audit global du stockage déduit.
[Engine est déplacé dans `modules/rgn-engine`](test/benchmarks/reports/engine-module-layout-20261030/README.md) :1317 entrées C/C++ de
production inchangées ;14 tests ne changent que leur include du helper de scène.
Caches, outils et namespace binaire `native/` conservés ; SDK installé C/C++ et
smoke FFM vérifiés. Le garde motion refuse déjà ControllerIntent dans le parent ;
son [correctif séparé](test/benchmarks/reports/motion-package-owner-20261030/README.md) passe : huit mutations, neuf contrats de sélection
et le seul CTest du garde par OS ; aucun changement de navigation. [Studio est déplacé](test/benchmarks/reports/studio-module-layout-20261030/README.md) :463 fichiers,319 entrées C/C++ possédées
inchangées,15 commentaires générés et un include adaptés ;25 fichiers vendor/31
entrées authored intacts,1083 décisions conservées. Huit seuls CTests Windows/
sept Linux,48 tests Python par OS et trois essais du vrai lanceur Windows passent ;
SDK/outils/recettes identiques, deux captures GUI inspectées. IDE/CI distante et
conformité transversale restent ouverts. Le [garde headless](test/benchmarks/reports/headless-retention-20261030/README.md)
conserve maintenant une seule archive vérifiée, avec scratch privé retiré seulement
après archivage et réservation conservée sur timeout/échec I/O. L’ancien import
`tools.editor` du test direct d’archives est réparé. Les autres writers restent
sous ARCH-001/PUB-001 ; aucune qualification transversale déduite. Le [sélecteur Bash du formatter](test/benchmarks/reports/engine-bash-format-owner-20261030/README.md)
est réconcilié avec le propriétaire Engine :2094 inputs comme PowerShell, sans
formatter lancé ni changement C++. Les [identités de revue](test/benchmarks/reports/review-source-identity-20261030/README.md)
sont qualifiées indépendamment par huit contrats Python par OS, sans nouvelle approbation.

Les [entrées physiques possédées](test/benchmarks/reports/lab-owned-inputs-20261029/README.md)
retirent les emprunts vivants et conservent l’ancien monde sur refus d’admission.
Les [frontières numériques Terrain/hôte](test/benchmarks/reports/terrain-derived-inputs-20261029/README.md)
retirent trois conversions indéfinies (fréquence, étendue, lookup NaN) et refusent
les sommets de boîte non finis, les poids nécessaires non représentables et les
propositions d’obstacle invalides avant mutation/Update. Source scalaire valide
ne signifie pas terrain constructible ; le certificat immuable ne couvre que
la génération finie, pas la compatibilité de toute géométrie avec Jolt ni une
preuve générale de collision. Les identités d’amplitude/déplacement nul restent
acceptées. Préconditions numériques Jolt, autres dérivés des corps, panne
d’allocation et physique nette arbitraire restent à qualifier. Prochaine action
ARCH-001/KIN-001 : ces frontières d’adaptateur avant de composer modèle pur et
observations ; aucune mutation d’un World vivant dans un prédicteur. Contacts,
support et progression aux coutures restent ouverts.

La [revue SOLID](CODE_REVIEW.md#solid-obligatoire) est obligatoire dans tout lot : responsabilités, extension, substitution comportementale, interfaces par capacité et inversion des dépendances. Les violations touchées doivent être corrigées avant intégration ; les dettes héritées gardent leur propriétaire et leur preuve. Cette règle ne qualifie pas rétroactivement le projet.

Les [entrées World possédées](test/benchmarks/reports/lab-owned-inputs-20261029/README.md), l’[observation d’actuation](test/benchmarks/reports/ground-response-composition-20261029/README.md) et la [lecture géométrique actuelle](test/benchmarks/reports/ground-contact-source-20261030/README.md) gardent leurs limites. La [configuration/admission d’actionnement](test/benchmarks/reports/lab-actuation-config-20261030/README.md) migre cinq composantes de gravité/amortissement/plafond vers le schéma et les choix utilisateur, avec défauts et baseline164 inchangés ;49 clés Lab ont un catalogue partagé. Trois mondes aux défauts historiques,18 mondes/72 pas libres,15 refus d’entrée/intervalle,5 refus numériques avant Update et15 variantes d’ownership par OS. Quatre parcours composés par OS : deux arrivées591/593, clamp nul incomplet après2400 updates réels, réponse débordante refusée avec zéro update/temps ; aucune pose ou vitesse appliquée par le garde. Ancien World :129 contrôles en échec et arrivée591 malgré clamp nul ; ancien lecteur ignorant le choix explicite. Six seuls CTests directs et13 tests Python par OS passent ; nouveaux parcours rejoués seuls après corrections de fixture, quatre unités C++ qualifiées en revue dans leurs cohortes conservées. Les36 CSV physiques Windows et17 captures ordinaires par OS restent identiques hors deux métriques CPU. Le [diagnostic des deux hôtes](test/benchmarks/reports/ground-execution-gap-20261030/README.md) reste valide : linéaire physique7 refus/5 plafonds,0/12 allers-retours, modes7/8 chacun12/12 par OS ; les7 poses sont aussi refusées par la surface baked complète. Le [raccord par modèle libre](test/benchmarks/reports/ground-driven-bridge-20261030/README.md) reste expérimental Windows : 54 essais isolés reproduisent la réponse libre via les contrôles choisis, 30 contre-exemples si la vitesse prédite est réinjectée au servo. Les 36 parcours composés restent incomplets, malgré zéro perte de support observée ; 8 différences de réponse sur 46 874 pas. Ce raccord ne remplace pas les modes7/8 historiques qualifiés. Un seul CTest Ground passe, 12 CSV plats identiques ; aucun modèle de contact ni passage global livré. La [préparation/application du pas](test/benchmarks/reports/lab-step-preparation-20261030/README.md) est maintenant séparée dans World : commande complète privée ou refus typé, puis application/observation uniques sous le même appel sérialisé. Cinq seuls contrats Lab par OS et revue stricte/cognitive World passent ;48 CSV par OS identiques, cinq autres captures identiques hors deux champs CPU. Aucun nouveau port, défaut, mode ou grant retenu ; refus linéaires conservés. Le [contrat de parking/réveil](test/benchmarks/reports/physical-parking-20261030/README.md) qualifie cinq catégories de18 variantes par OS dans le seul agent/body, avec revue stricte/cognitive propre. Sans promesse, exception du modèle et rollback ; capture native advanced sans modèle,18 contrôles retenus insuffisants au servo ; repos réel, petit réveil et équilibre libre actif distincts. La documentation limite la correspondance contrôle/réponse au pas ajusté au modèle. Constat restant : provenance de l’actionnement distincte du statut d’achèvement. La [préparation du corps piloté](test/benchmarks/reports/driven-body-owner-20261030/README.md) est extraite : candidat privé avec origine modèle/parking, refus sans candidat gardant son compte de travail renvoyé ; aucun contrôleur, oracle ou hôte dans ce calcul. Suivi, validité, support et publication restent chez leur propriétaire. Six contrats directs avant/après par OS ont les mêmes sorties natives ; revue stricte/cognitive propre,22 tests du seul module Python de sélection à la référence. Statuts/API/ABI/défauts et comportement conservés ; aucune nouvelle capacité de contact. La [provenance des certificats du pas](test/benchmarks/reports/driven-step-stamp-20261030/README.md) est maintenant fournie par le propriétaire qui prépare le mouvement, avant changement de curseur ; le choix par `modelSteps` est retiré. Douze variantes par OS corrigent huit certificats erronés sur la référence ;36 refus/exception/quota gardent une sortie de certificats vide. La préparation d’action pure et la classification de frame restent séparées de l’admission. L’origine d’actionnement modèle/parking/action/attente reste à raccorder au consommateur physique avec la parité requise avant toute exposition publique ; ce reçu de terrain ne constitue pas ce nouveau contrat. Autres paramètres Lab, contacts/corps/mutations et couplage des en-têtes générés restent sous ARCH-001 ; aucun passage global, nouveau mode SDK ou modèle de contact livré. Aucune case close.

L’[hôte corporel Lab](test/benchmarks/reports/ground-compact-body-20261029/README.md) partage la construction validée Jolt au lieu de recopier sa sélection de primitive ; entrées refusées avant remplacement du monde, durée de vie des références inchangée. Deux sources et nouvelle fixture strictes/cognitives propres, sans suppression. Les [scalaires Lab](test/benchmarks/reports/lab-scalar-validity-20261029/README.md) refusent maintenant les cinq champs non finis encore admis : 23 float directs couverts,69 refus/20 bornes par OS et trois seuls consommateurs rejoués. La validation reste dans les types propriétaires ; aucun contrôle recopié dans le moteur physique ou les ports. Deux unités strictes/cognitives propres ; défauts manuels et calculs dérivés restent à qualifier, tandis que le [reçu typé consommé par LabRunner](test/benchmarks/reports/lab-step-receipt-20261029/README.md) est qualifié sous KIN-001. La [capture post-update](test/benchmarks/reports/lab-update-observation-20261029/README.md) est partagée par initialisation et pas terminés, avant le retour d’erreur :288 variantes/252 échecs tardifs par OS, zéro état périmé, 576 refus avant backend. Le même test avec l’ancien objet retrouve252 états périmés ; quatre seuls CTests Lab par OS, revues stricte/cognitive et catalogue de scopes passent. Les12 CSV Ground restent identiques ; une coordonnée d’obstacle procédural corrigée d’un ULP. Le [reçu physique consommé](test/benchmarks/reports/lab-step-receipt-20261029/README.md) est qualifié dans LabRunner : 14 parcours d’échec et288 variantes par OS, temps/frames/événements et finitude réels conservés, six refus typés avant Update sans temps consommé. Rejeu du seul objet original :14 erreurs de finitude et13 de temps/frame/événement, toutes corrigées ;12 CSV Ground et télémétrie historique identiques par OS. Cinq seuls contrats Lab par OS, strict final des quatre unités ; runLab cognitif86 hérité reste sous LINT-002/ARCH-001. Saturation réelle des caches, contacts/mutations, autres corps et dynamique nette restent ouverts. Coût de développement : Le [garde des includes](test/benchmarks/reports/cmake-include-directories-20261029/README.md) partage désormais les répertoires de sa portée immuable : 11 424 résolutions identiques, REAL_PATH15 148→268 dans le helper et trois probes supplémentaires dans l’inventaire ; 22 tests sélectionnés par OS (quatre skips Windows, aucun Linux), configurations réelles passantes. Configuration Linux instrumentée490,7→297,6s sur une seule paire, sans qualification CPU/globale. Les23 Mo logiques de scratch Windows fermé sont archivés puis retirés après vérification ; aucun scratch Linux du lot ne subsiste, références actives préservées. Le contrat live reste frais ; seul le propriétaire du garde emprunte explicitement un contexte de répertoires stables, avec kernel de classification commun et fichiers/liens finaux observés. Aucune frontière contournée, aucun cache persistant/toolchain/copieur SDK ajouté. Suite : les lacunes physiques KIN-001 ci-dessus, sans nouveau chantier de performance build.

La [revue du producteur Ground et de sa fixture](test/benchmarks/reports/ground-exact-anchors-20261029/README.md) passe le strict sur deux unités ; les fonctions changées et nouveaux helpers sont sous25. Cinq constats cognitifs hérités sont reproduits à l’identique sur base/candidat : appendPortals28, findStraightPath95, guardedContracts142, publicContracts36, retainsCollinearLinkInStraightPath40. Ils restent ouverts avec STREAM-001, sans suppression ni hausse du seuil. Le propriétaire Candidate garde les ancres exactes ; aucune nouvelle autorité, stratégie ou duplication aval. Cette qualification locale ne vaut pas propreté cognitive globale.

La [réparation du pas filtré](test/benchmarks/reports/ground-rounded-step-20261029/README.md) partage le prédicat physique pour nominal/proposition et garde la logique pure dans son propriétaire mathématique. Pas de nouvelle autorité, hiérarchie, famille publique ou duplication d’algorithme. Les fonctions au-dessus du seuil32 sont extraites sous25, sans suppression. Les politiques de freinage/facing restent distinctes. La capture large, instantanément certifiable mais bloquante sous continuation, reste rejetée et retirée : un certificat instantané ne prouve pas la progression. Hôte Lab : amortissements de création hérités encore littéraux, à exposer dans la configuration propriétaire ; capture après retour d’erreur qualifiée dans le lot [observation](test/benchmarks/reports/lab-update-observation-20261029/README.md), sans rollback ; reçu typé et consommation du temps/état dans LabRunner maintenant qualifiés dans le lot ciblé ci-dessus ; saturation réelle des caches ouverte. Réponse réelle/certificat baked et progression sur couture restent ouverts avec KIN-001. Comparatifs : ne conserver que les écarts scalaires et l’identité des routes, sans JSON complet avant/après redondant ; voir [stockage](docs/storage_lifecycle.md).

Collision Studio : gardes d’entrées purs qualifiés sous KIN-001 dans les [deux contrats directs](test/benchmarks/reports/body-query-inputs-20261028/README.md). La [frontière de compilation de collision](test/benchmarks/reports/collision-header-boundary-20261028/README.md) : les trois façades gardent BodyAudit opaque, le point de composition porte le contrat complet et son emprunt explicite. Dépendants 64→14 dans les 120 objets Windows et 52→14 dans les 96 Linux ; objets tous identiques à la référence, trois probes par phase/OS, trois/deux seuls contrats passants. Aucun gain CPU ou build global déduit. Le couplage aux trois façades est levé dans ce périmètre ; la complexité héritée33 de `reconsiderTraffic`, identique à la base, reste ouverte au garde25. Ne pas rejouer le reste du projet pour ce découplage sans dépendance démontrée.

`TrackingIntent::preference` porte maintenant le [contrat explicite](test/benchmarks/reports/tracking-preference-20261028/README.md)
de préparation filtrée/physique dans le propriétaire de suivi. Le contrôleur
compose cette valeur avec orientation, état observé, réponse terminale et
certificats ; son ancien helper de vitesse et la reconstruction de direction
sont retirés. Aucun nouveau mode public, réglage, callback ou propriétaire de
mouvement. Les deux préférences ne sont pas interchangeables : les essais qui
les confondent refusent une régression naturelle et restent hors production.
Les [bornes de courbure et de capture](test/benchmarks/reports/tracking-curvature-capture-20261028/README.md)
réutilisent ces propriétaires : calculs purs, tolérance publique et certificat
physique commun, aucune autorité/stratégie publique supplémentaire. La frontière
numérique D testée ne qualifie pas les autres coefficients ou les normes des
profils physiques extrêmes ; leur plage complète reste à auditer sous ARCH-001.

La [conversion corporelle Jolt](test/benchmarks/reports/studio-body-contact-20261028/README.md)
réutilise `actorCollisionShape` pour l'identité et les dimensions au lieu d'un
fallback implicite indépendant. BodyAudit reste un oracle de balayage retenu,
sans autorité d'exécution ou simulation de contact. Ses consommateurs et leurs
refus restent distingués ; le défaut d'arrivée Recast est corrigé dans le
périmètre ci-dessus, sans qualification globale de la physique.

La [source de navigation Studio](test/benchmarks/reports/studio-document-source-20261028/README.md)
est possédée par Document, épinglée par Runner/continuation/SceneJob et revalidée
par Application. Le préparateur interchangeable ne choisit plus le reçu de
provenance final ; l'ancienne entrée d'import scalaire est supprimée et tous ses
consommateurs migrés. Aucun nouvel Engine, bus, algorithme ou réglage ; contrôle
identité/version O(1), durée de vie explicitée, refus sans mutation de l'autorité.
La récupération physique et les écritures non versionnées restent hors qualification.

L'[admission des observations Studio](test/benchmarks/reports/actor-publication-validity-20261028/README.md)
reste dans `rgn_editor_actor_motion`, avec un seul garde pur de métadonnées pour
les deux entrées de publication et les contrats natifs de valeurs. Aucun nouveau
moteur, bus ou algorithme ; l'autorité et le contrat de synchronisation externe
restent inchangés. Trois unités revues, deux seuls consommateurs directs par OS ;
les [producteurs Runner retenus](test/benchmarks/reports/studio-publication-producers-20261028/README.md)
sont ensuite vérifiés sur 32 parcours par OS. Contacts et physique externe restent
non qualifiés ; main de fixtures 204/129 toujours ouverts sous LINT-002.

Le [contrat discret multi-providers/actions](test/benchmarks/reports/action-composition-20261028/README.md)
réutilise les propriétaires natifs existants et une fixture substituable
Service/Engine. Sa qualification ne couvre pas les ports C/Java/Studio de ces
nouveaux parcours ni les certificats corporels Surface/Volume. Ces portées et
les lacunes physiques restent ouvertes avec KIN-001 ; l'ancien test `exercise`
à complexité53 reste suivi sous LINT-002, sans modifier son seuil.

Le [read-set des reprises Studio](test/benchmarks/reports/studio-continuation-validity-20261028/README.md) est maintenant partagé par
capture, validation et restauration ; anciens champs copiés inline retirés.
Configuration/horloge/révision et observations complètes sont contrôlées avant
annulation/construction ou publication. SceneJob conserve la source indépendamment
du préparateur ; aucune nouvelle hiérarchie, famille ou interface de moteur.
Neuf revues strictes/cognitives et les seuls consommateurs directs passent ;
bibliothèques natives inchangées. Les [six réglages d'action hérités](test/benchmarks/reports/studio-action-settings-20261028/README.md)
sont maintenant raccordés au schéma, à l'acteur et à ses consommateurs. Préparation
du catalogue et enveloppes privées séparées ; le noyau natif reste partagé.
Trois refus cognitifs restent explicites : ActionSession::step 30 et schedule 68
inchangés, panneau 41→42 avec son appel conditionnel. La revue élargie signale
aussi l'initialiseur redondant d'observation.h et le padding de Runner, hors lot.
La permission de projection appartient maintenant à l'acteur, indépendamment
de la métadonnée native d'incertitude : calcul de distance pur, requête via le
contrat INavigationProvider, validation corporelle séparée, codec12/panneau sous
source canonique. Neuf défauts numériques de capacités viennent du schéma sans
changer leurs valeurs ni dupliquer les deux défauts Ground réutilisés.
Autres préréglages et contexte interopérations restent ouverts,
ainsi que la qualité/parité globale. Ne pas annoncer ces diagnostics verts.

Le [contrat de récupération terminale](test/benchmarks/reports/terminal-ground-invalidation-20261028/README.md) est partagé par
la façade et l'invalidation ; les deux adaptateurs Ground et le consommateur
modèle passent leurs neuf contrats directs par OS. Projection pure déplacée
vers le convertisseur existant pour restaurer le plafond 600, imports du port
privé explicites. Deux refus cognitifs hérités restent ouverts, inchangés contre
la base : `TemporaryObstaclePublication::replace` 30 et fixture modèle `replay`
66, seuil 25. Ne pas présenter ces fichiers comme cognitivement qualifiés.
La [primitive de remplacement C/Java](test/benchmarks/reports/ground-replacement-ports-20261028/README.md) est livrée en ABI 1.140,
avec conversion partagée et refus natifs. Les [matrices d'actions composées](test/benchmarks/reports/ground-action-ports-20261028/README.md)
sont portées pour la région monolithique possédée, sans création de région/stream
concurrente ; fixtures historiques partagées et production inchangée. Les autres
propriétaires/physiques et Studio restent ouverts. Deux autres refus cognitifs
hérités sont mesurés inchangés :
`rgn_navigation_engine_build_ground_lod` 33 et sonde ABI `main` 29, seuil 25.
Les quatre constats restent ouverts ; les cinq revues strictes du port passent.

Suivi physique : les [producteurs](test/benchmarks/reports/curve-tracking-owner-20261027/README.md)
gardent leurs contrats privés. La [frontière d'approche retenue](test/benchmarks/reports/retained-approach-frontier-20261027/README.md)
conserve un index de virage dans le follower, avec restauration/copie par le
checkpoint existant ; aucune nouvelle autorité, mode, allocation ou requête
oracle. Le hint ne certifie jamais une ancienne visibilité. Projection publique
et préparation privée partagent le même noyau ; transports C/Java inchangés,
tailles C++ 368/760 (+8 octets chacune, consommateurs C++ à reconstruire).
O(D+1) pour D knots confondus avant la frontière, O(1) mémoire ; coûts de
prévision/support séparés. Les 64 parcours et 512 observations Linux restent
identiques hors tailles ; 96 variantes/deux rollbacks, quatre contrats directs
par OS et trois unités strictes configurées passent. **Qualité ouverte** : noyau
hérité cognitif 105→113 à décomposer par progrès/cible, ancienne fixture à 59.
La [réponse terminale](test/benchmarks/reports/terminal-response-20261027/README.md)
sépare direction, vitesse géométrique et préférence physique : nouveau calcul pur
O(1), sans allocation/grant/autorité. makeIntent 31→sous25 et nouvel applyStep
à40 corrigé avant intégration ; certificat hérité26, follower113 et fixture59
restent ouverts. Six unités strictes et flux complets identiques après extraction
par OS ; aucune qualification architecturale globale déduite.
Le nouveau helper passe le seuil 25 dans le scan spécialisé du follower. Les
[six conversions exactes](test/benchmarks/reports/kinematic-widening-20261027/README.md) du header cinématique sont désormais explicites : le même scan spécialisé
de `controller_frontier_tests.cpp` passe, sans diagnostic désactivé. Deux contrats
directs par OS et bibliothèques SDK bit à bit identiques ; aucune revue cognitive
globale propre déduite. Les deux blocages Recast et les six maintiens
préexistants de `brakingPrefix` sont corrigés : [contrat partagé d'arrêt](test/benchmarks/reports/braking-response-lattice-20261027/README.md).
Le suivi exige toujours une progression vers sa cible ; l'arrêt répare la
réponse physique sans cette condition. O(L³) candidats, O(L) pile et O(1)
mémoire retenue, extent L=4 inchangé ; une seule grille pour l'arrêt, huit
combinaisons de projection conservées pour le suivi. Aucune nouvelle interface
publique, autorité ou allocation ; trois unités strictes et sept contrats
directs par OS passent, sans scan transversal propre déduit.
La capture qui traitait l'entrée normale en action comme un refus reste un
diagnostic d'outillage invalide conservé.

Identités de régions : le [diagnostic rouge](test/benchmarks/reports/ground-region-identity-diagnosis-20261025/README.md)
reste conservé ; le domaine partagé refuse maintenant watershed avant filtrage
ou publication. 36 cas par OS conservent la dernière identité encodable et les
refus avec/sans bordures, dans les trois partitions. 36 contrats natifs/FFM par OS,
revue stricte quatre unités, mémoire, 208 paires Recast, 29 routes et 21 benchmarks
qualifient ce [périmètre](test/benchmarks/reports/ground-region-identity-20261025/README.md). Deux objets seuls changent sur427
par OS ; 32 889 allocations/libérations et zéro erreur sur cinq parcours Memcheck.
Les grandes frontières sont vérifiées dans le noyau privé ; les autres portées
publiques/physiques ne sont pas déduites de ces sondes.

Stockage local : accumulation initiale de validations à 173,913 Go, dont 163,116 Go sous build, corrigée par retraits vérifiés.
Le [retrait des comparaisons closes](test/benchmarks/reports/storage-final-20261025/README.md) conserve les sept sources en attente, les références actives et les builds courants : `build/` passe de 21.726 à 19.713 Go logiques. Huit lots terminés sont retirés après conservation des entrées/résultats ; huit ZIP et deux conteneurs bruts sont remplacés sans perte. 184.93 Mo Linux logiques sont retirés de 63 scratchs fermés. Sept vérificateurs historiques et 27 empreintes préservées passent ; aucun rebuild déclenché. Rétention des autres writers toujours ouverte, aucune contraction du VHD revendiquée.
Les autres wrappers créant des sorties horodatées restent à raccorder au propriétaire d’archivage et à une rétention explicite. Aucun plafond disque global du produit qualifié.

Le [garde de reprise incrémentale](test/benchmarks/reports/storage-build-toolchain-20261025/README.md) choisit maintenant CMake/CTest
dans le cache du build, préserve les alias et refuse un outil absent avant
compilation. Cinq catégories, reprise réelle Windows/Linux et suite outils
qualifiées ; 19,51 Mo Windows et 19,59 Mo Linux logiques de comparaisons
fermées retirés après vérification. Autres wrappers/writers toujours ouverts.

La préparation Ground a son propriétaire commun de valeurs et de grille ; le build
fige toute l’intention avant la capture géométrique. Conversions hors représentation
refusées sans allocation native, aires exactes64 bits sans réduire la plage publique ;
les trois partitions partagent le même contrat de seuil. Les tableaux/comptes de
région restent inchangés, sans nouveau mode/défaut. [Preuves et limites](test/benchmarks/reports/ground-build-configuration-20261024/README.md).
Le propriétaire streaming [fige aussi son intention avant callbacks](test/benchmarks/reports/ground-stream-intent-20261026/README.md) :
96 scénarios par OS vérifient politique, grant, génération retenue et nouvelle
demande explicite, sans nouveau moteur ou chemin parallèle. Le [repère planaire](test/benchmarks/reports/ground-raster-owner-20261026/README.md)
est désormais possédé au commit, avec préparation pure Ground, captures par
résolution/quotas et patches stables ; Z reste explicite. Layouts denses mémorisés
et union exacte corrigent le surcoût initial mesuré sans relâcher les gardes.
Le diagnostic et la suite sont partagés avec STREAM-001, corps/physique restant ouverts.
Les compteurs/index de spans et connexions sélectionnées sont contrôlés par un
propriétaire partagé ; colonnes sans spans marchables canoniques, fin de dernière
colonne et 255spans isolés conservés. Un lien non encodable refuse le candidat,
sans publier les 63étages d’une demande64 comme le faisait la référence. Le workspace
de sweeps monotone/layers corrige son débordement sur surfaces empilées et vérifie
allocation/identités ; [preuves ciblées](test/benchmarks/reports/ground-compact-capacity-20261024/README.md).
Les coordonnées actives sont vérifiées avant encodage16 bits et les mesures
géométriques partagent leur kernel exact64 bits. La projection vérifie la capacité
BV puis emploie les bornes flottantes existantes,avec détail,sans changer la portée.
[Qualification et limites](test/benchmarks/reports/ground-mesh-coordinates-20261024/README.md).
Restent clipping/conversions horizontales,conversions restantes,
autres champs/identités watershed, ainsi que les unités d’échantillonnage : le facteur avant
conversion par cellSize reste conservé. Les bornes nulles de longueur/erreur de
polygonisation sont maintenant alignées en Java et dans le catalogue,sans changement
de défaut ni de noyau natif ;58 cas et les parcours/FFM passent sur les deux OS.
[Qualification ciblée](test/benchmarks/reports/java-ground-zero-bounds-20261024/README.md).
Sorties Ground bornées :capacité exacte admise et écriture hors tampon du corridor partiel corrigée ;912 replays par OS,48 passages natifs/ports Windows/Linux,FFM/publication,mémoire,208 paires Recast et21 benchmarks qualifiés. Passages de portails/échantillons obligatoires et vrais refus conservés. [Cinq catégories et limites](test/benchmarks/reports/ground-straight-capacity-20261024/README.md).
Trois bornes Ground identifiées alignées :angle strictement inférieur à90°,au moins deux points et capacité native de six sommets décrite au catalogue. 51 cas Java par OS,14 contrats,208 tests Python par OS,24 constructions/48 directions et48 vrais refus de budget FFM par OS qualifiés ;défauts,ABI et quatre binaires natifs conservés. [Contrats et limites](test/benchmarks/reports/ground-domain-bounds-20261024/README.md).
Rasterisation verticale : encodage commun vérifié avant cast ; route fantôme
sur altitude non représentable corrigée, refus typés conservés jusqu'à Engine.
54 passages de contrats Windows/Linux, FFM/publication, mémoire ciblée, 208 paires
Recast et 21 benchmarks qualifiés ; préparation horizontale/clipping maintenant qualifiés dans le périmètre lié ci-dessus.
[Cinq catégories et limites](test/benchmarks/reports/ground-raster-encoding-20261024/README.md).
Le lot figé est intégré après le correctif natif ;ne pas restaurer ses copies
par-dessus les régressions récentes. Le générateur décrit une borne angulaire
ouverte exacte et rejette les défauts non finis ;aucune allowlist de capacités
du backend copiée dans Java. Autres champs/parités encore ouverts ;aucune
capacité universelle ou clôture globale déduite.
Le conteneur commun possède désormais les copies/croissances non publiées ;
`reserve` conserve son bool,les mutateurs/constructeurs signalent un fait privé
intercepté aux cinq frontières existantes.775 injections par OS conservent le maillage
admis ;helper local retiré,mémoire et corpus qualifiés dans leur périmètre.
[Contrat et limites](test/benchmarks/reports/ground-storage-contract-20261024/README.md). Cela ne qualifie pas tous les kernels,
champs compacts ou épuisements mémoire système.
Les helpers privés de marquage/offset, le filtre médian et l’ancien pipeline de
couches sont retirés après découverte des consommateurs, CMake, CI, outils et tests.
La partition publique `layers`, distincte, reste active et testée ; l’érosion garde
son kernel partagé. Les constats des fonctions supprimées sont retirés avec leur
code, sans suppression de diagnostic dans les algorithmes actifs ni recomptage
global. [Retrait, contrats et limites](test/benchmarks/reports/ground-unused-kernels-20261024/README.md).

Hooks Ground adaptés :registration privée de pointeurs empruntés à l’instance liée,sans verrou ni service par monde ;l’appelant assure synchronisation,durée de vie et compatibilité des paires avec les allocations encore détenues. Code/signatures et refus sont qualifiés sans généraliser à une allocation indépendante par monde. [Contrat et limites](test/benchmarks/reports/ground-hook-contracts-20261024/README.md).

Construction Navigator :deux étapes privées empruntent les réglages pendant la construction ;le contrôleur reste propriétaire de sa copie et du backend partagé. Signature publique par valeur conservée pour son ABI,annotation locale explicite. Les tests de rétention/move/destruction,contrats et mémoire qualifient ce périmètre, sans clôture des autres propriétaires Engine. [Contrat et limites](test/benchmarks/reports/navigator-settings-borrow-20261024/README.md). Les trois dépendances Engine inutilisées sont retirées :84 sources C++ configurées passent la revue stricte Linux ;168 objets/deux archives natives identiques et24 contrats Windows/Linux conservés. [Dépendances et limites](test/benchmarks/reports/engine-include-dependencies-20261024/README.md).

Le builder de détail Ground reste hérité : son garde de configuration restauré
conserve son plafond historique de1319 lignes. Le fichier courant compte1262 lignes
après extraction de la recherche de hauteur dans son propriétaire géométrique partagé.
Cette qualification ne termine pas sa décomposition globale ni ARCH-001. [Contrat,code compilé et limites](test/benchmarks/reports/ground-sampling-owner-20261024/README.md).

Priorité utilisateur du22octobre : restructuration du code de production
avant nouvelles fonctionnalités, modes/API et optimisations algorithmiques.
Toutes les familles doivent offrir contrats substituables, composition par
fonctionnalité et commandes/événements typés possédés.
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
Le lot ABI1.139 est repris après qualification des propriétaires et autorisation
de reprise : correction de couverture et reçu public, distincts des extractions
sans changement comportemental. [Qualification](test/benchmarks/reports/catalog-base-cohort-20261023/README.md).

La composition de freinage initial réutilise le workspace et le contrat de
résultats natifs ; les sources communes et le maintien d'occupation ont un seul
propriétaire. [Revue et limites du lot](test/benchmarks/reports/initial-braking-host-20261022/README.md).
Le scan élargi conserve deux constats hors du périmètre réparé : padding de
Runner (43 octets signalés) et initialisation redondante de
`ActorObservation::dynamics`. Les unités/headers propres au lot sont revus
séparément ; aucun « zéro warning » transversal n'est établi (LINT-002).

Ergonomie C++/Java : le [guide de contribution](docs/sdk_development.md) relie
contrats, transports et consommateurs. Sa pipeline globale situe la composition
multi-agent au-dessus du routage individuel ; CBS, certification, publication et
exécution ont leurs responsabilités distinctes. Les cinq rôles Intent/Candidate/
Certificate/Admission/ExecutionAuthority sont désormais un critère obligatoire de
revue, avec correspondance aux propriétaires existants, migration verticale bornée
et retrait des chemins remplacés ; [mandat](CODE_REVIEW.md#composition-par-cinq-contrats).
Les points d'entrée actuels et la règle d'extension sont documentés, sans déclarer
le chaînage Ground entièrement qualifié. Le contexte de tentative, les refus
typés et l'acquittement hôte font partie du mandat. La première tranche Ground
croisée puis perturbée est [cartographiée](docs/extensibility_audit.md#qualification-des-compositions).
Le témoin C++ ajoute dix configurations, treize contrats Windows/FFM/publication
et un rejeu identique contre le SDK figé1.138 ; Linux est qualifié dans le lot de catalogue commun ci-dessus. Les portées des commandes
restent distinctes ; aucun plafond global implicite ni autorité de toutes les
familles n'est déclaré par ce premier témoin.
[Cinq catégories et limites](test/benchmarks/reports/ground-composition-journey-20261022/README.md).
Les trois parcours et la matrice exécutable sont maintenant qualifiés dans
le lot de composition ; les autres familles restent à revoir. Pas d'épisode transversal sans manque reproduit ; les nouveaux
algorithmes sont différés pendant cette qualification. [Cadrage et limites](test/benchmarks/reports/transactional-composition-20261022/README.md).
Le catalogue de validation devient
consultable et ses scopes composables en un graphe, sans perdre les contrats
natifs/Java. La construction de cohorte est nommée : agrégats C++20 dans Studio,
transport et tests ; builder Java avec six présences numériques requises,
validation/copie canonique unique et constructeur compatible. 17 contrats/FFM
et publication par OS, six objets et deux SDK natifs identiques, revue stricte
de trois unités passent. La récupération Ground reste à composer sans masquer
permissions, ownership, refus ou publication atomique.
[Quatre catégories et limites](test/benchmarks/reports/cohort-named-inputs-20261021/README.md).
[Qualification d'outillage et limites](test/benchmarks/reports/sdk-development-20261021/README.md).
Résolution CMake : 9 894 classifications réelles conservées Windows/Linux,
canonicalisations26 697→12 993 sans nouveau cache ; 190 tests d'outillage par OS
(187 exécutés, trois ignorés distincts), 48 configurations de propriété et
deux contrats après régénération par OS. Les durées instrumentées ne prouvent
aucun gain CPU global. Coûts Git/WSL et orchestration de récupération encore ouverts.
Les gardes partagent un inventaire explicite limité à la configuration :
114 sous-racines/1 291 fichiers identiques Windows/Linux, 237→15 expressions
récursives surveillées. Les gardes de propriété/noms restent actifs, ainsi que
la régénération sur ajout/suppression ; liens, alias et motifs conservent le
parcours natif. Les mesures de vérification des globulations sont isolées du
coût total de configuration/compilation. Prochaine action d'ergonomie : conserver
ce retour court dans la composition du catalogue Ground ; coûts Git/WSL et
entrées de récupération toujours ouverts. [Cinq catégories et limites](test/benchmarks/reports/source-inventory-20261022/README.md).
[Cinq catégories et limites](test/benchmarks/reports/sdk-include-resolution-20261021/README.md).

Publication corporelle Studio : contrat de valeur et interfaces natives séparés
de l'orchestration Runner et du transport JSON. Scratch possédé/admis réutilisé,
frame physique sans préfixe sur refus/exception ; six unités passent la revue
Clang ciblée, puis le test du rapport est revu après ajout de ses assertions.
L'ordre d'includes de `scene/document.h` est réparé ; les 35 fichiers C++ du
raccordement réservé passent le format et dix unités passent Clang/tidy ciblés.
Le module de continuation dépend d'un contrat explicite, séparé du Runner et de
la publication physique. Le garde vérifie ses includes transitifs ; le diagnostic
de progression est une valeur native, sans transfert ou double exécution.
Le plafond historique de trace est désormais un choix utilisateur issu du schéma,
copié/persisté/rapporté ; aucun baseline augmenté. L'admission des traces et de
la mémoire transversale reste ouverte sous ARCH-001/PUB-001 ; le ledger de
publication ne borne que son owner et le staging, pas le RSS ni les autres owners.
Formations mobiles, métadonnées de comportement/terminaison et physique externe
ne relèvent pas de cette transaction. La continuation native est raccordée sous
permission explicite ; ordre/dépendances, occupations futures et récupération
restent ouverts sous PLAN-001.
[Cinq catégories et limites](test/benchmarks/reports/studio-actor-frame-20261021/README.md).

Le sélecteur emprunté des deux candidats partage le certificat géométrique ; aucun stockage ajouté, complexités ciblées 2/3/1. Fitting et bordure sont séparés dans le lot propriétaire actuel, sans nouvelle exception de seuil ; la revue globale reste ouverte. [Revue et qualification ciblées](test/benchmarks/reports/curve-repaired-certificate-20261020/README.md).

`RouteGraphView` sépare désormais les valeurs/adjacences du noyau de réparation
partagé, sans copie LPA*/D*. La représentation différée et sa parité
C++/C/Java/Studio sont qualifiées dans leur périmètre, avec politiques/sortie séparées et
publication finale commune. Les deux diagnostics hérités du header
`IndexedAdjacency` sont corrigés avec son fixture, sans changer le code produit :
[contrats, annotations locales motivées et mutants](test/benchmarks/reports/indexed-lifecycle-20261024/README.md). Le scan global reste ouvert. Le
grant persisté, la transaction collective et le transfert explicite au repos sont
qualifiés dans leurs périmètres ; le déclenchement et la récupération collective
avant recouvrement restent ouverts sous PLAN-001, sans garantie générale de
progression. [Extraction et preuves](test/benchmarks/reports/incremental-graph-port-20261020/README.md).

Le suivi anticipé partage le checkpoint de transaction, le contrat statique du
visiteur ULP et l’identité binaire des états avec les prévisions de réservation.
Le workspace reste dans `control/schedule`, limité à un rollout isolé ; les
anciennes captures/prédicats redondants sont supprimés. Le refus strict du
contrat CBS est corrigé après requalification des14diagnostics courants :
[huit sites et code produit conservé](test/benchmarks/reports/cbs-explicit-widening-20261024/README.md). Le nouveau contrat d’identité
et son consommateur gardent leur qualification ; le scan global reste ouvert.
[Contrats, complexités et preuves](test/benchmarks/reports/ground-prediction-gate-20261020/README.md).

La revue du garde contrôleur conserve trois diagnostics stricts identiques à
la référence : paramètres Vec3 adjacents de `rotateTowards`/`followTrajectory`
et complexité33>25 de `makeIntent`. Aucun nouveau diagnostic, aucune suppression ;
conformité globale non établie. [Revue et portée](test/benchmarks/reports/ground-zero-distance-repair-20261020/README.md).

Guidance stationnaire : familles séparées sous `StationarySeedSink`, table
immuable de phases/cardinalités, marge de proposition partagée, métadonnées de
capacité communes C++/C/Java. Trois unités de production passent la revue stricte
ciblée ; cinq diagnostics de fixture sont reproduits sur référence, sans nouvelle
suppression. La revue des consommateurs conserve le suivi courbe et ses constantes
de projection parmi les sujets ARCH-001/KIN-001 ; les trois refus actuels de suivi
ne sont pas attribués à CBS. [Extrémités, cinq catégories et limites](test/benchmarks/reports/ground-endpoint-visibility-20261019/README.md).

Guidance Studio : propriétaire de requête explicite indépendant, héritage compatible et configuration source conservée ; persistance/snapshot/rapports partagent le codec, contrôles GUI partagés, transaction de préparation commune. Schéma5, frontière de cadence4 stable, aucun algorithme recopié ni défaut ajouté. Les six demandes indépendantes par plateforme reproduisent les propositions sûres attendues ; progression des grands groupes encore partielle. [Contrat et qualification](test/benchmarks/reports/studio-guidance-routing-20261019/README.md).

Le constat cognitif31 du codec de formations est levé par la décomposition propriétaire qualifiée au garde25 ;le catalogue de clés conserve ses corps et524 cas par OS. [Étapes et preuves](test/benchmarks/reports/formation-codec-stages-20261023/README.md), [Migration des clés et limites](test/benchmarks/reports/string-contract-audit-20261023/README.md). Ce résultat ciblé ne qualifie pas Studio globalement.

Revue ciblée du19octobre : padding Runner36octets signalé identiquement sur la référence et le candidat, sans changement de champs. Trois checks stricts passent ; le quatrième conserve ce diagnostic hérité, sans suppression ni propreté globale. Réexaminer le layout avec ses contraintes de durée de vie sous ARCH-001/LINT-002 ; [preuve de référence](test/benchmarks/reports/studio-intent-completion-20261019/README.md).

Certificat affine possédé par `framework/math`, service de position cinématique partagé par contrôleur, prévision d’intention et vitesse réciproque : contrat de calcul pur, moteur dyadique borné réutilisé, aucun état ni algorithme dans Java. Les 150 milieux sont qualifiés directement en C++ ; les bindings historiques passent, mais leur rejeu dédié via C/Java reste non exécuté. [Architecture et preuves](test/benchmarks/reports/kinematic-affine-rounding-20261019/README.md).

Intentions physiques : l’éligibilité des détours après un refus noPath reste dans
la stratégie stopping, avec les proposants, rollouts et certificats communs ; aucun
algorithme ajouté aux transports. Le nouveau coin est qualifié sur54 variantes
C++ natives et les consommateurs C/Java existants passent, sans campagne de ces
54 coins sur chaque transport. Cette parité dédiée reste ouverte avec PLAN-001.
Les refus numériques sont corrigés dans le lot affine. La file locale est maintenant attribuée au choix séquentiel et au suivi du coin ; le prototype coopératif passe24/24 scènes Linux avec six directions, mais possède des captures stables via des owners de prévision détournés pour l’essai. Le propriétaire commun IntentControllerCapture est maintenant consommé par les prévisions existantes, avec remplacement fort, emprunt constant et crédits local/partagé rendus après destruction. Avant coopération : certification/publication de groupe partagée et allocation optionnelle après admission du groupe ordinaire ; puis variations et consommateurs. [Propriété et preuves](test/benchmarks/reports/intent-controller-capture-20261019/README.md). [Diagnostic et obligations](test/benchmarks/reports/ground-queue-causality-20261019/README.md).
[Contrats et limites](test/benchmarks/reports/ground-terrain-detours-20261019/README.md).

Le prédicat de contact temporel et la somme primitive des rayons appartiennent au framework mathématique ; les ports statiques de paires/sondes, réservations, MAPF et corde stationnaire les consomment sans algorithme Java. Cache privé inchangé à 72/96/32 octets pour clé/entrée/conteneur ; charges et politiques de frontière conservées. Le diagnostic de représentation impose de conserver les échantillons logiques à travers délais/stamps/consommateurs ; la simple égalité affine avant transformation ne suffit pas. La vue logique empruntée est maintenant intégrée dans l’index sous contrat privé de données : accès par valeur, source immuable, pas de pointeur contigu exposé ; captures PMR et layouts conservés. Le propriétaire compact ordinaire est raccordé aux catalogues Engine/Studio, avec admission PMR et pic des générations ; modèles pilotés/actions et budget transversal restent partiels. [Périmètre et limites](test/benchmarks/reports/owned-forecast-points-20261018/README.md). [Vue, revue et limites](test/benchmarks/reports/logical-point-read-20261018/README.md). [Diagnostic](test/benchmarks/reports/forecast-representation-20261018/README.md). La revue étendue identifie encore les calculs de `motion/control/formation/motion_validation.h`, les marges individuelles float et les temps témoins approximatifs comme contrats distincts à auditer ; aucune qualification globale de physique. Les diagnostics IndexedAdjacency alors signalés sont maintenant qualifiés dans le [contrat de cycle de vie](test/benchmarks/reports/indexed-lifecycle-20261024/README.md) ;les autres constats restent ouverts. [Architecture, preuves et limites](test/benchmarks/reports/continuous-contacts-20261018/README.md).

Cycle de vie du contrôleur séparé sous son contrat existant : sept méthodes déplacées, 15 corps conservés ; garde CMake de 600 lignes rétabli sans exception. Validation/commandes restent dans le noyau ; aucun détour géométrique livré par cette extraction. [Cycle de vie et garde CMake](test/benchmarks/reports/controller-lifecycle-build-20261018/README.md).

Le freinage sans cible est un état interne sous contrat de valeur, séparé de la sélection et certifié par le noyau physique commun ; C/Java et Studio consomment ce noyau. La composition au démarrage est admise séparément : les régions actives traversent le catalogue jusqu’aux contrôleurs prévus, via des adaptateurs de valeur et les certificats natifs existants. Son orchestration héritée reste à 131 de complexité cognitive contre 137 avant ; la revue globale/SRP reste ouverte. La reprise multi-occupations en cours d’exécution reste à définir sous contrat de durée de vie, crédits et transaction des horaires, puis à qualifier dans ses ports. La sélection au repos avec cycle de vie distinct perd encore sept réussites dans le flux inversé ; 58 contrôleurs arrivent seuls mais deux catalogues temporels refusent leurs marges. Les copies et la table de crédits diagnostiques ne constituent pas une admission mémoire produit. [Contre-exemples et composition à vérifier](test/benchmarks/reports/ground-occupation-divergence-20261018/README.md). [Freinage, cinq catégories et limites](test/benchmarks/reports/ground-occupation-recovery-20261018/README.md)

Le garde Studio garde ses règles et son délai30s. Son résolveur de snapshot
partage les préfixes POSIX, délègue les liens au résolveur natif et ne conserve
rien entre audits ; chemins profonds sans récursion Python. Profil WSL96,88→10,70s,
80319→1993 appels stat/lstat ; CTest9,19s. Deux régressions rouges/vertes,
31 contrats Linux ;29 contrats Windows et deux tests de liens indisponibles.
Les208 sources du HEAD ont les mêmes diagnostics. Aucun gain natif ni audit
global déduit. [Quatre catégories et limites](test/benchmarks/reports/studio-boundary-resolution-20261018/README.md).

Le proposant stationnaire possède un contrat public natif unique, avec transports
C/Java délégués et staging C admis au ledger. Passages étroits du proposant stationnaire sous contrat commun : coins puis sorties de paires après noPath, quotas cumulés et graphes libérés séquentiellement. 72 variantes nouvelles et 216 détours, 144 cas C/Java identiques sur Windows/Linux ; 57 contrats puis 15 finaux par plateforme, FFM/publication, revue stricte et sanitaires partiels. Douze grands replays sûrs : mode9 tourné26→40 fins observées,24 non terminés ; cinq autres configurations identiques. 72 anciens rejeux identiques ;21 exécutables de benchmarks identiques, preuves réutilisées par identité. Checkpoint du cas amélioré99 612→250 024octets, sans gain CPU ni pic RSS revendiqué. [Passages, cinq catégories et limites](test/benchmarks/reports/stationary-narrow-passages-20261018/README.md). [Sortie admise héritée](test/benchmarks/reports/stationary-owned-output-20261018/README.md) Les calculs et les 216 variantes
sont conservés ; le validateur refuse désormais le flag fineGraph de provider.
Aucun calcul de recherche Java.
Le transport distingue erreurs de records, refus de chemin et exceptions hôtes ;
la régression du compteur C sur exception est conservée. API qualifiée Windows,
puis C ABI/FFM et publication Linux x86_64 : 72 cas/288 points identiques
sur les quatre ports C/Java. Le garde conserve ses deux timeouts ; neuf tests
de mutation passent après isolation des entrées, audit réel et fraîcheur conservés.
[Qualification Linux et limites](test/benchmarks/reports/stationary-guidance-linux-20261018/README.md).
Noyau GCC/Clang et sanitaires partiels ; aucune nouvelle campagne sanitaire. La préparation de la transaction Studio existante est isolée derrière un port
privé injecté ; configuration par valeur avant callbacks, admission/pic et
propriété de terrain conservés. 14 corps de gardes inchangés, neuf contrats
Windows et GCC/Clang/sanitaires partiels ; 12 configurations et comparatif
aligné passent. Propriétaire144→152octets, préparation808→808 sous GCCx64,
sans gain CPU revendiqué. La composition de guidance hors région, sa permission
et sa certification de fitting restent à livrer. [Preuves et limites](test/benchmarks/reports/arrival-plan-preparation-20261018/README.md).
HostTrajectoryConstraint conserve un include Engine hérité à découpler ; aucune
conformité transversale ni borne RSS déduite. [Preuves et limites](test/benchmarks/reports/stationary-guidance-public-20261018/README.md).

Le helper d’identifiants est rangé dans son propriétaire motion/agent, ancien
header privé retiré et quatre imports migrés. Contenu identique, garde isolé
rouge/vert sur35523cd7, GCC/Clang et36prévisions par compilateur passent ;
[portée du déplacement](test/benchmarks/reports/controller-identifiers-package-20261018/README.md). Aucun comportement ajouté par ce lot.

Contrôles publics propagés au routeur retenu via port privé emprunté, sans nouvel ABI/réglage : refus sans préfixe et état réutilisable, trois familles CPU ; commentaires détaillés temps/mémoire. Régression publique rouge/verte, 71 contrats Windows distincts/FFM/publication, GCC/Clang, sanitaires partiels, Recast édité aller/retour et 66 196 records CSV identiques hors temps. Huit unités strictes du périmètre passent ; deux diagnostics IndexedAdjacency hérités et préparation provider cognitive40 restent ouverts. 21 comparatifs qualifiés, absolus20/21 avec streaming336,661ms>320 conservé ; aucune qualification GPU matériel ni gain CPU global. Noyau de guidage stationnaire natif qualifié dans son périmètre privé : 216 variantes,32 contrats Windows/FFM/publication,GCC/Clang/sanitaires partiels,132392 enregistrements Recast identiques hors temps ;trois compositions privées64/64 en4/2/2489pas,ledgers finaux nuls. Reconstruction et certificat scalaire partagés,aucun nouveau réglage/ABI ;composition Studio qualifiée sous permission distincte ; [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md). Support de remplacement Studio indépendant du plan source :45 variantes natives,64 publications répétées/128 remplacements,33 contrats Windows/FFM/publication,GCC/Clang et sanitaires partiels,strict4 ;anciens plans/courbes libérés et terrain valide. Trois continuations privées64/64 et faits JSON identiques. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md). Composition Studio qualifiée sous permission distincte ; [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md). [Contrat et limites](test/benchmarks/reports/plan-support-ownership-20261018/README.md). [Cinq catégories et limites](test/benchmarks/reports/ground-guidance-kernel-20261018/README.md). [Contrats et limites](test/benchmarks/reports/incremental-cooperative-20261018/README.md).

Ownership du ledger : copies locales aux deux entrées antérieures, paramètre
par valeur pour la nouvelle construction contrainte native. Contrat public et
capture RAII privée partagent le fitter ; capture cognitive5, constructeur17.
Suppression lint locale de suggestion de référence justifiée par les mutations
testées. `buildRoute` hérité113 et le fitter monolithique restent à revoir.
La fin de cohorte Studio compose désormais `IRestedArrivalRetarget` après
placement initial validé ; contrôle global/individuel, révisions/stamps et
publication de groupe sont qualifiés dans le périmètre explicite. Le prévisionnel
terminal réutilise le rollout commun ; les commentaires exposent temps/espace et
coûts exclus. Le port privé MotionPlanSupportAccess retient le terrain sans nouvel
alias du plan source ;read-set transitoire et gardes de révision conservés. Support de remplacement Studio indépendant du plan source :45 variantes natives,64 publications répétées/128 remplacements,33 contrats Windows/FFM/publication,GCC/Clang et sanitaires partiels,strict4 ;anciens plans/courbes libérés et terrain valide. Trois continuations privées64/64 et faits JSON identiques. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md). Composition Studio qualifiée sous permission distincte ; [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md). [Contrat et limites](test/benchmarks/reports/plan-support-ownership-20261018/README.md).
Les quatre rétentions ciblées sont migrées via le même port ;BodySupport ne conserve
plus le plan provider et les formations n’allouent plus de façade pour leur oracle.
Le GroundTrajectoryConstraint conserve ses vues par valeur et leurs snapshots partagés,
indépendamment du plan ;revue de l’ownership et tests de durée de vie retenus. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md).
Les copies opaques de contraintes ne sont pas décomposées implicitement.
Les bornes héritées de projection Editor32/8 restent à classifier/migrer vers leur
configuration propriétaire sous KIN-001/ARCH-001 ; ce lot ne les change pas.
Complexités héritées :correction Ground66,préparation native des formations42,
préparation/pas Studio35/33 ; aucune conformité SRP globale annoncée.
[Transaction et limites](test/benchmarks/reports/studio-rested-retarget-20261018/README.md).
Ports directs de construction C/Java et intégration produit de la guidance non qualifiés ;
aucune conformité globale déduite des tests ciblés.
[Contrats, exceptions et limites](test/benchmarks/reports/constrained-plan-construction-20261018/README.md).

Séparation sécurité/progression : `StoppingDetourProposal` distingue direction
disponible et commande valide ; génération, admission et sélection restent
natives, derrière le dispatch existant. Raffinement uniquement sur maintien
collectif au repos exact ; mêmes services de rollout/certification/budgets.
Trois unités strictes, production nouvelle/modifiée au plus13 ; `improveStops`
inchangée reste29. Les oracles de fixture sont séparés (4/6), orchestration28→18.
Commentaires temps/espace, allocations et callbacks explicites ; aucune nouvelle
source de production ni conformité globale annoncée. L’orchestration des accès
occupés reste sous ARCH-001/PLAN-001.
[Contrat et qualification](test/benchmarks/reports/ground-deferred-detours-20261017/README.md).
[Garde, rejet et limites](test/benchmarks/reports/ground-interval-reserve-rejected-20261017/README.md).

Contrôleur commun des régions d’arrivée rangé sous `motion/control/arrival/`, sans duplication ni changement du calcul : garde 7/7, GCC/Clang liés à l’ancien SDK et 11 compositions Linux passent. [Propriété et limites](test/benchmarks/reports/arrival-controller-package-20261017/README.md).

Routage Ground intra-polygone : le filtre refuse un trajet reconstruit mais ne
génère pas ses contournements. Le contrat partagé de candidats spatiaux, ses
budgets/ownership et ses consommateurs restent à construire sous PLAN-001 ;
la sonde privée n’est pas admise en production. [Accès spatiaux et limites](test/benchmarks/reports/ground-route-access-20261017/README.md).

Préparation Studio : records privés limités aux seuls champs publiés ; port
`ArrivalRoutePreparation`, budget partagé et publication sans exception conservés.
Un candidat temporaire remplace les états complets retenus par participant ;
stockage O(n + P), transfert/admission/libération hors requêtes O(n + S + R).
Variables et coûts exclus explicités près du code, selon la nouvelle règle
permanente de commentaire de chaque optimisation dans CODE_REVIEW.md. Deux
unités strictes (maximum cognitif production14), includes directs réparés,
GCC/Clang ASan/UBSan partiels et ownership revus. Aucun SDK/ABI/config ajouté,
ledger des chemins conservateur ; mémoire totale, autres familles et hôtes
restent hors de ce périmètre. [Preuves et limites](test/benchmarks/reports/ground-arrival-staging-20261017/README.md).

Contrats d’arrivée : tolérance ordinaire au bout projeté, contenance des places
de formation et sous-régions distincte. La reprise entre buts distincts proches
vit dans `motion/avoidance/intents`, derrière son contrat privé existant ;
elle emprunte les réglages du contrôleur et la loi pure de ralentissement.
Le dégagement d’un but partagé conserve sa préférence historique. Éligibilité
de voisinage et certification corporelle restent séparées ; pas de nouvelle
famille, stockage, réglage ou ABI, ni logique chez les consommateurs. Trois
unités strictes, complexité de stratégie au plus 12 et fixture au plus 8 ;
audit transversal/parité des topologies et hôtes encore ouverts. Les essais
de rayon intérieur et de ralentissement trop large restent rejetés.
[Qualification et contre-exemples](test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md).

Affectation partagée :protocole de travail des potentiels distinct du départage, kernel unique,annulation et PMR conservés ;formations historiques inchangées. 3072matrices et lint strict ciblé,77contrats et bindings passent ;audit transversal ouvert. [Contrats et preuves](test/benchmarks/reports/assignment-zero-potentials-20261016/README.md). Consommateurs de capsules :corpus unique,préparation/publication/rejeu séparés ;C11 public sans algorithme,Java FFM sans planificateur local. 48configurations à quatre sur sol plat,192arrivées par port Windows ;C++ Linux48/48. Complexité des tests≤23 C/18 C++,deux unités strictes ;copie de bits de taille prouvée documentée. Îlot C/Java à huit et audit transversal restent ouverts. [Preuves](test/benchmarks/reports/ground-capsule-binding-parity-20261016/README.md). Configuration Studio :adaptateur pur partagé dans scene,ancienne construction locale retirée ; dix unités Clang strictes et110Studio,baseline164,SDK/ABI inchangés. Les scènes anciennes gardent leur fenêtre ; les nouveaux documents prennent le défaut natif0,05s. Autres préréglages et audit transversal restent ouverts. [Contrat](test/benchmarks/reports/studio-reservation-timing-20261015/README.md).

Placement terminal : port de propositions emprunté, stratégies natives séparées et
composition immuable, fabrique commune de contrôleur ; consommateurs Engine/C/Java/
Studio et paramètres conservés, ABI additive1.126. Sept unités strictes ; mesure
cognitive dédiée2–22 (fonctions sans branche non signalées), contrôles inchangés.
L’alias inutilisé est retiré, le mode spatial reste consommé. 83 contrats ciblés,
FFM/publication et 21 comparatifs passent dans le [périmètre](test/benchmarks/reports/ground-arrival-subregions-20261015/README.md).
L’admission des intentions et ses régressions sont conservées. Restent les
approches/flux, les orchestrateurs historiques volumineux, les autres capacités
et l’audit transversal ; aucune conformité architecturale globale. Les deux
profils courts donnent une attribution indicative du support terrain et de
l’échantillonnage ; aucun gain CPU ou diagnostic global des boucles revendiqué.

Budget CBS : politiques dans leur souspackage derrière un port statique commun, dispatch immuable ; aucune géométrie dans la politique. Échéance relative pure partagée avec le transport C ; caches et ledgers PMR existants conservent leur ownership. C++/C/Java/Studio alignés dans les scopes du lot ; autres familles, lectures directes et mémoire hors recherche restent à auditer. [Contrats et limites](test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md).

Contrôle partagé d’exécution : échéance max sans lecture d’horloge, priorité d’annulation conservée ; cinq catégories sous PLAN-001. Des lectures directes subsistent dans Ground, Surface, MotionPlan, provider géré, batch et sessions : migrer sous les contrats existants sans déplacer validation, priorité des refus ni observateurs. [Profil et périmètre](test/benchmarks/reports/execution-unlimited-clock-20261012/README.md).

Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale. Arrivée discrète et raccord au segment actif portés par le follower partagé ; oracle emprunté, origine possédée par valeur immuable, paramètres et quotas publics réutilisés, aucun algorithme dans les bindings. Les deux consommateurs du helper passent Clang strict ; sources/dispatch partagés et ownership conservés. L’oracle de foule refuse boîtes, corps inclinés, modèles/actions et dimensions mixtes ; capsules verticales égales sur Ground plat sous preuve globale de recouvrement :37scènes/296arrivées par plateforme,6contrats Windows et74relectures finales. Parité C/Java des nouvelles combinaisons et autres corps encore à qualifier. [Preuves](test/benchmarks/reports/ground-capsule-reservations-20261016/README.md). [Périmètre Ground](test/benchmarks/reports/ground-discrete-rejoin-20261014/README.md).

La carte Java déclare maintenant le port `coordination.cbs` et ses six packages
consommateurs. L’oubli de propriété est corrigé sans élargir les règles inverses ;
13 gardes, 7 CTest bindings et FFM/publication passent. Aucun algorithme Java ajouté.
[Propriété CBS Java](test/benchmarks/reports/java-cbs-transport-20261009/README.md).
Préparation Java : les deux dépendances partagées de `motion.schedule` sont déclarées, sans cycle ni retour autorisé ; 14 contrats et audits passent. [Preuve ciblée](test/benchmarks/reports/java-preparation-ownership-20261020/README.md).

La frontière isolée `view` ne contient plus l'adaptateur de configuration CBS.
Le contrat emprunté et l'implémentation GUI sont sous `panels`, hors des valeurs
de vue ; garde inchangée et réimport transitif refusé. Quatre catégories bornées
passent, sans conformité globale établie.
[Correction Studio](test/benchmarks/reports/studio-cbs-panel-boundary-20261009/README.md).

Migration RGN demandée le 2 octobre : contrats et consommateurs C++/C/Java/CMake/
Studio renommés ensemble ; garde d’identité ajouté, anciens formats réservés à
la lecture. IDs intégrés figés dans un contrat numérique commun C++/C/Java.
SDK installé C++/C/plugin, Java/Javadoc/publication locale, 12 contrats de frontière
et outillage Linux (119 exécutés, trois ignorés) validés dans le lot de migration.
La correction KIN-001 partage la projection continue indépendamment de l'arrivée,
avec la prévision physique et ses budgets conservés : 375/375 fonctionnels
Clang 22, Java FFM/publication et 21/21 benchmarks séparés passent. Cela ne
certifie pas un gain temporel ni la conformité architecturale du projet entier.
Le consommateur Java de formation utilise l'endpoint natif projeté, sans
tolérance élargie ni copie d'algorithme.
[Qualification actuelle du suivi](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
[Reproduction et rejeu complet Java](test/benchmarks/reports/java-formation-endpoint-20261002/README.md).
La revue globale reste ouverte. Les hints de groupes entiers refusés restent
hors main : injection des contrats et admission des 4 096 octets de métadonnées
hors PMR doivent être établies avant toute sélection ; propriétaire PLAN-001.
[Diagnostic et refus](test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md).
[Preuves et limites de migration](test/benchmarks/reports/rgn-identity-20261002/README.md).

La recherche CBS ne choisit plus elle-même son conflit : concept statique,
implémentation sans état et composition explicite, avec validation commune des
bornes racine/enfants. Moteur 39 → 22, 128 substitutions et optimum indépendant,
contrats CBS/Recast et parité C++/C/Java validés.
[Contrats et limites](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
La préparation compose maintenant temps (3/13), admission de sortie (5/5),
scratch/copie (3/1/4) et certificat d'extrémités fixes (12), avec des contrats
de valeur privés. Le contrôle d'occupation suit un concept statique distinct
de son implémentation physique et des diagnostics (8/3). La capture de capacité
retenue possède les identités dans une valeur PMR non copiable, calcul 6 ;
croissance/ordre/refus et indépendance des sources caractérisés. La capture des
indices possède conteneurs/bornes PMR et emprunte les points, calcul 6 : ordre,
identités, neuf refus d'allocation et quinze annulations caractérisés.
Les services de paires distinguent premier contact et témoin sous contrats
statiques : géométrie empruntée, diagnostic (1) et enrichissement positif (2).
Kernels continus et bande partagés. L'admission des départs (10) satisfait des
contrats ordinaire/route imposée ; acceptation injectée, repos physique partagé
avec la priorité, 36 864 comparaisons à un oracle indépendant. Travail/objectif/capacité des nœuds sont aussi séparés sous contrats statiques
consommés par le contexte commun, avec refus et compteurs conservés.
Composition mémoire RAII stable (3), mécanisme de pic sous contrat PMR dans le
framework ; ressources/leases restent vivants jusqu’au contrôle final.
Complexité 125 → 11. Cinq catégories
qualifiées et quatre anciens catalogues exactement conservés.
[Services et limites](test/benchmarks/reports/cbs-pair-contact-20261003/README.md).
[Départs et contrats](test/benchmarks/reports/cbs-departure-admission-20261003/README.md).
[Admissions de recherche et preuves](test/benchmarks/reports/cbs-search-admission-20261003/README.md).
Ordre des tiers/restrictions, marges et témoin précédent conservés ; contrôles
substituables et dix-huit croisements transformés caractérisés.
Rollback, contrôle final, refus des
allocations scratch et ownership sont caractérisés ; absence de certificat
d'extrémité distincte de la certification des trajectoires mobiles.
A11 est intégré dans le périmètre de préparation, avec ownership, ordre des
contrôles et budgets conservés ; l’audit global ARCH-001 reste ouvert.
[Composition mémoire et limites](test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
Le rejeu historique sur b89937cf passe 400/400 Linux x86_64, outillage et Java ;
les quatre catalogues archivés conservent leurs arrivées/refus. L'objet CBS
antérieur aux captures capacité/indices produit exactement les mêmes métriques
sur ces quatre cas. Cela ne remplace pas l'audit global ; les deux refus à 24
et les écarts antérieurs avec Windows ARM64 restent suivis avec REG-002.
[Rejeu et isolation des captures](test/benchmarks/reports/historical-replay-20261003/README.md).
[Phase et caractérisation](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Admission de sortie](test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Matérialisation](test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Extrémités fixes](test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Occupation et diagnostics](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Capacité retenue](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Capture des indices](test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Sources et choix d'expériences](docs/cbs_scalability.md).

Le consommateur Studio conserve aussi le témoin natif de conflit pour la boucle
commune d'affectations, avec refus de capacité distinct et remise à zéro des
réservations initiales à chaque tentative. Contrats publics et stratégies restent
chez leurs propriétaires ; A9 documente la revue et ses limites.
[Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Le mandat [CODE_REVIEW.md](CODE_REVIEW.md) demeure obligatoire ; il accompagne
PLAN-001 et n'en bloque pas la reprise. Kernel/transport, codecs Java et nombreuses
frontières Studio sont séparés. Contrats, helpers et propriétaires sont dans la
[carte](docs/frameworks.md), les travaux restants dans la [matrice](docs/architecture_review_findings.md)
et l'[audit de stratégies](docs/algorithm_strategies.md).

Restent responsabilités de session/frames, familles encore mélangées, budgets,
callbacks/réentrance, audit sémantique C++/C/Java/Studio et code mort. Le nombre
d'exports ou d'enums ne prouve pas la parité comportementale. Le mode SDK sans
locomotion n'a pas de contrôle Studio livré par son lot.
Le placement géométrique individuel reste sans allocation et sans dépendance
Engine/CBS. Le service de groupe ABI1.128 ajoute des stratégies natives sous
contrats, un dispatch immuable et le matching partagé avec scratch O(n) admis.
C++/C/Java et le consommateur Studio sont qualifiés dans le périmètre du
[rapport](test/benchmarks/reports/ground-perimeter-arrival-20261017/README.md) ;
la parité physique complète des hôtes et l’audit transversal restent ouverts.
Dernier audit AST cité le 2 octobre : aucun **nouveau** clone substantiel,
213 fichiers à parsing limité préexistants ; ce n'est pas zéro duplication
globale. Les trois clones historiques d'import Java restent à revoir.
[Preuves ciblées](test/benchmarks/reports/cbs-occupancy-20261002/README.md).

<a id="sem-001"></a>
## SEM-001 — Identités sémantiques extensibles

`NavSemantic` est fermé ; `NavAreaMetadata::valid()` borne encore les valeurs
à `restricted` et le filtrage public utilise un masque de 32 bits. Une catégorie
unique ne compose pas directement des propriétés orthogonales.
[Contrat](modules/rgn-engine/include/rgn/planning/semantic/navigation_semantic.h),
[validation](modules/rgn-engine/src/planning/semantic/navigation_semantic.cpp).

Définir identités hôtes typées, catégories combinables, règles de priorité/coût,
inconnus/doublons/collisions et limites déterministes. Migrer C++/C/Java sans
allocation ni recherche de chaînes par expansion ; mesurer avant/après et tester
zones superposées/restrictions. Ajouter un enum ou renommer ne ferme pas ce ticket.

<a id="lint-002"></a>
## LINT-002 — Constats de l’analyse statique courante

Le [noyau de contrôles](test/benchmarks/reports/motion-control-search-20261031/README.md) est désormais séparé de son évaluateur : contrat statique,
état local et phases bornées partagés ; ancien chemin inline supprimé. Trois seuls
contrats directs avant/après par OS, cinq catégories126/9/9/12/24 et36 traces
historiques par OS préservées ; CSV modèle identiques. Les quatre unités finales
passent strict/cognitif au seuil25 inchangé : le constat local58 est corrigé.
Aucun algorithme, mode, défaut ou budget changé ; les parcours physiques restent
incomplets et ne deviennent pas une preuve d’infaisabilité globale.

La [provenance du pas piloté](test/benchmarks/reports/driven-step-stamp-20261030/README.md) passe en strict sur
six unités ; cinq unités de production et nouveaux helpers sous25. La fixture
`composedReplay` reste à55, seuil25 : corps strictement identique en LF à la
référence, diagnostic intégral conservé. Elle reste sous LINT-002/ARCH-001/KIN-001 ;
aucune suppression ni qualification cognitive globale du fichier de test.

Le [reçu physique Lab](test/benchmarks/reports/lab-step-receipt-20261029/README.md) conserve le constat cognitif hérité `runLab`86 sur original et candidat, seuil25 inchangé. Quatre unités strictes finales propres ; producteur, fixtures et nouveaux helpers sous25. La simplification de cette orchestration reste sous ARCH-001/LINT-002, sans qualification cognitive globale.

La [revue du producteur Ground et de sa fixture](test/benchmarks/reports/ground-exact-anchors-20261029/README.md) passe le strict sur deux unités ; les fonctions changées et nouveaux helpers sont sous25. Cinq constats cognitifs hérités sont reproduits à l’identique sur base/candidat : appendPortals28, findStraightPath95, guardedContracts142, publicContracts36, retainsCollinearLinkInStraightPath40. Ils restent ouverts avec STREAM-001, sans suppression ni hausse du seuil. Le propriétaire Candidate garde les ancres exactes ; aucune nouvelle autorité, stratégie ou duplication aval. Cette qualification locale ne vaut pas propreté cognitive globale.

Le [correctif de courbure/capture](test/benchmarks/reports/tracking-curvature-capture-20261028/README.md)
conserve les nouveaux helpers sous 25 ; quatre unités passent le strict. Les
imports directs manquants de la nouvelle fixture sont corrigés, sans suppression.
Deux dettes héritées restent : `certifyRoundedStep` 26 (corps identique à la base)
et `corpusContracts` 71 inchangé après collecte complète de la matrice. La
[qualification précédente](test/benchmarks/reports/tracking-preference-20261028/README.md)
a conservé leurs sources de référence, dont le passage72→71. Aucun seuil relevé
ou suppression ajoutée. Un premier overlay
qui gardait les numéros de lignes courants est écarté ; les copies de sources
ont leurs entrées de compilation explicites pour la comparaison retenue.

La [conversion corporelle et sa nouvelle fixture](test/benchmarks/reports/studio-body-contact-20261028/README.md)
passent leurs revues strictes/cognitives ciblées. Deux imports explicites sont
ajoutés ; le cast d'identité volontairement inconnue conserve une annotation
locale du checker EnumCastOutOfRange, justifiée par la représentation int fixe
de l'enum scoped et la régression de refus. Politique globale inchangée ; aucune
propreté transversale ou mémoire Jolt déduite.

La [revue de provenance Studio](test/benchmarks/reports/studio-document-source-20261028/README.md)
passe sur douze unités en strict/cognitif avec filtre standard. Le contrôle élargi
des headers reproduit exactement sur la base et le candidat deux constats :
43 octets de padding Runner et initialiseur redondant ActorObservation::dynamics.
Ils restent ouverts avec ARCH-001 ; aucun réordonnancement des durées de vie pour
masquer un diagnostic, aucune propreté globale des headers annoncée.

Les deux [fixtures de producteurs Runner](test/benchmarks/reports/studio-publication-producers-20261028/README.md)
passent la revue stricte ; leur `main` reste à complexité 204 dans
`action_reservation_tests.cpp` et 129 dans `composed_dynamics_tests.cpp`.
Le nouveau helper de contrôle est sous 25. Ces deux fonctions de campagne
restent à décomposer ; ni suppression ni hausse du seuil, aucune revue globale
cognitive propre annoncée. KIN-001/ARCH-001 conservent cette limite.

La [nouvelle fixture de composition d'actions](test/benchmarks/reports/action-composition-20261028/README.md)
passe la revue stricte et cognitive à 25. Le contrôle cognitif de son consommateur
retrouve `exercise` à 53 dans `engine_action_execution_tests.cpp`, préexistant et
inchangé ; cette dette de test reste ouverte, sans nouvelle suppression ou hausse
du seuil. Le diagnostic conservé ne constitue pas un échec de la nouvelle fixture.

Le domaine d’identités des trois partitions est [qualifié localement](test/benchmarks/reports/ground-region-identity-20261025/README.md),
avec le rouge conservé et la dépendance directe du header réparée. Le relevé
courant ci-dessous fixe les prochains constats ; dépendances de production
et 39 fixtures de la base sont couvertes par leurs lots ciblés. Le nouveau
relevé configuré passe sans diagnostic ; qualifier ses autres portées, LINT-002 reste ouvert.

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
Reprendre la non-régression streaming historique sans nouvelle optimisation CBS.
**Aucun nouveau scan global ni passage complet du Lab déduit** ; headers système
et portées statiques Windows/Studio/Java/Vulkan complet restent ouverts. [Inventaire complet et limites](test/benchmarks/reports/native-static-inventory-20261025/README.md).

Qualifications locales conservées, dans leurs périmètres :

- Ground :contour original initialisé lorsque les échantillons de détail sont désactivés ;720 constructions/1440 routes/144 refus par OS,ports,ASan/UBSan,Memcheck,corpus historiques et21 benchmarks. [Preuves et limites](test/benchmarks/reports/ground-zero-sampling-20261024/README.md). Le garde de configuration fraîche est restauré :calculs d’échantillonnage déplacés au propriétaire géométrique existant,plafond de source resserré1321→1319 ;131094 comparaisons par OS et contrats Ground passent. L’archive entière se reconstruit hors trois arguments de ligne d’assertion explicitement bornés. [Cinq catégories et limites](test/benchmarks/reports/ground-sampling-owner-20261024/README.md).
- Hooks Ground adaptés :contrats typés d’allocation/assertion conservés,états locaux et imports corrigés ;21 constats traités dont quatre avis C malloc/free qualifiés. Huit objets gardent code/données/relocations et dix signatures,16 sondes/696 vérifications et20 consommateurs passent ;16 processus mémoire propres. Registres privés toujours empruntés/globaux à l’instance liée,à synchroniser par l’appelant ;aucun service par monde ni nouvelle autorité. [Contrats et limites](test/benchmarks/reports/ground-hook-contracts-20261024/README.md).
- Érosion Ground :débordement du seuil à128 voxels corrigé par un kernel partagé sous contrat statique et stockage1/2/4 octets selon le rayon ;aucun défaut/plafond relevé. Masques,refus d’allocation et admission atomique vérifiés ;grands rayons réalisables conservés. La préparation scalaire et le retrait des helpers sans consommateur sont qualifiés ci-dessous ; autres capacités compactes à auditer. [Régression et limites](test/benchmarks/reports/ground-erosion-width-20261024/README.md).
- Préparation Ground : propriétaire scalaire/grille partagé, intention figée avant callbacks et aires exactes64 bits sur tout le domaine int32 public. Quinze contrats natifs et cinq de ports par OS, FFM/publication, dix unités Clang, mémoire et208 paires Recast passent ;21 benchmarks Linux restent dans leurs seuils. Autres capacités compactes et dettes globales ouvertes. [Contrat et limites](test/benchmarks/reports/ground-build-configuration-20261024/README.md). Java et catalogue acceptent maintenant les bornes nulles de longueur/erreur de polygonisation déjà natives :58 cas,48 constructions/48 publications Engine/96 directions par OS,14 contrats et FFM/publication passent. Deux minima seuls changent ;défauts,ABI et binaires natifs conservés. [Bornes et limites](test/benchmarks/reports/java-ground-zero-bounds-20261024/README.md).
- Code Ground inutilisé : marquage/offset, filtre médian et ancien pipeline de couches privés retirés après découverte des consommateurs ; partition publique `layers` et érosion conservées. 1 285 lignes nettes en moins, 24 identifiants de timers et dix layouts privés préservés par OS ; contrats natifs/ports, FFM/publication et simulateur optionnel qualifiés. Sept candidats de duplication obsolètes retirés, sans nouveau scan global. [Périmètre et preuves](test/benchmarks/reports/ground-unused-kernels-20261024/README.md). Les trois anciennes entrées privées de fusion/copie de maillages sont également retirées après découverte :478 lignes nettes,deux unités et trois symboles privés ;426 objets SDK survivants par OS et21 exécutables de benchmark identiques,46 contrats/FFM/publication et mémoire qualifiés. [Retrait et limites](test/benchmarks/reports/ground-mesh-retirement-20261024/README.md).
- Capacités Ground : compteurs8 bits, index24 bits et connexions6 bits contrôlés sans cap global artificiel ; candidats incomplets refusés et ancien maillage conservé. Le workspace commun monotone/layers croît depuis les segments réellement rencontrés ; débordement mémoire de la référence reproduit puis corrigé. Contrats/FFM Windows/Linux, mémoire,208 paires Recast et21 benchmarks qualifiés dans leurs périmètres ; autres champs/algorithmes restent ouverts. [Contrats et limites](test/benchmarks/reports/ground-compact-capacity-20261024/README.md). Stockage commun qualifié :croissance/copie transactionnelles,échecs typés privés interceptés par les cinq frontières existantes,helper local retiré ;775 injections par OS,contrats/FFM,mémoire,208 paires Recast et21 benchmarks passent. [Preuves et limites](test/benchmarks/reports/ground-storage-contract-20261024/README.md). Coordonnées Ground :mesures exactes64 bits et préparation pure avant encodage16 bits ;boîtes BV non encodables orientées vers le visiteur flottant existant,bornes de détail partagées,sans agrandir la projection.46 contrats natifs/ports,FFM/publication,mémoire,208 paires Recast et21 benchmarks qualifiés dans leurs périmètres. [Cinq catégories et limites](test/benchmarks/reports/ground-mesh-coordinates-20261024/README.md).
- CBS/ownership :élargissements explicites,budgets à dépendances directes,contrat-test partagé et IndexedAdjacency qualifiés sans hausse de plafond. [Conversions](test/benchmarks/reports/cbs-explicit-widening-20261024/README.md), [Budgets](test/benchmarks/reports/cbs-budget-dependencies-20261024/README.md), [Déclarations](test/benchmarks/reports/cbs-contract-declarations-20261024/README.md), [Cycle de vie](test/benchmarks/reports/indexed-lifecycle-20261024/README.md).
- Propriétaires Engine :construction Navigator qualifiée ;instantané public et copie propriétaire du contrôleur conservés,deux étapes privées empruntées,stratégie partagée retenue/transférée/libérée. Trois sources agents et régression strictes propres,36 contrats et144 cas de réglages passent ;193 headers publics/symboles inchangés par OS,huit processus mémoire passent. Aucune identité binaire/gain CPU ni conformité Engine globale déduite. [Contrat et limites](test/benchmarks/reports/navigator-settings-borrow-20261024/README.md). Les trois dépendances Engine inutilisées sont retirées :84 sources C++ configurées passent la revue stricte Linux ;168 objets/deux archives natives identiques et24 contrats Windows/Linux conservés. [Dépendances et limites](test/benchmarks/reports/engine-include-dependencies-20261024/README.md).
- Transport C :dépendances directes et copies optionnelles qualifiées dans leurs périmètres ;82 unités C++ FFI et fixture d’action requalifiées par manifests,contrats historiques et FFM/publication par OS. [Dépendances](test/benchmarks/reports/ffi-include-dependencies-20261024/README.md), [Optionnels et limites](test/benchmarks/reports/optional-transport-contracts-20261024/README.md). Diagnostics CHECK et bornes des initialiseurs partagés,préfixes ABI réellement courts et assertions conservés. Les fixtures mémoire lèvent49 constats ciblés et une dépendance supplémentaire ;23 fichiers C/27 recettes qualifiés sous Linux/Clang après une réconciliation explicite,52 exécutions historiques,huit sondes négatives et22 passages mémoire. Bibliothèques de production identiques par OS pour ce lot ;aucune qualification globale C++/Java/Studio. [Contrats mémoire et limites](test/benchmarks/reports/c-fixture-memory-20261024/README.md), [Diagnostics](test/benchmarks/reports/c-check-diagnostics-20261024/README.md), [Initialiseurs](test/benchmarks/reports/c-cohort-initializers-20261024/README.md), [Préfixes](test/benchmarks/reports/c-segment-prefix-20261024/README.md). Le callback piloté passe maintenant le format du fichier entier et la revue stricte ;tokens/objet identiques et16 contrats conservés. [Preuve ciblée](test/benchmarks/reports/driven-callback-format-20261024/README.md).
- Fixture de capture :17 diagnostics levés,accès contrôlés,deux annotations locales motivées et cinq sondes négatives ;archives/ports C identiques,contrats par OS et Memcheck191 libérations. [Preuves et limites](test/benchmarks/reports/controller-capture-fixture-20261024/README.md).
- Studio :l’ancien constat cognitif31 du codec de formations est levé par les étapes propriétaires ;le catalogue de clés conserve ses corps. [Décomposition qualifiée](test/benchmarks/reports/formation-codec-stages-20261023/README.md), [Migration des clés](test/benchmarks/reports/string-contract-audit-20261023/README.md). Aucun scan global Studio déduit. Aucun ticket ni case supplémentaire clos.

Revue de cohorte du 22 octobre, périmètre PLAN-001/ARCH-001 : les six unités
C++ examinées et le contrat C11 passent leur revue stricte ciblée. Le macro
de diagnostic C utilise une chaîne statique avec `fputs`, les variables sont
initialisées et les imports directs sont déclarés ; initialisation C11 de la
fixture et canari par octets à bornes explicites. Les 52 diagnostics locaux
antérieurs et les essais intermédiaires restent dans leurs preuves ; aucune
règle supprimée, aucun seuil relevé ni scan statique global annoncé.
[Sources, revue et limites](test/benchmarks/reports/cohort-spatial-dependencies-20261022/README.md).

Le contrat CBS strict est maintenant requalifié sur83d3d4bc :14diagnostics,
huit sites d'élargissement float→double, puis zéro avec les mêmes flags Clang.
Les sommes rayon+marge restent calculées en float avant conversion ; huit objets
GCC et deux archives natives sont identiques avant/après sous Windows/Linux,
quatre exécutions avant et quatre après passantes. Revue ciblée des propriétaires
propre, aucun ABI/défaut ou suppression ajouté. [Cinq catégories et limites](test/benchmarks/reports/cbs-explicit-widening-20261024/README.md).
IndexedAdjacency :11diagnostics ciblés désormais levés. Destructeur explicitement
par défaut, affectation noexcept(false) conservant les refus d’allocation,
imports directs ; quatre annotations test-only motivent six faux positifs de
lecture d’états déplacés sous le contrat explicite du propriétaire. Assertions
inchangées : quatre mutants échouent sur les postconditions, le refus atomique
ou l’exception qui ne doit pas terminer le processus. Seize objets et deux archives
natives identiques, quatre contrats par OS avant/après et Memcheck passent.
[Sources, documentation Clang, cinq catégories et limites](test/benchmarks/reports/indexed-lifecycle-20261024/README.md).
Les qualifications ciblées ci-dessus restent acquises ; leurs résultats ne remplacent pas les constats du relevé courant.

Revue ciblée du19octobre : padding Runner36octets signalé identiquement sur la référence et le candidat, sans changement de champs. Trois checks stricts passent ; le quatrième conserve ce diagnostic hérité, sans suppression ni propreté globale. Réexaminer le layout avec ses contraintes de durée de vie sous ARCH-001/LINT-002 ; [preuve de référence](test/benchmarks/reports/studio-intent-completion-20261019/README.md).

Prévision terminale : quatre diagnostics GCC13 missing-field-initializers
reproduits sur le propriétaire original, puis corrigés par un initialiseur
explicite sans désactiver de warning. Objet optimisé original identique avant/après ;
aucun défaut métier ou ABI modifié et aucun scan global. [Preuve](test/benchmarks/reports/terminal-preview-defaults-20261018/README.md).

Revue ciblée ORCA :six unités modifiées passent la règle stricte ;huit diagnostics
de déclarations supprimées privées dans Agent/KdTree sont reproduits identiquement
sur la référence. Aucun nouveau diagnostic restant dans le getter ; ces déclarations
restent à traiter, sans nouveau scan global. [Preuve ciblée](test/benchmarks/reports/ground-intent-projection-20261016/README.md).

Transport C et playback du **9 octobre 2026** : quatre masquages de callbacks
et conversions enum/uint32 des flags compute réparés sans changer les valeurs
ou le comportement. GCC13 Release, flags CMake stricts : cinq unités refusées
avant, acceptées après.
Qualification des consommateurs en reprise, pas de scan global ni de GPU matériel.
[CBS](test/benchmarks/reports/ffi-gcc-portability-20261009/native_api_cbs.md),
[Flags compute](test/benchmarks/reports/ffi-gcc-portability-20261009/native_api_compute.md),
[Callbacks empruntés](test/benchmarks/reports/ffi-gcc-portability-20261009/borrowed_callbacks.md).
Quatre fixtures supplémentaires vérifient maintenant leur observer de plan
via un accès commun : GCC13 Release objet optimisé refuse avant, accepte après ;
36 contrats natifs coordination passent avec les mêmes assertions.
[Plans empruntés](test/benchmarks/reports/ffi-gcc-portability-20261009/fixture_plans.md).
Le test API C piloté distingue aussi son état initial des paramètres des
callbacks : GCC13 strict refuse avant et accepte après, consommateur natif
rejoué sans changement d'assertion. [Preuve](test/benchmarks/reports/ffi-gcc-portability-20261009/driven_initial.md).

Garde documentaire du **7 octobre 2026** : les douze contrats publics manquants
sont documentés ;182 en-têtes et15 contrats de stratégie passent le garde existant
Windows/Linux. Propriétaires de compatibilité, configuration/validation différées,
ownership/callbacks, unités/refus et identités persistées décrits ;36 paires de
prétraitement C++20/macros identiques sous Clang22/GCC Linux/GCC13 Windows, scope
docs du feedback passant. Commentaires uniquement, aucun mode/ABI/default changé.
Le rouge initial reste dans le lot CBS public ;pas de qualification globale
Clang-tidy ou d'architecture. [Trois catégories et preuves](test/benchmarks/reports/public-header-contracts-20261007/README.md).
Le relevé ancien21/16 est désormais réconcilié dans l’inventaire courant :10 occurrences fichier/règle retrouvées, sept non émises ici, quatre hors couverture de plateforme/header. Une absence de diagnostic ne prouve pas à elle seule une correction.

Le build desktop GCC13 du launcher est restauré sans désactiver les warnings ;
neuf unités natives passent Clang-tidy strict. Les méthodes héritées complexes
restent sous ARCH-001/PLAN-001, sans nouveau scan global certifié.
[Preuves](test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

Les qualifications de types Java sont déplacées dans les imports (33 usages
dans quatre fichiers, dont un corps de méthode). Règle obligatoire et garde
CTest/scopes Java ; sept contrats de frontière, Java FFM/publication locale
et 142 tests d'outillage Linux passent (trois ignorés).
[Périmètre et preuve](test/benchmarks/reports/java-import-style-20261002/README.md).

La table déclarative Vulkan garde ses 55 entrées ordonnées ; la convention
de statement X rend clang-format 22 idempotent sur cette table.
[Preuve](test/benchmarks/reports/format-macro-stability-20261002/README.md).

Deux masquages de paramètres de trafic réservé sont corrigés : compilation
C++20 GCC 13 avec `-Wshadow -Werror` refusée avant, acceptée après. Le refus
Release dans `addBoundaryRuns`/`vector::insert` est corrigé en ajoutant puis
permutant les mêmes points. GCC 13 strict compile le module mouvement ; sept
contrats Clang et toute la suite Java FFM passent, sorties identiques au relevé
antérieur. Pas de qualification globale GCC ni de gain temporel annoncé.
[Preuve](test/benchmarks/reports/trajectory-gcc-portability-20261002/README.md).
[Preuves ciblées](test/benchmarks/reports/reserved-traffic-shadow-20261002/README.md).

Le retour de `invalidPreparedReservations` conserve directement son optional :
diagnostic `bugprone-optional-value-conversion` reproduit sur la référence, puis
lint strict propre sur deux unités. 10/35 contrats natifs, Java/publication,
quatre catalogues physiques et comparatif contrôlé rejoués. Les binaires
diffèrent ; leur identité n'est pas revendiquée. La référence restaurée retrouve
les deux empreintes qualifiées antérieures. Aucun scan global actuel certifié.
[Retour, diagnostic et preuves](test/benchmarks/reports/prepared-optional-return-20261003/README.md).

Scan du **11 septembre**, pas état mesuré du code actuel : 254/270 unités passent,
21 diagnostics sur 16 unités (bitwise et mémoire de fixtures, autres diagnostics).
Les scans propres des fichiers modifiés ne le remplacent pas. Refaire le scan
first-party, traiter les constats en préservant assertions C, injections de panne,
prototypes stricts, exports et portabilité ; pas de suppressions générales.
[Inventaire initial](test/benchmarks/reports/clang-tidy-23/lint-inventory.json),
[dernière référence globale citée](test/benchmarks/reports/morton-lut/README.md).

<a id="reg-002"></a>
## REG-002 — Mesures et qualification multiplateforme

Le [garde de parité des rapports Studio](test/benchmarks/reports/gui-parity-module-owner-20261103/README.md)
importe son propriétaire déplacé dans `modules/rgn-studio` : ancien chemin
reproduit en échec, deux tests exacts passants Windows/WSL. Assertions conservées,
aucune qualification globale ou clôture d'ARCH-001/REG-002.

La [restauration des sources de validation](test/benchmarks/reports/support-refusal-20261031/README.md#restauration--un-binaire-périmé-détecté)
a laissé une image Windows instrumentée avec un CTest vert : timestamp ancien
conservé, aucune recompilation Ninja. La compilation Lab ciblée et les quatre
sorties originales sont ensuite vérifiées ; Linux avait effectivement compilé.
La règle permanente impose la provenance source/image et l'invalidation des
seules entrées affectées. Ce cas ne qualifie pas globalement les caches ou
restaurations des autres outils ; REG-002/ARCH-001 restent ouverts.

Le [consommateur natif piloté](test/benchmarks/reports/driven-support-selection-20261031/README.md)
dispose de trois profils Callgrind complets sur les mêmes contrats historiques :
4,925/5,431/5,299 milliards d’instructions Ir. La porte native partagée retire le
double calcul dynamique sans changer les48 trajectoires/travail du filtre ;
−2,44 % face au prototype, mais+7,58 % face au parent. Aucun gain CPU/RSS déduit.
Le profil du backend physique Jolt précédent reste inconclusif (SIGILL SIMD),
et perf manque de l’outil correspondant au noyau WSL. Conserver les dumps et
leur scope ; un profileur compatible reste nécessaire avant toute annonce de
performance physique globale (ARCH-001/KIN-001).

Le [consommateur de rapports corporels Studio](test/benchmarks/reports/studio-body-contact-20261028/README.md)
échoue sur `recast-1-0-0` : navigation incomplete avant l'assertion d'arrivée,
plafond original 1 800 pas conservé. L'ancienne source BodyAudit reconstruite
reproduit le même refus ; trente sorties précédentes sont identiques hors
champs de durées. À la coupure le corps avance encore à 2,072 m/s, à 3,562 m
du but, sans première erreur physique ; ne pas conclure à une stagnation ou
à un plafond impossible sur ce seul constat. La première tentative de référence, qui conservait un timestamp
ancien et ne reconstruisait rien, est explicitement exclue. Ce constat ne
qualifie pas le corpus ; isoler l'arrivée dans le propriétaire de suivi sous
KIN-001 avant un nouveau rejeu ciblé. Les 57 fichiers Windows préexistants sont
restaurés après comparaison, les deux sorties d'échec restent archivées.

Le [retour Python ciblé](test/benchmarks/reports/scoped-python-tests-20261029/README.md) complète l’inventaire Git `--path` : `--python-test` répété admet des fichiers exacts sous scopes explicites avant toute lecture Git, puis charge leurs modules sans découverte récursive étrangère.À la qualification du29octobre,37 cas par OS dans les trois seuls fichiers runner/scopes/inventaire ; refus de suite vide, arrêt sans retry et découverte globale existante conservés. Rouges, diagnostic temporaire et essai Linux interrompu conservés ; aucun build ni campagne Native/Java/Studio/benchmark.112 320 octets Windows clos retirés après archivage vérifié ; scratch Linux retiré par son propriétaire. Les [contrats Git ciblés](test/benchmarks/reports/scoped-inventory-20261027/README.md) restent exercés. Le [Git de lecture sans refresh](test/benchmarks/reports/scoped-git-readonly-20261101/README.md) corrige le rafraîchissement implicite de l’index hors des chemins déclarés : `numstat` compare le contenu sans confondre écarts de stat et modifications ; huit tests d’inventaire et22 du runner par OS, deux seuls fichiers Python sélectionnés. Les sondes réelles conservent l’index, aucune configuration Git persistante modifiée ;239,1s de préparation initiale observées, sans gain CPU contrôlé déduit. Le garde CMake possède sa [qualification distincte du29octobre](test/benchmarks/reports/cmake-include-directories-20261029/README.md) ; aucune qualification globale déduite.

Rejeu Recast ciblé courant : [8/8 arrivées par OS](test/benchmarks/reports/braking-response-lattice-20261027/README.md),
même paire dans les deux sens/mondes et politiques. Avant : 6/8, deux maintiens
après acquittement de `brakingPrefix` à 18,4449329 m. Après : 832/5 082 pas en
suivi, 838/5 082 en préfixe de freinage ; le trajet sans action demande quatre
pas de plus qu'avant (834), réponse d'arrêt réparée et arrivée au repos plus
proche, configuration de route et seuils inchangés. 24/24 variantes Ground et 216 arrêts
sur demi-espaces par OS ; sept contrats directs et trois revues strictes passent.
Les anciens 2/4, 18/24 et 4 641 pas restent datés. Pas de corpus global,
Studio/Java supplémentaire ou qualification générale de physique hôte.
Deux consommateurs modifiés comparés, troisième ELF identique ; mémoire et
profil ciblés conservés. La [réponse terminale à état complet](test/benchmarks/reports/terminal-response-20261027/README.md) qualifie les enveloppes natives : 18/18 arrivées rapides au repos au plafond original, 216 variantes permanentes et dix contrats directs par OS. Les 64 parcours historiques et huit Recast par OS terminent ; extractions sans changement du flux, limites/budgets/ABI conservés. Actions/mutations, contacts, jonctions et jerk continu restent ouverts. Prochaine action : corpus réservé historique et actions/mutations, sans campagne globale.

Lab optionnel :le correctif natif conserve but et jonction validée.
[Rafraîchissement qualifié](test/benchmarks/reports/route-refresh-goal-20261025/README.md) : but/jonction conservés,168 variantes et ports C/Java par OS, Recast édité aller/retour, mémoire et21 benchmarks.
La [continuation du plan admis](test/benchmarks/reports/accepted-route-continuation-20261025/README.md)
conserve la géométrie acceptée, le contrôleur et les observations physiques :
312 variantes natives, huit contrats/FFM/publication par OS, Recast, mémoire
et13/13 contrats nominaux Lab par OS passent.15/16 perturbations :interception
à vitesse×1,1 refuse au pas212 ; l'état tardif ne prouve pas la scène impossible.
21 gardes absolus passent, six comparatifs modifiés passent ; world-state est
inconclusif à cause du contrôle de référence, rapport global non passant conservé.
Les sorties initiales et essais intermédiaires restent dans les preuves.
Le [rejeu Windows au même dossier](test/benchmarks/reports/lab-scenario-file-20261025/README.md)
est corrigé dans son propriétaire I/O :régression rouge/verte, contrat Windows/Linux,
huit replays physiques, trois unités strictes et neuf tests de scopes passent.
Les 89 autres scopes et l'archive native restent identiques ; aucun nouveau SDK.
Ce défaut est distinct de permission-roundtrip.json Studio, toujours ouvert.
Prochaine action : la case de non-régression historique streaming/monolithique ;
pas de nouvelle recherche de gain CPU sans critère produit mesuré. Les quotas cumulés,
curseurs auto-croisés et qualifications physiques globales restent ouverts.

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

Garde Java : les deux timeouts Windows à 60 s sont conservés. Les overlays de
mutation utilisent le snapshot immuable de la fixture, sans modifier l'auditeur
de production ; les tests de modification/découverte utilisent son lecteur disque.
14 tests et 67 audits conservés, lectures de source 47 236→4 231 sous profil ;
CTest Windows 28,32 s et FFM/publication passent, ainsi que les parcours Linux
décrits dans la [qualification ciblée](test/benchmarks/reports/java-parity-mutation-inputs-20261025/README.md).
Aucune limite augmentée ni qualification globale déduite. Le raccordement Ground
sauvegardé reste à qualifier séparément du noyau de recherche maintenant validé.

Qualification catalogue du23octobre :21clients protégés reconstruits contre les
SDK complets,19binaires identiques et deux comparatifs modifiés passants avec
contrôles stables. Le premier garde absolu ground-streaming refuse434,570/463,636ms
sur les deux binaires identiques au seuil320ms ; le protocole isolé conserve huit
triplets et leurs contrôles passants, puis les gardes d'origine299,134/304,924ms.
L'échec initial et la variabilité restent conservés, aucun seuil/baseline relevé.
Le profil final703échantillons n'a aucune perte et garde trois piles non résolues ;
diagnostic uniquement, aucun gain CPU global ni qualification de tous les hôtes.
[Sources, mesures et limites](test/benchmarks/reports/catalog-base-cohort-20261023/README.md).

Contrat Recast Windows `ground-corpus.undulating-links` :600s dépassées en
campagne puis seul après extraction Ground ; le builder original vérifié contre
Git dépasse aussi600s avec la même archive restante. Limite conservée et contrôle
non passant ; Linux passe le contrat d’origine. Ce coût hérité n’est pas une
qualification temporelle de la migration. [Reproduction et preuves](test/benchmarks/reports/ground-partition-owner-20261022/README.md).

Contact temporel partagé corrigé depuis les primitives : 120 000 tangences sans perte ni désaccord de découpage, 10 787 cas rationnels sans écart ; rayons mixtes conservés, MAPF public rouge/vert. 105 contrats Windows et 105 Linux avec FFM/publication ; 27 faits natifs Ground identiques et huit catalogues bornés par plateforme, 21 benchmarks par identité/requalification, quatre comparatifs réels et quatre profils passants. Le coût de préparation augmente de 1,4 à 4,3 % sous les gardes conservés. Représentation : suppression affine avant décalage refusée après contact perdu à0,15s ; plat20octets bit-exact candidat, séries refusées pour lecture trop lente. Régression de frontière24variantes Windows/Linux conservée. Vue logique brute intégrée depuis : 105contrats et Java/publication par plateforme ; replays Ground/CBS identiques, audits natifs conservés, 20entrées de benchmarks identiques/une requalifiée, quatre préparations contrôlées et quatre profils passent. Hausse observée +6,1% sur la grille à seize sous le garde inchangé, aucun gain CPU ou mémoire revendiqué. [Qualification actuelle de la vue et limites](test/benchmarks/reports/logical-point-read-20261018/README.md). Aucun stockage nouveau intégré. [Cinq catégories et limites](test/benchmarks/reports/forecast-representation-20261018/README.md). [Cinq catégories et limites](test/benchmarks/reports/continuous-contacts-20261018/README.md).

La boucle de développement isole désormais par défaut les sorties/cache de
projet Gradle sous le build natif ; l’override et le cache de dépendances restent
conservés. Refus Spotless Windows sur un chemin Linux repris, régression rouge/verte,
huit unitaires Windows/Linux et FFM/publication Windows passent ; 166 tests
élargis exécutés, deux ignorés. [Preuve et limites](test/benchmarks/reports/gradle-default-isolation-20261018/README.md).
Le lot de guidance antérieur utilise des racines Linux explicites. 3 751 chemins Windows,
tailles et dates restent identiques. Le garde de parité expire à 60,03/60,07 s
sur le checkout partagé, même isolé ; les mutations travaillent désormais sur
une copie temporaire après audit réel obligatoire, sans cache de production
persistant. Sept anciens tests conservés, deux gardes de fraîcheur ajoutés ;
neuf tests passent, CTest Linux 15,04 s sous délai inchangé et Windows 16,53 s.
La suite d’outillage Windows passe 160 tests après correction du PATH Ninja local ;
les onze échecs initiaux d’amorçage CMake sont conservés.
Le coût total d’analyse reste du même ordre ; aucun gain CPU du solveur déduit.
[Preuves et limites](test/benchmarks/reports/stationary-guidance-linux-20261018/README.md).

Métrique Ground à requalifier : `Path::expandedNodes` compte actuellement les
polygones du corridor, pas les expansions réelles de recherche. Conserver
les anciens rapports ; corriger/contractualiser ce sens avant attribution CPU.
[Accès spatiaux et limites](test/benchmarks/reports/ground-route-access-20261017/README.md).

Progression : événements et états terminaux restent distincts, alertes et verdicts conservés. Le garde complet préserve désormais chaque indice configuré : un gain d’un participant ne compense pas la perte d’un autre. Deux contrôles rouges/verts, 25 contrats Python Windows/Linux, quatre CTests Windows ; deux replays de reprise native rejetés. Aucun changement du solveur. [Contrat et limites](test/benchmarks/reports/ground-stopping-choice-20261017/README.md).

Studio : premier scope23/24, timeout180,03s de la famille de lissage3 après
35/36 scènes conservé ; dernier scope6/6, même famille isolée36/36 en105,90s
sous le délai180s inchangé. Pas de campagne unique24/24 ni de gain CPU
attribué à cet écart. Linux19/19 ciblés puis5/5 après includes directs, code
machine du rapporteur identique avant/après leur réparation. Huit paires de
démarrage avec contrôle :112,75→114,32ms, contrôle113,69ms ; non-régression
qualifiée, pas accélération. SDK natif et DLL C byte-identiques au lot
précédent : ses21 anciens contrats/comparatifs et FFM sont conservés par
identité, sans nouvelle campagne globale. [Preuves](test/benchmarks/reports/ground-arrival-staging-20261017/README.md).

Comparaison d’archives du 10 octobre : vingt entrées historiques passent, streaming Ground refuse les plafonds absolus et relatifs ; ses deux sections de code exécutable sont identiques et ne contiennent pas le noyau Volume modifié. Aucun seuil changé ni refus requalifié ; la campagne complète reste refusée. [Mesures et identité](test/benchmarks/reports/cbs-volume-support-20261010/README.md).

CBS historique Volume corrigé dans les recherches de routes :149,45s sous240, ancien refus240 conservé ;36 rapports identiques hors durées. Comparaison contrôlée des quatre requêtes de deux terrains/deux sens, allocations exactes. [Preuves et limites](test/benchmarks/reports/cbs-volume-support-20261010/README.md). Les six contre-exemples du matching canonique sont corrigés dans le lot certifié : preuve dyadique du domaine, encadrement générique et certificat entier à deux termes. CBS11/Recast18/coordination35/Java, dix Studio exacts et comparatifs contrôlés passent. Les anciens essais refusés sur ressources12 restent dans leur rapport daté ; ce correctif ne qualifie pas streaming, ARM64 ou l’architecture globale.
[Correction actuelle et limites](test/benchmarks/reports/cbs-certified-objective-20261005/README.md).

Qualification datée du lot diagonal CBS (4 octobre) : **20/21** gardes absolus,
streaming `query_total_ms=389.519` > 320 ms. Référence/candidat streaming
bit-identiques ; huit rondes avec contrôles de référence donnent un verdict
**inconclusif**, jamais un pass. Le seul benchmark dont le binaire change
(`navigation-engine`) et les huit catalogues CBS passent leurs comparatifs
contrôlés, sans gain CPU revendiqué. Refus initial, logs, hash et seuils
conservés ; aucune qualification globale.
La largeur certifiée conserve ces résultats par identité des19 binaires
inchangés ; le seul navigation-engine modifié repasse son contrat et ses
huit rondes contrôlées, aucune mesure streaming répétée.
[Comparatif courant et preuves héritées](test/benchmarks/reports/cbs-bounded-storage-20261004/README.md).
[Preuves du lot diagonal](test/benchmarks/reports/cbs-zero-diagonal-20261004/README.md).

Le contrôle numérique compare les déclarations complètes plutôt que leur
formatage : 181 en-têtes aux tokens identiques, baseline de 168 déclarations
extraite de la copie non formatée, 16 régressions et deux contrats intégrés
conformes. Outillage Linux : 135 exécutés, trois ignorés ; Windows refusé
sur 11 tests d'infrastructure faute de Ninja local.
Le lot projection passe 375/375 contrats fonctionnels Linux et, dans une campagne
distincte, 21/21 contrats de benchmark ; Java FFM/publication passent également.
[Campagnes et périmètre](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
Le lot de contrats CBS compare huit catalogues physiques : 41 métriques exactes
conservées, huit rondes et contrôles de référence conformes au garde 10 % / 5 ms
(médiane native +4,27 %, dispersion visible). Studio final passe 6/6 isolé ; le
rejeu à deux workers conserve 5/6 et le timeout Volume à 240,02 s.
[Mesures, sorties et refus](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
Depuis, le scope à deux workers passe 6/6 avec le seul rejeu Volume `RUN_SERIAL`
(176 s) ; commandes, quotas et délai 240 s identiques. Les autres tests gardent
leurs workers parallèles. Cela qualifie cet ordonnancement, sans prouver un
temps universel ni corriger les anomalies d'horloge historiques.
[Isolation et métadonnées comparées](test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
La phase temporelle CBS conserve ensuite 41 métriques exactes, avec médiane
native +2,09 % et contrôles conformes au même garde. Les 26 logs bruts de chacun
des deux comparatifs sont comparés en pleine largeur indépendamment du parseur
générique. Celui-ci conserve déjà le texte des métriques fonctionnelles : leur
égalité, dont le digest numérique, est exacte. Seul le garde numérique de
ressources les convertissait en flottants et perdait les hausses au-delà de 2^53.
[Vérification exacte et phase actuelle](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
Le garde de ressources est désormais décimal exact : 18 refus manquants
reproduits avant, puis 145 tests recensés / 142 exécutés / trois ignorés
conformes et 52 logs CBS rejoués. Seul ce défaut est corrigé ; validation des
timings et limites historiques restent identiques.
[Correction, source et rejeu](test/benchmarks/reports/resource-integer-guard-20261003/README.md).
Le comparatif antérieur s'arrête sur sa référence à 369/373 (ancien contrôle
numérique, deux replays Recast, escalier retour) ; aucune mesure comparée
du candidat n'est qualifiée. Son résultat 20/21, streaming
`query_total_ms=363.485` au-dessus du plafond inchangé de 320 ms, reste conservé.
[Entrées et refus historiques](test/benchmarks/reports/numeric-default-format-20261002/README.md).

La [conservation des ancres Ground](test/benchmarks/reports/ground-funnel-anchors-20261025/README.md)
qualifie le correctif fonctionnel ;21 gardes absolus passent et17ELF restent
identiques à f13. Navigation/scenarios passent leurs comparatifs originaux.
Streaming garde son refus strict1140→1142points, checksum38496→38560 ; le contrôle
supplémentaire exige ces valeurs exactes depuis les captures natives et conserve
toutes les autres métriques. Temps relatif conforme, candidat≤257,817ms ;
ancien contrôle de référence424,121ms>320, donc garde interne non passant.
Ni baseline ni workload modifié, aucun gain CPU/qualificatif global déduit.
L'[assemblage des portails](test/benchmarks/reports/continuous-portal-endpoints-20261025/README.md)
conserve aussi21gardes absolus et les trois comparatifs fonctionnels stricts/temps
relatif. Le garde interne refuse cette fois les pics candidat382,254ms et contrôle
564,932ms sous le même plafond320ms ; aucun gain CPU revendiqué. La réparation
[des endpoints d'action](test/benchmarks/reports/ground-action-endpoints-20261025/README.md)
qualifie ensuite une série unique :21gardes absolus et trois comparatifs stricts/temps
contrôlé passent, objets des20workloads identiques et17ELF conservés. Streaming
atteint184,053ms au maximum candidat et194,603ms au contrôle, sous320ms inchangées.
Ces passages ne requalifient pas les pics historiques. La suite fonctionnelle porte
sur les différences de composant/projection maintenant caractérisées ; l'horloge
reste distincte, sans relance jusqu'au vert.

Les lanceurs de formatage excluent les sources archivées dans les rapports :
découverte Linux/Windows identique, seules six preuves retirées de la sélection.
[Contrôle](test/benchmarks/reports/format-evidence-ownership-20261002/README.md).

Isolation des 21 benchmarks et remplacement atomique des rapports corrigés ;
la cause des variations historiques n'est pas établie. Des binaires identiques
ont dépassé les gardes (`world-state`, `bounded-wall-pressure-64`, streaming
320 ms). Les passages plus récents ne transforment pas ces refus en succès.
Une divergence d'environ 9 % des horloges Windows/WSL a été observée hors moteur :
ne pas soustraire CPU/écoulé pour attribuer une attente ni appliquer une correction empirique.

Linux ARM64 a conservé 137/140 dans le lot spatial : attente `clock_nanosleep`,
compteurs scheduler, timeout headless/Python. La reprise globale du 3 octobre
qualifie b89937cf sur Linux x86_64 Clang 22 Release : 379/379 fonctionnels,
21/21 benchmarks dans le même CTest, 142 tests d'outillage exécutés / trois
ignorés et Java/publication locale. Les 396 anciens tests sont conservés,
timeouts identiques ; scheduler, headless, post-traitement et saut Studio passent.
Cette configuration est qualifiée, sans établir la cause de l'ancien refus
ARM64 ni des variations d'horloge. Les quatre catalogues Studio archivés
conservent leurs statuts, sélections et coûts ; préparation +24 octets par route
et sept contrôles de moins sur l'aller à 12 face à Windows restent à expliquer.
Une substitution isolée de l'objet CBS 859b4569 reproduit exactement toutes les
métriques actuelles : écarts antérieurs aux deux dernières captures, pas une
régression de celles-ci ni une qualification complète interplateformes.
Qualifier environnement/horloge, conserver refus et contrôles ; pas de relances
jusqu'au vert. `inconclusive` reste bloquant.
[Rejeu complet, sources et contre-exemples](test/benchmarks/reports/historical-replay-20261003/README.md),
[Horloges](test/benchmarks/reports/stream-diagnostic-20260914/README.md),
[refus Linux](test/benchmarks/reports/spatial-api-20260921/README.md),
[protocole](tools/test/NATIVE_REGRESSION.md).

<a id="tool-001"></a>
## TOOL-001 — Index Codebase Memory heuristique

Le fork local v0.10.8 omet un appel `MovementController::maintainTrajectory` vers
le tracker et associe `std::min` à `RgnAabb::min`. Un essai annonce 53 230 nœuds /
233 213 arêtes puis zéro projet ; nouvelle indexation : `Pipeline failed`.
Reproduire disponibilité et résolution ; confirmer toute relation avec sources,
`rg` et outils compilateur. L'index annoncé ne certifie ni absence d'appel ni
absence de duplication. Cet outil optionnel ne bloque pas le build.
[Installation, reproduction et limites](tools/codebase-memory-mcp/README.md).
