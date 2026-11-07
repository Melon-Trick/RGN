# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T89 — Réduire le coût des bornes de trajectoire Studio

### Contexte et exigences

U07 et U09 demandent de maîtriser le coût de la navigation et de
mesurer les optimisations. Le
[profil T88](docs/kernel.md#measured-navigation-envelope) du banc
sol–vol–sol donne 65,18 % du poids inclusif à
`SceneWorld::checkDomain` et 49,38 % à `ForceMotion::bounds`.
Les poids se recouvrent et une partie des piles reste sans symbole.
Le banc vérifie les corps entiers, les appuis et le maintien. Il faut
réduire le coût de leurs bornes conservatrices dans le même périmètre.

### P01 — Tester des puissances d'intervalle spécialisées

Auditer les termes temporels carrés et cubiques de `ForceMotion::bounds`.
Évaluer le carré selon le signe des bornes, avec zéro exact si
l'intervalle le contient, et le cube par sa monotonie. Comparer les
produits par un scalaire de signe connu aux produits génériques.
Réutiliser l'arithmétique d'intervalles existante et conserver
l'arrondi extérieur, les refus numériques et les zéros exacts.
Le modèle, le corps et les règles de subdivision restent les
mêmes dans la comparaison.

Une évaluation par échantillons ne bornerait pas toute la trajectoire.
Un cache entre phases demanderait une clé couvrant mouvement, état,
révision et intervalle. La spécialisation proposée ne retient aucun
état par trajectoire. Vérifier les changements de verdict et de travail
si des intervalles plus serrés modifient la subdivision.
[IEEE 1788.1, intervalles binaires](https://standards.ieee.org/ieee/1788.1/6074/) ·
[Boost Interval, carré et puissances entières](https://live.boost.org/doc/libs/1_68_0/libs/numeric/interval/doc/interval.htm) ·
[Rump, résultats rigoureux en virgule flottante](https://www.tuhh.de/ti3/rump/intlab/ActaNumerica2010.pdf)

### P02 — Spécialisation locale et protocole de comparaison

Les bornes de `ForceMotion` alimentent les trajectoires intégrées,
les arrêts et les transactions Studio. Calculer deux carrés
d'extrémités et réutiliser leurs encadrements pour les cubes. Un
produit par un coefficient fixe choisit ses deux extrémités selon
le signe. Les opérations restent dans le modèle physique Studio.
Le produit générique des autres consommateurs garde son contrat.
Les sources de P01 motivent la spécialisation et l'inclusion après
arrondi.

Comparer neuf exécutions indépendantes de `mixed-joint-profile`
avant et après sur les mêmes arbres Debug. Rejouer aussi les
parcours régionaux Studio de T88, et comparer le profil Linux à
40 exécutions séparées. Le passage de bornes à la validation de
géométrie et au balayage garde les quotas existants.

### Critères de fin

1. Vérifier les bornes par un oracle indépendant sur les temps
   positifs, négatifs et traversant zéro, y compris les valeurs
   extrêmes et les refus.
2. Rejouer la physique Ground, Volume et mixte ciblée ainsi que les
   refus de couverture ou de collision qui dépendent de ces bornes.
3. Mesurer le même corpus T88 avant et après avec des répétitions
   non instrumentées et une capture CPU bornée séparée.
4. Garder la modification seulement si les garanties sont préservées
   et le bénéfice est mesurable. Documenter le résultat dans `docs/`.

### Validation et prochaine action

Les 50 CTests ciblés passent sur Windows et Linux. Les deux
oracles et quatre cas physiques passent sous ASan et UBSan.
Le rejeu physique médian diminue de 50,3 % et de 46,3 %,
respectivement. Les verdicts, les phases et les compteurs du
banc mixte et des six parcours régionaux concordent. La capture
Linux séparée confirme une baisse du poids inclusif des bornes.
[Résultats et preuves](docs/kernel.md#studio-force-trajectory-bounds)

Archiver la spécialisation mesurée et poursuivre la parité des
bindings pour les guides mixtes.
