# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T152 — Guidage en tête et escorte latérale

### Contexte et exigences

U06 demande les intentions `LEAD` et `ESCORT` du
[catalogue utilisateur](docs/edgn/steering.txt). LEAD doit
maintenir une position devant une cible mobile. ESCORT doit
rester proche et accompagner son mouvement. Le
[suivi relatif](docs/kernel.md#moving-target-follow-offset)
résout déjà le point et la vitesse d'un décalage dans un
repère observé. Les deux intentions restent différées dans
le catalogue, faute de recettes et de qualification propres.

### Décisions à éprouver

Composer LEAD avec un décalage longitudinal positif,
ESCORT avec un emplacement latéral choisi par l'hôte.
Le repère daté de la cible fournit ses axes ainsi que les
vitesses linéaire et angulaire. Comparer le rendez-vous
avec le ressort amorti si le terme de vitesse relative
est utile. Employer le même calcul de point décalé dans
les deux cas et préserver l'autorité, le balayage du corps
et les limites de profil. Le côté d'escorte et les distances
appartiennent à la demande ou au profil hôte.

Un décalage en axes du monde perdrait sa signification
au virage. Déduire l'avant de la vitesse échouerait au
repos ou en recul. Une escorte tactique qui choisit un
côté selon une menace exige des données de perception
et une politique hôte. Qualifier ici le maintien d'un
emplacement demandé et le refus sûr, avec les limites
du suivi local et sans garantie de placement global.

Le rendez-vous suffit pour suivre la position et la vitesse
du point décalé sous les limites existantes. Le ressort offre
un amortissement réglable si l'hôte le demande. Garder les
recettes comme compositions du résolveur et du rendez-vous
en C++ et Java. Une nouvelle clé de stratégie ne ferait
qu'ajouter un alias au calcul déjà disponible.

[Reynolds, suivi à point décalé](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Lynch et Park, vitesse d'un repère mobile](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[Desai, Ostrowski et Kumar, géométrie relative des formations](https://repository.upenn.edu/bitstreams/4d6d3f32-2d5f-46f3-992c-2cae37685cb2/download).

### Validation et prochaine action

Lire les contrats de suivi relatif et leur transport Java.
Isoler les deux recettes par une cible qui tourne, avec
une avance ou un côté observé, puis vérifier la conservation
du décalage demandé au repos ou en co-mouvement.
Exercer la réalisation Ground et Volume, la référence
expirée et l'obstacle. Utiliser les reçus et le mécanisme de
repli existants. Documenter les recettes et mettre à jour
les deux lignes du catalogue quand les preuves sont acquises.
