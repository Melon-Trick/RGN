# PLAN-001 — anticiper un refus physique en virage

24 septembre 2026, Windows ARM64 Release, ABI 1.86.

Sur une descente du terrain externe Recast Dungeon, un chemin valide atteignait
un virage avec une vitesse et une accélération incompatibles avec le support du
pas suivant. Le contrôleur précédent refuse au pas 190. Une prévision courte
réutilise maintenant la loi de commande réelle, puis restaure sa progression.
Si elle prévoit un refus, le pas réel active l'anticipation de courbure existante.
Les limites physiques, l'oracle et les seuils de fluidité restent inchangés.

`predictionSteps(32)` configure le budget C++/Java ; `0` désactive la prévision.
La configuration C, Studio, persistance et rapports suivent le même défaut.
Les anciens préfixes C restent acceptés. Aucun tableau du chemin n'est copié et
aucun stockage de prévision n'est alloué par le contrôleur ; l'oracle de l'hôte
reste libre de ses propres allocations. Une poursuite rectiligne filtre les
prévisions ; les politiques qui anticipent déjà la courbure n'en font pas.
[Contrat et limites](../../../../docs/movement_prediction.md).

## Résultats retenus

- La régression stricte échoue avec le contrôleur de `a5fd1d2b`, puis exige
  **4/4 arrivées**, deux directions sur terrain initial et modifié, aux ancres
  projetées par la requête. Aller : 8,09 s simulées ; retour : 8,16 s.
- Les **96 cas historiques**, conservant leurs observations d'origine, donnent
  **41 arrivées**, zéro refus pendant le suivi complet, **20 refus initiaux** et
  **35 routes à transitions non exécutables**. Ces dernières limites restent
  ouvertes : les tests verts ne représentent pas 96 arrivées physiques.
- Windows **206/206**, puis **16/16** tests concernés après suppression des
  prévisions sans effet sur les politiques déjà anticipatoires. Studio garde
  ses 24 cartes et 24 variantes avec les mêmes budgets de durée et fluidité.
- Profil minimal **132/132**, Java FFM/layout et publication Gradle passent.
  Parité **457 fonctions / 43 configurations**, trois tests du garde, génération
  des défauts et racines IDE passent. Les avertissements libunwind sont conservés.
- Neuf unités clang-tidy passent après correction d'un include manquant ; son
  diagnostic initial reste archivé. jscpd refuse encore le seuil zéro sur les
  quatre clones d'imports Java (0,05 %). AST : 1 403 fichiers, 8 123 méthodes,
  157 erreurs de parsing connues ; aucun clone substantiel exact en production.
- Trois comparatifs historiques, huit tours alternés et contrôles référence,
  passent aux seuils inchangés : navigation-engine, path-following, trajectory.
  `diagnostic_passed` dans `timings.json` porte cette comparaison bornée ; elle
  ne remplace pas une campagne globale ni une mesure de toutes les prévisions.

La première version anticipant tous les virages a échoué à deux budgets Studio ;
ces échecs et les essais intermédiaires restent dans l'archive. Le correctif final
n'active ce comportement qu'en présence d'un refus prédit. Aucun seuil abaissé.
Pas de nouvelle campagne WSL/macOS ni d'inspection CLion pour ce lot.

## Rejeu et portée

CTest `ground-motion-corpus`, `movement-controller`, `editor-campaign`,
`editor-fluidity` et les corpus de réservations/replanification couvrent ce lot.
L'archive contient les commandes, sources du probe, traces CSV, empreintes et
sorties avant/après. `tools/visualization/render_motion_anticipation.py` rend les
traces natives ; l'image a été inspectée. Ses coûts sont des mesures uniques du
contrôleur, hors écriture CSV, et non une comparaison statistique.

Cette prévision est locale : ni optimisation globale, ni contacts, ni anticipation
des décisions d'avoidance de l'hôte ou des actions. Les intégrations PLAN-001 de
ces cas, les adaptateurs fins, formations/CBS et le GPU restent ouvertes.

![Mouvements mesurés sur Dungeon](anticipation.png)
