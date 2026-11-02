# Substitution du provider dans les parcours collectifs privés

Le lot part de `8422f0f0f`. La fixture de parcours ne construit plus son propre
Volume : la composition injecte un `INavigationProvider` natif retenu, son profil
et la translation explicite centre physique → ancre de navigation. Le même
Service et les mêmes propriétaires Jolt préparent, admettent, publient, appliquent
et acquittent les pas. Aucun fichier de production, API/ABI, défaut ou budget
n’est modifié. Les deux chemins de préparation ne sont pas recopiés.

`providers.h` possède uniquement la composition de fixture : ancien Volume à
paramètres identiques, et Ground bâti depuis les triangles du terrain physique
source et les dimensions corporelles. Chaque plan doit porter le stamp du
domaine injecté. La translation constante n’affecte que les positions, sous
l’hypothèse explicite des corps droits à rotation contrainte ; elle ne crée
aucun certificat de support ou droit d’application.

## Résultats, arrivées et refus distincts

Seuls les **cinq CTests `lab-shared-scene`** sont exécutés sur Windows MinGW et
WSL Ubuntu. Leurs sorties antérieures, comprenant les trente parcours Volume,
restent exactement identiques après retrait des nouvelles lignes Ground.
Les 7 352 anciennes lignes par OS sont identiques. Les trois sources finales correspondent aux reconstructions, six revues
stricte/cognitive et trois vérifications de format conservées. Les nouvelles
traces/résumés sont comparés entre OS. Aucun rejeu Java, Studio ou CBS implicite.

![Mesures Ground Windows](ground.png)

**24/30 parcours Ground arrivent, 46 corps terminent ; six parcours restent
incomplets par refus natif.** Les cinq catégories couvrent un agent, trois agents
denses, deux agents avec permission retirée en mouvement, source invalidée en
mouvement puis continuation hôte, et direction inverse. Six variantes par
catégorie conservent échelles, formes, rotations et ordres de la fixture.
Les trois corps restent dans le solveur commun ; un, deux ou trois ont une
requête Service active. Les autres restent des corps physiques, pas des obstacles
supprimés pour faciliter un parcours individuel.
Les colonnes donnent arrivées/essais, corps arrivés, refus natifs et Updates
réellement appliqués ; les douze refus de permission/source sont intermédiaires
et ne constituent pas les six refus natifs terminaux.
Par OS, ces nouveaux essais comptent 1 320 Updates réels, 1 338 prévisions,
2 590 reçus corporels et 96 observations de paires en contact (non uniques).

Les reprises restent explicitement autorisées, sans changer le Service, les
requêtes, le temps ou les crédits cumulés. Le plafond reste 256 tentatives et
2 305 crédits par parcours. Arrivée signifie repos linéaire/angular, accélération
observée nulle et destination **résolue** dans la tolérance publique effective.
Les buts projetés ne prouvent pas l’atteinte de coordonnées hôte non navigables.

## Contre-exemples conservés

Deux essais individuels et quatre essais denses échouent avant publication :
`commandRejected`, avec violation positive du **même** contrat natif de vitesse,
accélération, jerk et continuation. Les mesures de norme sont notamment
`4.0000000195469019`, `2.0000000169270331` et `4.0000001313418814` m/s pour des
bornes respectives 4, 2 et 4. Les offres de vitesse sont déjà bornées ; leur
intégration physique arrondie dépasse encore la limite. Le garde n’est pas
affaibli, aucune marge cachée ne réduit les réglages, aucune solution de repli
ou arrivée fictive n’est installée. Cela ne prouve pas l’absence de commande
physiquement admissible ; seule cette offre est refusée.

Les sources et sorties des deux campagnes initialement rouges restent dans
l’archive. La suite finale distingue explicitement la matrice mesurée de
24 arrivées/six refus ; un test de contrat vert **ne résout pas** ces six cas.
La mesure de violation, la conservation intégrale des états/reçus/sorties et
l’unique Update par publication sont des assertions exécutées, pas seulement
des labels. Les erreurs initiales d’include et la complexité cognitive30 sont
également conservées ; la composition Ground est extraite dans son helper.

## Limite et prochain propriétaire

Le provider est maintenant substituable dans le parcours privé et Ground est
effectivement interrogé/certifié. L’adaptateur de commande Lab reste à raccorder
à l’évaluation de réponse réelle du driver sous ses quotas : une carte inverse
de vitesse demandée n’est pas une inversion exacte de l’intégration Jolt.
Ne pas ajouter de marge ad hoc ou de nouvel exécuteur pour traiter ces refus.
Les parités publiques Engine/C/Java/Studio, actions/formations, replan et Ground
arbitraire restent ouverts. ARCH-001/KIN-001, 128/222 et les onze tickets restent
ouverts ; aucune case générale n’est cochée. Aucun gain CPU revendiqué.

## Preuves et stockage

`python -X utf8 test/benchmarks/reports/service-provider-journeys-20261102/verify.py`
vérifie les octets retenus, sources, commandes, anciens outputs, issues, traces,
revues et métriques sans compiler. `archive.json` associe chaque nom logique à
son membre canonique dédupliqué. Le script de campagne utilise seulement
`tools/test/development.py --scope lab-shared-scene` avec trois chemins explicites
et les arbres configurés. Scratch plafonné à 16 Mio, sans SDK/binaire copié,
retiré après vérification exacte. L’absence finale de `/tmp` ne démontre pas sa
rétention historique complète. Voir `storage.json`.
