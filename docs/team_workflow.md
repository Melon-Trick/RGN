# Équipe de développement

Organisation demandée le 28 septembre 2026 pour terminer PLAN-001. L'orchestrateur
coordonne les contrats, les dépendances, les validations et les commits. Les
sous-agents implémentent leurs périmètres. Le plafond configuré localement est de
10 sous-agents ; la capacité effective de la session peut être inférieure.
Un plafond n'impose pas d'occuper tous les créneaux.

| Rôle | Responsabilité | Livrable vérifiable |
| --- | --- | --- |
| Physique et actions | Modèles/actions composés, interruption et reprise réservées | Même état physique complet en prévision et exécution, refus atomiques |
| Foule et champs | LPA*, D* Lite, flow fields, objectifs occupés et grands volumes | Déplacements réels multi-agents, charges et mémoire mesurées |
| Formations | Maintien de forme, adaptation aux passages et avoidance | Trajectoires synchronisées respectant les capacités individuelles |
| CBS | Conflits entre chemins physiques, capacités et réservations | Horaires exécutés, limites d'horizon et de recherche explicites |
| GPU | Profilage, backend compute, capacités et portabilité | Exécution GPU réelle comparée à sa référence CPU, transferts inclus |
| API et bindings | Contrats C++/C/Java, chaînes de configuration, ownership | Parité comportementale et compatibilité ABI vérifiées |
| Studio et headless | Configuration, persistance, rapports et rendu | Même scénario et mêmes résultats dans les deux exécutables |
| Régressions et performance | Campagnes, corpus externes et comparaison historique | Rapports reproductibles, échecs conservés, seuils inchangés |
| Architecture et qualité | Découpage extensible, mémoire, lint et duplication | Diagnostics corrigés et limites restantes identifiées |
| Documentation et preuves | Rejeu, suivi des tickets et preuves visuelles | Documentation conforme à ce qui est effectivement validé |

## Coordination

- L'orchestrateur attribue un propriétaire à chaque fichier partagé avant édition.
  API C, dispatch, layout Java, configuration générée et CMake ont un seul
  propriétaire actif. Les autres agents transmettent les ajouts à intégrer.
- Les spécialistes livrent des contrats complets dans leur périmètre. Les rôles
  bindings, Studio et qualité peuvent intervenir ensuite en revue indépendante ;
  ils ne justifient pas de livrer un mode public vide ou une parité annoncée sans test.
- Travailler dans le checkout `main` demandé par l'utilisateur. Les sous-agents
  ne changent pas de branche et ne commitent/poussent pas indépendamment.
  L'orchestrateur inspecte et indexe uniquement les fichiers du lot validé.
- Un seul build/test consommateur d'un arbre CMake à la fois. Réutiliser
  `tools/test/development.py` ; annoncer la fin des éditions concernées avant
  compilation. Ne pas modifier les sources d'un lot pendant sa validation.
- Les mesures chronométrées comparatives disposent d'un créneau isolé : aucun
  build, lint lourd, rendu ou compression en parallèle. Les simples lectures et
  revues de code peuvent continuer.
- Conserver les scénarios qui échouent. Un ordonnanceur de départs sur des
  trajectoires fixes n'est pas une recherche de chemins alternatifs ; des places
  finales ne prouvent pas le maintien d'une formation mobile. Décrire ces limites.
- En cas de saturation, faire avancer les travaux indépendants puis réutiliser
  les créneaux libérés. Ne pas contourner la limite effective de l'outil.
- Avant de clôturer un point, vérifier implémentation, consommateurs, ABI/Java,
  tests, performance pertinente et documentation. Mettre à jour `remaining.md`
  uniquement pour le périmètre démontré, selon `convention.md`.

Les preuves se conservent sous `test/benchmarks/reports/`. Les notes transitoires
de coordination et les fichiers de build restent sous `build/` ; Git et le suivi
des tickets portent l'état durable.
