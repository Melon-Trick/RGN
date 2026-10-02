# KIN-001 — prévision physique des modes optimisés

Qualification du **2 octobre 2026**, Ubuntu x86_64, Clang 22/libstdc++ 13,
Release, Ninja, JDK 25. Ground/avoidance et Studio activés ; Vulkan et laboratoire
désactivés. Les premiers replays utilisent les options de développement, sans
gardes de benchmarks ni tests d’images automatiques ; le garde de non-régression
les active séparément. Ce rapport qualifie les entrées conservées dans l’archive ; les
premiers reçus proviennent d’une copie Linux dont le HEAD historique ne désigne
pas son contenu de travail migré. Ne pas les attribuer au seul SHA de ces reçus.

## Défaut et contrat

L’escalier inversé en mode Comfort refusait sa commande au pas 580 : la
trajectoire ajustée était admise, mais la réponse filtrée quittait le support.
Le contrôleur désactivait sa prévision physique pour les optimiseurs de knots,
en supposant que leur anticipation de courbure suffisait.

Tous les modes ajustés utilisent maintenant le même précontrôle de support et,
si nécessaire, la même prévision bornée du **contrôleur réel**. Le port public
`MovementController` et le contrat retenu `TrajectoryConstraint` restent les
abstractions utilisées ; la transaction restaure progression et curseurs après
prévision. Pas d’algorithme recopié, de nouvelle stratégie, de branche de scène,
de conversion ABI ni d’implémentation Java. Aucun changement de limite, quota,
certificat dynamique, rayon, oracle ou tolérance de pénétration.

La portée reste locale : 32 pas par défaut, désactivation publique à zéro,
pas de simulation de contacts hôte. Une arrivée sur une campagne finie ne
prouve pas la faisabilité de toutes les routes ni de toutes les observations.

## Résultats retenus

| Rejeu | Résultat | Portée |
| --- | --- | --- |
| Escalier avant correction | Refus à 580 pas ; trois autres parcours passent | Régression originale conservée |
| Escalier après correction | **4/4** | Initial/édité, aller/retour, même budget de 18 000 pas |
| Campagne native historique | **369/371**, refusée | Deux refus Recast identiques ; inclut le correctif C antérieur |
| Bindings | **6/6**, Java FFM complet réussi | Gradle `nativeTest`, publication locale ; pas de recompilation Java autonome |
| Extension sur référence `8e9ead91` | **7/9**, refusée | Les neuf SHA-256 de scènes correspondent au candidat |
| Extension d’escalier | **8/9**, refusée | Quatre rotations/translations, vitesses initiale et réduite, plus scène authored |

Les arrivées des quatre parcours prennent **12,15 / 12,07 / 11,83 / 11,78 s**
simulées, avec **730 / 725 / 711 / 708** balayages corporels, vitesse maximale
mesurée 3 m/s. Ce sont des durées simulées, pas des mesures de gain CPU.

![Quatre parcours natifs aux mêmes échelles](support.png)

Gris : triangles de terrain ; vert : corridor ; bleu : route calculée ; orange :
déplacement observé. Axes et échelles identiques, données issues des rapports
natifs. Image produite avec `tools/visualization/render_editor_campaign.py` et
la recette incluse dans l’archive, puis inspectée.

## Refus encore ouverts

- La variante tournée de 90° et translatée à vitesse maximale est refusée au
  **pas 499**. Le prochain déplacement quitte le support du plateau malgré une
  enveloppe dynamique valide. Sa variante à 80 % de la vitesse passe. Le nouveau
  contrat `rgn.editor-support-forecast-generality` garde le refus ; aucun seuil
  de pénétration ni quota n’est élargi. Ce contre-exemple existait déjà sur
  `8e9ead91` ; la variante à trois rotations et vitesse initiale y échouait aussi
  et passe après la correction.
- `rgn.editor-reports` et `rgn.editor-traffic-corpus` restent refusés sur la même
  direction Recast, au budget de **1 800 pas**. La dernière commande atteint une
  vitesse nulle ; sa décélération résiduelle ne permet pas encore le parking
  certifié. Ne pas supprimer la condition d’accélération ou ajouter une exception
  de fixture pour gagner ce dernier pas.
- Un prototype de plafond de vitesse incluant un délai de jerk corrige le pas
  499, mais introduit deux autres refus : **7/9**. Son source et ses rapports
  sont conservés ; le source de production a été restauré avant le rejeu final.
- La non-régression temporelle reste non qualifiée. Le garde historique doit
  conserver les refus fonctionnels de la référence ; aucun gain de performance
  ou succès global ne découle des campagnes ciblées. Windows natif, macOS,
  Vulkan et laboratoire ne sont pas validés par ce lot.

## Rejouer

```sh
python3 tools/test/development.py --scope motion-tracking \
  --build build/Linux/clang-dev --output build/support-motion --jobs 2
python3 tools/editor/tests/support_forecast_generality.py \
  build/Linux/clang-dev/tools/editor/rgn.editor-report \
  tools/editor/examples/campaign/stair-terrace.json build/support-variants
python3 tools/test/development.py --scope bindings \
  --build build/Linux/clang-dev --output build/support-bindings --jobs 2
```

La campagne génère un répertoire frais à chaque appel et conserve scènes,
rapports, commandes et sorties, y compris les refus. Elle réutilise la
transformation rigide du corpus de foule et son contrôle partagé de qualité ;
les algorithmes et décisions restent natifs. Le lot ciblé final conserve cinq
contrats réussis et ce nouveau contrat refusé.

`evidence.zip` contient les reçus de développement, les rapports/fixtures natifs,
les résultats négatifs et la recette de rendu. Les résultats antérieurs de la
migration et de la formation Java restent dans leurs rapports propres.
KIN-001, ARCH-001 et REG-002 restent ouverts dans leur périmètre.
