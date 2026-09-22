# Algorithmes de lissage — KIN-001, 22 septembre 2026

Le fitter partage maintenant quatre constructions de courbe et trois optimiseurs,
soit 12 compositions C++/C/Java/éditeur. Les modes existants sont corrigés ; leurs
anciens noms restent des alias numériques. [Algorithmes, chaînage et limites](../../../../docs/smoothing_algorithms.md).

## Défauts corrigés

- Des subdivisions collinéaires très proches figeaient les coins : compaction
  privée sous contrôle du même oracle, sans réécrire le chemin source.
- La sélection par échantillonnage uniforme de longueur ratait des pics courts
  de courbure : intégration sur les intervalles adaptatifs, avec quatre sous-pas.
- Une seule réparation trop ample était rejetée dans les passages étroits :
  huit amplitudes bornées sont essayées. Le déplacement maximal borne aussi les
  nouveaux pipelines pour éviter des détours excessifs.
- La loi de vitesse proportionnelle à la distance produisait une longue approche
  asymptotique des points de saut : loi en puissance 2/3, suivie des limites de
  vitesse/accélération/jerk et du même oracle de pas.
- Cette arrivée plus rapide a révélé deux refus Recast près d'un dernier virage.
  Le contrôleur anticipe désormais sa courbure, même pour Hermite sans optimiseur.
  Le contrat externe assertait auparavant seulement la présence de contrôles du
  corps ; il exige maintenant les deux arrivées ciblées et les 22 succès de référence.

## Résultats mesurés

![Courbes natives et vitesse exécutée](comparison.png)

L'image utilise les rapports natifs avant/après. Le slalom compare l'ancien
Hermite avec recherche directionnelle (ancien nom « comfort ») et Catmull–Rom
centripète avec gradient ; le parkour conserve Hermite dans les deux versions.
Les configurations effectives et les entrées sont dans les rapports de l'archive.

| Mesure | Avant | Après |
| --- | ---: | ---: |
| Slalom, énergie de courbure | 32,939 m⁻¹ | 10,772 m⁻¹ |
| Slalom, courbure maximale | 5,004 m⁻¹ | 1,915 m⁻¹ |
| Slalom, durée simulée | 24,850 s | 24,017 s |
| Parkour, trois sauts terminés | 23,017 s | 17,900 s |
| Parkour, durée cumulée au ralenti | 5,567 s | 1,517 s |
| Parkour, plus long épisode lent | 1,717 s | 0,317 s |

« Ralenti » reprend la définition du rapport natif, pas une estimation depuis
l'image. La vitesse dessinée est la norme 3D de la différence des positions par
pas de 1/60 s ; les pics des sauts comprennent la composante verticale.

## Validation

- Windows ARM64 Release : **159/159** tests fonctionnels puis **21/21** contrats
  de benchmarks isolés, soit 180 tests distincts. Les anciens workloads et seuils
  restent inchangés.
- **216/216** exécutions : neuf pipelines courbes × 24 scènes, avec la politique
  historique de durée, ralentissement, vitesse et corps ; vol, avoidance, sauts,
  chutes, échelles, montées et couloirs inclus. Ce sont les replays natifs du même
  runner que l'éditeur, et non des captures simulées par Python.
- **48 variantes** entrepôt/ville/slalom : Catmull–Rom et spline naturelle, avec
  et sans gradient, éditions de terrain et sens inversés. Courbe disponible,
  balayages corporels, arrivée et épisode lent ≤ 0,5 s exigés.
- Corpus externe Recast dungeon/undulating rejoué par les contrats existants.
  Comparaison explicite des **32** replays dungeon, deux sens et monde édité :
  **22 réussites conservées**, **6 routes indisponibles** et **4 trajets incomplets**
  inchangés. La version intermédiaire avait perdu deux réussites ; ses refus sont
  conservés. Ce corpus n'est donc pas annoncé « 32 arrivées réussies ».
- Matrice native 4 courbes × 3 optimiseurs × 3 échelles × 2 sens ; conservation
  des endpoints/source, entrées invalides, limites de budget et callbacks existants.
- Le test de sous-division échoue avec les anciennes unités de mouvement.
  L'approche précise à 0,025 m passe de 1,56667 à 0,316667 s sous 0,6 m/s ; les
  bornes dynamiques sont contrôlées sur ce cas. Régressions rouges conservées.
- Linux ARM64 Release : **5/5** ciblés, y compris les 48 variantes et Recast.
- Suite Java complète, Spotless et javac strict ; 12 modes C, composition par
  chaînage Java, scènes et lecteurs couverts. ABI **1.70**, **401 fonctions** et
  **30 configurations** ; aucune croissance de table/structure depuis 1.69.
- clang-tidy : **14 unités, zéro diagnostic** ; clang-format, parité API,
  constantes par défaut (66) et racine VCS IDE passent.
- Audit AST : 1 255 fichiers / 7 353 méthodes ; aucune duplication exacte
  substantielle de production signalée. Les 141 fichiers avec erreurs de parsing
  et 110 groupes normalisés substantiels C++/Java restent visibles ; cet audit
  n'établit pas une absence universelle de duplication.

## Performances

Framework `regression.timing`, huit paires alternées, un échauffement, contrôles
de référence ; limite inchangée de 10 % ou 5 ms. Mesures après les autres jobs.
Référence `d3af77ae257bceba182e7016c981eee73f51e4b4` : quatre unités de mouvement
originales remplacées dans une archive privée, mêmes autres objets et workloads.
La signature C++ du constructeur est adaptée uniquement pour la liaison.
Ce n'est pas une reconstruction complète de deux révisions. Hashes, métriques
fonctionnelles et de ressources, commandes et mesures brutes sont conservés.

| Benchmark historique | Référence médiane | Candidat médiane | Verdict |
| --- | ---: | ---: | --- |
| trajectory | 659.497 ms | 656.777 ms | Passe |
| trajectory-retarget | 184.091 ms | 184.295 ms | Passe |

Ces comparatifs mesurent les workloads historiques. Ils ne disent pas que le
gradient coûte autant qu'Hermite : les appels de dégagement et les itérations
ajoutent du travail. Les temps de build des campagnes lancées en parallèle des
contrats ne sont pas utilisés comme preuve de gain CPU.

## Rejouer

```powershell
ctest --test-dir build/Windows/native-dev -R 'smoothing|movement-controller|editor-reports|ground-trajectory' --output-on-failure
python tools/editor/headless.py --all --smoothing gradient-catmull-rom --output build/replay-gradient-catmull
```

Utiliser un dossier de sortie vide ; remplacer le mode par les noms disponibles
dans `headless.py --help`. Pour l'image, extraire `visual/` depuis `evidence.zip`,
puis appeler `tools/visualization/render_smoothing_replay.py` avec ses quatre
rapports, `--configuration 'Release | Windows ARM64'` et `--output comparison.png`.
Les scripts de mesure sont aussi dans l'archive ; `reference.py` utilise le SHA
explicite de référence et le build candidat courant pour remplacer les quatre
unités, sans modifier le checkout actif.

KIN-001 reste ouvert : le runner réinitialise encore la vitesse à la réception,
et la continuité dynamique entre actions, contacts, changements de monde et
interventions d'avoidance n'est pas certifiée globalement. Les nouveaux noms
n'annoncent ni optimum global ni garantie de fluidité sur toute géométrie.
Congestion/réservations, incrémental, flow fields, formations/CBS et GPU restent
suivis séparément sous PLAN-001.
