# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Un lot ciblé ne
qualifie pas une famille entière ou le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

L'utilisateur autorise à refaire le binding et demande une architecture propre
et complète. JNI direct est [retenu et sourcé](docs/architecture.md#jni-binding-refoundation).
La [preuve P45](docs/build.md#jni-movement-foundation), commit c06eaf400, passe
cinq catégories par OS ; elle reste un banc, pas une API de production.

U03/U07/U14/U25 : le DSL, les modèles et les algorithmes restent C++. Java expose
les mêmes choix, réglages, quotas, callbacks, pilotage et diagnostics. Ne pas
réduire la parité au prototype de mouvement. Le produit public reste FFM/ABI25
pendant la reconstruction, sans second backend de production sélectionnable.
Préserver les contrats qualifiés comme oracle de migration.

Le sampler indépendant PUBLIC et les checks physiques riches historiques sont
encore ouverts : la sonde JNI ne les ferme pas. Le travail ABI26 non qualifié
est dans le stash local b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c, décrit dans docs/build.md ;
ne pas le réappliquer aveuglément. Préserver steering.txt utilisateur et foxglove.

#### Première unité : propriétaires et famille mouvement avec ses consommateurs

Avant code, relever les dépendances réelles entre MovementModel/HostMovementModel,
préparation/candidats, catalogue, profil, contexte, plans/sessions, exécution et
steering. Identifier les captures à faire migrer ensemble : déplacer le handle
du modèle seul tout en laissant les consumers attendre RgnMovementModel serait
une nouvelle adaptation intermédiaire. Consigner cette fermeture de dépendances
dans docs/architecture.md, sans nouveau document de tickets ou stratégie.

Puis réaliser les mécanismes communs JNI et le raccord de cette unité fermée,
en adaptant les vrais services C++ existants. Ne pas promouvoir le banc tel quel :
ses pointeurs privés, close sur thread propriétaire, petits retours de fixture
et accès scratch JNI par octet ne sont pas un contrat de production.

#### Décisions, alternatives et points à résoudre avant leur implémentation

Organisation : support JNI technique commun ; adaptateurs par famille ; valeurs
et façade Java fluide ; kernel inchangé sauf besoin public réellement démontré.
Pas de deuxième graphe de propriétaires Java, registre de racines par consumer,
nouvel interpréteur, ABI C réencodée ou méga-interface métier dans support.

Les callbacks sont possédés auprès des objets natifs partagés. Résoudre explicitement
durées de vie, destruction sur thread Java attaché, exception originale, bornes
de références locales/globales, cycles et fermeture. Aucun JNIEnv conservé entre
appels ou transporté entre threads. Aucun callback de navigation déclenché par
un destructeur technique. Distinguer garanties natives et mémoire de la JVM.

Résoudre la surface scratch commune avant de changer QueryContext : comparer
vues typées vérifiées sur buffer privé avec opérations bulk, et conservation
du seul MemorySegment sous scope emprunté (mémoire, sans Linker FFM). Aucun buffer
brut périmable ne doit s'échapper ; éviter une traversée JNI par octet en usage
normal. La preuve de quota court et de refus ignoré reste un critère, sans
renouveler les crédits ou affaiblir la validation.

Établir les quotas retenus de création/capture et les statistiques honnêtes :
la factory de fixture n'en prouve aucun. Réutiliser les mécanismes standard et
les propriétaires du kernel, pas un framework de handles non borné.
Prévoir chargement/version de bibliothèque et packaging reproductible, sans
copies SDK ou extractions cumulatives à chaque échec.

Fondements relus pour la décision générale :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Alternatives génération/runtime :
[JavaCPP](https://bytedeco.org/javacpp/apidocs/org/bytedeco/javacpp/package-summary.html).
Pour chaque choix nouveau ci-dessus, compléter avec les sections primaires
pertinentes, alternatives et limites AVANT code ; trois travaux indépendants,
pas trois pages Oracle. Pas de demande de validation d'architecture supplémentaire.

#### Qualification et fin de tâche

Fixer les noms exacts du scope dans tools/test/DEVELOPMENT.md avant exécution.
Trois à cinq catégories significatives par comportement, Windows puis Linux,
sur les API réellement migrées et leurs consommateurs directs. Préserver
préparation/validation physique, captures fermables, budgets exacts/courts et
refus ignorés, callbacks/causes/scopes/threads, commandes et reçus réels.

-Xcheck:jni, signatures javac -h et probes de version ; formatter C++ épinglé
write/check, naming sur DB ciblées avec non-parsés explicites ; Java formatage,
tokens/idempotence/imports. Pas de campagne générale ou benchmark sans changement
pertinent. Aucun gain CPU/RSS supposé ; mesurer des parcours comparables si avancé.

Après l'unité mouvement, poursuivre les autres familles/DSL et consommateurs
jusqu'à parité, packaging/CI migrés et suppression des chemins FFM/C devenus
inutiles. Avant retrait, auditer builds, scripts, CI, docs et tests ; garder
licences/provenance. Adapter puis retirer la fixture technique doublonnante.
Pas d'alias morts, de fonctions non implémentées exposées ou de faux succès.

À chaque unité validée : archiver contexte/décisions/résultats/limites dans docs/,
commit/push segmentés puis remplacer le bloc courant. Le backlog ne bouge que
sur les obligations effectivement closes.

#### Ressources

Réutiliser les arbres/archives/classes/outils configurés. P45 ajoute 4,40 Mo
d'arbres natifs JNI, sans SDK ou archive brute. Garder FlameGraph et fixtures.
Retirer seulement les sorties inactives, après jobs terminés et contrôles
canoniques/non liés/non suivis. Pas de cache/report/runtime IO implicite.
