# État des tickets

Mis à jour le **14 septembre 2026**. Synthèse des 10 tickets actifs identifiés dans
[debt.md](debt.md), selon [convention.md](convention.md). Les tickets clos sont
retirés du suivi actif ; Git conserve leur historique. Les rapports détaillent
les configurations et limites ; les chiffres d'une clôture sont ceux de son lot.
La dernière campagne globale validée est celle de `a69ea794` : 87 tests par version
en complet, 66 en minimal, 21/17 benchmarks, 31 tests du framework Windows/WSL,
29 variantes streaming et 20 scénarios de catalogues.

## Suite prioritaire

1. **STREAM-001 / REG-002** : caractériser le nouveau refus streaming à binaire inchangé (343,478 ms pour 320 ms) ; les catalogues passent maintenant avec leurs contrôles dédiés ;
   examiner ensuite les six succès supplémentaires et 49 différences d'actions du corpus.
2. **LINT-002** : traiter les 21 diagnostics restants sans masquer les défauts.
3. **SEM-001** : définir puis implémenter les identités sémantiques extensibles.

## Tickets actifs

| Ticket | Type | Statut | Acquis | Prochaine action / limite | Preuve |
| --- | --- | --- | --- | --- | --- |
| [STREAM-001](debt.md#stream-001) | bug | Partiel | Contrat des sept variantes et construction propre réparés ; lot d'estimations : 87 tests par version, 21 benchmarks contrôlés et 29 routes conformes ; 110 551 allocations évitées, streaming −3,56 % sur huit paires | Nouvelle campagne refusée sur le contrat streaming à binaire inchangé (343,478 ms / 320 ms) ; 6 extras et 49 différences d'actions à examiner ; `.btscase` absent | [Dernier refus](test/benchmarks/reports/catalog-controls-20260914/README.md), [estimations](test/benchmarks/reports/ground-estimates-20260914/README.md) |
| [LINT-002](debt.md#lint-002) | qualité | Ouvert | 254/270 unités passent ; 21 diagnostics sur 16 unités restent | Traiter les diagnostics, conserver les contrats des fixtures et refaire le scan global | [Dernier état](test/benchmarks/reports/morton-lut/README.md) |
| [REG-002](debt.md#reg-002) | validation | Partiel | Contrôles partagés du moteur et des catalogues ; 20 scénarios conformes sur 52 exécutions, 36 tests Windows/WSL ; tous les refus conservés | Caractériser la variation interne streaming et l'environnement après 343,478 ms / 320 ms à binaire inchangé ; cause système non établie, aucun seuil changé | [Contrôles des catalogues et dernier refus](test/benchmarks/reports/catalog-controls-20260914/README.md), [calibration](test/benchmarks/reports/timing-controls/README.md) |
| [SEM-001](debt.md#sem-001) | architecture | Ouvert | Contrat fermé et critères de remplacement identifiés | Identités extensibles, composition déterministe, migration C++/C/Java, coût sans allocation par expansion | [Diagnostic et critères](debt.md#sem-001) |
| [ARCH-001](debt.md#arch-001) | architecture | Partiel | Graphe de recherche déplacé dans Planning ; dépendance Motion → Providers retirée | Auditer les propriétaires réels et les couplages restants, au-delà des noms de dossiers | [Découpage et limites](debt.md#arch-001) |
| [KIN-001](debt.md#kin-001) | validation | Partiel | Couverture des arcs, rails guidés C/Java et contact d'atterrissage renforcés | Support physique, gabarits non sphériques, mutations après publication et exécution réelle | [Contrats et lacunes](debt.md#kin-001) |
| [PUB-001](debt.md#pub-001) | bug | Partiel | Rollback Ground, diagnostic Engine/C/Java et plusieurs transactions Volume vérifiés | Admission mémoire transversale, scratch et chevauchement des générations encore à couvrir | [Lots de publication](debt.md#pub-001), [actions mémoire](remaining.md#6-budget-mémoire-transversal-et-low-memory) |
| [SURF-001](debt.md#surf-001) | fonctionnalité | Ouvert | Chemin intrinsèque et admission du scratch disponibles | Définir le contrat corporel, accepter les rayons positifs, fournir une contrainte retenue et valider plis/bords/trous | [Critères](debt.md#surf-001) |
| [MC-001](debt.md#mc-001) | validation | Partiel | Facing natif, preview, replay et preuves Engine raccordés | Parcours physiques sur la version actuelle avec entrées ordinaires ; confort et fidélité visuelle en jeu à constater | [Acquis et essais manquants](debt.md#mc-001) |
| [TOOL-001](debt.md#tool-001) | outillage | Ouvert | Fork local intégré ; limites reproduites | Résolution C++ heuristique et disponibilité de l'index MCP à corriger ; confirmer les relations par les sources | [Reproduction](debt.md#tool-001) |

## Lecture et entretien

Les actions sans identifiant restent dans [remaining.md](remaining.md) : budget
mémoire global, matrice ABI, objectifs p95/p99 et essais produit, notamment.
Ce tableau ne transforme pas ces obligations en tickets clos et n'est pas une
mesure de maturité. Actualiser la ligne du ticket à chaque lot, conserver les
preuves antérieures et indiquer précisément ce qui reste à démontrer.
