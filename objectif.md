# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète ;
une unité qualifiée ne ferme pas les obligations restantes.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44b — Trajectoire native dans la validation physique commune

#### Contexte et résultat requis

U03/U04/U19/U25 : les mouvements viennent de l'hôte et Java doit pouvoir
consommer les services réels du kernel C++, sans recopier leurs calculs.
L'[audit des sept headers movement](docs/kernel.md#movement-binding-parity)
identifie les écarts ; il ne qualifie pas toute la famille. Backlog global 17/22.
Le DSL demeure d'abord C++, le produit reste unifié et cette refonte ne constitue
pas encore une publication SDK complète.

Écart prioritaire vérifié : MovementWorld::validate reçoit en C++ un
MovementTrajectory avec duration/sample/bounds. HostWorld::validate et les
raccords classiques RgnValidatePhase/MovementValidator ne donnent à l'hôte Java
que phase/enveloppe globale/travail disponible. Une enveloppe conservatrice peut
suffire à certains validateurs ; elle ne remplace pas l'accès à la trajectoire
et aux poses d'un modèle arbitraire. Le steering dispose déjà d'un emprunt de
trajectoire dans steering_phase.cpp et NativeSteeringPhase, à réutiliser plutôt
que créer une mécanique concurrente.

Le [préalable de génération](docs/build.md#jextract-record-selection) est archivé,
avec ses [choix sourcés](docs/architecture.md#jextract-record-selection).
ABI actuelle 17 ; fichier jextract 49497 octets par OS, cap 65536 inchangé,
marge 16039 octets. Les 441 sources générées par OS restent byte-identiques à
leur baseline. Les arbres, objets, bibliothèques et outils sont réutilisés ;
build reste vers 3,65 Go. Aucun nouveau SDK, archive ou cache par tentative.

#### Prochaine action : contrat sourcé, puis raccord complet

Relire les validateurs concrets Ground/Volume/mixte, les sources/préparations,
les mondes live/planning d'exécution et les phases de steering. Identifier tous
les producteurs/consommateurs du callback commun et les gardes existantes.
Comparer le ScopedTrajectory du steering aux scopes de callback/work/scratch
existants avant de choisir leur composition. Consigner ici les décisions,
raisons, alternatives et limites, après au moins trois sources primaires
indépendantes pertinentes ; ne pas demander une nouvelle revue d'architecture.

Le raccord doit fournir à l'hôte, pendant la validation physique :
- une vue typée de la trajectoire native, duration, sample complet et bounds
  d'intervalle ; conserver vitesse, accélération, hostState et présence de
  contact/support, sans réduire le sample au Reference du steering actuel ;
- les identités/révisions et le contexte de travail/scratch réellement utilisés,
  sans copie de trajectoire, budget réinitialisé ou travail compté deux fois ;
- durée de vie limitée au callback, refus après expiration/hors thread et
  protection contre la récursion pendant les queries de modèle/pose ;
- les résultats et refus effectifs. Ne pas convertir un résultat incomplet ou
  une allocation/work refusée en certificat wholeMovement accepté.

Choisir explicitement l'évolution du callback et son transport avant code.
Éviter un accès ambiant non documenté à une trajectoire courante, les tokens
bruts dans l'API Java ou un nouveau framework de callbacks. Les familles
partagent un mécanisme technique, leurs contrats physiques restent explicites.
Réutiliser QueryContext si adapté, avec ses garanties et limitations coopératives.
Les chemins existants n'obtiennent pas une autorité ou une capacité par défaut.
Toute compatibilité conservée doit rester consommée et déléguer au mécanisme
commun ; retirer la mécanique remplacée, pas conserver du dead code.

Examiner dans ce même raccord checkAnchorBoundary : l'algorithme C++ existant
traite une sphère sur toute la trajectoire avec révision, subdivision, couverture,
work et scratch. AnchorValidator Java, qui vérifie un état exact, n'en est pas
l'équivalent. Définir son accès sur la vue commune et préserver ses diagnostics ;
ne pas recopier la subdivision ou les calculs en Java ni en faire une autorité.

Les engagements publics conservant le modèle, la préparation indépendante de
modèles/endpoints hôtes et les autres diagnostics de préparation relevés par
l'audit restent dans la même obligation de parité après ce lot. Ne pas les
supprimer du périmètre parce que les démonstrations existantes passent.

#### Validation et stockage

#### Décision de raccord retenue avant implémentation

ABI 18 : ajouter le token d'emprunt explicite à RgnValidatePhase, sans changer
les layouts des hosts. Tous ses producteurs/consommateurs C sont migrés ensemble.
Java garde son callback fonctionnel d'enveloppe et ajoute WithTrajectory, dont
l'overload typé permet une lambda/classe nécessitant cette vue ; un appel sans
trajectoire à cette variante refuse Unsupported, jamais un succès. Le transport
sélectionne ce rôle explicite : les validateurs d'enveloppe ne paient pas une
arena/slots inutilisés à chaque arête. Pas de réflexion ou lookup par appel,
ni de recherche ambiante d'une trajectoire courante.

Extraire ScopedTrajectory du steering dans le transport mouvement et le composer
avec SourceScope (mêmes tokens/work/scratch et erreurs latched). Les exports
steering sample/bounds restent consommés et délèguent au mécanisme commun.
Info, sample complet, bounds et checkAnchorBoundary ont des exports de rôle,
trois records fixes (info/frontière/check) et des tags fermés pour détails natifs,
refus/couverture. Le sample réutilise RgnHostMovementSample, contact inclus.
Les erreurs de protocole sont distinctes du résultat natif ; un check conserve
ses diagnostics même en refus. Il ne certifie que le point de référence, pas
le corps, les contacts ou une autorité. Les calculs restent ceux du kernel.

La vue Java réutilise SearchCallback/QueryContext avec slots fixes réemployés
dans une arena confinée, invalidée au retour. La vue publique n'est pas un owner
closeable ; le scope interne ferme les slots/scratch. Les queries suspendent
l'emprunt et le contexte exposé pendant les appels de modèle/pose : une récursion
refuse. Les erreurs de budget/allocation/callback ignorées sont latched avant
d'accepter le statut du validateur. Le travail déclaré par le callback s'ajoute
aux crédits déjà consommés par les queries ; aucun reset ou double comptage.

Choix motivés par quatre sources primaires indépendantes consultées :
[OMPL State/Motion validity](https://ompl.kavrakilab.org/stateValidation.html)
sépare validité d'état, mouvement et géométrie hôte (RGN ne reprend pas son défaut
AllValid) ; [Oracle MemorySegment 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html)
définit confinement/durée de vie ; [Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
illustre les frontières ABI et propriété explicite sans dépendance à sa lib ;
[Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
justifie un scope RAII emprunté. Ces textes ne prouvent pas notre code ni une
collision ; les contrats RGN et tests restent l'autorité sur ses garanties.
Alternatives écartées : copier/échantillonner une trajectoire en Java, créer un
handle persistant ou un second framework, dupliquer le scope du steering,
ou remplacer la validation du mouvement par ses seules extrémités.

Limites assumées : callbacks coopératifs, pas de préemption du temps hôte ni de
garantie sur les allocations Java externes. Scope et slots O(1), sans modèle
dupliqué ; le travail/mémoire des queries restent ceux du kernel et des callbacks.
La subdivision native de frontière peut demander O(2^D) queries et O(D) scratch,
sous les quotas existants ; aucun budget par défaut ajouté pour la faire réussir.

Précision mémoire nécessaire : WorkContext.memory est une arena monotone, pas
directement QuotaResource. Ne pas deviner un refus de quota par dynamic_cast de
cette arena. QuotaResource émettra LimitExceeded, dérivée de std::bad_alloc,
seulement pour son propre plafond ; ses flags/tailles et les catch existants de
bad_alloc gardent leur contrat. Les bridges distinguent cette exception d'un
bad_alloc de l'upstream. Tests directs des plafonds, passage par arena et échec
upstream, puis ressources des scopes partagés. Alternatives écartées : introspecter
une chaîne de ressources ou confondre tout bad_alloc avec un quota local.
Sources indépendantes consultées :
[draft C++ bad_alloc/PMR](https://eel.is/c++draft/mem.res.monotonic.buffer.mem),
[Core Guidelines gestion d'erreur/RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii),
[libc++ memory_resource](https://github.com/llvm/llvm-project/blob/main/libcxx/src/memory_resource.cpp).
La norme décrit la propagation depuis l'upstream ; libc++ est une implémentation
de comparaison, pas notre dépendance ni une preuve pour MinGW/libstdc++.

Avant tests, scope exact dans tools/test/DEVELOPMENT.md : trois à cinq catégories
significatives par comportement et seules régressions directes. Prévoir un
mouvement hôte dont l'intérieur diffère des seules extrémités, queries à plusieurs
intervalles, couverture/refus/révisions, quotas ignorés ou épuisés, callback expiré,
thread/réentrance et consommation physique jusqu'aux reçus. Régresser le steering
qui partage l'emprunt, et les raccords communs effectivement modifiés ; aucune
campagne globale par défaut ni succès déduit du seul codec.

Toute extension ABI met ensemble définitions, probes de chaque champ, FFM et
consommateurs C/Java ; mesurer le préflight sous le cap inchangé. C++ possédé :
formatter épinglé write/check avant build, naming avec bases existantes et non
parsés explicites. Java : format, tokens/idempotence/imports. Pas de nouveaux
réglages comportementaux cachés, retries, IO de production ou SDK par essai.
Garder FlameGraph/entrées utiles de profilage/Studio, licences et références ;
préserver steering.txt et foxglove. Retirer les exécutables de tests devenus
inactifs après qualification en conservant les objets et bibliothèques.
Archiver le résultat dans docs/, commit/push segmentés, puis remplacer entièrement
ce bloc par la prochaine tâche. Ne pas réduire l'objectif global.

Précision de relecture avant clôture : seules les réponses géométriques refused/
unsupported restent non terminales pour une validation indépendante. Les erreurs
invalidInput/invalidSettings/missingData/phaseLimit sont aussi latched, comme les
erreurs de ressources/cohérence. Un modèle dont un sample manque et un check de
frontière aux paramètres invalides ne doivent pas devenir READY si le validateur
ignore leur erreur. Ajouter ces cas à TrajectoryContract contracts, puis rejouer
les cinq catégories et régressions directes affectées sur les deux OS. Les trois
contrôles QuotaResource déjà qualifiés ne changent pas. La correction reste dans
le scope P44b ; pas de nouveau mécanisme ni budget.
