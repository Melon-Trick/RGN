# Studio : producteurs réels de publication réservée et modèle

KIN-001 / ARCH-001 / REG-002, base `578748f4`, 28 octobre 2026.

Les deux consommateurs Runner ciblés du garde de métadonnées sont vérifiés
sur leurs parcours conservés. Les assertions ajoutées inspectent l'observation
complète et le repère publiés après chaque pas accepté, pendant les actions
également. Le consommateur véhicule contrôle aussi le payload modèle/contrôle
natif ; ses mesures de vitesse/accélération/jerk ordinaires restent inchangées.
Aucun comportement, budget, défaut ou propriétaire de production n'est modifié.

La composition garde les propriétaires existants : intentions de scène, candidats
natifs, certificats de support et balayages, admission des métadonnées, puis
publication Runner. Une observation conforme n'est pas un certificat de contact.
Les tests n'installent aucune deuxième autorité ni chemin parallèle d'exécution.

## Cinq catégories

- Réservations cinématiques : deux cartes, aller/retour, actions guidées et sauts,
  marche et attentes de départ ; arrivées et acquittements réellement exécutés.
- Freinage/reprise : 12 cas avec maintien de huit ticks au repos puis récupération
  explicitement demandée ; les 12 autres gardent leur récupération en action.
- Composition : 12 cas avec formation et huit cas à deux acteurs, dont les
  croisements imposent une attente réservée. Les prévisions isolées restent
  comparées exactement aux poses/vitesses exécutées ; 16 remplacements de trafic
  composite par OS sont conservés.
- Véhicule réservé : quatre parcours complets, deux cartes/deux sens, exécuteur
  d'action modèle et récupération au milieu d'une action.
- Véhicule avec trafic : quatre parcours complets sans réservations, mêmes cartes
  et directions ; prévisions individuelles réellement comparées par Studio.

Les trois premières catégories sont des axes des mêmes 24 parcours, pas des
totaux à additionner. Avec les huit parcours modèle : **32 parcours complets par
OS**. Les 24 parcours réservés produisent 32 arrivées d'acteurs et 80 actions
acquittées ; les huit modèles exécutent 16 actions supplémentaires par OS.
31 556 observations réservées et 6 220 observations modèle Windows/6 216 Linux
sont contrôlées. Ce sont des inspections après pas acceptés, pas un compteur de
contacts ou de frames uniques. Les limites dynamiques du test modèle ne couvrent
toujours que les pas ordinaires ; aucun jerk d'action n'est ainsi certifié.

Les deux parcours parkour inversés du modèle conservent une différence entre OS :
1 028 observations sous Windows, 1 026 sous Linux, pour réservations comme trafic.
Chaque côté arrive sous ses limites originales. Aucun alignement forcé des traces,
relâchement de seuil ou identité universelle entre plateformes n'est annoncé.

La comparaison historique sélectionne explicitement les faits de navigation :
publication/temps simulé/statuts, routes, corridors, courbes, guides d'action,
traces, état final, acquittements et mesures corporelles. Les 26 rapports réservés
par OS correspondent exactement aux valeurs sérialisées conservées dans
`studio-action-access-20261028` : 24 rapports terminaux et deux captures initiales.
Les champs CPU et les autres télémétries ne sont pas comparés. La liste des
champs et les 52 empreintes de projections sont conservées ; le vérificateur
relit aussi l'archive de référence, sans nouvelle exécution historique.

Seuls `editor-action-reservations` et `editor-composed-dynamics` sont construits
et exécutés, via `tools/test/development.py`, scopes et chemins explicites.
Les deux unités passent la revue stricte ; les `main` restent à complexité
cognitive 204/129, consignées sous LINT-002/ARCH-001. Le nouveau helper de contrôle
reste sous 25 ; ce lot ne qualifie pas toute l'architecture des fixtures.
Les quatre archives capturées Native/publication Windows/Linux sont identiques
avant/après. Aucun benchmark, Java ou autre test natif/Studio n'est lancé.
Le Memcheck Jolt précédemment incompatible n'est pas relancé ; les preuves mémoire
des deux consommateurs purs du lot précédent restent distinctes.

![Mesures des consommateurs ciblés](metrics.png)

Les rapports gardent `physics=not_simulated` pour les réservations cinématiques,
`physics=motion_models_only` pour les véhicules et `verdict=unverified` partout.
Cela qualifie la production d'observations acceptées, pas les contacts physiques,
les mutations du monde ou les autres gabarits. La case composite KIN-001 et les
autres tickets restent ouverts ; `remaining` reste à 128/222, 94 ouvertes.

Rejeu : scope `studio-publication-producers` avec les chemins des deux sources
de test et un build existant. Les sorties Linux sont écrites sous `/tmp`, via
des liens temporaires aux seules destinations CTest attendues, puis copiées et
comparées par SHA-256 avant retrait des liens et du scratch. Une destination
préexistante fait refuser le wrapper ; aucun rapport utilisateur n'est effacé.
Scratch prévu à 192 Mio maximum, sans SDK supplémentaire. `verify.py
--check-source` contrôle reçus, parcours, observations, archives et comparaison
historique ; les copies générées sont retirées seulement après vérification.
Les 138 fichiers bruts/21 764 778 octets sont conservés dans une archive de
801 336 octets. Le [retrait vérifié](cleanup.json) supprime 134 copies générées,
soit 21 579 842 octets logiques ; les builds configurés et la référence restent.
