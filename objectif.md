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

- [ ] Rétablir et vérifier les consommateurs historiques avant déplacement. Le test mixte de référence échoue à 2 048 octets pendant la conversion du catalogue. Conserver les limites publiques.
- [ ] Préparer la cible CMake `rgn::dsl` dans `dsl/cpp` au-dessus de `RGN::Kernel`. Vérifier une installation et un consommateur indépendant. Le noyau ne dépend jamais du DSL.
- [ ] Compiler `dsl/java` dans le même artefact. Contrôler clients anciens et recompilés, noms binaires, signatures, propriété et unicité. Déplacer les quatre sources historiques puis retirer leurs anciens chemins. Aucune copie de compatibilité superflue.
- [ ] Raccorder le client court et le client explicite en C++ puis en Java, avec une seule autorité, des limites explicites, la conservation de la première cause et une fermeture qui ne fabrique pas d’arrêt.
- [ ] Comparer les quatre chemins et prouver T01, T02, T04, T05, T11–T15, T29 et T37, avec configurations effectives et cas négatifs. Le choix du domaine, de l’horizon et du pilotage reste indépendant. Une inspection ne consomme aucun ticket.

## Règles à chaque lot

Conserver [les contrats de sélection](dsl/contracts/capabilities/README.md), [la compatibilité](dsl/contracts/compatibility/README.md) et [les mesures](dsl/contracts/diagnostics/README.md). Chaque décision d’architecture ou d’algorithme expose son besoin, les alternatives et compromis et trois références solides. Les résultats validés vont dans `docs/` en anglais. Garder ici la tâche active, cocher uniquement les preuves obtenues et retirer le détail terminé.

Conserver un client minimal et un client expert dans chaque langage. Tester seulement les responsabilités touchées et leurs régressions directes, avec trois à cinq variantes pertinentes. Comparer les mêmes données entre le noyau explicite, le DSL C++, le binding explicite et le DSL Java. Pour les changements d’exécution, profiler avant/après avec les FlameGraphs épinglés et mesurer séparément en Release. Documenter complexité, allocations, budgets, bruit, refus et limites. Nettoyer les artefacts temporaires. Commits et push segmentés. Ne modifier ni Indra ni les autres applications.
