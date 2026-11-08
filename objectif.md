# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T160 — Évaluation FLOCK groupée avec table partagée

### Contexte et exigences

[T159](docs/build.md#flock-preference-binding) expose les préférences de
voisinage en C et Java. Pour chaque appel Java, la table de A acteurs
est encodée à nouveau. Un hôte qui évalue G corps dans le même snapshot
paie O(A × G) en encodage alors que les groupes restent stables.
Réduire ce coût pour U05, U06 et U25 sans dupliquer les observations.

### Décisions à éprouver

Étudier un appel groupé synchrone Java qui partage la même arène,
la table encodée et le snapshot. Réutiliser la fonction C existante
pour chaque demande et partager le budget de travail sur le lot.
Conserver les réglages et les statuts par corps dans l'ordre des
demandes. Définir explicitement le sort d'une demande non évaluée
faute de budget et borner le nombre de résultats. Le rapport ne porte
aucun effet physique. L'hôte garde la preuve et la publication.

Un handle persistant pourrait amortir la table entre plusieurs lots
mais ajouterait un propriétaire et une allocation résidente. Un
downcall natif groupé réduirait aussi les traversées de frontière au
prix d'une nouvelle surface C. Mesurer d'abord la réutilisation dans
la façade Java. La requête spatiale, le scratch natif par corps et la
preuve physique ont des coûts distincts.
[Reynolds](https://cal.cs.umbc.edu/Courses/CS6660/Papers/p25-reynolds.pdf) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Java 25, Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Comparer l'évaluation groupée aux appels individuels sur plusieurs
tailles de roster et de lot. Vérifier les valeurs et statuts, les
refus de révision et d'identité, la fermeture du snapshot et
l'épuisement des plafonds. Mesurer les octets de transport et
les crédits. Rejouer la composition physique T159 et le paquet
Java sous Windows et Linux x64.
