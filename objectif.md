# RGN — refonte du DSL

Suivre les quinze parties de `C:/mnt/data/dsl.md` du 21 décembre 2026, révision de référence `45b97338d`. Empreinte SHA-256 du document `d4739c4b90e6a169e75d488b89fb372833e4769153de77e4c320d66ecb0c119a`. Les exemples C01–C16 et J01–J16 décrivent la cible. Mesurer les capacités disponibles, sans déclarer une promesse implémentée à partir du seul inventaire. Le [bilan Autonomy](docs/evidence/autonomy-status.md) conserve les deux validations terrain non acquises.

## Livraison par tranches

- [x] 0 — [Cartographie](dsl/contracts/operations/README.md) et [48 scénarios](dsl/conformance/scenarios/cases.csv) avec [résultats attendus](dsl/conformance/expected/outcomes.csv). Contrôle structurel des identifiants et photographie des 11 types et 79 membres Java historiques.
- [ ] 1 — Voyage local de bout en bout. Façade native puis Java, mêmes commandes, reçus, preuves et refus.
- [ ] 2 — Expliquer la première divergence, la couverture et les refus sur le calcul original. Diagnostic minimal et coûts de collecte.
- [ ] 3 — Profils, presets, génération, portée, catalogue, extensions et sélection effective des stratégies.
- [ ] 4 — Sol, volume, transferts dirigés et classement natif des destinations métier avec ancrage et révision. Traiter le détour du §66.
- [ ] 5 — Suivi, contrôle, actionneurs, stabilisation, calibration et gardes urgentes.
- [ ] 6 — Streaming, prévision, raccord, réparation et protection. Qualifier les trois axes de sélection des §59–63.
- [ ] 7 — Population, coordination, priorités et permis. Diagnostiquer attente, blocage et équité.
- [ ] 8 — Missions, actions asynchrones et règlements partiels. Réaliser le démonstrateur porte et quai du §58.
- [ ] 9 — Trace portable, première divergence, Studio et CLI. Séparer lecture, vérification, simulation et essai réel.
- [ ] 10 — Migration, installation, compatibilité, documentation compilée, publication et coûts. Aucun paquet vide ou chemin devenu inutile.

## Travail actif — lot 1

La chaîne courte attend un hôte déjà configuré. Elle relie `runtime().host(...)`, `robot(...)`, `travelTo(...).start()` et `tick(frame)` au trajet existant. Une façade qui refait la recherche, la validation physique ou le règlement des reçus violerait le contrat.

- [x] Consommateurs historiques vérifiés, y compris [le catalogue mixte](docs/evidence/dsl-catalogue.md) à 2 048 octets sans changer la limite.
- [x] [Cible CMake et dix-sept essais natifs](docs/evidence/dsl-local.md) sur installation statique indépendante sous Windows.
- [x] [Migration des quatre sources Java](docs/evidence/dsl-local.md) et suppression de l’ancien dossier. JAR Windows identique après déplacement, huit essais de compatibilité et vérification des exemples dans le contrôle documentaire.
- [x] Client court C++ puis Java relié au voyage local synchrone. Les quatre chemins concordent sur 112 effets. Fermeture en mouvement avec reprise du même voyage et règlement confirmé (T15), refus des deux départs déconnectés sur le graphe déclaré (T04).
- [ ] Compléter le client expert avec résolution explicite et première cause.
- [x] [T01, T02 et T05](docs/evidence/dsl-local.md) sur les deux façades. Arrivée sans commande, état initial en vol conservé et reprise après épuisement du premier budget.
- [x] [T11–T14](docs/evidence/dsl-local.md) sur les deux façades. Un reçu perdu, dupliqué ou périmé ne provoque aucune réémission. La reprise manuelle attend la preuve de freinage. T28 reste ouvert pour le diagnostic du stade.
- [x] [T29 et mesures des quatre chemins](docs/evidence/dsl-local-cost.md) avant et après le contrôle d’accès. Dix scénarios du plan prouvés sur 48. Les latences Java restent variables et les 3 888 octets supplémentaires par voyage restent à isoler.
- [ ] Prouver T37, avec configurations effectives et cas négatifs. Le choix du domaine, de l’horizon et du pilotage reste indépendant. Une inspection ne consomme aucun ticket.

## Règles à chaque lot

Conserver [les contrats de sélection](dsl/contracts/capabilities/README.md), [la compatibilité](dsl/contracts/compatibility/README.md) et [les mesures](dsl/contracts/diagnostics/README.md). Chaque décision d’architecture ou d’algorithme expose son besoin, les alternatives et compromis et trois références solides. Les résultats validés vont dans `docs/` en anglais. Garder ici la tâche active, cocher uniquement les preuves obtenues et retirer le détail terminé.

Conserver un client minimal et un client expert dans chaque langage. Tester seulement les responsabilités touchées et leurs régressions directes, avec trois à cinq variantes pertinentes. Comparer les mêmes données entre le noyau explicite, le DSL C++, le binding explicite et le DSL Java. Pour les changements d’exécution, profiler avant/après avec les FlameGraphs épinglés et mesurer séparément en Release. Documenter complexité, allocations, budgets, bruit, refus et limites. Nettoyer les artefacts temporaires. Commits et push segmentés. Ne modifier ni Indra ni les autres applications.
