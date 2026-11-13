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

#### Étape active — reprise après arrêt JNI et raccord du graphe public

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

La [source physique hôte JNI](docs/build.md#jni-movement-source) partage maintenant
le catalogue natif dans les mêmes contextes/requests/plans : 40/40 catégories
ciblées passent sur les deux OS, physique imbriquée et causes hôtes comprises.
Les [sessions physiques JNI](docs/build.md#jni-physical-session) qualifient désormais
ce consumer incrémental et les réparations Ground/Volume/source hôte, 40/40
catégories ciblées Windows/Linux avec régressions directes. Admission/reçus/suivi
et le basculement public restent requis.

L'[autorité JNI](docs/build.md#jni-execution-authority) raccorde désormais admission,
commandes/reçus, interruption et captures natives, avec 30/30 catégories ciblées
Windows/Linux et ancien consumer JNI2 qualifié. Le même owner possède planning
et exécution ; suivre ce raccord sans recréer une autorité ou un protocole.

**Prochaine action concrète : raccorder la reprise après arrêt au même noyau**.
Auditer AgentPlanRequest::afterStop et NavigationSession::reanchorFromStop,
NavigationStop, les observations fraîches et les connecteurs canoniques existants.
Capturer la vraie preuve/les vrais modèles immédiatement via les owners JNI,
sans reconstruction depuis un DTO ou prêt C. Documenter contrats/quotas/sources
avant code, puis qualifier stop → nouveau planning → nouvelle admission avec
mêmes builders, identités explicites et refus honnêtes. Aucun effet ou renouvellement
implicite. Follow/smoothing/avoidance/coordination, registres custom et DSL public
restent requis ; leurs capacités rejoindront ce même owner.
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

#### Action active — reprise après arrêt observé JNI

U03/U04/U07/U14/U25. L'autorité, les grants et les captures natives sont raccordés ;
[contexte/décisions/sources](docs/architecture.md#jni-execution-authority) et
[preuves/limites](docs/build.md#jni-execution-authority) sont archivés. La preuve
NativeStop possède le vrai NavigationStop ; NativeEngagement garde seulement le
modèle et les faits de sa phase. Les terminaux de reprise restent à raccorder,
pour fermer le cycle observé sans contrôleur parallèle ou chemin C temporaire.

Auditer navigation/navigation.h et les implémentations de AgentPlanRequest::afterStop,
NavigationSession::reanchorFromStop/change, detail/stopped_observation.h, puis
leurs consumers transport/Java. Le natif exige une observation fraîche et un
état physique cohérent ; une nouvelle révision de monde demande le connecteur
validé approprié. Un remesh sans mapping impose toujours un nouveau départ.
L'anchor/action canonique et la stratégie restent explicites ; ne pas déduire
une présence, un ancrage ou un range Volume fictif.

Décider avant code la capture immédiate de NativeStop/NativeModel et de
l'observation, l'ordre des mutations du builder, le transfert/retour de grant sur
committed, les caps du connecteur et les diagnostics. Réutiliser les convertisseurs
observation/révision/refus et NativeOwner/Call/readPeer/publishPeer, la PMR et les
World actuels. Ne pas reconstituer un NavigationStop à partir de son Info Java.
Une nouvelle admission possède une identité explicite ; aucune reprise implicite
de l'ancien grant. Préserver la commande/autorité non résolue et les données hôtes.

Les trois fondements primaires restent
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared) et
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Reconsulter les passages pertinents pour les nouveaux détails, puis inscrire ici
la décision locale, alternatives/limites et sources avant réalisation ; pas de
nouvelle validation utilisateur pour ce raccord déjà autorisé. Conserver les
constructeurs/formats existants lors des ajouts JNI2 ; une vraie rupture publique
nécessite son garde de compatibilité.

Décision locale après audit, avant code : afterStop capture dans l'existant
AgentPlanRequest la valeur du vrai NativeStop et un éventuel modèle déjà résolu
NativeModel avec durée, puis l'observation copiée. Pas de façade Java conservée,
lookup de clé, tableau ou allocation additionnelle : O(1) de métadonnées déjà
comptées dans le contrôle du request, coûts VM/retrait des owners exclus. Les
types effacés et owners sont tous vérifiés avant mutation ; une conversion
échouée laisse le request précédent. Une preuve absente reste une entrée native
invalide explicite, non une preuve reconstituée. Les queries physiques, durées,
corps, fraîcheur et coût du connecteur restent vérifiés au terminal natif sous
son grant/PMR. from et afterStop conservent leur ordre/sémantique C++ existants.

reanchorFromStop porte la vraie NavigationStoppedDeparture (observation, ID
canonique, éventuelle action incidente), sans preuve externe : la session vérifie
elle-même son interruption appliquée. Même préflight de contrôle et propriétaire
de grant que reanchor ; factoriser leur transfert sur committed, y compris en
cas d'échec ultérieur, avant publication Java. Le monde et le graphe ne changent
pas implicitement ; un changement de snapshot exige update explicite préalable.
Sans connecteur, seul l'état canonique exact est admissible ; stratégie et source
ne sont jamais remplacées automatiquement. Aucun owner d'exécution supplémentaire.

Alternatives écartées : refaire un stop depuis Info/Observation, différer le
modèle/proof fermables jusqu'à open, retrouver un anchor « proche » en Java,
rafraîchir le monde/grant automatiquement ou dupliquer la réparation. Les trois
travaux primaires ci-dessus ont été reconsultés : JNI pour références/types et
publication, ISO pour les copies/shared_ptr réels, Core Guidelines pour RAII et
grants possédés. Ils motivent le raccord de durées de vie ; les règles physiques
et les capacités LPA*/D* Lite/D* restent celles du noyau audité.

Fixer avant exécution trois à cinq catégories explicites dans tools/test/DEVELOPMENT.md :
reprise réelle depuis une observation d'arrêt avec/sans connecteur, fraîcheur et
identités, refus sous autorité ou stratégie incompatible, grants/caps/causes et
captures fermées, puis consommateurs physiques Ground/Volume/source selon les
capacités natives. Régressions directes seulement. Réutiliser arbres/libs/objets/
classes/outils ; aucun SDK/rapport brut nouveau, javac -h séquentiel entre OS.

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
