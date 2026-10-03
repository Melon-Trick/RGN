# Tickets actifs

État du **3 octobre 2026** ; migration RGN, suivi physique et consommation des
conflits Studio [qualifiés dans leurs périmètres](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
**11 tickets actifs ; aucun clos par ces lots.**
Priorité : PLAN-001, un chantier à la fois ; ARCH-001 s'applique à chaque lot.
[Passation](docs/HANDOFF.md) · [Actions](remaining.md) · [Diagnostics](debt.md).

| Ticket | Type | Statut | Acquis | Prochaine action / limite | Preuve |
| --- | --- | --- | --- | --- | --- |
| [ARCH-001](debt.md#arch-001) | architecture | Partiel | Sélection CBS sous contrat, moteur 39 → 22 ; temps, sortie, extrémités, occupation/diagnostics et capacité retenue séparés ; préparation 125 → 62 | Poursuivre indices/paires/admission (A11), puis audit transversal ; aucune conformité globale démontrée | [Capacité](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md), [occupation](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md), [audit](docs/architecture_review_findings.md) |
| [EDIT-001](debt.md#edit-001) | fonctionnalité | Partiel | GUI/headless communs ; retry des affectations catalogue corrigé ; 12 nouvelles scènes coordonnées / 36 arrivées et catalogue 24/24 Linux | Graphe fin des grands volumes refusé au quota ; contacts, transitions marche/vol, streaming, imports/annulation, sauvegarde intermittente, qualification GUI globale/macOS | [Cartes et limites](test/benchmarks/reports/studio-coordination-maps-20261003/README.md), [diagnostic](debt.md#edit-001) |
| [STREAM-001](debt.md#stream-001) | bug | Partiel | 88 tests fonctionnels ; campagne globale du 14 septembre acceptée ; 1 536 comparaisons ; endpoints exacts préservés | Endpoints exacts corrigés ; audit strict refusé sur 2 110 points : plages de jonction et arrondis à examiner ; six extras, 49 écarts d’actions et campagne temporelle encore ouverts | [Audit et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md), [estimations](test/benchmarks/reports/ground-estimates-20260914/README.md) |
| [LINT-002](debt.md#lint-002) | qualité | Ouvert | Refus ciblés GCC/Clang corrigés ; règle des imports Java appliquée et contrôlée | Requalifier et traiter 21 diagnostics sur 16 unités du scan du 11 septembre ; pas de scan global actuel certifié | [Imports Java](test/benchmarks/reports/java-import-style-20261002/README.md), [référence datée](test/benchmarks/reports/morton-lut/README.md) |
| [REG-002](debt.md#reg-002) | validation | Partiel | Garde décimal exact des ressources, 142 tests d'outillage exécutés et 52 logs CBS rejoués ; comparatifs CBS contrôlés ; Studio 6/6 avec Volume isolé | Timeout initial 240,02 s (5/6), référence antérieure 369/373 et streaming 363,485 ms > 320 conservés ; horloges et multiplateforme ouverts | [Précision du garde](test/benchmarks/reports/resource-integer-guard-20261003/README.md), [isolation Studio](test/benchmarks/reports/studio-volume-isolation-20261003/README.md), [protocole](tools/test/NATIVE_REGRESSION.md) |
| [SEM-001](debt.md#sem-001) | architecture | Ouvert | Contrat fermé et critères de remplacement identifiés | Identités extensibles, composition déterministe, migration C++/C/Java, coût sans allocation par expansion | [Diagnostic et critères](debt.md#sem-001) |
| [PLAN-001](debt.md#plan-001) | fonctionnalité | Partiel | Quatre chantiers intégrés dans leurs périmètres ; contrats CBS de sélection/sortie/occupation et valeur de capacité séparés, 17/17 avec Recast et 35/35 avec Java ; cartes Studio coordonnées acquises | Préparation CBS A11, catalogues 24 au budget selon critères documentés, neuf blocages Ground, fluidité/modèles mixtes, charges/mémoire, gain/portabilité GPU ; résidence/carving distincts | [Capacité CBS](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md), [sources/critères](docs/cbs_scalability.md), [CBS 24](test/benchmarks/reports/cbs-occupancy-20261002/README.md), [actions](remaining.md#planification-avancee) |
| [KIN-001](debt.md#kin-001) | validation | Partiel | 12 compositions C++/C/Java/éditeur ; prévision et projection partagées ; escalier 4/4, extension 9/9 et deux corpus Recast au quota validés | Continuité de l'élan, réception/contact, gabarits non sphériques, mutations et fluidité sous avoidance | [Projection et replays](test/benchmarks/reports/motion-continuous-projection-20261002/README.md), [contrats et lacunes](debt.md#kin-001) |
| [PUB-001](debt.md#pub-001) | bug | Partiel | Rollback Ground, diagnostic Engine/C/Java, transactions Volume et remplacements streaming Volume/Surface vérifiés | Admission mémoire transversale, scratch et chevauchement des générations encore à couvrir | [Lots de publication](debt.md#pub-001), [actions mémoire](remaining.md#6-budget-mémoire-transversal-et-low-memory) |
| [SURF-001](debt.md#surf-001) | fonctionnalité | Ouvert | Chemin intrinsèque et admission du scratch disponibles | Définir le contrat corporel, accepter les rayons positifs, fournir une contrainte retenue et valider plis/bords/trous | [Critères](debt.md#surf-001) |
| [TOOL-001](debt.md#tool-001) | outillage | Ouvert | Fork local intégré ; limites reproduites | Résolution C++ heuristique et disponibilité de l'index MCP à corriger ; confirmer les relations par les sources | [Reproduction](debt.md#tool-001) |

## Entretien

Modifier la ligne existante et le diagnostic propriétaire à chaque lot validé.
Ne pas ajouter de chronique en tête ou en queue. Les rapports versionnés portent
les mesures détaillées et l'historique Git les anciens statuts. Les valeurs de
tests sont datées et limitées à leur périmètre, jamais un indicateur global de
maturité. Retirer les tickets clos avec leurs preuves selon [convention.md](convention.md).
