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
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P40c — Bindings Java incrémentaux complets

#### Contexte et résultat requis

U05/U07/U19/U25 demandent le même contrôle dans les chaînes C++ et Java, avec
calcul natif, stratégies enregistrables et budgets publics. Le [transport C par
couche](docs/kernel.md#repair-layer-transport), commit 1e42117bd, complète les
services C de graphe/batch/session, factories/délégation et capture. Les décisions,
alternatives, sources et preuves de ces dépendances sont archivées dans docs/.
Il ne suffit plus d'exposer l'enum Java IncrementalStrategy : porter le contrat
complet et l'employer dans les profils/captures/parcours physiques.
P40/T172, le grand DSL et le backlog **17/22** restent ouverts.

#### État constaté et propriétaires canoniques

- transport/navigation.h possède les records/entrées incrémentaux, les vues
  graphe/changements et la délégation bornée, puis WithRegistries,
  AssembleWithRepairLayers, ResolveSectionsWithStrategies et InspectRepairChoice.
  Les records ABI 11 historiques sont inchangés ; les nouvelles entrées sont
  additives. Le C++ reste l'autorité pour choix, calculs, quotas et publication.
- Le registre C conserve les upcalls et refuse sa fermeture tant qu'un contexte/
  plan/session le retient. Les profils sont des valeurs sans registre. Les
  changements natifs sont immuables partagés ; les sessions isolent leurs grants.
  Les graphes et userdata hôtes gardent leurs obligations de durée de vie.
- modules/rgn-java-bindings/build.gradle.kts définit generateFfm et ses sélections
  jextract, sorties bornées et maximumArgumentBytes (64 KiB par défaut).
  Les nouveaux types/fonctions ne sont pas encore générés/exposés en Java.
- rgn.navigation.search possède les interfaces/classes de recherche statique,
  IncrementalStrategy et ProfileRouting. rgn.internal.transport.search et
  rgn.internal.runtime.search séparent wire et ownership. HostCallbacks et
  SearchCallback/SearchAlgorithmWire portent déjà confinement, erreurs et vues.
  Auditer ces services avant de les étendre ; ne pas dupliquer leurs protocoles.
- NavigationProfile/ProfileComposition et leurs Native* consomment la même
  résolution native. Le statique personnalisé et sa délégation/capture Java sont
  qualifiés ; leurs contrats sont des régressions directes, pas des algorithmes
  à recopier dans la nouvelle façade.

#### Frontières et décisions à établir avant code

1. Générer uniquement les déclarations FFM nécessaires depuis le header C unique,
   sans écrire à la main des layouts/descripteurs concurrents. Auditer la taille
   réelle des arguments Windows. Si nécessaire, organiser les sélections/outils
   existants plutôt qu'augmenter un plafond pour masquer le problème. JDK/jextract
   locaux, hors ligne ; sorties uniquement dans les arbres Gradle existants.
2. Exposer graphe révisable, batch partagé, vraie session et factory incrémentale
   complète (create/advance/mutate/copy/cancel/destroy), snapshots possédés,
   diagnostics par session/retirement et vues/token empruntés. La délégation Java
   doit appeler les vrais LPA*/D* Lite/D* sous les mêmes grants, workspace et
   tranches ; aucune réouverture indépendante ni calcul natif copié en Java.
3. Conserver les rôles dans leurs familles Java, interface publique distincte du
   wire et de l'ownership natif. Pas de nouveau fourre-tout à la racine ni de
   fichier par alias de preset. Les noms qualifiés de types sont dans les imports ;
   un type imbriqué peut utiliser son owner importé. Le DSL reste défini en C++.
4. Raccorder le registre aux captures existantes, puis les choix commun/profil/
   requête et leur provenance externe. Ne pas choisir le gagnant en Java : le
   builder natif tranche. Le bit externe Incremental reste distinct de STRATEGY
   et des droits internes. Aucun grant/autorité renouvelé en reconfigurant.
5. Définir explicitement confinement, pins et fermeture : garder les upcalls/arenas
   jusqu'au retirement natif effectif, empêcher réentrée et réutilisation d'une
   vue expirée, contenir les exceptions sans les laisser traverser FFM. Préserver
   IDs zéro/identités/révisions et les capacités réelles des trois backends.

Documenter ici les contrats retenus, alternatives, limites et au moins trois
sources indépendantes pertinentes avant leurs modifications. Pas de nouvelle
approbation d'architecture pour ces choix dans le périmètre délégué.

Sources primaires initiales déjà consultées :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, upcalls et confinement ; Arena/MemorySegment restent le même écosystème),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable et changements orientés, pas une spécification FFM).
Les [décisions C](docs/architecture.md#incremental-registry-transport) et
[par couches](docs/architecture.md#repair-layer-transport) fixent les contraintes ;
compléter les sources adaptées au générateur et aux interfaces avant ce choix.
Les choix RGN restent des déductions, pas des garanties apportées par ces sources.

#### Prochaine action et critères de fin

1. Auditer la sélection jextract, les classes publiques/wire/runtime de recherche
   et les captures/profils ; tracer chaque fonction C vers sa façade nécessaire.
   Écrire le contrat et le scope, puis générer/compiler FFM sans nouvelle campagne
   native lorsque seuls les stubs/Java changent.
2. Qualifier le protocole généré et la façade sur Windows/Linux : vraies recherches
   et réparations, zéros/révisions/capacités, ressources originales exactes et
   insuffisantes, lifetimes/GC/confinement/réentrée et publication atomique.
   Trois à cinq catégories utiles par lot, pas des assertions dupliquées.
3. Qualifier ensuite les mêmes factories personnalisées et clés par couche dans
   les captures/profils, jusqu'aux commandes/reçus et mutations Ground/Volume/mixte.
   Une inscription inutilisée ou une recherche intégrée seule ne suffit pas.
   Garder les refus physiques et l'autorité engagée lors des réparations.
4. Tester seulement ces composants et leurs régressions directes, selon le scope
   inscrit avant validation dans tools/test/DEVELOPMENT.md. Réutiliser bibliothèques,
   classes et arbres pertinents ; ne pas répéter les campagnes déjà qualifiées
   sans modification/échec/risque non résolu. Si C++ change : formatter write/check
   épinglé et naming ciblé via compdb, fichiers non parsés signalés.
5. Archiver les résultats dans docs/, commit/push segmentés puis remplacer le bloc
   courant. P40 ne ferme pas le DSL entier : poursuivre ensuite les autres écarts
   T172 et les cinq obligations globales sans réduire le périmètre du produit.

#### Contraintes et continuité

C++ autoritatif, runtime indépendant du Studio/profilage/hôte ; aucun algorithme
ou moteur parallèle Java. Distinguer work/grantWork, PMR/scratch, wire et VM/hôte/
allocateur ; aucun RSS plafonné déduit des bytes logiques. Les mutations C ont
un candidat possédé explicite par épisode. Cela ne qualifie pas un appelant C++
qui garde la même adresse de WorkBudget entre épisodes ; conserver cette limite
visible sans ajouter une API artificielle ou un nouveau grant pour un test vert.
Pas de retry/fallback/quota implicite, SDK copié par essai ou cache/profil runtime.
L'édition utilisateur docs/edgn/steering.txt reste hors modifications et index.
L'objectif complet reste actif.
