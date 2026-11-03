# Mérite temporel des remplacements de paires

3 novembre 2026 — PLAN-001 / ARCH-001 / KIN-001 / REG-002. Correction privée de
qualité, sans nouveau mode, réglage, défaut, budget, API/ABI ou autorité physique.
Les neuf grands refus Ground restent ouverts. Compteur128/222 inchangé.

## Défaut et contrat retenu

Le remplacement optionnel comparait seulement la projection de la première
commande sur la préférence de chaque participant. Une commande initiale meilleure
pouvait donc sélectionner un profil de freinage en retrait au milieu du mouvement,
même avec une position terminale meilleure. Le contre-exemple permanent couvre
ce cas ; un contrôle portant uniquement sur la fin ne suffit pas non plus.

Le même propriétaire `stopping_pair_improvement` vérifie maintenant chaque knot
des deux profils, sur leur horloge uniforme commune. Le profil plus court est
prolongé par son repos terminal exact, sans stockage. Chaque projection doit
préserver celle du profil précédent ; l'ancien critère d'amélioration stricte
d'au moins une première commande reste requis. Source initiale, positions finies
et repos linéaire final sont vérifiés. L'interpolation linéaire conserve cette
inégalité entre les knots. La préférence reste locale et figée : cela ne prouve
ni l'arrivée, ni le progrès après une nouvelle observation/replanification.

Pour P/Q états : O(P+Q) temps, O(1) mémoire auxiliaire/retenue, aucune allocation,
capture, callback ou rollout dans ce filtre pur. Le coût est supplémentaire au
critère initial O(1) ; aucun gain CPU n'est revendiqué. Les rollouts, crédits
cumulatifs, quotas et le certificat collectif indépendant restent inchangés.
Le prédicat d'éligibilité déjà présent est extrait sans modifier ses conditions,
notamment la comparaison flottante d'origine, pour conserver le seuil cognitif25.

Les cinq contrats restent chez leurs propriétaires existants : intentions des
contrôleurs capturés ; candidats privés de repos/détour ; propriété de mérite et
certification physique distinctes ; admission atomique `replaceIntentForecastPair` ;
exécution par l'owner du solveur, puis publication extérieure du consommateur.
Un refus du filtre conserve l'ancien groupe certifié. Aucun bus, nouvel Engine,
transfert d'autorité, retry ou renouvellement de permission n'est introduit.

## Qualification ciblée

- Contrôle négatif : filtre temporel neutralisé, ancien mérite conservé. Le nouveau
  contrat échoue sur le retrait intermédiaire ; la scène Studio exacte à quatre
  agents reproduit le refus au pas470. Ce contrôle n'est pas la production livrée.
- Windows et Linux : dix seuls CTests et25 tests Python de sélection par OS.
  Le nouveau contrat comprend180 vérifications de profils et24 parcours publics,
  sous trois repères, deux échelles, deux populations et deux ordres. Les parcours
  publics passaient aussi avant correction ; seuls les contre-exemples de mérite
  constituent le rouge/vert de ce contrat. Ils ne simulent pas la physique hôte.
- Cinq catégories : dominance temporelle, horizons/retenue terminale, entrées
  invalides, parcours publics transformés, consommateurs historiques/capsules.
  Contrôles existants de capture, remplacement, quotas, transport C, frontières et
  configuration conservés. Les deux unités passent strict et cognitif au seuil25.
- Sur chaque OS :27 scènes historiques exactes, quatre variations du témoin réduit,
  quatre capsules lentes maintenues, puis les contrôles exacts à deux/huit/seize
  agents. Les76 audits finaux passent ; les27 rapports
  de la matrice sont identiques Windows/Linux hors CPU. Les quatre variantes
  réduites ont également les mêmes résultats et trajectoires natives.

Le conteneur principal couvre70 rejeux finaux audités ; les six contrôles de
population portent ce total à76, et le contrôle négatif à77.

| Consommateur | Résultat par OS |
| --- | --- |
| Matrice historique |18/27 réussites conservées ; neuf refus `stalled` |
| Témoin réduit original/inversé/mélangé |4/4 arrivées réelles au repos, pas869 ; ancien refus470 |
| Témoin réduit tourné/translaté |Refus466 conservé ; aucune clôture générale |
| Capsules lentes, deux hauteurs/deux ordres |4/4 réussites ; fixtures actuelles générées, sans identité byte historique revendiquée |
| Contrôles réduits historiques 2/8/16 |Deux agents réussissent864 ; huit/seize conservent les refus470/446 |

Neuf rapports réussis de la matrice par OS restent exacts hors CPU. Les neuf autres
réussites ont des trajectoires/mesures modifiées et restent intégralement auditées.
Les horizons de trois cas translated passent401→395 et385→384/384 ; les autres
horizons réussis restent égaux. Ce n'est pas une mesure de gain CPU ni une preuve
de progrès collectif à échéance égale sur les cas encore en échec.

![Traces natives du témoin réduit](four-actor-native.png)

Même entrée/budgets, axes identiques dans chaque paire de vues. Vert : arrivé ;
rouge : refus de progression ; orange : autre participant. Disques : dernier état
observé. Les traces s'arrêtent à leurs verdicts respectifs470/869 ; aucune
simulation hôte/Jolt ou comparaison à horloge égale n'en est déduite. Image inspectée.

## Essais écartés et limites

Les sources, commandes et sorties des ablations sont conservées. Supprimer les
paires permettait aussi au petit témoin de terminer, mais ne résolvait ni la
rotation ni les neuf grands refus : cette suppression n'est pas intégrée.
Sans détours, même le contrôle à deux agents régresse. Le filtre terminal seul
et les détours groupés n'éliminent pas le témoin à quatre. L'observation prolongée
de l'ancien solveur voit finalement quatre repos au pas870, mais conserve ses
premiers refus et seulement deux événements d'arrivée : ce n'est pas un passage.
Les contrôles exacts à deux/huit/seize agents sont aussi rejoués sur les deux
images finales ; leurs entrées/sorties et audits sont conservés dans les deux
archives `population-controls-*.zip`, sans masquer les refus.

Le défaut de mérite est démontré et corrigé ; il n'explique pas à lui seul tous les
blocages. La rotation du petit témoin et les neuf grands refus restent les entrées
de diagnostic. Ne pas masquer leur moniteur, augmenter sa fenêtre ou transformer
une attente certifiée en renouvellement implicite. Les routes externes/Recast et
leurs générateurs ne sont pas modifiés ; les benchmarks historiques qui n'appellent
pas `stepWithIntents` ne qualifient pas cette politique et ne sont pas relancés.

## Profil et conservation

Retour court de développement : `python tools/test/development.py --scope
intent-progress --scope intent-preparation-core --scope tools --python-test
test_development_scopes.py --build <arbre-configuré> --path
modules/rgn-engine/src/motion/avoidance/intents/strategies/stopping_pair_improvement.cpp
--output <sortie-possédée>`. Les campagnes Studio ci-dessus restent distinctes ;
les recettes et sélections exactes sont dans l'archive.

Un seul profil Callgrind Linux complet sur le témoin final :13 025 762 964 Ir,
comportement natif exact hors CPU. Le filtre représente2 098 427 Ir propres et
3 084 563 Ir inclusifs, soit environ0,024 % du total inclusif. La prévision du
contrôleur domine ce témoin ; les coûts inclusifs se recouvrent et ne s'additionnent
pas. Chargement, construction, navigation et sérialisation sont inclus ; aucune
comparaison appariée au parent, mesure de temps CPU, RSS ou gain global annoncée.
Le profil brut et ses annotations sont conservés, avec une limite16 Mio par fichier.

Les premiers échecs des recettes restent conservés : trace avec promotion double,
fixture/TMP, policy privée sans test, parsing clang d'un flag MinGW et revue de
complexité/includes. Pour la revue seule, la base de compilation filtrée retire
`-fno-keep-inline-dllexport`, inconnu de Clang ; les vrais builds gardent leurs flags.
La régénération Linux est attendue dans l'arbre existant, sans reconstruction SDK
de secours. Un nettoyage de copies Linux absentes s'est arrêté sans suppression ;
le relevé final constate leur absence, sans prétendre conserver l'historique de `/tmp`.

`analysis.json`, l'archive et son manifeste relient les entrées, images et sorties.
Le vérificateur contrôle les bytes retenus ; `--audit` rejoue les audits des
consommateurs finaux et du contrôle négatif (77 audits), `--current` compare les
sources qualifiées au checkout. Les six contrôles supplémentaires sont archivés
séparément pour éviter de reconstruire le conteneur principal déjà vérifié.
Les conteneurs ZIP de scratch sont décompressés directement dans le conteneur final,
sans extraction temporaire ; leurs payloads sont conservés byte pour byte et leur
identité initiale est enregistrée. Les scratchs clos se retirent uniquement après
vérification. Arbres configurés et références utiles conservés ; aucune copie SDK.

Conservation finale :1044 payloads /646 287 541 octets bruts dans41 927 312 octets
pour le conteneur principal, plus deux petits ZIP de contrôles supplémentaires.
Le scratch Windows clos contient452 fichiers /98 690 543 octets vérifiés puis
retirés. Le scratch Linux est absent lors du contrôle final (zéro fichier), sans
prétention de rétention historique de `/tmp` ou de contraction du VHD.
Les reçus exacts restent dans `storage-windows.json` et `storage-linux.json`.
