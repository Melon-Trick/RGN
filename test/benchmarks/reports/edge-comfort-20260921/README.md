# Confort aux bords — KIN-001, 21 septembre 2026

Deux défauts reproduits, corrigés et vérifiés sur Windows ARM64 Release :

1. Ground héritait de la recherche de marge par gonflement sphérique. La faible
   tolérance verticale plafonnait cette préférence, même dans une grande surface.
   La marge souple mesure maintenant la distance XY aux bords de l'union retenue,
   moins le rayon supplémentaire. Trous et bords extérieurs comptent ; les raccords
   internes ne comptent pas. Le rayon initial et le support restent contrôlés.
2. Un endpoint projeté exactement sur un bord empêchait de certifier l'arrondi :
   toute inflation du tube rejetait cet endpoint, puis comfort reprenait la ligne
   droite. Le fitter commun ajoute au plus deux points privés, pour quitter ou
   rejoindre ce bord par un segment droit certifié, puis arrondir dans l'intérieur.
   Ces segments sont évalués comme des lignes, sans prétendre qu'un tube arrondi
   franchissant le bord serait valide. Leurs tangentes suivent les segments voisins.
   Les points sont recalés si les points intérieurs sont réparés. Le chemin source,
   les endpoints et les contrôles corporels ne sont pas réécrits.

![Courbes natives avant/après](ground-room.png)

Configuration de cette image : mode **comfort**, amplitude 1,5 m, marge souhaitée
1 m, poids de marge 20, rayon supplémentaire Ground nul, déviation maximale 0,01 m,
cordes de 0,1 m, autres paramètres par défaut. Le maillage et les 257 échantillons
par courbe proviennent de l'exécutable natif. Les temps de l'image sont des mesures
isolées, pas un benchmark. Distance minimale **au coin** : environ 0,02 → 1,00 m ;
écart à mi-trajet avec endpoints sur le bord : 0 → 1,50 m. Les trajets deviennent
plus longs ; cette préférence est optionnelle, elle ne minimise pas leur longueur.

## Validation conservée

- Windows complet **173/173**, dont les **21 contrats de benchmarks**, corpus
  Recast dungeon/undulating, éditions de terrain, parcours aller/retour, fluidité
  et six scénarios comfort du runner headless. Les derniers ajouts au test Ground
  (source conservée et rayon refusé) sont ensuite rejoués sur l'exécutable final.
- Régressions Ground : bord, virage intérieur et endpoints au bord, trois échelles
  (0,1 / 1 / 10), dans les deux sens ; trous, pente, union de tuiles, horizon et
  entrées invalides. Le premier défaut échoue contre le code antérieur ; le second
  échoue aussi avec la première correction seule (`edge-boundary-before.log`).
- Vol : véritable `VolumeTrajectoryConstraint`, trois échelles, deux directions,
  obstacle modifié, clearance corporelle et courbe éloignée du mur. Pas de défaut
  analogue de marge verticale observé ; l'oracle Volume est inchangé.
- Linux ARM64 **3/3** ciblés Ground/Volume/smoothing, avec les deux correctifs.
- Suite Java complète, dont un nouvel agent Ground configuré par chaînage
  `smoothing(...)`, aller/retour, avec endpoints projetés sur le bord. L'échec
  Java initial et sa source sont conservés, puis ce même cas passe après le second
  correctif. ABI **1.67**, **387 entrées / 27 configurations** inchangées.
- clang-tidy : **4/4 unités changées, zéro diagnostic** ; clang-format, Spotless,
  javac `-Xlint:all -Werror`, parité, génération de configuration, baseline des
  constantes et contrôle des racines IDE passent.
- Audit AST final conservé : aucune duplication exacte substantielle de production
  signalée ; les erreurs de parsing et les candidats normalisés historiques restent
  visibles. Cela ne démontre pas une absence universelle de duplication.

## Comparaison de performances

Framework `regression.timing`, politique historique : 8 paires alternées,
1 échauffement, contrôle indépendant de référence, limite 10 % ou 5 ms.
Référence : les deux unités Ground/fitter et le header Ground de `a317df2d`, liés
avec les mêmes objets de benchmarks et la même archive pour les autres modules.
Ce sont des remplacements contrôlés d'unités, pas deux reconstructions complètes.
Sources, hashes, commandes, métriques, contrôles et refus sont dans l'archive.

| Benchmark historique | Référence médiane | Candidat médiane | Verdict |
| --- | ---: | ---: | --- |
| trajectory | 663,364 ms | 664,787 ms | Passe |
| navigation-engine | 52,150 ms | 53,119 ms | Passe |
| trajectory-retarget | 186,349 ms | 188,089 ms | Passe |

Les contrôles sont stables et les métriques fonctionnelles comparées restent
identiques. Aucun seuil n'est relâché et aucun gain de performance n'est revendiqué.
Le flag privé de segment linéaire et les éventuels points supplémentaires sont
comptabilisés par `ownedStorageBytes()` ; ce correctif ne promet pas une empreinte
mémoire identique. Les dettes temporelles historiques REG-002 restent distinctes.

## Rejouer et portée

`beyond-the-stars.ground-trajectory [loop.jsonl] [comfort.jsonl]` exporte les preuves.
`tools/visualization/render_ground_room.py reference.jsonl candidate.jsonl image.png`
les dessine. Le renderer exige les 18 cas Ground attendus ; il ne simule aucune
navigation. Les scripts de compilation comparative sont inclus dans
[evidence.zip](evidence.zip), avec manifeste SHA-256 vérifié après écriture.

Le budget de samples borne les points ajoutés ; sans place, le fitter conserve
son repli existant. Les stratégies de lissage hôtes conservent leur contrat et ne
reçoivent pas ces points supplémentaires. Aucun nouveau mode ou paramètre public :
C++, C, Java et l'éditeur utilisent la même correction sous le mode comfort.
Les voies étroites peuvent rester proches des bords ; ni l'optimalité globale, ni
la physique complète, ni un service de carving géométrique ne sont établis par
ce lot. Les nouveaux systèmes de planification restent sous PLAN-001.
