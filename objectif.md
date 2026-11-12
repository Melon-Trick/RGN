# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une validation ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

L'utilisateur autorise à refaire le binding et demande une architecture propre
et complète. JNI direct est [retenu et sourcé](docs/architecture.md#jni-binding-refoundation).
U03/U07/U14/U25 : le DSL, les modèles et les algorithmes restent C++. Java expose
les mêmes choix, réglages, quotas, callbacks, pilotage et diagnostics.

Le [support commun](docs/architecture.md#jni-common-support) possède appels/erreurs,
références, confinement et QueryContext réel. Les [valeurs publiques et le chargeur](docs/build.md#jni-public-values)
sont raccordés à l'unique bibliothèque JNI1/C25 ; les autres familles y restent
FFM pendant la reconstruction, sans backend de production sélectionnable.
Leurs contrats restent l'oracle. Sampler indépendant PUBLIC et checks physiques
riches restent ouverts. L'essai ABI26 non qualifié est dans le stash local
b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c ; provenance dans docs/build.md.
Ne pas le réappliquer aveuglément.

#### Étape active — modèles et fermeture des propriétaires publics

L'[audit des prêts/racines](docs/architecture.md#jni-common-support) identifie onze
consommateurs directs et leur fermeture : modèles/candidats, catalogues/profils,
contextes/agents, plans/sessions, engagements et suivi. Le callback d'un vrai
modèle C++ doit posséder sa référence Java auprès de sa capture native partagée.
La fermeture de la façade source ne doit pas invalider les captures survivantes.
Pas de listes de racines Java par consumer, prêt RgnMovementModel transitoire,
registre global extensible ou doublon de kernel. Retirer le protocole remplacé
avec ses derniers consommateurs, sans supprimer un codec encore actif.

**Prochaine action.** Raccorder les terminaux et propriétaires PUBLICS aux
[adaptateurs JNI réels](docs/architecture.md#jni-model-adapters),
[qualifiés dans le banc](docs/build.md#jni-model-adapters), avec le
[build C++ à ressource possédée](docs/kernel.md#owned-movement-allocation).
Les adaptateurs, conversions et scopes existent : ne pas reconstruire un autre
support ou poursuivre uniquement la fixture. Le résultat requis reste le graphe
public complet, sans passage temporaire par RgnMovementModel ou sélection de backend.

Porter création/inspection/fermeture/capture de modèles puis leurs consommateurs
comme fermeture cohérente : candidats/préparation, catalogue/sélections/profils,
contextes/agents/plans/sessions/engagements et suivi. Le sampler indépendant Java
doit être réellement sélectionnable par le builder commun ; ne pas le déguiser
en HostMovementModel. Donner aux données de déclaration leur famille commune si
elles servent aussi hors catalogue, sans copier le résolveur ou les algorithmes.
Les captures C++ existantes et NativeOwner sont les seuls propriétaires ; retirer
les racines/prêts Java et les anciens transporteurs avec leurs derniers usages.

Documenter ici AVANT code les détails des peers typés, rapports/causes/statistiques,
quotas et publication complète. Utiliser publishPeer jusqu'au résultat Java final,
avec rollback natif en OOM. Éviter de changer les physiques, coûts, versions et
limites du kernel pour simplifier les conversions. Vérifier révisions invalides,
passiveTranslation/impulsions, capacités absentes/malformées, échecs ignorés,
confinement Java et captures après fermeture sur les vraies façades publiques.

Choisir leurs tâches précises dans tools/test/DEVELOPMENT.md avant exécution.
Les catégories du banc sont un prérequis, pas la qualification de ces terminaux.
Compléter les lectures au fil du portage sans relancer un audit général. Sources
indépendantes, alternatives et limites, puis implémentation sans nouvelle porte
d'approbation dans ce périmètre. Garder P46 et le backlog complets ouverts.

#### Contrats à appliquer

Organisation : support JNI commun ; adaptateurs par famille ; valeurs et DSL
Java ; kernel inchangé sauf besoin public démontré. Call/invoke protège les
opérations propriétaires ; invokeValue permet les valeurs pures dans un callback.
Ne pas appliquer la barrière propriétaire à toutes les fonctions JNI.
Les calculs passent par les contrats C++, jamais leurs DTO C ni une copie Java.
Les enums sont explicitement mappées, les champs/signatures typés et vérifiés.

QueryContext conserve MemorySegment/Arena pour les accès mémoire vérifiés, sans
Linker/stub FFM et sans JNI par octet. L'arena ferme les vues avant libération
C++. Un refus natif reste mémorisé même si l'hôte l'intercepte. La première
exception hôte conserve son identité après PopLocalFrame ; ne pas la confondre
avec notre exception technique de quota. Aucun crédit renouvelé implicitement.

Les captures natives retiennent les callbacks auprès de leurs vrais objets
partagés ; aucune liste de racines Java par consumer. JavaVM est conservée,
JNIEnv obtenu par thread/appel. La VM survit aux références ; le nettoyage peut
attacher/détacher temporairement son thread, sans callback métier. Résoudre
cycles, quotas de création/capture et statistiques dans les propriétaires réels ;
mémoire JVM et contrôle d'allocateur restent distincts.

Le banc utilise déjà publishPeer avec rollback vérifié ; sa factory privée n'est
pas un terminal public. La factory publique conserve le propriétaire C++ jusqu'au
graphe de résultat Java complet, y compris en cas d'OOM. Régler les quotas
réels du sampler/peer et utiliser le build à ressource possédée ; ne pas fabriquer
une limite depuis un sizeof inconnu ni déguiser le sampler en HostMovementModel.
Préserver les conventions/capacités de l'API C++.

Fondements indépendants : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft C++ shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Invocation API, MemorySegment/Arena et javac -h complètent Oracle, sans constituer
trois autres travaux. Recontrôler les sources primaires pertinentes avant les
choix nouveaux, expliquer alternatives/limites. Aucun framework ajouté par défaut.

#### Qualification et fin de tâche

Définir les noms exacts de tests dans tools/test/DEVELOPMENT.md avant exécution :
composant modifié et régressions directes seulement, trois à cinq catégories par
comportement, Windows puis Linux. Exercer les vraies façades publiques et leurs
consommateurs, callbacks/captures et reçus ; pas uniquement des signatures.

-Xcheck:jni, headers javac -h et version ; formatter C++ épinglé write/check,
naming sur DB ciblées APRÈS génération terminée, non-parsés explicites. Java
formatter/tokens/idempotence/imports. Compilation Java Windows/Linux séquentielle.
Les tâches courantes construisent buildProduct kernel/binding et les probes
explicitement nécessaires, jamais buildNative par défaut. Réutiliser les objets,
libs, classes et outils ; pas de relink des anciens tests hors scope ou SDK copié.

Puis poursuivre search/incremental, smoothing/steering/avoidance, coordination,
DSL et consommateurs jusqu'à parité. Auditer builds/CI/scripts/tests/docs avant
suppression FFM/C. Adapter puis retirer la fixture technique doublonnante.
Aucun alias mort, fonction factice, retry caché ou faux succès.

À chaque unité validée : contexte/décisions/résultats/limites dans docs/,
commit/push segmentés, puis remplacer le contexte courant. Le backlog ne bouge
que sur les obligations closes. Aucun gain CPU/RSS supposé ni qualification
produit globale ; mesurer des parcours comparables pour toute revendication perf.

#### Ressources

Réutiliser les arbres configurés et la petite vue de compilation naming, sans
archive brute ni nouvelle copie SDK. Garder FlameGraph et fixtures. Préserver
steering.txt utilisateur et foxglove. Retirer seulement les sorties inactives
après jobs terminés et vérification canonique/non liée/non suivie. Pas d'IO
runtime implicite ni nettoyage des autres arbres/worktrees.
