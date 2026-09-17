# Services de requête — 17 septembre 2026

Windows ARM64 Release, LLVM-MinGW 20260826, JDK 25. L'ABI 1.42 / plugins 1.4
ajoute les invocations empruntées de politiques et d'observation, partagées par
providers, planners et plugins. La table C conserve 177 fonctions.
[Contrat et limites](../../../../docs/query_services.md).

## Validation

- Suite complète : **146/146** ; minimal : **86/86**. Recast externe, mondes
  modifiés, directions inverses, anciens contrats et scénarios de l'éditeur conservés.
- Services natifs : politiques spatiales, quatre opérations historiques Volume,
  provenance d'observation issue du snapshot, refus sans déclaration, bits inconnus,
  compatibilité du descripteur court et erreurs ignorées par l'extension.
- FFM Java sur les deux profils : appels natif → Java → natif → Java, contexte
  spatial préservé, vues interdites hors thread/durée, refus et erreurs transactionnels.
  Les opérations voxels et l'observation sans propriétaire sont aussi exercées.
- Spotless, compilation Java stricte, Javadoc et parité : passent. **177 fonctions**,
  sept configurations, layouts des descripteurs et des services contrôlés.
- Clang-tidy : **10 unités** passent, puis contrôle ciblé du test renforcé.
  Le faux positif `misc-use-internal-linkage` de l'entrée C exportée est annoté
  localement, comme dans la fixture existante : le symbole est résolu dynamiquement.
- jscpd : **753 fichiers**, **zéro clone** aux seuils existants. Audit AST :
  **996 fichiers**, **5 580 méthodes**, **110 fichiers avec erreurs de parsing**.
  Aucun nouveau groupe substantiel exact/normalisé de production face au lot planners.
  Le doublon de construction des vues empruntées a été mutualisé. Pas de garantie
  d'absence globale de code mort ni d'analyse IDE CLion revendiquée.

Les échecs intermédiaires de compilation, d'includes et de lint sont conservés.
Le premier profil minimal signale la nouvelle valeur par défaut `query_services=0`
absente du catalogue numérique ; la ligne de classification a été mise à jour
et les **84 candidats** sont audités. Aucun seuil de performance ou workload
historique n'a été assoupli. Les avertissements libunwind des tests d'exception
Java restent dans les logs.

## Temps

**21/21 comparatifs passent**, avec leurs contrôles référence/référence.

| Benchmark | Processus R médian | Processus C médian | Contrôle R médian | Limite C |
| --- | ---: | ---: | ---: | ---: |
| multi-domain | 23.606 ms | 23.784 ms | 22.538 ms | 28.606 ms |
| ground-streaming | 326.609 ms | 326.579 ms | 325.587 ms | 359.270 ms |

La campagne utilise huit tours alternés et les contrôles référence/référence,
sans compilation, Java ou analyse lourde simultanée. La référence est `f442e073` ;
la politique `native-common` et les workloads protégés restent inchangés.
Les temps de processus incluent le lancement et ne se confondent pas avec
`query_total_ms`. Un verdict médian n'est pas une garantie p95/p99 ni une
explication des pics antérieurs ; REG-002 reste ouvert.

Le lot plugins précédent avait `multi-domain` indéterminé : contrôle référence
39,635 ms au-dessus de 38,982 ms, candidat 33,589 ms. Le lot planners conserve
également son premier dépassement Ground à 359,636 ms pour 320 ms, pendant des
analyses concurrentes. Leur cause exacte n'est pas établie. Ces résultats restent
conservés dans leurs rapports ; le présent lot ne les transforme pas en succès.

## Preuves et périmètre

Code : `13fcd0898d75c05f37342e006d6cb1277e4410d3` sur `main`. La mesure précède le commit :
`source_commits.candidate` indique `e743354a`. Les sources natives n'ont pas changé
entre mesure et commit ; les empreintes de sources et le patch sont retenus.
Les **42 exécutables** référence/candidat ont été vérifiés contre le rapport.

[evidence.zip](evidence.zip) : **635 artefacts** et leur manifeste SHA-256,
**712723 octets**. Logs de compilation, erreurs initiales, CTest/XML, FFM,
analyses, sorties natives visuelles et échantillons comparatifs inclus.
CRC et toutes les empreintes internes vérifiés.

SHA-256 : `b52829c6378f80ad6d2f790ebbed1742df0cd0f011203ab9ad34d599cefce70a`.

L'image provient du test natif de reconstruction, puis est inspectée visuellement.
Maillage, obstacle, marge et corridor restent lisibles ; elle illustre ce contrat
historique et ne constitue pas une visualisation du callback Java. Les métriques
sont celles du passage courant.

![Reconstruction et corridor natifs](obstacle-3d.png)

Restent sous ARCH-001 : résultat Path complet, loaders/archives, création d'un
observer Java attachable, pipelines/événements Engine et consommateur de modèles
physiques dans le runner. Les invocations de services ne certifient pas qu'un
algorithme hôte respecte tous ses coûts/filtres. Linux/macOS global et les tickets
physiques/mémoire gardent leurs obligations séparées.
