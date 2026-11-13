# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une validation ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U07/U14/U25. L'utilisateur demande une architecture professionnelle et
autorise la refonte des bindings. [JNI direct est retenu](docs/architecture.md#jni-binding-refoundation).
Le DSL, les modèles, résolutions et algorithmes restent C++ ; Java donne le même
contrôle sur configurations, quotas, callbacks, diagnostics, requêtes et exécution.
La parité publique complète reste le résultat requis, pas un ensemble de probes
internes. Garder le produit unifié et supprimer les anciens chemins après leurs
derniers consommateurs, sans publication d'un SDK partiel comme produit achevé.

Le [support JNI commun](docs/architecture.md#jni-common-support), les
[valeurs publiques/chargeur](docs/build.md#jni-public-values), les
[modèles/préparations](docs/build.md#jni-movement-owners), le
[catalogue](docs/build.md#jni-catalogue-owner), la
[sélection](docs/build.md#jni-selection-owner), les
[choix de steering](docs/build.md#jni-steering-choice-owner) et les
[profils](docs/build.md#jni-profile-owner) sont disponibles dans leur périmètre.
Le profil possède les vraies configurations/requêtes C++ et capture les mêmes
modèles/variants ; sa qualification interne ne ferme ni les contextes ni le DSL.
Le [volume sparse JNI](docs/build.md#jni-volume-owner) possède maintenant le
vrai shared_ptr<const Volume> et ses requêtes, avec callbacks synchrones et quotas.
Sa factory publique reste à porter. Ce propriétaire est la
dépendance à utiliser dans NavigationBuilder::volume ; ne pas recréer sa géométrie.
La [politique externe du profil](docs/architecture.md#native-profile-request-policy) est
native. Les [types de collections](docs/architecture.md#jni-erased-input-types)
sont vérifiés avant opérations JNI spécialisées, sans coercition.

JNI2/C25 dans l'unique bibliothèque ; les autres familles restent FFM pendant
leur migration. Aucun backend de production sélectionnable ou mux FFM/JNI.
L'essai ABI26 non qualifié reste au stash b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c ;
provenance dans docs/build.md. Ne pas le réappliquer aveuglément.

#### Étape active — contextes JNI et raccord du graphe public

Le [raccord JNI Volume/profil/contexte/requête/plan statique](docs/build.md#jni-context-plan-owners)
utilise maintenant NavigationBuilder::capture et les vrais propriétaires C++,
avec grant/PMR possédés par le plan et séquences physiques copiées. Ses 30/30
catégories ciblées ne qualifient pas les terminaux publics ou l'admission.

Le [raccord Ground JNI](docs/build.md#jni-ground-owners) ajoute les vrais mesh
raster/import/reuse/pages et GroundSampling multi-états/vue topologique empruntée
au même NativeContext et aux mêmes requêtes/plans. 34/34 catégories ciblées passent,
avec refus work/scratch, frames WORLD et durées de vie. Le
[dispatch technique](docs/build.md#jni-common-callback-dispatch) est partagé avec
les modèles ; aucune autorité ou factory publique complète n'est prétendue.

La [composition JNI Ground/Volume](docs/build.md#jni-source-composition) capture
maintenant ports/transferts/placements et acquiert GroundSampling par corps dans
la même chaîne ; 34/34 catégories ciblées passent avec ses régressions directes.
Le [refus mémoire du sink Ground](docs/build.md#jni-ground-sink-refusal) conserve
son statut natif, tandis que la vraie cause hôte reste identique.

Le [Volume externe JNI](docs/build.md#jni-external-volume) utilise maintenant le
même contrat Volume C++ et les mêmes contextes/plans que le sparse intégré,
avec IDs hôtes et callbacks possédés, contrôles séparés et 60/60 catégories ciblées
passant sur les deux OS avec leurs régressions directes. Le
[support des causes imbriquées](docs/build.md#jni-nested-exception-owner) est commun.

**Prochaine action concrète : porter la source physique hôte MovementSource** dans
NativeContext, avec états/actions/requests et le catalogue natif possédé. Auditer
planning/movement_search.h, NavigationBuilder::source et consumers C/Java ;
documenter le raccord, ses trois sources et son scope avant code. Réutiliser
QueryScope, CallbackDispatch et NativeOwner, sans carte de prêts, proxy C ou
second moteur. Porter ensuite les registres custom, sessions et autorité,
admission/suivi/smoothing et DSL jusqu'à parité publique.
Les registres intégrés JNI existent mais leurs extensions custom restent à migrer ;
aucune factory isolée ne doit emprunter une capacité C temporaire.

Les inputs des contextes capturent les snapshots C++ par le protocole commun,
avec owned geometry/model/profile/registry et callbacks auprès de leurs vrais
objets natifs. Aucun owner ne conserve une façade fermable source ou une liste
de racines par consumer. Planning/current world restent distincts ; la réparation
ne remplace pas une exécution engagée ni son grant. Admission, commandes et reçus
réels doivent conserver le même propriétaire du mouvement.

L'entrée atomique de NativeProfile n'est pas un builder fluent qualifié. Le DSL
public doit capturer à chaque mutation, utiliser le builder C++ existant et son
grant explicite, conserver premier refus/fermeture/seal. Ne pas garder les façades
sources jusqu'à build. Le sampler indépendant doit être réellement sélectionnable
dans le builder commun lors du basculement public ; les checks physiques riches
historiques restent dans l'audit de parité. Aucune section silencieusement ignorée,
méthode factice, interface publique à opérations non implémentées ou succès de
substitution. Les réglages/algorithmes ne sont pas réimplémentés en Java.

Documenter ici AVANT code chaque nouveau contrat local : propriété, publication,
conversions, mémoire/travail/concurrence, rapports, consumers, alternatives,
limites et trois sources indépendantes pertinentes. L'architecture est déléguée :
implémenter sans nouvelle revue à chaque étape ; demander seulement une intention
produit manquante ou un vrai changement de périmètre. Les sources ne prouvent pas
le code ; qualifier les vrais chemins et capacités explicitement.

Fondements à relire pour les détails nouveaux : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Plusieurs pages Oracle ne constituent pas trois travaux indépendants.

#### Étape à instruire — source physique hôte JNI

MovementSource décrit une topologie physique hôte dans un frame commun : états
canoniques complets, actions stables et requests de modèles. Le kernel et ses
consumers C/Java existent ; les porter sans calcul Java ou deuxième moteur.
NavigationBuilder::source possède déjà son chemin de capture. Le catalogue et
les modèles JNI possédés sont les dépendances à réutiliser, pas des prêts C.

Avant code : lire planning/movement_search.h, navigation/navigation.h et les
consumers transport/movement_source.cpp, MovementSource/MovementSourceWire et
NavigationContext.source. Auditer state/expand/describe/presence/incoming/exhaustion,
provenance, IDs uint64, directory de modèles et génération/permissions. Distinguer
la source immuable partagée de la progression de requête ; aucune réparation ou
complétude inventée. Préserver le grant cumulatif et les diagnostics complets.

Fixer ownership/captures/scopes, conversion et caps de contrôle/scratch/staging,
premier refus/cause et publication via le support commun. Documenter alternatives,
limites et au moins trois travaux primaires indépendants avant implémentation.
Puis fixer trois à cinq catégories et leurs noms exacts dans
 tools/test/DEVELOPMENT.md : vrais providers et plans physiques, refus et captures,
pas uniquement une probe ou snapshots. Régressions directes seulement, Windows
puis Linux, sans campagne globale ou duplication SDK. Les registres custom,
sessions/autorité et le raccord du DSL public complet restent dans le même P46.

#### Contrats de migration à appliquer

- NativeOwner enter/leave, readPeer sous Call et publishPeer sont les mécanismes
  communs. Copier le vrai owner natif avant fin d'emprunt. Aucun begin/end ou prêt
  par famille ; rollback jusqu'au graphe résultat Java entièrement construit.
- Call/invoke protège les opérations propriétaires ; invokeValue laisse les
  valeurs pures utilisables dans un callback. Préserver première cause hôte et
  premier refus ; acquitter une cause seulement après publication vérifiée.
  Ne jamais assimiler une erreur hôte à notre exception technique de quota.
- Réutiliser UTF-8 exact et mappings d'issues. QueryContext conserve les accès
  MemorySegment/Arena vérifiés, avec le vrai budget/scratch et sans Linker/stub
  FFM ou JNI par octet. Fermer les vues avant libération du stockage C++.
- Captures de modèles et pose samplers utilisent les mêmes propriétaires C++ et
  ressources possédées. JavaVM est conservée, JNIEnv obtenu par appel/thread ;
  aucune dépendance à un environnement JNI expiré, aucun callback lors du cleanup.
- Une inspection retourne des valeurs ; une capture de capacité est explicite,
  avec quota et fermeture. Révisions et permissions restent leurs valeurs natives,
  sans relâchement physique ou renouvellement de budget/autorité implicite.
- Conserver politique de setup/réparation externe dans NavigationProfile, pas un
  masque Java/JNI dupliqué. Un owner partagé ne prouve pas la sûreté concurrente
  de ses extensions hôtes ou l'admission d'un mouvement.

#### Qualification et fin de tâche

Fixer les noms exacts et scopes dans tools/test/DEVELOPMENT.md AVANT exécution.
Trois à cinq catégories significatives par comportement, composant modifié et
régressions directes seulement. Exercices sur vrais owners et consumers, callbacks,
quotas/versions/captures et reçus ; pas seulement des signatures ou snapshots.
Une tranche interne ne qualifie pas le terminal public avant son raccord cohérent.

Windows puis Linux, -Xcheck:jni, javac -h et versions. Java compilé séquentiellement
entre OS ; si main/headers sont inchangés, réutiliser classes/JAR et compiler les
seuls tests modifiés. Construire buildProduct/targets choisis, jamais buildNative
ou ancienne campagne complète par défaut. Format C++ épinglé write/check, naming
sur bases finales avec non-parsés explicites ; Java tokens/idempotence/imports.

Puis porter recherche/incrémental, smoothing/steering/avoidance, coordination,
DSL et tous leurs consumers jusqu'à parité. Auditer builds/CI/scripts/tests/docs
avant suppression FFM/C obsolète, retirer leurs dernières racines et fixtures
techniques doublonnantes. Aucun alias mort, retry caché ou chemin concurrent.
P46 et le total 17/22 restent ouverts tant que le résultat global manque.

À chaque unité validée : contexte/décisions/preuves/limites en docs/, commit/push
cohérents et segmentés, puis remplacer son contexte actif. objectif.md ne devient
pas un journal des lots clos. Aucune revendication CPU/RSS sans mesure comparable.

#### Ressources et fichiers préservés

Réutiliser arbres, objets/libs, classes et outils ; aucun SDK copié par tentative,
archive brute ou writer runtime implicite. Garder FlameGraph, Studio/fixtures
utiles et licences/provenances. Ne pas modifier/stager docs/edgn/steering.txt ni
modifier test/integrations/foxglove. Retirer seulement les sorties inactives
possédées après jobs terminés et vérification canonique/non liée/non suivie ;
jamais les autres builds, worktrees, sauvegardes ou fichiers utilisateur.
