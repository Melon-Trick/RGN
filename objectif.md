# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 8 expose les sources Ground/Volume, ports/transferts, profils
et corps, sans algorithme Java. Les mouvements consommés y restent ceux que
le catalogue et ses bindings savent déjà construire.

### Action courante — P36f4 — déclarations de mouvement et extensions hôtes

#### Écart constaté

Le MovementBuilder C++ interprète MovementDescription : limites cinématiques,
métrique, objectif, contacts, contrôle d'accélération optionnel, pose depuis
le monde et GravityTransfer optionnel. Ce dernier exprime quatre intervalles
signés (vitesses de départ/arrivée et changements aux deux extrémités) dans
l'axe opposé à la gravité. RgnMove/CubicMovement exposent le cas sans ce
transfert ; l'assemblage de profil expose déjà contrôle et poseFromWorld,
qu'il ne faut pas recréer. Le C++ permet aussi une extension MovementModel
sous révision et validations natives. Établir la couverture réelle de ses
capacités, de la génération et du catalogue dans le binding actuel.

Le même profil doit pouvoir sélectionner les déclarations du host et les
comporter dans le même chaînage agent, sans type kernel nommé d'après une
action de jeu. Aucun comportement particulier n'est déduit d'une clé.
L'hôte reste propriétaire de la géométrie, de la capacité de son corps,
des contacts, de l'actuation et de ses observations.

#### Prochaine action concrète

1. Auditer MovementDescription/MovementBuilder, MovementModel, catalogue et
   overrides T13, préparation/exécution et choix de durées. Tracer ces contrats
   vers RgnMove, RgnNamedProfileMove, les chemins d'assemblage et la DSL Java ;
   distinguer champs manquants, extensions non exposées et services déjà liés.
2. Pour chaque décision de représentation/propriété/version, comparer valeurs
   typées et modèle opaque sous handle/callbacks bornés, ainsi que les options
   de compatibilité du transport. Consigner ici au moins trois sources
   primaires indépendantes pertinentes, les alternatives, hypothèses et limites
   avant toute implémentation. Préserver le contrat des anciens layouts ou
   traiter explicitement sa version et ses probes. Aucun design nouveau présumé.
3. Raccorder d'abord les capacités déclaratives existantes manquantes, notamment
   les intervalles du transfert de vitesse, dans le catalogue et le builder
   natifs consommés par la même façade Java. Poursuivre les extensions hôtes
   nécessaires sous le même contrat, en vérifiant leur propriété jusqu'au
   dernier dérivé, leur révision et leurs capacités réellement supportées.
4. Qualifier trois à cinq catégories significatives : valeurs/unités et
   sélection ; physique et refus des corps/contacts ; quotas exacts et moins un ;
   durée de vie, réentrance et versions ; parcours et autorité observée, avec
   profils/capture et régressions directement consommés. Windows/Linux, probes
   ABI si changée, builds existants, aucun SDK neuf ni campagne globale.
5. Archiver contrats, sources et preuves dans docs/, commit/push par unités
   cohérentes, puis avancer le reste du grand chaînage. Ne cocher une obligation
   de remaining.md que lorsque toute sa preuve est présente.

#### Invariants

Un catalogue/résolveur, préparation et exécution natives ; aucun calcul physique
recopié en Java, aucune seconde autorité, aucune action hôte prédéfinie.
Pas de revendication de trajectoire cubique exacte pour un modèle opaque
échantillonné, de capacité déduite, d'activation de catalogue implicite, de
budget caché ou de retry. Les performances s'appuient sur une mesure comparable
et les commentaires de complexité exigés. Les réglages restent publics, les
types Java qualifiés seulement dans les imports, le C/C++ formaté et audité.
Préserver steering utilisateur, Foxglove, licences, FlameGraph, Studio et
fixtures utiles ; pas d'outputs implicites ni de copies de build par essai.
