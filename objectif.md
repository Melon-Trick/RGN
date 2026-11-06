# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19c : fenêtre régionale et raccord physique

### Contexte et exigences

Le cahier des charges demande des trajets très longs avec une quantité
bornée de données détaillées par agent. La [référence D85](docs/kernel.md#long-distance-baseline)
et l'[index D86](docs/kernel.md#ground-proposal-index) réduisent le travail
local mesuré. Le builder conserve encore le monde fourni et prépare toutes
les phases du trajet. Il faut pouvoir chercher et exécuter la prochaine
portion avec une fenêtre limitée, puis libérer ses données quand l'agent
a franchi un raccord observé. Les mêmes modèles, contraintes de corps
et règles d'admission doivent servir au sol et en volume.

### Travail et critères de fin

1. Auditer les propriétaires Ground, Volume et `JoinedMovementSource`.
   Définir une fenêtre régionale immuable, avec bornes, identités
   stables sous révision, couverture explicite et quotas de chargement/
   préparation. Distinguer une région manquante, une frontière fermée,
   un monde révisé et un refus de ressources. Garder le chargement
   explicite et les fournisseurs géométriques indépendants du planning.
2. Raffiner et préparer un passage dirigé à partir d'états canoniques
   dans une fenêtre locale. Réutiliser les providers et la validation
   commune, avec un lien dont le corps, la posture, la vitesse et le
   repère restent cohérents des deux côtés. Une absence de preuve ou
   un changement de révision doit empêcher l'admission du passage.
3. Qualifier la progression entre plusieurs fenêtres avec l'autorité
   existante et une observation de frontière. Mesurer la résidence et
   le travail en augmentant le nombre de régions à fenêtre égale.
   Utiliser une suite de ports déclarée par l'hôte pour isoler ce
   contrat. La recherche globale des ports aura sa tranche dédiée.
4. Qualifier trois à cinq catégories, dont des franchissements Ground
   et Volume, couverture/révisions et refus sous quotas. Vérifier
   l'exécution observée, la libération de l'ancienne fenêtre et les
   régressions directes sous Windows/Linux et ASan/UBSan.

### Sources à confronter

- Le maillage tuilé sépare références locales et identité de tuile.
  Adapter le principe aux révisions et à la disponibilité hôte.
  [Detour](https://recastnav.com/DetourNavMesh_8h_source.html).
- Les raccords locaux peuvent être raffinés au fur et à mesure. Le
  choix global des ports peut influer sur le coût et reste séparé
  de la preuve physique du segment.
  [Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf).
- Une hiérarchie volumique creuse sépare le repère d'index et la
  représentation du monde. Elle ne fixe pas la résidence du planning.
  [Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

### P01 — Deux sources régionales possédées, un raccord existant

Ground garde son maillage et son sampler. Volume garde son octree. Les
sources natives empruntent ces données, et `JoinedMovementSource` emprunte
les deux sources et la table des liens. `NavigationPlan` retire sa requête
après préparation. La séquence conserve les modèles et états physiques,
et l'autorité emprunte encore le monde, le quota et la ressource.

Une fenêtre de passage demande explicitement deux sources au fournisseur
hôte, par identité et révision attendues. Elle possède les deux résultats
et la description de l'unique port dirigé, sous un quota PMR commun de
chargement. Les objets partagés préexistants restent à la charge de
l'hôte. Le corps est commun. Les états désignés sont résolus dans le
repère physique par `JoinedMovementSource` et contrôlés dans les bornes
déclarées. Le port absent représente une frontière fermée dans la vue.
Une région absente, une révision différente ou un quota refusé interrompent
le chargement avec leurs statuts propres. Le solveur décide ensuite de la
connexité du graphe connu. Le monde contrôle toujours le balayage.

Charger toutes les régions retiendrait leur détail. Une carte globale de
ports pourrait choisir l'itinéraire mais ne prouverait pas le passage. La
fenêtre de deux régions isole la charge du prochain passage sans déplacer
la responsabilité de l'admission. Les IDs locaux restent dans le domaine
de révision de leur région. Les IDs composés ne sortent pas de la fenêtre.
Detour motive la séparation des références, HPA* celle du raffinement et
VDB celle du repère volumique. Les limites restent celles des sources
locales et du monde hôte, dont la couverture physique est distincte des
bornes de la fenêtre.

### Validation de P01

Le [lot D87](docs/kernel.md#regional-movement-window) qualifie le chargement,
le raccord préparé, les révisions et la libération des ressources au
chargement. Les 16 tests ciblés et les consommateurs des SDK passent
sur Windows et Linux. Les cinq catégories passent aussi sous ASan/UBSan.
L'exécution et la rotation des fenêtres restent dans T19c.

### P02 — Transférer la fenêtre au propriétaire physique existant

Le builder commun consomme une fenêtre et fixe son départ et son arrivée
aux états canoniques déjà résolus. Il transfère la fenêtre avec la séquence
à `MovementExecution`. Le plan régional ne détache pas sa séquence seule.
La fenêtre et le monde restent vérifiés avant l'admission et l'émission.
Les commandes de mouvement portent la révision régionale. L'hôte la
vérifie dans la même transaction que le corps et le propriétaire, puis
l'écho d'un reçu appliqué atteste ce contrôle. L'interruption reste
possible avec le monde physique courant, même après péremption.

L'état d'exécution existant décide de la libération. Une commande en
attente garde la fenêtre. Une fin résolue et sans autorité la rend. Une
arrivée réussie expose l'observation du reçu, y compris la vitesse réelle,
pour le prochain passage. Un échec avant effet rend aussi les ressources.
Un propriétaire séparé aurait dupliqué les états de reçu. Une libération
à la fin de la recherche aurait perdu les révisions du raccord. La
rotation suivante doit toujours partir d'un état maintenu ou d'une
continuation autorisée, avec une mesure de résidence sur plusieurs régions.

Les gardes de transition relient observations continues et modes discrets.
Simplex motive la séparation entre décision et action de secours. Le
modèle de reçu RPC motive la distinction entre résultat inconnu et refus
confirmé. RGN reprend ces principes dans son protocole local, qui dépend
de la vérification atomique de l'hôte et ne suppose aucun transport.
[Henzinger et al.](https://www2.eecs.berkeley.edu/Pubs/TechRpts/1998/3418.html),
[Rivera et al.](https://www.sei.cmu.edu/library/an-architectural-description-of-the-simplex-architecture/),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### Validation de P02

Le [lot D88](docs/kernel.md#regional-movement-execution) exécute le
raccord Ground–Volume avec arrivée observée et vérifie les révisions,
reçus inconnus, interruptions et ressources. Le banc synthétique garde
le même pic PMR pour 4 et 12 fenêtres successives au repos. Les 36 tests
ciblés et les SDK installés passent sur les deux OS. Dix cas passent
sous ASan/UBSan. La rotation des providers natifs reste à qualifier.

### P03 — Rotation native avec un relais maintenu

Le banc construit deux régions locales à la demande, maillages Recast ou
octrees creux, sous la ressource de la fenêtre. Chaque tuile a un obstacle
qui impose un détour avant le port. Les ancres sont immuables sous la
révision locale et les positions sont translatées vers le repère physique.
Le parcours vérifie le franchissement à partir de positions intégrées et
la restitution des octets entre fenêtres. Entre deux passages, l'hôte
maintient un arrêt sous gravité, par réaction du support ou contre-poussée
dans le cas Volume. La prochaine admission reçoit un nouveau relevé de
l'état ainsi maintenu.

Un cache de tuiles aurait mesuré une résidence externe au quota. Une
surface sans obstacle permettrait de tester seulement les ancres. Le banc
compare deux longueurs avec une taille de région et une résolution fixes.
Il sépare les crédits de chargement et le pic de l'ensemble, en excluant
les contrôles hors PMR. Detour motive les coordonnées et IDs locaux,
HPA* l'observation par port et VDB la résolution locale constante. Ces
sources ne garantissent pas le maintien ou la sécurité du passage.

### Validation de P03

Le [lot D89](docs/kernel.md#native-regional-rolling) charge les fournisseurs
natifs, exécute les détours et franchit les ports après observation.
Les pics restent à 68 600 octets pour Ground et 9 224 pour Volume
sur 4 comme sur 12 fenêtres. Les 15 tests ciblés passent sur les deux OS.
Les quatre nouveaux cas passent sous ASan/UBSan. Le réglage de conversion
des points intermédiaires reste propre au corpus, et les ancres sont
comparées exactement.

### P04 — Fenêtre suivante sous le même contrôle physique

Le plan régional prêt peut céder une seule fenêtre suivante à
`MovementExecution` avant la dernière avance de la fenêtre active.
Le corps, l'ancre de la région commune et l'état complet à la frontière
doivent coïncider. Le premier mouvement de la suite est préparé de
nouveau depuis l'observation exacte, sans modifier sa vitesse. La
commande finale garde l'autorité et la transition suivante reprend
le protocole existant. Un permis hôte couvre le raccord et un repli
physique depuis sa frontière, sous les révisions annoncées. Il est
contrôlé avec la commande et confirmé dans les reçus appliqués.

Un seul créneau de préparation borne la résidence. Le chargement peut
utiliser le reste du plafond PMR régional. L'adoption vérifie à nouveau
la somme des deux résidences, tandis que les séquences et leur scratch
gardent leurs quotas propres. Si la suite devient périmée, le noyau
demande l'interruption sous le même propriétaire. Un reçu inconnu
conserve les deux fenêtres. L'ancienne est rendue quand la transition
appliquée établit le nouveau mouvement. Le premier contrat couvre les
plans régionaux sans politique de suivi ou requêtes d'extrémité.

Composer tout le trajet aurait retenu tous les détails. Libérer puis
reprendre le propriétaire à vitesse non nulle aurait laissé un intervalle
sans contrôle. Les vitesses admissibles motivent la correspondance d'état.
Le repli reste du ressort de l'hôte et doit être admissible physiquement.
L'incertitude de résultat motive la conservation des deux fenêtres.
[Pham et Pham](https://arxiv.org/abs/1707.07239),
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### Validation de P04

Le [lot D90](docs/kernel.md#moving-regional-handoff) enchaîne trois
fenêtres dans le banc analytique, sous le même propriétaire et à vitesse
non nulle. Il couvre les reçus inconnus, les permis incomplets, les
révisions avant et après le franchissement, le repli et le quota cumulé.
Les 43 tests ciblés et les consommateurs SDK passent sur les deux OS.
Quinze cas passent sous ASan/UBSan.

### P05 — Relais natif courbe et branche de freinage

Le banc conserve les essais au repos et donne une vitesse longitudinale
aux ancres d'entrée du nouveau parcours. Les détours peuvent alors courber
entre les ancres. Le monde du banc contrôle l'enveloppe de chaque intervalle
contre les obstacles dilatés du rayon du corps, subdivise les intervalles
ambigus sous une profondeur et un crédit finis, et refuse les cas indécidables.
L'hôte intègre la cubique en base Hermite séparément du modèle RGN.

Une corde ou des points échantillonnés laisseraient un contact intermédiaire
sans preuve. Une résolution analytique de toutes les intersections ajouterait
un second oracle cubique propre au banc. Les enveloppes subdivisées peuvent
refuser une trajectoire valide près d'un obstacle. Elles ne qualifient que le
corps de test fixe et les parois statiques. Le permis est révocable au port.
Le banc contrôle avant le passage la branche de freinage en ligne droite
sous réaction au sol ou maintien en vol. Il la mesure après un refus de la
transition et conserve les deux fenêtres jusqu'au reçu d'interruption.
Les trajets de 4 et 12 fenêtres distinguent la somme des résidences
régionales du pic PMR total, scratch inclus, sans cache externe.
[LaValle, §5.3.4](https://lavalle.pl/planning/ch5.pdf),
[Kielas-Jensen et al.](https://pmc.ncbi.nlm.nih.gov/articles/PMC8915131/),
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf).

### Validation de P05

[D91](docs/kernel.md#native-moving-regional-handoff) qualifie les détours
courbes, les reçus du relais et le freinage après révocation. Le pic PMR
reste à 93 888 octets Ground et 12 136 Volume, pour 4 et 12 fenêtres.
Les 18 tests ciblés passent sous Windows et Linux et les quatre nouvelles
catégories passent sous ASan/UBSan. Le reçu d'arrêt libère les régions.
Le guide courant reste possédé jusqu'à destruction de l'exécution.

### Prochaine action

Terminer T19c dans le périmètre des ports déclarés et ouvrir T19d pour
le choix global des ports et le raffinement par fenêtre.
