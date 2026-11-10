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
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes.

### Action courante — P37 — chaînage complet profil, demande et session

Le profil, le contexte capturé et les requêtes natives possèdent leurs
entrées. Le transport ABI 11 donne aux modèles hôtes les mêmes capacités
de référence cubique et de reciblage que le contrat natif. Les preuves
couvrent les sous-chaînes et les parcours ciblés. Il reste à rendre la
composition complète lisible et utilisable depuis les points d’entrée
ordinaires C++ et Java.

#### Prochaine action concrète

1. Confronter l’exemple approuvé par l’utilisateur à U19–U25, aux points
   d’entrée publics et à leurs consommateurs. Écrire une utilisation
   complète C++ sur un hôte générique. Relever les écarts précis de
   vocabulaire, d’ownership, de sélection des domaines et de composition
   des conditions ou des opérateurs.
2. Reprendre les propriétaires et sous-chaînes existants. Pour chaque
   écart, documenter le choix, les alternatives et les limites avec
   trois sources primaires indépendantes avant de changer le contrat.
   Exposer les services et diagnostics qui manquent à la chaîne réelle.
3. Vérifier la parité Java à partir du C++, y compris les refus, les
   quotas, la sélection des mouvements et les transitions d’autorité.
   Qualifier trois à cinq catégories ciblées sur Windows et Linux
   dans les arbres existants. Archiver les preuves dans docs/, puis
   commiter et pousser les unités cohérentes.

#### Invariants

Le C++ porte les contrats et les services. Les chaînes C++ et Java
conservent les mêmes rôles, propriétaires, limites et révisions.
Les descriptions et la physique viennent de l’hôte. Une capacité
non disponible produit un diagnostic explicite. Les chaînes sont
composables sous quotas et leurs appels gardent un ordre de publication
explicite. Préserver les fichiers utilisateur, les fixtures et FlameGraph.

#### P37b — domaines de routage du profil

Les demandes disposent d’extrémités typées sous un contexte commun.
L’exemple utilisateur compose aussi les domaines autorisés dans le
profil. Auditer les restrictions possibles dans le résolveur, le
préflight et la préparation des sources, y compris les usages directs
et la réparation. Définir l’interaction avec les mouvements choisis,
les ports, les transferts et les refus de domaine. Consigner trois
sources primaires indépendantes, les alternatives et les limites
avant d’ajouter le contrat.

Qualifier la même configuration sous C++ et Java avec une demande
sol, une demande Volume et une demande mixte. Vérifier le refus des
extrémités interdites, la persistance des identités et des quotas
et l’absence de provider inutilisé dans une préparation restreinte.
Continuer ensuite le chaînage des expressions et sa qualification
de bout en bout.
