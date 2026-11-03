# Travail restant — V1 à agent unique

Périmètre décidé explicitement par l’utilisateur le **3 novembre2026** : un seul
agent. [Contrat de V1 et préparation de V2](docs/v1_single_agent.md).

**95 actions ouvertes :7 de retrait et88 obligations individuelles conservées.**
Ce compteur décrit ce backlog réconcilié, pas un produit reparti de zéro. Les
128 cases cochées sur222 appartenaient à l’ancien périmètre ; elles ne sont ni
recomptées ici, ni transformées en nouvelle qualification globale.

Les six actions ouvertes purement collectives sont retirées à la demande de
l’utilisateur. CBS, réservations, formations et foules ne sont pas déclarés
corrigés. Les actions mixtes gardent leurs obligations individuelles. La
[réconciliation](test/benchmarks/reports/v1-remaining-reconciliation-20261103/README.md)
relie chacune des94 anciennes actions ouvertes à son sort explicite.

Les preuves individuelles acquises restent dans leurs rapports datés et les
régressions utiles. Elles ne certifient pas le nouveau packaging ou une ABI
modifiée. Le code collectif est encore présent : le retrait n’est pas terminé.

## Retrait prioritaire — ARCH-001 / PLAN-001

- [ ] **R01** — Qualifier l’admission d’un seul agent par runtime natif/Engine et son refus C/Java ; conserver génération, fermeture, ressources et absence de singleton global.
- [ ] **R02** — Supprimer API et implémentations collectives C++/C : CBS/MAPF, réservations, formations, trafic, congestion, cohortes et évitement entre agents ; qualifier la révision ABI requise.
- [ ] **R03** — Supprimer bindings, façades et types Java collectifs, raccorder les fonctions individuelles au seul contrat natif et qualifier layouts, ownership et erreurs.
- [ ] **R04** — Réduire Studio à un agent : document, édition, contrôles, runtime, rendu, sérialisation, headless et rapports ; refuser les entrées collectives sans les tronquer silencieusement.
- [ ] **R05** — Retirer schémas/clés, exemples, campagnes, outils, builds, CI, dépendances et tests uniquement collectifs ; préserver les régressions individuelles partagées et supprimer les dossiers vides.
- [ ] **R06** — Réconcilier tickets, dettes, stratégie, passation, documentation publique et packages distribués avec V1 ; aucune promesse collective ou code multi-agent dormant.
- [ ] **R07** — Vérifier la préparation V2 par les contrats individuels réellement utilisés : sources, précision, commandes/candidats/certificats, budgets et publication, sans implémentation collective spéculative.

## Navigation, sources et domaines — STREAM-001 / SURF-001

- [ ] **G01** — Isoler les divergences streaming/monolithique restantes : jonctions, arrondis, coutures/portails, corridor, connectivité et actions ; préserver les refus établis et les corpus versionnés. STREAM-001.

- [ ] **G02** — Corriger les contre-exemples individuels streaming restants et garder leurs régressions ; aucun remplacement silencieux du streaming par le monolithique.

- [ ] **G03** — Qualifier les configurations de coutures avec actions, les routes supplémentaires et les différences d’actions ; vérifier le corps sur la route complète et son exécution physique. STREAM-001.

- [ ] **G04** — Définir et implémenter le contrat corporel Surface : rayon positif, support, plis, bords, trous et captureMotionConstraint retenu/révisionné. SURF-001.

- [ ] **G05** — Qualifier le suivi Surface et Volume jusqu’à Engine/C/Java ; distinguer corps certifié et navigation de point-agent.

- [ ] **G06** — Vérifier la réparation incrémentale et le recalcul automatique après édition locale, avec validité et réutilisation du préfixe/suffixe retenu ; comparer au recalcul complet.

- [ ] **G07** — LOD superposés : choix selon l'agent, changement de LOD et validité des caches.

- [ ] **G08** — Streaming hiérarchique longue distance et continuité lors du chargement/déchargement.

- [ ] **G09** — Obstacles temporairement immobiles : insertion, déplacement, retrait et reconstruction Ground cohérente.

- [ ] **G10** — Raccorder les leases automatiques des corridors, le cache de build Ground et les contrôles/persistance éditeur à la résidence ; vérifier priorité, anticipation, coût de reconstruction et éviction sous budgets sur ces consommateurs, puis mesurer débit et allocations sous pression prolongée.

- [ ] **G11** — Définir puis livrer la découpe géométrique dynamique des arêtes/polygones : topologie, rayons, générations et réversibilité ; distinguer carving, raccourcis et marge de confort.

## Mouvement, actions et physique — KIN-001

- [ ] **M01** — Assurer la continuité dynamique entre déplacement, lancement et réception des actions individuelles : contacts, conservation de l’élan et modèle physique ; ne pas appliquer une remise à zéro cinématique aux modèles physiques.

- [ ] **M02** — Mesurer la fluidité individuelle des actions, des contraintes du monde et de la simulation physique : vitesse, accélération, jerk et contacts ; un statut SUCCESS ne suffit pas.

- [ ] **M03** — Qualifier continuité de tangente, ruptures, courbures, cusps et jerk ; préserver les spans à petite échelle déjà corrigés, et couvrir fitting, transitions/actions et physique hors du corpus qualifié.

- [ ] **M04** — Qualifier les lacunes physiques individuelles conservées : contacts, corps autres que les témoins, mutations après publication, réponse du modèle et reprise observée. Retirer le corpus de réservations collectives sans déclarer ses anciens écarts corrigés. KIN-001.

- [ ] **M05** — Couvrir les capacités et échecs hôtes restants des actions individuelles : interruption, reprise, approches obliques, arbitrage et physique de contact, avec parité C++/C/Java/Studio. Retirer leur réservation entre agents.

<a id="planification-avancee"></a>

## Engine et transports individuels — ARCH-001 / SEM-001

- [ ] **E01** — Achever la matrice sémantique C++/C/Java des fonctions individuelles : configuration, régions, agent, requêtes, MotionPlan, actions, corridors, diagnostics et budgets ; retirer les lignes collectives.

- [ ] **E02** — Fermer les écarts réels de cette matrice et leurs tests de layout, ownership, fermeture, exceptions, annulation et durée de vie des snapshots.

- [ ] **E03** — Décider explicitement de l'exposition du générateur balistique avec son oracle complet ; ne pas exposer un helper partiellement sûr comme une garantie d'exécution.

- [ ] **E04** — Vérifier que les bindings transportent les contrats sans refaire recherche, fitting, progression, déviation ou replanification générique.

- [ ] **E05** — Requêtes Engine asynchrones, annulation et résultat périmé.

- [ ] **E06** — Qualifier l’ordonnancement commun build/query, les priorités autour de l’agent unique et l’absence de famine ; les files de travail ne coordonnent pas plusieurs agents.

- [ ] **E07** — Multi-waypoints jusqu'à C/Java, remplacement et annulation sans résurrection de destinations.

- [ ] **E08** — Remplacer le vocabulaire fermé de `NavSemantic` par des identités extensibles et des règles de composition déterministes, sans allocation par expansion (SEM-001).

- [ ] **E09** — Migrer les consommateurs C++/C/Java et tester catégories personnalisées, combinaisons, restrictions, priorités, coûts et limites de ressources.

- [ ] **E10** — Qualifier les requêtes individuelles traitées par lots lorsqu’un consommateur V1 les utilise : Engine, contrôles/rapports, débit, workers et pic mémoire ; retirer les consommateurs de foules.

## Studio et distribution — EDIT-001

- [ ] **S01** — Réduire les deux constructions de maillage détaillé du port, mesurer les très gros imports et permettre l'annulation ; la copie de géométrie reste synchrone.

- [ ] **S02** — Proposer dans l'éditeur les transitions automatiques entre marche et vol avec décollage/atterrissage ; le programme choisit actuellement un domaine autorisé.

- [ ] **S03** — Vérifier dans l’éditeur que corridor, route source, courbe affichée et action appartiennent à la même requête/génération.

- [ ] **S04** — Vérifier le rafraîchissement du visuel après replanification, mutation, raffinement et changement de segment ; retirer les anciens snapshots au bon moment.

- [ ] **S05** — Vérifier la fidélité géométrique des cordes d'affichage sur les virages étroits : les échantillons natifs ne certifient pas automatiquement chaque corde dessinée.

- [ ] **S06** — Distinguer clairement courbe certifiée, fallback discret et connexion d'action ; ne pas dessiner un arc physique sans données natives correspondantes.

- [ ] **S07** — Couvrir les niveaux de détail, preview sans mouvement, annulation et troncature avec absence de jonction artificielle entre spans.

- [ ] **S08** — Mesurer coût de capture, allocations et coût de rendu sur les grandes routes ; utiliser un transport bulk si les appels d'échantillonnage individuels deviennent dominants.

- [ ] **S09** — Vérifier que le budget visuel ne dégrade jamais le plan exécuté et que les rapports restent exploitables sous troncature.

- [ ] **S10** — Reproduire ou qualifier l'échec intermittent Windows de remplacement de `permission-roundtrip.json` ; le diagnostic a été enrichi, mais la cause initiale n'est pas établie. [Preuve](test/benchmarks/reports/scene-save-diagnostic-20260918/README.md).

- [ ] **S11** — Raccorder streaming/chunks et hiérarchie détaillée, physique/actions et obstacles mobiles.

- [ ] **S12** — Reprendre les télémétries et scénarios physiques du laboratoire dans l'éditeur ; les exports JSON/NDJSON existent et [Rerun est retiré](test/benchmarks/reports/rerun-removal-20260914/README.md).

- [ ] **S13** — Raccorder réponse aux contacts et support physique, reconnaissance des prises et dégagement des départs de chute ; élargir le filtre pour rechercher les alternatives autorisées et l'inspection des télémétries physiques.

- [ ] **S14** — Exécuter la matrice macOS et préparer des distributions autonomes pour chaque PC.

- [ ] **S15** — Accélérer le picking et valider l'UX sur très grands imports.

- [ ] **S16** — Décider l’exposition Studio du mode individuel d’observation sans locomotion ; s’il est exposé, qualifier contrôle, persistance, rapport et headless sous le contrat SDK commun.

## Architecture, configuration et outils — ARCH-001 / LINT-002 / TOOL-001

- [ ] **A01** — Achever la recherche de code inutilisé sur les configurations V1 possédées, en distinguant API publiques, dépendances et limites des outils ; supprimer seulement après découverte des consommateurs.

- [ ] **A02** — Résoudre les constats statiques individuels de LINT-002 : conversions, champs/identités, parité Java, constats C++ et portées non scannées ; préserver le refus perturbé de continuation et le contrôle temporel world-state encore ouverts.

- [ ] **A03** — Corriger la disponibilité de l'index Codebase Memory et qualifier ses relations C++ heuristiques (TOOL-001) ; ne pas en déduire l'absence de code mort ou de duplication. [Reproduction](debt.md#tool-001).

- [ ] **A04** — Appliquer SOLID et les cinq contrats individuels aux lots actifs, cartographier les dépendances restantes, qualifier les substitutions et automatiser les frontières ; aucune conformité globale déduite des extractions passées. ARCH-001.

- [ ] **A05** — Migrer les préréglages/fallbacks individuels Studio et classer les coefficients techniques ; tous les réglages métier viennent du schéma utilisateur et de ses constantes générées, sans élargir le baseline pour des réglages manuels.

- [ ] **A06** — Auditer les chemins qui reconstruisent un monde ou un Engine par requête ; préserver réutilisation, invalidation et oracle monolithique de test.

- [ ] **A07** — Finir l’audit des réglages individuels : budgets, subdivisions, réparations, coutures, traitement des requêtes et tolérances ; conserver uniquement les constantes mathématiques/structurelles justifiées.

- [ ] **A08** — Lire et traiter le résultat complet du linter sur le périmètre first-party, pas seulement les fichiers du dernier patch ; justifier toute suppression ciblée.

- [ ] **A09** — Documenter chaque stratégie dans le code propriétaire : invariant, coût, borne, hypothèses et condition de fallback.

<a id="6-budget-mémoire-transversal-et-low-memory"></a>

## Budget mémoire et durée de vie — PUB-001

- [ ] **B01** — Cartographier allocations persistantes, scratch, copies et générations simultanées par pipeline ; distinguer payload admis et mémoire totale du processus.

- [ ] **B02** — Admettre le scratch profond de publication/reconstruction Volume et le chevauchement de ses générations ; ne pas le confondre avec les ensembles de voxels des propriétaires.

- [ ] **B03** — Fermer l'admission des préparations/reconstructions Volume et Ground restantes, y compris le chevauchement ancien/nouveau et les propriétaires différés.

- [ ] **B04** — Auditer caches de clearance, sélection temporaire des volumes, post-processing, résultats et copies sous mutation concurrente ; retirer les propriétaires de lots uniquement collectifs.

- [ ] **B05** — Auditer les allocations imbriquées et les getters/retours publics encore hors couverture ; tenir compte des objets et control blocks, pas seulement des tableaux principaux.

- [ ] **B06** — Définir et mesurer séparément la mémoire Java : captures, conversions, snapshots visuels, rapports et files de résultats.

- [ ] **B07** — Prouver l'éviction sous pression, le maintien des entrées actives et la libération après fermeture des dernières vues, y compris après destruction de l'Engine.

- [ ] **B08** — Vérifier les refus de budget et leur rollback sur les chemins nouvellement couverts, sans repartir dans un audit illimité de tous les cas d'OOM au détriment du produit.

- [ ] **B09** — Mesurer le pic réel avec un agent, streaming prolongé, éditions répétées et millions de triangles ; expliquer budget admis, RSS et working set séparément.

- [ ] **B10** — Qualifier grands volumes fins et postes mémoire hors buffers retenus avec un agent ; maintenir les oracles topologiques et la libération des captures. Retirer les mesures de foule.

## Mesures et performances — PERF-001 / REG-002

- [ ] **P01** — Fermer la non-régression individuelle historique streaming/monolithique : comparaison stricte des routes et temps encore refusés, référence424,121ms ; ne pas relever les seuils pour obtenir un passage. REG-002.

- [ ] **P02** — Qualifier les comparaisons temporelles et configurations V1 conservées : refus historique streaming363,485ms>320, autres plateformes et laboratoire ; ne pas déduire une qualification globale des passages ciblés. REG-002.

- [ ] **P03** — Vérifier l'état réel du full build SVO Morton/radix prévu ; conserver les réparations incrémentales et comparer les résultats sur le même corpus.

- [ ] **P04** — Vérifier binning spatial, buffers réutilisés, rejet par révision/hash et travail limité aux tuiles sales, sans éliminer de géométrie nécessaire.

- [ ] **P05** — Auditer les prédicats topologiques sensibles aux epsilon ; introduire le repli adaptatif/exact là où une reproduction le justifie.

- [ ] **P06** — Actualiser les benchmarks individuels Ground, Surface, SVO/vol et multi-domain ; vérifier validité et fonctionnalités du résultat. Retirer les benchmarks de foule et d’évitement entre agents.

- [ ] **P07** — Maintenir les corpus individuels : millions de triangles, longues distances, coutures, canopée, diagonales, goulets, LOD et éditions locales. Les foules sont retirées.

- [ ] **P08** — Séparer capture → normalisation → rasterisation → régions → contours → polymesh → detail mesh → links → query → corridor → MotionPlan → publication.

- [ ] **P09** — Mesurer p50/p95/p99, débit, allocations, octets copiés, mémoire persistante et pic scratch sur une machine/configuration identifiée, avec cold/warm/dirty séparés.

- [ ] **P10** — Vérifier zéro rebuild sur monde inchangé et travail proportionnel à la zone modifiée sur le chemin dirty.

- [ ] **P11** — Démontrer les cibles de `strat.md` sur les scénarios définis : dirty-tile < 20 ms p95, query locale < 2 ms p95, MotionPlan < 1 ms p95.

- [ ] **P12** — Mesurer explicitement l'objectif 250 000 triangles / pipeline < 20 ms ; ne pas confondre cache hit, temps de requête et premier build complet.

- [ ] **P13** — Publier octets/m² Ground, octets/nœud SVO, octets/route et pic global ; inclure la durée de vie des snapshots retenus.

- [ ] **P14** — Profiler les goulets individuels mesurés ; qualifier chaque optimisation à fonctionnalités égales, commenter temps/mémoire/hypothèses et conserver la preuve avant/après selon convention.md.

- [ ] **P15** — Établir une horloge de référence fiable pour cette machine avant d'attribuer les pics streaming à l'ordonnancement, au CPU ou à la virtualisation.

- [ ] **P16** — Ajouter des seuils de régression appropriés aux machines de référence ; un schéma de benchmark valide n'est pas une preuve de performance.

- [ ] **P17** — Qualifier les graphes fins des grands volumes avec des budgets explicitement choisis ; mesurer capacité, mémoire et coût au-delà du plafond ordinaire65536nœuds.

- [ ] **P18** — Déterminer les consommateurs individuels réels du backend GPU ; retirer ses intégrations collectives et qualifier les charges/plateformes V1 conservées, transferts compris, sans gain non mesuré.

## Qualification finale V1

- [ ] **F01** — Conserver un rejeu déterministe pour chaque rapport individuel exploitable et une régression minimisée pour chaque défaut corrigé.

- [ ] **F02** — Couvrir déterminisme, diagonales, descentes, escaliers, chunks, coutures, LOD, révisions, actions et destinations mobiles de l’agent unique.

- [ ] **F03** — Les tests vérifient qualité du chemin et exécution, pas seulement `SUCCESS` : sortie de corridor, boucles, demi-tours, actions, vitesse et progression.

- [ ] **F04** — Sur le commit V1 final applicable, qualifier les suites natives V1 complète/minimale Windows/Linux et les contrats C/ABI/Java, après retrait des suites collectives obsolètes.

- [ ] **F05** — Sur le périmètre V1 final, qualifier format, lint, documentation, frontières et contrôles mémoire/concurrence appropriés ; aucun passage ancien ne remplace cet audit.

- [ ] **F06** — Réactiver et qualifier les gates CI V1 quand le quota le permet ; distinguer impossibilité d’exécution et échec du code.

- [ ] **F07** — Supprimer les chemins remplacés et les dossiers/packages vides ; fermer uniquement les dettes individuelles prouvées résolues et expliciter les limites restantes.

- [ ] **F08** — Committer et pousser les lots validés séparément ; vérifier l’état Git final et exclure sorties temporaires, SDK dupliqués et modifications utilisateur étrangères.

- [ ] **F09** — Auditer la V1 exigence par exigence avant clôture ; aucune revendication non mesurée de perfection ou de supériorité sur Mercuna/Nav3D.

## Règles de clôture

Une case est cochée seulement avec une preuve retenue couvrant son périmètre.
Une suppression de fonctionnalité n’est pas une correction de ses anciens cas.
Les refus physiques, numériques et de budget individuels restent explicites.
Le compteur change après une qualification, pas après un diagnostic ou un commit.

Pendant le développement, lancer uniquement les scopes et régressions directs
du composant modifié avec `tools/test/development.py`. La qualification finale
V1 est distincte des passages ciblés. Garder les sorties bornées et retirer les
scratchs clos après vérification, selon [le cycle disque](docs/storage_lifecycle.md).
Travailler seul sur main, commits cohérents et pushes réguliers ; ne pas inclure
les modifications utilisateur étrangères. Voir [AGENTS.md](AGENTS.md).
