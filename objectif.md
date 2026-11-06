# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T26b — Catmull–Rom dans une chaîne physique

### Contexte et exigences

U03, U04, U07, U19, U20 et U24 demandent
Catmull–Rom utilisable seul et avec d'autres passes.
T26a conserve les jonctions, les quotas et la
publication Plan/Session entre remplacements
physiques. Le contrat actuel sait garder une phase
ou raccourcir un groupe. Une courbe doit pouvoir
proposer des états ou segments internes dans une
fenêtre autorisée, puis passer par le même monde
et le même modèle de locomotion.

### P01 — Courbe centripète et réalisation hôte

Comparer Catmull–Rom uniforme, cordal et centripète.
Étudier les nœuds coïncidents, les extrémités et
les changements de support. La variante centripète
interpole les points avec des garanties locales
sur chaque segment. Le modèle de locomotion doit
encore réaliser et vérifier la trajectoire du corps.
Comparer le raccord par états internes admissibles,
le suivi direct d'une courbe par une extension hôte
et l'édition arbitraire de la séquence préparée.
Conserver les protections de jonction et le coût
de référence pendant la proposition. Rendre les
limites d'échantillonnage et de travail explicites.

Yuksel, Schaefer et Keyser établissent les garanties
du paramétrage centripète à l'intérieur d'un segment.
Bobrow, Dubowsky et Gibson séparent la géométrie
d'une trajectoire des contraintes de réalisation
dans le temps. OMPL distingue validité d'état et
validité d'un mouvement entre états. Ces résultats
motivent une proposition géométrique bornée et une
admission physique indépendante.
[Yuksel et al., Catmull–Rom](https://www.cemyuksel.com/research/catmullrom_param/catmullrom_cad.pdf) ·
[Bobrow et al., Time-Optimal Control Along Specified Paths](https://jebobrow.eng.uci.edu/sites/default/files/IJRR1985.PDF) ·
[OMPL, State and Motion Validation](https://ompl.kavrakilab.org/stateValidation.html)

### Critères de fin

1. Définir le raccord minimal de proposition vers
   la préparation, réutilisable par une passe de
   descente de gradient.
2. Qualifier la courbe et ses entrées dégénérées
   sous un budget explicite.
3. Exercer la stratégie seule et en chaîne, avec
   un mouvement réalisé, des jonctions conservées
   et des refus pour obstacle ou capacité.
4. Documenter l'écart entre courbe proposée et
   réalisation admise, et le périmètre qualifié.

### Prochaine action

Auditer les modèles hôtes et la préparation des
états internes. Choisir la représentation minimale
pour matérialiser Catmull–Rom sans contourner les
droits ni dupliquer la validation.
