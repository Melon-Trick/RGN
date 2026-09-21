# Admission déterministe — PLAN-001, 21 septembre 2026

Référence : `a34c5c25`. Le streaming Volume réservait ses quotas avant d'appeler
les loaders, dans l'ordre d'une table de hachage. Un candidat refusé pouvait donc
empêcher un terrain disponible d'être chargé. Surface triait déjà par proximité,
mais sans départage stable, et incluait les invokers ne demandant pas le terrain.

Les deux adaptateurs partagent maintenant leur calcul d'intérêt et leur priorité
distance/identifiant. Le quota Volume n'est consommé qu'après publication réussie.
Les terrains trop coûteux sont ignorés et les candidats suivants restent essayés.
L'hystérésis conserve les terrains déjà résidents.

## Validation conservée

- Régression native rouge avant correction, puis verte : 24 permutations des
  inscriptions, avec/sans refus du premier candidat, pour Volume et Surface.
  Elle couvre égalités, budget trop petit, refus, absence de rechargement,
  déplacement de l'intérêt et invoker proche hors de son rayon.
- Windows ARM64 : **174/174**, dont corpus Recast, mondes édités, tests headless
  Ground/Flight et contrats historiques. La dernière assertion d'invoker hors
  rayon a ensuite été rejouée dans le test ciblé, sans modification de production.
- **21/21 benchmarks** rejoués isolément, aux seuils inchangés, avec le test
  résidence (22/22). Un contrôle clang-tidy avait brièvement chevauché la première
  campagne ; seule la seconde est utilisée pour ce constat temporel.
- Linux ARM64 : trois tests natifs reconstruits (résidence, runtime scalability,
  Surface), puis rejeu final de résidence après la dernière assertion. La première
  tentative WSL a échoué au démarrage HCS ; cette erreur est conservée. Deux anciens
  exécutables de benchmark sélectionnés par le premier filtre ne constituent pas
  une mesure candidate. Aucun redémarrage de WSL n'a été nécessaire.
- Suite Java complète et Spotless passent, dont admission/reprise via l'API C.
  ABI **1.67**, **387 fonctions / 27 configurations**, génération contrôlée.
- Clang-tidy : trois unités modifiées, aucun diagnostic. Diff et racines VCS propres.
  Audit AST : 1 230 fichiers, 7 188 méthodes, 139 fichiers avec erreurs de parsing ;
  aucun doublon exact substantiel de production détecté, sans garantie globale.

Les logs, patch et sources, scripts de contrôle et manifeste SHA-256 sont dans
[evidence.zip](evidence.zip). Rejouer `ctest --test-dir <build> -R
'^beyond-the-stars.residency$' --output-on-failure` après compilation ; la suite
Java utilise `bindings/java/run_tests.ps1`.

## Portée

Aucune option publique ni ABI ajoutée : les consommateurs C++/C/Java existants
utilisent la correction. Ce lot ne livre ni anticipation, ni corridors épinglés,
ni éviction selon le coût de reconstruction, ni lots de chemins. Le tri ajoute un
coût O(N log N) ; aucun gain de performance n'est revendiqué. Les 21 benchmarks
existants ne mesurent pas directement cette boucle d'admission. Les octets restent
des estimations fournies par l'hôte, sans garantie mémoire physique transversale.
PLAN-001 reste ouvert.
