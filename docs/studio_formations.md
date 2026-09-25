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

## Portée actuelle

Le groupe rejoint une disposition finale. Le maintien d'une forme rigide pendant
tout le déplacement, la mesure automatique de la largeur du passage et la
recherche d'une autre affectation après conflit de réservations restent à livrer.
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
