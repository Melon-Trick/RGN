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

### Action courante — P38 — exposition des registres de calcul natifs

#### Contexte et résultat visé

L'[audit des contrats](docs/build.md#binding-contract-coverage) et
l'[usage du DSL](docs/kernel.md#native-dsl-usage) situent les raccords
ordinaires et les écarts avancés. `SearchRegistry`,
`IncrementalSearchRegistry`, `SteeringRegistry` et `SmoothingRegistry`
permettent au consommateur C++ d'inscrire ses calculs. Les bindings
utilisent leurs registres intégrés. Le callback Java `SmoothingPass.Strategy`
permet une passe directe, sans exposer tout le registre natif.

Commencer par le steering. Son contrat de préférence synchrone permet
une première inscription substituable sans exposer l'état d'une query
ou d'une session de recherche. Conserver le calcul et la validation
native des compositions, puis la préparation physique et l'autorité.
Les autres familles et le catalogue autonome restent au backlog. Ce
séquencement garde le périmètre complet de parité U25.

#### Prochaine action concrète

1. Relire `SteeringRegistry.add`, ses contrats de calcul et de validation,
   ainsi que les appels du transport dans `steering.cpp`,
   `steering_recipe.cpp`, `steering_phase.cpp` et `following.cpp`.
   Identifier le point de composition commun qui permet d'injecter un
   registre possédé sans copier ses algorithmes ou multiplier les propriétaires.
2. Définir le transport C additif, la façade Java par famille et la
   rétention des callbacks jusqu'au dernier consommateur. Réutiliser
   les mécanismes de confinement, erreurs et dépendances existants,
   notamment le modèle hôte retenu. Documenter choix, alternatives,
   limites et trois sources indépendantes avant le contrat et le code.
3. Raccorder les points d'entrée ordinaires de recette, programme,
   profil et suivi. Préserver les signatures et registres intégrés
   existants. Les clés et axes restent extensibles selon le C++ ;
   la composition n'accepte aucune inscription factice.
4. Qualifier trois à cinq catégories sur Windows et Linux dans les
   arbres existants. Couvrir le calcul personnalisé réellement appelé,
   sa validation y compris à poids nul, les axes incompatibles, les
   quotas, les exceptions, la réentrance et les durées de vie jusqu'au
   mouvement admis. Garder l'arrêt et les reçus sous l'autorité existante.
   Archiver les preuves dans docs/, commiter et pousser les unités cohérentes.

#### Contraintes de conception

Les callbacks de calcul et de validation sont synchrones et sans effet
sur le monde. La configuration capturée est immuable et ne contient pas
d'historique d'agent partagé. Les crédits et le scratch natifs restent
cumulatifs ; les allocations VM et celles de l'hôte gardent leur périmètre
explicite. Une fermeture, un remplacement ou une exception ne peut
invalider un stub encore utilisé par un consommateur natif.

La ressemblance d'une méthode Java avec le C++ ne prouve pas sa parité.
Vérifier les données et capacités effectivement transmises. Les
sources de l'audit motivent cette première analyse ; compléter les
sources du contrat retenu avant l'implémentation.
[C++ Core Guidelines, interfaces et ressources](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Arena, durée de vie et confinement](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
[Google AIP-180, compatibilités de contrat](https://google.aip.dev/180).
