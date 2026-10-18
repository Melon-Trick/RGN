# Lecture sélective des trajectoires — 19 octobre 2026

La projection du contrôleur consomme une position validée, sans calculer la
courbure qu'elle ne lit pas. Le noyau de localisation et de géométrie reste
partagé avec les échantillons publics complets ; coordonnées, présence et
décisions de projection sont conservées. Les mesures ci-dessous concernent
quatre préparations Linux, avec les mêmes scènes et plafonds. Elles ne
démontrent pas d’accélération globale robuste. Aucun progrès
collectif supplémentaire, gain CPU global ou réduction du RSS n'est revendiqué.
PLAN-001 et ARCH-001 restent partiels.

## Contrats et architecture

`trajectory_detail::PositionSampling` est un contrat privé de lecture de valeur
synchrone : courbe immuable vivante, même présence et mêmes bits de position
que `NavigationTrajectory::sample`, sans allocation, cache retenu, callback ou
mutation de mode flottant. La projection dépend de ce contrat. Les cibles de
steering et l'anticipation de courbure conservent leurs échantillons complets.
Ce port de données n'est pas une nouvelle stratégie de fitting ou de recherche.

La localisation conserve le même `lower_bound`, les mêmes égalités, clamp et
interpolations arrondies. Le noyau `sampleFrame` conserve dérivée, fallback et
normalisation de tangente, puis le prédicat complet `valid()`. La courbure
publique est non négative et finie, ou ramenée à zéro ; omettre son calcul dans
une lecture qui ne la retourne pas ne change donc pas ce prédicat. Le résultat
partiel est typé `optional<Vec3>` : aucune courbure fabriquée n'est exposée.
L'ordre arithmétique des lectures complètes est conservé. L'identité des flags
d'exception flottante après calcul d'un champ non demandé n'est pas garantie.

Pour A échantillons d'arc, localisation O(log A), calcul de frame O(1), espace
auxiliaire O(1). Pour Q lectures de projection, O(Q log A), espace O(1).
L'amélioration réduit les constantes : accélération seconde, produit vectoriel,
normes/cube de vitesse et copie de frame inutiles. Elle ne change pas la
complexité asymptotique. Fitting, certification physique, callbacks, allocations
des propriétaires et destruction restent des coûts distincts. Les commentaires
près des implémentations portent ces hypothèses et garanties.

Le seul ajout au header public est une amitié privée, sans champ ni signature
publique changés. ABI, schéma, défauts, identités C/Java et quotas sont conservés.
Le contrat privé a sa cible de test avec include interne privé ; la cible SDK
publique `rgn.smoothing` garde exactement sa source précédente.

## Cinq catégories de preuves

1. **Primitives et numérique.** Fixture permanente dédiée : douze pipelines
   courbe/optimiseur, droites et courbes, trois échelles, rotations, tangentes
   zéro/un, quatre arrondis, entrées invalides et `nextafter`, déplacement et
   retargeting. Oracle du binaire entièrement reconstruit contre c14 :576fits,
   480acceptés/96refusés inchangés ;425280échantillons complets primitifs
   identiques octet par octet et288000comparaisons de présence/position passent.
   Quatre arrondis, graduel et FTZ/DAZ ; les fichiers binaires sont conservés.
2. **Consommateurs et frontières.** Retour initial7contrats puis107Windows et
   107Linux, JavaFFM et publication locale passent. Les périmètres archivés
   contiennent les corpus Recast édités, les deux sens et consommateurs
   historiques. Revue Clang22 ciblée : sampler/contrôleur avant-après et fixture,
   cinq entrées sans refus final. Desktop Windows compilé, Linux headless ;
   aucune session GUI ni qualification lint/architecture globale annoncée.
3. **Replays natifs.** Par plateforme :18scènes Ground, neuf admises,
   96arrivées sûres et82296contrôles natifs historiques des tubes. Les27rapports
   sont identiques hors chronométrage, tous compteurs mémoire et zéros signés
   compris. Huit catalogues CBS bornés/192arrivées sûres par plateforme,
   configurations d'origine1s/64Mio/facteur1,25 consommées et recherche sous
   plafond. La préparation reste mesurée séparément.
4. **Ressources et performances.** Les clients des20exécutables protégés sont
   recompilés pour les deux rôles avec leurs headers correspondants et les
   mêmes options configurées. Les21entrées exécutent réellement leurs contrats
   absolus référence/candidat et comparatifs contrôlés, sans preuve datée
   réutilisée. `link-publication` conserve son contrat CTest direct avec
   `--link-publication`, sans baseline texte inventée. Quatre préparations
   réelles passent les gardes de durée native et de processus complet : huit
   tours, warmups et contrôles symétriques de référence. Chaque exécution
   reproduit tous ses faits hors temps, compteurs mémoire inclus dans les tags
   comparés entre rôles. Aucun seuil, réglage ni charge de benchmark modifié.
5. **Sanitaires et profils.** ASan+UBSan et Memcheck ciblent les objets sampler/
   contrôleur modifiés et l'oracle ; les autres objets de l'archive actuelle,
   entièrement reconstruite, sont liés sans instrumentation. Ce n'est pas une
   qualification sanitaire globale. Memcheck termine avec zéro erreur et aucun
   bloc vivant,29042allocations/libérations dans cette exécution. Quatre captures499Hz `cpu-clock:u`,
   DWARF64K/GCC13 Release et FlameGraph figé conservent tous les faits natifs,
   sans symbole inconnu ni perte signalée. Flammes et figure native inspectées.

## Mesures du binaire reconstruit

| Préparation Linux, configuration d'origine | Catalogue avant/après (ms) | Écart |
| --- | ---: | ---: |
| Grille8 | 378.894 / 397.012 | +4.78% |
| Périmètre16 | 765.614 / 771.743 | +0.80% |
| Grille16, refus | 806.059 / 780.841 | -3.13% |
| Grille64, refus de préparation | 890.855 / 884.775 | -0.68% |

`catalog_ms` mesure une durée native écoulée ; le second garde mesure tout le
processus. Les contrôles symétriques et distributions sont dans
`qualification.json`. La politique commune reste10% ou5ms ; un verdict
inconclusif ne vaut pas passage. Ces valeurs ne mesurent pas directement le
CPU d'une frame, la recherche seule ni toutes les situations de navigation.

Le diagnostic privé initial compte8,55à10,92millions de lectures courbes par
préparation étudiée ; environ79% viennent de la projection qui ne lit que la
position. Aucun appel linéaire/fallback n'y a été observé : une optimisation
linéaire dédiée n'a donc pas été intégrée. La cartographie de caller vérifie
l'identité du code machine avant d'utiliser les lignes source de debug.
Ces compteurs instrumentés ne constituent pas des mesures de vitesse.
L’attribution privée utilise le niveau0 et `__builtin_extract_return_addr`,
selon le [contrat GCC](https://gcc.gnu.org/onlinedocs/gcc/Return-Address.html) ;
aucune remontée de frames à un niveau non nul n’est introduite.

Le prototype privé reliait deux objets à l'ancienne archive ; sa compatibilité
de layout ne constituait pas une qualification ODR/livraison. Ses mesures et
oracle sont conservés séparément. Les résultats de livraison ci-dessus
proviennent de l'archive actuelle entièrement reconstruite et des clients
recompilés pour chaque rôle.

## Refus et limites conservés

Les trois grilles à seize refusent toujours au million de contrôles. Les trois
grilles à64 refusent pendant la préparation, et les trois périmètres à64 au
placement. Aucun de ces refus n'est transformé en succès. Le contrat public
`maximumPoints` couvre tous les points fournis, alternatives non sélectionnées
incluses ; compacter les records n'autorise pas à réinterpréter ce quota.
Prochaine action : trace de la consommation effective des points et du clamp
de rollout dans les refus de préparation64. Modèles/actions, admission mémoire
transversale et autres chantiers PLAN-001 restent ouverts. Les huit grands
optimums CBS exacts restent hors critères de clôture acceptés.

La première intégration de fixture dans la cible SDK publique a refusé
l'include interne ; source et log sont conservés. La fixture a été déplacée
dans sa propre cible privée. Les refus Clang initiaux et essais de recettes
sont également conservés : compteur de probe corrigé, prototype avec ancienne
lecture de champ, règle des opérations de copie/déplacement du guard d'arrondi.
Deux défauts de recette ont été trouvés avant la campagne finale : vérificateur
borné visant le dossier précédent, et contrat `link-publication` traité comme
une baseline texte. Les originaux et diagnostics restent dans
`validation/recipe-preflight-first`. Aucun contrat produit n'a été assoupli.

## Reproduction et conservation

`qualification.json` porte les identités des neuf entrées figées, les étapes
de développement, les archives/runtime de référence et candidat, les mesures
et les profils. `manifest.json` énumère chaque membre de `validation.tar.xz`
avec taille et SHA-256 ; tous sont rouverts et vérifiés après écriture.
L'archive contient sources, recettes, sorties numériques brutes, échecs,
scènes, rapports natifs, logs, traces pliées, SVG et PNG. Exécutables,
archives natives, objets et `perf.data` restent dans les emplacements figés
décrits par leurs identités, hors archive versionnée. Les recettes WSL placent
les rapports vivants sous `/tmp` puis copient les artefacts terminés.

![Ground16 : régions, trajectoires et arrivées mesurées](ground16.png)

La figure provient du rapport natif Windows Release courant, avec les plafonds
d'origine :16arrivées,903pas/15,05s. Les bandes illustrent les tubes ; le recalage
à t0 est l'affectation initiale. Elle ne démontre pas un gain CPU.
