# Phases privées du candidat de formation

Qualification du 3 novembre 2026, parent `39404b58d`, sous ARCH-001/LINT-002.
Cette extraction conserve le comportement ; aucun mode, port public, réglage,
algorithme, propriétaire de mouvement ou budget n'est ajouté.

## Responsabilités et composition

`buildMovingFormation` concentrait validation des membres, capture du support,
préparation des layouts, exécution et vérification finale, avec une complexité
cognitive53. Le même propriétaire compose désormais ces phases privées :

| Étape | Contrat et effets autorisés |
| --- | --- |
| `captureMembers` | Valider les membres dans le même ordre, capturer leurs stamps et initialiser les tracks privés avec le stockage de Work. |
| `captureGuide` | Valider chaque frame, mesurer le support et construire les mêmes distances cumulées. |
| `prepareLayouts` | Capturer l'enveloppe, allouer les mêmes targets et appliquer les stratégies de largeur/layout existantes. `selectLayoutWidth` ne modifie aucun layout. |
| Exécuteur sélectionné | Produire et certifier le mouvement avec le contrat `Executor` existant ; ses stratégies restent à leur emplacement. |
| `sealCandidate` | Ajouter le maintien terminal existant, revalider les sources, puis marquer uniquement le candidat privé comme réussi. |

Ces calculs ne publient pas de réservations et n'appliquent aucune physique.
Les emprunts restent sérialisés et bornés à l'appel ; les mêmes exceptions
atteignent le classifieur extérieur. Échec et crédits consommés ne sont pas
réinitialisés par un changement de phase. Admission et autorité d'exécution
gardent leurs propriétaires. Les handlers d'algorithmes ne sont pas remplacés
par de nouveaux dispatchs ou interfaces artificielles.

Les fonctions restent dans le fichier de production existant, sous600 lignes.
Aucun champ, conteneur retenu, allocation ou copie de SDK supplémentaire ; les
vecteurs existants sont retournés par valeur avec leur allocator. L'enveloppe
est une valeur géométrique sans ressource possédée. Les scans de doublons et de
largeur restent quadratiques dans leurs tailles respectives ; aucune optimisation
ni amélioration CPU/RSS n'est revendiquée.

La fixture `supportedPlacement` conserve ses18 variantes, assertions et ordre ;
son corps par variante devient `supportedPlacementCase`. Elle sort ainsi du
constat cognitif32, sans changer les seuils ou supprimer de scénario.

## Validation et limites

La référence réutilise les sorties finales et sources authentifiées du
[lot de progression](../formation-progress-contract-20261103/README.md), sans
reconstruire une référence. Après extraction, **quatre seuls CTests par OS** :
`moving-formation`, `moving-formation-extent`, `engine-moving-formation` et
`moving-formation-api`. Sélection explicite `formation-candidate` dans la
politique conservée, via `tools/test/development.py`, mêmes arbres/outils et un
job par build. Les deux sources sont réellement recompilées sur chaque OS.

**34 lignes de sorties sont exactement identiques par OS**, dont les trente
variantes scalaires dans cinq catégories. Les contrats existants vérifient aussi
passages dans les deux sens, refus atomiques, continuité des guides, distances
rigides, mémoire/annulation, façade Engine et transport C. Aucun nouveau test
recopiant la structure des helpers n'est ajouté.

Les deux sources passent strict et cognitif : les constats53/32 sont résolus,
sans suppression ou relèvement du seuil25. Le vérificateur relit les identités
des sources, commandes, sélection, revues, format, ordre de composition et sorties.
Cette qualification reste celle des quatre contrats ; aucune campagne Lab,
Java/Studio, Recast, CBS, performance ou suite native générale n'est exécutée.
Elle ne rend pas public le port collectif privé Service.

`evidence.tar.xz` conserve référence, sources, commandes/logs, sélection et revues.
`archive.json` authentifie chaque fichier ; `storage.json` décrit le retrait
vérifié du seul scratch possédé, sous un plafond16 MiB. Builds/références restent.

```powershell
python -X utf8 test/benchmarks/reports/formation-candidate-phases-20261103/verify.py
```

Suite : qualifier les frontières publiques et parcours composés manquants, avec
les capacités effectivement disponibles. ARCH-001/LINT-002/PLAN-001 restent
ouverts ; aucun ticket ou case globale fermé par ces deux constats locaux.
