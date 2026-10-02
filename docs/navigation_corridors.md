# Corridors de requête communs

`Path::topology` contient des `NavigationCorridorSpan`. Chaque plage retient une
vue de cellules et un snapshot immuable, indépendant de la durée de vie du provider.
Ground, Surface et Volume utilisent ce contrat, leurs pages C et leur propriétaire
Java `NavigationCorridor`.

| Provider | Géométrie | Cellules retenues |
| --- | --- | --- |
| Ground | `surface` | Polygones sélectionnés et triangles détaillés ; transitions explicites |
| Surface | `surface` | Triangles sélectionnés dans le graphe intrinsèque |
| Volume / Flight | `volume` | Voxels libres traversés par le trajet déjà calculé, sans nouvelle recherche |

Les faces d'un volume délimitent l'espace libre ; elles ne sont pas un sol sur
lequel marcher. Le constructeur de contrainte Ground les refuse. La collision
d'un corps reste vérifiée par la contrainte du domaine, pas par l'affichage.

## Configuration

```cpp
QueryOptions options;
options.postProcessing.corridor(4096);
auto route = provider.findPath(start, goal, options);
// Même raccourci dans le callback QuerySetup : setup.corridor(4096).
```

```java
var query = PathQuery.between(start, goal, setup -> setup.corridor(4096));
try (var path = volume.findPath(query); var corridor = path.corridor(0)) {
    var kind = corridor.info().geometry(); // SURFACE ou VOLUME
    var cells = corridor.cells(0, 1);      // lecture bornée
}
```

Importer `PathQuery` dans l'exemple Java. La politique immuable complète expose
`PostProcessPolicy.maximumCorridorCells`; son ancien constructeur reste disponible.
En C, renseigner `RgnNavigationPathQuery.maximum_corridor_cells`.

Java expose aussi `QueryableNavigation`, implémenté par `NavigationVolume`,
`GroundNavigation` et `NavigationSnapshot`. Un même appel
`source.findPath(start, goal, setup -> setup.corridor(4096))` fonctionne avec ces
sources ; le chemin retourné doit être fermé. Leur marshalling et celui des
requêtes Engine utilisent `NativeQueries`. L'Engine conserve son opération
distincte de démarrage de navigation d'un agent.

La valeur **0** conserve le comportement historique : Ground/Surface retiennent
leur topologie, Volume n'en alloue pas. Une valeur positive borne les cellules
de chaque requête de provider. Une route composée peut conserver plusieurs captures,
chacune admise avec cette limite ; ce n'est pas encore un quota mémoire global.
Un dépassement renvoie `budgetExceeded`, sans publier de corridor tronqué.
Le cache inclut cette politique dans son identité.

Pour Volume, le coût dépend des segments traversés et des cellules copiées, pas
du nombre total de voxels du monde. Chaque cellule contient huit coins XYZ-bit
et douze triangles. Le parcours DDA existant est réutilisé ; les changements de
révision et l'annulation sont contrôlés avant publication. Ce budget ne remplace
pas le travail restant sur l'admission mémoire transversale.

## Identités et ABI

Une référence de cellule est relative à `(source, revision)`. La capture conserve
sa génération après modification du monde. Les plages utilisent les indices de
leur chemin ; les lecteurs C/Java rebasent les indices de leurs pages.

ABI **1.34**, toujours **138 entrées** : la requête passe de 184 à 192 octets,
les métadonnées de corridor de 88 à 120. Les anciens préfixes restent acceptés.
`RgnNavigationAsyncQuery` passe de 216 à 224 octets et utilise la **version de
structure 2**, car il contient la requête par valeur. Toujours employer
`RGN_NAVIGATION_ASYNC_QUERY_INIT`. La version 1 conserve sa disposition historique,
même si l'appelant possède une extension plus grande. Java écrit la version 2.

`referenceFrame` et `frameRevision` distinguent les coordonnées du provider des
coordonnées transformées. Les repères mobiles transforment tous les sommets,
conservent les captures historiques et partagent une seule nouvelle copie entre
les vues du même snapshot. Un échec de recalage ne publie pas de chemin partiel.

## Éditeur

Chaque agent expose « Cellules du corridor », avec 4096 par défaut. Les anciennes
scènes migrent vers cette valeur ; un zéro explicite est conservé à l'import/export.
Le même runner headless et graphique produit la géométrie. Les volumes sont plus
transparents pour que le trajet reste lisible, et leurs coins restent aux positions
natives. Le détail triangulaire reste optionnel.

L'export `--debug` conserve `corridor` (triangles) et ajoute `corridor_spans` : domaine,
type, source/révision, plages du chemin et des triangles, nombre de cellules.
Les [autres écarts d'unification](extensibility_audit.md) restent suivis séparément.
