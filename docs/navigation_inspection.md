# Inspection commune des domaines

`INavigationProvider::inspect(InspectionSettings)` retourne un `NavigationInspection`
possédé par l'appelant. Ground, Volume (Flight), Surface, streaming Ground,
providers gérés par l'Engine et repères mobiles utilisent ce même contrat.
Le rendu et les rapports de l'éditeur consomment ces snapshots.

| Calque | Ground | Volume / Flight | Surface |
| --- | --- | --- | --- |
| `occupiedCells` | Colonnes solides avant les filtres Recast, si conservées | Voxels occupés | Non pris en charge |
| `surface` | Triangles détaillés navigables | Non pris en charge | Triangles des patches actifs |
| `regions` | Triangles avec ID natif de région | Non pris en charge | Non pris en charge |
| `partitions` | Bornes des tuiles | Bornes du volume | Bornes du graphe |
| `links` | Connexions du maillage Ground | Non pris en charge | Non pris en charge |

Une région Engine, une région Recast et un volume n'ont pas la même signification.
Le contrat conserve ces différences ; il ne fabrique pas de géométrie de remplacement.

## Propriété, limites et identités

- `supported` décrit les calques implémentés, `available` les données disponibles,
  y compris un calque valide mais vide. `truncated` signale une capture partielle.
- `maximumPrimitives = 0` demande uniquement les métadonnées. Le défaut de
  100 000 primitives provient du schéma de configuration C++/C/Java.
- `GroundBuildSettings.maximumInspectionCells = 0` évite la rétention du raster.
  L'éditeur active 100 000 cellules par défaut ; les anciennes scènes migrent
  vers cette valeur, mais un zéro explicite reste zéro. Modifier cette limite
  invalide aussi les tuiles du streaming.
- `source` et `reference` identifient une primitive dans une génération. Un agrégat
  conserve une source par primitive. `region` est relatif à cette source ; ces IDs
  ne sont pas des identités persistantes du monde.
- Les points sont en coordonnées monde. Les huit coins des boîtes suivent l'ordre
  des bits XYZ, ce qui préserve les rotations des repères mobiles.
- Le snapshot survit à la mutation ou à la destruction du provider. Il n'est pas
  un certificat de collision ni de navigabilité corporelle.

La limite de sortie ne borne pas tout le scratch ou le travail : Ground extrait
encore ses détails natifs avant limitation, et Volume parcourt les cellules
occupées. Ces coûts restent distincts du budget de rétention (ARCH-001/PUB-001).

## API

```cpp
auto cells = provider.inspect(InspectionSettings{}
    .include(inspectionLayer(InspectionLayer::occupiedCells)).capacity(4096));
auto metadata = engine.inspect(region, InspectionSettings{}.capacity(0));
```

```java
var cells = volume.inspect(c -> c
    .layers(Set.of(InspectionLayer.OCCUPIED_CELLS)).maximumPrimitives(4096));
var metadata = engine.inspect(region, c -> c.maximumPrimitives(0));
```

Importer `InspectionLayer` et `Set` dans cet exemple Java. `GroundNavigation`
et `NavigationVolume` partagent `InspectableNavigation`. Surface et les autres
régions sont accessibles par `NavigationEngine.inspect`.

L'ABI **1.33** ajoute six entrées en fin de dispatch : captures Volume/Ground/Engine,
destruction, métadonnées et lecture d'une primitive. Java libère l'objet C après
copie vers ses valeurs immuables. Le champ de rétention Ground est ajouté en fin
de structure, avec zéro lorsque le client fournit une ancienne taille.

## Éditeur et rapports

Les calques suivent l'agent sélectionné ou tous les providers de la scène.
Une donnée indisponible désactive le contrôle ; une limite atteinte affiche
« Capture partielle ». Le calque « Voxels » fonctionne aussi sur Ground.
Flight ne reçoit pas les régions Ground d'un autre agent.

L'export avec géométrie (`--debug` en headless) ajoute `inspections` : métadonnées,
masques et primitives identiques au rendu. Les kinds `point/line/triangle/box`
valent `0/1/2/3` ; les calques utilisent les bits `1/2/4/8/16` dans l'ordre
du tableau. Les exports ordinaires évitent ce payload.

Les corridors utilisent le contrat de résultat `NavigationCorridorSnapshot`,
désormais alimenté aussi par Volume, avec type de géométrie, génération et repère.
Voir [configuration et ABI 1.34](navigation_corridors.md). Les régions Volume/Surface
et les autres écarts restent dans [l'inventaire transversal](extensibility_audit.md).
