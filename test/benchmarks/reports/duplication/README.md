# Duplication — audit et premières consolidations, 10 septembre 2026

**L'absence globale de duplication n'est pas démontrée.** Le contrôle historique
jscpd passe désormais à zéro, mais CPD et l'analyse des corps de méthodes trouvent
encore des répétitions. Les seuils et les exclusions historiques n'ont pas changé.

Suivi : le [lot régions Ground](../ground-regions/README.md) consolide ensuite
`paintRectRegion` et le sweep monotone/layer. Les chiffres ci-dessous conservent
l'état de cet audit initial ; le rapport suivant fournit les nouvelles mesures.

Base : `44141a13`, branche `main`. Les résultats portent sur les corrections de
géométrie et les assertions C livrées avec ce rapport. Les sources et leurs hashes
sont conservés dans [source-inventory.json](source-inventory.json), les mesures
dans [validation.json](validation.json).

## Périmètre et outils

L'audit C/C++/Java élargi inventorie **911 fichiers et 4 909 corps** :
448 fichiers natifs de production, 290 Java de production, 152 de tests/benchmarks
et 21 de support. Les kernels intégrés sont inclus ; les dépendances tierces sous
`test/integrations`, les sorties ignorées et les autres langages restent hors de
ce périmètre. Le support a été ajouté après la première mesure ; seules les
catégories production/tests inchangées sont comparées avant/après.

| Analyse | Avant | Après | Interprétation |
|---|---:|---:|---|
| jscpd 4.0.5, périmètre historique de 691 sources, 12 lignes / 100 tokens | 1 groupe | 0 | Seuil zéro conservé ; lexers et périmètre propres à jscpd |
| CPD 7.27.0, C/C++ production, exact, 100 tokens | 26 | 24 | Blocs, tables et déclarations compris |
| CPD, Java production, exact, 100 tokens | 0 | 0 | Ne couvre pas les petites méthodes sous ce seuil |
| Corps exacts de production, au moins 30 tokens, C/C++ | 13 | 11 | Signatures exclues, donc surcharges et wrappers peuvent correspondre |
| Corps exacts de production, au moins 30 tokens, Java | 4 | 4 | Validations et constructeurs notamment |

CPD trouve aussi 228 groupes C/C++ et 122 Java de production en ignorant les
identifiants et littéraux. Cette normalisation efface des différences réelles :
ce sont des candidats, pas 350 défauts établis. Dans les tests, CPD exact rapporte
9 groupes C/C++ et 2 Java ; le support n'en rapporte aucun à 100 tokens, et sa
passe normalisée C/C++ en rapporte deux.

L'inventaire des corps conserve aussi les fonctions vides et les petites méthodes :
62 groupes exacts courts en C/C++ de production et 19 en Java. Ils ne sont pas
supprimés des résultats pour obtenir un score favorable. **88 fichiers C/C++ ont
un signal d'erreur de parse**, notamment autour de constructions à macros ; aucune
conclusion d'exhaustivité sémantique ne peut être tirée de cet analyseur. Les deux
premiers essais avec Tree-sitter 0.26.0 ont planté ; 0.25.2 termine l'audit et les
deux contrôles de sensibilité, avec les mêmes fichiers.

Les [résultats CPD](cpd-findings.json) et [groupes de méthodes](method-findings.json)
conservent les occurrences et lignes, les surcharges, les cas courts et les erreurs.
Les nombres de groupes entre outils ne s'additionnent pas : leurs candidats se
recouvrent et leurs découpages diffèrent.

Codebase Memory 0.10.8 a annoncé un index de 53 230 nœuds / 233 213 arêtes et
1 090 fichiers partiellement analysés. Les commandes CLI suivantes ont pourtant
retourné zéro projet, puis la nouvelle session MCP a réussi `initialize` et
`tools/list` mais échoué sur `index_repository` (`Pipeline failed`). Il n'est donc
pas présenté comme un contrôle sémantique réussi dans ce lot. Ses limites de
résolution précédemment reproduites restent également suivies dans TOOL-001.

Le profil CLion existant active Clang-tidy et les includes inutiles ; ceux d'IDEA
activent notamment `SameParameterValue`, sans inspection explicite de clones.
Ils ont été inspectés, sans présenter un lancement IDE comme un détecteur de
duplication supplémentaire. Clang-tidy a été exécuté directement sur les
265 unités first-party du build configuré. `rg` et la lecture des consommateurs
confirment les consolidations ci-dessous.

## Corrections livrées

- Les deux réunions de boîtes `merged` / `combine` d'Engine deviennent
  `Aabb::merged`, près des autres opérations du type. Les comparaisons par axe et
  l'ordre des opérandes restent identiques ; aucun changement de layout.
- Le helper `padded` d'Engine est supprimé au profit de `Aabb::expanded`, déjà
  propriétaire de cette opération. Les marges et les zones invalidées restent identiques.
- `DistancePropagation::Implementation::contains` délègue à `detail::gridContains`,
  déjà utilisé pour les coordonnées des grilles ; mêmes bornes et indices négatifs.
- Les deux boucles SAT de `btsGroundQueryOverlapPolyPoly2D` partagent une seule
  implémentation locale. Les deux ensembles d'arêtes sont toujours testés, avec
  le même ordre de projection A/B, le même arrêt anticipé et epsilon `1e-4f`.
  La notice du kernel importé est conservée.

## Répétitions encore présentes

| Groupe examiné | Décision |
|---|---|
| `paintRectRegion`, growth / regions Ground | Duplication algorithmique confirmée, consolidation encore à faire dans le propriétaire Ground |
| Sweep monotone / layer dans `ground_builder_regions.cpp` (804 tokens CPD) | Bloc commun réel ; factorisation et contrôle des deux politiques de filtrage restent à faire |
| `Vcross`, `Vdot`, `Vmad`, `Vadd`, `Vsub` entre Build et Query Ground | Cinq groupes de primitives identiques ; partage à étudier en préservant les interfaces des kernels |
| Trois ordres de priorité de recherche | Même corps, types d'états différents ; vérifier le contrat de départage avant partage |
| `SwapEndian`, overlap quantifié/flottant | Surcharges typées ; pas trois fonctionnalités concurrentes simplement parce que les corps se ressemblent |
| Deux `getTilesAt`, deux `find` de context steering | Adaptateurs const/mutables ; leur algorithme de recherche est déjà partagé |
| Tables spatiales 2D/3D | Données répétées ; pas des méthodes, aucune suppression automatique de tables |
| `WorldVector` / `NavigationVector` | Validation identique de coordonnées, espaces de coordonnées distincts : conserver la distinction de types |
| Deux surcharges `requireRange` | Validation typée, ne pas effacer le type pour réduire le compteur |
| `requirePositive` dans les profils de caméra | Répétitions confirmées, propriétaire de validation commun à décider ; deux groupes exacts restent ouverts |

Les autres blocs CPD et les candidats normalisés restent à examiner ; cette table
ne prétend pas les avoir tous classés. ARCH-001 et DUP-001 restent ouverts.

## Assertions C et non-régression

Les 94 accumulations `ok &= condition` de six suites C passent par
`bts_test_accumulate`. Le paramètre est évalué une fois avant l'appel, même après
un échec précédent ; le helper conserve tout échec. Les 94 expressions d'origine
sont comparées après normalisation des seuls espaces. Un contrôle supplémentaire
dans l'exécutable ABI couvre les 16 séquences de résultats. Trois versions fautives
du helper (court-circuit, double évaluation, écrasement d'un échec) sont compilées
avec la suite C réelle et toutes échouent sur ce contrôle ; la version correcte passe.
Le masque de capacité restant est explicitement non signé, sans modifier sa valeur.

| Contrôle Windows ARM64 Release | Résultat |
|---|---|
| Build natif strict | Réussi |
| Suite native existante, trois corpus Recast inclus | 80/80, 9,92 s |
| Contrats de benchmarks historiques, seuils inchangés, exécution séquentielle | 21/21, 9,66 s |
| Intégrations Minecraft et architecture | 17 navigation + 14 replay, zéro échec/ignoré |
| Comparaison SAT avec le source précédent compilé | 120 000 comparaisons, zéro différence, 12 428 intersections positives |
| Clang-tidy 23 global | 249/265 fichiers propres ; 94 diagnostics restants, contre 189 avant |
| Format / marqueurs explicites de dette | 505 / 790 fichiers, contrôles réussis |
| Images CTest | Quatre générées ; `obstacle-3d` et `motion-loop` examinées visuellement |

La comparaison SAT utilise des polygones convexes de 3 à 10 sommets, deux sens
d'appel et les échelles `0.001`, `1`, `1000`. Elle compare à l'ancienne implémentation,
en complément des corpus externes ; elle ne remplace pas une preuve mathématique.
Le benchmark streaming traite 250 000 triangles / 128 tuiles, conserve zéro tuile
reconstruite à chaud et une après édition : 32 requêtes en 214,812 ms, 1 140 points,
checksum 38 496. Ce passage vérifie les seuils historiques ; aucun gain de vitesse
n'est déduit d'une mesure isolée.

Les images se trouvent localement dans `build/Windows/duplication-visual-review/`.
Les tests Minecraft utilisent des observations simulées ; la suite native Linux
et l'exécution physique en jeu n'ont pas été rejouées dans ce lot. Les outils
d'audit ont fonctionné sous WSL, ce qui ne ferme pas PERF-001.

[Commandes reproductibles et dépendances](../../../../tools/lint/DUPLICATION.md).
