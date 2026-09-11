# Recherches streaming — 10 septembre 2026

**Suivi du 11 septembre : PERF-001 est clôturé.** Les huit paires Release WSL,
les 21 contrats et Memcheck sur les 29 variantes sont maintenant terminés.
[Résultats définitifs et image](../perf-001/README.md). Le rapport ci-dessous
conserve l'état historique de la campagne interrompue.

Deux travaux inutiles ont été retirés du chemin des requêtes : la remise à zéro
des buffers Ground avant que le kernel écrive leur préfixe, et les estimations
locales vers un état du graphe déjà fermé pour une recherche complète.

Les capacités, limites de recherche, seuils de benchmark et géométrie restent
inchangés. Les buffers restent propres à chaque appel. Le corridor est réduit
au nombre de références effectivement écrites avant toute recherche de link.
Les recherches partielles conservent les estimations vers les états fermés :
un échec local peut encore fournir leur meilleur endpoint atteignable.

## Preuves obtenues

Le script [compare_ground_streaming.py](../../../../tools/test/compare_ground_streaming.py)
reprend la construction du benchmark natif existant : 250 000 triangles, 128
tuiles, raffinement puis édition locale d'une tuile. Le même probe C++ est lié
à la bibliothèque sauvegardée du commit `08d3ca24`, puis à la bibliothèque
modifiée, avec les mêmes headers et options de compilation.

Les 29 variantes donnent **2 199 278 octets identiques** de résultats : sept
paires d'endpoints × routes complètes/partielles × budget normal/un seul nœud,
puis une deadline expirée. Elles couvrent les deux sens, l'autre diagonale,
plusieurs coutures, une route courte et deux destinations hors navmesh.
La comparaison porte sur les statuts/messages, positions, directions, facing,
vitesses, courbures, dégagements, coûts, compteurs, portails, révisions de volumes
et géométrie détaillée des corridors. Les floats sont sérialisés en hexadécimal.
Seules les identités de build locales au processus sont omises ; elles dépendent
de l'ordre des constructions asynchrones. Ce terrain n'a ni frame mobile ni link
d'action ; le probe refuse ces extensions tant que leur export n'est pas complété.

Le journal natif enregistre **80 résultats fonctionnels `Passed`**, dont les
trois tests Recast externes `dungeon`, `undulating-walk` et `undulating-links`.
Les quatre images automatiques sont régénérées. Memcheck termine avec zéro
erreur et zéro octet retenu sur `ground` (4 347 allocations/libérations) et
`multi-domain` (808). Le format de 504 fichiers et le scan de 790 sources passent.

## Mesures encore incomplètes

Un passage Release avant modification donne 404,130 ms pour 32 recherches ; un
passage du candidat final donne 307,354 ms. Les 1 140 points et le checksum
38 496 restent identiques. Ce sont des mesures exploratoires, pas une série
alternée permettant de conclure à un gain stable ou à la résolution de PERF-001.

Le profil Callgrind des seules requêtes avant modification compte 2 879 918 126
instructions, dont 225 178 912 dans `memset` (7,82 % des instructions exclusives).
Ce pourcentage n'est pas une part de temps réel. Le premier profil du programme
complet a émis un avertissement Valgrind de dépassement du segment `brk` ; il ne
sert pas de preuve de sûreté mémoire. Les résultats Memcheck ci-dessus sont
issus d'exécutions distinctes terminées normalement.

La commande globale Debug a inclus par erreur les 21 contrats de benchmark :
19 passent, `ground-streaming` dépasse le plafond Release (1 246,16 ms) et
`runtime-scalability` ne termine que 22/24 requêtes avant sa deadline de 30 s.
Ces deux échecs sont conservés dans le rapport. Il faut rejouer les 21 contrats
avec le preset Release, sans les tests lourds en parallèle.

WSL a cessé de répondre après les résultats fonctionnels, avant le retour final
de CTest. L'arrêt ciblé d'Ubuntu et l'arrêt global restent bloqués ; Windows
refuse le redémarrage du service faute de droits. Les clients Windows bloqués
de cette campagne ont été arrêtés. Aucun succès n'est revendiqué pour les
intégrations Minecraft demandées, la fin de clang-tidy, le Memcheck du probe
étendu ou la série de huit paires chronométrées : ils restent à exécuter.

Les mesures, hashes et noms des tests sont conservés dans
[validation.json](validation.json). Les logs, deux bibliothèques/exécutables,
probes et exports détaillés sont locaux sous `build/streaming-query-*`.

## Reprise après rétablissement de WSL

Depuis la racine du dépôt, sans compilation ou autre benchmark en parallèle :

```sh
python3 tools/test/compare_ground_streaming.py \
  --before build/streaming-query-before-binaries/ground-streaming \
  --after build/Linux/native-performance/native/benchmarks/beyond-the-stars.ground-streaming-benchmark \
  --before-library build/streaming-query-before-binaries/libnative.a \
  --after-library build/Linux/native-performance/native/libbeyond_the_stars_native.a \
  --output build/streaming-query-comparison --rounds 8
ctest --preset native-performance --output-on-failure
```

Le mode `--routes-only` a été exécuté avec succès. Le mode complet compile les
mêmes probes, refuse toute différence, effectue une chauffe par exécutable,
alterne avant/après puis après/avant et vérifie les compteurs à chaque passage.
Il conserve toutes les mesures, pas seulement la meilleure. Il ne change aucun
seuil et ne ferme pas automatiquement une case de `remaining.md`.

Pour les contrôles fonctionnels suivants, exclure explicitement les contrats
de performance du build Debug :

```sh
ctest --test-dir build/native-dev -E benchmark-contract --output-on-failure --parallel 4
```

Le plafond du pipeline complet 250 000 triangles / 20 ms, les autres scénarios
de performance et la validation physique Minecraft restent des travaux séparés.

## Reprise Windows du 10 septembre

Le [lot `windows-engine`](../windows-engine/README.md) débloque le build Engine
avec libc++ et fournit 80/80 tests natifs, 21/21 contrats Release et 31/31
intégrations Minecraft sous Windows ARM64. Le streaming mesure 229,754 ms,
avec 1 140 points et checksum 38 496. Les baselines sont inchangées.
Cette validation Windows complète la campagne ; PERF-001, la série alternée
et les contrôles spécifiques Linux restent ouverts. Clang-tidy 23 signale huit
diagnostics préexistants dans des headers, suivis par LINT-001.
