# Topologies partagées des routes retenues — 28 septembre 2026

La copie d'un contexte LPA*/D* Lite conserve des coûts et une frontière
indépendants, mais partage désormais les publications et les indices immuables
du graphe. Les snapshots de connectivité gardent leur propriétaire : remplacer
ou vider un graphe ne détruit pas les captures encore utilisées. La préparation
incrémentale réutilise les indices et adjacences de cette même publication.

L'API C++/C/Java et les builders ne changent pas, ABI **1.112**. Studio utilise
déjà ces copies pour reconstruire les destinations dans son worker. La copie
alloue maintenant O(V) pour ses états mutables ; elle ne recopie plus les arêtes.
Les appels restent sérialisés par contexte, les graphes entre contextes sont
immuables et les remplacements conservent leurs générations indépendantes.

## Mesures reproductibles

Huit alternances avant/après par corpus, sur le même exécutable de charge
compilé avant optimisation et sur le candidat. Chaque version exécute
86 272 requêtes au total : Ground/Volume, LPA*/D* Lite, deux distributions/sens,
mondes originaux/modifiés, lots de 1, 16, 64 et 256. Le protocole compare les
statuts, nœuds, arêtes, expansions/réutilisations et les captures de chemins
exportées. Ces captures restent identiques octet pour octet.

![Copies avant et après partage](copy.png)

Médianes des copies avant réparation du monde modifié :

| Cas | Allocation avant → après | Temps avant → après |
| --- | ---: | ---: |
| Dungeon Ground | 76 344 → 10 288 octets | 0,0310 → 0,00495 ms |
| Dungeon Volume | 17 198 184 → 340 984 octets | 5,17745 → 0,08730 ms |
| Undulating Ground | 151 128 → 17 776 octets | 0,06250 → 0,00595 ms |
| Undulating Volume | 7 291 192 → 195 184 octets | 2,29775 → 0,04345 ms |

Il s'agit d'allocations scalaires cumulées, pas de RSS ou de mémoire de pointe.
La réduction sur Dungeon Volume atteint **98,0 %**. Les temps sont des mesures
appariées descriptives ; ils ne certifient pas l'horloge ni un gain universel.
La matérialisation des chemins conserve son coût : le partage optimise la copie
et une partie des captures, sans promettre d'accélérer toutes les requêtes.

Un contrôle CTest exige désormais au plus `65 536 + 128 × nombreDeNœuds` octets
pour la copie dans les fixtures sans callbacks allouants. Le contrôle appliqué
aux mesures précédentes refuse 96 observations ; aucune nouvelle copie ne le
dépasse. La suite conserve aussi la réparation bornée d'une frontière copiée,
l'indépendance après changement de terrain et la survie après destruction du
contexte d'origine.

## Portée

Validation finale : **241/241** tests Windows, Python et Java/publication en
**427,66 s** après reprise ; le build incrémental prend 0,55 s. Le profil minimal
passe ses quatre contrats incrémentaux/CBS en 33,04 s, compilation comprise.
Quatre unités passent clang-tidy. Les trois clones historiques d'imports Java
restent inchangés ; jscpd échoue donc toujours à son seuil brut zéro.
Les cinq comparatifs `advanced-runtime`, `runtime-scalability`,
`navigation-engine`, `registry-pipeline` et `multi-domain` passent contre la
référence `209a4af3`, avec huit alternances et les seuils inchangés. Cela ne
clôt pas la dette d'horloge REG-002.

Les rapports incluent les huit alternances, empreintes binaires, sources, CSV,
captures et journaux. Le rapport global interrompu par le crash reste conservé
séparément de sa reprise. Les preuves de validation sont détaillées dans le
manifeste ; une campagne partielle ne vaut pas un succès global.

Le ledger mémoire complet des graphes fins reste à raccorder : partager une
allocation ne suffit pas à l'imputer au budget de l'hôte. Les grands volumes
adaptatifs, la foule physique, les actions réservées restantes, les formations
maintenues/CBS physiques et le backend GPU restent ouverts. Aucun ticket global
n'est clos par cette optimisation.
