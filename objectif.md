# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible. Le DSL existe en C++ ; les bindings
ne constituent pas un second moteur ni une copie des algorithmes.

### Action courante — P42b2 — Catalogue public Java et sélection fluide

#### Contexte et résultat requis

Le [catalogue possédé C](docs/kernel.md#movement-catalogue-transport) et ses
[40 contrôles ciblés](docs/build.md#movement-catalogue-transport) sont archivés.
Le [protocole FFM](docs/kernel.md#movement-catalogue-ffm), ses neuf layouts et
[huit fonctions qualifiées](docs/build.md#movement-catalogue-ffm) sont archivés,
commit 850951fce poussé. U04 exige une disponibilité commune puis une sélection
explicite par profil ; U07/U19/U25 imposent partage borné et même contrôle Java.
La liste plate actuelle ne satisfait pas le catalogue autonome.

Exposer la construction/version/inspection/partage du même propriétaire natif et
son usage réel par profile.movements(catalogue.select(...)). Conserver descriptions
physiques complètes, génération multi-durée, modèles hôtes et surcharges profil
atomiques. Ajouter un mouvement disponible ne doit activer aucun profil.
Les droits de requête ne doivent jamais remplacer une définition physique.

#### Audit et décisions avant signatures publiques

1. Lire NativeProfileBuilder/NativeNavigationProfile, ProfileCompositionState,
   NativeHostMovementModel et les codecs MovementRequestWire/MovementWire.
   Définir une seule représentation publique cohérente de description/version
   et génération ; ne pas réduire une entrée au CubicMovement à durée unique.
   Le programme déclaratif natif reste un segment cubique ; les modèles hôtes
   sont l'extension réelle, pas une promesse d'interprète arbitraire.
2. Organiser par responsabilité : catalogue public dans sa famille movement,
   codec dans internal.transport et owner dans internal.runtime. Eviter un Java
   fourre-tout, les algorithmes dupliqués et une classe/fichier par simple alias.
   Réutiliser les records physiques/diagnostics cohérents et le lecteur natif
   objectif/génération ; documenter tout écart public nécessaire ici avant code.
3. Fixer qui détient chaque callback après share, nouvelle version, remplacement,
   sélection, abandon et fermeture de profil. Arena.ofConfined a une durée de vie
   manuelle, pas une libération automatique par GC ; NativeHostMovementModel
   ferme ses arenas seulement après destroy natif réussi. Le natif refuse ce
   destroy tant qu'un catalogue/profil/programme retient le modèle. Préserver
   cette garde et vérifier sa portée ; ne pas inventer de Cleaner concurrent,
   chaîne d'ancêtres ou rétention de tout le catalogue pour un seul mouvement.
4. La sélection possède une part indépendante avant son terminal de setup.
   Son remplacement/abandon/échec libère toute acquisition sans fermer l'owner
   publié ; les refus thread/réentrance ne détruisent aucun stub. Les setters
   restent atomiques, sans sorties partielles ni retry. Ne pas confondre données
   de sélection et nouvelle résolution Java.
5. Les plafonds native payload/conversion/work, wire/copie et sélection sont
   publics et distincts ; zéro est explicite. Les lectures entry/find copient
   clés/durées/physique sous limites et ne laissent pas transfer pointer vers un
   record expiré. Distinguer statistiques de build et état live, ainsi que
   répertoire partagé et seules entrées sélectionnées. Aucun cap heap/RSS ou
   agrégé de toutes les versions n'est fourni par ces compteurs.
6. Brancher l'assemblage canonique WithCatalogue, y compris sélection vide et
   surcharges de setup. Conserver les anciennes listes comme adaptateurs au même
   owner et retirer les conversions devenues inutiles avec leurs consommateurs.
   Le catalogue et les profils gardent leurs règles de révision natives ; aucune
   monotonie ou capacité physique n'est déduite d'un nom de clé.

Sources primaires indépendantes relues :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership), Oracle
[Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)/[Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(un travail pour ABI/upcalls/scopes), et le draft ISO C++
[memory_resource](https://eel.is/c++draft/mem.res)/[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(un travail pour stockage/détention). Trois travaux, pas six. Les contrats de
sélection/permissions sont ceux de RGN approuvés. Documenter toute nouvelle
proposition avec raisons, alternatives, limites et trois sources pertinentes ;
aucune validation d'architecture supplémentaire n'est nécessaire dans ce scope.

Alternatives rejetées : moteur Java parallèle, catalogue recopié par profil,
simple filtre sans owner natif, durée unique imposée, PMR local, budgets implicites,
ancêtres épinglés ou stubs fermés alors que le natif les détient encore.

#### Validation et fin

Fixer le scope dans tools/test/DEVELOPMENT.md avant tests. Cinq catégories Java
significatives : composition/version/sélection ; contrats/refus atomiques ;
ressources exactes puis insuffisantes ; ownership/thread/GC/callbacks ;
publication et effets physiques statiques/réparables Ground/Volume/mixte.
Utiliser les fixtures existantes avec leurs hypothèses. Qualifier les anciens
profils et seules régressions directes des owners/codecs effectivement modifiés.
Les stubs déjà qualifiés ne prouvent pas cette façade ni un trajet.

JDK/jextract 25 locaux, cap d'arguments 65 536 inchangé, arbres Windows/Linux
existants et cache WSL --project-cache-dir build/gradle/root/cache. Exclure buildNative
seulement après construction ciblée des produits, generateFfm après génération
réussie. Formatter épinglé C++ et Java possédé ; naming des seules unités C/C++
modifiées via les bases existantes, non parsées explicites. Aucun SDK/cache,
campagne ou profil implicite. Préserver steering.txt, foxglove et FlameGraph.

Archiver résultat/contexte/sources/preuves/limites dans docs/, commit/push de
l'unité puis remplacer ce bloc. Garder T172 et le backlog honnêtes.
Prochaine action : relever les vrais besoins de détention des modèles et figer
les signatures publiques/quotas dans ce fichier, puis implémenter le codec et
l'owner catalogue et leur raccord au constructeur de profils existant.
