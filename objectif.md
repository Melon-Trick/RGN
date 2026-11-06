# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24q — Composer un plafond de vitesse par intention

### Contexte et exigences

U03, U04, U06 et U19 demandent des compositions typées qui gardent les
capacités physiques de l'hôte et les bornes des profils. Le catalogue
associe déjà LIMIT_SPEED au réglage de croisière global. Un plafond
contextuel permettrait à une intention de resserrer la vitesse d'une
phase sans modifier la configuration partagée. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend l'acceptation
de l'EULA.

### P01 — Auditer le sens du plafond et son propriétaire

Comparer un plafond de préférence dans le registre, une borne de
vitesse terminale dans la préparation et une limite physique sur
toute la trajectoire. Examiner le plafond existant du profil et le
domaine admissible de l'évitement avant de retenir un emplacement.
Une duplication du réglage de profil mêlerait des portées différentes.
Un mode autonome imposerait une direction là où la borne seule
suffit. Une troncature instantanée peut excéder l'accélération
disponible si l'observation est déjà en survitesse.

Reynolds motive la saturation d'une norme dans un véhicule simple.
PX4 distingue vitesse demandée, vitesse maximale et limites de
l'actionneur. Fox, Burgard et Thrun bornent le choix aux vitesses
atteignables à court terme. Ces sources traitent de contrôleurs et
de modèles différents. La compatibilité avec les mouvements passifs,
les vitesses planaires et le contrôle physique continu reste à vérifier
dans RGN.
[Reynolds, véhicule simple](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, boucle de position](https://docs.px4.io/main/en/flight_stack/controller_diagrams#multicopter-position-controller) ·
[Fox, Burgard et Thrun, fenêtre dynamique](https://www.cs.cmu.edu/~dfox/abstracts/colli-ieee.abstract.html)

### Critères de fin

1. Définir la portée du plafond et sa combinaison avec les bornes du profil.
2. Vérifier la composition avec les axes existants et le cas d'une
   survitesse observée, y compris avec une dynamique passive.
3. Qualifier la préparation avec et sans évitement en Ground et en Volume,
   y compris une contrainte incompatible avec la dynamique.
4. Documenter les limites et rejouer les régressions des consommateurs directs.

### Prochaine action

Lire le raccord entre régulation du registre, contraintes de l'évitement
et validation de trajectoire. Relever les cas où une préférence moindre
peut déjà être exprimée et où une nouvelle contrainte apporterait
une garantie distincte.
