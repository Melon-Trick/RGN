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
