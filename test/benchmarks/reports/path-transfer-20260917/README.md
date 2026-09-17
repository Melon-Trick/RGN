# Transfert de résultats natifs — 17 septembre 2026

Windows ARM64 Release, LLVM-MinGW 20260826 et JDK 25. ABI 1.43,
178 fonctions C, table 64 bits de 1 456 octets. Le writer commun accepte
un Path natif entier, indépendamment de la durée de vie du handle source.
[Contrat et limites](../../../../docs/host_path_results.md).

## Validation

- **147/147** tests complets, **87/87** minimaux : historiques, corpus Recast,
  mondes édités, trajets inversés et scénarios éditeur/headless conservés.
- Régression native dédiée : corridor issu d'une vraie requête Volume, enrichi
  de métadonnées synthétiques pour couvrir chaque famille. Captures partagées,
  révisions, courbure, repères, discontinuités, payload de portail, hiérarchie et
  statistiques sont conservés après fermeture de la source dans le callback.
- Les doubles transferts, source nulle, écritures de points/statistiques mélangées
  et génération Volume périmée sont refusés, même si le callback ignore l'erreur.
- Java FFM complet/minimal : providers et planners, deux directions, corridor
  conservé après fermeture de la source et refus d'un résultat de points mélangé.
  Une assertion initiale attendait NativeException ; le callback remonte
  IllegalStateException. Le test est corrigé selon le contrat existant, et le log
  négatif reste conservé. Les avertissements libunwind sont également retenus.
- Spotless, Javadoc et contrôle de parité passent : **178 entrées**, layouts et
  préfixes historiques vérifiés. Cinq unités clang-tidy ; l'include direct
  `exception` manquant dans le nouveau test est ajouté puis revérifié.
- jscpd : **754 fichiers**, zéro clone aux seuils existants. Audit AST :
  **998 fichiers**, **5 596 méthodes**, **110 fichiers avec erreurs de parsing** ;
  aucun nouveau groupe substantiel de production, exact ou normalisé.

## Comparatifs

**21/21 comparatifs passent**, avec contrôles référence/référence acceptés.

| Benchmark | Processus R médian | Processus C médian | Contrôle R médian | Limite C |
| --- | ---: | ---: | ---: | ---: |
| multi-domain | 23.512 ms | 22.352 ms | 22.927 ms | 28.512 ms |
| ground-streaming | 307.215 ms | 304.727 ms | 308.574 ms | 337.937 ms |

Référence `f442e073`, huit tours alternés R/C/Rc, contrôles de référence,
politique native-common et workloads inchangés. Aucun build, Java ou audit lourd
n'est lancé pendant CTest complet ou le comparatif. Les temps de processus ne
sont pas les temps internes de requête. REG-002 et les échecs/indéterminés des
lots antérieurs restent ouverts ; ce passage ne prouve pas leur cause.

## Artefacts et limites

Code : `6222869e26da2540e0e04efbeeca9c85f42b69c7` sur `main`. La mesure précède le commit :
`source_commits.candidate` contient `9217e433`. Les sources natives n'ont pas
changé entre mesure et commit. Le patch et les empreintes des sources fixent le
contenu mesuré ; les **42 exécutables** ont été vérifiés contre le rapport.

[evidence.zip](evidence.zip) contient **606 artefacts**, plus le manifeste SHA-256,
**507918 octets** : logs, échecs initiaux, CTest/XML, FFM, audits, patch,
échantillons comparatifs et sorties natives visuelles. CRC et toutes les
empreintes internes vérifiés.

SHA-256 : `eff48d271bf998f445968dfd6d604e98af0de4a6da4511e074105cba1f154d46`.

La construction manuelle et tous les lecteurs de métadonnées Path en C/Java
restent à compléter. Le transfert d'un résultat existant n'ajoute aucune
certification physique ni revalidation de toutes ses politiques. Les loaders,
archives, ports Engine et consommateur de modèles du runner restent distincts.
Aucun résultat Linux/macOS global revendiqué pour ce lot.

L'image provient du contrat natif historique de reconstruction puis est inspectée.
Elle contrôle le rendu du maillage et du corridor, pas le callback Java lui-même.

![Maillage et corridors natifs](obstacle-3d.png)
