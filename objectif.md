# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif jusqu'à réalisation complète.
Un lot ciblé ne qualifie pas tout le produit ou une famille entière.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44h — Déclaration avec sampler de pose indépendant

#### Contexte et résultat requis

U03/U04/U19/U25 : MovementBuilder natif sait construire sa déclaration avec un
MovementPoseSampler partagé. Cette surcharge n'est pas la pose du monde, ni un
modèle hôte qui réimplémente la courbe. Java doit pouvoir composer le vrai builder
et le MovementModel commun, avec une pose opaque hôte possédée et des crédits/
scratch réels. L'[audit](docs/kernel.md#movement-binding-parity) garde aussi les
checks riches des consommateurs historiques ouverts ; ne pas les supprimer ou
clore la parité à partir de ce seul raccord.

Socle **23c572507**, poussé : [contextes physiques des modèles](docs/build.md#host-model-physical-context),
ABI **25**, 462 Java FFM/OS, cap jextract65536. Les callbacks de modèle consomment
QueryContext ; Result.work/available/used y ont disparu. sampleInWorld observe
metadata/pose du candidat sous le même contexte, sans validation récursive.
Ne pas restaurer l'ancien protocole ou un modèle synthétique pour la déclaration.

#### Prochaine action — audit des propriétaires avant contrat/code

Lire movement_builder.h, son implémentation/declaration.h et les tests natifs de
MovementPoseSampler ; comparer build(revision, shared_ptr<sampler>) avec
MovementCatalogue.Description, MovementDefinition C, model.h/.cpp et les codecs.
Identifier le terminal approprié de création du MovementModel commun, sans
catalogue temporaire à clé magique ou réimplémentation Java de la déclaration.
Tracer mémoire, coûts, révisions, pose aux endpoints/intérieur et physique sous
prepareMovement/sampleMovement, séquences, profils et captures.

L'ownership doit être résolu AVANT d'ajouter la factory : les prêts de capsules
C identifient actuellement HostMovement concret, et les roots Java sont typés
HostMovementModel. Un sampler indépendant ne doit pas être déguisé en ce modèle.
Comparer une généralisation cohésive du prêt/capsule existant aux autres options,
sans second registre de roots, protocole par consumer ou dépendance binding dans
le kernel. Préserver captures ordinaires fermables indépendamment, refus de
fermeture du propriétaire de stubs initial tant que nécessaire, racines exactes
par snapshot et diagnostics originaux. La pose dépendante du monde reste distincte.

Comparer aussi le sampler Java déjà utilisé par les hôtes de suivi : son contrat
available/used n'est pas automatiquement celui du sampler natif indépendant.
Choisir explicitement la surface avec QueryContext, grants, erreurs latched,
thread/réentrance, expiration des vues et stabilité des programmes sous révision.
Ne pas ajouter des overloads de compatibilité inutilisés ou une API hôte nommée
walk/jump/dash. Les positions et la courbe continuent de venir du builder C++.

Avant code, consigner ici les décisions : raison, alternatives, limitations et
au moins trois sources indépendantes pertinentes relues. Sources candidates :
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[draft C++ memory_resource](https://eel.is/c++draft/mem.res),
[Oracle Linker/Arena25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Les deux pages du draft C++ constituent une même source indépendante. Ces textes
motivent les mécanismes ; nos tests prouvent quotas/lifetimes. Pas de nouvelle
approbation d'architecture : l'utilisateur délègue ces choix dans le produit.

#### Qualification à fixer avant tests

Trois à cinq catégories pertinentes : valeurs/replay de pose, contrats et refus,
ressources exactes/réduites, ownership/captures, consommateurs physiques. Inclure
pose endpoints/intérieur sous modèle/source cohérents, différences sampler
indépendant/pose du monde, capacités absentes, refus/exception, allocations et
consommations échouées ignorées, scopes expirés/mauvais thread, fermeture des
entrées/captures/profils, commandes/reçus effectifs. Pas de succès basé seulement
sur les signatures compilées. Préserver les surcharges opaques T13 et les crédits
cumulatifs ; ne pas réinterpréter une capture comme description modifiable.

Inscrire les seuls noms de composants/régressions dans tools/test avant exécution.
ABI modifiée : header, probes complètes, génération locale sous cap inchangé,
consommateurs C/Java migrés ensemble. Java seul : aucun rebuild/FFM/relink.
C++ : formatter épinglé write puis check, naming ciblé avec DB existante et fichiers
non parsés explicites. Java : formatter/tokens/idempotence, types qualifiés
seulement imports ; distinguer les clés de stratégies des noms de types.
Compiler Java Windows puis Linux séquentiellement ; tmp incrémental commun.
Ne sauter compile tasks qu'après compilation explicite inchangée. Pas de nouvelle
campagne générale Kernel/Studio/Paper ou performance sans changement pertinent.

#### Ressources et fin de lot

Build **3 677 206 393 octets logiques (3,68 Go)**. Dix exes de contrats inactifs
retirés, objets/libs/probes conservés ; relinker seulement les cibles du nouveau
scope, jamais tous les anciens tests. Aucun SDK copié, archive brute cumulative,
cache/runtime IO implicite ou téléchargement de source de production.
Nettoyer les seuls temporaires après jobs terminés et contrôles canoniques,
non suivis/non liés. Conserver les 115 SVG/folded build, fixtures, licences,
steering.txt utilisateur et foxglove.

À qualification, archiver contexte/décisions/résultats/limites dans docs/, mettre
à jour audit/backlog uniquement sur preuves, commit/push segmentés, puis remplacer
entièrement l'action courante. Pas de journal terminé dans objectif.md.
