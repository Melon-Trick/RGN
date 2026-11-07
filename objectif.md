# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T30 — Admettre deux trajets régionaux à un passage commun

### Contexte et exigences

Le [banc T29](docs/kernel.md#shared-regional-residence) mesure deux
trajets intercalés sur le même atlas. L'ordre de ce banc maintient
déjà les corps séparés. Il reste à faire décider l'ordre de passage
par une admission physique dans un goulet commun. U02, U07 et U08
demandent une composition multi-agent qui conserve les quotas
régionaux, les mouvements fournis par l'hôte et une autorité par
corps.

Le curseur régional vérifie son permis de transfert. Le registre
coordonné règle séparément une preuve et ses effets physiques.
La proposition de renouvellement régional refuse une coordination
encore active. Le raccord doit donc spécifier l'ordre de règlement
et les preuves à conserver à la frontière.

### P01 — Raccorder la preuve de passage au mouvement observé

Réutiliser la [preuve de coordination](docs/kernel.md#coordination-slot-search)
et les permis d'exécution pour comparer les programmes préparés.
Borner l'admission au prochain passage partagé et à ses branches
de maintien ou de freinage. Le plan régional fournit le prochain
guide et l'identité de son port. L'autorité et l'hôte confirment
les effets et la libération. Un reçu inconnu garde le passage
occupé jusqu'au règlement. Le travail de planning et de physique
reste débité des grants existants.

Une réservation sur la seule géométrie ne couvre pas un corps
en mouvement ni son repli. Résoudre tout le trajet en espace-temps
augmenterait l'état et la résidence sans être nécessaire pour ce
premier passage partagé. Un agent local peut proposer une vitesse,
mais celle-ci ne suffit pas à admettre le mouvement dans le
goulet. La première preuve vise deux agents, avec un modèle
d'arrêt ou d'attente réellement fourni. Les cycles sur plusieurs
passages et l'échelle de production restent au backlog.
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., exécution à partir d'effets observés](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, possibilité de repli](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

### P02 — Deux permis pour une seule commande de transfert

Le propriétaire d'un guide peut déclarer qu'un transfert régional
exige un permis coordonné. La proposition explicite lie ce permis
à l'observation et à la durée de la première phase entrante. Elle
garde le permis régional et le même numéro de commande. L'hôte
valide la trajectoire exacte et la preuve des pairs avant effet.
Seul un reçu appliqué qui confirme les deux permis engage la
fenêtre suivante. Le permis coordonné continue de protéger les
avances de la phase entrante. En l'absence d'un permis exigé,
la voie ordinaire demande le repli sous l'autorité courante.

Écarter une seconde commande de coordination, le remplacement
d'un permis après émission et un rappel d'admission qui publierait
des effets pendant la préparation. Le noyau conserve les chemins
directs existants. L'hôte possède encore le snapshot, la preuve
des pairs et la décision atomique de publication. Le premier lot
qualifie ce protocole avant d'y raccorder l'ordre des deux corps.
[Phillips et Likhachev, fenêtres sûres](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., règlement des effets](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, repli physique](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

### P03 — Vérifier l'ordre à partir des phases et des maintiens

Le banc choisit les créneaux avec `CoordinationSchedule`. Deux
axes se croisent. Une destination proche de l'intersection
interdit l'un des deux ordres, et les deux traces simultanées
entrent en conflit. Le corps différé attend au repos avant son
départ. Avant effet, l'hôte vérifie la commande régionale exacte
et la trajectoire de maintien du pair sur l'intervalle commun.
Le calendrier préparé sert à choisir l'ordre. La preuve liée
aux observations et le reçu règlent la publication réelle.
Les mesures distinguent sélection, preuve d'exécution, registre
et résidence des fenêtres. Le banc couvre le passage déclaré,
avec corps de taille fixe et monde de test statique.
Un ordre par identifiant échoue après permutation des rôles.
Une comparaison des seuls endpoints manquerait le conflit en
cours de phase. Le contrôle continu conserve les bornes des
corps et le maintien pendant tout le créneau.
[Silver, recherche coopérative sous horizon](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Deux corps demandent le même passage. L'admission vérifie
   l'ordre à partir des trajectoires et confirme les deux arrivées.
2. Un changement de révision ou un retrait après préparation
   empêche un transfert périmé. Le freinage observé règle le
   propriétaire concerné.
3. Une confirmation inconnue conserve les preuves et les baux
   nécessaires, sans engager un passage incompatible.
4. Mesurer séparément les crédits de preuve, la résidence des
   fenêtres et la mémoire de la coordination sur le banc ciblé.

### Prochaine action

Le [transfert à deux permis](docs/kernel.md#coordinated-regional-transfer)
est raccordé au propriétaire régional. Construire le goulet à
deux corps sur ce protocole. Utiliser la preuve continue
existante sur la phase entrante effectivement préparée et sur
le maintien ou le repli du corps qui attend. Commencer avec
l'attente physiquement validée avant le départ du corps différé.
Le temps d'une autorité déjà engagée reste celui de son guide.
L'hôte ne peut ouvrir un passage concurrent qu'après l'effet
observé qui libère sa protection. Mesurer le coût de cette
preuve séparément de l'engagement du registre et du chargement
des fenêtres.
