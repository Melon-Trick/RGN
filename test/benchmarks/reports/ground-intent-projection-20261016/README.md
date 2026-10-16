# Ground : prévisions des capsules alignées

Lot du **16 octobre 2026**, PLAN-001/ARCH-001. Limite observée : le réactif
s’arrêtait sur neuf des dix-huit variantes historiques de capsules, alors que
leurs corps étaient encore séparés. Le freinage emploie une enveloppe sphérique
qui interdisait certaines continuations physiquement admissibles.

## Contrat et preuve géométrique

`AxialBodyProjection` est une enveloppe par valeur, fournie par le propriétaire
de la forme réellement observée. Pour une capsule d’axe exactement X, Y ou Z,
supprimer cette coordonnée laisse un disque du rayon de la capsule. Si les
disques projetés sont séparés pendant tout l’intervalle, les corps réels sont
séparés, quelle que soit leur longueur ou leur séparation sur l’axe supprimé.
Une absence de preuve ne constitue jamais une autorisation.

La projection supprime exactement une composante, sans calcul flottant de base
inclinée. Elle réutilise `coordination_detail::firstConflict` et **la même réserve
numérique calculée aux coordonnées originales**. Les contrôles sphériques
existants précèdent cette preuve supplémentaire. Chaque appel consomme une unité
du quota de paires, y compris l’occupation terminale ; l’annulation et les refus
restent explicites. Aucun réglage, défaut, seuil, watchdog ou délai antérieur relevé.

Une capsule inclinée, une boîte ou une autre forme sans enveloppe conserve sa
preuve sphérique. Un partenaire sans métadonnée garde son rayon englobant dans
le plan considéré. Les axes sont visités dans un ordre canonique ; aucun nom
de scène, effectif, ordre d’entrée ou position n’intervient dans le comportement.
La réutilisation et la substitution terminale doivent préserver **toutes** les
enveloppes précédentes. Le port ne prédit pas une rotation hôte ; une mutation
de forme invalide la transaction et met à jour l’observation.

## Architecture et ressources

Contrat géométrique partagé dans `motion/constraints`, capture derrière
`IntentRuntime`, adaptateur de forme dans le propriétaire réciproque,
certification de projection dans sa propre unité et parcours commun dans
`intent_forecast_collision`. Le contrôle d’un intervalle est séparé du parcours.
Aucun second solveur, kernel de collision recopié ou allocation par projection.
La métadonnée augmente de **16 octets par acteur** le stockage mesuré de la scène
originale :55 312→55 440 octets pour huit, toujours chargés par le ledger PMR.

La recherche CTMAT/AutoRVO décrit les faux conflits dus aux enveloppes trop
conservatrices ([publication des auteurs](https://gamma-web.iacs.umd.edu/CTMAT/files/Yuexin_AAMAS_2018.pdf),
[AutoRVO](https://gamma-web.iacs.umd.edu/CTMAT/files/Yuexin_AutoRVO.pdf)). C’est un
appui au diagnostic ; leur algorithme et leur preuve ne sont pas ceux de RGN.
La preuve limitée ci-dessus est propre au certificat ajouté ici.

## Cinq catégories

| Catégorie | Résultat retenu | Portée |
| --- | --- | --- |
| Noyau et sécurité | Ancien certificat rouge, nouveau vert ; **36 variantes** axes/échelles/ordres/bornes | Croisements entre frames, repos terminal, horloges différentes, réserve aux grandes coordonnées, absence de capacité, quotas 0–4, annulation et mutations de formes/cache ; trois métadonnées invalides refusées sans publication |
| Studio et anciennes scènes | **9/18→18/18** capsules historiques Windows et Linux, mêmes entrées SHA-256 ; **36/36** nouvelles variantes par plateforme, 288 arrivées chacune ; anciennes capsules réservées **37/37 Windows** | Deux hauteurs, trois dynamiques, deux transformations et trois ordres ; oracles indépendants sûrs. Les variantes sphériques conservent **29/36**, sans succès perdu |
| Consommateurs | **69/69 CTest Windows**, dont **17 Studio**, sur 423 enregistrés ; C++/C, Java FFM et publication locale | Contrôleurs synchrones/différés, schéma/baseline164, réservations, Recast édité aller/retour ; desktop compilé, aucune session GUI interactive qualifiée |
| Architecture et portabilité | Trois unités géométriques/fixture sous GCC et Clang ASan/UBSan ; **six unités strictes propres**, huit diagnostics hérités reproduits sur la référence | Parcours **29→22**, intervalle5, projection16, fixtures≤20 dans les sources mesurées ; pas de qualification statique globale. La bibliothèque Release restante n’est pas instrumentée |
| Coûts | **21/21 contrats** et **21/21 comparatifs temporels** ; deux scènes à travail constant, quatre contrôles temporels passants ; quatre profils CPU, **0 % de piles inconnues** | Politiques, seuils et contrôles de référence inchangés ; croissance mémoire explicitement mesurée, aucune vitesse globale revendiquée |

[Qualification](qualification-summary.json), [capsules historiques](capsule-results.json),
[Studio](studio-results.json), [sphères et contrôles](sphere-results.json),
[revue et diagnostics](architecture-review.json), [benchmarks](benchmark-timing-summary.json),
[scènes réelles contrôlées](scene-timing-summary.json), [profils](profile-results.json),
[identités](identities.json).

Les 18 replays Windows finaux conservent exactement les trajectoires de la première
version comportementale après séparation des responsabilités. Les 36 traces
sphériques correspondent aux anciennes observations Linux dans 34 cas ; deux
diffèrent de **2,866 µm au maximum**, avec les mêmes 463 pas et refus. Le rejeu
des deux cas sur la référence Windows figée est **identique bit à bit** au candidat
Windows : cet écart existait avant le correctif. Aucune équivalence binaire entre
systèmes n’est promise.

La scène originale passe de 0 à 8 arrivées, terminant à17,65s simulées, avec une
séparation balayée minimale positive de0,057mm. Le plus petit écart des18 scènes
historiques est0,047mm ; leurs corps restent séparés. Les marges et audits existants
ne sont pas abaissés. La mémoire mesurée du flux64 passe de436560 à437584octets,
soit1024octets supplémentaires, toujours dans les2Mio choisis par la fixture.

![Traces natives et séparations](capsules-comparison.png)

## Lecture des profils et contrôle du coût

La première capture dense suggérait5941,88→7070,14ms CPU, mais une capture seule
ne constitue pas un comparatif de performance. Les huit tours hors profilage
donnent une médiane native de **6321,60→6389,84ms**, contrôle référence6392,43ms ;
449pas,2019646étapes de prévision et4809886contrôles de paires restent identiques.
Le cas à quatre donne475,01→464,50ms natifs, contrôle504,02ms. Les temps complets
incluant rapport/audit passent aussi leurs gardes. Seuil relatif10%, marge5ms et
contrôles aller/retour d’origine restent inchangés ; aucun gain CPU robuste revendiqué.

La scène de capsules achevée a davantage de pas que la référence bloquée : son coût
total profilé ne mesure donc pas une optimisation à travail constant. Les flammes
restent des diagnostics. Chaque capture conserve les trajectoires, pas et compteurs
de sa propre exécution non profilée. Les groupes inclusifs peuvent se recouvrir.

![Quatre captures réelles, rectangles non agrégés](flames-overview.png)

[Capsules avant](capsules-8-reference-flamegraph.svg),
[capsules après](capsules-8-candidate-flamegraph.svg),
[flux64 avant](counterflow-64-reference-flamegraph.svg),
[flux64 après](counterflow-64-candidate-flamegraph.svg).

Les huit diagnostics de déclarations supprimées privées dans `Agent`/`KdTree`
sont reproduits identiquement sur la référence, sans suppression de règle ni
nouveau diagnostic restant dans le getter. Ils restent sous LINT-002 ; ce lot
n’établit pas une revue stricte globale.

## Reproduction et provenance

`tools/test/development.py` : scopes `coordination`, `editor-intents`,
`motion-tracking`, `arrival-subregions` et `editor-capsule-reservations`, union
dédupliquée de69contrats, Release/jobs2, `--publication` ; desktop ajouté aux cibles.
Les six tests de sélection du runner passent aussi ([sortie](development-policy-tests.log)).
Les scripts autonomes Studio sont `reactive_capsules.py` et `capsule_reservations.py`.
La référence native b51edae5 a le même code de production que17d464f7 ; seuls les
tests ont changé entre ces deux commits. Les liens Linux remplacent les20unités
dépendantes identifiées par Ninja, avec les mêmes options Release ; aucun arbre
de référence ni seuil protégé modifié.

L’[archive brute](validation.tar.xz) conserve commandes, recettes, scènes,
observations, refus initiaux, diagnostics, sorties du framework, perf.data,
piles et sources de la première version qualifiée. Le [manifeste interne](archive-manifest.json)
vérifie chaque membre ; le manifeste final vérifie les artefacts et sources
canoniques contre les blobs Git indexés. Les binaires de build ne sont pas livrés
avec le rapport. Un premier essai de fixture employait un mauvais nom d’enum ;
les premiers includes stricts manquants et leur réparation sont aussi conservés.

## Limites

Les grands refus Ground à seize et les anciens flux sphériques bloqués restent
ouverts tant que leurs replays et diagnostics ne prouvent pas une amélioration.
Les succès finis ne démontrent aucune progression universelle. Corps inclinés
et mixtes en foule, axes disjoints dans l’oracle Studio, physique hôte externe,
parité C/Java des topologies à huit et autres chantiers PLAN-001 restent à qualifier.
Le périmètre CBS borné accepté ne change pas ; les huit grands optimums exacts
restent des refus conservés, sans nouvelle exigence de résolution.
