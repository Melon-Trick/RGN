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
Le transport ABI 9 expose les sources Ground/Volume, ports/transferts, profils
et corps, sans algorithme Java. Les mouvements consommés y restent ceux que
le catalogue et ses bindings savent déjà construire.

### Action courante — P36f4 — modèles de mouvement hôtes opaques

Le [transport déclaratif](docs/kernel.md#profile-gravity-transfer-binding) expose
les intervalles et effets du modèle natif, sous ABI 9. Les mouvements construits
par une extension hôte doivent encore intégrer la même sélection et le même
chaînage jusqu’aux reçus observés.

#### Écart constaté

Le catalogue C++ accepte une définition déclarative ou un
`shared_ptr<const MovementModel>`. Les assembleurs C alimentent seulement la
première forme. Les méthodes natives d’un modèle opaque couvrent la prédiction,
l’échantillonnage et les bornes. Le programme contient un jeton d’extension
interprété par le modèle. La référence cubique, la translation passive, les
intervalles d’avance et le reciblage relèvent de capacités distinctes. Les
validations du monde, la pose et les effets appartiennent toujours à l’hôte
et au contrat d’autorité existant.

#### Prochaine action concrète

1. Auditer les entrées C/Java de catalogue, les propriétaires de profil,
   requête, plan et session, ainsi que les callbacks déjà conservés pour
   Ground et steering. Vérifier quels dérivés peuvent retenir un modèle
   après la fermeture du profil. Examiner les appels de prédiction, de
   sampling et de bornes ainsi que la représentation du jeton natif.
2. Consigner ici les choix et leurs alternatives avec au moins trois
   sources primaires indépendantes par décision. Comparer un modèle
   emprunté à un handle détenu avec fermeture refusée pendant les emprunts.
   Établir le contrat de révision, de durée de vie des stubs FFM, de thread,
   de réentrance, d’erreur et de quotas avant implémentation. Identifier
   les capacités que le transport peut représenter intégralement.
3. Raccorder les modèles hôtes au variant natif existant, puis à la sélection
   des profils et au chaînage Java. Traiter explicitement la version ABI et
   les probes. Les services natifs restent propriétaires de la préparation
   physique, de la recherche, de l’évaluation et de l’autorité.
4. Vérifier trois à cinq catégories ciblées. Couvrir la sélection et les
   révisions, la validation des réponses et des limites physiques, le travail
   et les octets exacts puis moins un, la fermeture des propriétaires et les
   refus des callbacks, ainsi que l’exécution jusqu’à un reçu observé.
   Windows/Linux, arbres existants et seules régressions directes.
5. Archiver les décisions et les preuves dans docs/, commiter et pousser par
   unités cohérentes, puis poursuivre le chaînage restant. Les obligations
   globales de remaining.md exigent leurs preuves complètes.

#### Invariants

Les choix du catalogue restent explicites. Le transport passe les données
du modèle hôte et applique ses quotas. Le noyau reste l’unique interprète
des contrôles et de la progression d’une autorité. Une référence cubique
exacte exige une capacité native vérifiable. Les modèles opaques conservent
leurs refus lorsqu’un service exige une capacité indisponible. Les réglages
restent publics, les types Java qualifiés seulement dans les imports et
le C/C++ formaté et audité. Préserver steering utilisateur, Foxglove,
licences, FlameGraph, Studio et fixtures utiles. Réutiliser les arbres
de compilation et borner tout nouvel output.
