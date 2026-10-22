# Raffinement des points de passage dans le corridor Ground retenu

Lot du 22 octobre 2026, parent `4dcd3886`, PLAN-001/ARCH-001 partiels.
**108/212 actions cochées, 104 ouvertes, 11 tickets actifs et neuf grands Ground
ouverts.** Aucun budget, défaut, rayon ou marge augmenté ; aucune arrivée
supplémentaire revendiquée sur les grands groupes.

## Correctif et contrat

Le routage retenu refusait un segment direct interdit par la politique, même
quand cette politique fournissait des propositions de détour consommables par
le provider direct. La matérialisation Ground réutilise désormais le même
`planWaypointRoute`, après un refus géométrique identifié par un reçu local
typé. Elle ne compare pas les messages d'erreur et ne réévalue pas le filtre
simplement pour diagnostiquer sa décision.

Chaque sous-requête emprunte une portion contiguë du **corridor dirigé déjà
capturé et choisi**, avec ses portails certifiés et leurs coûts. Aucun nouveau
solveur, quota d'expansion, backend ou fallback provider n'est introduit.
Les propositions hors des portions représentées refusent ; ce raffinement fini
ne cherche pas une autre topologie. Le noyau partagé conserve ses limites
totales de points/cellules, l'admission de la mémoire des compositions et les
contrôles coopératifs. Le propriétaire retenu revalide encore la génération
avant de rendre le résultat. Un refus ne publie aucun préfixe.

Pour N nœuds du corridor et K propositions finies : jusqu'à 3K recherches de
portions/réductions de coût O(N), métadonnées empruntées O(1). Projection,
matérialisation, callbacks et allocations natives gardent leurs propres coûts ;
la composition commune conserve O(P+G) de stockage intermédiaire pour P points
et G données de géométrie. Les expansions du graphe initial ne sont pas
recomptées par sous-requête. Cette réparation fonctionnelle n'est pas une
revendication de gain CPU.

La correction reste dans l'adaptateur Ground et son contrat de coût, derrière
les interfaces existantes. Aucun algorithme Java, nouvelle identité de mode,
réglage caché, table de dispatch ou ABI publique n'est ajouté. Le test du graphe
déclare son accès au contrat privé de propositions ; les bindings consomment
les mêmes stratégies natives.

## Cinq catégories de validation

1. **Régression avant/après.** Le nouveau test échoue avec le SDK complet gelé,
   puis passe après correction. 96 combinaisons : trois échelles, quatre
   orientations, deux sens, LPA*/D* Lite et route/champ. Tous les segments
   composés respectent le filtre fermé. Douze cas supplémentaires exercent
   les portions d'un corridor sur un graphe divisé, dont des portails non vides.
   La reproduction d'origine utilisant `ReservationSpatialExclusion` passe
   également ses douze variantes, sans changement de ses entrées.
2. **Refus, contrôles et mémoire.** Cellules totales bornées, annulation et
   exception pendant un sous-trajet, réutilisation après refus, remplacement
   de génération en callback et libération du propriétaire partagé. Zéro
   publication partielle. Le client extrait de ces tests passe sous Valgrind :
   **63 851 allocations/libérations, 93 075 366 octets alloués cumulés, zéro
   erreur et zéro fuite**. Il n'exécute pas la physique Studio/Jolt. Ces octets
   cumulés ne sont ni un pic retenu ni une borne RSS transversale.
3. **Contrats et frontières.** Retour incrémental final **25/25 Windows**,
   **36/36 Linux** avec les consommateurs headless, Java/FFM et publication
   Maven locale sur les deux plateformes. Les sept contrats Studio Windows
   complémentaires passent et le desktop est construit ; pas de session GUI
   interactive qualifiée. Les corpus Recast dungeon/undulating avant/après
   édition et dans les deux sens restent dans les contrats incrémentaux.
   Les trois unités modifiées passent compilation Clang stricte et tidy.
   Les erreurs initiales de fixture/include/type, la revue rouge et la
   compilation Linux interrompue pour l'erreur de fixture déjà confirmée sont
   conservées, sans règle supprimée ni seuil relevé.
4. **Consommateurs réels et historiques.** Neuf paires de rapports complets
   gardent tous leurs faits hors CPU, y compris les refus à zéro pas et les
   terminaux historiques 61/23/25 sur 64. Les trois catalogues de démarrage
   explicitement autorisés passent maintenant le routage des alternatives,
   puis refusent le quota commun de points avant toute publication : tableau
   ci-dessous. Aucun grand refus n'est transformé en arrivée.
5. **Non-régression et preuve visuelle.** Les 21 clients protégés sont recompilés contre les SDK complets :
   18 binaires liés identiques et trois workloads Ground remesurés, avec
   contrôles de référence verts et faits/ressources préservés. Les 42 contrats
   absolus passent ; aucune source de benchmark, baseline ou seuil modifié.
   Médianes référence → candidat : Ground 197,22 → 195,60 ms, streaming
   359,61 → 355,31 ms, scénarios 15,81 → 15,66 ms. Non-régression seulement,
   aucun gain CPU robuste revendiqué.
   Le rendu commun consomme les points réellement exportés par les requêtes
   natives ; l'image est inspectée. Aucun lissage ou calcul de navigation en
   Python, aucune exécution physique déduite de ces courbes.

## Catalogues réels : le prochain plafond reste visible

Même configuration explicite que le lot précédent : CBS borné facteur 1,25,
départ différé autorisé, exécuteur exclusif avec workspace de 2 Mio, plafonds
sources conservés. Les scènes historiques et leurs permissions restent intactes.
Les points de toutes les options préparées partagent un plafond de **65 536**.

| Ordre | Avant : requêtes / routes retenues | Après : requêtes / routes retenues | Refus après correction |
| --- | ---: | ---: | --- |
| forward | 256 / 64 | 80 / 79 | budget de prévision/points |
| reverse | 256 / 64 | 87 / 86 | budget de prévision/points |
| shuffle-19 | 256 / 64 | 85 / 84 | budget de prévision/points |

Les comptes de routes comprennent des alternatives et **ne signifient pas
autant d'acteurs complètement préparés**. La préparation actuelle parcourt
plusieurs options d'un acteur avant le suivant ; une demande d'alternative peut
donc consommer la capacité nécessaire aux bases restantes. Les trois retours
sont `budgetExceeded`, zéro nœud CBS admis, zéro frame réservée appliquée.
Le prochain travail porte sur la préparation complète du groupe et l'admission
des alternatives sous ces plafonds communs, avec visibilité des refus et sans
remboursement ou relance implicite. Ne pas relever le plafond ni réintroduire
l'essai d'enveloppe d'avoidance rejeté.

## Géométrie native observée

![Provider direct et corridor retenu](waypoint-paths.png)

Orange : provider direct ; bleu : corridor retenu, traces superposées ; points :
extrémités des requêtes. Le carré fermé [-1,1]² de la capture est interdit par
la politique ; le détour reste à l'extérieur. Longueurs des polylignes calculées
dans le client natif, mêmes axes et échelles dans les vues XY/3D. Données
Windows GCC 13 Release ; ce sont des routes géométriques, pas des trajectoires
physiquement exécutées.

## Provenance, limites et rejeu

Les SDK complets et le rapporteur de référence sont gelés dans
`build/retained-waypoint-refinement-20261022/reference`, avec leurs hashes dans
`reference.json`. Ils proviennent du code natif de `2fe5eb56`, resté inchangé
dans `4dcd3886` ; aucune substitution d'objet d'algorithme. Les déclarations
publiques sont inchangées. Les bibliothèques/exécutables restent des entrées
locales ; commandes, résultats, sources de sondes et snapshots qualifiés sont
dans `evidence.zip`, contrôlés par `manifest.json` et `verify.py`.

Les passages ciblés ne qualifient pas tous les consommateurs, les autres
domaines ou de nouvelles variantes GPU. Les propositions hors corridor choisi,
la préparation complète des grands catalogues et la progression collective
restent des limites distinctes. Les huit grands optima exacts restent hors du
périmètre de clôture opérationnelle accepté.

```powershell
python test/benchmarks/reports/retained-waypoint-refinement-20261022/verify.py --current
python tools/test/development.py --scope incremental --publication --build build/Windows/editor --jobs 2
```

Sous Linux, ajouter `--scope studio-movement-preparation-headless` dans l'arbre
`build/Linux/editor-headless` configuré. Le rapport final conserve la composition
exacte et les résultats ; les scripts de campagne sous `evidence/` conservent
les commandes de revue, mémoire, historiques, catalogues et benchmarks. Le
rendu utilise `tools/visualization/render_trajectory_comparison.py` avec le CSV
de points natifs conservé. Aucun nouveau gain CPU ou flamegraph revendiqué.

L'observation du build Linux a aussi identifié 237 globulations récursives
surveillées par CMake. Le premier build a pris 693 s, le build final 96 s : ces
durées ne constituent pas à elles seules une attribution ni un gain robuste.
La simplification de cet inventaire sera mesurée et validée dans un lot séparé,
en conservant les gardes d'architecture et la détection des nouveaux fichiers.
