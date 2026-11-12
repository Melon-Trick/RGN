# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44e — Préparation individuelle et écarts des modèles

#### Contexte et résultat requis

U03/U04/U19/U25 : l'hôte doit contrôler les vrais modèles C++, leur préparation,
échantillonnage, physique et diagnostics depuis les façades, sans algorithme Java
concurrent. L'[audit movement](docs/kernel.md#movement-binding-parity) garde des
écarts précis. Backlog global **17/22** ; ne pas fermer l'obligation DSL/parité avec
la seule préparation de séquences ou quelques consommateurs physiques.

Socle **4fa0c99c8**, ABI **22**. Le terminal générique C/Java et ses propriétaires
sont [documentés](docs/build.md#java-generic-movement-preparation). Les modèles
communs, queries live et facts de séquence ont leur raccord ; ne pas reconstruire
une autre autorité, un modèle ou un générateur Java pour combler le reste.

#### Prochaine action — audit natif/C/Java avant choix et code

Comparer prepareMovement/sampleMovement et MovementPreparation/Statistics natifs
aux surfaces C et Java : candidat arbitraire préparé, échantillonnable avant
admission, statuts/refus/couverture, travail, pics et provenance. samplePending et
un rapport de séquence ne remplacent pas ces opérations. Identifier le plus petit
propriétaire réutilisable qui préserve modèle, monde et scopes ; consigner les
preuves de raccord présentes et les écarts réels dans l'audit existant.

Vérifier aussi la dépendance : les insertions MovementCatalogue.Hosted et
NavigationProfile.HostedMove demandent encore HostMovementModel. Une simple
substitution par MovementModel serait insuffisante si une capture close vide sa
racine ; retenir la capsule initiale de stubs par le prêt natif commun sous quotas,
pas un catalogue/profil entier. Décider l'ordre du raccord après cet audit.

Conserver explicitement les autres distinctions à résoudre dans la même famille :
WorkContext/scratch direct et sampleInWorld des modèles avancés ; sampler
MovementPoseSampler indépendant de MovementBuilder.build, distinct de la pose du
monde ; résultat riche MovementWorld.validate et sa couverture/refus/source,
qui ne se réduit pas au Status projeté par le validateur Java actuel. Ne pas
annoncer ces écarts facultatifs parce que les fixtures existantes passent.

#### Décisions et qualification

L'utilisateur délègue l'architecture dans le produit. Avant code, écrire ici les
choix retenus, raisons, alternatives, limites et au moins trois sources primaires
indépendantes pertinentes, puis implémenter sans validation intermédiaire.
Références de propriété à recontrôler selon le choix :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Ces textes ne prouvent pas nos quotas/lifetimes ; les tests doivent les exercer.

Fixer le scope exact dans tools/test/DEVELOPMENT.md avant tests : trois à cinq
catégories significatives du comportement modifié et seules régressions directes,
Windows/Linux selon couche. Pas de campagne générale. Tout changement ABI coordonne
probes, génération et consommateurs sans relever les grants. Réutiliser le scope
physique, les codecs et le propriétaire de modèle existants ; aucun owner par preset.

C++ modifié : formatter épinglé write/check, naming ciblé avec bases existantes et
non-parsés explicites. Java : formatter, tokens/idempotence ; types package-qualified
uniquement dans imports. Aucune reconstruction/relink/génération native pour un
changement Java seul. Compilations Java Windows puis Linux séquentielles ; après
compilation explicite inchangée, exclure les deux compile tasks au lancement seul
des tests. Ne pas compter plusieurs passages d'une catégorie comme plusieurs preuves.

Stockage de départ : **3 672 688 379 octets logiques (3,67 Go)**. Réutiliser arbres,
objets, bibliothèques, classes, outils et générations ; aucun SDK copié ou archive
brute. Nettoyer les seuls temporaires/exes inactifs après fin des jobs et contrôle
canonique. Garder FlameGraph, fixtures utiles, licences, steering.txt utilisateur
et foxglove. PYTHONDONTWRITEBYTECODE=1 pour contrôles techniques.

À qualification, archiver contexte/décisions/résultats/limites dans docs/, mettre
à jour l'audit/backlog uniquement sur preuves, commit/push segmentés, puis remplacer
entièrement cette action par la suivante. L'objectif global reste actif.
