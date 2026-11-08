# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T142 — Profil résolu des sessions Ground et Volume

### Contexte et exigences

U18–U25 demandent une composition native commune, un choix explicite
de la stratégie de réparation et la même maîtrise du pilotage en Java.
[T141](docs/build.md#mixed-navigation-profile) qualifie l'ouverture
statique mixte. Ground et Volume proposent déjà des sessions
incrémentales via les entrées directes. Elles assemblent leurs
mouvements et résolvent leur configuration à chaque ouverture.
Le contrat T15 impose des instantanés de planning et de monde courant
distincts, des quotas explicites et une seule autorité d'exécution.

### Décisions à éprouver

Raccorder les sessions Ground et Volume au profil résolu et réutiliser
l'ouverture de session, le propriétaire du mouvement, les réparations
et les reçus existants. Le profil doit pouvoir déclarer explicitement
la stratégie statique et la stratégie incrémentale, avec leurs quotas.
Les états, sources, révisions, géométries, callbacks de planning et
d'exécution et budgets de tentative restent propres à l'ouverture.
Préserver les appels directs déjà utilisés par les intégrations.

Auditer une vue de configuration incrémentale résolue à la création du
profil, avec partage des mouvements et des sections immuables. Comparer
au remplacement typé par tentative à travers le résolveur existant.
Le premier choix évite de reconstruire la politique à chaque ouverture.
Le second expose une flexibilité supplémentaire qui doit rester
soumise à une autorisation explicite et à des quotas de résolution.
Écarter la reconstruction implicite d'un profil à partir des anciens
tableaux, qui perd la sélection et la provenance. Vérifier le coût
résident et les durées de vie avant de choisir le transport.
[Koenig, Likhachev et Furcy, LPA* et changements de graphe](https://idm-lab.org/bib/abstracts/Koen04a.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, durées de vie des arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Cartographier les champs et les propriétaires de
`finishSession`, `NavigationProfile`, `GroundSession` et du transport Volume.
Vérifier comment partager les configurations sans contourner les limites
de résolution ni changer le contrat de réparation T15.
Qualifier l'ouverture, la réparation sur changement stable, le refus
ou redémarrage explicite sur changement incompatible, les quotas et
la conservation des reçus en cours, jusqu'à l'arrivée observée.
Comparer des traces natives et Java sur Windows et Linux et documenter
les capacités avancées encore exposées seulement via les entrées
directes. Les sessions mixtes et les opérateurs du DSL restent au backlog.
