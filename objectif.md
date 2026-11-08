# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T159 — Préférences de voisinage FLOCK en C et Java

### Contexte et exigences

[T24y](docs/kernel.md#local-flock) qualifie en C++ les préférences
de séparation, cohésion et alignement. [T158](docs/build.md#observed-formation-center-binding)
expose déjà un autre calcul issu du snapshot de voisinage en C et Java.
U02, U06 et U25 demandent que les consommateurs puissent composer les
préférences FLOCK avec les services existants. Un voisin indépendant
reste pris en compte par l'évitement et l'admission physiques.

### Décisions à éprouver

Emprunter le snapshot natif et utiliser le calcul FLOCK existant.
L'hôte fournit l'observation du corps, le repère, les groupes ordonnés
comme les acteurs du snapshot, les paramètres par terme et un plafond
de candidats. Transporter les préférences présentes et les diagnostics
par valeur. Borner les octets du tableau de groupes et du scratch de
requête, puis mesurer le coût de leurs traversées. Vérifier la durée
de vie des segments avant tout emprunt et conserver le même budget
pour les conversions et le calcul natif.

Une recomposition en Java répéterait la requête et les règles de
voisinage. Un cache persistant des groupes accélérerait des appels
répétés au prix d'un propriétaire, d'une révision et d'une allocation
supplémentaires. Examiner le coût mesuré du transport synchrone avant
d'introduire ce stockage. Les termes FLOCK définissent des préférences
locales. L'évitement et l'admission continuent de vérifier les
trajectoires et la couverture avec tous les corps pertinents.
[Reynolds](https://cal.cs.umbc.edu/Courses/CS6660/Papers/p25-reynolds.pdf) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Java 25, Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Comparer les composantes et la vitesse combinée avec les tests natifs.
Vérifier le filtre de groupe, les observations de position seule,
les plafonds d'indices, le repère périmé et l'échec sous quotas.
Composer la préférence avec la préparation d'une phase et vérifier
le refus physique face à un voisin indépendant. Rejouer les contrats
directement concernés et le paquet Java sur Windows et Linux x64.
