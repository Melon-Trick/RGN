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

### Action courante — P42b — Façade Java du catalogue natif partagé

#### Contexte et résultat requis

Le [catalogue possédé C](docs/kernel.md#movement-catalogue-transport) et ses
[40 validations ciblées](docs/build.md#movement-catalogue-transport) sont archivés,
commit 260683b8f. U04 demande disponibilité commune et sélection explicite par
profil ; U07/U19/U25 demandent versions immuables, partage borné et même contrôle
Java. La liste plate Java actuelle ne satisfait pas le catalogue autonome.

Exposer la construction/version/inspection/partage du même propriétaire natif et
son usage réel par profile.movements(catalogue.select(...)). Conserver descriptions
physiques complètes, génération multi-durée, modèles hôtes et surcharges profil
atomiques. Ajouter un mouvement disponible ne doit activer aucun profil.
Les droits de requête ne doivent jamais remplacer une définition physique.

#### Décisions et démarche avant code

1. Générer les records et huit fonctions additifs dans l'unique RgnNative de
   chaque OS ; anciens layouts et ABI 11 inchangés. Etendre le probe de layout
   C/FFM et vérifier exports/signatures réels, pas seulement présence des sources.
   Réutiliser jextract/JDK/builds locaux et le cap d'arguments 65 536 octets.
   Refuser un dépassement explicitement, sans relever silencieusement ce cap.
2. La façade consomme create/share/inspect/entry/find/destroy et l'assemblage
   canonique WithCatalogue. Aucune table de résolution ou logique physique Java.
   Les limites native payload/conversion/work, wire/copie et sélection sont
   explicites et distinctes. Les rapports ne sont pas une borne heap/RSS.
3. Auditer avant signatures publiques NativeHostMovementModel, les profils,
   requêtes et scopes FFM. Fixer qui retient chaque callback après fermeture du
   catalogue de base, partage, remplacement, sélection et fermeture d'un profil.
   Ne pas retenir tous les ancêtres ou tout le catalogue uniquement pour garder
   un modèle sélectionné. Tout destroy refusé laisse ses arenas utilisables.
4. Construire les valeurs dans rgn.movement, codecs dans internal.transport,
   owners dans internal.runtime, selon les familles existantes. Distinguer
   description/version de modèle et génération ; ne pas réduire une entrée à
   CubicMovement avec sa durée unique. Réutiliser les records physiques cohérents
   et le codec objectif/génération au lieu de créer un deuxième protocole.
5. La sélection est une composition bornée du service natif, y compris vide.
   Son setup possède une part indépendante avant le terminal et libère toute
   acquisition sur remplacement/abandon/échec. Les clés extensibles restent des
   clés. Les configurations copiées doivent survivre aux vues natives sans
   pointeur transfer vers un record expiré.
6. Les anciens appels mouvements/liste restent adaptateurs au même owner ;
   retirer les conversions devenues inutiles avec leurs consommateurs et tests.
   Qualifier les anciens profils touchés. La génération seule ne clôt pas P42b,
   le DSL complet ou T172.

Sources primaires indépendantes relues pour le choix de transport :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/upcalls/arenas), et le draft ISO C++
[memory_resource](https://eel.is/c++draft/mem.res)/[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(un seul travail indépendant). Vérifier les pratiques FFM/Arena avant code de
lifetime ; documenter toute décision supplémentaire ici avec trois sources
pertinentes, alternatives et limites. Les règles de sélection/permissions sont
celles de RGN déjà approuvées, pas une nouvelle architecture à faire approuver.

Alternatives rejetées : moteur Java parallèle, parsing textuel obligatoire,
catalogue recopié par profil, simple filtre Java sans propriétaire natif, durée
unique imposée, PMR local, augmentation implicite de budget ou ancêtres épinglés.

#### Validation et fin

Fixer le scope dans tools/test/DEVELOPMENT.md avant tests. Cinq catégories Java
significatives : composition/version/sélection ; contrats/refus atomiques ;
ressources exactes puis insuffisantes ; ownership/thread/GC/callbacks ;
publication et effets physiques statiques/réparables Ground/Volume/mixte.
Pour le protocole généré, vérifier layout/alignment/offsets C/FFM, symboles et
appels réels avant de qualifier la façade. Aucun succès ABI ne vaut trajet.
Réutiliser les fixtures existantes avec leurs hypothèses, les anciens profils
et les seules régressions directes des codecs/owners effectivement modifiés.

Utiliser les arbres existants Windows/Linux et les outils locaux. Formatter
épinglé pour C++ et Java possédé ; naming des seules unités C/C++ modifiées avec
les bases existantes, non parsées explicites. Aucun nouveau SDK/cache/campagne
ou profil implicite. Préserver steering.txt, foxglove et FlameGraph.

Archiver résultat/contexte/sources/preuves/limites dans docs/, commit/push de
l'unité puis remplacer ce bloc par la suivante. Garder le backlog global honnête.
Prochaine action : whitelist FFM, probe natif et contrôle des stubs, puis audit
ciblé des lifetimes et raccord public au constructeur de profils existant.
