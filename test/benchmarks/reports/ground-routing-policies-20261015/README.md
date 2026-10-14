# Ground : politiques de foule et arrivées réservées

PLAN-001, 15 octobre 2026, heure de Paris. Deux nouveaux contrats protègent
douze petits groupes : passage, trou et flux opposés, quatre/huit agents,
avec et sans congestion. Le garde Windows passe **12/12 CTests**, anciens
consommateurs compris. Aucun changement natif, ABI, défaut ou quota livré.
Les neuf blocages historiques à 64 restent ouverts.

## Périmètres mesurés

| Catégorie | Résultat | Portée |
| --- | --- | --- |
| Garde permanent Windows GCC13 Release | 12/12 CTests ; partage final des fixtures 3/3, inclus dans ces douze | Douze petits groupes ajoutés, anciens ordres, régions finales et raccords conservés ; oracle et configuration trafic vérifiés |
| Politiques sur le runner livré | 14/36 groupes arrivés | Trois géométries × trois populations 4/8/16 × quatre politiques ; tous les rapports négatifs conservés |
| Maintien privé d'un détour recertifié | 34/47 → 4/47 ; 30 réussites perdues, aucun gain | Prototype rejeté ; 11 pilotes et 36 variantes de dynamique, transformation et ordre |
| Approches finales privées | 1/9 groupes arrivés | Flux opposés à quatre : 0/4 → 4/4 ; huit autres refus, prototype non intégré |
| Horizon de départ diagnostique | 0/3 groupes arrivés | Plafond explicitement dérivé d'un trajet prédit entier ; aucune modification des tests d'acceptation |

Les 36 politiques comparent suivi local, congestion, priorité et CBS borné.
Suivi local et congestion réussissent chacun 7/9 cas : quatre/huit sur les trois
terrains et seize dans le passage. Trou et flux opposés à seize stagnent.
Les dix-huit variantes réservées refusent avant le mouvement : leurs audits
ne vérifient que l'état initial. Les 47 essais de maintien du détour exécutent
leur simulation et passent l'audit de balayage, malgré leurs régressions de progression.
Dans les neuf approches finales, seul le groupe arrivé constitue une exécution
réservée complète ; ses quatre trajectoires passent l'audit indépendant.

Les simulations gardent 1 800 pas, le timeout de processus de 120 s et les
watchdogs d'origine. Le pilote CBS borné choisit explicitement facteur 1,25,
1 s et 64 Mio ; la priorité et les quotas de préparation restent configurés
dans leurs entrées. La physique hôte reste `not_simulated`.

## Pourquoi ces trois petits catalogues ne peuvent pas être admis

L'observateur lié au bon objet de simulation conserve exactement les champs
natifs hors durées sur les trois scènes à quatre. Il capture chaque position
terminale effectivement prédite, avant la recherche. La marge configurée vaut
0,05 m par corps : le rayon réservé est `rayon du corps + marge`.

Une combinaison finale sans chevauchement est une condition nécessaire lorsque
tous les acteurs restent garés. L'énumération exhaustive des options capturées
donne les résultats suivants ; elle ne recherche pas de nouvelles trajectoires.

| Catalogue à quatre | Combinaisons | Combinaisons finales disjointes | Meilleure séparation minimale après rayons réservés |
| --- | ---: | ---: | ---: |
| Passage | 1 | 0 | −0,473767 m |
| Trou | 256 | 0 | −0,677912 m |
| Flux opposés | 1 | 0 | −0,006614 m |

Les alternatives du trou produisent plusieurs chemins mais se rabattent sur
deux groupes de positions finales proches. Les deux autres catalogues ne
conservent qu'une route par acteur. Allonger les départs ne crée aucune nouvelle
position terminale : les trois essais de cet horizon restent refusés.
Cette preuve concerne ces catalogues finis et leur marge, pas toutes les
solutions continues dans les régions d'arrivée de 5 m.

[Positions capturées et calcul exhaustif](terminal-packing.json) ·
[recalcul indépendant](verify_terminal_packing.py) ·
[politiques et refus](policy-results.json) · [horizons explicites](horizon-results.json).

## Essais écartés et prochaine correction

Le maintien du détour garde seulement une cible géométrique et recertifie chaque
commande ; ses contrats physiques et de préparation asynchrone passent.
Il fait néanmoins perdre ellipse, deux buts et petits groupes. Le code livré
reste celui de la référence ; aucun état persistant supplémentaire n'est intégré.
[Pilotes](rejected-retention-pilots.json) · [variantes](rejected-retention-variants.json).

Le second prototype ajoute des approches intermédiaires dans la région finale,
en conservant le but et la tolérance du contrôleur. Il conserve la certification
de support et la publication CBS. Il débloque les flux opposés à quatre en
sélectionnant les options `[0, 0, 2, 0]`, mais refuse les autres groupes ; les
trois scènes du trou refusent une prévision au quota existant.
Sa composition reste dans une copie privée de Studio : **ne pas l'intégrer ainsi**.
Il manque le contrat natif partagé, l'admission complète des allocations,
la préservation de toute provenance de route et la parité Engine/C/Java/Studio.
[Résultats complets](regional-results.json).

![Essai privé, quatre agents seulement](regional.png)

Vert : arrivé ; rouge : échec ; ocre : non terminé ; cercle pointillé : région
finale. Axes et échelles identiques, traces natives, image inspectée. Ce succès
isolé ne clôt aucun blocage historique.

Prochaine action : produire des approches finales réellement distinctes et
compatibles dans le service natif propriétaire, puis traiter les dépendances
des flux opposés. Conserver la stratégie de catalogue sélectionnable, les
certificats, les budgets et les publications transactionnelles séparés.
Les travaux sur [ORCA et MAPF local](https://arxiv.org/abs/2107.00246) et
[les dépendances spatiales coopératives](https://arxiv.org/abs/2606.22757)
éclairent cette séparation ; leurs résultats ne qualifient pas nos corps avec jerk.

## Reproduction et limites

`crowd_matrix.py --agents 4 --agents 8 --traffic` utilise le générateur partagé.
La collecte et le routage par acteur sont activés explicitement ; le garde
exige leur exercice quand la durée atteint l'intervalle configuré. Sans ces
options, les scènes historiques restent identiques. Huit contrôles Python de
fixture/oracle et six contrôles du sélecteur de développement passent.
Les types Java, packages et algorithmes natifs ne changent pas.

La dernière qualification Studio complète demeure le lot précédent à 104/104 ;
ce lot ajoute deux contrats et rejoue seulement son scope de douze.
Les [deux profils CPU du code livré](../ground-discrete-rejoin-20261014/README.md)
restent les profils actuels du noyau inchangé : aucun nouveau gain CPU revendiqué.

Les archives contiennent entrées, rapports natifs, sorties, recettes, sources
privées et garde Windows. Le premier observateur n'avait pas remplacé l'objet
dans l'archive liée : il est retenu séparément et ne fournit aucune observation.
Les premiers échecs de montage du prototype de maintien étaient des erreurs
d'includes/signature de test ; leurs logs complets ont été remplacés lors du
second build. Ils ne sont pas présentés comme des résultats comportementaux.

[Identités et validation ciblée](summary.json) · [manifestes SHA-256](manifest.json) ·
[vérification après lecture des archives](verification.json).
PLAN-001 et ARCH-001 restent ouverts ; boîtes et corps inclinés/mixtes non
qualifiés par l'oracle de sphères, aucun progrès universel démontré.
