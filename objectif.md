# Objectif RGN

Le [backlog](remaining.md) conserve les qualifications et les exigences
U27 et U28 encore ouvertes. Le bilan transversal de performance reste
dans cet objectif Codex après leur réalisation.

## Tâche courante — T178 — Sélection de destinations U27

### Contexte

Le [cahier des charges](cahier_des_charges.md) demande de filtrer et comparer
des positions candidates à partir de leur accessibilité physique, du coût
du trajet et des observations applicatives. La demande conserve le profil,
la géométrie, les mouvements de l'hôte et les budgets communs. Le résultat
de classement permet de choisir une destination avant d'engager le mouvement.

### Décision, alternatives et limites

La première tranche native partage la file et la relaxation du Dijkstra
existant. Elle part d'un état physique canonique unique et relève le coût
d'une cible lorsque sa distance devient définitive. Le calcul emploie les
arcs dirigés de `MovementSearchGraph`, avec la préparation physique et la
préférence de corridor déjà sélectionnées. Les coûts nuls restent admis.
Le service termine quand toutes les cibles admises ont une distance
définitive ou quand la frontière est épuisée.

L'application fournit des observations immuables pour la révision de la
demande. Elles peuvent exclure une cible ou ajouter un coût terminal explicite,
fini, non négatif et dans l'unité de l'objectif de la recherche. Le coût de
trajet et l'apport de l'application sont exposés séparément. Le classement
additionne les deux avec les coûts exacts utilisés par le noyau et départage
les égalités par l'identifiant stable du candidat. Les observations
applicatives ne modifient ni les arcs physiques ni les capacités du corps.

Le résultat distingue l'exclusion applicative, l'absence d'une cible et
l'inaccessibilité constatée sur un graphe couvert. Manque de données, révision
périmée et limites de travail ou de mémoire interrompent explicitement le
classement. L'opération utilise les quotas existants. Ses données propres
sont bornées par le nombre de candidats et partagent la recherche entre
toutes les cibles. La première tranche prend des états canoniques.
La composition raccordera les positions aux sources Ground, Volume et
mixtes sous leurs règles de couverture. La préparation du parcours choisi
et son admission restent sous les propriétaires existants.

Répéter A* par cible revisiterait les arcs communs et répéterait les
validations hôtes. Un champ inverse sert plusieurs origines pour une même
destination. Un arbre complet conserve des données inutiles une fois les
coûts demandés connus. La recherche partagée se limite au modèle d'état
disponible et à son coût additif. Une décision qui dépend de l'histoire du
trajet nécessite que celle-ci soit représentée dans l'état ou par un autre
contrat. L'itinéraire partiel et sa reprise relèvent de U28.

[Dijkstra, coûts minimaux et relaxation](https://doi.org/10.1007/BF01386390) ·
[Boost Graph, événement de sommet extrait](https://github.com/boostorg/graph/blob/develop/include/boost/graph/dijkstra_shortest_paths.hpp) ·
[OMPL, coûts additifs et objectifs composés](https://ompl.kavrakilab.org/optimalPlanning.html).

### Validation et prochaine action

- Comparer chaque coût établi à une recherche indépendante sur la même
  révision, y compris arcs orientés, coûts nuls et égalités.
- Exercer le filtre hôte et le coût terminal sans modifier la faisabilité.
- Distinguer l'absence, la déconnexion couverte et les données manquantes
  ou périmées.
- Vérifier temps de travail, mémoire bornée, identité des cibles et résultat
  cohérent en cas d'épuisement d'un quota.
- Vérifier le raccord des positions sur les domaines physiques puis les
  consommateurs DSL C++, Java et Studio. Comparer le travail et la mémoire
  pour plusieurs destinations à des recherches indépendantes.

Commencer par la remontée des distances définitives dans le backend
commun et la qualification native sur le graphe physique. Ajouter ensuite
la résolution des positions dans la composition avant de projeter le
contrat dans les bindings et dans Studio.
