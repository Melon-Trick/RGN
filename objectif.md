# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T90 — Raccorder un guide mixte aux bindings C et Java

### Contexte et exigences

U03, U18 à U22 et le [backlog bindings](remaining.md) demandent de
préserver les mouvements déclarés et l'autorité native dans tous
les transports. Les bindings Ground et Volume ont des parcours et
des sessions qualifiés. Le [guide natif mixte](docs/kernel.md#ground-volume-transitions)
compose un passage sol–volume–sol avec des liens fournis par l'hôte.
Le [binding FFM](docs/build.md#java-ground-preparation) est généré
depuis l'en-tête C et ses arènes contrôlent les durées de vie.

### P01 — Une séquence native, des entrées hôte bornées

Inventorier les propriétaires de plans, de callbacks et d'autorités
dans le transport actuel. Exposer d'abord un guide mixte dans le
périmètre des transitions natives qualifiées. Réutiliser le builder,
le modèle de corps et le protocole de reçus du kernel. Décrire les
ports et leurs mouvements comme données hôtes. Borner les buffers,
conserver la provenance et refuser les callbacks incomplets ou les
capacités incompatibles. Le produit Java conserve les classes
générées internes et un contrat de durée de vie explicite.

Deux plans Java indépendants perdraient la jonction physique et
le propriétaire du mouvement. Reproduire le planificateur côté
Java dupliquerait la validation et les budgets. Un handle natif
unique peut garder la même autorité et les mêmes contrôles.
Vérifier les layouts sur chaque ABI cible et qualifier les erreurs
avant tout transfert d'autorité.
[OpenJDK jextract](https://raw.githubusercontent.com/openjdk/jextract/master/README.md) ·
[Java 25 FFM et arènes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html) ·
[Microsoft x64 ABI](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[System V AMD64 ABI](https://refspecs.linuxfoundation.org/elf/x86_64-abi-0.99.pdf)

### Critères de fin

1. Préparer et exécuter un guide sol–volume–sol depuis C et Java
   avec les mêmes phases, le corps et les reçus natifs.
2. Vérifier le refus d'un port ou d'un mouvement incompatible,
   l'arrêt et le règlement d'un reçu inconnu.
3. Vérifier les quotas, les durées de vie et la parité C/Java sur
   Windows et Linux x64, avec génération reproductible.
4. Conserver les régressions directes Ground et Volume du transport.

### Prochaine action

Identifier dans l'ABI et les wrappers la frontière de composition
commune. Écrire les contrats de géométrie et de callback du guide
mixte avant d'ajouter son premier test C.
