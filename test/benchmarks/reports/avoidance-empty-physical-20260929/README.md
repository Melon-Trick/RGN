# Certification sans participants physiques — 29 septembre 2026

Windows ARM64 Release, correctif interne de `certifyProposedStep`. Les contrôles
individuels restent exécutés pour tous les agents. Si aucun agent n'a de modèle
physique, le parcours de toutes les paires est remplacé par une détection linéaire.
Les paires mixtes ou physiques conservent leur certification existante.

Six tests existants passent : physical-avoidance, physical-intents, orca-intent,
avoidance-capability, prepared-avoidance-api et benchmark-contract.avoidance.
Feedback ciblé : 3,31 s, compilation incluse. Clang-tidy passe sur l'unité modifiée ;
aucune suppression ajoutée. Aucun changement d'API ou d'algorithme de route.

Huit alternances, échauffement et contrôles référence, politique native-common
inchangée ; aucune compilation concurrente :

| Référence | Médiane référence | Correctif | Verdict |
| --- | ---: | ---: | --- |
| ABI 1.119 avant correction | 77,996 ms | 71,104 ms | Passe, gain 8,84 % |
| Historique `209a4af3` | 61,463 ms | 71,230 ms | Refus, plafond 67,609 ms |

Les contrôles fonctionnels et contrôles temporels référence passent dans les deux
comparaisons. Le coût restant par rapport à la référence historique reste à traiter ;
ce lot ne ferme pas la régression complète. Le refus précédent de 80,30 / 62,70 ms
reste conservé dans le lot avoidance-preparation-20260929.

`validation.tar.xz` contient les rapports, sorties brutes, politiques, script de
rejeu, hashes des exécutables et contrôle clang-tidy. `manifest.json` identifie
les octets conservés. Le binaire avant correction a été préservé avant recompilation.
