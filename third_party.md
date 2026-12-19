# Provenance et notices conservées

L’ancien moteur et ses bindings sont retirés. Le nouveau kernel reprend une
sélection locale de génération Recast décrite ci-dessous. Les références techniques du
[ancien cahier des charges](https://github.com/Melon-Trick/RGN/blob/add744c82935bff27a5f5852b4f323439969cd96/cahier_des_charges.md) ne sont pas des dépendances sélectionnées.

La phase de refonte est privée/closed source. Le code original nouveau sous
`modules/` porte [son avis de droits](modules/LICENSE), distinct de la licence
historique racine ; aucune permission antérieure n’est révoquée. Le code repris
conserve les droits et notices applicables. Une licence de distribution future
n’est pas décidée par ce socle.
Il n’y aura pas de dépendance de production récupérée depuis un projet GitHub :
la reprise de sources est locale, sélective, revue et traçable.

La licence racine conserve la provenance Nav3D et les auteurs RGN. Les sources
Studio et les fixtures peuvent conserver des éléments dérivés : ne pas retirer
leurs notices au motif que l’ancienne bibliothèque ne compile plus.

## Backend Ground local

`modules/rgn-kernel/src/world/ground/recast` reprend Recast Navigation v1.6.0, commit
`6dc1667f580357e8a2154c28b7867bea7e8ad3a7`, licence zlib conservée dans
`License.txt` et installée avec le SDK. Sept sources de génération polygonale
et trois headers sont retenus ; Detour, layers, detail mesh et les implémentations
amont des hooks globaux d'allocation/assertion sont exclus. Aucun téléchargement
ne fait partie du build ou du runtime.

Le manifeste enregistre blobs Git et SHA-256 amont, empreintes adaptées et
modifications. `tools/ground/adapt_recast.py` reproduit l'adaptation depuis des
blobs explicitement fournis et vérifiés, sans réseau. Namespace/guards privés,
placement new standard, checkpoints de travail et initialisation du contour
avant publication de son compteur, fermeture contrôlée des parcours et diagnostic
de croissance de capacité sont signalés comme modifications ; les notices
amont restent présentes. Le pont mémoire privé reçoit ses ressources du propriétaire
Ground, sans `rcAllocSetCustom` ni fallback malloc. Ce code n'est pas une API
Recast publique. À la demande de l'utilisateur, il appartient aux sources Ground,
sans dossier vendor kernel ; licence et provenance restent conservées. Voir [les limites et validations](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-backend).

## Tirage local pour le steering

Le calcul de mot dans `motion/steering/detail/exploration_random.h`
reprend la permutation et l'incrément SplitMix64 de la référence
2015 de Sebastiano Vigna. La référence dédie ces droits au domaine
public dans la mesure permise et accorde une permission d'usage,
de copie, de modification et de distribution sans garantie.
L'adaptation calcule le mot à un index explicite avec des entiers
non signés, sans reprendre l'état statique de la référence.
Aucune source n'est téléchargée pendant la compilation ou l'exécution.
[Source et avis amont](https://prng.di.unimi.it/splitmix.c) ·
[Steele et al., Fast Splittable Pseudorandom Number Generators](https://doi.org/10.1145/2714064.2660195)

## Matériaux Studio et provenance du moteur retiré

Les snapshots Sokol (`c0db757ea10cbe40aa8398aa378b2b5aae0278b2`) et Dear ImGui
(`367b2c24f399988ddafc0bb4628da0106bcc09be`) sont désormais actifs sous
`tools/studio/vendor`, déplacés sans modification et vérifiés par le
manifeste local. Leurs licences restent avec leurs sources. Le docking, le
backend, la capture, la caméra et le rendu adaptés de l'ancien Studio gardent
[la notice MIT historique](tools/studio/licenses/LEGACY_MIT_LICENSE).
Les notices d'ImGuizmo et de portable-file-dialogs et le manifeste historique
sont conservés dans [les archives de licences](reference/licenses/studio).
Le code correspondant se trouve dans Git à la révision `f91aedddd`.
Voir [le périmètre du Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md). Les notices précédemment dans le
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
<a id="swig-generation"></a>
## Génération JNI de développement

SWIG4.5.1 est un outil local de développement, épinglé et contrôlé ; il n'est
ni lié ni téléchargé par le build/runtime du produit. Les sorties courantes de
modules/rgn-java-bindings/src/generated/changes gardent son bandeau de génération.
Le manifest relève version/hash du producteur et les sources d'entrée ; les
licences/notices de l'outil local restent dans son emplacement build/tools/swig.
[Texte officiel sur les sorties du générateur](https://www.swig.org/legal.html).
Les droits des entrées RGN restent ceux de modules/LICENSE ; aucune visibilité
du dépôt ou licence existante n'est modifiée. Clang22 fournit l'AST de
développement ; aucun runtime LLVM n'est incorporé au binding par cette lecture.
