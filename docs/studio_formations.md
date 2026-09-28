# Formations dans Studio

Dans **Chronologie → Formation du groupe**, activer **Rejoindre les places**,
choisir une ligne, colonne, grille, un chevron, cercle ou des places libres,
puis reconstruire la navigation. L'origine, la rotation, l'espacement, la largeur
disponible, les marges et quotas sont enregistrés avec la scène.

La reconstruction utilise le worker de `SceneJob`. Le même `Runner` sert au
GUI, aux rapports et aux tests headless. Les agents actifs en trajet simple
participent ; les agents immobiles gardent leur occupation dans les réservations.
Les agents désactivés sont exclus. Les réglages corporels, vitesses et capacités
restent individuels.

Le générateur natif produit les places, puis Studio calcule chaque paire
agent–place avec le provider du domaine et le contrôleur réels. La durée inclut
l'arrêt et le maintien de l'occupation finale. Les paires inaccessibles sont
interdites dans la matrice de coûts. L'affectation native est suivie de l'admission
des horaires physiques du groupe. Une place ne devient pas accessible simplement
parce que le provider a projeté sa destination ailleurs.

**Reprendre / recaler** conserve les observations et la place précédente, puis
recalcule l'affectation avec le coût de changement configuré. Un refus de cette
reprise garde le runner précédent. Le calque Programme montre les destinations
attribuées ; la chronologie garde les trajets et réservations exécutés.

Le rapport JSON contient `formation.program`, les places, les affectations,
le temps de calcul, le nombre d'évaluations et la matrice `costs_seconds`.
Ses lignes suivent `cost_agent_ids`, ses colonnes `targets`. Une valeur `null`
représente une paire interdite. `failed_agent`, `failed_slot` et `forecast_steps`
identifient un refus pendant l'évaluation ; ils sont nuls après l'affectation.

## API partagée

La génération géométrique est disponible séparément pour les consommateurs qui
doivent calculer leurs coûts sur le terrain. Elle réutilise les mêmes stratégies
que l'affectation native et ne certifie pas l'accessibilité des places.

```cpp
auto layout = generateFormationLayout(
    8, 0.4F, frame,
    NavigationFormationSettings{}.layout(NavigationFormationShape::grid)
        .gridColumns(2).separation(2).passageWidth(5));
```

```java
var layout = api.formationLayout(8, 0.4f, frame,
    setup -> setup.shape(FormationShape.GRID).columns(2).spacing(2).corridorWidth(5));
```

Le C expose `bts_navigation_formation_layout` et `BtsFormationLayoutInfo`, ajoutés
en ABI **1.90**. Le buffer doit pouvoir recevoir toutes les places demandées ;
aucun résultat partiel n'est publié lors d'un refus. Java renvoie une liste
immuable. Les places personnalisées sont fournies par l'hôte, sans génération.

## Affectations alternatives — ABI 1.114

**Affectations candidates** borne le nombre de choix, premier choix inclus
(défaut : 32 ; `1` conserve un seul choix). Engine et Studio essaient le suivant
si l'admission rencontre un agent bloquant, y compris lorsque le quota de délais
est épuisé. Les réservations et destinations actives ne changent qu'après
admission complète. Aucun agent n'est déplacé pour rendre une place disponible.

Le module natif `formation/alternatives.cpp` partitionne l'espace des
affectations selon [Murty](https://pubsonline.informs.org/doi/10.1287/opre.16.3.682),
puis réutilise le matcher hongrois existant. Les sous-problèmes sont disjoints ;
les candidats sortent par coût croissant, pénalité de changement comprise.
Le premier choix conserve le calcul existant ; les autres partitions ne sont
construites qu'à la demande. Les limites d'évaluations, d'annulation et de délai
couvrent toute la séquence. Le quota d'affectations épuisé renvoie
`budgetExceeded`, pas une preuve d'absence de solution.

```cpp
auto settings = NavigationFormationSettings{}.assignments(16).evaluations(1000000);
// Fournir settings à engine.navigateFormation(...), ou à NavigationFormation.
// Après execute(), next() expose le candidat suivant dans result().
```

```java
try (var job = sdk.formation(s -> s.maximumAssignments(16).maximumEvaluations(1000000))) {
    // Ajouter agents, places et coûts avant execute(0).
    // job.next() renvoie les diagnostics ; job.result() copie l'affectation native.
}
```

Le C ajoute `BtsFormationSettings.maximum_assignments` et
`bts_navigation_formation_next`. Le préfixe historique de 72 octets reste accepté
avec un seul choix, comme l'ancien constructeur Java à neuf arguments. Les
préfixes tronqués dans le nouveau champ sont refusés. Une itération autonome
fournit des places : l'hôte doit encore les admettre physiquement.

Les coûts sont ceux des trajets fins évalués, avant leur ordonnancement. Le
premier candidat admis n'est donc pas une preuve d'optimalité de la durée totale
de groupe. Cette énumération ne remplace pas CBS, ne crée pas d'autres trajets
vers une même place et reste bornée en travail, pas en RSS global.

## Portée actuelle

Le groupe rejoint une disposition finale. Le maintien d'une forme rigide pendant
tout le déplacement et la mesure automatique de la largeur du passage restent à livrer.
La matrice Studio est calculée en série dans le worker. Les actions utilisent la
même capture `ActionSession` que leurs réservations : marche, saut, chute,
échelle et escalade suivent les capacités de chaque agent. Les programmes
répétés ne sont pas admis dans cette opération. Les modèles physiques utilisent
le [même pilote](driven_motion.md) pour la matrice, la prévision et l’exécution,
avec leur état complet et un parking explicite. Ces limites
restent suivies sous PLAN-001.

Les formations avec actions sont vérifiées sur le dock et le parkour, aller/retour,
avec deux agents dans le parkour. Le groupe peut recaler ses horaires pendant une
action ; une reconstruction géométrique attend sa réception. La combinaison
modèle dynamique/action n'est pas encore admise sur un même agent.

Les tests `beyond-the-stars.editor-formations`, `formation-api`, `pathfinding`,
`ground-path-support` et `movement-controller` couvrent les consommateurs et les
défauts révélés pendant cette intégration. Le rendu des rapports est reproductible
avec `tools/visualization/render_studio_formations.py`.
