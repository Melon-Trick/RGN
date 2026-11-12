# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Un lot ciblé ne
qualifie pas toute une famille ou le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P45 — Refonte du transport Java : preuve JNI directe

#### Contexte et résultat requis

L'utilisateur autorise à refaire les bindings, propose JNI et demande une
architecture propre et complète. U03/U07/U14/U25 restent applicables : DSL et
algorithmes en C++, Java expose les mêmes services, quotas et diagnostics.
La [décision sourcée](docs/architecture.md#jni-binding-refoundation) privilégie
JNI direct vers les contrats C++, sous réserve d'une preuve sur le cas difficile.
Il ne s'agit pas d'une nouvelle livraison ou d'une migration déjà achevée.

Socle validé/poussé : 23c572507, ABI25/FFM ; HEAD initial 343bcf16e. Le travail
non qualifié P44h/ABI26 est sauvegardé dans le stash local
`b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c`, sans l'édition utilisateur steering.
Ne pas le réappliquer automatiquement ou présenter ABI26 comme compilée.
Sampler indépendant et checks riches historiques restent des obligations ; la
refonte du transport ne les clôt pas. FFM reste le socle de comparaison pendant
la preuve, sans nouveau backend de production sélectionnable.

#### Décisions et limites

Un seul kernel ; adaptateurs JNI par famille ; mécanismes techniques communs
pour propriétaires, références Java, erreurs et contextes ; façade Java fluide.
Éprouver d'abord un MovementBuilder C++ avec MovementPoseSampler Java partagé,
sans recopier l'interpréteur ou passer par notre ABI C. Réutiliser l'archive
kernel configurée ; aucun SDK copié ou générateur distant. javac -h génère les
déclarations JNI, pas les règles de possession. SWIG/JavaCPP sont des alternatives
étudiées, pas de nouvelles dépendances de production.

La preuve reste dans les tests du module. Elle ne remplace pas encore les API
publiques et ne prétend pas réaliser le monde physique ou l'actuation hôte.
Elle doit exercer une vraie préparation native et l'échantillonnage, la capture
partagée, les crédits et le scratch natifs, l'expiration, les exceptions et le
confinement. Pas de résultat synthétique pris pour un résultat du kernel.

Sources indépendantes et limites : [spécification JNI Oracle](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html),
[draft C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[runtime JavaCPP](https://bytedeco.org/javacpp/apidocs/org/bytedeco/javacpp/package-summary.html).
Linker, javac et JNI sont un seul éditeur indépendant, pas trois sources.
Aucune supériorité CPU/mémoire JNI déduite de ces documents.

#### Qualification et prochaine action

Scope à déclarer dans tools/test/DEVELOPMENT.md avant exécution : seulement
la preuve JNI, cinq catégories Windows/Linux : valeurs natives/replay,
possession/libération, erreurs/refus, crédits/scratch, confinement/expiration.
Compiler les déclarations avec javac -h, l'adaptateur avec les outils locaux,
exécuter sous -Xcheck:jni. Aucune campagne Kernel/FFM/Studio/Paper générale.
Formater le C++ possédé avec l'outil épinglé write/check, vérifier naming ciblé
avec la DB de compilation et signaler les fichiers non parsés.

À preuve concluante, archiver ses résultats/limites dans docs/, commit/push,
puis remplacer cette action par la migration des propriétaires de mouvement.
La migration totale devra couvrir familles, DSL, consommateurs, packaging/CI,
supprimer FFM/ABI/registrations devenus inutiles après contrôle des usages, et
réexécuter les régressions directement concernées ; pas de compatibilité morte.
Les captures et cycles de références exigent un close déterministe ; JNI ne
les résout pas automatiquement. Les scratch views restent privées et vérifiées.

#### Ressources

Réutiliser build et les outils locaux ; aucune archive brute/SDK/cache par essai.
Le dernier inventaire est 3,68 Go logiques. Conserver objets/libs/outils,
FlameGraph et fixtures. Préserver docs/edgn/steering.txt et foxglove. Nettoyage
uniquement après arrêt des jobs et vérification des chemins canoniques.
