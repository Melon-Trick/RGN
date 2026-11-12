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
