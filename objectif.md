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

Retenir la résolution à la création du profil. Le résolveur dérive
une configuration immuable avec une révision distincte, via les deux
seules surcharges internes de stratégie et ressources incrémentales.
La dérivation réutilise les tables de mouvements et de suivi après
validation sous le même budget de création. Elle ne reconstitue pas le
catalogue et ne copie pas ses modèles. Le coût supplémentaire comprend
une configuration et les clés qu'elle possède. Une surcharge à chaque
tentative réexaminerait la politique et ses droits dans le chemin
d'ouverture. La reconstruction à partir des tableaux historiques
perdrait la sélection et sa provenance.

Les deux transports de session continuent d'employer le même
`openResolvedSession`, qui installe les propriétaires T15. La
configuration détermine le plafond de changements à la fois pour le
transport et le noyau. La géométrie, la source, le graphe, le budget
de recherche et les callbacks de chaque tentative restent explicites.
Un profil statique seul refuse l'ouverture incrémentale avant tout
callback. Ground conserve son contrôle d'ancre statique, avec une
entrée de session dédiée.
[Koenig, Likhachev et Furcy, LPA* et changements de graphe](https://idm-lab.org/bib/abstracts/Koen04a.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, durées de vie des arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Les contrats JVM passent sous Windows et Linux et exercent l'entrée
directe et le profil résolu pour les trois stratégies sur Ground
et Volume. Ils réutilisent les
scénarios de changement stable, incompatibilité de source, quotas,
reçus en cours et arrivée observée. Ground vérifie aussi le lissage
avec un callback hôte et le refus d'un profil statique seul.

Comparer ensuite des traces natives et Java sur Windows et Linux et
documenter les capacités avancées encore exposées seulement via les
entrées directes. Les sessions mixtes et les opérateurs du DSL restent
au backlog.
