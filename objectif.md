# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T86 — Exécuter deux itinéraires mixtes dans le même créneau

### Contexte et exigences

U02, U04, U18, U19 et U21 demandent de composer les mouvements déclarés
par l'hôte pour plusieurs corps dans le même moteur. Le
[calendrier mixte T85](docs/studio.md#studio-mixed-itineraries)
admet les itinéraires sol–vol–sol par ordre, avec maintien des autres
corps. Le profil de scène déclare une paire de ports commune. Le
[créneau coordonné natif](docs/kernel.md#créneaux-de-progression-bornés--t41)
sait déjà avancer plusieurs corps. Il faut raccorder les guides mixtes
et leurs temps physiques à cette transaction.

### P01 — Ports déclarés par corps, modèle commun

Permettre à l'hôte de préciser les ports du parcours d'un corps, avec
les ports communs comme réglage par défaut. Préparer chaque guide avec
les modèles, la géométrie et les budgets du planificateur mixte existant.
La recherche, le lissage et la validation des appuis doivent employer la
même paire effective, y compris après une édition de la scène. Le choix
de ports ne doit ajouter aucune capacité de mouvement.

Conserver les ancres par corps en entrée du planificateur et repasser par
la validation de mouvement. Répliquer un graphe ou un profil physique
pour chaque paire dupliquerait le monde et les réglages communs. Une
édition mixte coordonnée ne publie qu'à l'arrêt, avec tous les corps sur
des appuis valides et un plan de contact inchangé. La prochaine recherche
revalide les ports sur la nouvelle révision.
[Detour, liens déclarés par l'hôte](https://recastnav.com/structdtOffMeshConnection.html) ·
[OMPL, validité des états et mouvements](https://ompl.kavrakilab.org/stateValidation.html) ·
[LaValle, espace des configurations](https://www.lavalle.pl/planning/)

### P02 — Créneau simultané sur les bornes physiques communes

Laisser le calendrier proposer un départ groupé avec les deux itinéraires
en attente, lorsque tous leurs intervalles de phase correspondent.
Des maintiens restent nécessaires pour les corps immobiles. Vérifier
la séparation continue de tous les corps sur chaque intervalle, avec
les modèles et les traces réellement engagés. Un conflit ou une grille
incompatible laisse le calendrier vérifier les créneaux séquentiels
ordinaires dans le même budget. Les échecs de ressources sont propagés.

Limiter le départ groupé au créneau initial qui termine tous les guides
mobiles. Le temps des créneaux séquentiels intermédiaires reste déductible
de l'ensemble des guides terminés. Un sous-groupe suivi d'autres
créneaux demanderait un état qui distingue plusieurs temps d'arrivée pour
le même ensemble. Une superposition avec phases décalées demanderait des
traces d'intervalle compatibles avec l'exécution et le contrôle des corps.
Un recalage par tolérance ou un remplissage implicite peut changer le
contact et les garanties physiques. L'alternative d'un solveur temporel
continu plus général ajoute des états et des contraintes à ce pilote.

Un seul lot publie les commandes du groupe. Les reçus restent liés à
leurs autorités, et l'horloge et la progression attendent les reçus
attendus. La séparation entre la géométrie des trajectoires et leur
calendrier est motivée par Hönig et al. Les conflits pendant des actions
de durée réelle sont traités par Andreychuk et al. Čáp et al. analysent
les limites de l'ordre prioritaire, qui reste ici une possibilité du
calendrier borné.
[Hönig et al., calendrier cinématique](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Andreychuk et al., conflits en temps continu](https://www.ijcai.org/proceedings/2019/0006.pdf) ·
[Čáp et al., coordination de trajectoires](https://arxiv.org/abs/1409.2399)

### Critères de fin

1. Deux corps avec ports distincts traversent ensemble en un créneau
   dans un banc Studio aux phases physiques alignées.
2. Un croisement intérieur fait rejeter le créneau simultané et
   sélectionne un ordre séparé s'il est possible.
3. Des grilles incompatibles conservent leurs durées et le chemin
   séquentiel ; si aucun créneau ne convient, refuser avant effet.
4. Un reçu différé ou un refus de transaction confirme la protection
   des deux corps et de l'horloge, avec les régressions T85.

### Validation et prochaine action

Les cinq catégories T86 sont qualifiées dans les 59 CTests ciblés
sur chaque plateforme Windows et Linux x64. Les cinq catégories et
deux régressions passent sous ASan et UBSan Linux. Le profil
graphique historique à un corps mobile termine son aller-retour
avec lissage sur les deux plateformes. Archiver T86, puis traiter
le pas commun entre des bornes de phase distinctes.
