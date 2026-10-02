# État des tickets

PLAN-001, 2 octobre : la fermeture des contraintes temporelles CBS devient
incrémentale après chaque ajout : 4 097 opérations à 64 participants, contre
262 144 triplets auparavant. Les 2 688 insertions comparées au recalcul complet
conservent matrices et refus. [Preuve](test/benchmarks/reports/cbs-closure-20261002/README.md).
Les catalogues physiques 12/24 restent ouverts ; aucun lot global clos.

PLAN-001, 2 octobre : partage de terrain et durée de vie des variantes corrigés ;
**76/76 arrivées** sur douze nouveaux replays Studio. Les bornes CBS éliminent les
estimations dominées et distinguent cache partiel/exact : croisement **50 162 →
28 593 expansions**, mêmes trajectoires. **21 benchmarks historiques, 14 contrats
CBS, 34 contrats coordination, Java et trois suites Studio passent** ; huit tests
CPU/GPU ont aussi validé le partage de topologie. Le profil court `cbs-bounds`
prend environ sept secondes ; les corpus étendus restent requis avant livraison.
Restent les catalogues Volume 12/24 : 26/4 admissions mais refus au plafond original
de 1 000 000 expansions, ainsi que les neuf blocages Ground et les limites des lots
ci-dessous. Prochaine action : poursuivre la coordination des grands catalogues.
Aucun des quatre lots clos. [Topologie](test/benchmarks/reports/routing-topology-20261002/README.md),
[captures CBS](test/benchmarks/reports/catalog-memory-20261002/README.md),
[bornes et contre-tests](test/benchmarks/reports/cbs-bounds-20261002/README.md).

PLAN-001, 2 octobre : les formations inédites 20/28 passent désormais **8/8**.
Le retour Volume 28 atteint sa destination sous le quota original : 980 494
contrôles / 1 000 000. La cinématique complète précède désormais les certificats
de terrain et de séparation ; les essais de timing rejetés ne les recalculent
plus inutilement. Les 24 anciennes traces réussies restent identiques.
34 contrats natifs + Java, six suites Studio (Volume isolé après timeout concurrent)
et le comparatif historique passent dans leurs périmètres ; microbenchmark +8 %,
dans sa tolérance de 10 %, aucun gain global revendiqué. Restent fluidité et capacités
mixtes ; les neuf blocages Ground demeurent, y compris après rotation/translation.
[Correctif, contre-test et preuves](test/benchmarks/reports/formation-budget-20261002/README.md).
Prochaine action : coordination persistante des foules Ground et réduction des
arrêts des formations. Aucun des quatre lots PLAN-001 n'est clos.

PLAN-001, 1er octobre : la certification des formations écarte les boîtes balayées
disjointes avant le contrôle continu exact. 630 oracles, 33 contrats natifs + Java
et cinq suites Studio passent ; les trajectoires Ground historiques sont inchangées.
À 128 agents, le microbenchmark de certification passe de 785 à 65 ms ; ce gain
ne mesure pas la navigation complète ; le bilan courant figure ci-dessous.
[Preuves et limites](test/benchmarks/reports/formation-certification-20261001/README.md).

État du 1er octobre — PLAN-001 reste partiel, sans nouvelle interface publique.

| Lot | Livré et validé sur Windows ARM64 | Limite restante |
| --- | --- | --- |
| Congestion / réservations | Réconciliations 64/128, 320 arrivées ; trafic 2/64, 132 arrivées ; cooldown et horaires périmés | Combinaisons physiques non couvertes, neuf cas locaux différés |
| LPA* / D* Lite / champs | C++/C/Java/Studio ; capture 96³ sous 512 Mio, filtres 6/18/26 et corpus Recast | Foules contraintes, coûts des prévisions froides et mémoire hors buffers |
| Formations / CBS | Ground/Volume 20/24/28/32 dans les deux sens ; historiques et tiers ; catalogues CBS 128 sous 4 Mio, corpus physiques jusqu'à 16 | Modèles mixtes, fluidité, neuf blocages collectifs Ground |
| GPU | Vulkan matériel, 8 tests CPU/GPU/Studio, 1 024 requêtes et 80 replays | Aucun gain global établi ; construction terrain et réparation CPU, autres plateformes non validées |

Preuves : [réservations](test/benchmarks/reports/reserved-load-20261001/README.md),
[capture](test/benchmarks/reports/fine-volume-storage-20261001/README.md),
[CBS](test/benchmarks/reports/cbs-shared-constraints-20261001/README.md),
[formations](test/benchmarks/reports/formation-scale-20261001/README.md),
[GPU](test/benchmarks/reports/gpu-replay-20261001/README.md).
La matrice aux extrémités dégagées passe désormais à **8/8**, contre 5/8 sous
c373cda7. La contraction repositionne ses cibles sur le support ; les
réorganisations en vol disposent de manœuvres par couches certifiées. Chaque
variante possède son unité, avec coloration et certification partagées.
L'ancienne capture grossière refusée est maintenant exécutée et auditée : elle
passe aussi. Les huit grandes scènes sont dans `formation-scale` ; aucun budget
ni limite physique augmenté. Les cinq anciennes traces restent identiques.
Prochaine action : reprendre les neuf refus de foule Ground, les capacités
mixtes et la fluidité ; les quatre lots ne sont pas clos.
[Preuves et images](test/benchmarks/reports/formation-support-20261001/README.md).

PLAN-001, 1er octobre : **18/27 foules** passent désormais (15/27 avant).
L’ellipse atteint 128/128 dans les trois ordres ; les cinq autres scènes déjà
réussies restent vertes. Les détours locaux sont bornés, soumis au freinage complet,
aux corps balayés et au terrain ; tous les agents proposent d’abord leur mouvement
normal avant les alternatives, pour éviter leur privation de budget. Aucun seuil
ni délai augmenté. Le catalogue Studio reste à **24/24** ; contrats natifs/Java,
replays synchrones/asynchrones et clang-tidy passent.
Restent **trois dispositions bloquées** dans les trois ordres : passage (23–25/64),
contournement du vide (0/64) et flux opposés (0/64). Cette campagne locale
reste différée ; conserver les 27 cas pour la reprise. Aucun lot clos.
[Preuves, contrôles négatifs et images](test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
[Comparaison aux publications](docs/crowd_navigation_research.md) : séparer sécurité
locale et progression collective ; conserver une manœuvre et une priorité, avec
positions de dégagement atteignables et réservations réellement exécutées.
Les cas 18/27 isolent l’évitement ; trafic et réservations y sont désactivés.

Le suivi conserve maintenant son état après une commande refusée et essaie un
freinage certifié sans déclarer d’arrivée. Les 18 variantes ciblées passent ; le
vide reste ensuite bloqué collectivement. Matrice toujours **18/27**, catalogue
**24/24**, deux ports et scène mixte réussis. Douze essais ORCA/trafic/réservations
prioritaires n’ont pas résolu les trois dispositions. Suite : dépendances prédites,
priorités et dégagements atteignables persistants, avec les mêmes certificats.
[Preuves de récupération et comparaison](test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md).
[Contre-test de commandes couplées](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md) :
la sélection gloutonne restreint 18/36 demandes pourtant certifiables ensemble.
L’essai d’admission simultanée est rejeté : passage 23 → 20 arrivées, aucun des
neuf échecs résolu. Sources livrées restaurées, catalogue 24/24 revérifié.


ARCH-001, 1er octobre : raccourcissement et Catmull–Rom uniforme Volume
séparés derrière un catalogue typé. Évaluation des segments, admission du coût,
validation finale et rollback restent partagés ; réglages C++/C/Java inchangés.
Huit contrats ciblés et Java FFM passent, ainsi que six unités clang-tidy.
[Preuves et portée](test/benchmarks/reports/post-processing-strategies-20261001/README.md).
Cette extraction architecturale ne corrige pas les blocages de foule PLAN-001.

**Priorité : PLAN-001, un lot à la fois, sur main et sans sous-agents.**

La référence diagnostique du 1er octobre conserve **15/27** et les quatre
échecs initiaux, dont l’ellipse désormais corrigée. Les relevés avant/après
restent consultables ; aucun échec de référence effacé.
[Référence](test/benchmarks/reports/crowd-matrix-20261001/README.md).

1er octobre : le blocage **118/128 est corrigé** en arrêt collectif. Les quatre
permutations conservées atteignent 128/128 en **4,45 à 4,62 s**, contre 15,07 s
pour l'ancien ordre initial. Les premiers arrivants encore mobiles proposent un
dégagement à l'intérieur de leur région commune, sans déplacer les corps déjà
immobiles, franchir un préfixe de boucle ni remplacer un freinage explicite.
Chaque pas reste certifié ; tous les balayages, vitesses, accélérations et jerks
sont vérifiés. Le délai de blocage et les budgets sont inchangés.
[Preuves et portée](test/benchmarks/reports/crowd-arrival-20261001/README.md).

**Les quatre lots restent ouverts.** Prochaine action du premier lot : étendre
les combinaisons actions/modèles et les observations récentes aux foules et
aux passages contraints. Les quatre permutations ne prouvent pas la résolution
de toute destination occupée. Puis :
1. Congestion/réservations : observations récentes, grandes foules et combinaisons
   actions/modèles non encore couvertes.
2. LPA*/D* Lite/flow fields : progression des foules, destinations occupées,
   grands volumes fins et mesures.
3. Formations/CBS : groupes plus grands, capacités mixtes et réorganisation.
4. GPU : Vulkan de champs en lots livré ; gain non démontré sur Adreno ARM64,
   autres plateformes/charges à valider. Build et réparation incrémentale restent CPU.
ARCH-001 reste ouvert ; les contrats et stratégies séparés s’appliquent à chaque lot.

ARCH-001, 1er octobre : politiques LPA* inverse, D* Lite et Bellman–Ford en
lots séparées derrière `SearchPolicy` et un catalogue typé ; réparation,
quotas et publication restent partagés. Règle permanente dans AGENTS/CODE_REVIEW.
21 contrats, corpus externes, Java et cinq unités clang-tidy passent.
[Preuves](test/benchmarks/reports/incremental-strategies-20261001/README.md).
L'audit transversal reste ouvert ; aucun lot PLAN-001 clos par cette extraction.

**ARCH-001 reste ouvert.** Jobs, construction, rendu et admission Studio ont des
frontières séparées et testées. Dernier contrôle : **21/21**, 144 rapports natifs
équivalents hors durées ; [preuves](test/benchmarks/reports/studio-reconstruction-20260930/README.md).
Commandes depuis découplées d’Application via `ISelectionHost` : sept contrôles
ciblés supplémentaires passent. Suite : responsabilités de session et audit transversal. [Carte et portée des tranches](docs/architecture_refactor.md).

Priorité du **30 septembre : ARCH-001 d'abord**, seul, avec le
[plan de refonte transversale](docs/architecture_refactor.md), puis les quatre
lots PLAN-001 successivement. Tranches validées et intégrées sur `main` :

- Java : codecs et packages propriétaires, bootstrap partagé et 46 familles
  d'appels FFM ; [preuves](test/benchmarks/reports/java-call-families-20260930/README.md).
- Kernel natif : mémoire, dispatch, concurrence, registres, identités et file
  prioritaire sans dépendance métier ; 28 contrats et Java complet/minimal.
  [Preuves](test/benchmarks/reports/kernel-scheduling-20260930/README.md).
- Studio : vues isolées, propriétés/états d'acteurs séparés du document/runner,
  timeline compilée sans orchestration ni Jolt ; 14 contrôles et huit unités tidy.
  [Preuves](test/benchmarks/reports/studio-actors-20260930/README.md).

Verdicts et transport de fichiers sont également isolés ;
[preuves](test/benchmarks/reports/studio-persistence-20260930/README.md).
Codec d’acteurs isolé et testé ; complexité du chargeur 127 → 70, ses étapes
acteurs plafonnent à 10. [Preuves](test/benchmarks/reports/studio-actor-codec-20260930/README.md).
Le chargement de scène est maintenant composé de huit étapes : complexité 9 pour
le chargeur, 20 maximum pour le décodage. Édition et persistance sont liées sans
Runner/Jolt ; [preuves](test/benchmarks/reports/studio-scene-codec-20260930/README.md).
La dépendance de lien cachée acteurs → scène est corrigée par une cible géométrie
partagée ; contrats autonomes et consommateurs passent.
[Preuves](test/benchmarks/reports/studio-geometry-20260930/README.md).
Les pinceaux ont leur contrat et leurs stratégies indépendantes ; 288 configurations
équivalentes et replays Studio validés. [Preuves](test/benchmarks/reports/studio-brush-strategies-20260930/README.md).
Document/édition/historique et programmes d’acteurs ont leurs souspackages ; tous
les consommateurs Studio compilent, 14 contrats passent en 103,88 s compilation
comprise. [Preuves](test/benchmarks/reports/studio-packages-20260930/README.md).
Le mécanisme générique d’annulation/échéance est extrait sans déplacer les
observateurs métier : 28 contrôles, Java, cinq consommateurs et kernel minimal
passent. [Preuves](test/benchmarks/reports/kernel-execution-20260930/README.md).
Les étapes d’action Engine sont séparées : 30 contrats et Java, puis sept
consommateurs passent ; complexité de `updateImpl` 113 → 57, étapes ≤ 20.
[Preuves](test/benchmarks/reports/session-action-phases-20260930/README.md).
Suivi et départs sont également séparés : `updateImpl` est maintenant à 13,
30 contrats/Java et sept consommateurs passent.
[Preuves](test/benchmarks/reports/session-movement-phases-20260930/README.md).
Prochaine tranche : autres responsabilités de session et Runner ;
GUI/rendu et revue globale restent ouverts. Le garde de parité du codec Studio
a également été réparé après découverte de son ancien chemin.
Le refus des 128 agents ci-dessous reste conservé, sans prendre la priorité.

30 septembre, PLAN-001 : domaine admissible étroit corrigé sans élargir le
certificat physique ni les budgets ; 14 contrats et Java, quatre unités tidy
et deux comparatifs passent. Prochaine action : continuation anticipée des
128 agents vers une destination occupée, refus encore présent à 2,5167 s.
[Preuves](test/benchmarks/reports/narrow-projection-20260930/README.md).

Studio : les prévisions froides en cours de simulation utilisent désormais le
pas différé ABI 1.120. Huit replays Ground/Volume, édités et inversés, sont
exactement équivalents au headless à chaque frame. Reset, péremption et fermeture
annulent/joinent le travail avant libération. Restent le coût de calcul et les
grandes foules ; [preuves](test/benchmarks/reports/studio-intent-step-20260929/README.md).

ABI **1.120** : pas d'avoidance suspendu C++/C/Java, même noyau et certificat que
le pas synchrone. Résultats périmés, doubles applications et mutations refusés ;
repli réactif original conservé après refus optionnel. 10 contrats/replays et Java,
7 contrôles minimal et Java, puis les exceptions finales passent ; 13 unités
clang-tidy, zéro clone détecté dans les sept unités d'intentions et deux comparatifs
`avoidance` conformes. La suspension/reprise de la frame Studio est livrée dans
le lot ci-dessus, avec horloge et événements publiés une seule fois.
[Preuves](test/benchmarks/reports/intent-step-20260929/README.md).

Admission physique : orchestration, caches, prévision et publication séparés,
complexité cognitive maximale 92 → 21 ; huit rapports de patrouille/vol
équivalents, contrats natifs et Java passent. [Preuves](test/benchmarks/reports/intent-phases-20260929/README.md).

Formations du 29 septembre : déformations à 8/16 membres dans un passage réel
de 1,60 m, Ground/Volume, aller/retour et restauration finale intégrées. Contrats
de stratégies et timing séparés, 32/32 natifs/Studio et Java, 10/10 minimal,
26 unités clang-tidy et quatre comparatifs voisins passent. Restent notamment
les grandes foules et les ralentissements de réorganisation.
[Preuves](test/benchmarks/reports/moving-deformation-20260929/README.md).

FFI du 29 septembre : souspackages par responsabilité, framework de transport
testé sans Engine, header central supprimé et 24 handles répartis par famille.
Version/dispatch, conversions, volumes et chemins ont leurs unités propres ;
gardes CMake contre les réintroductions et dépendances métier interdites.
25 contrats C/Java passent ; 143 contrôles clang-tidy passent après correction
des includes révélés par la compilation isolée. 136 comparaisons de tokens
confirment les corps conservés. ARCH-001 reste ouvert pour Java `internal`,
Studio, le kernel technique et la revue globale des contrats.
[Carte](docs/frameworks.md), [preuves](test/benchmarks/reports/ffi-handles-20260929/README.md).

ABI **1.119** : capture/calcul/admission différés de l'avoidance C++/C/Java,
préparation initiale Studio et affinité de destruction. 27 tests fonctionnels,
checkpoint 12/12 avec Java, minimal 7/7 et 18 unités clang-tidy validés.
Deux comparatifs passent ; la boucle quadratique inutile d'`avoidance` est corrigée
(77,996 → 71,104 ms, −8,84 %). Les cinq copies de vecteurs ajoutées par paire sont
ensuite supprimées : gain supplémentaire 11,37 %, comparatif historique conforme
(62,571 / 60,758 ms, plafond inchangé). [Preuves](test/benchmarks/reports/avoidance-pair-borrow-20260929/README.md).

ABI **1.118** : diagnostic secondaire de restauration de formation exposé en
C++/C/Java et JSON Studio, préfixe C historique conservé. 16/16 contrats ciblés,
Java et cinq unités clang-tidy passent ; la restauration physique est maintenant
intégrée dans le lot ci-dessus. [Preuves du transport](test/benchmarks/reports/formation-restoration-transport-20260929/README.md).

Point de reprise du **29 septembre** : les corrections indépendantes de durée de
vie sont livrées sur `main`, dont les chargements de plugins (`f2211dfc`) et le
cache réentrant (`92649a53`). La [revue d'architecture](docs/architecture_review_findings.md)
reste obligatoire et ouverte.

Le lot intégré ABI **1.117** expose **543 fonctions / 51 configurations**.
Les replays historiques, les huit grands catalogues CBS, les 21 contrats de
benchmark et le checkpoint final 51/51 avec Java passent. La campagne élargie
303/308 conserve ses cinq échecs de configuration/garde, corrigés et rejoués
ensuite. Quatre comparatifs temporels passent ; `advanced-runtime` conserve son
refus de checksum, attribué au contact véhicule corrigé par une sonde isolée.
[Preuves et portées](test/benchmarks/reports/integrated-planning-20260929/README.md).
Restent notamment la latence froide des prévisions et la couverture des grandes
foules. Le GPU optionnel est exécuté sur matériel,
sans gain annoncé ni certification multiplateforme. Aucun des quatre chantiers
n'est déclaré clos.

Mis à jour le **29 septembre 2026**. Synthèse des 11 tickets actifs identifiés dans
[debt.md](debt.md), selon [convention.md](convention.md). Les tickets clos sont
retirés du suivi actif ; Git conserve leur historique. Les rapports détaillent
les configurations et limites ; les chiffres d'une clôture sont ceux de son lot.
La campagne complète du 14 septembre, `cdf47cf2` avec le correctif des endpoints,
passe sur la référence `cd3844e1` : 87/88 tests, 21 benchmarks, 29 variantes
streaming et les catalogues. Le profil minimal reste celui du lot `a69ea794`.
Le support strict et la fiabilité absolue de l’horloge WSL restent ouverts ; [preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md).
Le lot du mur utilisateur est validé le 15 septembre sur `445435c5` : 88 tests
par version, 21 comparatifs, 29 variantes streaming et 20 scénarios de catalogues,
plus les régressions éditeur Windows/Linux ; [preuves](test/benchmarks/reports/editor-wall-20260914/README.md).

## Suite prioritaire

Décision permanente du 29 septembre : [mandat de revue](CODE_REVIEW.md) obligatoire
pour tous les agents et futurs changements. ARCH-001 couvre la revue/correction
des lots actifs puis de tout le projet : interfaces, responsabilités, souspackages,
fondations partagées, duplication et gardes automatisés. Le mandat est rédigé ;
l'audit et les migrations restent ouverts. PLAN-001 conserve ses critères propres.

Lot du 29 septembre : la capture fine Volume certifie le dégagement une seule fois par cellule. Les six comparatifs 8³/32³/64³, avant/après édition, passent huit alternances et leurs contrôles ; gain médian de 19 à 26 %, topologie inchangée. Le refus mémoire direct est explicite et le stockage retenu est libéré. Les foules physiques, les autres intégrations PLAN-001 et les postes mémoire hors buffers restent ouverts ; [preuves](test/benchmarks/reports/fine-volume-capture-20260929/README.md).

Lot ABI 1.115 : modèles/actions composés, départs physiques CBS et horaires de
formation synchronisés livrés. 30/30 contrats ciblés, Java/publication, parité
GUI/headless et cinq comparatifs historiques passent ; le corpus complet avait
246/247 avant correction du seul garde de format. Les virages continus, les
alternatives CBS, les actions interrompues, les foules et le GPU restent actifs.
[Preuves et limites](test/benchmarks/reports/physical-coordination-20260928/README.md).

Priorité réaffirmée le 23 septembre : terminer les intégrations **PLAN-001** de
bout en bout. Le découpage steering/lissage/recherche est livré ; les extractions
ARCH-001 restantes accompagnent les implémentations concernées sans repousser
congestion/réservations, incrémental/flow fields, formations/CBS et GPU.
[Inventaire architectural](docs/algorithm_strategies.md).

Priorité utilisateur du 22 septembre : **PLAN-001**, congestion/réservations puis
incrémental/flow fields, formations/MAPF et GPU après profilage, avant le reste de
`remaining.md`. Les services autonomes de coordination sont livrés ; les
consommateurs Engine/Studio restent ouverts. Les 16 refus sous congestion sont
corrigés sur les mêmes 96 demandes Recast, aux quotas inchangés ; les 172 contrats
natifs, Java et les 21 comparatifs de performance passent.
[Collecte et contrôle des réservations](test/benchmarks/reports/traffic-runtime-20260923/README.md).
Le moteur capture maintenant automatiquement la source de congestion attachée à
chaque requête. La collecte atomique depuis les agents Engine et le runner Studio est
raccordée ; les horaires physiques et l’arbitrage des changements de route restent ouverts.
Ce lot passe 175 contrats natifs, Java et 21 contrats de benchmark ; la comparaison
temporelle s’arrête sur un contrôle référence `clearance` inconclusif (REG-002).
Le lot suivant raccorde le contrôle d’exécution des réservations aux agents Engine
et aux chaînes C++/Java (ABI 1.79) : 176/176 tests natifs et Java passent.
Les horaires réalisables et leur recalage, les actions et Studio restent ouverts.
Le plafond streaming échoue à 329,531 / 320 ms ; le diagnostic borné confirme un
pic à 325,912 ms malgré des médianes proches de la référence (REG-002).
[Preuves](test/benchmarks/reports/reservation-execution-20260923/README.md).

Lot fluidité du 15 septembre : 24/24 cartes et 24 variantes passent sous Windows
et Linux ARM64, avec une politique de durée/vitesse/ralentissement. Les cinq refus
initiaux et les longues phases lentes en ville sont corrigés ;
[preuves](test/benchmarks/reports/map-fluidity-20260915/README.md).
Le saut hors portée est corrigé le 16 septembre : Windows 135/135, arrivée
dans les deux sens sans augmenter les capacités. La reprise Linux et la
simulation physique complète restent ouvertes ; [preuves](test/benchmarks/reports/jump-range-20260916/README.md).
Le lot fluidité passe la campagne globale contre `8f7ecbbb` : 21 benchmarks,
contrats, streaming et catalogues. Le lot port précédent conserve son refus sur
le plafond streaming et les routes strictement différentes ; ce nouveau passage
ne résout pas rétroactivement ses écarts ni la dette d'horloge REG-002.

1. **REG-002** : isolation CTest corrigée, Windows 173/173 et streaming 203,375 ms au plafond inchangé ; [preuves](test/benchmarks/reports/benchmark-isolation-20260921/README.md). Les anciens refus sont conservés. Établir une horloge de référence fiable après la divergence d'environ 9 % observée entre WSL et Windows, également hors du moteur ; ne pas relancer les campagnes jusqu'au vert ni recalibrer les seuils.
   **STREAM-001** : traiter le support des jonctions et les écarts numériques révélés par l’audit strict ; examiner les trois paires supplémentaires et 49 différences d’actions, indépendamment du diagnostic temporel.
2. **LINT-002** : traiter les 21 diagnostics restants sans masquer les défauts.
3. **SEM-001** : définir puis implémenter les identités sémantiques extensibles.

## Tickets actifs

| Ticket | Type | Statut | Acquis | Prochaine action / limite | Preuve |
| --- | --- | --- | --- | --- | --- |
| [ARCH-001](debt.md#arch-001) | architecture | Partiel | Contrats et stratégies partagés, ABI 1.117, 543 fonctions et 51 configurations ; libération des propriétaires hors verrou ; premières phases du Runner séparées | Continuer la revue transversale des responsabilités, budgets, callbacks et parité des consommateurs ; ne pas confondre gardes ciblés et conformité globale | [Matrice](docs/architecture_review_findings.md), [validation](test/benchmarks/reports/integrated-planning-20260929/README.md) |
| [EDIT-001](debt.md#edit-001) | fonctionnalité | Partiel | 24/24 cartes et 24 variantes Windows/Linux ; vol par agent ; Chronologie et runner partagés ; saut hors portée corrigé, Windows 135/135 | Reprise Linux du saut ; décollage/atterrissage automatique ; coût des maillages détaillés, grands imports, physique/contact, confort global, alternatives, streaming/hiérarchie et macOS | [Saut](test/benchmarks/reports/jump-range-20260916/README.md), [fluidité](test/benchmarks/reports/map-fluidity-20260915/README.md), [Vol](test/benchmarks/reports/agent-flight-20260915/README.md) |
| [STREAM-001](debt.md#stream-001) | bug | Partiel | 88 tests fonctionnels ; campagne globale du 14 septembre acceptée ; 1 536 comparaisons ; endpoints exacts préservés | Endpoints exacts corrigés ; audit strict refusé sur 2 110 points : plages de jonction et arrondis à examiner ; six extras, 49 écarts d’actions et campagne temporelle encore ouverts | [Audit et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md), [estimations](test/benchmarks/reports/ground-estimates-20260914/README.md) |
| [LINT-002](debt.md#lint-002) | qualité | Ouvert | 254/270 unités passent ; 21 diagnostics sur 16 unités restent | Traiter les diagnostics, conserver les contrats des fixtures et refaire le scan global | [Dernier état](test/benchmarks/reports/morton-lut/README.md) |
| [REG-002](debt.md#reg-002) | validation | Partiel | Isolation des 21 benchmarks CTest, Windows 173/173 et 48 tests du framework ; publication atomique Windows corrigée ; anciens pics et divergence Windows/WSL conservés | Établir une horloge de référence fiable ; ne pas déduire les attentes par CPU moins temps écoulé ni appliquer une correction empirique ; origine des pics non établie | [Mesures et expériences indépendantes](test/benchmarks/reports/stream-diagnostic-20260914/README.md), [catalogues](test/benchmarks/reports/catalog-controls-20260914/README.md) |
| [SEM-001](debt.md#sem-001) | architecture | Ouvert | Contrat fermé et critères de remplacement identifiés | Identités extensibles, composition déterministe, migration C++/C/Java, coût sans allocation par expansion | [Diagnostic et critères](debt.md#sem-001) |
| [PLAN-001](debt.md#plan-001) | fonctionnalité | Partiel | Congestion/réservations avec modèles et actions ; LPA*/D* Lite/champs fins Engine/Studio ; formations continues et CBS physique avec catalogues ; backend Vulkan optionnel ; C++/C/Java ABI 1.119 | Prévisions froides non bloquantes, observations et grandes foules, déformations de formations étroites, couverture des capacités ; GPU terrain/incrémental et autres matériels non livrés ; leases/cache Ground et carving distincts | [Validation intégrée](test/benchmarks/reports/integrated-planning-20260929/README.md), [périmètre](remaining.md#planification-avancee) |
| [KIN-001](debt.md#kin-001) | validation | Partiel | 12 compositions de lissage C++/C/Java/éditeur ; subdivisions et courbure corrigées ; approche des sauts accélérée ; 216 replays et corpus Recast comparé | Conservation de l’élan aux transitions, réception/contact physique, gabarits non sphériques, mutations après publication et fluidité des routes externes incomplètes | [Lissage](test/benchmarks/reports/smoothing-algorithms-20260922/README.md), [contrats et lacunes](debt.md#kin-001) |
| [PUB-001](debt.md#pub-001) | bug | Partiel | Rollback Ground, diagnostic Engine/C/Java, transactions Volume et remplacements streaming Volume/Surface vérifiés | Admission mémoire transversale, scratch et chevauchement des générations encore à couvrir | [Lots de publication](debt.md#pub-001), [actions mémoire](remaining.md#6-budget-mémoire-transversal-et-low-memory) |
| [SURF-001](debt.md#surf-001) | fonctionnalité | Ouvert | Chemin intrinsèque et admission du scratch disponibles | Définir le contrat corporel, accepter les rayons positifs, fournir une contrainte retenue et valider plis/bords/trous | [Critères](debt.md#surf-001) |
| [TOOL-001](debt.md#tool-001) | outillage | Ouvert | Fork local intégré ; limites reproduites | Résolution C++ heuristique et disponibilité de l'index MCP à corriger ; confirmer les relations par les sources | [Reproduction](debt.md#tool-001) |

## Lecture et entretien

Les actions sans identifiant restent dans [remaining.md](remaining.md) : budget
mémoire global, matrice ABI, objectifs p95/p99 et essais produit, notamment.
Ce tableau ne transforme pas ces obligations en tickets clos et n'est pas une
mesure de maturité. Actualiser la ligne du ticket à chaque lot, conserver les
preuves antérieures et indiquer précisément ce qui reste à démontrer.

Audit du 23 septembre : `remaining.md` conserve 96 actions ouvertes (102 avant
revue, malgré l'ancien compteur à 103). La campagne historique sur projection
corrigée est retirée sur preuve ; quatre doublons sont regroupés et une case
parent redondante devient un intitulé. Builds asynchrones, retrait Rerun et
collecte Engine/Studio sont reconnus comme acquis ; leurs limites restent suivies.
Aucun ticket ni refus de validation n'est clos par ce nettoyage.

La demande suivante ouvre un axe ARCH-001 de croissance des catalogues : steering,
courbes, optimiseurs et dispatch de recherche sont séparés, avec garde des
inscriptions natives et des enums C/Java. L'[audit transversal](docs/algorithm_strategies.md)
recense les extractions formation/Ground/Studio/modèles encore à faire dans
`remaining.md` ; elles ne sont pas confondues avec les intégrations PLAN-001.
Cela porte le suivi à **97 actions ouvertes**, toujours 11 tickets.
Validation : 176 contrats natifs, Java et 21 contrats de benchmark passent ;
le contrôle temporel référence `snapshot-cow` est inconclusif.
[Preuves du découpage](test/benchmarks/reports/algorithm-strategies-20260923/README.md).

Lot PLAN-001 du 24 septembre : prévision native des horaires, attentes et
freinage jusqu’au repos raccordés à Engine C++/C/Java et Studio. Le runner conserve
les horaires dans la chronologie et maintient l’occupation des corps arrêtés.
Les 178 contrats ont chacun réussi, dont un lors du diagnostic isolé après le
timeout de la campagne ; cette dernière reste refusée. Minimal 130/130, Java et les 21 comparatifs de benchmark séparés
passent. Les six routes Recast indisponibles et les autres limites restent
explicites. Prochaine action : récupération coordonnée et exécuteurs d’actions,
puis intégration fine des services incrémentaux/flow fields et formations/CBS.
[Preuves](test/benchmarks/reports/physical-reservations-20260924/README.md).

Correction suivante : un pas réservé refusé restaure les curseurs et la
progression sans allocation. Régression avant/après, 11 contrats, Java et trois
comparatifs acceptés ; la reprise automatique du groupe reste à implémenter.
[Preuves](test/benchmarks/reports/reservation-rollback-20260924/README.md).

Lot suivant ABI 1.81 : recalage atomique des observations Engine C++/C/Java et
Studio, reprise avec élan et preuves à 64 agents. Suite native 171/171, minimal
131/131 après optimisation du garde de parité (timeout initial conservé), Java,
17 unités clang-tidy et trois comparatifs contrôlés passent. Sur Recast, 22
recalages mobiles réussissent ; les 26/32 arrivées et six routes indisponibles
sont préservées. Le recalage à 64 agents coûte 173 ms sur une mesure : profiler
et réduire ce coût avant d'annoncer une intégration de grandes foules fluide.
[Preuves](test/benchmarks/reports/coordinated-recovery-20260924/README.md).


Lot PLAN-001 du 24 septembre : le profilage de 64 agents isole les recherches
de dégagement dans un volume vide. Le raccourci statique/dynamique vérifié réduit
la récupération médiane de 162,208 à 47,546 ms, mêmes 9 864 points et arrivées.
21 comparatifs et 15 contrats ciblés passent ; aucun ticket clos.
[Preuves et portée](test/benchmarks/reports/empty-clearance-20260924/README.md).

Lot PLAN-001 ABI 1.82 : freinage collectif borné et reprise admise C++/C/Java,
commandes et fallback Studio. Windows 202/202, minimal 131/131, Java et trois
comparatifs temporels passent. Recast conserve 26/32 arrivées, avec 22 freinages/
reprises ; les six routes indisponibles restent explicites. La prochaine action
est la reprise temporelle/replanification après arrêt, puis actions et mutations.
[Preuves et limites](test/benchmarks/reports/coordinated-braking-20260924/README.md).

Lot PLAN-001 ABI 1.83 du 24 septembre : `.delay(true)` autorise la reprise du
groupe au repos avec départs alignés sur le pas, attentes et buts occupés, quotas
et publication atomique. Studio repart après un freinage de conflit ; Java/C++
exposent la même option chaînée. Windows 203/203, minimal 131/131, Java, 13 unités
clang-tidy et trois comparatifs temporels passent. Recast conserve 26/32 arrivées
et 22 freinages/reprises ; les six routes indisponibles et les quatre clones
d'imports Java restent explicites. Prochaine action : mutations, replans
géométriques et exécuteurs d'actions, puis autres intégrations PLAN-001.
[Preuves et limites](test/benchmarks/reports/temporal-recovery-20260924/README.md).


Lot PLAN-001 ABI 1.84 du 24 septembre : replans géométriques atomiques Engine
C++/C/Java depuis les observations, invalidation des routes Volume après édition
et arrivée reconnue pendant le dwell réservé. Windows 204/204, minimal 132/132,
Java et trois comparatifs temporels bornés passent. Le rejeu physique externe
révèle 22 arrivées, 19 refus du contrôleur complet, 35 routes avec transitions
non prises en charge et 20 refus au premier mouvement. Ces refus restent à
corriger ; les contrats verts ne certifient pas 96 arrivées. Studio après mutation,
actions, modèles, arbitrage et autres intégrations PLAN-001 restent ouverts.
[Preuves](test/benchmarks/reports/reservation-replan-20260924/README.md).

Lot PLAN-001 du 24 septembre : reprise géométrique Studio depuis les observations,
atomique également en headless ; huit arrivées après ajout d'un mur, sol/vol et
deux directions. La correction de marge numérique porte les arrivées Recast de
22 à 40 sur 96 ; un refus de suivi, 35 routes à transitions non prises en charge
et 20 refus initiaux restent explicites. Windows 205/205, minimal 132/132, Java,
publication et trois comparatifs bornés passent. Les 18 unités clang-tidy du lot
passent ; les quatre clones d'imports Java et 157 erreurs de parsing AST restent
visibles. Actions/modèles, arbitrage, adaptateurs fins, formations/CBS et GPU
restent ouverts ; 96 actions non cochées et 11 tickets actifs, après fusion d'un
doublon de suivi Studio. [Preuves](test/benchmarks/reports/studio-continuation-20260924/README.md).

Lot PLAN-001 ABI 1.85 : `.delay().orders(n)` essaie des priorités bornées sans
changer les routes ni publier un groupe partiel. C++/C/Java, Studio, persistance,
rapports et headless sont raccordés. Deux/trois agents se dégagent dans les deux
sens ; la cancellation est revérifiée avant publication. Windows 205/205 puis
10/10 contrats concernés, minimal 132/132, Java/publication, 12 unités clang-tidy
et trois comparatifs bornés passent. Les quatre clones d'imports Java et 157
erreurs AST restent visibles. Les autres chemins, actions/modèles, arbitrage de
congestion, adaptateurs fins, formations/CBS et GPU restent ouverts ; aucun ticket
clos. [Preuves](test/benchmarks/reports/priority-orders-20260924/README.md).

Lot PLAN-001 ABI 1.86 : prévision physique courte, bornée par agent en
C++/C/Java/Studio. La même loi de commande est projetée sans publier ses curseurs ;
un refus futur déclenche l'anticipation de courbure. Dungeon arrive dans les deux
sens, avant/après édition, sans assouplir support, dynamique ou budgets Studio.
Windows 206/206 puis 16/16 contrats ciblés après optimisation ; minimal 132/132,
Java/publication, neuf unités clang-tidy et trois comparatifs bornés passent.
Le corpus historique passe de 40 à 41 arrivées sur 96 : zéro refus pendant le
suivi, mais 20 refus initiaux et 35 routes à transitions non exécutées demeurent.
Les quatre clones d'imports Java et 157 erreurs AST restent visibles. Prochaine
action : compléter les consommateurs de coordination, actions/modèles, arbitrage,
adaptateurs fins, formations/CBS et GPU ; aucun ticket clos.
[Preuves](test/benchmarks/reports/motion-prediction-20260924/README.md).

Lot PLAN-001 ABI 1.87 : `navigateReservations` démarre ou redirige un groupe avec
publication atomique des objectifs, files, identités, chemins et horaires C++/C/Java.
40 arrivées sur des groupes de 4/16 agents hétérogènes ; quatre rejeux Dungeon
initiaux/édités passent. 206/207 tests Windows puis correction du manifeste C et
3/3 contrôles ; minimal 133/133, Java/publication, sept unités clang-tidy et trois
comparatifs passent. La sélection fine des affectations et Studio restent à
raccorder ; le coût d'admission de 16 agents (81–92 ms, mesures uniques) reste à
réduire. [Preuves](test/benchmarks/reports/group-navigation-20260924/README.md).

Lot PLAN-001 ABI 1.88 : affectation fine et durées physiques par agent raccordées
aux groupes Engine C++/C/Java. 209/209 tests avant dernier contrôle d'endpoint,
11/12 ciblés puis corpus corrigé et validé ; minimal 135/135, Java/publication,
23 unités clang-tidy et quatre comparatifs bornés passent. Prochaine action :
profiler/réduire les 86–106 s de calcul à 16 agents, puis poursuivre les
consommateurs et limites PLAN-001. Aucun ticket clos.
[Preuves](test/benchmarks/reports/formation-routing-20260924/README.md).

Lot PLAN-001 coût any-angle : le segment non pondéré coûte sa longueur réelle,
au lieu de l'escalier DDA. Formation de 16 agents : environ 1,7 s, traces physiques
strictement conservées. 209/210 contrats puis 3/3 après revue du classement relatif
réparation/recherche ; minimal 136/136, Java, trois unités clang-tidy passent.
20 comparaisons strictes et une comparaison avec six changements fonctionnels
explicitement revus passent. Suite : coût des lots et consommateurs PLAN-001.
[Preuves et refus conservé](test/benchmarks/reports/any-angle-cost-20260924/README.md).


Lot PLAN-001 ABI 1.89 : arbitrage de trafic cinématique par agent, capture commune,
prévision du contrôleur et hystérésis raccordés à Engine C++/C/Java et Studio ;
réglages persistés et décisions dans la timeline. Lazy Theta* ne remplace plus
une arête par un raccourci visible plus coûteux. 212/213 contrats puis 7/7 après
revue du garde de configuration, minimal 138/138, Java/publication et 23 unités
clang-tidy passent. 20 benchmarks stricts et le pipeline revu (123 → 115 nœuds,
autres métriques identiques) passent les mesures contrôlées. Arbitrage collectif/
asynchrone, actions et modèles réservés, adaptateurs fins, formations/CBS et GPU
restent ouverts. [Preuves](test/benchmarks/reports/traffic-arbitration-20260924/README.md).

Lot PLAN-001, ABI 1.93 : prévision et exécution réservée des modèles
physiques raccordées au contrôleur C++/C/Java et à Studio. Les modèles conservent
orientation, vitesses, rapport et commandes lors des reprises ; les groupes
mixtes partagent l’admission atomique. Cinq scènes auparavant refusées aboutissent
(six arrivées), avec véhicule/vol dans les deux sens, croisement, freinage et
reconstruction depuis un état mobile. 200/200 tests fonctionnels complets,
142/142 minimaux, Java FFM/build/publication et 18 unités clang-tidy passent.
Les 21 comparaisons contrôlées passent contre `209a4af3`, aux seuils inchangés.
Le garde couvre 470 entrées / 46 configurations ; jscpd conserve trois clones
d’imports Java et l’AST signale 166 fichiers partiellement parsés.
Suite : orchestration des modèles dans les agents Engine, prévision pure des
actions, adaptateurs fins incrémentaux/flow fields, formations mobiles, CBS
physique et GPU. Aucune clôture globale n’est déduite de ce lot.
[Preuves](test/benchmarks/reports/driven-motion-20260925/README.md).
Les preuves du [pilote partagé](test/benchmarks/reports/model-driver-20260925/README.md)
et de l’[arbitrage cinématique](test/benchmarks/reports/reserved-traffic-20260924/README.md)
restent conservées.


Lot PLAN-001 ABI 1.94 : modèles physiques raccordés au cycle de vie des agents
Engine, aux reprises/objectifs/formations réservés et à l’arbitrage individuel
et collectif C++/C/Java. Studio accepte les modèles dans ses affectations et
arbitrages ; les observations gardent orientation, vitesses, rapport et commandes.
201/201 tests fonctionnels et 143/143 minimaux passent avant le dernier raccord
Studio ; les quatre consommateurs concernés passent ensuite. Java FFM,
build/publication et les 21 comparaisons contrôlées passent, seuils inchangés.
Le garde couvre 477 entrées et 46 configurations. Les trois clones d’imports
Java et 167 fichiers AST partiellement parsés restent visibles.
Suite : prévision pure des actions, adaptateurs fins incrémentaux/flow fields,
formations mobiles, CBS physique et GPU. Aucun ticket clos.
[Preuves](test/benchmarks/reports/engine-driven-20260925/README.md).


Lot PLAN-001 ABI 1.95 : courbes d’actions pures balistiques/guidées partagées
C++/C/Java et Studio. Stratégies séparées, configuration chaînée et état analytique
sans callback réel. La configuration des liens est indépendante d’Engine ; son
ancien include reste compatible. 202/202 contrats complets et 144/144 minimaux
passent ; Java FFM/build/publication et neuf unités clang-tidy passent. Quatre
rejeux échelle/parkour dans les deux sens gardent leurs durées, actions et phases
lentes. Aucun ticket clos : composer les actions dans les réservations, puis
adaptateurs fins incrémentaux/flow fields, formations mobiles, CBS physique et GPU.
[Contrat](docs/action_trajectories.md), [preuves](test/benchmarks/reports/action-trajectories-20260925/README.md).


Lot REG-002 du 25 septembre : boucle de développement incrémentale configurable,
sélection automatique prudente et compilation Java unique via Gradle nativeTest.
Neuf contrats ciblés + toute la suite Java passent en 45,86 s au premier passage,
13,18 s à chaud (publication comprise), 14,11 s après modification du test natif.
Les 62 tests Python passent ; les campagnes complètes restent nécessaires selon
le changement. Aucun résultat de test recyclé, aucun seuil réduit. L’horloge WSL
et les pics historiques restent ouverts. [Commande](tools/test/DEVELOPMENT.md),
[mesures et limites](test/benchmarks/reports/development-loop-20260925/README.md).


Lot PLAN-001 ABI 1.96 : stratégies de courbes continues personnalisées exposées
en C/Java, avec rétention commune, refus des états invalides, échantillonnage
concurrent et remontée des exceptions Java sans empoisonner l’appel suivant.
Neuf contrats ciblés et Java FFM/check/publication passent ; le dernier ajout
d’ownership passe les trois contrats natifs/ABI, et les deux contrats minimaux
ont passé avant ce dernier ajout de test. Les cinq unités modifiées passent
clang-tidy après correction du test. Le garde couvre 481 entrées / 46 familles ;
jscpd conserve trois clones d’imports Java préexistants. Suite : composition des
actions réservées, puis adaptateurs fins, formations/CBS et GPU ; aucun ticket clos.
[Contrat](docs/action_trajectories.md),
[preuves](test/benchmarks/reports/action-callbacks-20260925/README.md).


Lot PLAN-001 ABI 1.97 : prévision d’actions isolées et pas de lecture partagés
C++/C/Java/Studio, reprise depuis le temps local, contrôles de quota avant callback
et aucun arrêt final inventé. Les horaires continus peuvent omettre leur attente
pour être composés ; la récupération de groupes conserve une attente positive.
9 contrats ciblés + Java/publication, 8 consommateurs dont corpus Recast, 3 minimaux
et 14 unités clang-tidy passent. Les quatre replays échelle/parkour aller-retour
gardent durées et actions ; deux comparaisons historiques contrôlées passent.
483 fonctions / 46 familles contrôlées. Suite : composer marche/action/contact et
leur reprise réservée dans Engine/Studio ; les autres intégrations PLAN-001 restent
ouvertes. [Preuves](test/benchmarks/reports/action-schedules-20260925/README.md).


Lot PLAN-001 ABI 1.98 : admission native d’un pas d’action réservé depuis la pose
observée, exposée C++/C/Java avec le binding chaîné commun de réservation. Un refus
ne publie aucun pas et ne consomme pas l’horloge ; les sorties C restent intactes.
Les contrôles couvrent déviation, génération périmée, traversée trop longue et
moment final avant contact. 9 contrats ciblés + Java FFM/check/publication passent
en 29,77 s ; le dernier enrichissement du contrat natif passe séparément, ainsi
que 3 contrats minimaux et 5 unités clang-tidy. 491 fonctions / 46 familles.
Suite : composer les phases de déplacement/action/contact dans le même exécuteur
et sa prévision Engine/Studio, puis les autres intégrations PLAN-001. Aucun ticket
clos. [Contrat](docs/action_trajectories.md),
[preuves](test/benchmarks/reports/reserved-actions-20260925/README.md).


Lot PLAN-001 ABI 1.101 : les agents Engine exécutent des propositions physiques
externes sous réservation C++/C/Java. Un refus conserve l’horloge et l’acquittement ;
les callbacks à effets réels sont refusés avant leur factory. Deux routes composites
aller/retour reproduisent exactement le mouvement hôte sans réservation ; les
contrats Java couvrent aussi les liens Ground. Les 9 contrats ABI/actions et la
suite Java FFM/check/publication passent en 25,43 s ; 10 consommateurs existants,
le nouveau contrat Engine et 3 contrôles minimaux passent. Studio conserve la
reprise temporelle collective des actions livrée en ABI 1.100.
Suite : composition automatique des prévisions Engine et reprise géométrique des
actions ; intégrer les services incrémentaux/flow fields, formations/CBS et GPU.
Aucun ticket clos. [Preuves et limites](test/benchmarks/reports/engine-action-execution-20260925/README.md).


Routage retenu Engine (ABI 1.103) : contextes LPA*/D* Lite/champ complet
raccordés aux segments fins des providers, aux capacités et aux replans des agents,
avec chaînes C++/Java et ABI C. Le partage conserve les actions et les révisions.
Restent les graphes fins internes aux terrains, Studio et les mesures multi-agents,
puis formations/CBS physiques et GPU. Aucun point clos.
[Contrat](docs/incremental_routes.md), [preuves](test/benchmarks/reports/domain-routing-20260925/README.md).

Prévision composée (ABI 1.104) : le natif déroule maintenant la route complète
sur une lecture isolée, avec modèle pur des actions C++/C/Java et configuration
chaînée. Rejeu réservé exact, captures en action et après acquittement validés ;
la reprise/reconstruction automatique des groupes Engine, le freinage des actions,
les graphes fins incrémentaux, Studio, formations/CBS physiques et GPU restent
ouverts. [Preuves](test/benchmarks/reports/playback-schedule-20260925/README.md).


Reprise collective avec actions (ABI 1.105) : les observations Engine portent
un prédicteur pur par agent, exposé C++/C/Java. Le groupe mixte est prédit puis
publié atomiquement ; une action en cours garde son horloge et ne peut pas être
retardée artificiellement. Refus du second agent, exception et quotas conservent
les routes et réservations du groupe. Six contrats natifs, le corpus Recast,
le profil minimal et les bindings/publication passent. Replan géométrique,
freinage en action, reprise d'un exécuteur déjà échoué et composition avec un
modèle dynamique restent ouverts ; puis adaptateurs fins incrémentaux,
formations/CBS physiques et GPU. [Preuves](test/benchmarks/reports/action-group-recovery-20260925/README.md).


Recalcul composé Engine (ABI 1.106) : `replanReservations` et
`navigateReservations` utilisent les prédicteurs des observations pour préparer
les routes complètes avant publication atomique. Buts/requêtes/réservations restent
intacts si un membre refuse. Les actions engagées ne sont jamais remplacées en
vol. Campagne Windows complète : 228/228, Python, Java et publication réussis en
8 min 03 s (83 s de compilation) ; deux contrats du profil minimal réussis.
Reconstruction Studio avec actions, freinage en action, modèles composés,
arbitrage composite et les autres intégrations PLAN-001 restent ouverts.
[Preuves](test/benchmarks/reports/action-group-replan-20260925/README.md).


Studio : reconstruction des routes avec actions avant engagement et entre deux
actions validée sur échelle/parkour aller-retour. Pose, vitesse, accélération,
temps et compteurs d'actions sont conservés ; une édition refusée laisse la scène
active intacte. Le test échoue sur la version précédente puis passe avec le
correctif ; six contrats Studio, dont le corpus de reconstruction externe,
passent. Les actions engagées gardent leur reprise temporelle et ne sont pas
remplacées géométriquement. [Preuves](test/benchmarks/reports/studio-action-replan-20260925/README.md).


Formations avec actions (ABI 1.107) : Engine C++/C/Java évalue les routes
composites par prévision pure, puis publie objectifs et réservations ensemble.
Studio utilise sa capture physique partagée, avec les capacités individuelles.
Les callbacks Java peuvent venir des workers ; ownership et erreurs sont contrôlés
après leur jonction. Deux régressions échouent avant correction, puis passent ;
les douze variantes Studio et les anciens contrats/corpus sont conservés.
Alternatives d'affectation, forme maintenue en mouvement, CBS physique, graphes
fins incrémentaux et GPU restent ouverts.
[Preuves](test/benchmarks/reports/formation-actions-20260925/README.md).


Arbitrage composite Engine (ABI 1.108) : les prévisions pures des actions portent
une provenance par segment et partagent l'admission atomique C++/C/Java.
Une alternative avec un autre lien est réellement exécutée ; le refus avant
correction est retenu. Windows 229/229, Python 62, Java/publication passent en
6 min 33 s ; minimal 2/2, onze unités clang-tidy et deux comparatifs contrôlés
passent. Les trois anciens clones d'imports restent. Prochaine action : ce
comparateur dans Studio, puis graphes fins incrémentaux, formations/CBS et GPU.
[Preuves et limites](test/benchmarks/reports/action-traffic-20260925/README.md).


Studio et horaires préparés (ABI 1.109, 26 septembre) : arbitrage des routes avec
actions partagé C++/C/Java, destinations explicites et publication conservant les
compteurs. Deux échecs avant/après corrigés ; 12 variantes, 32 remplacements de
stress, 8 anciens cas Studio, Windows 229/229, Java/publication et minimal 2/2
passent. Suite : freinage/composition des actions, arbitrage individuel, graphes
fins incrémentaux/flow fields, formations/CBS physiques et GPU.
[Preuves](test/benchmarks/reports/studio-action-traffic-20260926/README.md).


PLAN-001, arrêt composite (ABI 1.110) : freinage avant engagement ou après réception,
maintien de l’occupation et reprise Engine C++/C/Java et Studio. Windows 229/229,
puis 38 contrôles finaux, Java, minimal et comparatifs ciblés passent.
Prochaine action : graphes fins incrémentaux et flow fields sur terrains/agents ;
les interruptions physiques personnalisées et autres limites restent ouvertes.
[Preuves](test/benchmarks/reports/composite-braking-20260926/README.md).


PLAN-001, 28 septembre : Ground rejoint le contrat commun de graphe fin, LPA*/D*
Lite et champ partagé C++/C/Java/Studio. Windows 236/236, Python 62, Java/publication,
40 replays physiques et cinq comparatifs historiques passent. Le corpus externe
révèle puis valide la correction d'une hauteur restée inchangée après arrondi XY.
Suite : Surface, conservation entre reconstructions Studio et vue des champs,
puis autres intégrations PLAN-001 ; aucun ticket clos.
[Preuves](test/benchmarks/reports/fine-ground-routing-20260928/README.md).


PLAN-001, 28 septembre : Surface rejoint les graphes fins retenus Engine C++/C/Java,
avec le contrat existant de point sur une feuille. Coûts/reconstruction partagés,
256 demandes externes, permutation d'entrée, snapshots/budgets et champs vérifiés.
Campagne 238/239, puis correction de la fixture de renumérotation et 3/3 ciblés ;
Java/Python, minimal 4/4 et trois comparatifs passent. Prochaine action : reprise
des champs entre reconstructions Studio et vue de directions ; corps Surface,
charges de foule et autres intégrations restent ouverts.
[Preuves](test/benchmarks/reports/fine-surface-routing-20260928/README.md).


PLAN-001, 28 septembre, ABI 1.112 : copies indépendantes des coûts/frontières
C++/C/Java, reprise des champs compatibles par le worker Studio, calque des
directions et export headless partagé. Les quotas modifiés restent applicables
et le contexte de la scène active reste intact. Aucun ticket global clos.
Suite : charges de foule et budgets, puis formations/CBS physiques et GPU ;
les limites des actions réservées restent suivies dans remaining.md.
[Preuves et limites](test/benchmarks/reports/studio-retained-routing-20260928/README.md).


PLAN-001 / STREAM-001, 28 septembre : campagnes de routes partagées jusqu’à
256 requêtes sur Dungeon/Undulating, mondes modifiés et deux sens. Deux
défauts de support Ground corrigés sans élargir le contrôle à 1 mm : hauteur
au XY final et départ hors triangle détaillé. Windows 241/241, Python/Java,
trois unités clang-tidy et cinq comparatifs historiques passent. Les trois
clones historiques d’imports Java restent. Suite : réduire la copie des
topologies immuables (17,20 Mo alloués sur Dungeon Volume), puis compléter
foule, actions réservées, formations/CBS physiques et GPU. Aucun ticket clos.
[Preuves et limites](test/benchmarks/reports/retained-load-20260928/README.md).


PLAN-001, 28 septembre : publications de graphes et topologies de solveur
partagées immuables ; chaque copie garde ses coûts et sa frontière propres.
Copie Dungeon Volume : 17,20 → 0,341 Mo alloués, captures identiques sur
huit alternances par corpus. Windows 241/241 après reprise du crash,
minimal 4/4, Python/Java, quatre unités clang-tidy et cinq comparatifs
historiques passent. L'imputation mémoire est livrée dans le lot ABI 1.113
ci-dessous ; foule/actions réservées, formations/CBS physiques et GPU restent ouverts. Les trois clones d’imports Java et REG-002 restent ouverts.
[Preuves et limites](test/benchmarks/reports/shared-routing-topology-20260928/README.md).


PLAN-001 / PUB-001, 28 septembre, ABI 1.113 : graphes retenus, indices et états
de recherche imputés au budget partagé, configuration C++/C/Java et plafond
Studio persisté. Les copies et générations coexistantes sont admises ensemble.
10 784 demandes Recast conservent leurs résultats ; minimal 6/6, 18 unités
clang-tidy, Python/Java/publication et cinq comparatifs historiques passent.
Campagne complète 240/241 (inventaire du nouveau défaut C), puis correction
validée par 11/11 ciblés. Le refus à deux agents sur la même destination est
conservé : poursuivre la foule, les actions réservées, formations/CBS physiques
et GPU. Ce lot ne ferme ni PLAN-001, ni PUB-001, ni REG-002.
[Preuves et limites](test/benchmarks/reports/retained-routing-budget-20260928/README.md).

PLAN-001, 28 septembre, ABI 1.114 : affectations alternatives par partitions de
Murty et matcher hongrois partagé, exposées C++/C/Java. Engine/Studio essaient
les places dans l'ordre des coûts et publient uniquement un groupe admis.
Les quotas, délai et annulation couvrent l'énumération ; le premier placement
ne calcule pas les suivants. Quatre replays Studio occupés Ground/Volume,
aller/retour, arrivent sans déplacer l'agent immobile. Campagne 241/242 (liste
d'exports C), puis correction et 10/10 ciblés, Python/Java/publication ; minimal
8/8, quinze unités clang-tidy et cinq comparatifs historiques passent.
Les trois clones d'imports Java sont inchangés. Prochaine action : modèles
dynamiques avec actions réservées, puis maintien des formations/CBS physiques
et GPU ; aucune clôture globale. [Preuves](test/benchmarks/reports/formation-alternatives-20260928/README.md).

Complément PLAN-001 du 28 septembre : les 43 allocations du premier matching et
du candidat suivant sont refusées une à une ; chaque refus termine le job avec
`budgetExceeded`, sans cibles partielles. Régression négative conservée, puis
10/10 ciblés avec Python/Java/publication, minimal et trois unités clang-tidy
passent. [Preuves](test/benchmarks/reports/formation-alternatives-20260928/README.md#refus-mémoire).
