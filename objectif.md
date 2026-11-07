# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T31 — Exécuter un passage régional coordonné dans l'hôte de forces

### Contexte et exigences

Le [goulet T30](docs/kernel.md#coordinated-regional-passage) qualifie
le choix d'ordre, les maintiens, le règlement des deux permis et
les arrivées dans un monde analytique à deux corps. Les parcours
régionaux et les parcours coordonnés du [Studio](docs/studio.md)
utilisent déjà le même `ForceHost` dans deux compositions distinctes.
L'hôte de forces refuse actuellement un contrôle régional lorsqu'une
politique coordonnée est présente. U02, U07–U09 demandent de qualifier
leur composition avec les mouvements, budgets et observations réels
de l'hôte de développement.

### P01 — Composer les contrôles dans l'unique transaction hôte

Auditer la préparation du repli régional et les méthodes
`ForceCoordination::admit`, `advance` et `completed`. Valider les
deux preuves avant l'effet qui engage la fenêtre. Appliquer le
programme déjà préparé et confirmer ses deux identifiants au même
reçu. En cas de refus ou de reçu inconnu, conserver la branche
physique applicable et les protections jusqu'au règlement.
Commencer par deux corps Volume et un seul port protégé à la fois,
avec maintien effectivement admis du corps différé. Le contrôleur
Studio rend observables l'ordre, la protection, le refus et l'arrivée.

Écarter deux intégrateurs par corps et l'assouplissement global
du garde de compatibilité. Chaque combinaison admise doit prouver
son freinage et ses effets sur les pairs. Les groupes simultanés,
les réceptions sur support et les entrées joueur gardent leurs
contrats et seront qualifiés séparément.
[Hönig et al., exécution avec observations](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, branche de repli](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, règlement des effets](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

### P02 — Premier transfert depuis un repos commun

Le mode explicite de l'hôte compose le contrôle régional avec
le registre existant. Le transfert Volume exige un départ et une
arrivée au repos, sans impulsion. Le dernier pas sortant vérifie
le repos réellement intégré et conserve son repli. Pour engager
la nouvelle fenêtre, le registre vérifie la trajectoire intégrée
exacte et le maintien déjà engagé de l'autre corps. Le snapshot
complet, les crédits et les limites de preuve appartiennent à
l'appelant. Le contrôle régional et celui des pairs précèdent
l'engagement atomique. Le reçu conserve les deux identifiants.

Un accord sur les endpoints ne couvre pas le milieu du passage.
Un pair simplement supposé immobile pourrait bouger à la suite
d'une autre commande. Le registre garde donc les obligations
temporelles existantes pendant toute la phase. Cette tranche
exerce un transfert avec pair maintenu, avant le parcours à deux
transferts et son inspection Studio.
[Hönig et al., exécution avec observations](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, état de repli](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, règlement des effets](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

### P03 — Une traversée et un maintien par créneau

Chaque créneau représente une approche et un transfert de même
durée, avec maintien du second corps sur les deux intervalles.
Le calendrier commun vérifie les deux phases avant de choisir
l'ordre. Il peut ainsi écarter une première arrivée qui
obstruerait le trajet suivant. Un ordre figé ou une réservation
par endpoint perdrait ce contrôle. L'hôte reste propriétaire
de la preuve du transfert réel et de son reçu.

Préparer les quatre fenêtres sous un plafond commun. Le corps
différé conserve un maintien physique jusqu'au reçu de fin.
Le créneau suivant attend les deux règlements. Son offre
régionale est publiée au départ du nouveau propriétaire,
après la libération du maintien. Un reçu inconnu
est relu sans avancer l'horloge. Un transfert refusé au repos
règle d'abord le repli puis le maintien. La scène est fixe,
avec deux corps Volume et des mouvements au repos aux jonctions.
Le lanceur expose explicitement les trois issues du même
contrôleur. L'inspecteur reprend le rendu des deux corps et
affiche l'état des permis et des reçus à partir de ce contrôleur.
[Silver, recherche coopérative sous horizon](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. En Volume, deux corps traversent le même passage régional
   dans l'ordre validé et arrivent sous contrôle des hôtes de forces.
2. Un refus avant effet et un reçu inconnu préservent les protections
   applicables, le maintien du pair et la restitution sûre des fenêtres.
3. Vérifier les régressions directes des transferts régionaux seuls
   et du parcours coordonné Studio, avec mesure des crédits et de la résidence.
4. Rendre l'ordre et l'issue visibles dans une scène Studio reproductible
   sous les budgets de test existants.

### Prochaine action

Le [premier transfert sous forces](docs/studio.md#studio-coordinated-regional-force)
compose le registre et la preuve de maintien. Raccorder deux trajets
régionaux au même contrôleur de passage, utiliser le calendrier du
noyau pour leur ordre et régler le maintien de chaque corps avant
de transférer son autorité vers son trajet. Exercer les deux arrivées
avec les forces, puis rendre les étapes visibles dans le contrôleur
et l'inspecteur Studio.
