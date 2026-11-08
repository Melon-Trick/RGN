# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T124 — Admettre le suivi orienté d'un guide en C et Java

### Contexte et exigences

[T123](docs/build.md#java-path-following) raccorde le suivi linéaire
et la reprise locale. Le [suivi orienté des propriétaires natifs](docs/kernel.md#owner-oriented-following)
compose déjà une consigne angulaire et une consigne de translation
avec un guide. Exposer ces capacités en C et Java pour U03, U04,
U06, U07 et U19. La [prévision du cap](docs/kernel.md#predicted-facing)
et le cap indépendant restent des observations explicites de l'hôte.

### P01 — Garder la configuration et le monde courant chez leurs propriétaires

Raccorder le choix des axes au profil du Plan ou de la Session et
conserver l'admission liée à la version du guide. Le monde courant
fournit une observation cohérente du corps, de la cible et de
l'orientation, ainsi que la prévision si le mode en demande une.
Le monde de planning garde son rôle et ses callbacks distincts.
Les observations de cap et de vitesse angulaire restent en unités
du monde. Leur durée de vie suit le callback et leurs métadonnées
sont vérifiées par la politique native.

Un calcul Java du cap dupliquerait le registre et sa validation.
Un cap construit par défaut avec la tangente du guide perdrait
l'intention de regard indépendant. Le raccord utilise les axes
et les vérifications du noyau avec des réglages explicites.
[Reynolds, composition du steering](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[Macenski et al., suivi régulé](https://arxiv.org/abs/2305.20026) ·
[Redon et al., collision continue entre poses](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Vérifier la phase orientée avant de conserver sa commande

Le raccord de l'extrémité et le balayage du corps doivent rester
des requêtes hôtes synchrones et bornées. Réutiliser le transport
de trajectoire de la phase locale lorsqu'il s'applique. Le monde
et ses stubs restent valides tant que le Plan ou la Session
peut préparer une phase. Les commandes, effets et reçus utilisent
l'autorité existante.

Valider uniquement les deux poses manquerait les obstacles pendant
la rotation. Retenir un emprunt de callback à la place de valeurs
possédées laisserait la politique avec des données périmées.
Voir P01 pour les sources. Les profils de suivi linéaire et
orienté gardent leurs limites natives respectives.

### Critères de fin

1. Admettre un suivi orienté Ground et Volume en C et Java avec
   modèles autorisés, guide versionné et preuves du monde courant.
2. Exercer le cap indépendant et la prévision hôte sous leurs
   limites, jusqu'à des reçus observés sous la même autorité.
3. Vérifier la cible ou la pose périmée, la collision durant la
   rotation, les plafonds et la durée de vie des callbacks.
4. Rejouer les contrats directs et les régressions natives ciblées,
   puis le paquet applicable. Documenter le périmètre de parité.

### Prochaine action

Tracer SteeringFollowingWorld, les callbacks de la phase locale et
la configuration native des axes. Définir le raccord des observations
et de la validation dans le monde courant avant l'implémentation.
