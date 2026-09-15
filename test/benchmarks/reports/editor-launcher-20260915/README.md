# Lanceur Windows — 15 septembre 2026

Base `a7022fe2`, Windows ARM64 et Windows PowerShell 5.1.

L’ancien lanceur échoue depuis `tools/editor` : CMake absent du PATH et pas de
CLion détecté, malgré une chaîne complète sous `build/toolchains`. `before.log`
conserve le refus, code 1.

Le lanceur découvre ces outils et CMake dans le cache, sélectionne LLVM-MinGW
pour l’architecture Windows et Ninja lors d’une configuration neuve. Le build
éditeur existant de ce checkout est réutilisé si le dossier dédié est absent.
Le générateur d’un cache existant et les choix explicites restent conservés.

Trois exécutions réelles, toutes avec capture native et code 0 :

- `powershell.exe -NoProfile -File .\run.ps1 --capture ...` depuis `tools/editor`,
  sans ajouter CMake au PATH : réutilisation de `build/Windows/native-dev`.
- Depuis la racine, `-SkipBuild` avec scène relative et chemin de capture contenant
  un espace : import et rendu corrects.
- Depuis `tools/editor`, `-BuildDirectory "..\..\build\editor-launcher-20260915\fresh build"` :
  configuration, compilation complète et lancement natif réussis.

Les images 1600 × 1000 et leurs empreintes sont contrôlées ; le rendu de démarrage
est inspecté. [Journaux](logs.zip), [résultats](summary.json).
Ce lot ne change ni la navigation ni les trois échecs ARM64 déjà suivis.

La configuration locale de l’IDE ne déclare plus que le dépôt principal comme
racine Git. Les deux références de validation et le clone d’outil restent sur
disque, hors de cet affichage ; aucune branche de fonctionnalité n’a été créée.

![Démarrage natif par le lanceur corrigé](startup.png)
