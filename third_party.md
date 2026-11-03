# Provenance et notices conservées

L’ancien moteur et ses bindings sont retirés ; aucune nouvelle bibliothèque
de navigation n’est intégrée par la refonte. Les références techniques du
[cahier des charges](cahier_des_charges.md) ne sont pas des dépendances sélectionnées.

La phase de refonte est privée/closed source. Le code original nouveau sous
`modules/` porte [son avis de droits](modules/LICENSE), distinct de la licence
historique racine ; aucune permission antérieure n’est révoquée. Le code repris
conserve les droits et notices applicables. Une licence de distribution future
n’est pas décidée par ce socle.
Il n’y aura pas de dépendance de production récupérée depuis un projet GitHub :
une éventuelle reprise de sources sera locale, sélective, revue et traçable.

La licence racine conserve la provenance Nav3D et les auteurs RGN. Les sources
Studio et les fixtures peuvent conserver des éléments dérivés : ne pas retirer
leurs notices au motif que l’ancienne bibliothèque ne compile plus.

## Matériaux Studio et provenance du moteur retiré

Les vendors de Studio restent dans `reference/studio/vendor` avec leurs textes
de licence, inchangés lors du déplacement. Les notices précédemment dans le
moteur sont conservées dans `reference/licenses/engine` :

| Notice | Provenance antérieure |
| --- | --- |
| `AVOIDANCE_LICENSE` | RVO2-3D, Apache-2.0 |
| `DISTANCE_FIELD_LICENSE` | OctoMap dynamicEDT3D, BSD-3-Clause |
| `GROUND_NAVMESH_LICENSE` | Recast Navigation, zlib |
| `SPATIAL_INDEX_LICENSE` | libmorton, MIT |

Cette conservation n’installe ni ne lie ces anciens algorithmes. Revoir les
sources effectivement reprises, leurs révisions et obligations avant toute
future distribution. Les versions de l’ancien produit sont dans Git à `0558433dc`.

## Fixtures et snapshots de test

`test/fixtures/recast-v1.6.0` garde sa licence de corpus. Les scènes et CSV repris
conservent leurs données et restent des entrées de validation.
`test/integrations/foxglove` est conservé sans modification ; son snapshot et ses
licences ne sont pas un produit actif de la refonte. Le snapshot JSON conservé
sous `test/integrations/json` garde également ses sources et `LICENSE.MIT` ; sa
documentation Markdown amont est omise. Aucun de ces snapshots
n’est actuellement relié à un build racine. Jolt et Corrosion, devenus sans
consommateur actif après retrait du laboratoire, sont supprimés.

## Profilage

FlameGraph et les outils complémentaires sont épinglés dans
`tools/profiling/analysis-tools.lock`. Le bootstrap les obtient seulement sur
demande de développement ; leurs licences restent avec les checkouts.
Ils ne sont pas des dépendances du futur runtime.

## Wrapper de build

Le wrapper Gradle 9.7.1 est généré par la distribution locale vérifiée et son
checksum de distribution est épinglé. Ses textes `LICENSE` et `NOTICE` sont
conservés dans `gradle/wrapper`. Ce composant relève de l’outillage de
développement, pas des bibliothèques de navigation distribuées au runtime.
