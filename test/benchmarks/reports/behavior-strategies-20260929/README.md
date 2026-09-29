# Générateurs de comportements Studio — ARCH-001

Les six modes utilisent un contrat de génération pur, une table immuable exhaustive
et six implémentations séparées. Admission et scheduling restent dans leurs
responsabilités existantes ; les variantes loop/patrol partagent les destinations
aller. Aucun enum, format JSON ou réglage d’agent ne change.

Le même contrat public est compilé et exécuté avant/après extraction, sous Windows
ARM64 Release : ordre des destinations, retour, cercle dans les deux sens,
absence de mutation des entrées, indépendance cycles/pause et refus invalides.
Le probe lie les primitives Vec3 existantes ; ce n’est pas une compilation complète
isolée de chaque révision. [Résultats](before-after.json).

Le test permanent `beyond-the-stars.editor-behavior` passe aussi dans la boucle
`tools/test/development.py` sur le build partagé. Les neuf unités propres passent
clang-tidy. [Lint](clang-tidy.json), [checkpoint complet](checkpoint.log).
Ce checkpoint passe 9/11 : les échecs de navigation multi-agent et de foule sont
conservés et traités séparément. L’extraction ne clôture pas ces problèmes ni la
revue globale ARCH-001. Les contrats historiques de consommation/JSON restent
conservés ; le probe pur ne prétend pas remplacer leur validation.
