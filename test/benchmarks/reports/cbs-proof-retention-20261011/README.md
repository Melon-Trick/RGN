# CBS : conserver les preuves et propager les retards liés

**11 octobre 2026 · PLAN-001 / ARCH-001 · base `b073145a`.**
Noyau C++ maison isolé, sans bibliothèque externe ni activation en production.
Les dix bornés/216 arrivées du [moteur livré](../cbs-entry-slope-20261011/README.md)
restent la référence datée. **Les huit grands exacts restent ouverts.**

## Corrections retenues dans le prototype

Le catalogue désactivait définitivement le garde du seuil précédent : ses lemmes
de coût devenaient satisfaits et inutilisables. Les seuils sont désormais immuables,
réutilisés à identité égale et reliés par leurs implications d'ordre. Une requête
impossible ne restreint pas définitivement les suivantes. La régression à32
répétitions échoue avant ;1024 répétitions passent après sans hausse du pic PMR.

La théorie anticipe un cycle positif avant de choisir sa direction. Elle comptait
aussi seulement le retard du sommet directement concerné : la forêt de prédécesseurs
certifiés permet de compter ses descendants, sans ajouter de contrainte supposée.
Le coût de cette construction est admis, le calcul évite les multiplications
débordantes, et les raisons comprennent le garde du seuil et les faits actifs.
Les six chaînes prennent une décision avant, zéro après ; les36 contrôles de
cycles distinguent positif, nul et négatif dans les deux ordres et deux échelles.

La sélection des branches utilise une file possédée sous `ActivityDecisionQueue`.
Les événements périmés sont invalidés lors du retour arrière, y compris quand un
parent conditionnel se réactive. Une implémentation linéaire indépendante vérifie
le même ordre de décisions et les mêmes modèles. Les bornes de paires réutilisent
des versions exactes de routes, des snapshots de contraintes et le quantum ;
l'affectation commune est réutilisée seulement si toutes ses pondérations sont
inchangées. Les sommets sans poids sont exclus du calcul, et les combinaisons
dont le coût unaire suffit sont coupées avant le parcours des bandes.

Recherche booléenne, théorie temporelle, catalogues/composantes et services
d'objectif gardent leurs contrats distincts. `Catalog` reçoit le backend et le
registre de seuils par composition ; `Temporal` reçoit la stratégie de borne
et le calcul de descendants sous `CertifiedCostCone`. Travail emprunté synchrone,
stockage PMR local à la requête, aucune géométrie recopiée dans la théorie.
Ces sources restent une référence diagnostique optionnelle dans `producers.zip`.
Aucun fichier de production ou point d'entrée actif n'est retiré par ce lot.

## Cinq catégories de contrôle

1. **Oracles et consommateurs privés.**12000 modèles booléens,60000 requêtes
   sous hypothèse et12000 ajouts incrémentaux ;30000 optimalités et90000 seuils
   froids face à l'énumération indépendante.720 étapes de fusion et2160 seuils,
   permutations d'acteurs et facteurs1/1000000000. Ce périmètre conserve les
   anciennes régressions du catalogue ; il ne remplace pas le corpus Recast.
2. **Propagation et raisons.**Trois contrôles rouges conservés : croissance à
   seuil égal, décision sur cycle positif, décision sur les six chaînes liées.
   Sept fixtures vertes sous GCC13 Release et Clang22 ASan/UBSan ; chemins
   partagés, absence de fuite entre seuils,36 contrôles de cycles et six chaînes.
3. **Substitution et mémoire.**90000 requêtes avec5906 activations conditionnelles
   comparent la file heap à la sélection linéaire et à l'oracle CNF.28800 comparaisons
   confrontent le cache de bornes à un calcul frais après mutation des routes,
   bandes, ordre et quantum, avec répétitions et préfixes impossibles. Les propriétaires
   sont libérés ; les pics mesurés sont PMR, pas RSS.
4. **Admission et architecture ciblée.**120 préfixes de travail local et256
   préfixes du parent, refus mémoire à un octet, nombres extrêmes et phases du
   catalogue passent. Aucun refus n'est transformé en UNSAT et le refus du parent
   ne donne aucun crédit local. Complexité cognitive du noyau Release≤25 ;
   ce contrôle exclut les fixtures aléatoires et ne qualifie pas l'architecture globale.
5. **Grandes entrées et composition physique refusée.**Huit modèles normalisés
   restent refusés à1M. Ils prouvent leurs coûts de référence avec100M autorisés,
   en1,526–14,889M unités privées. Le candidat final refuse les quatre replays
   physiques sous caps originaux, dont deux bornés que la référence livrée termine.
   Les essais intermédiaires et leurs régressions sont conservés :8/10 bornés,
   puis refus des variantes ordre/repère, y compris en traitant un seul conflit.
   L'audit de sécurité avec zéro arrivée ne constitue pas un succès de progression.

![Rejeux natifs aux quotas d'origine](native-refusals.png)

Bleu : arrivée vérifiée dans le rapport natif ; rouge : refus au quota.
Échelle commune, mêmes réglages conservés. Headless Studio Windows x86_64/GCC13
Release ; simulation physique hôte et GUI interactive non qualifiées.

## Mesures finies et limite décisive

| Catalogue24 | Référence privée : unités | Noyau retenu : unités | Coût entier prouvé |
| --- | ---: | ---: | ---: |
| Aller | 46305261 | 9231768 | 7409 |
| Retour | 24526206 | 10603020 | 7582 |
| Aller, corps mixtes | 10637031 | 3338410 | 8085 |
| Retour, corps mixtes | 3689539 | 1526257 | 8160 |
| Aller, ordre | 44679697 | 9439940 | 7409 |
| Retour, ordre | 54907310 | 13430107 | 7585 |
| Aller, repère | 48353331 | 14888787 | 7409 |
| Retour, repère | 40324988 | 12290442 | 7585 |

Les unités comparent les mêmes inputs/certificats finis et le même admissionnaire
privé ; elles ne sont ni une mesure CPU ni une preuve d'arrivée physique. Les
modèles peuvent changer à coût égal. La table montre un progrès du prototype,
**aucun passage des huit cas au budget initial**. Les bornes et la théorie
consomment encore la majorité du travail ; les compteurs détaillés couvrent
exactement le total. Le pic PMR final privé reste entre415359 et2024926 octets.

Deux autres directions restent écartées : OLL à cardinalités dans un solveur
unique et modèle de coût renforcé par certificats de paires. Le premier refuse
six modèles sur huit à100M, le second huit sur huit. Leurs sources et refus sont
retenus sans qualification d'optimalité générale. La propagation arrière et les
optimisations changeant défavorablement la recherche restent hors composition.
La formulation OLL a été confrontée à [Lazy CBS, ICAPS2019](https://pathfinding.ai/pdf/ghs-lcbsicbsulcg-icaps19.pdf) ;
l'article ne suffit pas à qualifier notre implémentation ni nos domaines physiques.

## Prochaine action et reproduction

Réduire les parcours répétés de la théorie et des bornes à partir du journal de
modifications, avec raisons exactes et attribution complète des lectures. Rechercher
un progrès aux caps initiaux sur les huit modèles et conserver les dix bornés
avant substitution. Puis qualifier objectifs/capacités, admissions de nœuds,
annulation, parité C++/C/Java/Studio et consommateurs historiques avant retrait
du moteur remplacé. Une campagne finie ne garantit pas toutes les situations.
PLAN-001 et ARCH-001 restent ouverts ; aucun ABI/mode public n'est ajouté.

`summary.json` relie métriques, sources et binaires ; `manifest.json` contient
les empreintes des fichiers et de chaque entrée des archives, dont le CRC est
contrôlé. Extraire `retained/` de `producers.zip` dans
`build/cbs-retained-cost-20261011`, puis `retained/replays-qualified/` de
`evidence.zip` au même endroit. `final_verify.py` rejoue les sept fixtures avec
GCC Windows ou Clang/ASan/UBSan sous WSL ; `review_core.py` vérifie le noyau à25.
Le `main-gcc.exe` produit lit chaque `model.txt` avec plafond1M ou100M.
Pour `final_replay.py`, copier les modèles100M et leurs logs de comparaison dans
`replays-heap-repaired/100000000/`. Les contrôles rouges sont conservés dans
`red/` et leur receipt ; leurs sources ne sont pas les sources finales.
Les compositions `native/` reprennent l'archive de validation identifiée dans
`baseline.json` et remplacent seulement l'objet CBS hors `main`. Les anciennes
archives et références de build restent des inputs, pas des branches à intégrer.
