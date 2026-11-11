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

### Action courante — P38b.3 — registre Java retenu par le suivi et phases locales

#### Contexte et résultat visé

U25 exige la parité d'extension jusque dans les commandes physiques.
Le [registre C possédé](docs/kernel.md#c-steering-registry) et sa
[façade Java typée](docs/kernel.md#java-steering-registry) fournissent
les contributions, axes, recettes et programmes, avec validation,
crédits et scratch natifs. [Décisions et limites](docs/architecture.md#java-steering-registry),
[qualification du lot de préférences](docs/build.md#java-steering-registry).
Les calculs intégrés ne sont pas dupliqués dans Java.

Le transport `rgnFollowingAdmitWithRegistry` conserve déjà le registre
par la politique native. Il faut retenir aussi ses stubs dans le plan
Java, au même point de publication, puis raccorder les phases locales.
`NativePlan.enterNative` efface aujourd'hui les erreurs de ses callbacks
hôtes ; `NativeExecution` lit `callbackFailure` à la sortie. Le registre
possède sa propre cause de callback : intégrer cette cause sans registre
ambiant, table globale ni duplication des protocoles de propriétaire.

#### Prochaine action concrète

1. Étendre `PathFollowing.Request` avec une sélection explicite et des
   constructeurs compatibles. Adapter `FollowingWire.admit` et `NativePlan`
   au registre, en plus de `FollowingProgramWire`. Retenir le candidat
   seulement si le bit natif committed est observé, avant tout décodage
   susceptible d'échouer. Un refus garde l'ancien registre et sa source.
   Fermer le plan natif avant de retirer les racines Java. La fermeture
   du registre conserve ses stubs si C signale une rétention active.
2. Raccorder l'effacement et la lecture des erreurs de calcul au cycle
   de l'appel existant. Deux plans partageant un registre restent isolés
   dans leurs admissions et diagnostics. Refuser réentrance/confinement
   sans libérer une dépendance encore utilisée. Réutiliser les règles
   des modèles hôtes et des sources de suivi existants.
3. Paramétrer les helpers communs de `steering_phase.cpp` avec le registre
   explicite. Préparation et continuation, recettes et programmes de
   profil utilisent les mêmes noyaux et la même autorité. Ajouter des
   entrées C compatibles puis leur sélection jextract ; les signatures
   antérieures conservent les modes intégrés. Documenter la rétention
   nécessaire ou l'emprunt par appel avant de créer les surcharges Java.
4. Exposer ces phases à la façade Java existante, sans nouveau runner ni
   cycle physique parallèle. Les plafonds d'observations, crédits,
   conversions, scratch, révisions, admission et reçus restent effectifs.
5. Qualifier trois à cinq catégories ciblées Windows/Linux : commandes
   et arrivée/arrêt observés, remplacement et refus d'admission, erreurs
   de callback et réentrance, quotas et epochs, partage/confinement et
   fermeture refusée pendant rétention. Rejouer les régressions directes
   indiquées dans tools/test/DEVELOPMENT.md. Réutiliser builds/jextract
   locaux ; aucune campagne globale par défaut. Documenter, commiter
   et pousser les unités cohérentes avant d'avancer.

#### Contraintes et références

Les recettes/programmes possèdent leurs données ; le registre possède
les fonctions hôtes. Ne pas rendre le registre implicitement global ou
capturé par chaque recette. Le choix admis doit conserver ses fonctions
jusqu'à la destruction du dernier consommateur. Ne pas fermer de stub
sur un refus ni remplacer le mouvement engagé pendant une réparation.
Les erreurs retournées ne doivent reprendre aucune ancienne exception
d'un autre appel. Les coûts VM/hôtes restent hors des quotas natifs
mesurés, avec leurs plafonds déclarés. Le backlog global reste **17/22**.

Avant une décision supplémentaire, documenter rationale, alternatives,
limites et trois sources indépendantes pertinentes. L'architecture est
déléguée ; ce raccord ne demande pas d'approbation par étape.
[C++ Core Guidelines, interfaces et RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii),
[Java 25 Linker, ABI et durée de vie des upcalls](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180, compatibilités de contrat](https://google.aip.dev/180).
