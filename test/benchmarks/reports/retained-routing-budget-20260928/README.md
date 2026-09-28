# Budget partagé des routes retenues — 28 septembre 2026

ABI 1.113 : les chaînes C++/Java et le C acceptent un budget partagé pour les
services incrémentaux, les graphes fins et les contextes multi-domaines.
Publications, indices et frontières sont imputés au même compteur ; les copies
paient leurs états propres et gardent la topologie commune. Les refus libèrent
leurs allocations partielles. Studio persiste le plafond, l'affiche dans
Chronologie et partage le budget entre scène active et reconstruction.

Référence des cinq benchmarks : `209a4af3a514762160d77ccf999a72b601411df9`.
Base du lot : `f4546117af3329f22825dfc66d1fd29aaf9b7a0f`. Windows ARM64 Release,
LLVM MinGW ; builds réutilisés. [Contrat et exemples](../../../../docs/incremental_routes.md).

## Validation

- Campagne complète : **240/241**, seul refus dans l'inventaire du défaut C
  `BTS_INCREMENTAL_SETTINGS_INIT`, avant classification de son nouveau `NULL`.
  Le correctif est couvert par **11/11** contrôles ciblés, Python, Java FFM,
  Spotless, Javadoc et publication Maven, en **35,58 s**. La campagne longue
  n'est pas réexécutée pour cette modification de métadonnées.
- Profil minimal **6/6** ; **18/18** unités clang-tidy.
- Les régressions refusent la copie hors budget, l'effacement d'un contexte par
  une requête invalide, les migrations partielles et la réutilisation d'un champ
  avec un autre budget. Le budget natif survit à la fermeture de son handle Java.
- Deux terrains Recast, originaux/modifiés, aller/retour, LPA*/D* Lite, Ground et
  Volume, lots de 1/16/64/256 : **10 784 demandes**, **10 320 succès** et
  **464 refus identiques** à la recherche ordinaire. Les captures sont identiques
  octet pour octet au lot précédent ; le nettoyage ramène le ledger à zéro.
- Maximum retenu observé : Dungeon **18 896 248 octets**, Undulating
  **8 744 920 octets**, sous un plafond de 256 Mio. Ces relevés après calcul ne
  mesurent ni le pic transitoire ni le RSS du processus.
- Les cinq comparatifs historiques passent : advanced-runtime,
  runtime-scalability, navigation-engine, registry-pipeline et multi-domain ;
  huit alternances et contrôles référence, mêmes politiques et seuils.
- Duplication : aucun clone Studio à 10 lignes/100 tokens ; les trois clones
  historiques d'import Java restent identiques. Le contrôle brut à seuil zéro
  demeure un refus, pas une garantie de zéro duplication globale.

## Rendu et limite de foule reproduite

![Compteur partagé dans Studio](studio.png)

![Champ Volume natif](volume.png)

Le GUI et le headless donnent les mêmes étapes, verdicts, positions de refus,
distances et compteurs mémoire. La capture initiale montre les routes calculées.
La scène à deux agents partageant **exactement la même destination** n'est pas
un succès physique : le premier arrive à 9,17 s et reste sur place ; le second
est déclaré bloqué à 13,22 s, pas 793, sans pénétration. Ce refus est conservé.
Une politique de destinations occupées et les mesures physiques de foule restent
dans PLAN-001 ; cette preuve ne les ferme pas. Les 40 replays individuels de
Studio passent dans le contrat editor-incremental.

Le compteur concerne les allocations retenues documentées, pas tous les objets
de service, callbacks, résultats ou métadonnées d'allocateur. Le graphe externe
fourni à un solveur garde le budget de son créateur. REG-002 et PUB-001 restent
ouverts. Les [résultats compacts](summary.json), les logs positifs et négatifs,
les captures sources et les scripts sont conservés dans `evidence.tar.xz`, avec
empreintes dans `manifest.json`.

Rejeu : extraire l'archive depuis la racine, puis exécuter
`python -X utf8 tools/test/development.py --scope ledger --policy build/domain-incremental/ledger-policy.json --publication`.
Les chemins natifs Windows des scripts de comparaison nécessitent les builds
Release configurés ; `ledger-evidence-check.py` compare les résultats conservés.
