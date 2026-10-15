# Ground : sous-régions finales réservées

Lot du **15 octobre 2026**, PLAN-001/ARCH-001. Le service de placement est
maintenant natif et partagé : les tests ne réécrivent plus les buts pour le
simuler. **Ground reste partiel** : 40/54 variantes arrivent, 14 sont refusées.

## Contrat et organisation

Le mode public `arrivalSubregions` propose une grille tangente autour des buts
communs à partir des rayons, marges et tolérances de waypoint utilisateur. Les
orientations sont bornées par `maximumRoutes`. L'affectation utilise les positions
observées, avec O(1) de stockage supplémentaire par proposition. Elle ne prouve
ni la capacité optimale d'une région ni l'existence de toutes les approches.

Le port emprunté `ReservationRouteCandidateContext`/`Result` et une table immuable
séparent la génération des candidats de leur préparation. Spatial et placement
ont chacun leur implémentation. La fabrique native de contrôleur adapte la
précision du plan d'exécution ; les réglages publics restent conservés. Chaque
trajet est recalculé par la recherche fine, prévu physiquement, contrôlé par CBS,
puis publié atomiquement. Les frames Engine et le document Studio gardent le but
demandé. L'alias de fonction inutilisé est retiré ; le mode spatial reste utile.

Le slot zéro conserve le trajet original. Deux géométries identiques peuvent
avoir des arrêts physiques différents selon leur précision ; la déduplication
ne supprime plus la proposition de sous-région dans ce cas. Le singleton possède
deux candidats, sans requêtes supplémentaires pour les rotations identiques.
Les entrées non finies sont refusées avant la construction de grille : le test
rouge provoquait SIGFPE et le même objet de harnais est vert sur l'archive finale.

Ground mono-span, repères fixes et verticale commune sont les capacités prises
en charge. Volume/Surface, actions, plans composés ou mobiles sont refusés ;
Studio refuse aussi les modèles et formations incompatibles. La région finale
après projection suit le contrat existant du contrôleur ; une cible hors navmesh
ne devient pas une promesse d'arrivée centrée sur un point non navigable.
Voir le [contrat complet](../../../../docs/arrival_subregions.md).

C++/C/Java/Studio exposent le mode (ABI additive **1.126**, structures de
transport inchangées). Le mode spatial reste le défaut ; aucun réglage, défaut
numérique, budget, seuil ou algorithme Java ajouté. Le baseline numérique164
n'est pas élargi. Aucun code de bibliothèque externe n'est importé.

## Cinq catégories de validation

| Catégorie | Résultat retenu | Portée |
| --- | --- | --- |
| Natif et régressions | 1656 propositions, trois exécutables Linux verts ; singleton et NaN rouge/vert | Échelles, trois verticales, translations, effectifs4/8/16/64, inversion d’ordre, inclusion géométrique, séparation et refus ; exécution Engine1/4, Volume refusé atomiquement |
| Studio | 18 tests sélectionnés, dont19 nouvelles simulations, catalogue historique24/24 | Grille de cas à quatre, singleton, persistance, anciens contrats d’intention et reporting ; desktop compilé, aucune session GUI interactive |
| Corpus et antérieurs | Union **83/83** = sélection81 + complément2 ; aucun skip | Dungeon et Undulating, édition réelle et deux directions, mouvement/replan et anciens consommateurs ; 415 enregistrés, aucune qualification globale ni nouveau108/108 Studio |
| Frontières et livraison CBS | C++/C/Java FFM et publication locale passent ; huit catalogues bornés,192 arrivées | Mode public1.126, paramètres/provenance et refus Volume, layouts conservés ; physique hôte externe non simulée |
| Architecture et coûts | Sept unités Clang strictes, maximum cognitif22 ;21 contrats historiques et21 chronos contrôlés passants ; deux profils CPU | Trois unités mesurées pour les fonctions de la nouvelle famille, aucune désactivation du lint ; charges/baselines et politique temporelle inchangées |

La mesure cognitive signale toutes les fonctions non nulles (seuil de
signalement zéro) ; elle fournit des mesures, sans changer un critère
d’acceptation. Les sept passages stricts emploient le lint du dépôt inchangé.

## Mesures comparées et limites

Les neuf canoniques passent de **0/9** en spatial à **6/9** avec les sous-régions,
avec les mêmes paramètres hors sélection du mode. Sur les 54 variantes du nouveau
mode : **18/18** à quatre, **15/18** à huit et **7/18** à seize. Les 14 refus sont
11 `noPath` et 3 `timedOut` ; 72 audits indépendants de corps balayés passent,
y compris les refus. Un audit sûr d'un groupe arrêté n'est pas une arrivée.
Transformations et permutations varient les résultats d'un catalogue fini ;
aucune progression universelle ou invariance des quotas temporels n'est prouvée.

Les neuf replays spatiaux référence/candidat sont identiques hors temps, sauf
`preparation_bytes` : **+20 octets par participant**, soit +80/+160/+320 octets
pour 4/8/16. Ce coût vient des observations capturées nécessaires au placement.
Les matrices locales historiques négatives, capsules, corps inclinés/mixtes et
offsets de centres hétérogènes et physique hôte ne sont pas requalifiés par cette campagne ; leurs limites restent
ouvertes. Les anciens corpus Recast et consommateurs sélectionnés sont rejoués.

Deux captures `cpu-clock:u`,199Hz,DWARF64K conservent les champs hors temps et
0% de piles inconnues :85 échantillons / 427ms CPU sur le passage à huit,118 / 593ms
sur l’îlot refusé à seize. Résolution courte, attribution indicative : échantillonnage
de trajectoire15,29% propre sur le premier, support terrain `covers`22,03% sur le
second. La grille n’apparaît pas parmi les coûts dominants ; aucun gain CPU n’en
est déduit. [Passage](8-doorway64-identity-forward-flamegraph.svg),
[îlot](16-island64-identity-forward-flamegraph.svg), [identités](profile-results.json).
Les deux flammes et les traces ont été inspectées. Les hotspots texte affichés
ont leurs espaces finaux retirés ; les sorties brutes restent dans l’archive.

Les 21 chronos passent les 8 paires, 1 échauffement, contrôles de référence, plafond
relatif 10% et marge 5ms du framework de régression. `snapshot-cow` passe ce lot
(103,43→100,07ms) ; son ancien résultat inconclusif reste inchangé dans le rapport
précédent. Ces mesures établissent une non-régression dans ce périmètre, sans
qualification temporelle globale et sans gain de vitesse du nouveau mode revendiqué.
[Mesures et verdicts complets](benchmark-timing-summary.json).

## Essais exclus et provenance

Les premières expériences de waypoint d'approche dans un corridor ancien
(1/9), puis de cibles privées Studio (6/9), ne sont pas intégrées. Le premier
refus du singleton est retenu : la géométrie seule cachait la précision d'arrêt.
L'entrée NaN reproduit ensuite SIGFPE avant sa validation. Les sorties de lint
refusées et leur correction sont conservées sans désactivation des contrôles.

Le premier lancement Windows privé sans les DLL dans PATH et le premier Linux
avec une archive de lecture des scènes ancienne sont des erreurs de harnais,
sans qualification de navigation. Une qualification159 interrompue lors de la
revue n'est pas annoncée passée. Une reprise81 interrompue avant JUnit ne reçoit
aucun crédit ; seuls le passage final81 et le complément2 ont leurs rapports verts. La recette Linux finale reconstruit les
consommateurs concernés des archives native et Studio, à partir d'entrées
épinglées et de la fermeture des dépendances Ninja ; les binaires de référence
sont conservés. Les changements d'includes ont modifié certains objets : aucune
égalité binaire n'est revendiquée, la qualification finale utilise ces sources.

La distinction entre affectation terminale et recherche CBS est aussi visible
chez les auteurs de [libMultiRobotPlanning CBS-TA](https://github.com/whoenig/libMultiRobotPlanning/blob/main/example/cbs_ta.cpp).
La [sécurité persistante au but](https://w9-pathfinding.readthedocs.io/stable/mapf/SpaceTimeAStar.html)
éclaire la nécessité de contrôler le repos ; ces références ne prouvent pas les
garanties de notre exécution physique continue.

## Suite

Enrichir les approches natives dans les cas `noPath`, puis coordonner l'ordre
d'accès et les flux. Le profilage doit départager coût de préparation et recherche
CBS avant une optimisation. Conserver les budgets utilisateur et les refus
explicites. PLAN-001 et ARCH-001 restent partiels ; les huit grands optimums exacts
CBS ne sont pas rouverts et ne sont pas annoncés résolus.

## Rejeu et preuves

```powershell
python tools/test/development.py --scope arrival-subregions --build build/Windows/editor --configuration Release --jobs 2 --publication
```

Les recettes des comparatifs étendus, identités, JUnit, rapports natifs, sources
et erreurs initiales sont dans les archives. Les rapports WSL sont produits sous
`/tmp`, copiés une fois complets. [Résumé](summary.json), [comparaisons](comparison.json),
[mesures](benchmark-timing-summary.json), [manifeste](manifest.json).

![Passage à quatre](doorway4.png)
![Passage à seize](doorway16.png)

Axes identiques par comparaison. Traits : trajectoires mesurées ; disques : corps
finaux ; tirets : régions demandées. Turquoise : arrivé,rouge : refus/échec,ambre :
non terminé. Référence spatiale sur1ff41bdf et candidat sous-régions, CBS borné
facteur1,25 à1s/64Mio, autres paramètres identiques. Les durées affichées sont
simulées ; une référence refusée à0s n’a pas exécuté ses trajets.
