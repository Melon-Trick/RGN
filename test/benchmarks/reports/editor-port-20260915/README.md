# Port des Aiguilles — 15 septembre 2026

Scène native éditable : `tools/editor/examples/port-montagne.json`.
Windows ARM64 Release, moteur de `42589993` inchangé.
4 325 triangles de base, 56 objets transformables, trois agents capsules.
Pont de départ, quais/jetées, cargo, entrepôts, fret, grue, terrasse, rampe,
escalier, échelle, muret d'escalade, relief sculptable, refuge et balise.
Le bassin est un vide géométrique ; aucun plan d'eau artificiellement navigable.
Les échelles/murets sont des alternatives à explorer ; le parcours principal
est entièrement marchable. Les trois agents n'autorisent pas les sauts/chutes.

Les six parcours (trois agents dans chaque sens) arrivent, contrôlés par le
runner natif sur la scène finale. [Mesures](summary.json),
[rapports complets et scène embarquée](reports.zip). Le premier trajet du gardien
se bloquait près des caisses : sa reproduction est conservée, et son trajet
de démonstration passe désormais sur le quai dégagé. Aucun seuil moteur changé.
L'éditeur a aussi exécuté 9 131 pas et capturé l'arrivée des trois agents.
Le rapport expose `physics=not_simulated` : succès de navigation avec audits
géométriques Jolt, pas certification de dynamique/contact. Les régressions
ARM64 précédentes restent ouvertes ; ceci n'est pas une campagne de performance.

Rejouer depuis la racine :

```powershell
.\tools\editor\run.ps1 -SkipBuild tools\editor\examples\port-montagne.json --view navigation
```

Le runner sans interface accepte `scene.json rapport.json 15000` ; son code 3
signifie navigation sans échec mais physique non simulée. Vérifier les verdicts
dans le JSON, pas un code zéro.
