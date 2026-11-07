# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T67 — Qualifier l'exécution Volume observée depuis C et Java

### Contexte et exigences

U05, U18, U19 et U21 demandent une API commune, un hôte propriétaire
de la physique et des bindings vérifiables. La [préparation Volume](docs/build.md#java-volume-preparation)
conserve les ancres locales et les phases à travers C et Java.
Le [trajet Ground observé](docs/build.md#java-ground-execution) exerce
déjà l'admission, les commandes et les reçus dans le même transport.
Il reste à vérifier l'exécution après admission d'un plan Volume.

### P01 — Vérifier l'autorité commune avec un corps sans support

Auditer la portée des appels existants avant d'ajouter une API.
Le banc doit soumettre les observations et reçus du corps et vérifier
l'arrivée ou l'arrêt à partir de ceux-ci. Les références calculées
servent au pilotage ; la confirmation vient de l'hôte. Les révisions
et les crédits de prélèvement restent explicites, y compris lors d'une
jonction ou quand un reçu manque. La session garde son thread et le
plan reste propriétaire de ses ressources jusqu'à résolution.

Un exécuteur Java séparé multiplierait les règles de transition.
L'application directe des références en tant que reçus masquerait
les écarts et les effets incertains. Utiliser un banc déterministe
avec effets hôtes, observations et refus contrôlés ; la qualification
porte sur le contrat de transport et l'autorité, avec la physique
spécifique de chaque hôte toujours à qualifier.
[LaValle, planning avec retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, identifiants et résultat incertain d'un appel](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### P02 — Réutiliser le détour et intégrer les effets dans l'hôte du banc

Le détour Volume qualifié fournit les jonctions réelles. Le banc
conserve son observation, compare l'état avant effet et intègre en
trois axes l'accélération de référence. Il publie ensuite sa propre
position, sa vitesse, son horloge et son propriétaire. L'arrêt du
banc intègre un freinage déterministe sous le même propriétaire.
La réponse de référence peut être comparée à l'observation, mais
ne se substitue ni à elle ni à une preuve de sécurité de l'arrêt
pour un hôte réel. La validation de phase conserve la géométrie
et la révision du scénario.
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, identifiants des effets](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### Critères de fin

1. Admettre et exécuter un plan Volume multi-phase depuis C et Java.
   Vérifier la continuité de l'état et l'arrivée réellement observée.
2. Vérifier l'interruption, la révision périmée et la limite de travail
   des références sur un monde et un corps Volume.
3. Vérifier qu'un reçu différé ou inconnu ne republie pas une commande
   et que la fermeture respecte l'autorité encore engagée.
4. Rejouer les contrats ciblés et les régressions directes Ground
   sur Windows et Linux x64.

### Prochaine action

Auditer les bancs d'exécution Ground, les contrats natifs Volume et
la représentation locale des commandes avant d'adapter le banc hôte.
