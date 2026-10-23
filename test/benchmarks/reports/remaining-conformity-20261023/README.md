# Cohérence de remaining — 23 octobre 2026

ARCH-001, base `0a2de3c6`. Vérification documentaire de `remaining.md` contre
AGENTS/conventions, tickets/dette/stratégie, les périmètres de migration et de
CBS livré, l’audit des clés et le propriétaire de publication cinématique.

Écarts corrigés dans les entrées existantes :

- synthèse initiale centrée sur l’état du 23 octobre et suspension explicite ;
- prochaine action Ground conditionnée à une reprise fonctionnelle autorisée,
  titre de priorité immédiate retiré ;
- instruction de terminer la migration identifiée remplacée par sa qualification
  finale, sans fermer ARCH-001/PLAN-001 ;
- évaluations EES marquées historiques et antérieures à son retrait, comptage
  Linux 400/400 daté du 3 octobre, ancien inventaire déclaratif non présenté
  comme couverture actuelle ;
- remise à zéro à la réception limitée explicitement au chemin cinématique
  sans modèle, conforme à `actors/runtime/motion_publication.cpp` ;
- reprise STREAM-001 formulée autour des contre-exemples restants, endpoints
  déjà corrigés et corpus versionnés disponibles ;
- paragraphe CBS répétitif réduit à ses contrats/limites et rapports propriétaires.

Les 119 cases cochées et 103 ouvertes conservent exactement leur séquence
avant/après ; aucune obligation fonctionnelle n’est nouvellement déclarée
satisfaite. Toutes les références d’origine sont conservées. Les identifiants
mentionnés correspondent aux onze tickets actifs, chacun ayant sa section de
dette. Les anciennes ancres des deux titres renommés sont conservées.

La validation vérifie les chemins et ancres Markdown, les références de chaque
case cochée, les statuts et les reçus conservés de migration, composition et
catalogue de clés. Le scope `docs` de `tools/test/development.py` passe. Les
rapports datés ne sont pas promus en qualification globale du HEAD ; les
vérificateurs anciens sont exécutés sans `--current`, le catalogue courant
avec `--current`. Le code de production et ses réglages restent inchangés.
Aucun build, benchmark ou nouveau parcours de navigation n’est exécuté.

Ce contrôle établit la cohérence documentaire dans ce périmètre ; il ne rejoue
pas les 119 qualifications historiques et ne prouve pas que les 103 obligations
restantes fonctionnent. Les neuf grands refus Ground, les huit optimums exacts
hors livraison, la qualité globale et la mémoire transversale restent ouverts.
L’objectif général reste suspendu.

`qualification.json` conserve les contrôles, hashes et sorties utiles.
`python verify.py --current` vérifie les reçus et le document courant.
