# Conserver les ancres du funnel avant la composition

STREAM-001/REG-002/ARCH-001, 25 octobre 2026, base `84f66359`.
Sur les 29 requêtes streaming historiques, vingt routes sont trouvées mais
seulement dix-huit sont admises par `MotionPlan` puis `MovementController`, sur
Windows comme Linux. Deux routes ont quatre raccords entre plages disjointes.
Le constructeur refuse correctement `invalidCorridor`, sans oracle retenu.

La cause est dans l'extraction Ground commune : le filtre d'espacement des
échantillons supprimait aussi une fin de segment du funnel lorsqu'elle était
proche du point précédent. Il pouvait donc perdre un endpoint avant composition.
Le helper pur conserve désormais chaque ancre distincte ; la décimation
intérieure et la déduplication exacte restent séparées. Le quota d'émission
reste contrôlé à chaque ajout : une ancre obligatoire ne peut être supprimée
pour obtenir artificiellement un succès sous quota.

Le candidat reste privé dans `materializeCorridor`, le snapshot de corridor
reste celui du provider, et l'admission/autorité restent `MotionPlan` et le
contrôleur existants. **Leurs refus ne sont pas assouplis.** Aucun Engine,
registre, mode, retry, réglage, algorithme Java ou ABI ajouté. ABI1.139, schéma
et baseline164 conservés. Le helper prend O(1) temps/état, sans callback ou
allocation ; l'extraction garde sa boucle et ses capacités bornées. Il s'agit
d'une correction, sans gain asymptotique ou CPU revendiqué.

## Cinq catégories

1. **Régression et contrats** : 48 variantes rouges avant correction, aucune
   prémisse refusée ; puis 48 vertes par OS. Trois échelles, deux translations
   dont5000m, deux axes/sens et deux distances inférieures à l'espacement
   intérieur. Les 24 contrats Ground existants passent par OS, dont les720
   builds/1440 routes de détail, capacités exactes et refus de budget.
2. **Composition et géométrie exportée** : les mêmes29 requêtes gardent leurs
   statuts ; admissions linéaires **18/20→20/20 par OS**, sans retirer de garde.
   Les captures avant sont identiques à la référence complète8c05 conservée.
   Après correction,9416points et9396segments par OS sont couverts en XY par
   leurs plages déclarées. Avant, quatre segments n'avaient aucune plage unique,
   même si l'union adjacente couvrait leur géométrie. L'oracle rationnel indépendant
   garde16 configurations/64 contrôles positifs et négatifs : trous fins, points
   extérieurs, arêtes fermées, translations, échelles, sens et winding.
3. **Ports et parcours historiques** : quatre endpoints courts C et36 routes
   exactes Java par OS ; les24 refus Java de vraie capacité restent conformes.
   Treize contrats natifs/C/bindings, Gradle check/nativeTest et publication par
   OS passent, dont les courbes/contrôleurs historiques. Les trois **véritables
   corpus Ground** Recast passent par OS : dungeon64paires, undulating14paires
   walk et links, avant/après édition et deux sens, limites600s inchangées.
   Les compteurs de support strict encore non nuls restent des constats ouverts ;
   le mode ordinaire n'est pas présenté comme une certification corporelle globale.
4. **Revue et mémoire** : trois unités C++ strictes sans diagnostic et style Java
   appliqué au seul test modifié. Memcheck du SDK complet :2779343 allocations
   et libérations, zéro erreur/fuite sur Ground, trajectoires et service provider/C.
   Ce total d'allocations n'est pas une borne de RSS ou d'admission transversale.
5. **Mesures conservées, qualification partielle** : les21 contrats absolus
   passent, avec les workloads/baselines inchangés. Les objets des20benchmarks
   restent identiques,17ELF sont identiques à f13, seuls ground-navigation,
   ground-streaming et ground-scenarios changent. Navigation/scenarios passent
   leurs huit triplets originaux, contrôles compris. Le comparateur strict
   streaming reste **refusé** :1140→1142points, checksum38496→38560.

Le contrôle supplémentaire ne masque pas ces deux différences : il exige
exactement les valeurs de chaque rôle, dérivées des captures natives
indépendantes `(points + expandedNodes) × 32`, et applique les anciens gardes à
toutes les autres métriques. Huit triplets et un warmup par rôle sont conservés.
Le contrôle de temps relatif passe ; toutes les observations du candidat restent
sous320ms, maximum257,817ms. Mais **l'ancien contrôle de référence atteint424,121ms** :
le garde interne et le rapport supplémentaire restent non passants. Pas de
reprise jusqu'au vert, changement de seuil, exclusion du pic ou gain CPU annoncé.

![Admissions, indices natifs des plages et refus temporel](anchors.png)

Rouge/vert : admissions avant/après ; les barres centrales montrent les indices
exportés de deux plages successives, pas une distance ou une même route géométrique.
Les courbes de droite montrent les huit observations de chaque rôle, en
millisecondes. Les routes corrigées peuvent changer : la réparation conserve
les ancres nécessaires plutôt que le nombre de points ancien. Admission ne
signifie pas arrivée physique ; l'audit XY n'est pas un certificat du corps.

## Historique et limites

Le lot du15septembre avait59positions déplacées d'au plus une ULP en XY.
Son export ne change que les points/corridors et leurs mesures dérivées ; les
statuts, coûts globaux, portails et topologies restent identiques. Les59positions
sont dans l'union exportée avant **et** après : cela ne prouve pas59collisions,
ni l'appartenance à un polygone interne non exporté. L'ancien comparatif et ses
pics restent conservés dans [le rapport d'origine](../port-navigation-20260915/README.md).
Ce constat ne suffit pas à fermer l'ancienne case de non-régression.

Les refus initiaux `stoull` du nouvel adaptateur de corpus sont des erreurs
d'arguments, conservées séparément ; le rejeu final préserve compte/mode/seed
enregistrés et ajoute seulement le préfixe optionnel d'export. Le premier client
de capture a également nécessité la correction d'un import d'outillage.
Ces lancements ne sont comptés comme aucun passage fonctionnel.

La qualification est finie pour ce correctif ; restent les supports/actions
Recast non couverts, corps et dynamique hôte, grands refus Ground, horloges et
performance globale. Aucune case globale ni ticket n'est clos ; `remaining`
garde son périmètre. Prochaine action : un contre-exemple de support strict
Recast actuel, sans détour d'optimisation CBS ou de relance du chronomètre.

```text
python test/benchmarks/reports/ground-funnel-anchors-20261025/verify.py
python test/benchmarks/reports/ground-funnel-anchors-20261025/verify.py --check-source
```

L'archive conserve sources avant/après, producteurs, commandes, sorties,
captures et négatifs avec manifeste SHA-256. Les clients compilés sont exclus
et inventoriés ; SDK/références actifs restent en place. Le producteur visuel
est figé dans `render.py`, sans nouveau consommateur permanent.

Après vérification fichier par fichier, les produits clos sont retirés :
197,901 Mo logiques dans le workspace et 78,604 Mo de doublons Linux.
`retirement.zip` conserve les reçus et le script de retrait borné. Les SDK,
références actives et les trois ELF de benchmark modifiés restent disponibles.
L'archive de preuves occupe 14,681 Mo ; aucune contraction du VHD n'est déduite.
