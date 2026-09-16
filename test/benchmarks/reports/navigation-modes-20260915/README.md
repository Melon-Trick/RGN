# Modes de navigation, avoidance et correction de comfort

Lot des 15–16 septembre 2026, Windows et WSL Ubuntu ARM64, Release.
Référence native : `4f1eb070a81bd4375facf446e6aa34843a4a7a60`.
API/native/Java : `7fae2d35` ; éditeur : `a444ed13`. Les sources exécutées ont
été validées avant ces commits ; le rejeu global final porte sur `fd6c0c39`.
ARCH-001 reste ouvert.

## Changements

- Dijkstra réutilise les noyaux de recherche ; modes linear/rounded/comfort,
  préférences de route et huit intentions sont configurables en C++, C et Java.
- ORCA et ContextSteering sont les solveurs natifs, exposés par ABI 1.32 et Java.
  Les cinq politiques, formes, paires, obstacles et états suivent leurs contrats
  typés. Création, durée de vie, buffers et ajout d'agents Java sont partagés.
- ORCA accepte un plan de vitesse par agent. Les marcheurs conservent la vitesse
  verticale demandée par leur suivi ; les agents volants restent libres en 3D.
- Les tangentes sont bornées par les segments voisins pour éviter le retour en
  arrière après un segment très long. Comfort optimise les nœuds en 3D et compare
  la courbe obtenue à la courbe rounded avec le même objectif de longueur,
  courbure et clairance. Les deux candidates passent les mêmes contraintes.
- Le contrôle Volume reste sur le segment d'origine, sans dérive due aux petits
  pas successifs. Après plusieurs pas, un contrôle borné de la boîte balayée peut
  certifier le dégagement ou proposer un point de collision ; les cas ambigus
  continuent avec l'oracle de clairance. Les petits segments faciles évitent ce coût.
- L'éditeur expose les politiques, conserve leurs réglages et exporte les courbes
  natives. `headless.py --smoothing` rejoue exactement le même runner et conserve
  les scènes réellement utilisées avec leurs empreintes.

## Régressions conservées

[Patrouilles avant](comfort-patrols-before.json) et [vol avant](comfort-flight-before.json)
conservent les deux refus initiaux. Le test [de tangentes](nonuniform-before.log)
échoue avant correction. Le [contre-exemple géométrique](swept-drift-before.log)
montre une collision acceptée dans un sens par l'ancien avancement incrémental ;
le test final couvre 480 segments, trois échelles, les deux sens et des passages
près des parois, avec un échantillonnage indépendant des boîtes connues.

Les 24 cartes comfort passent avec les seuils de durée, vitesse et ralentissement
inchangés, ainsi que 24 variantes comfort supplémentaires et les 24 variantes
historiques rounded. [Catalogue Windows](comfort-catalog-final.json), [Linux](comfort-catalog-linux-final.json).
Le test historique `editor-reports` refuse toujours un saut au-delà de la portée
configurée ; il reste présent et suivi sous EDIT-001/KIN-001.

![Parcours natifs après correction](comfort-catalog.png)

La galerie représente le terrain, le corridor lorsqu'il est exporté, la route
calculée et la trace exécutée ; une unité garde la même taille sur les trois axes.
Les durées affichées sont les temps simulés. Les rapports conservent les mesures
réelles de construction et de requête. La simulation de contact complète n'est
pas fournie par ces campagnes (`physics=not_simulated`).

## Performance

Le diagnostic de l'essaim conserve [la version lente](comfort-flight-swarm-slow.json)
et [la version corrigée](comfort-flight-swarm-after.json) : construction de
36 060 ms à 1 246 ms dans ce passage Windows, avec une durée simulée inchangée de
19,22 s. Cette paire diagnostique n'est pas une mesure statistique générale.

La [première campagne comparative finale](regression-final.json) a détecté un
surcoût de 14,5 % sur le benchmark historique trajectory (939 ms contre 820 ms),
avec un contrôle de référence stable. L'activation différée du contrôle géométrique
corrige ce surcoût sans changer le workload, les métriques ni les seuils.
Le [rejeu complet](regression-stalled-reference.json) est interrompu dans les
tests inchangés de la référence : attentes natives/Python bloquées, avant les
mesures. Les [piles natives](reference-stall-native-gdb.log) sont conservées.
La [mesure ciblée après correction](trajectory-after-lazy.log) donne 776,8 ms
pour 100 constructions, avec les mêmes métriques ; elle ne remplace pas le
rejeu global.

Après redémarrage d'Ubuntu, le [rejeu global final](regression-recovered.json)
**passe** sur `fd6c0c39`, avec la même référence et les seuils inchangés :

- 89 tests de référence et 95 tests candidat, corpus Recast compris ;
- 21 contrats de benchmark et 21 comparatifs acceptés, avec huit mesures par
  version et huit contrôles de référence pour chaque benchmark ;
- 29 variantes streaming avec des routes identiques ; les huit mesures du
  candidat restent sous 320 ms (médiane 283,804 ms, maximum 316,774 ms) ;
- les deux catalogues d'avoidance, soit 20 scénarios, passent leurs contrats
  fonctionnels et comparatifs temporels. Ces contrats ne demandent pas une
  arrivée de tous les agents dans chaque scénario de pression ou de blocage.

Trajectory donne 833,7 / 850,4 ms (référence/candidat), contrôle 873,6 ms,
limite 917,1 ms ; les six métriques vérifiées sont conservées. Le surcoût de
14,5 % n'apparaît plus dans cette comparaison complète (écart médian de 2,0 %).
Les deux campagnes négatives restent conservées.

La [sonde de récupération](ubuntu-recovery-health.json) mesure cinq attentes
Python de 10 ms suivies du lancement d'un sous-processus (26–42 ms au total),
puis le test de référence `navigation-engine` auparavant bloqué (72 ms, code 0).
Elle établit la reprise de ces opérations, sans attribuer la cause à Docker.
REG-002 reste ouverte : cette campagne ne résout pas la divergence d'horloge
WSL/Windows, et une mesure streaming de référence dépasse encore 320 ms.

La [campagne antérieure aux correctifs comfort](regression-before-comfort.json)
reste conservée et ne remplace pas ce dernier contrôle.

## API et qualité

[Parité](java-parity.json) : 132 entrées de dispatch C et cinq politiques d'avoidance.
Cela ne constitue pas un inventaire de toutes les familles publiques C++.
[FFM Java](java-full-final.log), [profil minimal](java-core-final.log) et
[Javac/Javadoc/Spotless](java-doclint-final.log) vérifient les appels natifs réels,
les erreurs de capacité, les layouts, les intentions, les croisements, les plans
orientés et le cycle de vie. Aucun solveur n'est réimplémenté en Java.

[Clang-tidy](clang-tidy-final.json) : 48 unités modifiées sans diagnostic retenu.
[Revue de duplication](duplication-review-final.json) : 1 090 groupes examinés,
0 groupe sans décision ; Tree-sitter, supplément libclang et 12 passes PMD CPD.
Le [garde-fou historique](duplication-legacy-final.log) passe aussi. Les setters,
les schémas ABI et les oracles de test conservent des décisions explicites ;
aucun « zéro duplication global » n'est revendiqué. Le baseline numérique reste
inchangé sur 89 candidats. LINT-002 conserve son périmètre global distinct.

## Rejeu

```sh
python tools/test/check_java_api_parity.py
python tools/editor/headless.py --all --smoothing comfort --output build/comfort-check
ctest --test-dir build/Windows/native-dev --output-on-failure
# Utiliser la bibliothèque et l'émetteur de layout issus du même build :
BEYOND_THE_STARS_NATIVE_LIBRARY=build/port-regression-candidate-build/native/libbeyond_the_stars_c.so \
BEYOND_THE_STARS_NATIVE_ABI_LAYOUT_TOOL=build/port-regression-candidate-build/native/tests/beyond-the-stars.java-abi-layout \
bash bindings/java/run_tests.sh
# Rapports vivants sur Linux, copie dans le dépôt après terminaison :
python3 tools/test/run_native_regression.py \
  --policy tools/test/regression/profiles/native-all.json \
  --reference-build build/steering-reference-build \
  --candidate-build build/port-regression-candidate-build \
  --output /tmp/bts-navigation-recovered-regression --jobs 2
```

La parité exhaustive C++/C/Java, les corridors volumiques dans toutes les vues,
les transitions automatiques sol/vol et la physique complète restent dans
[ARCH-001 et EDIT-001](../../../../tickets.md).
