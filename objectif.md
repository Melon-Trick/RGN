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


#### Audit et choix avant code — candidat individuel C

Lecture des prepareMovement/sampleMovement et Attempt natifs : le candidat est
constructible uniquement par la préparation, copie requête/programme/révisions,
mais ne possède pas modèle/monde. Les deux fonctions bornent travail et scratch,
refusent incohérence/erreurs ignorées et rendent MovementStatistics. Les séquences
les utilisent ; elles ne fournissent pas cette opération individuelle au binding.
HostWorld historique conserve une révision fixée et projette le validateur sur
wholeMovement avec quelques refus : le réutiliser tel quel perdrait le contrat
MovementBodyCheck et la cohérence live demandés ici.

Décision : exposer d'abord le candidat individuel C, puis sa façade Java sur les
mêmes exports. RgnPreparedMovement possède le candidat natif et une référence au
MovementModel commun, sans plan, géométrie copiée, session ou autorité. Un adaptateur
MovementWorld local au transport copie les descripteurs hôtes live : lecture O(1)
de révision/gravité, validation riche et sampler SnapshotPoseHost déjà existant.
Les stubs/programmes/user demeurent hôte-owned jusqu'à destruction du candidat ;
le futur owner Java conservera leurs capsules comme le terminal de séquence.

La validation reçoit la vraie trajectoire via TrajectoryScope/SourceScope existants
et rend RgnMovementCheck (detail/refusal/coverage/source/hasCheck). Le dispatch reste
séparé. Ne pas inventer wholeMovement ou convertir tous les refus en capability.
Pose réutilise sampleHostPose ; encodages candidat/sample rejoignent movement/wire
partagé plutôt que dupliquer les conversions dans chaque export. L'adaptateur ne
fournit aucun algorithme de mouvement, commande ou certificat géométrique par défaut.

Préparer appelle prepareMovement, puis publie un handle seulement sur candidat
valide ; refus conserve détail/refus/statistiques et aucun candidat fictif.
Inspect copie des facts immuables ; sample appelle sampleMovement sur le monde
live conservé. Chaque sample reçoit ses propres grants explicites de travail et
scratch, sans renouveler un budget d'exécution. Une erreur de métadonnées est
latched pendant l'appel et ne peut devenir READY ; les ressources épuisées gardent
leur priorité. Réinitialiser ce seul diagnostic à l'opération explicite suivante,
jamais la révision ou le budget. Mutation world/model entraîne STALE sans sample.

Caps séparés : taille fixe du propriétaire/adaptateur rapportée, scratch natif et
travail ; stockage des modèles partagé, captures hôtes/VM et metadata allocateur
exclus. Un modèle initial hôte refuse close tant que le candidat en dépend ; une
capture ordinaire se ferme indépendamment. Accès thread/CallGuard existants,
borrowCallbacks commun et destruction explicite. Coût propre O(1) temps/stockage
par création/inspection/libération, hors appel physique natif/hôte/allocation.

Alternatives écartées : séquence d'une phase présentée comme candidat individuel,
reconstruction du candidat depuis DTO, monde figé masquant les changements,
nouvelle autorité ou protocole de tokens, et élargissement Java des signatures
Hosted sans audit des racines. L'insertion commune, les callbacks avancés et le
sampler indépendant restent ensuite à raccorder, sans les déclarer optionnels.

Sources primaires indépendantes recontrôlées le 12 novembre : draft C++ shared_ptr
(partage et dernier propriétaire), Oracle Linker 25 (stubs/arena et layouts C),
Arrow C Data Interface (release et responsabilité du producteur), liens ci-dessus.
Aucun code repris, aucune dépendance ajoutée. Ces sources motivent le transport ;
les scopes et la physique restent qualifiés par nos tests. ABI 23 explicite,
probes de chaque champ nouveau, génération locale sous cap 65536 inchangé.

Scope avant tests : C prepared-movement cinq catégories valeurs/contrats/ressources/
ownership/consommateurs ; régressions C movement-preparation et trajectory cinq
chacune, modèle ownership/consumers. JVM NativeAbi et GenericPreparation cinq pour
la génération/codecs partagés, Windows/Linux. Pas de campagne globale ni relink
hors cibles rgn_java, contrats sélectionnés, profile_layout et abi_mismatch.
