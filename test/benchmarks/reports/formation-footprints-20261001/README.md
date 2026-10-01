# PLAN-001 — grandes formations et empreintes de départ

La grille initiale ne peut pas être agrandie en gardant systématiquement son
origine à ±4 m : sa dernière rangée finit dans les murs de la porte. Les retours
32 de l'ancienne sonde échouaient ainsi après projection des départs, avec
chevauchement des corps. Cette [sonde 2/8](../formation-scale-20261001/README.md)
et ses refus sont conservés, sans remplacement silencieux du workload.

`--envelope-large` ajoute une variante : l'origine droite est calculée depuis
les places réellement générées, le corps et la profondeur du mur. L'origine
gauche, les triangles Recast, les deux murs ajoutés, la résolution, les corps,
les vitesses et tous les budgets restent inchangés. Une projection horizontale
des départs invalide explicitement la nouvelle fixture et conserve ses preuves.

## Résultats conservés

| Membres | Domaine | Sens | Résultat |
| --- | --- | --- | --- |
| 24 | Ground | Aller | Arrivée, 37,37 s |
| 24 | Ground | Retour | Arrivée, 44,58 s |
| 24 | Volume | Aller | Terrain refusé, frame 2, agent 23 |
| 24 | Volume | Retour | **Arrivée, 53,28 s** |
| 32 | Ground | Aller | Restauration finale : quota de 1 000 000 contrôles atteint |
| 32 | Ground | Retour | Terrain refusé, frame 7, agent 31 |
| 32 | Volume | Aller | Terrain refusé, frame 2, agent 23 |
| 32 | Volume | Retour | Terrain refusé, frame 1, agent 17 |

La matrice reste **3/8**, verdict négatif. Les traces instrumentées montrent des
queues de colonnes hors du support capturé et des réorganisations qui rencontrent
le terrain. Cela ne prouve pas qu'aucune autre trajectoire collective n'existe.
Suite : réorganisation géométrique bornée, puis fluidité ; ne pas relever le quota.

## Attribution et contrôles

Le même nouveau runner et la même scène Volume 24 retour échouent avec la
bibliothèque **e8c70085** : quota atteint. La certification spatiale livrée passe
avec **623 512 contrôles**, 7 698 pas calculés, 4,02 Mio retenus. Les corps Jolt,
les paires balayées indépendantes, les vitesses/accélérations/jerks, l'exécution
exacte des réservations et la restauration finale de la grille sont vérifiés.
Les trajectoires Ground 24 restent **identiques octet pour octet** aux traces
historiques. Le nouveau cas est enregistré dans `formation-scale` : **5 suites**
passent, distinctes de la matrice diagnostique qui reste négative.

Un prototype de report d'anticipation a été retiré : restaurer l'orchestration
de `037f3ace`, en gardant le certificat optimisé, fait également réussir le cas.
Il n'explique donc pas le gain. Le contrôle d'attribution est conservé.
Les ralentissements visibles restent à améliorer ; aucune promesse de fluidité
optimale ni de clôture des quatre lots.

[Studio](studio.json), [matrice](matrix.json), [résultats et empreintes](summary.json),
[ancienne bibliothèque](old-library.json), [contrôle d'attribution](anticipation-control.json),
[logs, scènes et traces natives](validation.zip).

```powershell
python tools/test/development.py --scope formation-scale
build/Windows/native-dev/tools/editor/beyond-the-stars.editor-moving-deformation-corpus-tests.exe test/fixtures/recast-v1.6.0/dungeon.obj build/formation-diagnostic --envelope-large
```

![Retour Volume à 24, trace physique native](24-volume-return.png)
