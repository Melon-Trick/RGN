# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19d : choix des ports et raffinement à la demande

### Contexte et exigences

U08 demande des destinations lointaines avec des données détaillées
bornées par agent. Le [relais T19c](docs/kernel.md#native-moving-regional-handoff)
libère les anciennes régions après un raccord observé, au repos ou en
mouvement. La suite de ports vient encore de l'hôte. Le noyau doit pouvoir
choisir un itinéraire abstrait et raffiner ses étapes avec les mêmes
fournisseurs Ground et Volume, sous les contrats de mouvement U19–U21.

### Travail et critères de fin

1. Auditer `SearchSpace`, les chemins du registre statique et
   `RegionalMovementWindow`. Définir comment l'hôte fournit une topologie
   légère, dirigée et versionnée, avec identités stables, ancres complètes,
   coût abstrait et disponibilité explicite. Deux ports d'une même région
   peuvent mener à des mouvements et à des issues différents.
2. Chercher une suite de ports sous crédits et plafonds explicites.
   Distinguer coût abstrait et coût de la trajectoire validée. Séparer
   couverture partielle, clôture, limite de recherche et résultat périmé.
   Une destination située dans la région finale doit faire l'objet d'un
   raffinement jusqu'à son ancre, y compris quand le trajet est entièrement
   dans la région de départ.
3. Raffiner par le builder physique existant et transmettre au plus une
   fenêtre suivante au propriétaire actif. En cas de fermeture d'un port
   ou de révision, vérifier une alternative disponible ou rendre un motif
   explicite et respecter le repli déjà admis. Une préparation refusée
   faute de crédits ou de données ne démontre pas qu'un passage est fermé.
4. Qualifier trois à cinq catégories ciblées sous Windows, Linux et
   ASan/UBSan. Couvrir deux ports alternatifs, détour et arrivée observée,
   fermeture ou révision, et mesurer séparément la mémoire des résumés
   et celle des détails lorsque la distance augmente.

### Sources à confronter

- Les transitions entre clusters permettent de choisir des sous-problèmes
  puis de détailler leurs mouvements à la demande. La qualité dépend du
  choix et de la représentation des entrées. Les résultats de HPA* sur
  grilles ne prouvent pas un coût global physique pour RGN.
  [Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near_optimal_hierarchical_path-finding_HPA.pdf).
- Les liens intertuiles et les références locales sont un précédent pour
  séparer les identités des régions et des passages. Le versionnement et
  la cohérence des états physiques restent propres au contrat RGN.
  [Detour, DetourNavMesh.h](https://recastnav.com/DetourNavMesh_8h_source.html).
- L'évaluation différée sépare la recherche des contrôles d'arêtes coûteux.
  Les garanties de coût de LazySP supposent une sémantique précise des
  estimations et des arêtes évaluées. Les résumés hôtes ne fournissent pas
  cette garantie par défaut.
  [Dellin et Srinivasa, LazySP](https://personalrobotics.cs.washington.edu/publications/dellin2016lazysp.pdf).
- La réparation sur graphe dynamique réutilise l'information quand les
  modifications sont explicites. Elle motive l'audit du registre
  incrémental existant. Son coût et sa pertinence face à un petit graphe
  régional doivent être mesurés.
  [Likhachev et al., AD*](https://www.cs.cmu.edu/~ggordon/likhachev-etal.anytime-dstar.pdf).

### P01 — Une fenêtre locale pour l'arrivée

`SearchQuery::copyPath` conserve les identifiants d'état et d'action
sous la révision de la recherche, avec le coût de chaque préfixe. La
sélection globale pourra conserver ces références légères. Il faut
d'abord pouvoir raffiner le segment entre deux ancres de la même région.
`RegionalMovementWindow` charge alors une seule région, sans port, avec
les deux ancres sous la même révision. Le transport d'état et d'action
réutilise la vue d'une source de `JoinedMovementSource`. Le builder
physique et le relais continuent à posséder le guide et la fenêtre.

Réutiliser un deuxième emplacement aliasé créerait un espace d'IDs
superflu et ferait apparaître des états dupliqués. Passer directement la
source locale au builder perdrait le transport dans le repère physique
et le propriétaire de la fenêtre. Distinguer l'arrivée locale du passage
est cohérent avec la séparation entre raccords et géométrie interne de
Detour, le raffinement du cluster de destination de HPA* et l'usage de
repères locaux puis globaux dans VDB. Ces références n'impliquent aucun
nouveau modèle physique ni la qualification de toutes les transformations.
[Detour](https://recastnav.com/DetourNavMesh_8h_source.html),
[Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near_optimal_hierarchical_path-finding_HPA.pdf),
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

### Validation de P01

Le [lot D92](docs/kernel.md#regional-local-destination) qualifie une arrivée
locale Ground et Volume, seule puis après deux relais à vitesse non nulle.
Les deux ancres utilisent une seule acquisition, et le second espace
d'IDs ne se résout pas. Une destination identique au départ exige
l'observation exacte du corps. Les 30 tests ciblés passent sur les deux
OS, et les quatre nouvelles catégories sous ASan/UBSan.

### P02 — Le registre statique choisit, la topologie résout le passage

La topologie de ports exposera une vue `SearchSpace` propre à la requête.
Le registre existant choisira la suite avec ses crédits, ses plafonds,
ses statuts et sa sémantique de coût abstrait. Les états identifient des
ancres et les actions des passages dirigés, y compris des actions
parallèles. L'hôte fournit ces résumés sous une révision qui couvre le
profil, le but et les liaisons disponibles. La copie bornée des pas de
recherche suffit à conserver le parcours. Le chargement natif est différé.

Une résolution d'étape contrôlera la révision avant et après les
consultations d'ancres et la résolution de l'action orientée. Une étape
intra-région produit une fenêtre locale. Une étape inter-régions exige
un port explicite. Le cas d'un seul état passe par la même validation
d'arrivée locale. Les coûts et la couverture de la topologie concernent
le graphe déclaré. Le builder continue à décider si le mouvement est
réalisable et si sa géométrie est disponible. Une limite de budget ou une
donnée absente ne ferme pas une liaison. Rechercher une alternative après
un refus physique certain demandera une exclusion explicite, sous le
budget restant, sans modifier le snapshot partagé.

Un solveur régional spécialisé répéterait la sélection de stratégie,
les plafonds et la reconstruction de chemin. Une validation exhaustive
des ports chargerait le détail avant de savoir quelle étape préparer.
Le premier raccord repart du registre statique. Une réparation D* Lite
serait pertinente avec des changements complets et stables. Elle exige
les arcs entrants et une mesure du coût de conservation de la session.
HPA* motive les sous-problèmes, A* le domaine de coût du graphe déclaré
et LazySP la séparation entre sélection et évaluation coûteuse. Le
choix des résumés et l'exclusion des refus ne donnent aucune borne
automatique sur l'écart au meilleur trajet physique.
[HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Hart, Nilsson et Raphael](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf),
[Dellin et Srinivasa, LazySP](https://arxiv.org/abs/1603.03490),
[Koenig et Likhachev, D* Lite](https://publications.ri.cmu.edu/d-lite).

La résolution prend le rapport et les pas copiés, un indice, le corps
et une révision de fenêtre distincte. Elle contrôle le format de l'étape
en temps constant puis consulte au plus deux ancres et une action.
Le chemin compact reste possédé par l'appelant sous son plafond de copie.
Les consultations utilisent un quota scratch explicite et les crédits
cumulés. Aucun fournisseur de géométrie n'intervient à ce stade.
Vérifier la provenance de tout le chemin à chaque pas coûterait O(P)
par étape pour P états. Le contrat exige donc le chemin copié du même
rapport. La résolution vérifie le pas demandé, la révision et la forme
de sa liaison avant de rendre une demande sans effet physique.

### Validation de P02

[D93](docs/kernel.md#regional-route-topology) qualifie le choix de deux
ports parallèles, la résolution et l'arrivée observée Ground et Volume.
La nouvelle recherche après fermeture publiée choisit un port alternatif
physiquement préparé. Les résumés culminent à 800 puis 1 696 octets sur
4 et 12 fenêtres. Le pic physique reste à 93 888 octets Ground et
12 136 Volume. Les 34 tests ciblés passent sur les deux OS et quatre
catégories sous ASan/UBSan. La topologie reste fournie par l'hôte.

### P03 — Rechercher une alternative après un refus de détail établi

Le premier recalcul utilisera une vue de requête qui écarte des arcs
orientés par `(origine, destination, action)`. Cela permet de garder
un autre port entre les mêmes ancres. La liste d'exclusions est
explicite et bornée. Elle est liée à la topologie, au corps et au
monde physique qui ont établi le refus. Le `noPath` de la recherche
locale sous couverture complète est la preuve de refus dans ce modèle.
Une limite, une absence de données ou une révision périmée conservent
leur propre statut. Le registre reprend sous les crédits restants.

Le recalcul avant admission peut remplacer le prochain guide à préparer.
Après admission, le protocole de reçu et de freinage de T19c reste
propriétaire de la transition. Une recherche ne reprend que depuis un
état observé admissible. Modifier la topologie partagée propagerait un
refus propre à une requête. Maintenir une session incrémentale est une
alternative lorsque les révisions publient des changements complets.
Le raffinement de HPA* et la séparation des évaluations de LazySP
motivent l'exclusion locale. D* Lite motive une mesure séparée avant de
retenir un état de réparation par agent. Ces méthodes ne certifient
aucun mouvement au-delà de la preuve physique déjà exigée par RGN.
[HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Dellin et Srinivasa](https://arxiv.org/abs/1603.03490),
[Koenig et Likhachev](https://publications.ri.cmu.edu/d-lite).

La vue de recalcul emprunte un espace fixe d'arcs triés et le même
budget que le solveur et le raffinement. Chaque exclusion avance sa
révision de requête, sans modifier celle de la topologie. Le builder
lie une tentative à l'arc choisi et conserve cette provenance jusqu'au
rapport terminal. Seule cette tentative peut fournir le `noPath`
nécessaire à l'exclusion. Une révision physique ou topologique changée
invalide toute la vue. Le suivi d'une tentative réutilise les tranches
du plan existant. L'hôte appelle explicitement l'exclusion et la nouvelle
recherche, puis utilise l'admission existante pour vérifier la frontière.
Un rapport détaché ne suffirait pas à établir que l'arc et le corps ont
été évalués ensemble. Une table copiée par requête doublerait la topologie.

### Validation de P03

[D94](docs/kernel.md#regional-route-repair) recalcule dans Ground et Volume
après le refus du port préféré de la deuxième fenêtre. Le port parallèle
est préparé et le relais conserve l'autorité après vérification de l'état
observé. Deux refus locaux établis épuisent les deux ports. La géométrie
manquante, les limites et la révision périmée gardent des statuts propres.
Les 38 tests ciblés passent sur Windows et Linux, et les quatre catégories
du lot passent sous ASan/UBSan. Les critères T19d sont couverts dans le
corpus régional. La qualification à plus grande échelle reste distincte.

### Prochaine action

Consigner la clôture de T19d et ouvrir la qualification des distances,
de la précision et des transitions de domaine sur le parcours régional.
