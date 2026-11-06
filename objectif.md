# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T23b — Studio desktop Linux

### Contexte et exigences

U09, U10, U16 et U17 demandent un Studio utilisable pour tester la
géométrie et les parcours avec le moteur commun, et des sorties de
développement explicites. Les contrats CPU étaient qualifiés sur Linux,
et les captures desktop sur Windows. Les [essais Paper sur serveur](docs/build.md#minecraft-ground-pending)
restent ouverts dans le backlog, en attente de l'acceptation de l'EULA.
Le desktop Studio peut être qualifié indépendamment.

### P01 — Exercer la fenêtre et le rendu existants

Réutiliser l'arbre CMake Linux et l'export du kernel, sans nouveau SDK.
Activer le backend existant X11/GL et cibler le binaire desktop. Exécuter
les tests de fenêtre dans Xvfb avec Mesa logiciel pour isoler l'affichage
de test et limiter les sorties aux captures demandées. Le modèle sans
fenêtre ne couvre pas la présentation ni la lecture du framebuffer.
WSLg peut aussi présenter une fenêtre sur le bureau, mais dépend du
compositeur et de la session utilisateur. Ce lot porte sur X11/GLX logiciel.
[X.Org, Xvfb](https://xorg.freedesktop.org/releases/X11R6.8.2/doc/Xvfb.1.html) ·
[Mesa, rendu logiciel et cache](https://docs.mesa3d.org/envvars.html) ·
[Microsoft, WSLg](https://github.com/microsoft/wslg)

### Critères de fin

1. Construire le desktop et vérifier le lanceur Linux usuel.
2. Exercer le cycle de fenêtre, les deux mises en page, les quotas
   et les refus dans le test graphique existant.
3. Exercer l'arrivée et l'interruption Ground, l'édition publiée,
   l'arrivée Volume et la reprise en vol du parcours mixte.
4. Inspecter les captures pour vérifier géométrie, guide, corps et
   panneau d'inspection. Écarter les résultats du moteur CPU seul.
5. Documenter les prérequis, la reproduction et les limites dans
   docs/studio.md. Retirer les sorties temporaires du lot.

### Prochaine action

Le [desktop X11/GL](docs/studio.md#desktop-linux-t23b) compile.
L'aide, dix processus de contrôle et cinq parcours graphiques passent.
Les sept captures ont été inspectées et les 12,95 Mo de sorties
temporaires ont été retirés. Solder le lancement avec
`modules/rgn-studio/run.sh --domain ground --frames 5`. Cette
commande utilise le package du kernel livré par Gradle.
