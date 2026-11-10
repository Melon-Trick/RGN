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
Le transport ABI 10 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes.

### Action courante — P36f5 — capacités avancées des modèles hôtes

Le [raccord des modèles hôtes](docs/kernel.md#host-movement-model-binding)
transporte la prédiction, l’évaluation, les enveloppes, la translation passive
et le prédicat d’avance. Il conserve le programme et les révisions sous le
même propriétaire jusqu’aux reçus. Les capacités opt-in du modèle C++ doivent
encore être exposées pour les hôtes qui peuvent les attester.

#### Écart constaté

`MovementModel::cubicReference` fournit des contrôles exacts dans le repère
local à la phase. Le lissage cubique l’exige avant une modification de
référence. `MovementModel::permitsRetarget` décide de la compatibilité d’un
remplacement avec la phase engagée. L’autorité existante contrôle encore
la transition et le reçu. Le modèle hôte du transport actuel hérite des
refus natifs pour ces deux capacités. Le contrat public C++ reste la référence.

#### Prochaine action concrète

1. Auditer les consommateurs de `cubicReference` et `permitsRetarget`, ainsi
   que les formes de programme et de génération conservées par le catalogue.
   Identifier l’information à présenter au host sur la phase active et la
   phase de remplacement, y compris repère, temps, corps et révisions.
2. Comparer des valeurs attestées par le modèle et des callbacks optionnels
   sous le handle existant. Documenter ici les décisions, alternatives et
   limites avec au moins trois sources primaires indépendantes pertinentes.
   Traiter explicitement les layouts ABI, les coûts bornés et les refus de
   réponses malformées avant implémentation.
3. Raccorder les capacités représentables au modèle C++ existant et à ses
   consommateurs C et Java. Les contrôles attestés gardent le sens du noyau.
   L’hôte confirme la compatibilité et peut refuser le reciblage. Le modèle,
   la vérification physique et l’autorité n’ont qu’un propriétaire natif.
4. Qualifier les formes de référence et les repères, les refus et les versions,
   les limites et la durée de vie, ainsi que la commande et le reçu sous une
   même autorité. Rejouer les seules régressions C et JVM directement affectées
   sur Windows/Linux avec les arbres existants.
5. Archiver les sources et les preuves dans docs/, commiter et pousser les
   unités cohérentes, puis reprendre la parité du chaînage complet. Les
   obligations de remaining.md exigent des preuves à leur échelle.

#### Invariants

Une référence exacte est attestée par le modèle et conserve les contrôles
natifs. La sécurité de l’hôte, la préparation, les limites et les reçus
restent obligatoires. Les capacités de reciblage sont explicites et restent
liées à une même autorité. Les conversions restent bornées. Les réglages
restent publics, les types Java qualifiés seulement dans les imports et le
C/C++ formaté et audité. Préserver les fichiers utilisateur et les outils
existants. Réutiliser les arbres de compilation et borner tout nouvel output.
