# Cycle de vie du contrôleur et reconfiguration CMake

Lot préparé le 18 octobre 2026 sur `19be55d9`. La préparation de la régression
Ground révèle un refus de reconfiguration : `movement_controller.cpp` compte
624 lignes, au-dessus du garde natif de 600. Le build incrémental précédent
n'avait pas relancé cette vérification. Le refus original est conservé.

La correction sépare le cycle de vie du contrôleur de son calcul des commandes.
Ce lot ne livre **aucun détour géométrique** et ne clôt aucun point Ground.
`remaining` conserve 108 cases cochées et 104 ouvertes ; ARCH-001 reste partiel.

## Contrat et séparation

`movement_lifecycle.cpp` porte construction, installation de chemin, trajectoire
et plan, maintenance/repositionnement de trajectoire et remise à zéro : sept
méthodes du contrat public existant. Leurs corps sont déplacés à l'identique.
Les validations restent avec `makeIntent`, `applyStep` et le suivi de progression,
ce qui conserve leur possibilité d'inlining dans l'unité chaude.

Les deux unités font 532 et 100 lignes. Le manifeste attribue explicitement la
nouvelle unité au même module natif ; le garde reste à 600 et aucune exception
de migration n'est ajoutée. Le contrôle de source compare les **15 méthodes**
avant/après, indépendamment de leur emplacement : signatures et corps sont
identiques hors espaces. Les includes devenus inutiles sont retirés ; aucune
opération, configuration, constante, allocation ou signature publique n'est ajoutée.
L'ABI1.131 et les exports C restent inchangés.

Cette séparation d'implémentation ne crée ni nouvelle stratégie ni dispatch.
Le contrat et l'ownership du contrôleur restent ceux de l'API existante ; le
calcul physique n'est pas recopié. Ce contrôle local ne constitue pas une revue
architecturale globale.

## Validation fonctionnelle et ports

Les reconfigurations Windows/Linux passent après extraction. Une phase `motion-tracking`
exécute ensuite **12 contrats par plateforme**, puis Java FFM et publication
locale. Elle inclut le suivi, les trajectoires, le corpus Ground externe,
replanification/monde édité et variantes du support, rapports et configuration.

Après retrait des seuls includes signalés par le lint, les **cinq contrats
`query-execution` par plateforme** vérifient le code final. Les corps des méthodes
restent identiques à ceux de la phase de suivi. Les recettes, tests sélectionnés
et configurations Release GCC13 x64 sont conservés dans `qualification.json`.
Les rapports WSL actifs sont écrits sous `/tmp`, puis copiés une fois terminés.

Deux unités passent le lint strict Clang22 ; les quatre diagnostics d'includes
du retour précédent sont conservés, sans suppression de warning. Le nouveau
fichier passe aussi `clang-format-22 --dry-run --Werror`.

## Benchmarks et limites

Les 21 exécutables sont reliés contre une copie de l'archive native courante,
avec les objets, compilateur et arguments des références conservées. Dix-neuf
sont identiques bit à bit ; ils réutilisent uniquement leurs preuves datées
vérifiées. `navigation-engine` et `avoidance` changent : leurs contrats absolus
et comparatifs utilisent le framework commun de régression et les seuils
existants. Les verdicts exacts sont retenus dans `benchmark-gate/regression.json`
de l'archive ; une mesure inconclusive ne vaut pas un passage.

Aucun gain CPU n'est revendiqué pour cette réorganisation. Pas de nouvelle
flamme, qualification Clang d'exécution/sanitaires, session GUI, macOS/ARM64 ni
qualification globale de Studio. Les observations antérieures du
[freinage](../ground-occupation-recovery-20261018/README.md) et de la
[composition initiale](../ground-initial-reservations-20261018/README.md) restent
datées ; elles ne sont pas réannoncées comme une campagne globale actuelle.

La correction fonctionnelle suivante reste la génération de détours spatiaux
sous contrat natif, à partir des
[témoins de routes fixes et de reconstruction refusée](../ground-reserved-flows-20261018/README.md).
Les essais privés de coins n'installent aucun plan produit et ne font pas partie
de la qualification de cette extraction.

## Preuves et reproduction

`validation.tar.xz`, son manifeste SHA-256 et `qualification.json` conservent
le refus CMake, recettes de feedback, logs, comparaison de sources, revue stricte,
identités et résultats des benchmarks. Les références binaires restent des
entrées locales de validation ; elles ne sont pas embarquées.

Reproduire le suivi avec `python tools/test/development.py --scope motion-tracking
--publication`, puis `--scope query-execution` sur les arbres configurés.
Les deux scopes n'ont pas le même périmètre ; les compilations SDK et publications
sont distinguées dans les reçus. Le manifeste de sources, l'audit du contrat
existant, les consommateurs/ports et les benchmarks sont des catégories séparées.
