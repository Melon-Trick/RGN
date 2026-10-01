# PLAN-001 — confrontation aux publications

Audit du 1er octobre 2026, code `cd4a3b7c`. Décisions de conception, pas preuve
que les algorithmes cités sont implémentés ni que leurs théorèmes s’appliquent
à notre moteur. [Résultats natifs : 18/27](../test/benchmarks/reports/crowd-maneuvers-20261001/README.md).

## Conclusion

La certification locale est une base utile, mais notre récupération actuelle
n’est pas une solution générale aux bouchons. Elle cherche un mouvement puis
un arrêt sans collision, individuellement, contre les prévisions déjà retenues.
Un groupe entier peut ainsi rester sûr et immobile. Multiplier les directions
instantanées ne fournit ni un plan de passage collectif, ni une garantie d’arrivée.

Il faut conserver les certificats de corps, terrain, accélération et jerk,
et ajouter une coordination persistante qui choisit **qui passe, où les autres
attendent, et comment chacun reprend**. Les résultats doivent distinguer sécurité,
faisabilité du prochain pas, progression et arrivée.

## Comparaison avec les sources primaires

| Travail | Apport et hypothèses pertinentes | Conséquence pour le projet |
| --- | --- | --- |
| [ORCA — van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) | Évitement réciproque par contraintes de vitesse et optimisation locale. La page des auteurs présente des conditions suffisantes d’absence de collision. | Ne pas présenter notre admission de freinage comme une preuve de convergence d’ORCA. Dans la matrice, le mode physique sélectionné est `reciprocalBraking`, pas le mode ORCA. |
| [AVO — van den Berg et al., ICRA 2011](https://gamma-web.iacs.umd.edu/AVO/) | Intègre la transition des vitesses sous contraintes d’accélération ; ce n’est pas un simple écrêtage a posteriori. | Notre état inclut aussi l’accélération et une limite de jerk. Une trajectoire géométriquement libre doit passer notre intégrateur et son certificat physique avant publication. Ne pas importer une garantie AVO sans vérifier le modèle. |
| [IMPC-DR — Chen, Guo, Li, version 2024](https://arxiv.org/html/2202.06071v4) | Sépare faisabilité récursive et résolution des blocages. Optimise des trajectoires sur un horizon avec un mécanisme adaptatif de détection/résolution. Modèle double intégrateur, échanges d’informations idéalisés et conditions sur les cibles. | Le freinage complet est un repli de sécurité, pas un objectif de progression. Une préférence tangente sans mémoire peut osciller. Notre sélection gloutonne de commandes n’est pas cet algorithme MPC. |
| [Planification en environnement dense — Chen et al., 2023](https://arxiv.org/html/2210.04231v2) | Construit des corridors sûrs en ligne et combine priorités dynamiques et règle de passage. Les obstacles statiques rendent insuffisante une perturbation conçue pour l’espace libre. | Les manœuvres doivent être générées dans le support accessible de chaque agent. Un détour local ne doit pas sortir du corridor capturé, ni traiter le vide comme un voisin mobile. |
| [SIPP — Phillips, Likhachev, 2011](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) et [SIPP avec contraintes kinodynamiques — Ali, Yakovlev, 2023](https://arxiv.org/abs/2302.00776) | SIPP représente les disponibilités temporelles par intervalles. La seconde publication traite explicitement l’accélération et la décélération ; elle montre la limite de l’hypothèse d’arrêt instantané du SIPP original. | Réutiliser les réservations et durées de mouvement réelles. Attendre nécessite un état d’attente physiquement atteignable, pas une vitesse mise à zéro. Ces publications ne couvrent pas automatiquement nos modèles avec jerk ou actions personnalisées. |
| [CBS — Sharon et al., AAAI 2012](https://ojs.aaai.org/index.php/AAAI/article/view/8140) | Recherche à deux niveaux : contraintes entre agents et recherche individuelle. | Conserver la séparation coordination/recherche/exécution. Un succès sur un graphe ne remplace pas le certificat des corps et horaires effectivement exécutés. Notre CBS borné peut refuser faute de budget. |
| [PIBT — Okumura et al., AIJ 2022](https://kei18.github.io/pibt2/) | Priorités adaptatives, héritage et retour arrière pour des mouvements sur graphe. La garantie d’arrivée demande notamment que chaque paire de sommets adjacents appartienne à un cycle simple. | Option intéressante pour une stratégie de coordination extensible ; aucune garantie universelle à revendiquer dans un cul-de-sac ou sur un navmesh continu. Ne pas remplacer CBS par un nom d’enum sans adaptateur physique. |

## Ce que le code fait réellement

- `motion/avoidance/intents/strategies/stopping_forecast.cpp` construit un arrêt
  collectif, puis remplace des trajectoires une par une. Les propositions normales
  précèdent désormais les détours pour éviter la famine de budget.
- `stopping_detour.cpp` fournit six propositions bornées, sans plan de dégagement
  retenu entre deux reconstructions. Le propriétaire vérifie freinage et balayages.
- `reciprocal/reciprocal_braking_motion.cpp` borne l’approche radiale ; il ne
  choisit pas à lui seul un itinéraire collectif autour d’un groupe compact.
- `movement_prediction.cpp` anticipe certains refus de support. Un rejet du
  suivi doit être distingué d’une impossibilité de freinage : le diagnostic du
  contournement montre un raccord géométrique valide mais une accélération de
  suivi refusée à la frontière.
- `planning/coordination/mapf_conflict_search.cpp` et
  `reservation_batch_scheduler.cpp` existent. **Les scènes de la matrice ont
  leurs réservations et leur trafic désactivés** : elles isolent le suivi et
  l’évitement physique. Elles ne constituent donc pas un benchmark du CBS activé.
  Les variantes avec coordination seront des tests supplémentaires ; elles ne
  remplaceront pas ces contre-exemples.

## Vérification expérimentale des options existantes

La [campagne complémentaire](../test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md)
conserve douze essais sur les trois scènes bloquées, avec les budgets inchangés.
ORCA avec récupération certifiée, ORCA réactif seul, trafic et réservations
prioritaires ne résolvent aucun de ces trois cas dans cette campagne. La prévision
d’arrêt possède toutes les admissions dans la première variante : ce résultat
ne mesure donc pas ORCA seul. Le refus des réservations prioritaires ne prouve
pas l’absence de plan coordonné ; CBS n’a pas été évalué dans cette comparaison.

Le défaut de raccord suivi/freinage décrit ci-dessus est corrigé et couvert par
18 transformations avec un contrôle négatif. Les 27 cas restent à 18 arrivées
réussies : le défaut local corrigé et le blocage collectif sont distincts.

Un [contre-test natif de commandes couplées](../test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md)
confirme aussi une dépendance à l'ordre de sélection : 18/36 demandes arrière
restreintes alors que le mouvement simultané passe le même certificat physique.
Une admission collective immédiate corrige ce test, mais pas les scènes cibles
et réduit les arrivées du passage de 23 à 20. Ce prototype est **rejeté**.
Ce n'est donc pas une raison pour substituer un nouveau raccourci local à la
coordination persistante ; la sécurité d'une proposition n'établit pas sa qualité.

## Ordre de correction et contrat cible

1. Préserver la continuation physiquement certifiée quand un suivi géométrique
   instantané devient infaisable après évitement. Un freinage de repli ne valide
   pas l’arrivée et ne désactive pas la surveillance de blocage.
2. Décrire les dépendances entre agents à partir des **conflits prédits**, avec
   identités, révisions, contraintes actives et ressources bornées. Conserver
   une priorité/manœuvre jusqu’à sa réussite, invalidation ou échec explicite.
3. Choisir des positions de passage/attente atteignables ; réserver leurs
   occupations et intégrer leur exécution avec les contrats existants.
   Donner un droit de passage sans espace de dégagement ne résout rien.
4. Séparer une stratégie rapide locale et une escalade de coordination bornée.
   Réutiliser les planificateurs, registres, certificats, annulations et budgets
   existants. Une stratégie par unité, aucune branche selon le nom de scène.
5. Comparer les stratégies dans des variantes clairement étiquetées, avec mêmes
   géométries, capacités, observations et critères. Garder aussi les contre-exemples
   de l’évitement seul. Les échecs de recherche, refus physiques et expirations
   doivent rester visibles séparément.

## Validation attendue

Les neuf scènes dans les trois ordres, le catalogue Studio 24 scènes, le corpus
Recast et les mondes édités restent les gardes. Ajouter des permutations, rotations,
échelles, capacités hétérogènes, obstacles immobiles, destinations occupées et
perturbations d’observation. Vérifier les balayages entre frames, le terrain,
les vitesses/accélérations/jerks, les révisions, les ressources et le temps mesuré.

Un mouvement sûr mais perpétuellement arrêté échoue. Un agent déplacé hors de
son support échoue. Un budget épuisé n’est pas une absence de chemin démontrée.
Une nouvelle option de coordination ne transforme pas un ancien échec en succès.
