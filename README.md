# RGN — refonte depuis zéro

RGN prépare un petit kernel C++ de navigation multi-agent : mouvements fournis
par l’hôte, comportements naturels, configuration commune et par profil,
stratégies enregistrables et faible mémoire, y compris à très longue distance.
Minecraft sera le premier hôte d’essai ; le noyau restera générique.
La cible est une API de builders C++ haut niveau : l'hôte décrit corps,
mouvements et monde 2D/2,5D/3D ; RGN compose recherche, smoothing, steering,
évitement/ORCA et coordination. Dijkstra, A*, LPA*, D* Lite et D* font partie
du périmètre demandé. Ces services ne sont pas tous implémentés ; la correction
des [frontières déclaratives](docs/navigation.md#rappel-du-brainstorm--déclarations-et-builders)
précède l'extension des démonstrations.

**L’ancien moteur et ses bindings Java sont supprimés. Le socle de build est
[qualifié dans son périmètre](docs/build.md) ; le [shell Studio](docs/studio.md)
est exécutable ; la [géométrie, A* et construction Ground communs](docs/kernel.md)
sont disponibles, ainsi que le [premier builder de mouvements déclaratifs](docs/kernel.md#declarative-movement).
Le [provider Volume sparse](docs/kernel.md#volume-provider) construit et interroge
des régions 3D connues/inconnues sous quotas ; son [graphe géométrique raccordé à l'A* commun](docs/kernel.md#volume-search)
est qualifié avec ancrages exacts. Une [primitive de vol contrôlé](docs/kernel.md#flight-model)
est qualifiée en préparation/validation ; le [service générique de mouvements Volume](docs/kernel.md#volume-movement)
est qualifié en recherche/validation du corps. Les déclarations sont interprétées
par un noyau commun ; la [préparation multi-phase](docs/kernel.md#movement-phases)
valide les jonctions complètes sous quotas. L'[autorité d'exécution commune](docs/kernel.md#sequence-authority)
enchaîne les phases observées avec revalidation des jonctions et interruption ;
Le [premier builder de navigation et la configuration résolue](docs/kernel.md#navigation-composition)
composent ces services jusqu'à l'exécution native Ground/Volume. L'[hôte physique de
développement](docs/studio.md#free-control-native) qualifie désormais interruption
aérienne et maintien sous gravité. Le raccord du vol à l'interface Studio et les
familles de stratégies restantes demeurent ouverts.
La [recherche mixte depuis Ground](docs/kernel.md#ground-movement-search) et le
[parcours natif appliqué et observé](docs/kernel.md#observed-execution) sont qualifiés
dans leurs modèles de test. Studio affiche et [applique le parcours Ground](docs/studio.md#ground-journey),
avec commandes, observations, interruption et [éditions admises](docs/studio.md#scene-edits) ;
ce consommateur utilise désormais la [composition commune](docs/studio.md#shared-composition)
et une seule autorité sur ses phases.
La tranche Ground de Studio est qualifiée dans son périmètre coplanaire. La scène
Volume de l'interface reste ouverte.** Les anciens binaires locaux ne représentent
pas un produit reconstruit depuis ces sources. Les anciens builds, ABI, schémas
et scores de validation ne sont pas reconduits.

## Définir avant de reconstruire

Le [cahier des charges](cahier_des_charges.md) sépare les exigences décidées et
les propositions. [L’organisation C++/Gradle](docs/architecture.md) est approuvée.
Les contrats du support, de navigation et des bindings restent à qualifier ; pas
de framework ou de générateur sélectionné par défaut. Chaque choix technique
nécessite trois sources solides et une discussion de ses limites.

Les [règles de travail et conventions](AGENTS.md) sont regroupées en un seul fichier.
L’objectif Codex suit [la tâche courante](objectif.md) ; les réalisations sont
documentées dans [docs](docs/developpement.md). Le [backlog](remaining.md)
ne réutilise aucun ancien pourcentage.

## Matériaux conservés

- [Steering proposé par l’utilisateur](docs/edgn/steering.txt) : catalogue à
  classifier et composer, pas 126 algorithmes déjà implémentés.
- [Studio](docs/studio.md) : fenêtre/docking, Ground 3D et parcours observés repris ;
  édition Ground reprise ; les autres domaines restent à raccorder depuis les [matériaux](reference/studio/README.md).
- [FlameGraph et outillage de profilage](tools/profiling/README.md) : versions
  épinglées et installation conservées, sans dépendance du runtime.
- [Fixtures](test/fixtures/README.md), [preuves retenues](test/benchmarks/README.md)
  et [notices tierces](third_party.md), sans qualification du nouveau produit.

L’ancien état reste dans Git, notamment au commit `0558433dc` : pas de nouvelle
copie du moteur dans une archive, un package ou un dossier de secours.
Les arbres locaux de build et références Git ne sont pas effacés par ce lot.

## Vérifier cette transition

```text
./gradlew :rgn-kernel:check
python tools/test/development.py --scope foundation
```

Sous Windows : `gradlew.bat`. Le contrat de build compile un consommateur C++20
du SDK public ; cinq contrôles structurels protègent les sources.
Aucun de ces passages ne qualifie une navigation.
Les [scopes disponibles](tools/test/DEVELOPMENT.md) sont explicites ; le nouveau
graphe Gradle/CMake suit l'organisation approuvée.
