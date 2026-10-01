# PLAN-001 — formations sur support fini et réorganisation 3D

La matrice Ground/Volume à 24 et 32 membres passe de **5/8 à 8/8**, dans les deux
sens, sur le même Dungeon Recast édité. L'ancienne capture grossière à 16 membres
réussit également son **exécution complète**. Les corps, les buts, les budgets,
les limites physiques et les vérifications indépendantes sont conservés.

## Causes et correction

La contraction anticipée plaçait parfois la queue hors du terrain capturé.
`fitLayoutSupport` conserve le placement déjà valide ; sinon, une disposition
adaptative contractée cherche une translation longitudinale bornée. Identités,
écartements et orientation restent inchangés. Le support de chaque membre doit
accepter sa position ; un refus ou un quota épuisé n'applique aucun déplacement
partiel. Les formations rigides gardent leur placement exact.

Les deux grands cas Volume exigeaient aussi des manœuvres hors du plan de la
grille. Six propositions, chacune dans son unité, utilisent les trois chemins
existants (direct, longitudinal, transversal) avec dégagement vers le haut ou
le bas. Une coloration gloutonne commune sépare les conflits projetés en couches.
Elle ne prouve pas la faisabilité : montée, traversée et descente sont soumises
aux certificats partagés, puis à l'intégration physique et aux réservations.
Une surface qui interdit de quitter son plan refuse ces propositions.

Ces propositions sont des replis internes au mode adaptatif existant. Aucun
nouveau réglage public ou ABI ; C++, C, Java, Engine et Studio utilisent le même
noyau. Aucun nom de scène, nombre de participants ou coordonnée de fixture dans
le correctif. La recherche reste bornée et ne garantit pas de trouver tout
chemin possible.

## Validation retenue

- **8/8 grandes scènes**, plus la capture grossière : corps Jolt, paires balayées
  indépendantes, vitesse/accélération/jerk, égalité exacte prévision/rejeu, arrivée
  immobile, restauration de la grille et réservations réellement exécutées.
- Les **cinq anciennes traces CSV sont identiques octet pour octet**.
- **33 contrats natifs et Java** passent ; **cinq suites Studio élargies** passent.
  `formation-scale` protège désormais les huit grands cas, pas seulement les cinq
  anciens succès. Les déformations historiques 8/16 et tiers réservés restent.
- **10 contrats/replays de suivi** passent, dont Ground/Volume et terrain édité.
- Placement testé sur trois échelles, trois orientations et deux sens ; refus,
  rollback, quota et rigidité vérifiés. Les six manœuvres en couches résolvent
  un croisement et sont toutes refusées par un support strictement plan.
- **13 unités Clang-Tidy** passent, règles inchangées. Aucun nouveau doublon
  substantiel ni nouvelle erreur de parsing dans les fichiers modifiés. L'audit
  global conserve ses 213 fichiers avec limitations de parsing, sans badge zéro.
- Huit alternances des contrats physiques historiques contre `c373cda7`, avec
  contrôles référence/référence : **134,42 / 129,02 ms**, seuil historique passé.
  Ce contrôle ne démontre pas une accélération générale du planificateur.

| Cas corrigé | Temps simulé | Contrôles | Pas |
| --- | ---: | ---: | ---: |
| Volume 24 aller | 47,62 s | 667 624 | 6 941 |
| Volume 32 aller | 56,50 s | 662 919 | 5 571 |
| Volume 32 retour | 48,35 s | 603 122 | 4 895 |
| Volume 16, capture grossière | 75,33 s | 373 225 | 7 149 |

Le plafond reste **1 000 000 contrôles, 60 000 pas et 64 Mio retenus**. La capture
grossière attendait historiquement un refus de préparation ; son terrain et sa
résolution sont inchangés. Elle doit maintenant passer tout le rejeu physique :
le test n'accepte pas indifféremment succès et refus. Son ancien résultat négatif
reste dans les [preuves précédentes](../formation-translated-staging-20261001/README.md).

La variante diagonale sans dégagement n'a rien résolu et a été retirée.
La première variante verticale traversait mais ne restaurait pas la grille ;
ce résultat est conservé comme échec. L'archive garde leurs logs et sources.

**Limites ouvertes :** ralentissements de réorganisation, actions/modèles mixtes,
grands groupes au-delà de cette matrice, neuf cas d'évitement local Ground.
Ce lot ne clôt ni tous les bugs Ground, ni les quatre chantiers PLAN-001.
Windows ARM64 Release validé ; cette campagne ne certifie pas Linux/macOS.

## Rejouer

```powershell
python tools/test/development.py --scope coordination
python tools/test/development.py --scope formation-scale
python tools/test/development.py --scope motion-tracking
build/Windows/native-dev/tools/editor/beyond-the-stars.editor-moving-deformation-corpus-tests.exe test/fixtures/recast-v1.6.0/dungeon.obj build/formation-support-replay --envelope-large
```

[Contrats](contracts.json), [Studio](studio.json), [suivi](tracking.json),
[matrice](matrix.json), [timing](timing.json), [empreintes et comparaison](summary.json),
[logs et scènes importables avec traces natives](validation.zip).
Le rendu utilise `tools/visualization/render_moving_deformation.py` ; le script
3D complémentaire est inclus dans l'archive. Les images ont été inspectées.

![Passage Volume à 32 membres, mêmes axes et échelles](32-volume-3d.png)
![Mouvements et métriques natifs](32-volume.png)
