# Objectif RGN

Conduire la refonte définie dans le [cahier des charges](cahier_des_charges.md),
selon [l’organisation approuvée](docs/architecture.md), avec un petit noyau,
des sous-projets Gradle et une première tranche verticale qualifiée.

## Tâche courante — T04 : reprendre les bases utiles du Studio de test

### Contexte et périmètre

L’utilisateur demande de reprendre l’ancien Studio et de l’adapter au nouveau
produit. Le [socle Gradle/CMake](docs/build.md) est qualifié ; le kernel ne porte
encore que son identité de build, aucune navigation. La première tranche Studio
doit être exécutable et reconnaître honnêtement cette limite, sans rattacher
les anciens runners, contrôleurs, CBS ou réservations.

### Décisions et raisons

- **D01 — Reprise sélective.** Reprendre fenêtre, docking et fondations de rendu
  utiles ; examiner les sources conservées avant portage. Conserver licences et
  provenance des adaptations. Demande utilisateur ; frontières : S18/S21/S03.
- **D02 — Nouveau kernel comme dépendance.** Ajouter `rgn-studio` au graphe avec
  sa première cible fonctionnelle. Réutiliser l’adaptateur Gradle/CMake et le
  nouveau target kernel ; aucun SDK parallèle caché. Accord T02, S15/S16/S17.
- **D03 — Adaptateur graphique distinct de l’application.** Un propriétaire
  applicatif porte état et cycle init/frame/event/cleanup, sans singleton
  d’autorité. Les snapshots locaux ImGui/Sokol restent épinglés et leurs headers
  ne sont pas modifiés. Source S18 ; relever les contrats et exemples des snapshots
  et ajouter leurs références précises avant l’intégration.
- **D04 — Capacités réelles.** Pas de fausses routes ni d’anciennes capacités
  affichées comme opérationnelles. Porter shell/rendu/inspection, puis raccorder
  édition et scénarios aux contrats nouveaux. Une fenêtre ouverte ne qualifie
  pas un Studio de navigation entièrement porté.
- **D05 — Stockage et retrait.** Une seule copie des vendors actifs : déplacer
  plutôt que dupliquer. Les autres références restent des matériaux de portage.
  Supprimer les chemins remplacés après validation et actualiser explicitement
  la conservation sans masquer de modifications de code.

- **D06 — Dépendance native explicite.** Exposer le package CMake kernel comme
  artifact Gradle construit par son producteur. Studio le consommera sans chemin
  de cache deviné, second kernel ou copie de SDK. L’adaptateur partage un port
  typé de définitions CMake. Sources S15/S16/S18 et la documentation Gradle des
  artifacts inter-projets ; qualifier un consommateur CMake réel avant Studio.

Les identifiants de sources renvoient au [dossier de recherche](docs/research/refoundation_sources.md).

Précisions de réalisation : le propriétaire de fenêtre emprunte une `IStudioView`
pendant l’appel synchrone (Windows/Linux), sans singleton. Les commandes de la vue
restent typées. Les réglages de fenêtre/police/capture viennent de l’unique
`modules/rgn-studio/config/settings.json`, générés en C++ et surchargeables par
CLI ; aucun défaut comportemental n’est recopié dans les consommateurs.
Les captures sont optionnelles, bornées en CPU/fichier séparément (driver exclu),
et imposent une fin automatique explicite. Sources D03 : S18/S33/S34 ; le contrat
exact est celui des snapshots locaux. Le backend Metal n’est pas prétendu porté.

### Prochaine action

La première tranche est réalisée et [documentée](docs/studio.md). Les essais ont
révélé puis vérifié deux corrections : runtimes du compilateur exact présents
auprès du binaire Windows (sources S16/S31/S33), fermeture asynchrone interdisant
une seconde capture (contrats locaux S18/S33/S34). Timeout des tests configurable,
aucun budget de navigation changé. Le lanceur construit avant lancement.
Archiver les preuves finales, vérifier la préservation des vendors et commiter
cette unité avant de remplacer ce contexte par les contrats de la prochaine tranche.

### Critères de validation ciblés

1. Cible Studio compilée contre le nouveau kernel, avec sources tierces locales.
2. Démarrage, rendu et fermeture réels ; absence de référence à l’ancien Engine.
3. Capacités non portées explicites et erreurs de lancement honnêtes.
4. Aucun fichier/cache de navigation implicite ; sorties de test optées et bornées.
5. Licences, fixtures et profilage conservés ; pas de double vendor.

Cette première tranche ne qualifiera pas les scénarios de navigation, l’édition
complète, les bindings ou les performances. Documenter les éléments portés et
limites dans `docs/`, puis remplacer ce contexte par la prochaine tâche utile.
