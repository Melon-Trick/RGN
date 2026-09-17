# Planners hôtes — 17 septembre 2026

Code : `8eb058f2ce7b15b979a5f8b5c31794976845df72` sur `main`, Windows ARM64 Release, LLVM-MinGW
20260826 et JDK 25. Aucun résultat Linux/macOS global revendiqué pour ce lot.

L'ABI 1.41 expose 177 fonctions : cinq planners intégrés, planners hôtes, registre
générationnel et vues Volume immuables en C/Java. Les providers/plugins partagent
le même contrat de requête et de writer. Les helpers de registres, transfert de
handles et copie de noms sont mutualisés avec les modèles physiques.
[Contrat et limites](../../../../docs/host_navigation_planners.md).

## Contrats et analyses

- Windows complet : **145/145** ; minimal : **85/85**. Corpus Recast, éditions,
  trajets inversés, scénarios éditeur/headless et historiques conservés.
- C/Java : ownership indépendant du registre/handle original, nom copié,
  générations périmées, cinq algorithmes dans les deux sens, snapshot stable après
  mutation, vue Java interdite hors thread/durée, erreurs et fermeture réentrante.
- Java FFM complet/minimal, Spotless et Javadoc : passent. Les avertissements
  libunwind des branches d'exception sont conservés dans les logs.
- Parité : **177 entrées C**, sept configurations ; layouts et ancien préfixe 1.7.
- Clang-tidy : **8 unités**, aucun diagnostic final. Les échecs intermédiaires
  d'include direct et de décalage signé sont conservés, puis corrigés sans suppression.
- jscpd : **746 fichiers**, aucun clone au seuil existant. Audit AST : **987 fichiers**,
  **5 536 méthodes**, **110 fichiers avec erreurs de parsing** (macros non développées).
  Cinq nouveaux groupes substantiels normalisés ont été retirés ; aucun nouveau
  groupe substantiel exact/normalisé de production par rapport au lot providers.
  Cela ne certifie pas l'absence globale de code mort.

## Temps et échecs conservés

La première suite complète termine à **144/145** : `ground-streaming` mesure
**359,636 ms** pour `query_total_ms`, au-dessus du plafond **320 ms**. Des analyses
s'exécutaient aussi. Une perturbation est possible, sa causalité n'est pas prouvée.
Après mutualisation des helpers, la suite suivante passe 145/145. L'échec initial
reste archivé ; aucun seuil ou workload n'a été modifié.

La campagne comparative distincte, sans build/audit lancé en parallèle, passe
**21/21**, contrôles référence/référence compris. Référence `f442e073`, huit tours
alternés R/C/Rc, un warmup de chaque version et politique `native-common` inchangée.
Les compteurs fonctionnels et ressources vérifiés restent acceptés.

| Benchmark | Processus R médian | Processus C médian | Contrôle R médian | Limite C |
| --- | ---: | ---: | ---: | ---: |
| multi-domain | 27,069 ms | 25,484 ms | 25,411 ms | 32,069 ms |
| ground-streaming | 365,519 ms | 357,053 ms | 352,381 ms | 402,071 ms |

Le temps de processus inclut davantage que `query_total_ms` et n'est pas comparé
au plafond interne de 320 ms. Pour les 32 requêtes internes Ground, les médianes
R/C/Rc sont **228,475 / 234,907 / 227,668 ms** ; les maxima sont **324,873 /
271,827 / 239,822 ms**. Un échantillon de référence dépasse donc encore 320 ms,
contre aucun des huit candidats. Les maxima de processus restent aussi dispersés
(672,144 ms côté candidat Ground). Un verdict médian accepté ne garantit pas les
queues de latence ni l'absence de pics ; REG-002 reste ouvert.

L'ancien `multi-domain` indéterminé avait un contrôle R à 39,635 ms contre une
limite de 38,982 ms, alors que C était à 33,589 ms. La nouvelle campagne ne résout
pas rétroactivement ce résultat ; aucun gain de performance absolu n'est revendiqué.

La mesure a précédé le commit du code : `source_commits.candidate` contient
`6c2f0128`. Les sources natives n'ont pas changé entre mesure et commit
`8eb058f2` ; `source-hashes.json` fixe leurs empreintes. Les 42 exécutables
référence/candidat ont été vérifiés contre les empreintes du rapport.

## Artefacts

[evidence.zip](evidence.zip) contient **640 artefacts** plus leur manifeste SHA-256 :
logs des builds/tests et échecs initiaux, XML, FFM, analyses, patch du code,
empreintes des sources, sorties natives visuelles et tous les échantillons comparatifs.
CRC et chaque empreinte interne vérifiés après création.

- Taille : 724645 octets.
- SHA-256 : `b19ec8f9517644011e326f1bdff8fddffc4abc3c13b6a622b8f3788d80c0db60`.

L'image est produite par le test natif de reconstruction et inspectée visuellement.
Elle vérifie le rendu du maillage/obstacle/corridor ; elle ne représente pas une
mesure des callbacks Java. Les valeurs affichées sont celles de ce passage.

![Maillage et corridors natifs](obstacle-3d.png)

ARCH-001 reste ouvert : writer complet, invocation des politiques/observateurs,
loaders/archives, pipelines hôtes et consommateur de modèles physiques dans le runner.
