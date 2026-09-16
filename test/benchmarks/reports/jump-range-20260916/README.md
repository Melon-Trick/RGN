# Sauts projetés dans les capacités — 16 septembre 2026

Le refus historique du second agent est corrigé dans le moteur. Windows ARM64
Release passe **135/135 tests**, dont le corpus Recast et les anciens scénarios
éditeur. Les paramètres de l'agent et les seuils des tests restent inchangés.

![Saut natif avant et après](jump.png)

## Cause et correction

La projection des extrémités sur le navmesh transforme un candidat en un saut
de **4,167733 m**, pour une capacité de **4 m**. Génération et extraction
toléraient une cellule supplémentaire ; l'agent appliquait correctement sa
limite stricte et refusait donc le trajet.

`withinTraversalEnvelope` partage les limites entre sélection des liens et
extraction du chemin. Le contrôle porte sur les endpoints projetés, avant le
regroupement des candidats. L'alternative de **3,710795 m** est sélectionnée et
exécutée dans les deux sens : un saut, arrivée et **390 contrôles corporels**
par parcours, sans collision. La validation d'arc et les permissions du runner
ne sont pas assouplies. Aucun changement d'API ou d'ABI n'est nécessaire : les
appelants C++/C/Java utilisent le même provider corrigé.

## Régressions conservées

- Le nouveau contrat natif échoue avant le correctif ; il exige un passage
  dans les limites à trois échelles, trois décalages et dans les deux sens,
  avec reconstruction du même provider, soit 18 recherches.
- Le contrat historique d'indépendance des agents reste présent. Un contrôle
  supplémentaire exécute le parcours décalé dans les deux sens et exige
  exactement une action terminée, l'arrivée et l'absence de collision.
- Le passage de ce contrat révèle ensuite une attente de collision obsolète
  sur une colline. Le binaire **d5780d59**, compilé séparément, atteint déjà
  l'arrivée sur cette scène. Le test exige désormais cette arrivée aller/retour.
  Une capsule cohérente de rayon 2 m et hauteur 4 m, réellement enfoncée dans
  la colline, conserve le contrôle du rapport `terrain_collision`, du premier
  échec et de son effacement après annulation du terrain.
- Le test des rapports atteint maintenant ses 32 rejeux Recast : mondes
  originaux/édités et directions inversées. Les refus et résultats restent
  inspectables ; cela ne certifie pas toutes les routes comme exécutables.

Les rapports natifs compressés `before`, `after-forward`, `after-reverse` et
`hill-before` sont autonomes ; `routes.json` en donne le bilan. `render.py`
réutilise `tools/visualization/render_editor_campaign.py`, avec des axes de
même échelle avant/après. L'image est inspectée ; il s'agit du rendu des
données natives, pas d'une capture de l'interface.

## Validation et limites

- Référence d5780d59 : **113/113 tests natifs** Windows, 22,48 s.
- Candidat : **135/135 tests Windows**, exécution séquentielle en 153,38 s,
  incluant 21 contrats de benchmarks et les catalogues existants.
- Clang-tidy strict : quatre unités modifiées, zéro diagnostic final. L'include
  propriétaire de `BehaviorKind` est ajouté ; aucune suppression de diagnostic.
- Suite Java/FFM et layout ABI exécutés contre `native-dev` : succès, dont les
  16 campagnes de modes d'avoidance. Le journal conserve les messages
  `libunwind: pc not in table` rencontrés pendant les injections de refus.
- Un passage concurrent avec le lint dépasse le plafond streaming :
  **369,136 ms / 320 ms**. Cet échec est conservé. La validation séquentielle
  utilise le même plafond ; la comparaison alternée est réalisée séparément.
- `compare.py` réutilise directement les mesures, contrôles de référence,
  seuils et invariants du framework de régression. Il couvre les benchmarks,
  pas la campagne Linux complète. Les tests CTest sont conservés séparément,
  car la référence a précisément le contrat éditeur défaillant à corriger.
- **20/21 comparatifs passent** avec huit paires et contrôles de référence,
  dont `ground-streaming`. Le verdict strict global reste **refusé** sur
  `ground-navigation` : liens 294 → 19, checksum 9 041 500 → 27 445 500,
  mais recherches réussies 100 → 100. Ce n'est pas présenté comme une parité
  de routes ou une amélioration de performance sur ce workload.
- L'audit `audit.cpp` réutilise les générateurs du benchmark inchangé et
  inspecte uniquement les liens publiés, avec rétention des rejets désactivée.
  Sur le slalom, **279/294** liens dépassaient la portée, tous de plus de
  0,1 mm, jusqu'à **0,25 m** ; après, **0/19**. Le filtrage avant regroupement
  permet quatre alternatives valides supplémentaires aux quinze anciennes.
  Sur les plateformes, **188/2003** liens étaient hors portée, jusqu'à
  **0,081467 m** ; après, **0/1815**. Ce ne sont pas des écarts d'arrondi.
  Les JSON `link-audit-before/after` conservent les comptes. Les détours du
  slalom remplacent des raccourcis impossibles ; aucun invariant du framework
  ni baseline historique n'est modifié pour masquer ce changement voulu.
- L'écriture atomique du rapport comparatif sous `build/` a été interrompue
  par `WinError 5`. Reprise dans le temporaire Windows en conservant les quatre
  comparatifs terminés, après vérification des SHA des binaires et de la
  politique. Les mesures partielles interrompues restent dans les preuves.
- WSL n'a pas récupéré : `wsl --shutdown` est resté bloqué. Seuls les deux
  clients de cette commande ont été arrêtés après vérification de leurs PID
  et arguments. Aucune réussite Linux ni campagne globale streaming Linux
  n'est revendiquée. REG-002 reste ouvert ; la simulation dynamique/contact
  complète n'est pas couverte par ces contrôles géométriques et cinématiques.

## Rejeu

```powershell
ctest --test-dir build/Windows/native-dev --output-on-failure -j 1
python test/benchmarks/reports/jump-range-20260916/compare.py `
  build/jump-reference-build build/Windows/native-dev "$env:TEMP/bts-jump-benchmarks"
build/Windows/visual-venv/Scripts/python.exe `
  test/benchmarks/reports/jump-range-20260916/render.py
```

La référence détachée `build/jump-reference` sert uniquement à la validation ;
le correctif reste sur `main`. Elle n'est pas un nouveau mapping Git pour l'IDE.

`validation.zip` conserve les journaux, JUnit, rapports comparatifs, le diff
et les diagnostics de l'exécution. Les rapports `benchmarks-final.json.gz` et
`benchmarks-interrupted.json.gz` conservent les métriques et verdicts bruts.
