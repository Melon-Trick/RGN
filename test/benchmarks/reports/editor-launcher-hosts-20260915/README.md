# Lanceurs Windows / Bash — 15 septembre 2026

Base : `bc76a609`. Windows ARM64, PowerShell 5.1 / 7.6.5 ; Ubuntu ARM64 sous WSLg.

Les trois environnements passent les trois contrôles de
`tools/editor/tests/launcher_smoke.py` : compilation et capture natives depuis
la racine, import/capture sans compilation depuis `tools/editor` avec espaces
dans les chemins, puis refus explicite d'un exécutable absent (code non nul).
Les six captures PPM sont complètes et non uniformes ; captures importées
Windows/Linux conservées ici. Résultats et commandes : [summary.json](summary.json).
Sorties complètes, dont les erreurs attendues : [logs.zip](logs.zip).
`bash -n tools/editor/run.sh` passe ; le script Bash reste inchangé.

L'erreur nulle signalée n'a pas été reproduite dans les hôtes disponibles ;
l'utilisateur a ensuite indiqué ne plus avoir d'erreur. Le lanceur PowerShell
évite désormais l'appel `RuntimeInformation.OSArchitecture.ToString()` et lit
les variables d'architecture Windows, y compris l'hôte natif d'un shell émulé.
Une erreur ultérieure indique aussi sa ligne dans le script. Cette protection
ne constitue pas une reproduction de la panne initiale.

Ces contrôles couvrent le démarrage, l'import et le rendu ; ils ne clôturent
pas les trois régressions de navigation ARM64 déjà conservées. macOS non exécuté.
