# Clôture de DUP-001 — 10 septembre 2026

Les répétitions algorithmiques confirmées de ce lot ont rejoint leur propriétaire.
Les **965 candidats restants** ont une décision de maintien dans le
[registre de revue](../../../../tools/lint/duplication-review.json), vérifiée par
empreinte de leurs occurrences. Le point est clos dans ce périmètre ; **ce n'est
pas une affirmation de zéro duplication global**.

## Corrections

- Recherche : extraction de frontière, priorité annulation/échéance, direction
  cinématique et géométrie des points de chemin partagées.
- Registres : insertion, retrait et clear partagent le protocole de notification.
- Géométrie : distance de boîtes existante réutilisée, unions existantes réutilisées,
  recherche exacte de clearance et distances aux enfants du KD-tree regroupées.
- Ground : prédicats de triangulation paramétrés, remappage des régions et insertion
  de floors partagés, empreinte de grille, insertion/copie de contours et choix de
  fusion regroupés. Aire de polygone et tirage aléatoire ont une implémentation commune.
- Primitives : lecture/écriture des entiers, normalisation Ground, distance XZ,
  bornes du rasterizer et comparateurs de BV-tree consolidés.
- Morton : boucle commune des décodeurs 3D `for` et `for_ET`, sans décalage au-delà
  de la largeur du mot ; promotion du LUT rendue explicitement non signée.
- Java : lecture du compteur natif, validation des paramètres de mouvement et
  extraction du message d'exception réutilisées. Quatre champs sérialisés du SDK
  reçoivent leur documentation manquante.
- Le header public de reachability inclut directement les propriétaires de `Path`
  et `QueryOptions`, défaut révélé par sa compilation indépendante.

Les variantes gauche/droite, stricte/permissive, précision float/double et signes
d'aire restent distincts. Les façades publiques, signatures ABI et seuils historiques
ne sont pas supprimés pour diminuer le score.

## Preuves

| Contrôle | Résultat |
|---|---:|
| Tests natifs existants + Morton | **85/85** |
| Contrats de benchmarks historiques, exécutés en série | **21/21** |
| Métriques hors temps identiques à `bc8b8979` | **168/168** |
| Tests Java common | **78** |
| Intégrations natives Minecraft | **31** |
| SDK : check, Javadoc, architecture et suite native/ABI | **passés** |
| Comparaisons Morton 32/64 bits, dont UBSan WSL | **1 131 264** |
| Composantes vectorielles Ground identiques bit à bit | **1 770 472** |
| Régions des trois corpus externes Recast 1.6.0 | **54 cas, 3 346 668 IDs identiques** |
| Tirages Ground comparés au vrai code de `bc8b8979` | **20 000 points, 60 000 composantes identiques** |
| Tests des outils d'audit, incluant des entrées fautives | **9** |
| Fichiers vérifiés par clang-format 22 | **514** |
| Sources de production sans marqueur de dette explicite | **799** |
| Images régénérées automatiquement | **4** |

Le test de tirage contrôle aussi l'appartenance au triangle, son centroïde et les
**40 000/30 000 appels RNG** des deux modes. Le même test a été compilé contre
la bibliothèque du commit précédent dans une copie isolée, puis contre le build
final : les captures de 240 000 octets ont le même SHA-256.

La suite SDK a reproduit sur `bc8b8979` un échec de préparation de requête sous
pression mémoire. Sa calibration omettait le stockage temporaire de la requête
remplacée. Le SDK utilise maintenant le même helper de mesure des allocations que
le test C++ du cache, via une option de l'outil de test ABI. Les assertions sur
les routes, plafonds, évictions et octets retenus restent inchangées ; la suite passe.

Le balayage clang-tidy porte sur **268 unités**, avec relecture des quatre unités
affectées ensuite. Il conserve exactement les **94 diagnostics uniques antérieurs**,
à déplacement de lignes près. Cette dette reste dans **LINT-002** ; aucun diagnostic
n'a été masqué pour clore DUP-001.

## Couverture et garde-fou

L'inventaire couvre **925 fichiers et 4 947 corps**. Les corps exacts de production
d'au moins 30 tokens restent à zéro en C++ comme en Java. CPD exact conserve
**13 groupes C++ de production** : douze séquences de tables Morton et le préfixe
des deux phases de demi-arêtes. Les candidats courts et normalisés restent visibles.

Les **88 fichiers signalés par Tree-sitter** sont tous compilés et inventoriés par
libclang : **88 succès, zéro erreur**. Le rapport brut conserve ses avertissements
de parse. La couverture compilateur concerne les branches actives Linux ; les
douze passes CPD incluent aussi le texte des branches inactives.

Le [runner reproductible](../../../../tools/lint/DUPLICATION.md) et la CI contrôlent
les décisions sans les renouveler automatiquement. Une nouvelle occurrence, une
implémentation modifiée, un fichier ajouté ou un rapport périmé provoquent un échec.
Le contrôle a effectivement détecté une source modifiée pendant un scan CPD ; les
rapports définitifs ont été régénérés après cette modification.

Les inspections Codebase Memory qui échouent ne servent pas de preuve d'absence.
Les dépendances tierces, sorties ignorées et langages de scripts ne sont pas dans
le manifeste C/C++/Java. Les fixtures Minecraft simulent les observations du jeu.
Le workflow GitHub a été mis à jour ; son exécution hébergée n'a pas été lancée ici.
Aucun gain de vitesse n'est déduit des mesures ponctuelles.

[Validation et empreintes](validation.json) · [Résultats des benchmarks](benchmark-results.json)
· [Couverture des détecteurs](duplication.json).

Les images sont générées dans `build/Windows/native-dev/visual-evidence/Release/`
et copiées pour revue dans `build/Windows/duplication-closure-visual-review/`.
