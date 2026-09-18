# Modèles natifs consommés par l'éditeur — 18 septembre 2026

Lot sur `main`, base `b7785bf0`, Windows ARM64 Release. Le runner GUI/headless
utilise les modèles natifs véhicule, 6-DoF et le registre personnalisé. Les
configurations, commandes, diagnostics et poses historiques sont communs.
[Contrat, pilotage et limites](../../../../docs/editor_dynamics.md).

## Résultats retenus

| Contrôle | Résultat |
| --- | --- |
| CTest complet | 153/155 initialement ; deux gardes corrigées et rejouées, soit 155 contrats distincts validés |
| CTest minimal | 94/94 |
| Java FFM complet / minimal | Succès, `-Xlint:all -Werror` |
| Spotless et Javadoc | Succès |
| Corpus Recast, mondes édités, trajets inversés, cartes historiques | Inclus dans CTest ; succès |
| Nouveaux contrats dynamiques | Véhicule/portance verticale aller-retour, petites commandes, propriétaire retenu, invalidité, collision avant publication, action incompatible, persistance et timeline |
| GUI / headless | 2/2 rapports identiques hors champs `_ms` et `_ns`, avec `--debug` |
| Clang-tidy | 16 unités éditeur et l'outil ABI contrôlés ; aucun diagnostic restant sur ce lot |
| Comparatif natif isolé | 20/21 ; `volume-query` refusé |
| WSL | Indisponible : liste puis arrêt Ubuntu sans réponse ; arrêt borné à 20 s |

Le premier passage complet et les échecs initiaux du nouveau pilote sont
conservés. Les [gardes corrigées](../compatibility-guards-20260918/README.md)
n'affectent ni les seuils ni les valeurs par défaut. Les derniers changements
du décodage JSON ont leur rejeu ciblé ; ce bilan ne prétend pas qu'un premier
passage global unique était entièrement vert.

Le comparatif emploie `f442e073882145acbde77e3e8e5c0733abc02b48` comme référence.
Pour `volume-query` : référence 50,742750 ms, candidat 56,481000 ms, limite
55,817025 ms ; contrôle référence 49,218350 ms. Les contrôles R/R passent et
les résultats fonctionnels restent identiques. Les sections `.text`, `.rdata`,
`.data`, `.pdata`, `.tls` et `.reloc` sont identiques octet pour octet entre
les exécutables. Cela ne transforme pas le refus temporel en succès : sa cause
reste à établir sous REG-002. Aucune relance jusqu'au vert.

## Duplication et périmètre

L'audit AST trouve zéro groupe substantiel de méthodes exactement dupliquées
en production et dans les outils. Les 120 fichiers avec erreurs de parsing
empêchent d'en déduire une preuve exhaustive. Les groupes normalisés restent
dans l'archive avec leurs emplacements.

jscpd refuse deux blocs d'imports Java, sans duplication de corps de méthode.
PMD CPD trouve 13 groupes C++ exacts de production : 12 répétitions de tables
numériques et une partie de parcours d'arêtes en deux passes (construction puis
raccordement inverse). Aucun groupe exact Java de production ou éditeur.
Les seuils et exclusions restent inchangés ; aucune suppression artificielle
de signal. Les 21 anciens diagnostics globaux restent LINT-002.

Les contacts, corps inclinés, suivi d'un relief par véhicule et prédiction ORCA
à partir de la vitesse physique réelle restent KIN-001. Le vol vertical testé
utilise une configuration de portance sans couple, gravité ou fluide ; ce n'est
pas une certification d'avion. ARCH-001 reste ouvert pour les ports Surface,
résolution, modificateurs et l'audit d'occlusion autonome.

## Rejeu et images

Construire `build/Windows/native-dev`, puis lancer CTest et
`bindings/java/run_tests.ps1 -SkipNativeBuild` avec ses DLL/outil ABI.
Les scènes et rapports natifs sont dans l'[archive avec manifeste SHA-256](evidence.zip).
Pour reproduire les captures :

```text
beyond-the-stars.editor.exe vehicle-forward.json --capture vehicle.ppm --steps 180 --view navigation --report vehicle-gui.json
beyond-the-stars.editor.exe flight-up.json --capture flight.ppm --steps 120 --seek 60 --report flight-gui.json
```

Exécuter le binaire headless sur les mêmes scènes et budgets avec `--debug`.
Son code 3 signifie que la physique complète n'est pas certifiée. L'archive
retient un rapport complet par paire et les empreintes des deux sorties, pour
éviter de stocker deux fois leur volumineuse géométrie identique.

Captures natives inspectées : [véhicule](vehicle.png), [vol vertical](flight.png).
Cyan : avant du modèle ; orange : haut du modèle.
Les [images historiques régénérées](native-visuals/contact.png) couvrent aussi
obstacle, marge, retrait et boucle ; elles ne représentent pas les nouveaux modèles.
