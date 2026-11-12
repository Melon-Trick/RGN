# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44f — Modèles communs dans catalogues et profils Java

#### Contexte et résultat requis

U03/U04/U19/U25 : un modèle natif déjà déclaré, capturé ou échantillonné doit
pouvoir rejoindre les propriétaires de catalogue/profil appropriés, sans être
réimplémenté comme callback Java hôte. Le terminal [individuel C/Java](docs/build.md#java-prepared-movement)
emploie MovementModel commun et son monde live. L'[audit movement](docs/kernel.md#movement-binding-parity)
constate encore Hosted et HostedMove typés HostMovementModel, alors que les
pointeurs C utilisent le propriétaire de modèle commun. Une signature Java trop
étroite ne doit pas imposer une adaptation physique ou un moteur parallèle.

Socle **12cccccec**, correctif metadata C **7cb182c7d**, ABI **23**. Génération
**462 Java par OS**, argfile **52 602** octets, cap **65 536** inchangé. Les valeurs
Request/Candidate/Sample sont sous MovementModel et MovementCoverage est commun.
Ne pas restaurer les records retirés, vieux owners ou alias. Le backlog reste
**17/22** : le raccord de séquences/candidats ne ferme pas la famille entière.

#### Prochaine action — audit de capture puis contrat avant code

Comparer MovementCatalogue.Hosted, NavigationProfile.HostedMove,
MovementCatalogueWire, NativeMovementCatalogue/Selection, NativeNavigationProfile
et son builder, avec readMovementDefinition/rows et les extensions de profil C.
Tracer modèles, racines et descripteurs à travers create/derive/share/select,
configuration résolue, profil, contexte et consommateur. Distinguer le stockage
natif partagé des seules références Java de durée de vie. Inspecter les hooks de
prêt disponibles avant de proposer un nouvel export ou une collection parallèle.

Élargir les insertions utiles à MovementModel commun seulement avec des captures
correctes. Une liste de wrappers dont close vide sa racine ne suffit pas. Emprunter
la vraie capsule initiale de stubs ; le prêt commun existe pour un modèle, pas de
hook agrégé de catalogue/profil identifié lors de la lecture initiale. Décider
après audit s'il faut un prêt indexé sur les propriétaires existants ou une capture
Java bornée par entrées réellement retenues. Pas de registry globale, modèle
reconstruit ou catalogue temporaire à clé magique pour contourner un manque.

La sélection explicite doit conserver seulement les modèles/racines nécessaires
à ses owners ; ne pas retenir tout un ancien catalogue ou builder pour cacher le
problème. Une dérivation/version immuable et ses remplacements gardent leur
protocole natif de résolution ; ne pas recopier cette logique en Java. Descriptions
et modèles opaques restent distincts : réinsérer un handle ne donne pas le droit
de lui inventer une description modifiable. Garder coûts/permissions/surcharges
sous le contrat T13 ; les modèles opaques refusent les surcharges inconnues.

Les fermetures de captures ordinaires restent indépendantes ; le modèle hôte
initial refuse close tant que les dépendants natifs nécessitent ses stubs. Les
caps de compte/clé/durée/wire/native et la conversion de racines doivent rester
bornés avant allocation. Pas de table O(N) cachée hors limites, de callback sur
provenance invalide ou de renewal de grant. Nettoyer atomiquement les refs sur refus.

#### Décisions et qualification

L'utilisateur délègue l'architecture dans le produit. Écrire ici chaque choix
retenu avant code : raison, alternatives, limites, trois sources primaires
indépendantes pertinentes, puis implémenter sans validation intermédiaire.
Références à recontrôler selon le choix :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[Oracle Linker/Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Ces textes ne prouvent pas nos quotas/lifetimes ; les tests doivent les exercer.

Fixer le scope dans tools/test/DEVELOPMENT.md avant tests : trois à cinq catégories
significatives valeurs/contrats/ressources/ownership/consommateurs et seules
régressions directes Windows/Linux. Exercices : modèles déclarés capturés et traces
réinsérés, modèles hôtes capturés puis wrappers fermés, share/derive/sélection,
remplacements, versions, refus de patches opaques, quotas exacts/réduits, thread/
réentrance, échecs sans fuite et vrais parcours statiques/réparables appropriés
jusqu'aux commandes/reçus. Ne pas déduire toute parité de la compilation des types.

Pas de campagne générale Kernel/Studio/Paper. Java : formatter épinglé,
tokens/idempotence et types package-qualified seulement dans imports. Compiler
Windows puis Linux séquentiellement (tmp incrémental encore commun). Exclure les
compile tasks seulement si aucune source n'a changé depuis compilation explicite.
Inventorier les fichiers avec Git Windows, pas git diff WSL sur tout le dépôt ;
passer la liste explicite au formateur. C++ si nécessaire : write/check épinglé,
naming ciblé, non-parsés explicites. Une ABI modifiée coordonne probes/génération ;
aucune reconstruction native, relink ou génération pour un changement Java seul.

Les autres écarts restent à résoudre dans la même obligation : WorkContext/scratch
et sampleInWorld avancés des modèles hôtes, sampler indépendant MovementBuilder.build,
et checks riches dans les consommateurs historiques. Ne pas les rendre facultatifs
ou fermer la famille avec la seule insertion de modèles communs.

Stockage : **3 674 937 924 octets logiques (3,67 Go)**. Réutiliser objets, bibliothèques,
classes, outils et générations ; aucun SDK copié/rapport brut cumulatif. Les exes
retirés ne doivent pas être recréés hors scope. Garder probes, FlameGraph, fixtures,
licences, steering.txt utilisateur et foxglove. Nettoyer les seuls temporaires après
jobs terminés et contrôle canonique. PYTHONDONTWRITEBYTECODE=1 pour contrôles.

À qualification, archiver contexte/décisions/résultats/limites dans docs/, mettre
à jour audit/backlog uniquement sur preuves, commit/push segmentés, puis remplacer
entièrement cette action. L'objectif global reste actif jusqu'à réalisation complète.


#### Audit et choix avant code — accès aux racines des snapshots natifs

readMovementDefinition et les extensions de profils C acceptent déjà le
MovementModel commun. Le Java limite encore Hosted/HostedMove au modèle hôte.
NativeMovementCatalogue ne possède que son handle ; le profil Java ne capture pas
de tableau de racines et les consumers ne doivent pas retenir tout ce profil.
Le noyau MovementConfiguration contient uniquement ResolvedMovement/MovementChoice
sélectionnés, sans ancien catalogue ; configuration et repair sont deux snapshots
possibles d'un NavigationProfile. Les roots doivent suivre ces valeurs réelles.

Décision : ajouter trois accès metadata ciblés, dans les propriétaires existants,
avant de généraliser les insertions Java. Le catalogue prête les callbacks du
modèle à son index d'entrée réel. Le profil expose un compte total configuration
puis repair, et prête le modèle à cet index aplati. L'ordre est stable pendant la
vie du snapshot immuable ; la même racine peut apparaître plusieurs fois. Le
prêt réutilise borrowHostMovementCallbacks et CallGuard ; aucune copie de modèle,
handle intermédiaire, liste native allouée ou nouvelle registry de racines.
Un modèle intégré donne ABSENT, un hôte sans hook UNSUPPORTED ; un index hors
snapshot est INVALID, distinct de l'absence de callback. Wrong-thread/réentrance
restent explicites. Le hook doit rester pur O(1), sans actuation.

Chaque accès est O(1) temps/mémoire propre, hors callback hôte. Une capture Java
ultérieure parcourt les N indices sous ses limites de compte existantes : O(N)
adaptation metadata et O(H) références réelles, H <= N, sans reproduire le
résolveur ni conserver les wrappers vidés. Ces visites sont des métadonnées du
binding, séparées des crédits des algorithmes natifs comme l'encodage Java ; elles
ne renouvellent aucun grant. Ne pas annoncer le work natif comme CPU total/GC.
Inclure repair dans le compte évite d'oublier un modèle encore retenu pour la
réparation. Les consommateurs Java devront propager le snapshot de racines exact
à travers fermeture/derive/contexte/plans, pas seulement élargir deux paramètres.

Alternatives écartées : map Java clé->modèle reproduisant les remplacements,
captures temporaires de modèles par clé pour chaque lecture, catalogue entier
retenu, API générique void* avec discriminant d'owner et protocole de visite alloué.
Le prêt indexé typé emploie les spans natifs déjà possédés et les hooks existants.
ABI 24 explicite pour disponibilité des exports, aucun nouveau record ; génération
locale sous cap 65536 inchangé, sans SDK copié ou source distante.

Sources indépendantes recontrôlées avant code : draft C++ shared_ptr (dernier
propriétaire/partage), Oracle Linker 25 (stubs liés à l'arena, layouts et exceptions)
et Arrow C Data Interface (responsabilité du producteur/release), liens ci-dessus.
Aucun code de ces projets repris. Ces textes motivent les frontières ; nos tests
prouvent les index, captures, scopes et refus. La généralisation Java reste dans
P44f après ce préalable, sans clôture du backlog ou omission des autres écarts.

Scope avant tests : enrichir les cinq catégories C movement-catalogue
composition/contracts/resources/ownership/publication avec comptes,
prêts, slots primary/repair, erreurs, sélection/réentrance et lifetimes. Régressions
C movement-model ownership/consumers. JVM NativeAbi, MovementCatalogueOwnership,
PreparedMovementOwnership et SourceCompositionChain ; Windows/Linux. Build seulement
rgn_java, ces deux contrats C, profile_layout et abi_mismatch. FFM local ABI24,
probes inchangées sauf version, aucune campagne générale ou exes hors scope.


Le scope FFM inclut aussi les cinq MovementCatalogueFfm existants. Leur ownership
est enrichi d'un vrai modèle hôte Java : les trois nouveaux downcalls atteignent
le hook et retrouvent la capsule originale via le prêt existant. Cela vérifie
les signatures générées, pas seulement la version/layout. Les autres catégories
FFM sont des régressions directes du protocole régénéré. Neuf tâches JVM par OS.
