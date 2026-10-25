# Continuer le plan admis et observer la physique réelle

REG-002/ARCH-001, 25 octobre 2026, référence `aa1baf9f` (noyau fonctionnel
identique à `8c05cb99`). Une réutilisation valide repartait parfois vers le
waypoint déjà dépassé, réoptimisait le détour à chaque cycle et réinstallait
le contrôleur. Le Lab effaçait aussi l'accélération réellement observée en
comparant deux copies de la même vitesse physique.

Le noyau projette maintenant la pose sur les segments et consomme leur sommet
dépassé ; une continuation revalide puis annote la géométrie acceptée, sans
relancer raccourcis/lissage. Les réparations partielles/complètes conservent leur
politique de post-traitement. L'annotation finale possède un seul helper privé
partagé avec les requêtes ordinaires ; aucun second algorithme ou cache ajouté.

Le Lab compose le `MotionPlan` contraint existant avec l'oracle Volume retenu,
continue l'autorité courante lorsque le suffixe est valide et transmet la
différence entre deux observations physiques successives. Le Volume vit plus
longtemps que le plan ; son oracle consulte la géométrie courante pendant le
contrôle. Une nouvelle réparation reste une nouvelle admission. Aucun refus
n'est converti en commande, arrêt instantané ou reprise implicite.

Intent/options, candidat privé, vérification géométrique et autorité gardent
leurs propriétaires existants. Ce correctif concerne les routes mono-Volume
sans actions ; il ne résout pas le curseur ordonné d'un chemin auto-croisé ni
une téléportation. Les quotas cumulés de toutes les validations, les neuf
grands refus Ground et la parité physique globale restent ouverts. ABI 1.139,
schéma, défauts et plafonds inchangés. Les coefficients du Lab sont ceux de la
fixture précédente, sans nouveau réglage de production.

## Preuves conservées et limites

1. **Noyau et ports** : 168 variantes précédentes conservées, 120 progressions
   sur trois axes/deux sens/rayons/raccourcis et 24 détours avec/sans lissage,
   soit 312 variantes par OS. Le même objet de test lié à l'ancienne archive
   échoue sur 36 progressions et 24 détours. Huit contrats natifs, C/Java FFM
   et publication passent sous Windows/Linux avec les SDK existants.
2. **Parcours physiques** : les treize contrats enregistrés Lab/avoidance passent
   par OS sur sorties neuves, contre onze précédemment. Seize variations de
   pas temporel/vitesse sur quatre scènes critiques donnent **15/16 par OS**.
   `dynamic_interception maximum_speed*1.1` refuse encore au pas 212 ; son
   arrivée n'est pas validée. L'ancien programme atteint le but de cette
   variation, mais ses observations/contrôles ne qualifient pas sa physique.
3. **Terrains externes** : 384 comparaisons Recast par OS, LPA*/D* Lite, champs,
   éditions et deux directions. Le client conservé est relié au noyau final :
   96 requêtes, 92 routes réalisables/rafraîchissements sûrs par OS ; les quatre
   refus initiaux restent conservés. Aucun rebuild de SDK de comparaison.
4. **Analyse et mémoire** : cinq unités C++ Clang strict sans diagnostic ;
   Memcheck intégral des suites native/C : **940 268 allocations/libérations**,
   zéro erreur/fuite. Les phases intermédiaires, défauts et commandes refusées
   restent dans l'archive et ne sont pas comptées comme passages.
5. **Performances, qualification partielle** : les 21 contrats absolus passent.
   Treize ELF sont identiques ; sept changent, avec un échauffement et huit
   triplets référence/candidat/contrôle, seuils originaux. Six comparatifs
   passent ; **world-state est inconclusif** : candidat 37,306 ms sous sa limite
   44,074 ms, mais références 39,074/32,794 ms instables. Le rapport global
   reste `passed=false`. Aucun gain CPU ni passage temporel global revendiqué.

Les premiers comparatifs mélangeaient lancement NTFS et lancement Linux natif.
Un contrôle du même ELF montre 44,833 contre 37,195 ms selon son emplacement ;
les sept candidats sont ensuite transférés (12,33 Mo) sur le même système de
fichiers que les références. Cela qualifie un biais de lancement, pas une
accélération du solveur. Le diagnostic Ground sur ELF identique conserve huit
triplets et son timer interne sous 320 ms, échauffements inclus ; le refus
antérieur 322,797 ms reste conservé. Pas de relance jusqu'à obtenir du vert.
L'extraction inline du helper préserve le code de l'annotation ; le codegen
du post-traitement ne diffère que par deux chargements commutatifs permutés.
Le commentaire de complexité décrit les coûts délégués et leurs exclusions ;
ce lot corrige le comportement, sans prétendre mesurer un gain asymptotique.

![Mesures physiques et refus conservé](continuation.png)

Barres : clearance mesurée/seuil demandé ; courbes XY à échelle égale. Le
dernier panneau porte sur **un état tardif capturé seulement** : clearance
maximale au prochain endpoint sous une borne généreuse 0,370 m, rayon requis
0,400 m, même en doublant l'accélération et en ignorant le jerk. Cela ne prouve
ni l'impossibilité de la scène entière ni celle d'une réaction plus précoce.
Les mutations temporelles de l'occlusion restent à examiner.

Le rejeu Windows au même répertoire révèle séparément un défaut
`copy_file(overwrite_existing)` : erreur `File exists` reproduite par un client
minimal du compilateur en cache. Les sorties neuves ne qualifient pas cette
réutilisation. Ce défaut est distinct du remplacement Studio
`permission-roundtrip.json` déjà suivi. Prochaine action : corriger le contrat
d'écriture propriétaire puis reprendre les parcours physiques ouverts, sans
rouvrir les optimums exacts CBS hors critères de livraison.

```text
python test/benchmarks/reports/accepted-route-continuation-20261025/verify.py
python test/benchmarks/reports/accepted-route-continuation-20261025/verify.py --check-source
```

`evidence.zip` conserve les sources exactes, producteurs, commandes, logs,
CSV/JSON/NDJSON et négatifs, avec manifeste SHA-256 interne. Les produits
compilés sont exclus et inventoriés séparément ; les références actives sont
préservées tant que le comparatif reste ouvert. `render.py` fige le producteur
de `tools/visualization`, sans nouvel outil permanent. Le vérificateur contrôle
explicitement le refus perturbé et le verdict temporel non passant.
Après comparaison intégrale à l'archive de 31,05 Mo, les 723 traces NDJSON
brutes closes sont retirées : 269,71 Mo logiques récupérés, sources et références
compilées actives préservées. `retirement-windows.json` conserve leurs reçus.

Aucune case globale de `remaining` ni ticket n'est clos par ces campagnes finies.
